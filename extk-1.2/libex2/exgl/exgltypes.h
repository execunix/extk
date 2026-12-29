/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exgltypes_h__
#define __exgltypes_h__

#include "exgeomet.h"

struct ExglFontFace;
struct ExglCtx;
struct ExglGradient;
using exgl_t = ExglCtx;
using exgl_surface_t = ExImage;
using exgl_font_face_t = ExglFontFace;
using exgl_pattern_t = ExglGradient;

enum exgl_status_t {
    EXGL_STATUS_SUCCESS, EXGL_STATUS_NULL_POINTER, EXGL_STATUS_INVALID_PATH_DATA,
    EXGL_STATUS_INVALID_RESTORE, EXGL_STATUS_INVALID_MATRIX, EXGL_STATUS_INVALID_CLIP,
    EXGL_STATUS_STACK_OVERFLOW, EXGL_STATUS_INVALID_SIZE, EXGL_STATUS_WRITE_ERROR
};
enum exgl_operator_t { EXGL_OPERATOR_CLEAR, EXGL_OPERATOR_SOURCE, EXGL_OPERATOR_OVER };
enum exgl_fill_rule_t { EXGL_FILL_RULE_WINDING, EXGL_FILL_RULE_EVEN_ODD };
enum exgl_line_cap_t { EXGL_LINE_CAP_BUTT, EXGL_LINE_CAP_ROUND, EXGL_LINE_CAP_SQUARE };
enum exgl_line_join_t { EXGL_LINE_JOIN_MITER, EXGL_LINE_JOIN_ROUND, EXGL_LINE_JOIN_BEVEL };
enum exgl_antialias_t { EXGL_ANTIALIAS_DEFAULT, EXGL_ANTIALIAS_NONE, EXGL_ANTIALIAS_GRAY };
enum exgl_format_t { EXGL_FORMAT_ARGB32 };

struct exgl_matrix_t {
    double xx, yx, xy, yy, x0, y0;
};
struct exgl_font_extents_t {
    double ascent, descent, height, max_x_advance, max_y_advance;
};
struct exgl_text_extents_t {
    double x_bearing, y_bearing, width, height, x_advance, y_advance;
};

#ifdef WIN32
// float-32 divide 8bit value
inline float32 FD8V(const int32 v) noexcept { return (static_cast<float32>(v) / 255.F); }
inline float32 FD8V(const uint32 v) noexcept { return (static_cast<float32>(v) / 255.F); }
#else // compat linux
// float-64 divide 8bit value
inline float64 FD8V(const int32 v) noexcept { return (static_cast<float64>(v) / 255.); }
inline float64 FD8V(const uint32 v) noexcept { return (static_cast<float64>(v) / 255.); }
#endif

struct ExglColor {
    float64 a, r, g, b;

    ExglColor() noexcept {}
    ExglColor(float64 f) noexcept : a(f), r(f), g(f), b(f) {}
    ExglColor(float64 r, float64 g, float64 b) noexcept : a(1.), r(r), g(g), b(b) {}
    ExglColor(float64 r, float64 g, float64 b, float64 a) noexcept : a(a), r(r), g(g), b(b) {}

    void set(float64 r, float64 g, float64 b) noexcept {
        this->r = r; this->g = g; this->b = b; this->a = 1.;
    }
    void set(float64 r, float64 g, float64 b, float64 a) noexcept {
        this->r = r; this->g = g; this->b = b; this->a = a;
    }
    void setv(int32 r, int32 g, int32 b) noexcept {
        this->r = FD8V(r); this->g = FD8V(g); this->b = FD8V(b); this->a = 1.;
    }
    void setv(int32 r, int32 g, int32 b, int32 a) noexcept {
        this->r = FD8V(r); this->g = FD8V(g); this->b = FD8V(b); this->a = FD8V(a);
    }
    void setv(uint32 rgb) noexcept {
        set(FD8V((rgb >> 16) & 0xFFU), FD8V((rgb >> 8) & 0xFFU), FD8V((rgb >> 0) & 0xFFU));
    }
};

struct ExglPoint {
    float64 x, y;

    ExglPoint() noexcept {}
    ExglPoint(float64 f) noexcept : x(f), y(f) {}
    ExglPoint(float64 x, float64 y) noexcept : x(x), y(y) {}
    ExglPoint(int32 x, int32 y) noexcept : x((float64)x), y((float64)y) {}

