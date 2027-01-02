/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exgl.h"
#include "excanvas.h"
#include "eximage.h"
#include "exglfont.h"
#include "exglpixel.h"
#include <algorithm>
#include <cmath>
#include <new>

ExglClip::ExglClip(ExglCtx* gc, const ExglRect& r) noexcept
    : current(gc->clipObj), previous(current),
      box(int(std::round(r.x)) - gc->ox, int(std::round(r.y)) - gc->oy,
          int(std::round(r.x + r.w)) - gc->ox, int(std::round(r.y + r.h)) - gc->oy)
{
    if (previous && !box.intersect(*previous)) box.init0();
    current = &box;
}

ExglCtx* ExglCtx::create(ExImage* target) noexcept
{
    if (ExglSurface::status(target) != ExglStatus::Ok) return nullptr;
    auto* const gc = new (std::nothrow) ExglCtx;
    if (gc) {
        gc->target = ExglSurface::retain(target);
    }
    return gc;
}

ExglCtx::ExglCtx(ExCanvas* cv, const ExRegion* region) noexcept : canvas(cv)
{
    target = cv->isReady() ? &cv->fbo : nullptr;
    damage = region;
    ox = cv->origin.x;
    oy = cv->origin.y;
}

ExglCtx::~ExglCtx()
{
    for (auto& draw : draws) delete[] draw.vertices;
    ExglSurface::release(image);
    for (int i = 0; i < depth; ++i) ExglSurface::release(saved[i]->image);
}

void ExglCtx::destroy(ExglCtx* gc) noexcept
{
    if (!gc) return;
    auto* const target = gc->getTarget();
    delete gc;
    ExglSurface::release(target);
}

const char* exglStatusToString(ExglStatus status) noexcept
{
    switch (status) {
        case ExglStatus::Ok: return "success";
        case ExglStatus::NullPointer: return "missing surface or context";
        case ExglStatus::InvalidPathData: return "invalid or oversized path";
        case ExglStatus::InvalidRestore: return "restore without save";
        case ExglStatus::InvalidMatrix: return "singular or nonfinite matrix";
        case ExglStatus::InvalidClip: return "clip must be an axis-aligned rectangle";
        case ExglStatus::StackOverflow: return "save stack full";
        case ExglStatus::InvalidSize: return "invalid surface size";
    }
    return "unknown status";
}

void ExglCtx::reset() noexcept
{
    static const ExglState defaults;
    ExglSurface::release(image);
    while (depth > 0) {
        auto& state = saved[--depth];
        ExglSurface::release(state->image);
        state.reset();
    }
    static_cast<ExglState&>(*this) = defaults;
    newPath();
    error = ExglStatus::Ok;
}

void ExglCtx::save() noexcept
{
    if (error != ExglStatus::Ok) return;
    if (depth == ExglCtx::SaveCapacity) {
        error = ExglStatus::StackOverflow;
        return;
    }
    ExglSurface::retain(image);
    saved[depth++].emplace(static_cast<const ExglState&>(*this));
}

void ExglCtx::restore() noexcept
{
    if (error != ExglStatus::Ok) return;
    if (depth == drawDepth) {
        error = ExglStatus::InvalidRestore;
        return;
    }
    popState();
}

void ExglCtx::popState() noexcept
{
    ExglSurface::release(image);
    auto& state = saved[--depth];
    static_cast<ExglState&>(*this) = *state;
    state.reset();
}

bool ExglCtx::saveDraw() noexcept
{
    if (error != ExglStatus::Ok || depth == SaveCapacity) {
        if (canvas) canvas->drawFailed = true;
        return false;
    }
    auto& draw = draws[depth];
    if (count) {
        draw.vertices = new (std::nothrow) Vertex[count];
        if (!draw.vertices) {
            if (canvas) canvas->drawFailed = true;
            return false;
        }
        std::copy_n(path, count, draw.vertices);
    }
    draw.count = count;
    draw.first = first;
    draw.pending = subpathPending;
    draw.overflow = overflow;
    draw.parent = drawDepth;
    save();
    drawDepth = depth;
    newPath();
    return true;
}

void ExglCtx::restoreDraw() noexcept
{
    if (!drawDepth) {
        error = ExglStatus::InvalidRestore;
        return;
    }
    // A failing paint hook may leave local saves or an error behind.
    if (canvas && (status() != ExglStatus::Ok || depth != drawDepth)) canvas->drawFailed = true;
    while (depth > drawDepth) popState();
    popState();
    error = ExglStatus::Ok;
    auto& draw = draws[depth];
    drawDepth = draw.parent;
    count = draw.count;
    first = draw.first;
    subpathPending = draw.pending;
    overflow = draw.overflow;
    if (draw.vertices) {
        std::copy_n(draw.vertices, count, path);
        delete[] draw.vertices;
        draw.vertices = nullptr;
    }
}

void ExglCtx::setSourceRgba(double r, double g, double b, double a) noexcept
{
    linear = false;
    ExglSurface::release(image);
    image = nullptr;
    color = exglArgb(r, g, b, a);
}

bool ExglCtx::setSourceMatrix() noexcept
{
    if (error != ExglStatus::Ok) return false;
    auto inverse = getMatrix();
    if (!inverse.tryInvert()) {
        error = ExglStatus::InvalidMatrix;
        return false;
    }
    sourceMatrix = inverse;
    return true;
}

void ExglCtx::setSourceSurface(ExImage* source, double x, double y) noexcept
{
    if (ExglSurface::status(source) != ExglStatus::Ok || !std::isfinite(x) || !std::isfinite(y)) {
        error = source ? ExglStatus::InvalidSize : ExglStatus::NullPointer;
        return;
    }
    if (!setSourceMatrix()) return;
    ExglSurface::retain(source);
    ExglSurface::release(image);
    image = source;
    imageX = x - ox;
    imageY = y - oy;
    linear = false;
}

