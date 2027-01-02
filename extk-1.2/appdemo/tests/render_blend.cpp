/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Standalone C++17 row tests. The reference keeps each rounding step separate.
#include <exgl.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {
uint32 scale(uint32 p, uint32 a) noexcept
{
    uint32 result = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        const uint32 channel = (p >> shift) & 255U;
        result |= ((channel * a + 127U) / 255U) << shift;
    }
    return result;
}

uint32 over(uint32 s, uint32 d) noexcept
{
    const uint32 rest = scale(d, 255U - (s >> 24));
    uint32 result = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        const uint32 channel = ((s >> shift) & 255U) + ((rest >> shift) & 255U);
        result |= std::min(channel, 255U) << shift;
    }
    return result;
}

uint32 sample(uint32 n, uint32 a) noexcept
{
    // Each channel permutes the 256 byte values independently.
    const uint32 r = (n * 73U + 19U) & 255U;
    const uint32 g = (n * 197U + 241U) & 255U;
    const uint32 b = n & 255U;
    return scale(0xff000000U | (r << 16) | (g << 8) | b, a);
}

void check(const char* name, const uint32* got, const uint32* want, int count,
           int width, uint32 a, bool opaque)
{
    for (int i = 0; i < count; ++i) {
        if (got[i] == want[i]) continue;
        std::fprintf(stderr, "%s width=%d alpha=%u opaque=%d index=%d got=%08x want=%08x\n",
                     name, width, a, int(opaque), i, got[i], want[i]);
        std::abort();
    }
}

void exhaustive()
{
    alignas(16) uint32 src[256], dst[256], want[256];
    for (uint32 a = 0; a < 256; ++a) {
        for (uint32 s = 0; s < 256; ++s) {
            for (uint32 d = 0; d < 256; ++d) {
                src[d] = sample(s, 255);
                dst[d] = sample(d, 255);
                want[d] = over(scale(src[d], a), dst[d]);
            }
            const uint32 color = scale(src[0], a);
            uint32 fast[256];
            for (int d = 0; d < 256; ++d)
                fast[d] = exglOverPremultiplied(color, dst[d]);
            check("premultiplied", fast, want, 256, 256, a, true);
            exglBlendComposite(dst, src, 256, a, true);
            check("exhaustive", dst, want, 256, 256, a, true);
        }
    }
}

enum class Source { Opaque, Premultiplied, AlphaOnly };

void stress(Source source, uint32 a, int srcOffset, int dstOffset)
{
    const bool opaque = source == Source::Opaque;
    constexpr int count = 56;
    alignas(16) uint32 src[count], before[count], dst[count], want[count];
    for (uint32 i = 0; i < count; ++i) {
        const uint32 sa = opaque ? 255U : (i * 73U + a) & 255U;
        const uint32 da = (i * 47U + a * 13U) & 255U;
        // A separate alpha write can leave the original RGB above the new alpha.
        src[i] = source == Source::AlphaOnly
            ? (sa << 24) | (sample(i + 3U * a, 255) & 0x00ffffffU)
            : sample(i + 3U * a, sa);
        before[i] = sample(i * 11U + a, da);
    }

    const uint32* const s = src + srcOffset;
    uint32* const d = dst + dstOffset;
    for (int width = 0; width <= 35; ++width) {
        // Compare all words so any writes to the left/right guards also fail.
        std::copy_n(before, count, dst);
        std::copy_n(before, count, want);
        for (int i = 0; i < width; ++i)
            want[dstOffset+i] = over(scale(s[i], a), d[i]);
        exglBlendComposite(d, s, width, a, opaque);
        check("composite", dst, want, count, width, a, opaque);

        std::copy_n(before, count, dst);
        for (int i = 0; i < width; ++i) {
            const uint32 mixed = scale(s[i], 128) + scale(s[i+1], 127);
            want[dstOffset+i] = over(scale(mixed, a), d[i]);
        }
        exglBlendHalfPixel(d, s, width, a, opaque);
        check("halfPixel", dst, want, count, width, a, opaque);

        if (source != Source::Premultiplied) continue;
        const uint32 color = sample(a + srcOffset, a);
        std::copy_n(before, count, dst);
        for (int i = 0; i < width; ++i)
            want[dstOffset+i] = over(color, d[i]);
        exglBlendSolid(d, width, color);
        check("solid", dst, want, count, width, a, false);
    }
}
} // namespace

int main()
{
    exhaustive();
    for (uint32 a = 0; a <= 255; ++a) {
        for (int si = 4; si < 8; ++si) {
            for (int di = 4; di < 8; ++di) {
                stress(Source::Opaque, a, si, di);
                stress(Source::Premultiplied, a, si, di);
                stress(Source::AlphaOnly, a, si, di);
            }
        }
    }
    std::puts("EXGL blend PASS 256 opacities, widths 0..35, 16 alignments, "
              "256 x 65536 opaque channel pairs");
}
