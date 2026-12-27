/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Linux. N producers, one live watch. Each sender owns the same payload
// ring in both paths. eventfd conveys counts, post conveys slot pointers.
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
#include <thread>
#include <unistd.h>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

#ifdef COUNT_ALLOC
// Restrict these counters to the producer threads. This excludes the watch
// lock, the completion signal from the receiver and setup/teardown activity.
static thread_local bool sending = false;
static std::atomic<size_t> producerLocks{0}, producerWrites{0};
extern "C" {
ssize_t __real_write(int, const void*, size_t);
int __real_eventfd_write(int, eventfd_t);
int __real_pthread_mutex_lock(pthread_mutex_t*);
ssize_t __wrap_write(int fd, const void* data, size_t size) {
    if (sending) ++producerWrites;
    return __real_write(fd, data, size);
}
int __wrap_eventfd_write(int fd, eventfd_t value) {
    if (sending) ++producerWrites;
    return __real_eventfd_write(fd, value);
}
int __wrap_pthread_mutex_lock(pthread_mutex_t* mutex) {
    if (sending) ++producerLocks;
    return __real_pthread_mutex_lock(mutex);
}
}
#endif

namespace {
constexpr unsigned maxSenders = 8;
constexpr unsigned window = 16;
constexpr unsigned warmup = 64;
constexpr unsigned singles = 512;
constexpr unsigned stream = 2048;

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

struct Packet {
    uint64 sent;
    std::atomic<unsigned> serial{0};
};

struct alignas(64) Sender {
    Packet slots[window]{};
    std::atomic<unsigned> completed{0};
    int input = -1;
    int ack = -1;
    bool single = false;
    unsigned delivered = 0;
    uint64* latency = nullptr;
    uint64 first = 0, last = 0, cpuNs = 0, retries = 0;

    uint32 receive(const Packet* packet) {
        const unsigned index = delivered++;
        assert(packet == &slots[index % window]);
        assert(packet->serial.load(std::memory_order_acquire) == index + 1U);
        if (index >= warmup) {
            last = now();
            assert(last >= packet->sent);
            latency[index - warmup] = last - packet->sent;
        }
        // The producer may reuse the slot immediately after this store.
        completed.store(index + 1U, std::memory_order_release);
        if (single) assert(eventfd_write(ack, 1) == 0);
        return Ex_Continue;
    }

    uint32 ready(const epoll_event* ev) {
        assert(input == ev->data.fd);
        eventfd_t count;
        assert(eventfd_read(input, &count) == 0 && count && count <= window);
        for (eventfd_t i = 0; i < count; ++i) receive(&slots[delivered % window]);
        return Ex_Continue;
    }

    WatchInput<Sender, &Sender::ready> handler{this};
    WatchMessage<Sender, Packet, &Sender::receive> message{this};

    void send(ExWatch& target, bool post, unsigned start, unsigned count) {
        for (unsigned i = start; i < start + count; ++i) {
            while (i - completed.load(std::memory_order_acquire) >= window) sched_yield();
            Packet& packet = slots[i % window];
            packet.sent = now();
            if (i == warmup) first = packet.sent;
            packet.serial.store(i + 1U, std::memory_order_release);
            if (post) {
                while (!target.post(message.callback, &packet)) {
                    assert(!ExIsHalt(target.getHalt()));
                    ++retries;
                    sched_yield();
                }
            } else {
                assert(eventfd_write(input, 1) == 0);
            }
            if (single) {
                eventfd_t value;
                assert(eventfd_read(ack, &value) == 0 && value == 1);
            }
        }
        while (completed.load(std::memory_order_acquire) != start + count) sched_yield();
    }
};

struct Run {
    ExWatch target{"mpsc-test"};
    Sender senders[maxSenders];
    uint64 latencies[maxSenders * stream]{};
    pthread_barrier_t gate{};
    const unsigned n;
    const bool post;
    const bool single;
    const unsigned count;
    const int* const cpus;
    std::atomic<bool> ready{false};

    Run(unsigned n, bool post, bool single, const int* cpus)
        : n(n), post(post), single(single), count(single ? singles : stream), cpus(cpus) {}

    uint32 setup(uint32) {
        pin(cpus[0]);
        for (unsigned i = 0; i < n; ++i) {
            Sender& s = senders[i];
            assert(s.handler.add(target, s.input));
        }
        ready.store(true, std::memory_order_release);
        return Ex_Continue;
    }

