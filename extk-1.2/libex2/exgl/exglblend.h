/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglblend_h__
#define __exglblend_h__

#include "exglpixel.h"
#include <algorithm>
#include <cstring>

#if defined(EXGL_REQUIRE_NEON) && (defined(EXGL_SCALAR) || !defined(__ARM_NEON))
#error "EXGL_SIMD=neon requires a NEON-enabled ARM toolchain and target flags"
#endif
#if !defined(EXGL_SCALAR) && defined(__ARM_NEON)
#include <arm_neon.h>
#elif !defined(EXGL_SCALAR) && (defined(__SSE2__) || defined(_M_X64))
#include <emmintrin.h>
#endif

// Internal row kernels. Both buffers contain premultiplied native ARGB32.
// A row is clipped by the caller. Source and destination must be disjoint.

// Exact round(v*64/255) for 0 <= v <= 255 is (v+2)/4. Shift first
// to avoid carries between bytes. The complementary weight is 191.
inline uint32 exglBlendQuarter(uint32 v) noexcept {
    return ((v >> 2) & 0x3f3f3f3fU) + ((v >> 1) & 0x01010101U);
}

// round(v*127/255) == floor(v/2), including the endpoints 0 and 255.
inline uint32 exglBlendHalfDown(uint32 v) noexcept {
    return (v >> 1) & 0x7f7f7f7fU;
}

// Evaluate each block before storing it. Compilers can group independent
// pixels even for a runtime width. The last 0..3 pixels never overread.
template<class Pixel>
inline void exglBlendSpan(uint32* dst, int n, Pixel pixel) noexcept {
    int i = 0;
    for (; i <= n - 4; i += 4) {
        const uint32 p0 = pixel(i);
        const uint32 p1 = pixel(i+1);
        const uint32 p2 = pixel(i+2);
        const uint32 p3 = pixel(i+3);
        dst[i] = p0;
        dst[i+1] = p1;
        dst[i+2] = p2;
        dst[i+3] = p3;
    }
    for (; i < n; ++i) dst[i] = pixel(i);
}

#if defined(EXGL_PACKED)
// Scalar C++ for machines with efficient 64-bit integer arithmetic. Two
// adjacent ARGB32 pixels may only be 4-byte aligned, even in a wide row.
inline uint64 exglBlendLoadPair(const uint32* p) noexcept {
    uint64 value;
    std::memcpy(&value, p, sizeof(value));
    return value;
}

inline void exglBlendStorePair(uint32* p, uint64 value) noexcept {
    std::memcpy(p, &value, sizeof(value));
}

constexpr uint64 ExglBlendLaneMask = 0x00ff00ff00ff00ffULL;

// Four independent products. The high byte of each 16-bit lane is
// round(channel * weight / 255). 65025 + 128 + 254 fits in a lane.
inline uint64 exglBlendProducts(uint64 lanes, uint32 weight) noexcept {
    const uint64 t = lanes * weight + 0x0080008000800080ULL;
    return t + ((t >> 8) & ExglBlendLaneMask);
}

inline uint64 exglBlendScalePair(uint64 pixels, uint32 weight) noexcept {
    const uint64 rb = exglBlendProducts(pixels & ExglBlendLaneMask, weight);
    const uint64 ag = exglBlendProducts((pixels >> 8) & ExglBlendLaneMask, weight);
    return ((rb >> 8) & ExglBlendLaneMask) | (ag & ~ExglBlendLaneMask);
}

// A variable source alpha requires a distinct destination weight for
// each pixel. Put B, R, G, A in separate lanes of one integer.
inline uint32 exglBlendScalePixel(uint32 p, uint32 weight) noexcept {
    const uint64 lanes = (p | (uint64(p) << 24)) & ExglBlendLaneMask;
    const uint64 result = (exglBlendProducts(lanes, weight) >> 8) & ExglBlendLaneMask;
    return uint32(result | (result >> 24));
}

