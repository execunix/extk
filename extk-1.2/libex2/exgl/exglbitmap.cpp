/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglbitmap.h"
#include "exglblend.h"

namespace {

void paint(uint32* d, int32 n, uint32 keep, uint32 color) noexcept
{
    if (!keep) {
        std::fill_n(d, n, color);
        return;
    }
    for (int32 x = 0; x < n; ++x)
        d[x] = (d[x] & keep) | color;
}

// Intersect in transfer coordinates before forming pointers. Negative origins
// and additions near INT32_MAX must not wrap a valid rectangle.
bool clipAxis(int32& dst, int32 dstSize, int32& src, int32 srcSize, int32& size) noexcept
{
    const int64 first = std::max<int64>({ 0, -int64(dst), -int64(src) });
    const int64 end = std::min<int64>({ size, int64(dstSize) - dst, int64(srcSize) - src });
    if (first >= end)
        return false;
    dst = static_cast<int32>(dst + first);
    src = static_cast<int32>(src + first);
    size = static_cast<int32>(end - first);
    return true;
}

ExBox clipBox(const ExglBitmap& dst, const ExBox& box, bool twoColors) noexcept
{
    ExBox bounds(0, 0, dst.width, dst.height);
    if (box.valid()) {
        if (!bounds.intersect(box))
            bounds.init0();
    } else if (twoColors) {
        bounds.init0();
    }
    return bounds;
}

bool fillBitmap(ExImage& target, const ExBox& box, ExglFillMode mode, uint32 color,
                const uint32* outside = nullptr) noexcept
{
    const auto dst = ExglBitmap::from(target);
    if (!dst.valid()) return false;
    const ExBox b = clipBox(dst, box, outside != nullptr);
    if (!outside && !b.valid()) return false;
    exglBitmapInvalidate(target);
    uint32 keep = 0;
    uint32 out = outside ? *outside : 0;
    switch (mode) {
    case ExglFillMode::Alpha:
        color <<= 24;
        out <<= 24;
        keep = 0x00ffffffU;
        break;
    case ExglFillMode::Rgb:
        color &= 0x00ffffffU;
        out &= 0x00ffffffU;
        [[fallthrough]];
    case ExglFillMode::AlphaOr:
        keep = 0xff000000U;
        break;
    case ExglFillMode::Replace:
        break;
    }

    if (!outside) {
        for (int32 y = b.t; y < b.b; ++y)
            paint(dst.row(y) + b.l, b.width(), keep, color);
        return true;
    }
    for (int32 y = 0; y < dst.height; ++y) {
        auto* d = dst.row(y);
        if (y < b.t || y >= b.b) {
            paint(d, dst.width, keep, out);
        } else {
            paint(d, b.l, keep, out);
            paint(d + b.l, b.width(), keep, color);
            paint(d + b.r, dst.width - b.r, keep, out);
        }
    }
    return true;
}

} // namespace

void exglBitmapDrawBox(ExImage& target, const ExBox& box, uint32 color) noexcept
{
    const auto dst = ExglBitmap::from(target);
    if (!dst.valid()) return;
    const ExBox b = clipBox(dst, box, false);
    if (!b.valid())
        return;

    exglBitmapInvalidate(target);
    // A single column, including a 1x1 point, needs only one store per row.
    if (b.width() == 1) {
        for (int32 y = b.t; y < b.b; ++y)
            dst.row(y)[b.l] = color;
        return;
    }
    std::fill_n(dst.row(b.t) + b.l, b.width(), color);
    for (int32 y = b.t + 1; y < b.b - 1; ++y) {
        auto* d = dst.row(y);
        d[b.l] = d[b.r - 1] = color;
    }
    if (b.height() > 1)
        std::fill_n(dst.row(b.b - 1) + b.l, b.width(), color);
}

bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 value, ExglFillMode mode) noexcept
{
    return fillBitmap(dst, box, mode, value);
}

bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 inside, uint32 outside,
                    ExglFillMode mode) noexcept
{
    return fillBitmap(dst, box, mode, inside, &outside);
}

