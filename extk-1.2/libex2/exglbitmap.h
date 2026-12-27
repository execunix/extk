/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exglbitmap_h__
#define __exglbitmap_h__

#include "exgeomet.h"

// Borrow native ARGB32 rows. The byte stride may include reserved columns.
template<class Byte>
struct ExGlBitmapView {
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

using ExGlBitmap = ExGlBitmapView<uint8>;
using ExGlSource = ExGlBitmapView<const uint8>;

namespace ExGlBitmapOp {

// Only explicitly frozen assets may cache an alpha classification.
constexpr uint32 Opaque = 0x02000000U;
constexpr uint32 Transparent = 0x04000000U;
constexpr uint32 Binary = 0x08000000U;
constexpr uint32 AlphaMask = Opaque | Transparent | Binary;

enum class Fill { Color, Rgb, Alpha, Border, Replace };
enum class Blit { Copy, Alpha, Over };

void fill(ExGlBitmap dst, const ExBox* box, Fill mode, uint32 color,
          const uint32* outside = nullptr) noexcept;
void blit(ExGlBitmap dst, int32 dx, int32 dy, int32 w, int32 h,
          ExGlSource src, int32 sx, int32 sy, Blit mode, uint32 flags) noexcept;
void premultiply(ExGlBitmap image) noexcept;
void colorKey(ExGlBitmap image, uint32 rgb) noexcept;
void applyOpacity(ExGlBitmap image, uint8 opacity) noexcept;
void grayscale(ExGlBitmap image) noexcept;
void invert(ExGlBitmap image) noexcept;
void flip(ExGlBitmap image, bool horizontal, bool vertical) noexcept;
bool scale(ExGlBitmap dst, ExGlSource src, const ExBox* area) noexcept;
bool rotate(ExGlBitmap dst, ExGlSource src, int32 degrees) noexcept;

} // namespace ExGlBitmapOp

#endif//__exglbitmap_h__
