/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <eximage.h>
#include <exglbitmap.h>
#include <cassert>
#include <cstdio>
#include <type_traits>
#ifdef COUNT_ALLOC
#include "render_alloc.h"
#endif

static_assert(!std::is_copy_constructible_v<ExImage> && !std::is_copy_assignable_v<ExImage>);
static_assert(!std::is_move_constructible_v<ExImage> && !std::is_move_assignable_v<ExImage>);
static_assert(Ex1555to8888(0x8000U) == 0xff000000U);
static_assert(ExAlphaValue1555(0x8000U) == 255 && ExAlphaValue1555(0x7fffU) == 0);
static_assert(ExAAverageColor(0xff0103ffU, 0x010301ffU) == 0x800202ffU);
static_assert(ExAverageColor(0xffffffffU, 0xffffffffU) == 0xffffffU);
static_assert(_ExSWAPARGB(0x12345678U) == 0x12785634U);

static uint32 over(uint32 s, uint32 d)
{
    uint32 result = 0;
    for (int k = 0; k < 32; k += 8) {
        const uint32 part = (((d >> k) & 255) * (255 - (s >> 24)) + 127) / 255;
        result |= std::min(255U, part + ((s >> k) & 255)) << k;
    }
    return result;
}

static void testPremultiply()
{
    alignas(16) uint32 row[258];
    for (uint32 a = 0; a < 256; ++a) {
        for (uint32 x = 0; x < 258; ++x)
            row[x] = (a << 24) | ((x & 255) * 0x010101U);
        ExGlBitmapOp::premultiply({ reinterpret_cast<uint8*>(row), 257, 1, sizeof(row) });
        for (uint32 x = 0; x < 257; ++x)
            assert(row[x] == ((a << 24) | (((x & 255) * a + 127) / 255 * 0x010101U)));
        assert(row[257] == ((a << 24) | 0x010101U));
    }
}

static void testBoxes(ExImage& dst)
{
    constexpr uint32 base = 0x20123456U;
    constexpr uint32 fg = 0x80876543U;
    const ExBox left(-9, 0, -1, 3), below(0, 5, 2, 6), right(8, 0, 12, 3);
    const ExBox partially(-5, -2, 3, 3), pixel(2, 2, 3, 3);
    auto* d = reinterpret_cast<uint32*>(dst.bits);
    std::fill_n(d, 9 * 4, base);
    for (const auto& box : { left, below, right }) {
        dst.drawBox(&box, fg);
        dst.fillBox(&box, fg);
        for (int i = 0; i < 36; ++i) assert(d[i] == base);
        dst.fillBoxEx(&box, fg, base);
        dst.fillBoxAlphaEx(&box, 0xff, 0x20);
        dst.fillBoxRgbEx(&box, 0, 0x123456);
        for (int i = 0; i < 36; ++i) assert(d[i] == base);
    }
    dst.drawBox(&partially, fg);
    assert(d[0] == fg && d[10] == base && d[20] == fg && d[21] == base);
    dst.fillBoxEx(&pixel, fg, 0);
    assert(d[20] == fg && !d[0] && !d[21]);
    dst.fillBox(&pixel, 0x40000000U);
    assert(d[20] == 0xc0000000U);
    dst.fillBoxAlpha(nullptr, 0x30);
    dst.fillBoxRgb(&pixel, 0xff123456U);
    assert(d[20] == 0x30123456U && d[0] == 0x30000000U);
    dst.fillBoxRgbEx(&pixel, 1, 2);
    dst.fillBoxAlphaEx(&pixel, 0xaa, 0xbb);
    assert(d[20] == 0xaa000001U && d[0] == 0xbb000002U);
    dst.fillBoxEx(nullptr, 0, base);
    for (int i = 0; i < 36; ++i) assert(d[i] == base);
}