    void set(float64 x, float64 y) noexcept { this->x = x; this->y = y; }
    void set(int32 x, int32 y) noexcept { this->x = (float64)x; this->y = (float64)y; }
};

struct ExglSize {
    float64 w, h;

    ExglSize() noexcept {}
    ExglSize(float64 f) noexcept : w(f), h(f) {}
    ExglSize(float64 w, float64 h) noexcept : w(w), h(h) {}
    ExglSize(int32 w, int32 h) noexcept : w((float64)w), h((float64)h) {}

    void set(float64 w, float64 h) noexcept { this->w = w; this->h = h; }
    void set(int32 w, int32 h) noexcept { this->w = (float64)w; this->h = (float64)h; }
};

struct ExglRect {
    union {
        struct { float64 x, y, w, h; };
        struct { ExglPoint pt; ExglSize sz; } u;
    };

    ExglRect() noexcept {}
    ExglRect(const ExRect& rc) noexcept : ExglRect(rc.x, rc.y, rc.w, rc.h) {}
    ExglRect(int32 x, int32 y, int32 w, int32 h) noexcept : x((float64)x), y((float64)y), w((float64)w), h((float64)h) {}
    ExglRect(float64 x, float64 y, float64 w, float64 h) noexcept : x(x), y(y), w(w), h(h) {}

    void set(const ExRect& rc) noexcept { set(rc.x, rc.y, rc.w, rc.h); }
    void set(int32 x, int32 y, int32 w, int32 h) noexcept {
        this->x = (float64)x; this->y = (float64)y; this->w = (float64)w; this->h = (float64)h;
    }
    void set(float64 x, float64 y, float64 w, float64 h) noexcept {
        this->x = x; this->y = y; this->w = w; this->h = h;
    }
    ExglPoint p2() const noexcept { return ExglPoint(x + w, y + h); }
};

struct ExglBox {
    union {
        struct { float64 l, t, r, b; };
        struct { ExglPoint p1, p2; } u;
    };

    ExglBox() noexcept {}
    ExglBox(const ExBox& bx) noexcept : ExglBox(bx.l, bx.t, bx.r, bx.b) {}
    ExglBox(int32 l, int32 t, int32 r, int32 b) noexcept : l((float64)l), t((float64)t), r((float64)r), b((float64)b) {}
    ExglBox(float64 l, float64 t, float64 r, float64 b) noexcept : l(l), t(t), r(r), b(b) {}

    float64 width() const noexcept { return r - l; }
    float64 height() const noexcept { return b - t; }

    void set(const ExBox& bx) noexcept { set(bx.l, bx.t, bx.r, bx.b); }
    void set(int32 l, int32 t, int32 r, int32 b) noexcept {
        this->l = (float64)l; this->t = (float64)t; this->r = (float64)r; this->b = (float64)b;
    }
    void set(float64 l, float64 t, float64 r, float64 b) noexcept {
        this->l = l; this->t = t; this->r = r; this->b = b;
    }
};

struct ExglGradient {
    double x, y, dx, dy;
    struct Stop { double r, g, b, a, offset; } stops[8];
    int count = 0;
    bool owned = false;
};

// Coordinates in the path and clip have already passed through the matrix.
// Saving drawing state never copies or restores the current path.
struct ExglState {
    exgl_matrix_t matrix{1., 0., 0., 1., 0., 0.};
    uint32 color = 0xff000000U;
    exgl_operator_t op = EXGL_OPERATOR_OVER;
    exgl_line_cap_t cap = EXGL_LINE_CAP_BUTT;
    exgl_line_join_t join = EXGL_LINE_JOIN_MITER;
    exgl_antialias_t antialias = EXGL_ANTIALIAS_DEFAULT;
    exgl_fill_rule_t rule = EXGL_FILL_RULE_WINDING;
    double lineWidth = 1.;
    ExBox clipBox{0, 0, 0, 0};
    bool clipped = false;
    ExImage* image = nullptr;
    double imageX = 0., imageY = 0.;
    exgl_matrix_t sourceMatrix{1., 0., 0., 1., 0., 0.};
    ExglGradient gradient{};
    bool linear = false;
    ExglFontFace* font = nullptr;
    double fontSize = 0.;
};

#endif//__exgltypes_h__
