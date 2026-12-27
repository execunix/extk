/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifdef EX_RENDER_EXGL
#include "excanvas.h"
#include "exglfont.h"
#include "exglblend.h"
#include "exglbitmap.h"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace {
using Vertex = ExGlContext::Vertex;

uint32 byte(double c) {
    return c <= 0. ? 0 : c >= 1. ? 255 : uint32(c * 255. + .5);
}

uint32 argb(double r, double g, double b, double a) {
    // Match Cairo's 16-bit solid color quantization.
    const auto channel = [](double v) {
        return uint32(std::clamp(v, 0., 1.)*65535. + .5) >> 8;
    };
    return ExARGB(channel(a), channel(r*a), channel(g*a), channel(b*a));
}

// Drawing coordinates are local to the target after subtracting its origin.
// The region is already canonical (disjoint boxes), so a pixel is blended once.
template<class F>
void clipped(const cr_t* c, ExBox bounds, F visit) {
    if (!c->target || !c->target->bits ||
        !bounds.intersect(0, 0, c->target->width, c->target->height)) return;
    if (!c->damage) {
        visit(bounds);
        return;
    }
    for (int i = 0; i < c->damage->n_boxes; ++i) {
        ExBox b = c->damage->boxes[i];
        b.move(-c->ox, -c->oy);
        if (b.intersect(bounds)) visit(b);
    }
}

uint32* row(const ExImage* image, int y) {
    return reinterpret_cast<uint32*>(image->bits + size_t(y) * image->bpl);
}

using ExGlBlend::solid;

void mask(void* user, int x, int y, int w, int h, const uint8* pixels) {
    const auto* c = static_cast<const cr_t*>(user);
    clipped(c, ExBox(x, y, x+w, y+h), [&](ExBox b) {
        for (int j = b.t; j < b.b; ++j) {
            auto* d = row(c->target, j);
            const auto* a = pixels + (j-y)*w;
            for (int i = b.l; i < b.r; ++i) {
                const uint32 coverage = a[i-x];
                if (coverage) d[i] = exglOver(exglScale(c->color, coverage), d[i]);
            }
        }
    });
}

// Integer translations cover the main scene. The scrolling back buffer
// also uses half-pixel horizontal offsets, with transparent pixels outside.
void imageOver(const cr_t* c, uint32 alpha) {
    const auto* src = c->image;
    if (!src || !src->bits || !alpha || (src->flags & ExGlBitmapOp::Transparent)) return;
    const double l = std::floor(c->imageX), t = std::floor(c->imageY + .5);
    if (l < -src->width || t <= -src->height ||
        l >= c->target->width || t >= c->target->height) return;
    const int sx = int(l), sy = int(t);
    const uint32 f = byte(c->imageX - l);
    clipped(c, ExBox(sx, sy, sx+src->width+(f != 0), sy+src->height), [&](ExBox b) {
        for (int y = b.t; y < b.b; ++y) {
            auto* dst = row(c->target, y) + b.l;
            const auto* in = row(src, y-sy);
            const int start = b.l - sx;
            const int width = b.width();
            const bool opaque = (src->flags & ExGlBitmapOp::Opaque) != 0;
            if (!f) {
                if (alpha == 255 && (src->flags & ExGlBitmapOp::Binary))
                    ExGlBlend::binaryRow(dst, in+start, width);
                else
                    ExGlBlend::composite(dst, in+start, width, alpha, opaque);
                continue;
            }
            // The two outer samples have a transparent neighbor. Never
            // read a pixel before/after the row, even at a clipped edge.
            const auto filtered = [&](int i) {
                const int x = start+i;
                const uint32 p = x > 0 ? in[x-1] : 0;
                const uint32 q = x < src->width ? in[x] : 0;
                const uint32 blend = exglScale(p, f) + exglScale(q, 255-f);
                dst[i] = exglOver(exglScale(blend, alpha), dst[i]);
            };
            if (f == 128) {
                const int first = start == 0 ? 1 : 0;
                const int last = width - (start+width > src->width);
                if (first) filtered(0);
                if (last > first)
                    ExGlBlend::halfPixel(dst+first, in+(start+first-1), last-first, alpha, opaque);
                if (last < width) filtered(last);
            } else {
                for (int i = 0; i < width; ++i) filtered(i);
            }
        }
    });
}