void exglBitmapBlit(ExImage& target, const ExRect& area, const ExImage& source,
                    const ExPoint& from, ExglBlitMode mode) noexcept
{
    if ((mode == ExglBlitMode::Over && (source.flags & ExglBitmapTransparent)) ||
        !exglBitmapCanTransfer(target, source)) return;
    int32 dx = area.x, dy = area.y, w = area.w, h = area.h;
    int32 sx = from.x, sy = from.y;
    if (!clipAxis(dx, target.width, sx, source.width, w) ||
        !clipAxis(dy, target.height, sy, source.height, h))
        return;
    exglBitmapInvalidate(target);
    exglBitmapBlitClipped(ExglBitmap::from(target), ExBox(dx, dy, dx + w, dy + h), source, sx, sy, mode);
}

void exglBitmapBlitClipped(ExglBitmap dst, const ExBox& box, const ExImage& source,
                           int32 sx, int32 sy, ExglBlitMode mode) noexcept
{
    const auto src = ExglSource::from(source);
    const int32 w = box.width();
    const uint32 flags = source.flags;
    if (mode == ExglBlitMode::Over && (flags & ExglBitmapOpaque))
        mode = ExglBlitMode::Copy;
    for (int32 y = box.t; y < box.b; ++y, ++sy) {
        auto* d = dst.row(y) + box.l;
        const auto* s = src.row(sy) + sx;
        switch (mode) {
        case ExglBlitMode::Copy:
            std::memcpy(d, s, size_t(w) * sizeof(*d));
            break;
        case ExglBlitMode::Alpha:
            for (int32 x = 0; x < w; ++x)
                d[x] = (d[x] & 0x00ffffffU) | (s[x] & 0xff000000U);
            break;
        case ExglBlitMode::Over:
            if (flags & ExglBitmapBinary)
                exglBlendBinaryRow(d, s, w);
            else
                exglBlendComposite(d, s, w, 255, false);
            break;
        }
    }
}

void exglBitmapPremultiply(ExglBitmap image) noexcept
{
    if (!image.valid())
        return;
    for (int32 y = 0; y < image.height; ++y) {
        auto* d = image.row(y);
        int32 x = 0;
#if !defined(EXGL_SCALAR) && defined(__ARM_NEON)
        for (; x <= image.width - 4; x += 4) {
            const auto p = vld1q_u32(d + x);
            const auto a = vmulq_n_u32(vshrq_n_u32(p, 24), 0x01010101U);
            const auto rgb = vorrq_u32(p, vdupq_n_u32(0xff000000U));
            exglBlendStore(d + x, exglBlendScale(vreinterpretq_u8_u32(rgb),
                                                      vreinterpretq_u8_u32(a)));
        }
#elif !defined(EXGL_SCALAR) && defined(__SSE2__)
        const auto zero = _mm_setzero_si128();
        for (; x <= image.width - 4; x += 4) {
            const auto p = _mm_loadu_si128(reinterpret_cast<const __m128i*>(d + x));
            const auto rgb = _mm_or_si128(p, _mm_set1_epi32(-16777216));
            const auto a = _mm_srli_epi32(p, 24);
            const auto a16 = _mm_or_si128(a, _mm_slli_epi32(a, 16));
            const auto lo = exglBlendScale8(_mm_unpacklo_epi8(rgb, zero), _mm_unpacklo_epi32(a16, a16));
            const auto hi = exglBlendScale8(_mm_unpackhi_epi8(rgb, zero), _mm_unpackhi_epi32(a16, a16));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(d + x), _mm_packus_epi16(lo, hi));
        }
#endif
        for (; x < image.width; ++x) {
            const uint32 a = d[x] >> 24;
            if (a != 255)
                d[x] = exglScale(d[x] | 0xff000000U, a);
        }
    }
}

// Each operation visits only visible pixels, including on a padded backbuffer.
namespace {
template<class Operation>
void transform(ExglBitmap image, Operation op) noexcept
{
    for (int32 y = 0; y < image.height; ++y) {
        auto* row = image.row(y);
        for (int32 x = 0; x < image.width; ++x)
            row[x] = op(row[x]);
    }
}

} // namespace

