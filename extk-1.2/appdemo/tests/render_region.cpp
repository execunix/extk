/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// From extk-1.2, compile with
// g++ -O2 -std=c++17 -pthread -Ilibex2 -DEX_RENDER_EXGL -DCOUNT_ALLOC appdemo/tests/render_region.cpp libex2/{exglregion,exregion,exgeomet}.cpp -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -o /tmp/render_region
// Run once with no argument and once each with "overflow" and "exhaust".
#include "watch_alloc.h"
#include <exregion.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

// Treat library assertions as test failures without linking the GUI.
void debug_print(int32, const char*, ...) { std::abort(); }

// A global widget may build a region before the application's main().
static struct Startup {
    ExRegion early{ExBox(0, 0, 1, 1)};
    Startup() { early.combine(ExBox(2, 0, 3, 1)); }
} startup;

static uint64 randomBits(uint64& seed)
{
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return seed;
}

static void setBits(ExRegion& region, uint64 bits)
{
    for (int i = 0; i < 64; ++i)
        if (bits & (uint64{1} << i))
            region.combine(ExBox(i % 8, i / 8, i % 8 + 1, i / 8 + 1));
}

static void check(const ExRegion& region, uint64 bits)
{
    assert(region.n_boxes <= region.size);
    for (int i = 0; i < 64; ++i)
        assert(region.contain(i % 8, i / 8) == ((bits >> i) & 1));
}

static void exercise(uint64 seed)
{
    for (int i = 0; i < 500; ++i) {
        const auto x = randomBits(seed), y = randomBits(seed);
        ExRegion a, b;
        setBits(a, x);
        setBits(b, y);
        ExRegion result(a);
        result.combine(b);
        check(result, x | y);
        result = a;
        result.subtract(b);
        check(result, x & ~y);
        result = a;
        result.intersect(b);
        check(result, x & y);
        result = a;
        result.x_or(b);
        check(result, x ^ y);
        result.subtract(result);
        assert(result.empty());
        assert(!exglRegionFailed());
    }
}

static void grid(bool overflow)
{
    ExRegion vertical, horizontal;
    for (int i = 0; i < (overflow ? 17 : 16); ++i)
        vertical.combine(ExBox(2 * i, 0, 2 * i + 1, 32));
    for (int i = 0; i < 16; ++i)
        horizontal.combine(ExBox(0, 2 * i, 34, 2 * i + 1));
    vertical.intersect(horizontal);
    assert(exglRegionFailed() == overflow);
    if (overflow) {
        assert(vertical.empty() && vertical.boxes == &vertical.extent);
    } else {
        assert(vertical.n_boxes == 256 && vertical.size >= 256);
        ExRegion copy(vertical);
        copy.intersect(vertical);
        assert(copy == vertical);
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x)
                assert(copy.contain(x, y) == !((x | y) & 1));
        copy.setRect(copy.boxes[2]);
        assert(copy == ExBox(4, 0, 5, 1) && copy.boxes == &copy.extent);
    }
}

static void exhaust()
{
    ExRegion regions[89];
    regions[0].setRect(ExBox(0, 0, 2, 2));
    regions[0].combine(ExBox(3, 0, 4, 2));
    for (int i = 1; i < 88; ++i) {
        regions[i] = regions[0];
        assert(regions[i] == regions[0]);
    }
    assert(!exglRegionFailed());
    regions[88] = regions[0];
    assert(exglRegionFailed() && regions[88].empty());
    for (int i = 0; i < 88; ++i)
        assert(regions[i].n_boxes == 2);
}

int main(int argc, char** argv)
{
    {
        ExRegion copy(startup.early);
        assert(copy == startup.early && copy.boxes != startup.early.boxes);
        startup.early.clear();
    }
    if (argc == 1) {
        std::thread threads[4];
        for (unsigned i = 0; i < 4; ++i)
            threads[i] = std::thread(exercise, i + 11U);
        for (auto& thread : threads)
            thread.join();
    }
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    if (argc == 1) {
        exercise(7);
        grid(false);
    } else if (std::strcmp(argv[1], "overflow") == 0) {
        grid(true);
    } else if (std::strcmp(argv[1], "exhaust") == 0) {
        exhaust();
    } else {
        return 2;
    }
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(watch_alloc::requests == 0 && watch_alloc::releases == 0);
    std::printf("alloc=0 free=0 ");
#endif
    std::printf("EXGL regions PASS %s\n", argc == 1 ? "stress" : argv[1]);
}
