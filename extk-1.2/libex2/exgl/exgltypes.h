/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exgltypes_h__
#define __exgltypes_h__

#include "exgeomet.h"
#include "exglmatrix.h"
#include "exglpattern.h"

struct ExglFontFace;
struct ExglCtx;
struct ExRegion;

// Alpha takes a byte. AlphaOr replaces RGB and ORs both alpha bytes.
enum class ExglFillMode { Replace, Rgb, Alpha, AlphaOr };
enum class ExglBlitMode { Copy, Alpha, Over };

enum class ExglStatus {
    Ok = 0, NullPointer, InvalidPathData, InvalidRestore,
    InvalidMatrix, InvalidClip, StackOverflow, InvalidSize
};
enum class ExglOperator { Clear, Source, Over };
enum class ExglFillRule { Winding, EvenOdd };
enum class ExglLineCap { Butt, Round, Square };
enum class ExglLineJoin { Miter, Round, Bevel };
enum class ExglAntialias { Default, Disabled, Gray };
enum class ExglFormat { Argb32 };

struct ExglFontExtents {
    double ascent, descent, height, max_x_advance, max_y_advance;
};
struct ExglTextExtents {
    double x_bearing, y_bearing, width, height, x_advance, y_advance;
};

// Horizontal ink bounds and vertical line metrics for baseline placement.
struct ExglTextMetrics {
    float64 xBearing, width, height, descent;

    template<class FontExtents, class TextExtents>
    static ExglTextMetrics from(const FontExtents& fe, const TextExtents& te) noexcept {
        return {te.x_bearing, te.width, fe.height, fe.descent};
    }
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

// Shared baseline placement for measured text and shaped lines.
struct ExglText {
    static constexpr uint32 Left    = (1U << 0);
    static constexpr uint32 Right   = (2U << 0);
    static constexpr uint32 Center  = (0U << 0);
    static constexpr uint32 Top     = (1U << 2);
    static constexpr uint32 Bottom  = (2U << 2);
    static constexpr uint32 VCenter = (0U << 2);

    static ExglPoint align(const ExglTextMetrics& m, const ExglRect& r, uint32 flags = 0U) noexcept {
        double x = r.x - m.xBearing;
        double y = r.y - m.descent;
        switch (flags & (Left | Right)) {
            case Center: x += (r.w - m.width) * .5; break;
            case Right: x += r.w - m.width; break;
        }
        switch (flags & (Top | Bottom)) {
            case VCenter: y += (r.h + m.height) * .5; break;
            case Bottom: y += r.h; break;
            default: y += m.height;
        }
        return ExglPoint(x, y);
    }
};

// Coordinates in the path and clip have already passed through the matrix.
// Saving drawing state never copies or restores the current path.
struct ExglState {
protected:
    ExglMatrix matrix{};
public:
    uint32 color = 0xff000000U; // Premultiplied ARGB32 from setSourceRgba().
    ExglOperator op = ExglOperator::Over;
    ExglLineCap cap = ExglLineCap::Butt;
    ExglLineJoin join = ExglLineJoin::Miter;
    ExglAntialias antialias = ExglAntialias::Default;
    ExglFillRule rule = ExglFillRule::Winding;
    double lineWidth = 1.;
    int ox = 0, oy = 0;
    const ExRegion* damage = nullptr;
    const ExBox* clipObj = nullptr; // borrowed widget clip, independent of resetClip()
    ExBox clipBox{0, 0, 0, 0};
    bool clipped = false;
    ExImage* image = nullptr;
    double imageX = 0., imageY = 0.;
    ExglMatrix sourceMatrix{};
    ExglPattern gradient{};
    bool linear = false;
    ExglFontFace* font = nullptr;
    double fontSize = 0.;
};

#endif//__exgltypes_h__
