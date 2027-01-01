/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exgl.h"
#include "excanvas.h"
#include <new>

ExglCtx::ExglCtx(ExCanvas* cv, const ExRegion* region) noexcept : canvas(cv) {
    target = cv->isReady() ? &cv->fbo : nullptr;
    damage = region;
    ox = cv->origin.x;
    oy = cv->origin.y;
}

void ExglCtx::clip(const ExRegion* region) noexcept {
    resetClip();
    clipObj = nullptr;
    damage = region;
    if (canvas) {
        ox = canvas->origin.x;
        oy = canvas->origin.y;
    }
}

bool ExglCtx::saveDraw() noexcept {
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

void ExglCtx::restoreDraw() noexcept {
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

void ExglCtx::reset() noexcept {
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

void ExglCtx::fill_rect_rgba(const Rect& r, const Color& c) {
    fill_rect_rgba(r.x, r.y, r.w, r.h, c);
}

void ExglCtx::set_font(ExglFontFace* gff, double size) {
    setFontFace(gff);
    setFontSize(size);
}

ExglTextMetrics ExglCtx::textMetrics(const char* text) const noexcept {
    const auto te = textExtents(text);
    const auto fe = fontExtents();
    return ExglTextMetrics::from(fe, te);
}

void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color, const ExglRect& box, uint32 flags) {
    exDrawText(gl, text, color, ExglText::align(gl.textMetrics(text), box, flags));
}

void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color, const ExglPoint& point) {
    gl.set_source_rgb(color.r, color.g, color.b);
    gl.drawText(text, point.x, point.y);
}
