/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglctx_h__
#define __exglctx_h__

#include "exgltypes.h"
#include <algorithm>
#include <optional>

struct ExglGlyph;

// Restore this borrowed window-coordinate clip explicitly before leaving its block.
class ExglClip {
    const ExBox*& current;
    const ExBox* const previous;
    ExBox box;
public:
    ExglClip(ExglCtx* gc, const ExglRect& r) noexcept;
    ~ExglClip() = default;
    ExglClip(const ExglClip&) = delete;
    ExglClip& operator=(const ExglClip&) = delete;

    void restore() noexcept { current = previous; }
};

// Draw context for an EXGL surface. The current path is independent of
// the drawing state pushed and popped by save() and restore().
struct ExglCtx : ExglState {
private:
    ExCanvas* canvas = nullptr;
public:
    struct Face {
        ExglFontFace* crf = nullptr;
        static void initFtLib() {}
        static void finiFtLib() {}
        bool load(const char* path, const char* name);
        void destroy() { crf = nullptr; }
    };
    using Context = ExglCtx;
    using FontFace = ExglFontFace;
    using Surface = ExImage;
    using Matrix = ExglMatrix;
    using Pattern = ExglPattern;
    using Point = ExglPoint;
    using Size = ExglSize;
    using Rect = ExglRect;
    using Box = ExglBox;
    using Color = ExglColor;
    using Text = ExglText;

    ExglCtx(ExCanvas* cv, const ExRegion* region) noexcept;
    ExCanvas* getCanvas() noexcept { return canvas; }
    const ExCanvas* getCanvas() const noexcept { return canvas; }
    ExglCtx* gc() noexcept { return this; }
    const ExglCtx* gc() const noexcept { return this; }
    void fill_rect_rgba(const Rect& r, const Color& c);
    void fill_rect_rgba(double x, double y, double w, double h, const Color& c);
    void set_font(ExglFontFace* gff, double size);
    ExglTextMetrics textMetrics(const char* text) const noexcept;
    void new_path() { newPath(); }
    void close_path() { closePath(); }
    void move_to(double x, double y) { moveTo(x, y); }
    void line_to(double x, double y) { lineTo(x, y); }
    void fill_preserve() { fillPreserve(); }
    void set_line_width(double width) { setLineWidth(width); }
    void set_source_rgb(double r, double g, double b) { setSourceRgb(r, g, b); }
    void set_source_rgba(double r, double g, double b, double a) { setSourceRgba(r, g, b, a); }
    void set_source_surface(Surface* surface, double x, double y) { setSourceSurface(surface, x, y); }
    void set_source(const Pattern& pattern) { setSource(pattern); }
    void paint_with_alpha(double opacity) { paintWithAlpha(opacity); }
    void round_stroke() {
        setLineJoin(ExglLineJoin::Round);
        setLineCap(ExglLineCap::Round);
        setAntialias(ExglAntialias::Gray);
    }

    ExglCtx() = default;
    ~ExglCtx();
    ExglCtx(const ExglCtx&) = delete;
    ExglCtx& operator=(const ExglCtx&) = delete;
    ExImage* target = nullptr;
    struct Vertex { double x, y; bool start, close; };
    static constexpr int PathCapacity = 64;
    static constexpr int SaveCapacity = 8;
    Vertex path[PathCapacity];
    int count = 0;
    int first = 0;
    bool subpathPending = false;
    bool overflow = false;
    ExglStatus error = ExglStatus::Ok;
    int depth = 0;
    std::optional<ExglState> saved[SaveCapacity];

    // Pair create() with destroy(). Never destroy a context borrowed from
    // ExCanvas. getTarget() borrows the current drawing target.
    static ExglCtx* create(ExImage* target) noexcept;
    static void destroy(ExglCtx* gc) noexcept;
    ExImage* getTarget() noexcept { return target; }
    const ExImage* getTarget() const noexcept { return target; }

    // Explicit callback saves include the path. Ordinary save/restore do not.
    [[nodiscard]] bool saveDraw() noexcept;
    void restoreDraw() noexcept;
    void save() noexcept;
    void restore() noexcept;
    void setOperator(ExglOperator value) noexcept { op = value; }
    void setLineWidth(double w) noexcept { lineWidth = w > 0. && w <= 4096. ? w : 0.; }
    void setLineCap(ExglLineCap value) noexcept { cap = value; }
    void setLineJoin(ExglLineJoin value) noexcept { join = value; }
    void setAntialias(ExglAntialias value) noexcept { antialias = value; }
    void setFillRule(ExglFillRule value) noexcept { rule = value; }