void exglBitmapColorKey(ExglBitmap image, uint32 rgb) noexcept
{
    // Compare in storage space, including the quantization at low alpha.
    const uint32 key = rgb | 0xff000000U;
    transform(image, [key](uint32 p) {
        return p == exglScale(key, p >> 24) ? 0U : p;
    });
}

void exglBitmapApplyOpacity(ExglBitmap image, uint8 opacity) noexcept
{
    transform(image, [opacity](uint32 p) { return exglScale(p, opacity); });
}

void exglBitmapGrayscale(ExglBitmap image) noexcept
{
    transform(image, [](uint32 p) { return (p & 0xff000000U) | ExGrayValue(p) * 0x010101U; });
}

void exglBitmapInvert(ExglBitmap image) noexcept
{
    transform(image, [](uint32 p) {
        const uint32 a = p >> 24;
        const auto inverse = [a](uint32 v) { return a - std::min(a, v); };
        return ExARGB(a, inverse(ExRValue(p)), inverse(ExGValue(p)), inverse(ExBValue(p)));
    });
}

void exglBitmapFlip(ExglBitmap image, bool horizontal, bool vertical) noexcept
{
    if (vertical) {
        for (int32 y = 0; y < image.height / 2; ++y) {
            auto* row = image.row(y);
            std::swap_ranges(row, row + image.width, image.row(image.height - 1 - y));
        }
    }
    if (horizontal) {
        for (int32 y = 0; y < image.height; ++y)
            std::reverse(image.row(y), image.row(y) + image.width);
    }
}

bool ExImage::scaleFrom(const ExImage& source, const ExBox* area) noexcept
{
    if (!exglBitmapCanTransfer(*this, source)) return false;
    const auto dst = ExglBitmap::from(*this);
    const auto src = ExglSource::from(source);
    const ExBox b = area ? *area : ExBox(0, 0, src.width, src.height);
    if (b.l < 0 || b.t < 0 || b.r > src.width || b.b > src.height || b.l >= b.r || b.t >= b.b)
        return false;
    exglBitmapInvalidate(*this);
    const int32 w = b.width(), h = b.height();
    // Map destination pixel centers. Advance the quotient and remainder
    // separately to avoid division in the inner loop on embedded *thiss.
    const int32 step = w / dst.width;
    const int64 remainder = 2LL * (w % dst.width);
    const int64 period = 2LL * dst.width;
    for (int32 y = 0; y < dst.height; ++y) {
        const auto sy = static_cast<int32>((2LL * y + 1) * h / (2LL * dst.height));
        const auto* s = src.row(b.t + sy) + b.l;
        auto* d = dst.row(y);
        if (w == dst.width) {
            std::memcpy(d, s, size_t(w) * sizeof(*d));
            continue;
        }
        int32 sx = static_cast<int32>(w / period);
        int64 error = w % period;
        for (int32 x = 0; x < dst.width; ++x) {
            d[x] = s[sx];
            sx += step;
            error += remainder;
            if (error >= period) {
                ++sx;
                error -= period;
            }
        }
    }
    return true;
}

bool ExImage::rotateFrom(const ExImage& source, int32 degrees) noexcept
{
    if (degrees % 90 || !exglBitmapCanTransfer(*this, source)) return false;
    const auto dst = ExglBitmap::from(*this);
    const auto src = ExglSource::from(source);
    const int32 turn = (degrees % 360 + 360) % 360;
    const bool swap = turn == 90 || turn == 270;
    if (dst.width != (swap ? src.height : src.width) ||
        dst.height != (swap ? src.width : src.height))
        return false;
    exglBitmapInvalidate(*this);
    for (int32 y = 0; y < dst.height; ++y) {
        auto* d = dst.row(y);
        switch (turn) {
        case 0:
            std::memcpy(d, src.row(y), size_t(dst.width) * sizeof(*d));
            break;
        case 90:
            for (int32 x = 0; x < dst.width; ++x)
                d[x] = src.row(src.height - 1 - x)[y];
            break;
        case 180: {
            const auto* s = src.row(src.height - 1 - y);
            std::reverse_copy(s, s + src.width, d);
            break;
        }
        case 270:
            for (int32 x = 0; x < dst.width; ++x)
                d[x] = src.row(x)[src.width - 1 - y];
            break;
        }
    }
    return true;
}
