/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Linux. Time and count in different binaries. One producer, one destination.
// "local" submits and dispatches on one thread to remove scheduler latency.
// "remote" sleeps on a separate acknowledgement fd between bursts.
#include "watch_binding.h"
#include "watch_alloc.h"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <sched.h>
#include <sys/eventfd.h>
#include <unistd.h>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

#ifdef COUNT_ALLOC
// Count statically linked calls. The libc eventfd_read/write acknowledgement
// is intentionally outside these wrappers.
std::atomic<size_t> writes{0}, reads{0}, locks{0};
extern "C" {
ssize_t __real_write(int, const void*, size_t);
ssize_t __real_read(int, void*, size_t);
int __real_pthread_mutex_lock(pthread_mutex_t*);
ssize_t __wrap_write(int fd, const void* buf, size_t len) {
    if (watch_alloc::measuring) ++writes;
    return __real_write(fd, buf, len);
}
ssize_t __wrap_read(int fd, void* buf, size_t len) {
    if (watch_alloc::measuring) ++reads;
    return __real_read(fd, buf, len);
}
int __wrap_pthread_mutex_lock(pthread_mutex_t* mutex) {
    if (watch_alloc::measuring) ++locks;
    return __real_pthread_mutex_lock(mutex);
}
}
#endif

namespace {
#ifdef PREVIOUS
constexpr unsigned limit = 32U;
#else
constexpr unsigned limit = ExWatch::PostCapacity;
#endif
static_assert(limit <= 64U);
constexpr unsigned warmup = 64;
constexpr unsigned samples = 512;
constexpr unsigned localSamples = 2048;
enum Mode { Direct, Single, Batch };

uint64 now(clockid_t clock = CLOCK_MONOTONIC) {
    timespec ts{};
    assert(clock_gettime(clock, &ts) == 0);
    return static_cast<uint64>(ts.tv_sec) * 1000000000ULL + ts.tv_nsec;
}

void pin(int cpu) {
    if (cpu < 0) return;
    assert(cpu < CPU_SETSIZE);
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(cpu, &mask);
    assert(sched_setaffinity(0, sizeof(mask), &mask) == 0);
}

struct Watch : ExWatch {
    Watch() : ExWatch("post-test") {}
    void dispatchOnce() { (void)iomuxmap.invoke(1000000); }
};

struct Run {
    struct Input {
        Run* run;
        int fd;
        uint32 ready(const epoll_event* ev) {
            eventfd_t value;
            assert(ev->data.fd == fd);
            assert(read(fd, &value, sizeof(value)) == sizeof(value) && value == 1);
            return run->receive(this);
        }
        WatchInput<Input, &Input::ready> handler{this};
    };
    Watch& loop;
    const unsigned n;
    const int cpu;
    const bool remote;
    const int ack;
    Input inputs[limit]{};
#ifndef PREVIOUS
    ExWatch::Post group[limit];
#endif
    std::atomic<bool> started{false};
    std::atomic<uint64> arrived{0};
    unsigned received = 0;
    uint64 seen = 0;

