/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglapi.h"
#include <algorithm>
#include <cmath>

void exgl_new_path(exgl_t* c)
{
    if (!c) return;
    c->count = c->first = 0;
    c->newSubpath = c->overflow = false;
}

void exgl_new_sub_path(exgl_t* c) { if (c) c->newSubpath = true; }

bool exgl_has_current_point(const exgl_t* c) { return c && c->count && !c->newSubpath; }

void exgl_get_current_point(const exgl_t* c, double* x, double* y)
{
    *x = *y = 0.;
    if (!exgl_has_current_point(c)) return;
    const auto& p = c->path[c->path[c->count-1].close ? c->first : c->count-1];
    *x = p.x; *y = p.y;
    exgl_device_to_user(c, x, y);
}

static void append(exgl_t* c, double x, double y, bool start)
{
    if (!c || c->error || c->overflow) return;
    exgl_user_to_device(c, &x, &y);
    start = start || !exgl_has_current_point(c);
    // A move without a segment only sets the current point. Reuse its slot
    // even at capacity, e.g. when advancing the pen after each text run.
    const bool replace = start && c->count && c->path[c->count-1].start;
    if ((!replace && c->count == exgl_t::PathCapacity) ||
        !(std::abs(x) <= 1.e8 && std::abs(y) <= 1.e8)) {
        c->overflow = true;
        return;
    }
    if (replace) --c->count;
    if (start) c->first = c->count;
    c->newSubpath = false;
    c->path[c->count++] = {x, y, start, false};
}

void exgl_move_to(exgl_t* c, double x, double y) { append(c, x, y, true); }
void exgl_line_to(exgl_t* c, double x, double y)
{
    if (exgl_has_current_point(c) && c->path[c->count-1].close) {
        double u, v;
        exgl_get_current_point(c, &u, &v);
        exgl_move_to(c, u, v);
    }
    append(c, x, y, false);
}

void exgl_rel_move_to(exgl_t* c, double dx, double dy)
{
    double x, y;
    exgl_get_current_point(c, &x, &y);
    exgl_move_to(c, x+dx, y+dy);
}

void exgl_rel_line_to(exgl_t* c, double dx, double dy)
{
    double x, y;
    exgl_get_current_point(c, &x, &y);
    exgl_line_to(c, x+dx, y+dy);
}

void exgl_close_path(exgl_t* c)
{
    if (exgl_has_current_point(c)) c->path[c->count-1].close = true;
}

void exgl_rectangle(exgl_t* c, double x, double y, double w, double h)
{
    exgl_move_to(c, x, y);
    exgl_line_to(c, x+w, y);
    exgl_line_to(c, x+w, y+h);
    exgl_line_to(c, x, y+h);
    exgl_close_path(c);
}

void exgl_curve_to(exgl_t* c, double x1, double y1, double x2, double y2, double x3, double y3)
{
    if (!exgl_has_current_point(c)) exgl_move_to(c, x1, y1);
    double x, y;
    exgl_get_current_point(c, &x, &y);
    for (int i = 1; i <= 12; ++i) {
        const double t = i / 12., u = 1. - t;
        exgl_line_to(c, u*u*u*x + 3*u*u*t*x1 + 3*u*t*t*x2 + t*t*t*x3,
                       u*u*u*y + 3*u*u*t*y1 + 3*u*t*t*y2 + t*t*t*y3);
    }
}

static void arc(exgl_t* c, double x, double y, double radius, double start, double end, int sign)
{
    constexpr double turn = 6.283185307179586;
    double sweep = sign*(end-start);
    if (!(radius > 0.) || !std::isfinite(sweep)) return;
    if (sweep < 0.) sweep = turn + std::fmod(sweep, turn);
    sweep = std::min(sweep, turn);
    const int steps = std::max(1, int(std::ceil(sweep*32/turn)));
    for (int i = 0; i <= steps; ++i) {
        const double a = start + sign*sweep*i/steps;
        exgl_line_to(c, x + radius*std::cos(a), y + radius*std::sin(a));
    }
}

void exgl_arc(exgl_t* c, double x, double y, double r, double a, double b) { arc(c, x, y, r, a, b, 1); }
void exgl_arc_negative(exgl_t* c, double x, double y, double r, double a, double b) { arc(c, x, y, r, a, b, -1); }