void ExglCtx::setSource(const ExglPattern& pattern) noexcept
{
    if (!std::isfinite(pattern.x1() - pattern.x0()) ||
        !std::isfinite(pattern.y1() - pattern.y0())) {
        error = ExglStatus::InvalidPathData;
        return;
    }
    if (!setSourceMatrix()) return;
    gradient = pattern;
    linear = true;
    ExglSurface::release(image);
    image = nullptr;
}

void ExglCtx::setMatrix(const ExglMatrix& value) noexcept
{
    if (error != ExglStatus::Ok) return;
    auto inverse = value;
    if (!inverse.tryInvert()) error = ExglStatus::InvalidMatrix;
    else matrix = value;
}

void ExglCtx::transform(const ExglMatrix& value) noexcept
{
    // Apply the new transform in user space before the current matrix.
    setMatrix(value.then(matrix));
}

void ExglCtx::translate(double x, double y) noexcept
{
    transform(ExglMatrix::translation(x, y));
}

void ExglCtx::scale(double x, double y) noexcept
{
    transform(ExglMatrix::scaling(x, y));
}

void ExglCtx::rotate(double radians) noexcept
{
    transform(ExglMatrix::rotation(radians));
}

void ExglCtx::userToDevice(double& x, double& y) const noexcept
{
    matrix.transformPoint(x, y);
    x -= ox;
    y -= oy;
}

void ExglCtx::deviceToUser(double& x, double& y) const noexcept
{
    auto inverse = matrix;
    if (!inverse.tryInvert()) return;
    x += ox;
    y += oy;
    inverse.transformPoint(x, y);
}

void ExglCtx::clip(const ExRegion* region) noexcept
{
    resetClip();
    clipObj = nullptr;
    damage = region;
    if (canvas) {
        ox = canvas->origin.x;
        oy = canvas->origin.y;
    }
}

void ExglCtx::clipPreserve() noexcept
{
    if (error != ExglStatus::Ok) return;
    ExBox box(0, 0, 0, 0);
    if (count > 1 || overflow) {
        const auto* p = path;
        if (!isRectangle()) {
            error = ExglStatus::InvalidClip;
            return;
        }
        const auto edge = [](double v) { return int(std::ceil(v - .5)); };
        box = ExBox(edge(std::min(p[0].x, p[2].x)), edge(std::min(p[0].y, p[2].y)),
                    edge(std::max(p[0].x, p[2].x)), edge(std::max(p[0].y, p[2].y)));
    }
    if (clipped && !box.intersect(clipBox)) box = ExBox(0, 0, 0, 0);
    clipBox = box;
    clipped = true;
}

void ExglCtx::clip()
{
    clipPreserve();
    newPath();
}

void ExglCtx::clipExtents(double& x0, double& y0, double& x1, double& y1) const noexcept
{
    if (!target) return;
    ExBox b(0, 0, target->width, target->height);
    bool visible = (!clipped || b.intersect(clipBox)) && (!clipObj || b.intersect(*clipObj));
    if (visible && damage) {
        ExBox extent(0, 0, 0, 0);
        visible = false;
        for (int i = 0; i < damage->n_boxes; ++i) {
            ExBox box = damage->boxes[i];
            if (!intersectDamage(box, b)) continue;
            if (!visible) extent = box;
            else {
                extent.l = std::min(extent.l, box.l);
                extent.t = std::min(extent.t, box.t);
                extent.r = std::max(extent.r, box.r);
                extent.b = std::max(extent.b, box.b);
            }
            visible = true;
        }
        b = extent;
    }
    if (!visible) {
        x0 = x1 = y0 = y1 = 0.;
        return;
    }
    x0 = y0 = HUGE_VAL;
    x1 = y1 = -HUGE_VAL;
    for (int i = 0; i < 4; ++i) {
        double x = i & 1 ? b.r : b.l, y = i & 2 ? b.b : b.t;
        deviceToUser(x, y);
        x0 = std::min(x0, x); y0 = std::min(y0, y);
        x1 = std::max(x1, x); y1 = std::max(y1, y);
    }
}

void ExglCtx::fill_rect_rgba(const ExglRect& r, const ExglColor& c)
{
    fill_rect_rgba(r.x, r.y, r.w, r.h, c);
}

void ExglCtx::set_font(ExglFontFace* gff, double size)
{
    setFontFace(gff);
    setFontSize(size);
}

ExglFontExtents ExglCtx::fontExtents() const noexcept
{
    ExglFontExtents fe;
    exglFontExtents(font, fontSize, &fe);
    return fe;
}

ExglTextExtents ExglCtx::textExtents(const char* text) const noexcept
{
    ExglTextExtents te;
    exglTextExtents(font, fontSize, text, &te);
    return te;
}

void ExglCtx::showText(const char* text)
{
    if (!text || error != ExglStatus::Ok) return;
    double x = 0., y = 0.;
    getCurrentPoint(x, y);
    const auto ext = textExtents(text);
    drawText(text, x, y);
    moveTo(x + ext.x_advance, y + ext.y_advance);
}

ExglTextMetrics ExglCtx::textMetrics(const char* text) const noexcept
{
    const auto te = textExtents(text);
    const auto fe = fontExtents();
    return ExglTextMetrics::from(fe, te);
}

void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color, const ExglRect& box, uint32 flags)
{
    exDrawText(gl, text, color, ExglText::align(gl.textMetrics(text), box, flags));
}

void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color, const ExglPoint& point)
{
    gl.set_source_rgb(color.r, color.g, color.b);
    gl.drawText(text, point.x, point.y);
}