inline void exglBlendPackedRow(uint32* d, const uint32* src, int n, uint32 alpha, bool opaque) noexcept {
    int i = 0;
    if (opaque) {
        const auto mix = [=](int x) {
            return exglBlendScalePair(exglBlendLoadPair(src+x), alpha) + exglBlendScalePair(exglBlendLoadPair(d+x), 255-alpha);
        };
        for (; i <= n-8; i += 8) {
            const uint64 a = mix(i);
            const uint64 b = mix(i+2);
            const uint64 c = mix(i+4);
            const uint64 e = mix(i+6);
            exglBlendStorePair(d+i, a);
            exglBlendStorePair(d+i+2, b);
            exglBlendStorePair(d+i+4, c);
            exglBlendStorePair(d+i+6, e);
        }
        for (; i <= n-2; i += 2) exglBlendStorePair(d+i, mix(i));
    } else {
        for (; i <= n-2; i += 2) {
            const uint64 p = exglBlendScalePair(exglBlendLoadPair(src+i), alpha);
            const uint64 q = exglBlendLoadPair(d+i);
            const uint32 lo = exglBlendScalePixel(uint32(q), 255-(uint32(p) >> 24));
            const uint32 hi = exglBlendScalePixel(uint32(q >> 32), 255-uint32(p >> 56));
            exglBlendStorePair(d+i, exglAddSaturated(p, lo | (uint64(hi) << 32)));
        }
    }
    if (i < n) d[i] = exglOver(exglScale(src[i], alpha), d[i]);
}
#endif

#if !defined(EXGL_SCALAR) && defined(__ARM_NEON)
inline uint8x16_t exglBlendLoad(const uint32* p) noexcept {
    return vreinterpretq_u8_u32(vld1q_u32(p));
}
inline void exglBlendStore(uint32* p, uint8x16_t bytes) noexcept {
    vst1q_u32(p, vreinterpretq_u32_u8(bytes));
}

// Rounded division by 255 with a 16-bit product. The maximum intermediate
// (65025 + 254 + 128) fits in each lane.
inline uint8x8_t exglBlendScale8(uint8x8_t p, uint8x8_t w) noexcept {
    const uint16x8_t t = vmull_u8(p, w);
    return vrshrn_n_u16(vrsraq_n_u16(t, t, 8), 8);
}
inline uint8x16_t exglBlendScale(uint8x16_t p, uint8x16_t w) noexcept {
    return vcombine_u8(exglBlendScale8(vget_low_u8(p), vget_low_u8(w)),
                       exglBlendScale8(vget_high_u8(p), vget_high_u8(w)));
}
inline uint8x16_t exglBlendOver(uint8x16_t p, uint8x16_t q) noexcept {
    const uint32x4_t a = vshrq_n_u32(vreinterpretq_u32_u8(p), 24);
    const auto inverse = vmvnq_u8(vreinterpretq_u8_u32(vmulq_n_u32(a, 0x01010101U)));
    return vqaddq_u8(p, exglBlendScale(q, inverse));
}

// Four source pixels, optionally filtered from two adjacent samples. At
// opacity 191, v - round(v/4) retains the original per-term rounding.
template<bool Filter, class Mix>
inline void exglBlendNeonSpan(uint32* dst, const uint32* src, int n, Mix mix) noexcept {
    for (int i = 0; i < n; i += 4) {
        auto p = exglBlendLoad(src+i);
        if constexpr (Filter) {
            const auto next = exglBlendLoad(src+i+1);
            p = vsraq_n_u8(vsubq_u8(p, vshrq_n_u8(p, 1)), next, 1);
        }
        exglBlendStore(dst+i, mix(p, exglBlendLoad(dst+i)));
    }
}

// Dispatch once per row. GCC -O2 can otherwise retain the alpha tests
// and even an unused wide multiply inside each four-pixel iteration.
template<bool Filter>
inline void exglBlendNeonRow(uint32* d, const uint32* s, int n, uint32 alpha, bool opaque) noexcept {
    const auto weight = vdupq_n_u8(uint8(alpha));
    if (opaque) {
        if (alpha == 191) {
            exglBlendNeonSpan<Filter>(d, s, n, [](uint8x16_t p, uint8x16_t q) {
                return vrsraq_n_u8(vsubq_u8(p, vrshrq_n_u8(p, 2)), q, 2);
            });
        } else if (alpha == 128) {
            exglBlendNeonSpan<Filter>(d, s, n, [](uint8x16_t p, uint8x16_t q) {
                return vsraq_n_u8(vsubq_u8(p, vshrq_n_u8(p, 1)), q, 1);
            });
        } else {
            const auto inverse = vmvnq_u8(weight);
            exglBlendNeonSpan<Filter>(d, s, n, [=](uint8x16_t p, uint8x16_t q) {
                return vaddq_u8(exglBlendScale(p, weight), exglBlendScale(q, inverse));
            });
        }
    } else if (alpha == 191) {
        exglBlendNeonSpan<Filter>(d, s, n, [](uint8x16_t p, uint8x16_t q) {
            return exglBlendOver(vsubq_u8(p, vrshrq_n_u8(p, 2)), q);
        });
    } else if (alpha == 255) {
        exglBlendNeonSpan<Filter>(d, s, n, exglBlendOver);
    } else {
        exglBlendNeonSpan<Filter>(d, s, n, [=](uint8x16_t p, uint8x16_t q) {
            return exglBlendOver(exglBlendScale(p, weight), q);
        });
    }
}
#elif !defined(EXGL_SCALAR) && defined(__SSE2__)
inline __m128i exglBlendScale8(__m128i p, __m128i weight) noexcept {
    const __m128i t = _mm_add_epi16(_mm_mullo_epi16(p, weight), _mm_set1_epi16(128));
    return _mm_mulhi_epu16(t, _mm_set1_epi16(257));
}
#endif