// A small lookup table for two-stop gradients. Interpolate straight colors
// before premultiplying. Use the pixel center for projection onto the axis.
struct Ramp {
    uint32 table[256];
    double dx, dy, origin;

    void init(const cr_t* c, uint32 opacity = 255) {
        const auto& g = c->gradient;
        const double square = g.dx*g.dx + g.dy*g.dy;
        const double factor = square ? 255. / square : 0.;
        dx = g.dx * factor;
        dy = g.dy * factor;
        origin = (c->ox + .5 - g.x)*dx + (c->oy + .5 - g.y)*dy + .5;
        const auto& a = g.stops[0];
        const auto& b = g.stops[1];
        for (int i = 0; i < 256; ++i) {
            const double t = i / 255.;
            const uint32 p = argb(a.r + (b.r-a.r)*t, a.g + (b.g-a.g)*t,
                            a.b + (b.b-a.b)*t, a.a + (b.a-a.a)*t);
            table[i] = opacity == 255 ? p : exglScale(p, opacity);
        }
    }

    void span(uint32* d, int y, int left, int right) const {
        double t = origin + left*dx + y*dy;
        for (int x = left; x < right; ++x, t += dx) {
            const uint32 p = table[int(std::clamp(t, 0., 255.))];
            d[x] = exglOver(p, d[x]);
        }
    }
};

void stroke(cr_t* c, Vertex a, Vertex b) {
    const double radius = c->lineWidth * .5;
    const double left = std::min(a.x,b.x), right = std::max(a.x,b.x);
    const double top = std::min(a.y,b.y), bottom = std::max(a.y,b.y);
    const double vx = b.x-a.x, vy = b.y-a.y, len2 = vx*vx + vy*vy;
    if (!len2 || radius <= 0.) return;
    ExBox bounds(int(std::floor(left-radius)), int(std::floor(top-radius)),
                 int(std::ceil(right+radius)), int(std::ceil(bottom+radius)));
    clipped(c, bounds, [&](ExBox box) {
        if (vy == 0. || vx == 0.) {
            // Axis-aligned edges dominate buttons and separators.
            for (int y = box.t; y < box.b; ++y) {
                auto* d = row(c->target, y);
                if (vy == 0.) {
                    const double h = std::min(y+1., top+radius) - std::max(double(y), top-radius);
                    solid(d+box.l, box.width(), exglScale(c->color, byte(h)));
                } else {
                    for (int x = box.l; x < box.r; ++x) {
                        const double w = std::min(x+1., left+radius) - std::max(double(x), left-radius);
                        d[x] = exglOver(exglScale(c->color, byte(w)), d[x]);
                    }
                }
            }
        } else {
            for (int y = box.t; y < box.b; ++y) {
                auto* d = row(c->target, y);
                for (int x = box.l; x < box.r; ++x) {
                    const double px = x+.5-a.x, py = y+.5-a.y;
                    const double t = std::clamp((px*vx + py*vy) / len2, 0., 1.);
                    const double dx = px - t*vx, dy = py - t*vy;
                    const auto cover = byte(radius + .5 - std::sqrt(dx*dx + dy*dy));
                    d[x] = exglOver(exglScale(c->color, cover), d[x]);
                }
            }
        }
    });
}
} // namespace

// This adapter implements only the cr_* calls used by the demo. Each draw
// owns its path and paint state on the stack. No Cairo objects are created.
ExCairo::ExCairo(const ExCanvas* target, const ExRegion* damage) noexcept : canvas(target) {
    local.target = &canvas->gc;
    local.damage = damage;
    local.ox = canvas->origin.x;
    local.oy = canvas->origin.y;
}
ExCairo::~ExCairo() noexcept = default;

