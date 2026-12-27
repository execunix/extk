/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Linux host microbenchmarks. Use watch_bench.sh for paired runs.
#include "watch_binding.h"
#include "watch_alloc.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <sched.h>
#include <sys/eventfd.h>
#include <unistd.h>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
constexpr int channels = 8;
constexpr int warmup = 32;
constexpr int bursts = 256;
constexpr int longWork = 120000;

uint64 now(clockid_t clock = CLOCK_MONOTONIC) {
    timespec t{};
    assert(clock_gettime(clock, &t) == 0);
    return static_cast<uint64>(t.tv_sec) * 1000000000ULL + t.tv_nsec;
}

void pin(int cpu) {
    if (cpu < 0) return;
    assert(cpu < CPU_SETSIZE);
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(cpu, &mask);
    assert(sched_setaffinity(0, sizeof(mask), &mask) == 0);
}

uint64 begin(clockid_t clock) {
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    return now(clock);
}

void end() {
#ifdef COUNT_ALLOC
    watch_alloc::stop();
#ifndef BASELINE
    assert(watch_alloc::requests == 0 && watch_alloc::releases == 0);
#endif
#endif
}

void report(const char* name, int n, int operations, uint64 elapsed, uint64 p99 = 0) {
#ifdef COUNT_ALLOC
    std::printf("%s,%d,%d,%zu,%zu,%zu\n", name, n, operations,
                watch_alloc::requests.load(), watch_alloc::releases.load(), watch_alloc::requestedBytes.load());
#else
    std::printf("%s,%d,%d,%.4f,%.4f\n", name, n, operations,
                static_cast<double>(elapsed) / operations, static_cast<double>(p99) / 1000.);
#endif
}

int makeFd(unsigned initial = 0) {
    const int fd = eventfd(initial, EFD_CLOEXEC | EFD_NONBLOCK);
    assert(fd >= 0);
    return fd;
}

struct MainWatch : ExWatch {
    MainWatch() : ExWatch("bench") {}
    unsigned hits = 0;

    uint32 ready(const epoll_event* ev) {
        assert(ev->events == EPOLLIN);
        ++hits;
        // Keep the descriptor level-ready to remove producer jitter.
        return Ex_Continue;
    }
    WatchInput<MainWatch, &MainWatch::ready> input{this};

    void pollReady(int n) {
        int fd[32];
        for (int i = 0; i < n; ++i) {
            fd[i] = makeFd(1);
            assert(input.add(*this, fd[i]));
        }
        for (int i = 0; i < 500; ++i) iomuxmap.invoke(1000000);
        constexpr int count = 16000;
        hits = 0;
        const auto start = begin(CLOCK_THREAD_CPUTIME_ID);
        for (int i = 0; i < count; ++i) iomuxmap.invoke(1000000);
        const auto elapsed = now(CLOCK_THREAD_CPUTIME_ID) - start;
        end();
        assert(hits == static_cast<unsigned>(count * n));
        report("ready", n, count, elapsed);
        for (int i = 0; i < n; ++i) assert(ioDel(fd[i]) && close(fd[i]) == 0);
    }

    void churn() {
        const int fd = makeFd();
        auto cycle = [&]() {
            assert(input.add(*this, fd));
            assert(input.mod(*this, fd));
            assert(ioDel(fd));
        };
        for (int i = 0; i < 500; ++i) cycle();
        constexpr int count = 16000;
        const auto start = begin(CLOCK_THREAD_CPUTIME_ID);
        for (int i = 0; i < count; ++i) cycle();
        const auto elapsed = now(CLOCK_THREAD_CPUTIME_ID) - start;
        end();
        report("add_mod_del", 1, count, elapsed);
        assert(close(fd) == 0);
    }

    uint32 onTimer(ExTimer*, ExCbInfo*) {
        ++hits;
        return Ex_Continue;
    }

    void repeat(int n) {
        ExTimer timers[32];
        for (int i = 0; i < n; ++i) {
            timers[i].init(this, this, &MainWatch::onTimer);
            timers[i].start(1000, 1000);
        }
        // Advance the timer set's clock, excluding kernel wait granularity.
        tickCount = static_cast<uint64>(timers[n - 1]);
        auto fire = [&]() {
            (void)timerset.invoke(tickCount);
            tickCount += 1000000U;
        };
        for (int i = 0; i < 100; ++i) fire();
        hits = 0;
        constexpr int total = 128000;
        const auto start = begin(CLOCK_THREAD_CPUTIME_ID);
        for (int i = 0; i < total / n; ++i) fire();
        const auto elapsed = now(CLOCK_THREAD_CPUTIME_ID) - start;
        end();
        assert(hits == total);
        report("repeat", n, total, elapsed);
        for (int i = 0; i < n; ++i) timers[i].stop();
        tickCount = ExGetTickCount();
    }