    void sync() {
        const int r = pthread_barrier_wait(&gate);
        assert(r == 0 || r == PTHREAD_BARRIER_SERIAL_THREAD);
    }

    void measure() {
        assert(pthread_barrier_init(&gate, nullptr, n + 1) == 0);
        for (unsigned i = 0; i < n; ++i) {
            Sender& s = senders[i];
            s.single = single;
            s.input = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
            s.ack = eventfd(0, EFD_CLOEXEC);
            assert(s.input >= 0 && s.ack >= 0);
            s.latency = &latencies[i * count];
        }
        target.hookStartup = ExHookProc(this, &Run::setup);
        assert(target.init(64));
        while (!ready.load(std::memory_order_acquire)) sched_yield();
        clockid_t receiver;
        assert(pthread_getcpuclockid(target.id(), &receiver) == 0);
        std::thread threads[maxSenders];
        for (unsigned i = 0; i < n; ++i) {
            threads[i] = std::thread([this, i] {
                pin(cpus[i + 1]);
                Sender& s = senders[i];
                s.send(target, post, 0, warmup);
                s.retries = 0;
                sync();
                sync();
                const uint64 cpu = now(CLOCK_THREAD_CPUTIME_ID);
#ifdef COUNT_ALLOC
                sending = true;
#endif
                s.send(target, post, warmup, count);
#ifdef COUNT_ALLOC
                sending = false;
#endif
                s.cpuNs = now(CLOCK_THREAD_CPUTIME_ID) - cpu;
                sync();
                sync();
            });
        }
        sync(); // all warm-ups completed
#ifdef COUNT_ALLOC
        producerLocks = producerWrites = 0;
        watch_alloc::start();
#endif
        const uint64 receiverStart = now(receiver);
        sync(); // start all producers
        sync(); // all samples acknowledged
        const uint64 receiverNs = now(receiver) - receiverStart;
#ifdef COUNT_ALLOC
        watch_alloc::stop();
        assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
        sync(); // exclude thread destruction from the allocation audit
        for (unsigned i = 0; i < n; ++i) threads[i].join();
        assert(target.fini());
        assert(pthread_barrier_destroy(&gate) == 0);
        uint64 first = senders[0].first, last = 0, senderNs = 0, retries = 0;
        for (unsigned i = 0; i < n; ++i) {
            Sender& s = senders[i];
            assert(s.delivered == warmup + count);
            first = std::min(first, s.first);
            last = std::max(last, s.last);
            senderNs += s.cpuNs;
            retries += s.retries;
            assert(close(s.input) == 0 && close(s.ack) == 0);
        }
        const unsigned total = n * count;
        std::sort(latencies, latencies + total);
        std::printf("%s,%s,%u,%u,%u,", post ? "post" : "eventfd", single ? "single" : "stream",
                    n, single ? 1U : window, total);
#ifdef COUNT_ALLOC
        (void)receiverNs;
        std::printf("%zu,%zu,%zu,%zu\n", producerLocks.load(), producerWrites.load(),
                    watch_alloc::requests.load(), watch_alloc::releases.load());
#else
        std::printf("%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%llu\n",
                    static_cast<double>(last - first) / total, 1e9 * total / (last - first),
                    static_cast<double>(senderNs) / total, static_cast<double>(receiverNs) / total,
                    latencies[(total - 1) / 2] / 1000., latencies[(total * 99 + 99) / 100 - 1] / 1000.,
                    static_cast<unsigned long long>(retries));
#endif
    }
};
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2 || argc == 2 + 1 + static_cast<int>(maxSenders));
    int cpus[maxSenders + 1];
    for (unsigned i = 0; i <= maxSenders; ++i) {
        cpus[i] = argc == 2 ? -1 : std::atoi(argv[i + 2]);
    }
    const unsigned r = std::atoi(argv[1]);
    dprint_verbose = -1;
    ExWatch owner("main");
    ExInitProcess(&owner, argv[0]);
    for (unsigned j = 0; j < 4; ++j) {
        const unsigned n = 1U << ((j + r) % 4);
        for (unsigned k = 0; k < 2; ++k) {
            const bool single = (k + r / 2) % 2 == 0;
            for (unsigned m = 0; m < 2; ++m) {
                const bool post = (m + r + j + k) % 2 == 0;
                Run(n, post, single, cpus).measure();
            }
        }
    }
    ExFiniProcess();
}
