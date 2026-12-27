/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "testcase.h"
#ifdef COUNT_ALLOC
#include "../../appdemo/tests/watch_alloc.h"
#endif

namespace core {

void Stats::sample(uint64 usec) noexcept {
    if (!samples || usec < low) low = usec;
    if (usec > high) high = usec;
    total += usec;
    ++samples;
    size_t base = 0;
    while (usec >= 32) {
        base += 16;
        usec >>= 1;
    }
    ++bins[base + usec];
}

uint64 Stats::p99() const noexcept {
    if (!samples) return 0;
    uint64 rank = samples - samples / 100;
    for (size_t i = 0; i < bins.size(); ++i) {
        if (rank <= bins[i]) {
            if (i < 32) return i;
            const uint64 upper = ((17ULL + (i % 16)) << (i / 16 - 1)) - 1;
            return upper < high ? upper : high;
        }
        rank -= bins[i];
    }
    return high;
}

void startAllocations() noexcept {
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
}

void stopAllocations(Stats& stats) noexcept {
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    stats.measured = true;
    stats.allocations += watch_alloc::requests.load();
    stats.frees += watch_alloc::releases.load();
#else
    (void)stats;
#endif
}

} // namespace core