cr_status_t cr_status(cr_t* c) {
    if (!c || !c->target) return CR_STATUS_NULL_POINTER;
    return c->overflow ? CR_STATUS_INVALID_PATH_DATA : CR_STATUS_SUCCESS;
}
void cr_surface_flush(cr_surface_t*) {} // All EXGL writes are synchronous.
void cr_surface_mark_dirty(cr_surface_t* s) {
    if (s) s->flags &= ~ExGlBitmapOp::AlphaMask;
}
void cr_surface_mark_dirty_rectangle(cr_surface_t* s, int32, int32, int32, int32) {
    cr_surface_mark_dirty(s);
}
void cr_set_source_rgba(cr_t* c, double r, double g, double b, double a) {
    c->linear = false;
    c->image = nullptr;
    c->color = argb(r, g, b, a);
}
void cr_set_source_rgb(cr_t* c, double r, double g, double b) {
    cr_set_source_rgba(c, r, g, b, 1.);
}
void cr_set_source_surface(cr_t* c, cr_surface_t* image, double x, double y) {
    c->image = image;
    c->imageX = x - c->ox;
    c->imageY = y - c->oy;
    c->linear = false;
}
void cr_set_operator(cr_t* c, cr_operator_t op) { c->clear = op == CR_OPERATOR_CLEAR; }
void cr_paint_with_alpha(cr_t* c, double alpha) {
    const uint32 opacity = byte(alpha);
    if (!opacity) return;
    if (!c->clear && c->image) {
        imageOver(c, opacity);
        return;
    }
    Ramp ramp;
    if (!c->clear && c->linear) ramp.init(c, opacity);
    clipped(c, ExBox(0, 0, c->target->width, c->target->height), [&](ExBox b) {
        for (int y = b.t; y < b.b; ++y) {
            auto* d = row(c->target, y) + b.l;
            if (c->clear) {
                if (opacity == 255) std::fill_n(d, b.width(), 0U);
                else for (int x = 0; x < b.width(); ++x) d[x] = exglScale(d[x], 255 - opacity);
            } else if (c->linear) {
                ramp.span(row(c->target, y), y, b.l, b.r);
            } else {
                solid(d, b.width(), exglScale(c->color, opacity));
            }
        }
    });
}
void cr_paint(cr_t* c) { cr_paint_with_alpha(c, 1.); }

void cr_pattern_add_color_stop_rgba(cr_pattern_t* g, double t, double r, double green, double b, double a) {
    g->stops[t >= .5] = {r, green, b, a};
}
void cr_pattern_add_color_stop_rgb(cr_pattern_t* g, double t, double r, double green, double b) {
    cr_pattern_add_color_stop_rgba(g, t, r, green, b, 1.);
}
void cr_set_source(cr_t* c, cr_pattern_t* g) {
    if (&c->gradient != g) c->gradient = *g;
    c->linear = true;
    c->image = nullptr;
}
void cr_pattern_destroy(cr_pattern_t*) {} // ExCairo::linear returns draw-local storage.
void cr_new_path(cr_t* c) {
    c->count = 0;
    c->closed = c->overflow = false;
}
void cr_line_to(cr_t* c, double x, double y) {
    x -= c->ox; y -= c->oy;
    if (c->count == cr_t::PathCapacity || !(std::abs(x) <= 1.e8 && std::abs(y) <= 1.e8)) {
        c->overflow = true;
        return;
    }
    c->path[c->count++] = {x, y};
}
void cr_move_to(cr_t* c, double x, double y) {
    cr_new_path(c);
    cr_line_to(c, x, y);
}
void cr_close_path(cr_t* c) { c->closed = true; }