    void setSourceRgba(double r, double g, double b, double a) noexcept;
    void setSourceRgb(double r, double g, double b) noexcept { setSourceRgba(r, g, b, 1.); }
    void setSourceSurface(ExImage* source, double x, double y) noexcept;
    void setSource(const ExglPattern& pattern) noexcept;

    void newPath() noexcept;
    void newSubPath() noexcept;
    void moveTo(double x, double y) noexcept;
    void lineTo(double x, double y) noexcept;
    void relMoveTo(double dx, double dy) noexcept;
    void relLineTo(double dx, double dy) noexcept;
    void curveTo(double x1, double y1, double x2, double y2, double x3, double y3) noexcept;
    void closePath() noexcept;
    void rectangle(double x, double y, double w, double h) noexcept;
    void arc(double x, double y, double radius, double start, double end) noexcept;
    void arcNegative(double x, double y, double radius, double start, double end) noexcept;
    bool hasCurrentPoint() const noexcept;
    void getCurrentPoint(double& x, double& y) const noexcept;

    void paint();
    void paintWithAlpha(double alpha);
    void stroke();
    void strokePreserve();
    void fill();
    void fillPreserve();

    // Composite a disjoint image in canvas coordinates, respecting the clip.
    void drawImage(const ExImage& src, double x, double y, double w, double h) noexcept;

    void clipPreserve() noexcept;
    // Replace the window-coordinate damage clip, independent of the path.
    void clip(const ExRegion* region) noexcept;
    void clip();
    void resetClip() noexcept { clipped = false; }
    void clipExtents(double& x0, double& y0, double& x1, double& y1) const noexcept;

    void setFontFace(ExglFontFace* gff) noexcept { font = gff; }
    void setFontSize(double size) noexcept { fontSize = size; }
    ExglFontExtents fontExtents() const noexcept;
    ExglTextExtents textExtents(const char* text) const noexcept;
    // Positioned text and glyphs leave the current point unchanged.
    void drawText(const char* text, double x, double baseline);
    // Consume the borrowed mask before requesting another glyph.
    void blitGlyph(const ExglGlyph& glyph, double x, double baseline);
    void showText(const char* text);

    // Target and path errors take precedence without replacing the stored error.
    ExglStatus status() const noexcept {
        if (!target) return ExglStatus::NullPointer;
        return overflow ? ExglStatus::InvalidPathData : error;
    }
    static ExglStatus statusOf(const ExglCtx* gc) noexcept {
        return gc ? gc->status() : ExglStatus::NullPointer;
    }

    const ExglMatrix& getMatrix() const noexcept { return matrix; }
    void setMatrix(const ExglMatrix& value) noexcept;
    void identityMatrix() noexcept { matrix = {}; }
    void transform(const ExglMatrix& value) noexcept;
    void translate(double x, double y) noexcept;
    void scale(double x, double y) noexcept;
    void rotate(double radians) noexcept;
    void userToDevice(double& x, double& y) const noexcept;
    void deviceToUser(double& x, double& y) const noexcept;

    // Intersect in 64 bits before narrowing coordinates to the target bounds.
    bool intersectDamage(ExBox& box, const ExBox& bounds) const noexcept {
        const int64 l = std::max<int64>(int64(box.l) - ox, bounds.l);
        const int64 t = std::max<int64>(int64(box.t) - oy, bounds.t);
        const int64 r = std::min<int64>(int64(box.r) - ox, bounds.r);
        const int64 b = std::min<int64>(int64(box.b) - oy, bounds.b);
        if (l >= r || t >= b) return false;
        box = ExBox(int32(l), int32(t), int32(r), int32(b));
        return true;
    }

    // A trailing move changes the current point but encloses no area.
    bool isRectangle() const noexcept {
        if (overflow || !(count == 4 || (count == 5 && path[4].start)) ||
            path[1].start || path[2].start || path[3].start) return false;
        const auto* p = path;
        return (p[0].x == p[1].x && p[1].y == p[2].y && p[2].x == p[3].x && p[3].y == p[0].y) ||
               (p[0].y == p[1].y && p[1].x == p[2].x && p[2].y == p[3].y && p[3].x == p[0].x);
    }

private:
    friend class ExCanvas;
    bool drawing() const noexcept { return drawDepth != 0; }
    void reset() noexcept;
    void popState() noexcept;
    // Only a suspended, unfinished path needs vertex storage.
    struct DrawState {
        Vertex* vertices = nullptr;
        int count, first, parent;
        bool pending, overflow;
    } draws[SaveCapacity];
    int drawDepth = 0;
    void appendVertex(double x, double y, bool start) noexcept;
    void appendArc(double x, double y, double radius, double start, double end, int sign) noexcept;
    bool setSourceMatrix() noexcept;
};

#endif//__exglctx_h__
