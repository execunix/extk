/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __testcase_h__
#define __testcase_h__

#include <excu2.h>
#include <array>
#include <atomic>
#include <string>
#include <string_view>
#include "protocol.h"

namespace core {

enum class Role { Self, Server, Client };

struct Options {
    std::string test, path;
    std::string host = "127.0.0.1";
    Role role = Role::Self;
    uint32 port = 5000, baud = 115200;
    uint32 count = 100, size = 256, interval = 0, timeout = 3000;
    uint32 window = 1, reconnect = 0, delay = 0, skipEvery = 0, disconnect = 0;
    uint32 workers = 0, timers = 1;
    uint64 deadline = 0;
    bool consoleTcp = false;
};

// Count only connected sockets. Reserve separate IoMux slots for the
// listener, the wake event and Linux epoll's fallback timerfd.
struct WatchNet final : ExWatch {
    static constexpr size_t MaxTcpPeers = 16;
    static constexpr size_t IoCapacity = 64;
    static_assert(MaxTcpPeers + 3 <= IoCapacity);

    WatchNet() noexcept : ExWatch("Net") {}
};

struct Stats {
    uint64 tx = 0, rx = 0, txBytes = 0, rxBytes = 0;
    uint64 timeouts = 0, errors = 0, duplicates = 0, gaps = 0, reconnects = 0;
    uint64 overflows = 0, peakPending = 0, postFailures = 0;
    uint64 allocations = 0, frees = 0;
    bool measured = false;
    uint64 samples = 0, low = 0, high = 0;
    long double total = 0;
    // 16 sub-buckets per power of two, bounded even during soak tests.
    std::array<uint64, 1024> bins{};
    void sample(uint64 usec) noexcept;
    uint64 p99() const noexcept;
};

void startAllocations() noexcept;
void stopAllocations(Stats& stats) noexcept;

enum class Result { Running, Passed, Failed, Skipped, Stopped };

struct Run {
    ExWatch& watch;
    const Options& opt;
    Stats& stats;
    const uint64 started = measurementTick();
    // Diagnostics are string literals, including failures during measurement.
    std::string_view detail;
    Result result = Result::Running;
    int error = 0;
    // Only the owning watch updates these. Zero size means no settings.
    // A nonzero window enables stress mode, where zero rate means unlimited.
    uint32 targetPps = 0, expectedSize = 0, trafficWindow = 0;

    Run(ExWatch& owner, const Options& options, Stats& counters)
        : watch(owner), opt(options), stats(counters) {}
    bool done() const noexcept { return result != Result::Running; }
    void process();
    void pass();
    void fail(const char* why, int code = 0);
    void skip(const char* why);
    bool checkControl();
    bool cancelled();
private:
    uint64 remaining() const noexcept;
    uint32 checkDeadline(ExTimer*, ExCbInfo*);
    uint32 poll(ExTimer*, ExCbInfo*);
};

void runWatch(Run& r);
void runStream(Run& r);
void runNetwork(Run& r);
void runDevice(Run& r);

} // namespace core

#endif//__testcase_h__