void cr_fill_preserve(cr_t* c) {
    if (c->count < 3 || c->overflow) return;
    double left = c->path[0].x, right = left, top = c->path[0].y, bottom = top;
    for (int i = 1; i < c->count; ++i) {
        left = std::min(left, c->path[i].x); right = std::max(right, c->path[i].x);
        top = std::min(top, c->path[i].y); bottom = std::max(bottom, c->path[i].y);
    }
    Ramp ramp;
    if (c->linear) ramp.init(c);
    clipped(c, ExBox(int(std::floor(left)), int(std::floor(top)),
                     int(std::ceil(right)), int(std::ceil(bottom))), [&](ExBox box) {
        // A single intersection interval per scanline for convex polygons.
        for (int y = box.t; y < box.b; ++y) {
            double lo = right, hi = left;
            const double cy = y + .5;
            for (int i = 0, j = c->count-1; i < c->count; j = i++) {
                const Vertex& a = c->path[j];
                const Vertex& b = c->path[i];
                if ((a.y <= cy) == (b.y <= cy)) continue;
                const double x = a.x + (cy-a.y)*(b.x-a.x)/(b.y-a.y);
                lo = std::min(lo, x);
                hi = std::max(hi, x);
            }
            const int l = std::max(box.l, int(std::ceil(lo-.5)));
            const int r = std::min(box.r, int(std::ceil(hi-.5)));
            if (l >= r) continue;
            auto* d = row(c->target, y);
            if (c->linear) ramp.span(d, y, l, r);
            else solid(d+l, r-l, c->color);
        }
    });
}

// This backend has one fixed gray coverage stroke style.
void cr_set_line_width(cr_t* c, double w) { c->lineWidth = w > 0. && w <= 4096. ? w : 0.; }
void cr_set_line_cap(cr_t*, cr_line_cap_t) {}
void cr_set_line_join(cr_t*, cr_line_join_t) {}
void cr_set_antialias(cr_t*, cr_antialias_t) {}
void cr_stroke(cr_t* c) {
    if (!c->overflow && c->count >= 2) {
        for (int i = 1; i < c->count; ++i) stroke(c, c->path[i-1], c->path[i]);
        if (c->closed) stroke(c, c->path[c->count-1], c->path[0]);
    }
    cr_new_path(c);
}

void ExCairo::fill_rect_rgba(const Rect& r, const Color& c) {
    fill_rect_rgba(r.x, r.y, r.w, r.h, c);
}

void ExCairo::fill_rect_rgba(double x, double y, double w, double h, const Color& color) {
    cr_set_source_rgba(cr(), color.r, color.g, color.b, color.a);
    x -= local.ox; y -= local.oy;
    const double l = std::max(0., x), t = std::max(0., y);
    const double r = std::min(x+w, double(local.target->width));
    const double b = std::min(y+h, double(local.target->height));
    if (!(l < r && t < b)) return;
    clipped(cr(), ExBox(int(l+.5), int(t+.5), int(r+.5), int(b+.5)), [&](ExBox box) {
        for (int i = box.t; i < box.b; ++i)
            solid(row(local.target, i)+box.l, box.width(), local.color);
    });
}

void ExCairo::set_font(cr_font_face_t* font, double size) {
    local.font = font;
    local.fontSize = size;
    exglFontExtents(font, size, &canvas->fe);
}
void ExCairo::text_extent(cr_t*, cr_font_face_t* font, double size,
                          const char* text, cr_text_extents_t* te) {
    exglTextExtents(font, size, text, te);
}
ExCairo::Point ExCairo::text_align(const cr_font_extents_t& fe, const cr_text_extents_t& te,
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
ExCairo::Point ExCairo::text_align(const char* text, const Rect& r, uint32 align) {
    cr_text_extents_t te;
    exglTextExtents(local.font, local.fontSize, text, &te);
    return text_align(canvas->fe, te, r, align);
}
void exglText(ExGlContext* c, const char* text, double x, double y) {
    exglDrawText(c->font, c->fontSize, text, x-c->ox, y-c->oy, c, mask);
}
void ExCairo::show_text(const char* text, const Color& color, const Rect& r, uint32 align) {
    show_text(text, color, text_align(text, r, align));
}
void ExCairo::show_text(const char* text, const Color& color, const Point& p) {
    show_text(text, color.r, color.g, color.b, p.x, p.y);
}
void ExCairo::show_text(const char* text, double r, double g, double b, double x, double y) {
    cr_set_source_rgb(cr(), r, g, b);
    exglText(cr(), text, x, y);
}
#endif // EX_RENDER_EXGL
