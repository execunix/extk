/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglpattern_h__
#define __exglpattern_h__

// A caller-owned linear gradient. Setting a source copies its current value.
class ExglPattern {
public:
    static constexpr int StopCapacity = 8;
    struct Stop { double r, g, b, a, offset; };

    ExglPattern() noexcept = default;
    ExglPattern(double x0, double y0, double x1, double y1) noexcept
        : startX(x0), startY(y0), endX(x1), endY(y1) {}

    double x0() const noexcept { return startX; }
    double y0() const noexcept { return startY; }
    double x1() const noexcept { return endX; }
    double y1() const noexcept { return endY; }

    // Ignore nonfinite offsets and additions beyond StopCapacity.
    void addColorStop(double offset, double r, double g, double b, double a = 1.) noexcept;
    int count() const noexcept { return used; }
    const Stop& stop(int i) const noexcept { return stops[i]; }

private:
    double startX = 0., startY = 0., endX = 0., endY = 0.;
    Stop stops[StopCapacity]{};
    int used = 0;
};

#endif//__exglpattern_h__
