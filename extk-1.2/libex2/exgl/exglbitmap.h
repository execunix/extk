/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglbitmap_h__
#define __exglbitmap_h__

#include "exgeomet.h"

// Borrow native ARGB32 rows. The byte stride may include reserved columns.
template<class Byte>
struct ExglBitmapView {
    using Pixel = std::conditional_t<std::is_const_v<Byte>, const uint32, uint32>;

    Byte* bits;
    int32 width;
    int32 height;
    int32 stride;

    bool valid() const noexcept {
        return bits && width > 0 && height > 0 && stride / 4 >= width &&
               !(stride & 3) && !(reinterpret_cast<uintptr_t>(bits) & 3) &&
               size_t(height) <= SIZE_MAX / size_t(stride);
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

namespace ExglBitmapOp {

// Only explicitly frozen assets may cache an alpha classification.
constexpr uint32 Opaque = 0x02000000U;
constexpr uint32 Transparent = 0x04000000U;
constexpr uint32 Binary = 0x08000000U;
constexpr uint32 AlphaMask = Opaque | Transparent | Binary;

enum class Fill { Color, Rgb, Alpha, Border, Replace };
enum class Blit { Copy, Alpha, Over };

void fill(ExglBitmap dst, const ExBox* box, Fill mode, uint32 color,
          const uint32* outside = nullptr) noexcept;
void blit(ExglBitmap dst, int32 dx, int32 dy, int32 w, int32 h,
          ExglSource src, int32 sx, int32 sy, Blit mode, uint32 flags) noexcept;
void premultiply(ExglBitmap image) noexcept;
void colorKey(ExglBitmap image, uint32 rgb) noexcept;
void applyOpacity(ExglBitmap image, uint8 opacity) noexcept;
void grayscale(ExglBitmap image) noexcept;
void invert(ExglBitmap image) noexcept;
void flip(ExglBitmap image, bool horizontal, bool vertical) noexcept;
bool scale(ExglBitmap dst, ExglSource src, const ExBox* area) noexcept;
bool rotate(ExglBitmap dst, ExglSource src, int32 degrees) noexcept;

} // namespace ExglBitmapOp

#endif//__exglbitmap_h__
