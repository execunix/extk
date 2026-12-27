/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifdef EX_RENDER_EXGL
#include "exglregion.h"
#include "exregion.h"
#include <atomic>
#include <cstdint>
#ifdef _MSC_VER
#include <intrin.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace {
std::atomic<bool> failed{false};

void fail() noexcept
{
    if (!failed.exchange(true, std::memory_order_acq_rel)) {
        constexpr char message[] = "EXGL region capacity exceeded, presentation disabled\n";
#ifdef _MSC_VER
        const auto written = ::_write(2, message, sizeof(message) - 1);
#else
        const auto written = ::write(STDERR_FILENO, message, sizeof(message) - 1);
#endif
        (void)written;
    }
}

template<int Count, int Width>
struct Blocks {
    static_assert(Count > 0 && Count <= 64);
    static_assert(std::atomic<uint64>::is_always_lock_free);
    ExBox boxes[Count][Width];
    std::atomic<uint64> used{0};

    ExBox* take(int32 minimum, int32& capacity) noexcept
    {
        if (minimum > Width)
            return nullptr;
        constexpr uint64 mask = UINT64_MAX >> (64 - Count);
        uint64 state = used.load(std::memory_order_relaxed);
        while (state != mask) {
#ifdef _MSC_VER
            unsigned long slot;
            _BitScanForward64(&slot, ~state & mask);
#else
            const unsigned slot = __builtin_ctzll(~state & mask);
#endif
            if (used.compare_exchange_weak(state, state | (uint64{1} << slot),
                                           std::memory_order_acquire,
                                           std::memory_order_relaxed)) {
                capacity = Width;
                return boxes[slot];
            }
        }
        return nullptr;
    }

    bool put(ExBox* ptr) noexcept
    {
        const auto offset = reinterpret_cast<std::uintptr_t>(ptr) -
                            reinterpret_cast<std::uintptr_t>(boxes);
        if (offset >= sizeof(boxes) || offset % sizeof(boxes[0]) != 0)
            return false;
        const uint64 bit = uint64{1} << (offset / sizeof(boxes[0]));
        return (used.fetch_and(~bit, std::memory_order_release) & bit) != 0;
    }
};

struct Storage {
    Blocks<64, 12> small;
    Blocks<16, 64> medium;
    Blocks<8, 256> large;
};

Storage& storage() noexcept
{
    // Static storage, initialized before its first use even when that use
    // comes from a global widget constructor in another translation unit.
    static Storage pool;
    return pool;
}
} // namespace

bool exglRegionFailed() noexcept
{
    return failed.load(std::memory_order_acquire);
}

namespace ExGlRegionStorage {
ExBox* acquire(int32 minimum, int32& capacity) noexcept
{
    if (!exglRegionFailed()) {
        auto& pool = storage();
        if (auto* p = pool.small.take(minimum, capacity)) return p;
        if (auto* p = pool.medium.take(minimum, capacity)) return p;
        if (auto* p = pool.large.take(minimum, capacity)) return p;
        fail();
    }
    return nullptr;
}

void release(ExBox* ptr) noexcept
{
    auto& pool = storage();
    if (!pool.small.put(ptr) && !pool.medium.put(ptr) && !pool.large.put(ptr))
        fail();
}

bool grow(ExRegion& region) noexcept
{
    // Called before each band's next write at full capacity. Leave the
    // existing prefix valid for coalescing if the whole operation must fail.
    ExBox* next = acquire(region.n_boxes + 1, region.size);
    if (!next)
        return false;
    for (int32 i = 0; i < region.n_boxes; ++i)
        next[i] = region.boxes[i];
    release(region.boxes);
    region.boxes = next;
    return true;
}
} // namespace ExGlRegionStorage
#endif
