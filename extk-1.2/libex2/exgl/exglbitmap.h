/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglbitmap_h__
#define __exglbitmap_h__

#include "exgltypes.h"
#include "eximage.h"

// Borrow native ARGB32 rows. The byte stride may include reserved columns.
template<class Byte>
struct ExglBitmapView {
    using Image = std::conditional_t<std::is_const_v<Byte>, const ExImage, ExImage>;
    using Pixel = std::conditional_t<std::is_const_v<Byte>, const uint32, uint32>;

    Byte* bits;
    int32 width;
    int32 height;
    int32 stride;

    static ExglBitmapView from(Image& image) noexcept {
        return { image.type == Ex_IMAGE_DIRECT_8888 && image.bpp == 32 ? image.bits : nullptr,
                 image.width, image.height, image.bpl };
    }
    bool valid() const noexcept {
        return bits && width > 0 && height > 0 && stride / 4 >= width &&
               !(stride & 3) && !(reinterpret_cast<uintptr_t>(bits) & 3) &&
               int64(height) * stride <= INT32_MAX;
    }
    bool contains(int32 x, int32 y) const noexcept {
        return valid() && x >= 0 && x < width && y >= 0 && y < height;
    }
    Pixel* row(int32 y) const noexcept {
        return reinterpret_cast<Pixel*>(bits + size_t(y) * stride);
    }
};

using ExglBitmap = ExglBitmapView<uint8>;
using ExglSource = ExglBitmapView<const uint8>;

// Only explicitly frozen assets may cache an alpha classification.
constexpr uint32 ExglBitmapOpaque = 0x02000000U;
constexpr uint32 ExglBitmapTransparent = 0x04000000U;
constexpr uint32 ExglBitmapBinary = 0x08000000U;
constexpr uint32 ExglBitmapAlphaMask = ExglBitmapOpaque | ExglBitmapTransparent | ExglBitmapBinary;

inline void exglBitmapInvalidate(ExImage& image) noexcept
{
    image.flags &= ~ExglBitmapAlphaMask;
}

// Distinct borrowed images may share rows or padding. Subtract addresses
// rather than forming a potentially overflowing end pointer.
inline bool exglBitmapCanTransfer(const ExImage& dst, const ExImage& src) noexcept
{
    if (!ExglSource::from(dst).valid() || !ExglSource::from(src).valid())
        return false;
    const auto x = reinterpret_cast<uintptr_t>(dst.bits);
    const auto y = reinterpret_cast<uintptr_t>(src.bits);
    return x <= y ? y - x >= dst.getBitsSize() : x - y >= src.getBitsSize();
}

// The caller validates disjoint buffers, clips both rectangles and
// invalidates the destination before submitting a nonempty region.
void exglBitmapBlitClipped(ExglBitmap dst, const ExBox& box, const ExImage& source,
                           int32 sx, int32 sy, ExglBlitMode mode) noexcept;
void exglBitmapPremultiply(ExglBitmap image) noexcept;
void exglBitmapColorKey(ExglBitmap image, uint32 rgb) noexcept;
void exglBitmapApplyOpacity(ExglBitmap image, uint8 opacity) noexcept;
void exglBitmapGrayscale(ExglBitmap image) noexcept;
void exglBitmapInvert(ExglBitmap image) noexcept;
void exglBitmapFlip(ExglBitmap image, bool horizontal, bool vertical) noexcept;

#endif//__exglbitmap_h__