static void testBlits(ExImage& dst, ExImage& src)
{
    constexpr uint32 base = 0xff010203U;
    auto* d = reinterpret_cast<uint32*>(dst.bits);
    auto* s = reinterpret_cast<uint32*>(src.bits);
    for (int kind = 0; kind < 5; ++kind) {
        for (int i = 0; i < 44; ++i) {
            const uint32 p = 0xff000000U | uint32(i);
            switch (kind) {
            case 0: s[i] = 0; break;
            case 1: s[i] = p; break;
            case 2: s[i] = i % 2 ? p : 0; break;
            case 3: s[i] = uint32(i) * 0x05030102U; break;
            default: s[i] = 0x00fffeffU; break;
            }
        }
        exglMarkReadOnly(src);
        for (int shift = -8; shift <= 8; ++shift) {
            std::fill_n(d, 36, base);
            dst.blitAlphaOver(shift, -1, 9, 5, &src, -1, 0);
            for (int y = 0; y < 4; ++y) {
                for (int x = 0; x < 9; ++x) {
                    const int sx = x - shift - 1;
                    const uint32 wanted = x < 7 && y < 3 && sx >= 0 && sx < 7 ?
                        over(s[(y + 1) * 11 + sx], base) : base;
                    assert(d[y * 9 + x] == wanted);
                }
            }
        }
    }
    src.fillBoxEx(nullptr, 0, 0xff123456U);
    exglMarkReadOnly(src);
    src.fillBoxAlpha(nullptr, 0x80);
    std::fill_n(d, 36, base);
    dst.blitAlphaOver(0, 0, 7, 4, &src, 0, 0);
    assert(d[0] == over(0x80123456U, base));
    dst.blitRgb(1, 0, 1, 1, &src, 0, 0);
    d[2] = base;
    dst.blitAlpha(2, 0, 1, 1, &src, 0, 0);
    assert(d[1] == 0x80123456U && d[2] == 0x80010203U);
    dst.blit(0, 0, INT32_MAX, INT32_MAX, &src, 0, 0);
    dst.blit(INT32_MAX, INT32_MIN, 4, 2, &src, INT32_MIN, INT32_MAX);
    dst.blit(0, 0, 0, -1, &src, 0, 0);
    for (int i = 0; i < 36; ++i) assert(d[i] == (i % 9 < 7 ? 0x80123456U : base));
}

static uint32 at(const ExImage& image, int x, int y)
{
    uint32 value = 0;
    assert(image.getPixel(x, y, value));
    return value;
}

static void testColor(ExImage& dst)
{
    auto* data = reinterpret_cast<uint32*>(dst.bits);
    std::fill_n(data, 36, 0xfeedbeefU);
    assert(dst.fill(0xff000000U));
    exglMarkReadOnly(dst);
    assert(dst.flags & ExGlBitmapOp::Opaque);
    assert(dst.setPixel(0, 0, 0x80800000U));
    assert(!(dst.flags & ExGlBitmapOp::AlphaMask));
    assert(dst.setPixel(1, 0, 0xffff0000U));
    uint32 unchanged = 42;
    assert(!dst.getPixel(-1, 0, unchanged) && unchanged == 42);
    assert(!dst.setPixel(7, 0, 0) && !dst.setPixel(6, 4, 0));
    assert(dst.makeTrans(0xff0000) && !at(dst, 0, 0) && !at(dst, 1, 0));
    assert(at(dst, 2, 0) == 0xff000000U && dst.makeTrans(0) && !at(dst, 2, 0));
    assert(dst.fill(0x80804020U));
    assert(dst.invert() && at(dst, 6, 3) == 0x80004060U);
    assert(dst.invert() && dst.grayscale());
    const uint32 gray = ExGrayValue(0x80804020U);
    assert(at(dst, 6, 3) == (0x80000000U | gray * 0x010101U));
    assert(dst.fill(0xff804020U) && dst.makeGhost());
    assert(at(dst, 0, 0) == 0x80402010U);
    for (unsigned a = 0; a < 256; ++a) {
        assert(dst.fill(0x80402010U) && dst.applyOpacity(static_cast<uint8>(a)));
        uint32 expected = 0;
        for (int k = 0; k < 32; k += 8)
            expected |= ((((0x80402010U >> k) & 255) * a + 127) / 255) << k;
        assert(at(dst, 6, 3) == expected);
    }
    for (int y = 0; y < 4; ++y)
        assert(data[9 * y + 7] == 0xfeedbeefU && data[9 * y + 8] == 0xfeedbeefU);
}