    struct ExactTimer : ExTimer {
        void prepare(uint64 deadline, uint64 period) {
            value = deadline;
            repeat = period;
        }
    };

    // One late deadline turns a batch of tail inserts into interior inserts.
    // Use exact deadlines so that crossing a millisecond during setup cannot
    // split a group or change the position of any repeat.
    void repeatBatch(int n, bool withLateTimer) {
        constexpr uint64 period = 10000U;
        const auto timers = std::make_unique<ExactTimer[]>(n);
        ExactTimer late;
        tickCount = ExGetTickCount() + 1000000U;
        for (int i = 0; i < n; ++i) {
            timers[i].init(this, this, &MainWatch::onTimer);
            timers[i].prepare(tickCount, period);
            timerset.active(&timers[i]);
        }
        if (withLateTimer) {
            late.init(this, this, &MainWatch::onTimer);
            late.prepare(tickCount + 4000000000ULL, 0);
            timerset.active(&late);
        }
        const auto fire = [&]() {
            (void)timerset.invoke(tickCount);
            tickCount += period;
        };
        for (int i = 0; i < 8; ++i) fire();
        hits = 0;
        const int total = n >= 512 && withLateTimer ? 32768 : 131072;
        assert(total % n == 0);
        const auto start = begin(CLOCK_THREAD_CPUTIME_ID);
        for (int i = 0; i < total / n; ++i) fire();
        const auto elapsed = now(CLOCK_THREAD_CPUTIME_ID) - start;
        end();
        assert(hits == static_cast<unsigned>(total));
        report(withLateTimer ? "repeat_far" : "repeat_same", n, total, elapsed);
        tickCount = ExGetTickCount();
    }

    void timerInsert(int n) {
        const auto timers = std::make_unique<ExTimer[]>(n);
        ExTimer extra;
        extra.init(this, this, &MainWatch::onTimer);
        for (int i = 0; i < n; ++i) {
            timers[i].init(this, this, &MainWatch::onTimer);
            timers[i].start((i + 1) * 10000);
        }
        // Place successive timers at different positions between live timers.
        auto cycle = [&](int i) {
            extra.start(15000 + 10000 * ((i * 37) % (n - 1)));
            extra.stop();
        };
        for (int i = 0; i < 500; ++i) cycle(i);
        constexpr int count = 32000;
        const auto start = begin(CLOCK_THREAD_CPUTIME_ID);
        for (int i = 0; i < count; ++i) cycle(i);
        const auto elapsed = now(CLOCK_THREAD_CPUTIME_ID) - start;
        end();
        report("insert_stop", n, count, elapsed);
    }
};

void consume(int fd) {
    eventfd_t value = 0;
    assert(eventfd_read(fd, &value) == 0 && value == 1);
}

struct alignas(64) Channel {
    int fd = makeFd();
    int cost = 1;
    ExWatch* owner = nullptr;
    std::atomic<int> sent{0}, done{0};
    int count = 0;
    uint64 start = 0, elapsed = 0, check = 1;

    uint32 complete() {
        ++count;
        while (sent.load(std::memory_order_acquire) != count) {}
        uint64 x = check;
        if (cost > 1) {
            for (int i = 0; i < longWork; ++i) {
                x = (x ^ (x >> 17)) * 0x9e3779b97f4a7c15ULL;
            }
        }
        check = x;
        elapsed = now() - start;
        done.store(count, std::memory_order_release);
        return Ex_Continue;
    }

    uint32 ready(const epoll_event* ev) {
        assert(ev->data.fd == fd);
        consume(fd);
        return complete();
    }

    uint32 posted(const void* p) {
        assert(p == this);
        return complete();
    }

    WatchInput<Channel, &Channel::ready> input{this};
#ifndef BASELINE
    WatchMessage<Channel, void, &Channel::posted> message{this};
#endif

    void submit(int seq, bool post) {
        start = now();
        sent.store(seq, std::memory_order_release);
#ifndef BASELINE
        if (post) {
            assert(owner->post(message.callback, this));
            return;
        }
#else
        assert(!post);
#endif
        assert(eventfd_write(fd, 1) == 0);
    }

    uint64 wait(int seq) {
        while (done.load(std::memory_order_acquire) != seq) {}
        return elapsed;
    }
};

struct Worker {
    ExWatch loop{"io"};
    int cpu = -1;
    int stop = makeFd();
    Channel* inputs = nullptr;
    std::atomic<bool> started{false};

    uint32 halt(const epoll_event* ev) {
        assert(ev->data.fd == stop);
        consume(stop);
        return Ex_Halt;
    }

    WatchInput<Worker, &Worker::halt> stopInput{this};
    uint32 startup(uint32) {
        pin(cpu);
        assert(stopInput.add(loop, stop));
        for (int i = 0; i < channels; ++i) {
            Channel& c = inputs[i];
            if (c.owner == &loop) assert(c.input.add(loop, c.fd));
        }
        started.store(true, std::memory_order_release);
        return Ex_Continue;
    }

