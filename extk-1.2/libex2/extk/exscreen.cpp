/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exscreen.h"

bool ExScreenTransform::setRotation(int32 degrees) noexcept
{
    if (degrees % 90 != 0) {
        return false;
    }
    rotation = (degrees % 360 + 360) % 360;
    return true;
}

ExPoint ExScreenTransform::swapAxes(const ExPoint& point) const noexcept
{
    return swapped() ? ExPoint(point.y, point.x) : point;
}

ExPoint ExScreenTransform::reflect(const ExPoint& point, int32 inset) const noexcept
{
    return ExPoint(reverseX() ? physical.w - inset - point.x : point.x,
                   reverseY() ? physical.h - inset - point.y : point.y);
}

ExPoint ExScreenTransform::toPhysical(const ExPoint& pixel) const noexcept
{
    return reflect(swapAxes(pixel), 1);
}

ExPoint ExScreenTransform::toLogical(const ExPoint& pixel) const noexcept
{
    return swapAxes(reflect(pixel, 1));
}

ExBox ExScreenTransform::toPhysical(const ExBox& box) const noexcept
{
    if (box.empty()) {
        return ExBox(0);
    }
    ExBox result(reflect(swapAxes(box.u.ul), 0), reflect(swapAxes(box.u.lr), 0));
    result.sort();
    return result;
}

ExBox ExScreenTransform::toLogical(const ExBox& box) const noexcept
{
    if (box.empty()) {
        return ExBox(0);
    }
    ExBox result(swapAxes(reflect(box.u.ul, 0)), swapAxes(reflect(box.u.lr, 0)));
    result.sort();
    return result;
}

exgl_matrix_t ExScreenTransform::matrix() const noexcept
{
    // Integer coefficients keep rotated pixel boundaries exactly on the grid.
    const float64 sx = reverseX() ? -1. : 1.;
    const float64 sy = reverseY() ? -1. : 1.;
    const float64 tx = reverseX() ? physical.w : 0.;
    const float64 ty = reverseY() ? physical.h : 0.;
    return swapped() ? exgl_matrix_t{0., sy, sx, 0., tx, ty}
                     : exgl_matrix_t{sx, 0., 0., sy, tx, ty};
}