static void testGeometry(ExImage& dst, ExImage& src)
{
    auto* data = reinterpret_cast<uint32*>(dst.bits);
    std::fill_n(data, 36, 0xfeedbeefU);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 7; ++x)
            assert(src.setPixel(x, y, 0xff000000U + 10 * y + x));

    for (int w = 1; w <= 7; ++w) {
        for (int h = 1; h <= 4; ++h) {
            dst.width = w;
            dst.height = h;
            for (int n = 1; n <= 7; ++n) {
                const ExBox crop(7 - n, 1, 7, 4);
                assert(dst.scaleFrom(src, &crop));
                for (int y = 0; y < h; ++y) {
                    for (int x = 0; x < w; ++x) {
                        const int sx = crop.l + (2 * x + 1) * n / (2 * w);
                        const int sy = 1 + (2 * y + 1) * 3 / (2 * h);
                        assert(at(dst, x, y) == at(src, sx, sy));
                    }
                }
            }
        }
    }
    assert(dst.scaleFrom(src) && dst.flip(true, false));
    assert(at(dst, 0, 3) == at(src, 6, 3));
    assert(dst.flip(false, true) && at(dst, 0, 0) == at(src, 6, 3));
    assert(dst.flip(true, true) && at(dst, 0, 0) == at(src, 0, 0));
    assert(dst.rotateFrom(src, 180) && at(dst, 6, 3) == at(src, 0, 0));
    const ExBox outside(INT32_MIN, 0, INT32_MAX, 4);
    assert(!dst.scaleFrom(src, &outside) && !dst.scaleFrom(dst));
    assert(!dst.rotateFrom(src, 90) && !dst.rotateFrom(src, 45) && !dst.rotateFrom(dst, 0));
    assert(at(dst, 6, 3) == at(src, 0, 0));
    for (int y = 0; y < 4; ++y)
        assert(data[9 * y + 7] == 0xfeedbeefU && data[9 * y + 8] == 0xfeedbeefU);

    src.width = 3;
    src.height = 2;
    dst.width = 2;
    dst.height = 3;
    for (const int angle : { 90, -90 }) {
        assert(dst.rotateFrom(src, angle));
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 2; ++x)
                assert(at(dst, x, y) == (angle == 90 ? at(src, y, 1 - x) : at(src, 2 - y, x)));
    }
}

int main()
{
    ExImage dst, src, unsupported;
    assert(!dst.fill(0) && !dst.makeGhost() && !dst.flip(true, true));
    assert(unsupported.init(4, 3, Ex_IMAGE_DIRECT_565));
    assert(!unsupported.setPixel(0, 0, 0) && !unsupported.invert() && !unsupported.makeTrans(0));
    assert(dst.init(9, 4, Ex_IMAGE_DIRECT_8888) && src.init(11, 4, Ex_IMAGE_DIRECT_8888));
    // Same visible rectangle, different reserved row strides.
    dst.width = src.width = 7;
#ifdef COUNT_ALLOC
    counting = true;
#endif
    testPremultiply();
    testBoxes(dst);
    testBlits(dst, src);
    testColor(dst);
    testGeometry(dst, src);
#ifdef COUNT_ALLOC
    counting = false;
    assert(!allocations && !releases);
#endif
    puts("Bitmap operations passed");
}