inline void exglBlendSolid(uint32* d, int n, uint32 p) noexcept {
    if (n <= 0 || !p) return;
    if (p >= 0xff000000U) {
#if !defined(EXGL_SCALAR) && defined(__ARM_NEON)
        const auto block = vdupq_n_u32(p);
        const auto write4 = [block](uint32* dst) { vst1q_u32(dst, block); };
#elif !defined(EXGL_SCALAR) && (defined(__SSE2__) || defined(_M_X64))
        const auto block = _mm_set1_epi32(static_cast<int>(p));
        const auto write4 = [block](uint32* dst) {
            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst), block);
        };
#endif
#if !defined(EXGL_SCALAR) && (defined(__ARM_NEON) || defined(__SSE2__) || defined(_M_X64))
        // Damage spans need not start on a vector boundary.
        while (n >= 16) {
            write4(d);
            write4(d + 4);
            write4(d + 8);
            write4(d + 12);
            d += 16;
            n -= 16;
        }
        while (n >= 4) {
            write4(d);
            d += 4;
            n -= 4;
        }
#endif
        std::fill_n(d, n, p);
        return;
    }
    const uint32 rest = 255U - (p >> 24);
    int i = 0;
#if !defined(EXGL_SCALAR) && defined(__ARM_NEON)
    const auto inverse = vdupq_n_u8(uint8(rest));
    const auto source = vreinterpretq_u8_u32(vdupq_n_u32(p));
    for (; i <= n-4; i += 4) {
        const auto q = exglBlendLoad(d+i);
        exglBlendStore(d+i, vaddq_u8(source, rest == 127 ? vshrq_n_u8(q, 1) : exglBlendScale(q, inverse)));
    }
#elif !defined(EXGL_SCALAR) && defined(__SSE2__)
    const auto inverse = _mm_set1_epi16(short(rest));
    const auto source = _mm_set1_epi32(int(p));
    const auto zero = _mm_setzero_si128();
    for (; i <= n-4; i += 4) {
        const auto q = _mm_loadu_si128(reinterpret_cast<const __m128i*>(d+i));
        const auto lo = exglBlendScale8(_mm_unpacklo_epi8(q, zero), inverse);
        const auto hi = exglBlendScale8(_mm_unpackhi_epi8(q, zero), inverse);
        const auto result = _mm_adds_epu8(source, _mm_packus_epi16(lo, hi));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(d+i), result);
    }
#else
    if (rest == 127) {
        exglBlendSpan(d, n, [=](int x) { return p + exglBlendHalfDown(d[x]); });
        return;
    }
#endif
    for (; i < n; ++i) d[i] = p + exglScale(d[i], rest);
}

