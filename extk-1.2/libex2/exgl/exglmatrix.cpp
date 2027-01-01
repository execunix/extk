/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglmatrix.h"
#include <cmath>

ExglMatrix ExglMatrix::rotation(double radians) noexcept
{
    const double sine = std::sin(radians), cosine = std::cos(radians);
    return {cosine, sine, -sine, cosine, 0., 0.};
}

ExglMatrix ExglMatrix::then(const ExglMatrix& next) const noexcept
{
    auto result = *this;
    next.transformDistance(result.a, result.b);
    next.transformDistance(result.c, result.d);
    next.transformPoint(result.tx, result.ty);
    return result;
}

void ExglMatrix::translate(double x, double y) noexcept
{
    transformPoint(x, y);
    tx = x;
    ty = y;
}

void ExglMatrix::scale(double x, double y) noexcept
{
    a *= x;
    b *= x;
    c *= y;
    d *= y;
}

void ExglMatrix::rotate(double radians) noexcept
{
    *this = rotation(radians).then(*this);
}

bool ExglMatrix::tryInvert() noexcept
{
    const double det = a * d - b * c;
    if (!std::isfinite(det) || !det) return false;
    ExglMatrix inv{d / det, -b / det, -c / det, a / det, -tx, -ty};
    inv.transformDistance(inv.tx, inv.ty);
    if (!std::isfinite(inv.tx) || !std::isfinite(inv.ty)) return false;
    *this = inv;
    return true;
}