    void launch(Channel* inputs, int cpu) {
        this->inputs = inputs;
        this->cpu = cpu;
        loop.hookStartup = ExHookProc(this, &Worker::startup);
        assert(loop.init(16));
        while (!started.load(std::memory_order_acquire)) {}
    }

    void finish() {
        assert(eventfd_write(stop, 1) == 0);
        assert(loop.join() && loop.fini() && close(stop) == 0);
    }
};

// A single producer on the Main Watch sends one item per channel, then
// waits for the whole burst. Compare equal fd counts with unequal CPU costs.
enum class Mode { Event, Post, Cluster, Spread };

void transfer(const int* cpus, Mode mode) {
    Worker workers[2];
    Channel stream[channels];
    const bool heavy = mode == Mode::Cluster || mode == Mode::Spread;
#ifndef BASELINE
    ExWatchGroup::Worker members[] = {{&workers[0].loop}, {&workers[1].loop}};
    ExWatchGroup group(members, 2);
#endif
    // Assign heavy channels first. The old spread case is hand-balanced.
    for (int i = 0; i < channels; ++i) {
        const int j = i % (channels / 2) * 2 + i / (channels / 2);
        auto& c = stream[j];
        c.cost = heavy && j % 2 == 0 ? 10 : 1;
        if (mode == Mode::Spread) {
#ifdef BASELINE
            c.owner = &workers[i % 2].loop;
#else
            c.owner = group.acquire(c.cost);
            assert(c.owner);
#endif
        } else {
            c.owner = &workers[j % 2].loop;
        }
    }
    for (int i = 0; i < 2; ++i) {
        int owned = 0, load = 0;
        for (auto& c : stream) {
            if (c.owner == &workers[i].loop) {
                ++owned;
                load += c.cost;
            }
        }
        assert(owned == 4);
        if (mode == Mode::Spread) assert(load == 22);
        workers[i].launch(stream, cpus[i]);
    }
    std::array<uint64, bursts * channels> latencies{};
    uint64 start = 0;
    for (int i = -warmup; i < bursts; ++i) {
        const int seq = i + warmup + 1;
        if (i == 0) start = begin(CLOCK_MONOTONIC);
        for (int j = 0; j < channels; ++j) {
            stream[(j + seq) % channels].submit(seq, mode == Mode::Post);
        }
        for (int j = 0; j < channels; ++j) {
            const uint64 elapsed = stream[j].wait(seq);
            if (i >= 0) latencies[i * channels + j] = elapsed;
        }
    }
    const auto elapsed = now() - start;
    end();
    for (auto& worker : workers) worker.finish();
    for (int i = 0; i < channels; ++i) {
        auto& c = stream[i];
        assert(c.count == bursts + warmup && c.check == stream[i % 2].check);
        assert((c.check != 1) == (c.cost > 1));
#ifndef BASELINE
        if (mode == Mode::Spread) assert(group.release(c.owner, c.cost));
#endif
        assert(close(c.fd) == 0);
    }
    constexpr auto k = (latencies.size() * 99 + 99) / 100 - 1;
    std::nth_element(latencies.begin(), latencies.begin() + k, latencies.end());
    const char* const name = mode == Mode::Event ? "eventfd" : mode == Mode::Post ? "post" :
        mode == Mode::Cluster ? "cluster" : "spread";
    report(name, channels, bursts * channels, elapsed, latencies[k]);
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 1 || argc == 4);
    int cpus[3] = {-1, -1, -1};
    if (argc == 4) {
        for (int i = 0; i < 3; ++i) cpus[i] = std::atoi(argv[i + 1]);
    }
    dprint_verbose = -1;
    MainWatch main;
    ExInitProcess(&main, argv[0]);
    pin(cpus[0]);
#ifdef COUNT_ALLOC
    begin(CLOCK_THREAD_CPUTIME_ID);
#endif
    assert(main.init(64, 0));
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    report("init", 64, 1, 0);
    std::fprintf(stderr, "sizeof(ExWatch)=%zu sizeof(ExTimer)=%zu\n", sizeof(ExWatch), sizeof(ExTimer));
#endif
    assert(main.enter());
    for (int n : {1, 8, 32}) main.pollReady(n);
    main.churn();
    for (int n : {1, 8, 32}) main.repeat(n);
    for (int n : {8, 32, 64, 128, 256, 512, 2048}) main.timerInsert(n);
    for (int n : {8, 32, 64, 128, 512, 2048}) {
        main.repeatBatch(n, false);
        main.repeatBatch(n, true);
    }
    assert(main.leave());
    transfer(cpus + 1, Mode::Event);
#ifndef BASELINE
    transfer(cpus + 1, Mode::Post);
#endif
    transfer(cpus + 1, Mode::Cluster);
    transfer(cpus + 1, Mode::Spread);
    assert(main.fini());
    ExFiniProcess();
}
