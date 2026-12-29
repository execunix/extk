/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// From extk-1.2, compile with
// g++ -O2 -std=c++17 -pthread -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -DCOUNT_ALLOC appdemo/tests/render_region.cpp libex2/extk/{exregion,exgeomet}.cpp -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -o /tmp/render_region
// Run once with no argument and once each with "overflow" and "exhaust".
#include "watch_alloc.h"
#include <exregion.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <initializer_list>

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

static void checkShape(const ExRegion& region)
{
    ExBox bounds(0);
    for (int32 i = 0; i < region.n_boxes; ++i) {
        const ExBox& box = region.boxes[i];
        assert(box.valid());
        bounds.join(box);
        if (i) {
            const ExBox& prev = region.boxes[i - 1];
            if (prev.t == box.t)
                assert(prev.b == box.b && prev.r < box.l);
            else
                assert(prev.b <= box.t);
        }
    }
    if (!region.empty())
        assert(bounds == region.extent);
}

static void checkShrink(uint64 bits, int dx, int dy)
{
    ExRegion region;
    setBits(region, bits);
    region.shrink(dx, dy);
    checkShape(region);
    // Compute each destination pixel from its source neighborhood.
    for (int y = -3; y <= 10; ++y) {
        for (int x = -3; x <= 10; ++x) {
            bool column = dy >= 0;
            for (int sy = y - std::abs(dy); sy <= y + std::abs(dy); ++sy) {
                bool row = dx >= 0;
                for (int sx = x - std::abs(dx); sx <= x + std::abs(dx); ++sx) {
                    const bool on = sx >= 0 && sx < 8 && sy >= 0 && sy < 8 &&
                                    ((bits >> (sy * 8 + sx)) & 1);
                    row = dx < 0 ? row || on : row && on;
                }
                column = dy < 0 ? column || row : column && row;
            }
            assert(region.contain(x, y) == column);
        }
    }
}

static void boundaries()
{
    ExRegion::Storage<1> storage;
    ExRegion one;
    assert(one.bindStorage(storage));
    one.setRect(ExBox(0, 0, 4, 4));
    ExRegion split(ExBox(-1, 0, 4, 2));
    split.combine(ExBox(0, 2, 5, 4));
    one.intersect(split);
    assert(!one.overflowed() && one == ExBox(0, 0, 4, 4));
    assert(split.contain(ExBox(0, 1, 4, 3)) == Ex_OverlapIn);
    assert(split.contain(ExBox(-1, 1, 4, 3)) == Ex_OverlapPart);
    assert(split.contain(ExBox(4, 0, 5, 2)) == Ex_OverlapOut);
    one.combine(one);
    one.intersect(one);
    assert(one == ExBox(0, 0, 4, 4));
    one.x_or(one);
    assert(one.empty() && !one.overflowed());

    ExRegion clipped(ExBox(INT32_MAX - 4, 0, INT32_MAX, 1));
    clipped.combine(ExBox(INT32_MAX - 4, 1, INT32_MAX - 1, 2));
    clipped.move(1, 0);
    assert(clipped == ExBox(INT32_MAX - 3, 0, INT32_MAX, 2));
    clipped.move(3, 0);
    assert(clipped.empty());
    clipped.setRect(ExBox(INT32_MIN, -1, INT32_MAX, 1));
    assert(clipped.contain(INT32_MAX - 1, 0) && !clipped.contain(INT32_MAX, 0));
    clipped.shrink(INT32_MAX, 0);
    assert(clipped == ExBox(-1, -1, 0, 1));
    clipped.shrink(INT32_MIN, 0);
    assert(clipped == ExBox(INT32_MIN, -1, INT32_MAX, 1));

    ExRegion strips(ExBox(-2, 0, 0, 2));
    strips.combine(ExBox(1, 0, 3, 2));
    const ExSpan input[] = {{-4, -1, 20}, {-4, 0, 6}, {0, 1, 1}, {-2, 2, 5}};
    for (bool sorted : {false, true}) {
        struct Output {
            int count = 0;
            ExSpan spans[2];
        } output;
        strips.enumSpansintersect(input, 4, sorted, [](ExSpan* span, void* data) {
            auto& out = *static_cast<Output*>(data);
            assert(out.count < 2);
            out.spans[out.count++] = *span;
        }, &output);
        assert(output.count == 2);
        assert(output.spans[0].x == -2 && output.spans[0].y == 0 && output.spans[0].w == 2);
        assert(output.spans[1].x == 1 && output.spans[1].y == 0 && output.spans[1].w == 1);
    }
    uint64 seed = 7;
    for (int x = -2; x <= 2; ++x)
        for (int y = -2; y <= 2; ++y)
            checkShrink(randomBits(seed), x, y);
}

static void check(const ExRegion& region, uint64 bits)
{
    assert(region.n_boxes <= region.size);
    checkShape(region);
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
        assert(!ExRegion::poolFailed());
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
    assert(ExRegion::poolFailed() == overflow);
    assert(vertical.overflowed() == overflow);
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
    assert(!ExRegion::poolFailed());
    regions[88] = regions[0];
    assert(ExRegion::poolFailed() && regions[88].empty() && regions[88].overflowed());
    regions[87].clear();
    regions[88].clear();
    regions[88] = regions[0];
    assert(!regions[88].overflowed() && regions[88] == regions[0]);
    for (int i = 0; i < 87; ++i)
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
        boundaries();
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
