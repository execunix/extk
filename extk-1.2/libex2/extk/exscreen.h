/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exscreen_h__
#define __exscreen_h__

#include "exgeomet.h"
#include "exglmatrix.h"

// Clockwise quarter turns followed by optional mirroring on the physical axes.
// Points are pixel indices. Boxes and the drawing matrix use pixel boundaries.
class ExScreenTransform {
public:
    ExScreenTransform() noexcept = default;
    ExScreenTransform(int32 width, int32 height, int32 degrees = 0) noexcept {
        setPhysicalSize(width, height);
        setRotation(degrees);
    }

    void setPhysicalSize(int32 width, int32 height) noexcept {
        physical.set(width, height).clamp();
    }
    bool setRotation(int32 degrees) noexcept;
    void setFlip(bool horizontal, bool vertical) noexcept {
        flipX = horizontal;
        flipY = vertical;
    }
    ExSize physicalSize() const noexcept { return physical; }
    ExSize logicalSize() const noexcept {
        return swapped() ? ExSize(physical.h, physical.w) : physical;
    }
    ExPoint toPhysical(const ExPoint& pixel) const noexcept;
    ExPoint toLogical(const ExPoint& pixel) const noexcept;
    ExBox toPhysical(const ExBox& box) const noexcept;
    ExBox toLogical(const ExBox& box) const noexcept;
    ExglMatrix matrix() const noexcept;

private:
    ExSize physical{0};
    int32 rotation = 0;
    bool flipX = false;
    bool flipY = false;

    bool swapped() const noexcept { return rotation == 90 || rotation == 270; }
    bool reverseX() const noexcept { return flipX != (rotation == 90 || rotation == 180); }
    bool reverseY() const noexcept { return flipY != (rotation == 180 || rotation == 270); }
    ExPoint swapAxes(const ExPoint& point) const noexcept;
    ExPoint reflect(const ExPoint& point, int32 inset) const noexcept;
};

#endif//__exscreen_h__
