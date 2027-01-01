/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exgl.h"
#include <algorithm>
#include <cmath>

void ExglCtx::newPath() noexcept
{
    count = first = 0;
    subpathPending = overflow = false;
}

void ExglCtx::newSubPath() noexcept { subpathPending = true; }

bool ExglCtx::hasCurrentPoint() const noexcept { return count && !subpathPending; }

void ExglCtx::getCurrentPoint(double& x, double& y) const noexcept
{
    x = y = 0.;
    if (!hasCurrentPoint()) return;
    const auto& p = path[path[count-1].close ? first : count-1];
    x = p.x; y = p.y;
    deviceToUser(x, y);
}

void ExglCtx::appendVertex(double x, double y, bool start) noexcept
{
    if (error != ExglStatus::Ok || overflow) return;
    userToDevice(x, y);
    start = start || !hasCurrentPoint();
    // A move without a segment only sets the current point. Reuse its slot
    // even at capacity, e.g. when advancing the pen after each text run.
    const bool replace = start && count && path[count-1].start;
    if ((!replace && count == ExglCtx::PathCapacity) ||
        !(std::abs(x) <= 1.e8 && std::abs(y) <= 1.e8)) {
        overflow = true;
        return;
    }
    if (replace) --count;
    if (start) first = count;
    subpathPending = false;
    path[count++] = {x, y, start, false};
}

void ExglCtx::appendArc(double x, double y, double radius, double start, double end, int sign) noexcept
{
    constexpr double turn = 6.283185307179586;
    double sweep = sign*(end-start);
    if (!(radius > 0.) || !std::isfinite(sweep)) return;
    if (sweep < 0.) sweep = turn + std::fmod(sweep, turn);
    sweep = std::min(sweep, turn);
    const int steps = std::max(1, int(std::ceil(sweep*32/turn)));
    for (int i = 0; i <= steps; ++i) {
        const double a = start + sign*sweep*i/steps;
        lineTo(x + radius*std::cos(a), y + radius*std::sin(a));
    }
}

void ExglCtx::moveTo(double x, double y) noexcept { appendVertex(x, y, true); }
void ExglCtx::lineTo(double x, double y) noexcept
{
    if (hasCurrentPoint() && path[count-1].close) {
        double u, v;
        getCurrentPoint(u, v);
        moveTo(u, v);
    }
    appendVertex(x, y, false);
}

void ExglCtx::relMoveTo(double dx, double dy) noexcept
{
    double x, y;
    getCurrentPoint(x, y);
    moveTo(x+dx, y+dy);
}

void ExglCtx::relLineTo(double dx, double dy) noexcept
{
    double x, y;
    getCurrentPoint(x, y);
    lineTo(x+dx, y+dy);
}

void ExglCtx::closePath() noexcept
{
    if (hasCurrentPoint()) path[count-1].close = true;
}

void ExglCtx::rectangle(double x, double y, double w, double h) noexcept
{
    moveTo(x, y);
    lineTo(x+w, y);
    lineTo(x+w, y+h);
    lineTo(x, y+h);
    closePath();
}

void ExglCtx::curveTo(double x1, double y1, double x2, double y2, double x3, double y3) noexcept
{
    if (!hasCurrentPoint()) moveTo(x1, y1);
    double x, y;
    getCurrentPoint(x, y);
    for (int i = 1; i <= 12; ++i) {
        const double t = i / 12., u = 1. - t;
        lineTo(u*u*u*x + 3*u*u*t*x1 + 3*u*t*t*x2 + t*t*t*x3,
               u*u*u*y + 3*u*u*t*y1 + 3*u*t*t*y2 + t*t*t*y3);
    }
}

void ExglCtx::arc(double x, double y, double radius, double start, double end) noexcept
{
    appendArc(x, y, radius, start, end, 1);
}

void ExglCtx::arcNegative(double x, double y, double radius, double start, double end) noexcept
{
    appendArc(x, y, radius, start, end, -1);
}
