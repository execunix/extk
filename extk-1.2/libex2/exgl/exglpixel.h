/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglpixel_h__
#define __exglpixel_h__
#include "extypes.h"
#include <algorithm>

inline uint32 exglArgb(double r, double g, double b, double a) noexcept {
    // Quantize solid colors to 16 bits before storing the high byte.
    if (!(a > 0.)) return 0;
    a = std::min(1., a);
    const auto channel = [](double v) {
        if (!(v > 0.)) return 0U;
        return uint32(std::clamp(v, 0., 1.)*65535. + .5) >> 8;
    };
    return (channel(a) << 24) | (channel(std::min(r, 1.)*a) << 16) |
           (channel(std::min(g, 1.)*a) << 8) | channel(std::min(b, 1.)*a);
}

// Two independent 8-bit products per word, rounded division by 255.
inline uint32 exglScale(uint32 p, uint32 a) noexcept {
    constexpr uint32 mask = 0x00ff00ffU;
    uint32 rb = (p & mask) * a + 0x00800080U;
    uint32 ag = ((p >> 8) & mask) * a + 0x00800080U;
    rb += (rb >> 8) & mask;
    ag += (ag >> 8) & mask;
    return ((rb >> 8) & mask) | (ag & 0xff00ff00U);
}

// An independent alpha write can leave RGB above alpha. Saturate each
// channel so that an overflowing color never carries into the next byte.
template<class Word>
inline Word exglAddSaturated(Word a, Word b) noexcept {
    const auto pair = [](Word x, Word y) {
        constexpr Word mask = Word(0x00ff00ff00ff00ffULL);
        const Word sum = (x & mask) + (y & mask);
        const Word carry = (sum >> 8) & Word(0x0001000100010001ULL);
        return (sum & mask) | (carry * 255U);
    };
    return pair(a, b) | (pair(a >> 8, b >> 8) << 8);
}

// With premultiplied source channels <= A, the destination contributes
// at most 255 - A per channel, so no byte can carry into the next one.
inline uint32 exglOverPremultiplied(uint32 src, uint32 dst) noexcept {
    return src + exglScale(dst, 255U - (src >> 24));
}

inline uint32 exglOver(uint32 src, uint32 dst) noexcept {
    return exglAddSaturated(src, exglScale(dst, 255U - (src >> 24)));
}

#endif//__exglpixel_h__
