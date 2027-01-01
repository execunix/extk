/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglmatrix_h__
#define __exglmatrix_h__

class ExglMatrix {
public:
    constexpr ExglMatrix() noexcept = default;
    constexpr ExglMatrix(double xx, double yx, double xy, double yy, double x0, double y0) noexcept
        : a(xx), b(yx), c(xy), d(yy), tx(x0), ty(y0) {}

    constexpr double xx() const noexcept { return a; }
    constexpr double yx() const noexcept { return b; }
    constexpr double xy() const noexcept { return c; }
    constexpr double yy() const noexcept { return d; }
    constexpr double x0() const noexcept { return tx; }
    constexpr double y0() const noexcept { return ty; }
    constexpr bool isTranslation() const noexcept { return a == 1. && d == 1. && !b && !c; }
    constexpr bool isIdentity() const noexcept { return isTranslation() && !tx && !ty; }

    static constexpr ExglMatrix translation(double x, double y) noexcept { return {1., 0., 0., 1., x, y}; }
    static constexpr ExglMatrix scaling(double x, double y) noexcept { return {x, 0., 0., y, 0., 0.}; }
    static ExglMatrix rotation(double radians) noexcept;
    void translate(double x, double y) noexcept;
    void scale(double x, double y) noexcept;
    void rotate(double radians) noexcept;
    [[nodiscard]] bool tryInvert() noexcept;
    // Apply this matrix first, then next.
    [[nodiscard]] ExglMatrix then(const ExglMatrix& next) const noexcept;
    void transformDistance(double& x, double& y) const noexcept {
        const double u = x;
        x = a * u + c * y;
        y = b * u + d * y;
    }
    void transformPoint(double& x, double& y) const noexcept {
        transformDistance(x, y);
        x += tx;
        y += ty;
    }

private:
    double a = 1., b = 0., c = 0., d = 1., tx = 0., ty = 0.;
};

#endif//__exglmatrix_h__