template<bool Filter>
inline void exglBlendRow(uint32* d, const uint32* src, int n, uint32 alpha, bool opaque) noexcept {
    if (n <= 0 || !alpha) return;
    if (!Filter && opaque && alpha == 255) {
        std::memcpy(d, src, size_t(n) * sizeof(*d));
        return;
    }
#if defined(EXGL_PACKED)
    if constexpr (!Filter && sizeof(void*) >= sizeof(uint64)) {
        // Preserve copy, inexpensive fixed weights and the unscaled OVER path.
        if (alpha != 191 && alpha != 255 && !(opaque && alpha == 128)) {
            exglBlendPackedRow(d, src, n, alpha, opaque);
            return;
        }
    }
#endif
    int i = 0;
#if !defined(EXGL_SCALAR) && defined(__ARM_NEON)
    i = n & ~3;
    exglBlendNeonRow<Filter>(d, src, i, alpha, opaque);
#elif !defined(EXGL_SCALAR) && defined(__SSE2__)
    if constexpr (!Filter) {
        if (opaque && (alpha == 191 || alpha == 128)) {
            const auto remainder = [alpha](__m128i v) {
                const auto h = _mm_and_si128(_mm_srli_epi16(v, 1), _mm_set1_epi8(127));
                return alpha == 191 ? _mm_avg_epu8(h, _mm_setzero_si128()) : h;
            };
            for (; i <= n-4; i += 4) {
                const auto p = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src+i));
                const auto q = _mm_loadu_si128(reinterpret_cast<const __m128i*>(d+i));
                const auto r = _mm_add_epi8(_mm_sub_epi8(p, remainder(p)), remainder(q));
                _mm_storeu_si128(reinterpret_cast<__m128i*>(d+i), r);
            }
        }
        const __m128i opacity = _mm_set1_epi16(short(alpha));
        const __m128i inverse = _mm_set1_epi16(short(255-alpha));
        const auto mix = [&](__m128i p, __m128i q) {
            if (alpha != 255) p = exglBlendScale8(p, opacity);
            __m128i rest = inverse;
            if (!opaque) {
                const auto a = _mm_shufflehi_epi16(_mm_shufflelo_epi16(p, 255), 255);
                rest = _mm_sub_epi16(_mm_set1_epi16(255), a);
            }
            return _mm_add_epi16(p, exglBlendScale8(q, rest));
        };
        const __m128i z = _mm_setzero_si128();
        for (; i <= n-4; i += 4) {
            const auto p = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src+i));
            const auto q = _mm_loadu_si128(reinterpret_cast<const __m128i*>(d+i));
            const auto lo = mix(_mm_unpacklo_epi8(p,z), _mm_unpacklo_epi8(q,z));
            const auto hi = mix(_mm_unpackhi_epi8(p,z), _mm_unpackhi_epi8(q,z));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(d+i), _mm_packus_epi16(lo, hi));
        }
    }
#endif
    // Skip transparent inputs and destination reads for opaque inputs.
    if constexpr (!Filter) {
        if (!opaque && alpha == 255) {
            for (; i < n; ++i) {
                const uint32 p = src[i];
                if (p >= 0xff000000U)
                    d[i] = p;
                else if (p)
                    d[i] = exglOver(p, d[i]);
            }
            return;
        }
    }
    // SIMD paths have only 0..3 pixels left and need no unrolled fallback.
#if !defined(EXGL_SCALAR) && defined(__ARM_NEON)
    constexpr bool vectorized = true;
#elif !defined(EXGL_SCALAR) && defined(__SSE2__)
    constexpr bool vectorized = !Filter;
#else
    constexpr bool vectorized = false;
#endif
    const auto sample = [src](int x) {
        const uint32 p = src[x];
        if constexpr (Filter) return p - exglBlendHalfDown(p) + exglBlendHalfDown(src[x+1]);
        return p;
    };
    if constexpr (vectorized) {
        for (; i < n; ++i) d[i] = exglOver(exglScale(sample(i), alpha), d[i]);
    } else if (opaque) {
        if (alpha == 191) {
            exglBlendSpan(d, n, [=](int x) {
                const uint32 p = sample(x);
                return p - exglBlendQuarter(p) + exglBlendQuarter(d[x]);
            });
        } else if (alpha == 128) {
            exglBlendSpan(d, n, [=](int x) {
                const uint32 p = sample(x);
                return p - exglBlendHalfDown(p) + exglBlendHalfDown(d[x]);
            });
        } else {
            exglBlendSpan(d, n, [=](int x) {
                return exglScale(sample(x), alpha) + exglScale(d[x], 255-alpha);
            });
        }
    } else if (alpha == 191) {
        exglBlendSpan(d, n, [=](int x) {
            const uint32 p = sample(x);
            return exglOver(p - exglBlendQuarter(p), d[x]);
        });
    } else if (alpha == 255) {
        exglBlendSpan(d, n, [=](int x) { return exglOver(sample(x), d[x]); });
    } else {
        exglBlendSpan(d, n, [=](int x) { return exglOver(exglScale(sample(x), alpha), d[x]); });
    }
}

inline void exglBlendBinaryRow(uint32* d, const uint32* src, int n) noexcept {
    for (int i = 0; i < n; ++i) {
        if (src[i]) d[i] = src[i];
    }
}

inline void exglBlendComposite(uint32* d, const uint32* src, int n, uint32 alpha, bool opaque) noexcept {
    exglBlendRow<false>(d, src, n, alpha, opaque);
}

// Input includes one extra pixel on the right. The caller handles transparent
// samples at the left and right boundary separately.
inline void exglBlendHalfPixel(uint32* d, const uint32* src, int n, uint32 alpha, bool opaque) noexcept {
    exglBlendRow<true>(d, src, n, alpha, opaque);
}

#endif//__exglblend_h__