    Run(Watch& watch, unsigned n, int cpu, bool remote)
        : loop(watch), n(n), cpu(cpu), remote(remote),
          ack(eventfd(0, EFD_CLOEXEC)) {
        assert(ack >= 0);
        for (unsigned i = 0; i < n; ++i) {
            inputs[i].run = this;
            inputs[i].fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
            assert(inputs[i].fd >= 0);
#ifndef PREVIOUS
            group[i] = {message.callback, &inputs[i]};
#endif
        }
        // The eventfd comparison also needs the wake and timer slots.
        constexpr unsigned slots = limit + 2U;
        if (remote) {
            loop.hookStartup = ExHookProc(this, &Run::setup);
            assert(loop.init(slots));
            while (!started.load(std::memory_order_acquire)) sched_yield();
        } else {
            assert(loop.init(slots, 0) && loop.enter());
            setup(0);
        }
    }
    ~Run() {
        if (!remote) assert(loop.leave());
        assert(loop.fini());
        assert(received == n * (warmup + (remote ? samples : localSamples)));
        for (unsigned i = 0; i < n; ++i) assert(close(inputs[i].fd) == 0);
        assert(close(ack) == 0);
    }
    uint32 setup(uint32) {
        if (remote) pin(cpu);
        for (unsigned i = 0; i < n; ++i) {
            assert(inputs[i].handler.add(loop, inputs[i].fd));
        }
        started.store(true, std::memory_order_release);
        return Ex_Continue;
    }
    uint32 receive(const Input* input) {
        const size_t i = input - inputs;
        assert(i < n);
        const uint64 bit = uint64(1) << i;
        assert(!(seen & bit));
        seen |= bit;
        if (++received % n == 0) {
            seen = 0;
            if (remote) {
                arrived.store(now(), std::memory_order_release);
                assert(eventfd_write(ack, 1) == 0);
            }
        }
        return Ex_Continue;
    }
    WatchMessage<Run, Input, &Run::receive> message{this};
    void submit(Mode mode) {
#ifndef PREVIOUS
        if (mode == Batch) {
            assert(loop.postBatch(group, n));
            return;
        }
#endif
        for (unsigned i = 0; i < n; ++i) {
            if (mode == Direct) {
                const eventfd_t value = 1;
                assert(write(inputs[i].fd, &value, sizeof(value)) == sizeof(value));
            } else {
                assert(loop.post(message.callback, &inputs[i]));
            }
        }
    }
    uint64 once(Mode mode) {
        if (!remote) {
            submit(mode);
            loop.dispatchOnce();
            return 0;
        }
        const uint64 start = now();
        submit(mode);
        eventfd_t value;
        assert(eventfd_read(ack, &value) == 0 && value == 1);
        const uint64 end = arrived.load(std::memory_order_acquire);
        assert(end >= start);
        return end - start;
    }
    void measure(Mode mode) {
        const unsigned count = remote ? samples : localSamples;
        uint64 delay[samples]{};
        for (unsigned i = 0; i < warmup; ++i) (void)once(mode);
        clockid_t workerClock = CLOCK_THREAD_CPUTIME_ID;
        if (remote) assert(pthread_getcpuclockid(loop.id(), &workerClock) == 0);
#ifdef COUNT_ALLOC
        writes = reads = locks = 0;
        watch_alloc::start();
#endif
        const uint64 cpu = now(CLOCK_THREAD_CPUTIME_ID);
        const uint64 worker = now(workerClock);
        for (unsigned i = 0; i < count; ++i) {
            const uint64 elapsed = once(mode);
            if (remote) delay[i] = elapsed;
        }
        const uint64 workerNs = now(workerClock) - worker;
        const uint64 callerNs = now(CLOCK_THREAD_CPUTIME_ID) - cpu;
#ifdef COUNT_ALLOC
        watch_alloc::stop();
        assert(!watch_alloc::requests && !watch_alloc::releases);
        (void)callerNs;
        (void)workerNs;
        (void)delay;
#endif
        const char* const label = mode == Direct ? "eventfd" : mode == Single ? "post" : "batch";
        std::printf("%s,%s,%u,%u,", remote ? "remote" : "local", label, n, count);
#ifdef COUNT_ALLOC
        std::printf("%zu,%zu,%zu,%zu,%zu\n", writes.load(), reads.load(), locks.load(),
                    watch_alloc::requests.load(), watch_alloc::releases.load());
#else
        std::sort(delay, delay + samples);
        const double items = n * count;
        std::printf("%.3f,%.3f,%llu,%llu\n", callerNs / items, remote ? workerNs / items : 0.0,
                    static_cast<unsigned long long>(delay[(samples - 1) / 2]),
                    static_cast<unsigned long long>(delay[(samples * 99 + 99) / 100 - 1]));
#endif
    }
};
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2 || argc == 4);
    const int round = std::atoi(argv[1]);
    const int cpu = argc == 4 ? std::atoi(argv[3]) : -1;
    dprint_verbose = -1;
    Watch owner;
    ExInitProcess(&owner, argv[0]);
    if (argc == 4) pin(std::atoi(argv[2]));
    for (bool remote : {false, true}) {
        for (const unsigned n : {1U, 8U, 32U, 64U}) {
            if (n > limit) continue;
            for (int i = 0; i < 3; ++i) {
                const Mode mode = static_cast<Mode>((i + round) % 3);
#ifdef PREVIOUS
                if (mode == Batch) continue;
#endif
                Watch worker;
                Run run(remote ? worker : owner, n, cpu, remote);
                run.measure(mode);
            }
        }
    }
    ExFiniProcess();
}
