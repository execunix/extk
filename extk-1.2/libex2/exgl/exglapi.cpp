/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "excanvas.h"
#include "exglfont.h"
#include "exglpixel.h"
#include <algorithm>
#include <cmath>
#include <new>

Exgl::Exgl(const ExCanvas* target, const ExRegion* damage) noexcept : canvas(target) {
    local.target = &canvas->gc;
    local.damage = damage;
    local.ox = canvas->origin.x;
    local.oy = canvas->origin.y;
}

Exgl::~Exgl() noexcept = default;

void exgl_set_source_rgba(ExglCtx* c, double r, double g, double b, double a) {
    if (!c) return;
    c->linear = false;
    exgl_surface_destroy(c->image);
    c->image = nullptr;
    c->color = exglArgb(r, g, b, a);
}
void exgl_set_source_rgb(ExglCtx* c, double r, double g, double b) {
    exgl_set_source_rgba(c, r, g, b, 1.);
}
void exgl_set_source_surface(ExglCtx* c, ExImage* image, double x, double y) {
    if (!c) return;
    if (exgl_surface_status(image) || !std::isfinite(x) || !std::isfinite(y)) {
        c->error = image ? EXGL_STATUS_INVALID_SIZE : EXGL_STATUS_NULL_POINTER;
        return;
    }
    exgl_surface_reference(image);
    exgl_surface_destroy(c->image);
    c->image = image;
    c->sourceMatrix = c->matrix;
    exgl_matrix_invert(&c->sourceMatrix);
    c->imageX = x - c->ox;
    c->imageY = y - c->oy;
    c->linear = false;
}

void exgl_pattern_add_color_stop_rgba(ExglGradient* g, double t, double r, double green, double b, double a) {
    if (!g || g->count == 8 || !std::isfinite(t)) return;
    t = std::clamp(t, 0., 1.);
    int i = g->count++;
    while (i && g->stops[i-1].offset > t) {
        g->stops[i] = g->stops[i-1];
        --i;
    }
    g->stops[i] = {r, green, b, a, t};
}
void exgl_pattern_add_color_stop_rgb(ExglGradient* g, double t, double r, double green, double b) {
    exgl_pattern_add_color_stop_rgba(g, t, r, green, b, 1.);
}
void exgl_set_source(ExglCtx* c, ExglGradient* g) {
    if (!c || !g) return;
    if (!std::isfinite(g->x) || !std::isfinite(g->y) ||
        !std::isfinite(g->dx) || !std::isfinite(g->dy)) {
        c->error = EXGL_STATUS_INVALID_PATH_DATA;
        return;
    }
    c->gradient = *g;
    c->gradient.owned = false;
    c->sourceMatrix = c->matrix;
    exgl_matrix_invert(&c->sourceMatrix);
    c->linear = true;
    exgl_surface_destroy(c->image);
    c->image = nullptr;
}
exgl_pattern_t* exgl_pattern_create_linear(double x, double y, double x1, double y1)
{
    auto* g = new (std::nothrow) exgl_pattern_t{x, y, x1-x, y1-y, {}};
    if (g) g->owned = true;
    return g;
}

void exgl_pattern_destroy(exgl_pattern_t* g) { if (g && g->owned) delete g; }

void Exgl::fill_rect_rgba(const Rect& r, const Color& c) {
    fill_rect_rgba(r.x, r.y, r.w, r.h, c);
}

void Exgl::set_font(ExglFontFace* font, double size) {
    local.font = font;
    local.fontSize = size;
    exglFontExtents(font, size, &canvas->fe);
}
void Exgl::text_extent(ExglCtx*, ExglFontFace* font, double size,
                          const char* text, exgl_text_extents_t* te) {
    exglTextExtents(font, size, text, te);
}
Exgl::Point Exgl::text_align(const exgl_font_extents_t& fe, const exgl_text_extents_t& te,
                                   const Rect& r, uint32 align) {
    double x = r.x - te.x_bearing;
    double y = r.y - fe.descent;
    switch (align & 3U) {
        case Center: x += (r.w - te.width) * .5; break;
        case Right: x += r.w - te.width; break;
    }
    switch (align & 12U) {
        case VCenter: y += (r.h + fe.height) * .5; break;
        case Bottom: y += r.h; break;
        default: y += fe.height;
    }
    return Point(x, y);
}
Exgl::Point Exgl::text_align(const char* text, const Rect& r, uint32 align) {
    exgl_text_extents_t te;
    exglTextExtents(local.font, local.fontSize, text, &te);
    // The canvas cache may describe a different scope or a saved font.
    exgl_font_extents_t fe;
    exglFontExtents(local.font, local.fontSize, &fe);
    return text_align(fe, te, r, align);
}

void Exgl::show_text(const char* text, const Color& color, const Rect& r, uint32 align) {
    show_text(text, color, text_align(text, r, align));
}
void Exgl::show_text(const char* text, const Color& color, const Point& p) {
    show_text(text, color.r, color.g, color.b, p.x, p.y);
}
void Exgl::show_text(const char* text, double r, double g, double b, double x, double y) {
    exgl_set_source_rgb(cr(), r, g, b);
    exglText(cr(), text, x, y);
}
