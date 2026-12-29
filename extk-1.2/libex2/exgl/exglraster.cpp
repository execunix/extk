/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglapi.h"
#include "exglbitmap.h"
#include "exglblend.h"
#include "exglfont.h"
#include "eximage.h"
#include <algorithm>
#include <cmath>

namespace {
using Vertex = ExglCtx::Vertex;

uint32 byte(double c) {
    return !(c > 0.) ? 0 : c >= 1. ? 255 : uint32(c * 255. + .5);
}

// Drawing coordinates are local to the target after subtracting its origin.
// The region is already canonical (disjoint boxes), so a pixel is blended once.
template<class F>
void clipped(const ExglCtx* c, ExBox bounds, F visit) {
    if (c->error || !c->target || !c->target->bits ||
        !bounds.intersect(0, 0, c->target->width, c->target->height)) return;
    if (c->clipped && !bounds.intersect(c->clipBox)) return;
    if (c->clip && !bounds.intersect(*c->clip)) return;
    // A previously cached source may now be a drawing destination.
    if (c->target->flags & ExglBitmapOp::AlphaMask)
        exgl_surface_mark_dirty(const_cast<ExImage*>(c->target));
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

using ExglBlend::solid;

// The two outer samples have a transparent neighbor.
uint32 filteredPixel(const uint32* in, int width, int x, uint32 fraction) noexcept {
    const uint32 p = x > 0 ? in[x-1] : 0;
    const uint32 q = x < width ? in[x] : 0;
    return exglScale(p, fraction) + exglScale(q, 255-fraction);
}

// Integer translations cover the main scene. The scrolling back buffer
// also uses half-pixel horizontal offsets, with transparent pixels outside.
void imageOver(const ExglCtx* c, uint32 alpha) {
    const auto* src = c->image;
    if (!src || !src->bits || !alpha || (src->flags & ExglBitmapOp::Transparent)) return;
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
            const bool opaque = (src->flags & ExglBitmapOp::Opaque) != 0;
            if (!f) {
                if (alpha == 255 && (src->flags & ExglBitmapOp::Binary))
                    ExglBlend::binaryRow(dst, in+start, width);
                else
                    ExglBlend::composite(dst, in+start, width, alpha, opaque);
                continue;
            }
            const auto filtered = [&](int i) {
                const uint32 blend = filteredPixel(in, src->width, start+i, f);
                dst[i] = exglOver(exglScale(blend, alpha), dst[i]);
            };

            if (f == 128) {
                const int first = start == 0 ? 1 : 0;
                const int last = width - (start+width > src->width);
                if (first) filtered(0);
                if (last > first)
                    ExglBlend::halfPixel(dst+first, in+(start+first-1), last-first, alpha, opaque);
                if (last < width) filtered(last);
            } else {
                for (int i = 0; i < width; ++i) filtered(i);
            }
        }
    });
}

// A small lookup table for linear gradients. Interpolate straight colors
// before premultiplying. Use the pixel center for projection onto the axis.
struct Ramp {
    uint32 table[256];
    double dx, dy, origin;

    void init(const ExglCtx* c, uint32 opacity = 255) {
        const auto& g = c->gradient;
        const double square = g.dx*g.dx + g.dy*g.dy;
        const double factor = square ? 255. / square : 0.;
        const auto& m = c->sourceMatrix;
        dx = (g.dx*m.xx + g.dy*m.yx) * factor;
        dy = (g.dx*m.xy + g.dy*m.yy) * factor;
        origin = (c->ox+.5)*dx + (c->oy+.5)*dy +
            ((m.x0-g.x)*g.dx + (m.y0-g.y)*g.dy)*factor + .5;
        int j = 0;
        for (int i = 0; i < 256; ++i) {
            const double u = i / 255.;
            while (j+1 < g.count && u >= g.stops[j+1].offset) ++j;
            const auto& a = g.stops[j];
            const auto& b = g.stops[j+1 < g.count ? j+1 : j];
            const double t = b.offset > a.offset ? std::clamp((u-a.offset)/(b.offset-a.offset), 0., 1.) : 0.;
            const uint32 p = exglArgb(a.r + (b.r-a.r)*t, a.g + (b.g-a.g)*t,
                            a.b + (b.b-a.b)*t, a.a + (b.a-a.a)*t);
            table[i] = opacity == 255 ? p : exglScale(p, opacity);
        }
    }

    static int index(double t) { return !(t > 0.) ? 0 : t >= 255. ? 255 : int(t); }

    void span(uint32* d, int y, int left, int right) const {
        double t = origin + left*dx + y*dy;
        for (int x = left; x < right; ++x, t += dx) {
            const uint32 p = table[index(t)];
            d[x] = exglOver(p, d[x]);
        }
    }
};

bool plainImage(const exgl_t* c)
{
    const auto& m = c->sourceMatrix;
    return m.xx == 1. && m.yy == 1. && !m.xy && !m.yx && !m.x0 && !m.y0;
}

uint32 sampleImage(const exgl_t* c, int x, int y) noexcept {
    const auto* s = c->image;
    if (!s->bits) return 0;
    const auto& m = c->sourceMatrix;
    if (m.xx == 1. && m.yy == 1. && !m.xy && !m.yx) {
        // Use the same horizontal filter and vertical rounding as imageOver.
        const double offset = c->imageX - m.x0;
        const double left = std::floor(offset);
        const double u = x - left, v = y - std::floor(c->imageY - m.y0 + .5);
        if (!(u >= 0 && u <= s->width && v >= 0 && v < s->height)) return 0;
        return filteredPixel(row(s, int(v)), s->width, int(u), byte(offset-left));
    }
    double u = x+.5+c->ox, v = y+.5+c->oy;
    exgl_matrix_transform_point(&m, &u, &v);
    u -= c->imageX + c->ox;
    v -= c->imageY + c->oy;
    return u >= 0 && v >= 0 && u < s->width && v < s->height ? row(s, int(v))[int(u)] : 0;
}

void shade(const exgl_t* c, const Ramp& ramp, int y, int l, int r, uint32 coverage)
{
    auto* d = row(c->target, y);
    if (c->op == EXGL_OPERATOR_OVER && !c->image) {
        if (!c->linear) {
            solid(d+l, r-l, exglScale(c->color, coverage));
            return;
        }
        if (coverage == 255) {
            ramp.span(d, y, l, r);
            return;
        }
    }
    for (int x = l; x < r; ++x) {
        uint32 p = c->color;
        if (c->op == EXGL_OPERATOR_CLEAR) p = 0;
        else if (c->image) p = sampleImage(c, x, y);
        else if (c->linear) {
            p = ramp.table[Ramp::index(ramp.origin + x*ramp.dx + y*ramp.dy)];
        }
        const uint32 src = exglScale(p, coverage);
        d[x] = c->op == EXGL_OPERATOR_OVER ? exglOver(src, d[x]) : src + exglScale(d[x], 255-coverage);
    }
}

struct TextMask {
    const exgl_t* context;
    Ramp ramp;
};

void mask(void* user, int x, int y, int w, int h, const uint8* pixels) {
    const auto& text = *static_cast<const TextMask*>(user);
    const auto* c = text.context;
    const bool simple = c->op == EXGL_OPERATOR_OVER && !c->linear && !c->image;
    clipped(c, ExBox(x, y, x+w, y+h), [&](ExBox b) {
        for (int j = b.t; j < b.b; ++j) {
            auto* d = row(c->target, j);
            const auto* a = pixels + size_t(j-y)*w;
            for (int i = b.l; i < b.r; ++i) {
                const uint32 coverage = a[i-x];
                if (!coverage) continue;
                if (simple) d[i] = exglOver(exglScale(c->color, coverage), d[i]);
                else shade(c, text.ramp, j, i, i+1, coverage);
            }
        }
    });
}

// Rectangles share the same pixel coverage for fill, fill_rect_rgba and
// axis-aligned strokes. Only the edge rows and columns need fractional masks.
void fillRectangle(const exgl_t* c, const Ramp& ramp, double l, double t, double r, double b) {
    if (l > r) std::swap(l, r);
    if (t > b) std::swap(t, b);
    if (c->antialias == EXGL_ANTIALIAS_NONE) {
        l = std::ceil(l-.5); t = std::ceil(t-.5);
        r = std::ceil(r-.5); b = std::ceil(b-.5);
    }
    if (!(l < r && t < b)) return;
    const ExBox bounds(int(std::floor(l)), int(std::floor(t)), int(std::ceil(r)), int(std::ceil(b)));
    clipped(c, bounds, [&](ExBox box) {
        const bool first = l > box.l, last = r < box.r;
        if (!first && !last && t <= box.t && b >= box.b &&
            c->op == EXGL_OPERATOR_OVER && !c->image && !c->linear) {
            for (int y = box.t; y < box.b; ++y)
                solid(row(c->target, y)+box.l, box.width(), c->color);
            return;
        }
        for (int y = box.t; y < box.b; ++y) {
            const double height = std::min(b, y+1.) - std::max(t, double(y));
            if (first) {
                const double width = std::min(r, box.l+1.) - l;
                shade(c, ramp, y, box.l, box.l+1, byte(height*width));
            }
            if (box.l+first < box.r-last)
                shade(c, ramp, y, box.l+first, box.r-last, byte(height));
            if (last && !(first && box.width() == 1))
                shade(c, ramp, y, box.r-1, box.r, byte(height*(r-box.r+1.)));
        }
    });
}

// Unit tangent and device-space radius, computed once per segment.
struct Segment {
    double x, y, ux, uy, length, radius;
    int left, top, right, bottom;
    bool begin, end;

    bool init(const exgl_t* c, const Vertex& a, const Vertex& b, bool first, bool last) noexcept {
        const double vx = b.x-a.x, vy = b.y-a.y;
        length = std::hypot(vx, vy);
        if (!length) return false;
        x = a.x;
        y = a.y;
        ux = vx/length;
        uy = vy/length;
        const auto& m = c->matrix;
        const double scale = std::hypot(m.xx*uy-m.yx*ux, m.xy*uy-m.yy*ux);
        radius = std::min(1.e8, c->lineWidth*scale*.5);
        const double pad = radius*1.5+1.;
        left = int(std::floor(std::min(x,b.x)-pad));
        top = int(std::floor(std::min(y,b.y)-pad));
        right = int(std::ceil(std::max(x,b.x)+pad));
        bottom = int(std::ceil(std::max(y,b.y)+pad));
        begin = first;
        end = last;
        return true;
    }

    bool rectangular(const exgl_t* c) const noexcept {
        return begin && end && c->cap != EXGL_LINE_CAP_ROUND && (!ux || !uy);
    }

    uint8 coverage(const exgl_t* c, double px, double py) const noexcept {
        // Match fillRectangle's half-open pixel-center test for independent
        // horizontal and vertical lines, even when the path has other strokes.
        if (c->antialias == EXGL_ANTIALIAS_NONE && rectangular(c)) {
            const double across = ux ? py : px;
            const double along = ux ? px : py;
            const double cap = c->cap == EXGL_LINE_CAP_SQUARE ? radius : 0.;
            const double delta = (ux ? ux : uy) * length;
            return across >= -radius && across < radius &&
                   along >= std::min(0., delta) - cap && along < std::max(0., delta) + cap ? 255 : 0;
        }
        const double along = px*ux + py*uy;
        double dist = std::abs(px*uy - py*ux);
        if (along < 0. || along > length) {
            const double extra = along < 0. ? -along : along-length;
            if (along < 0. ? begin : end) {
                if (c->cap == EXGL_LINE_CAP_BUTT) return 0;
                if (c->cap == EXGL_LINE_CAP_ROUND) dist = std::hypot(dist, extra);
                else dist = std::max(dist, extra);
            } else if (c->join == EXGL_LINE_JOIN_ROUND) dist = std::hypot(dist, extra);
            else if (c->join == EXGL_LINE_JOIN_BEVEL) dist += extra;
            else dist = std::max(dist, extra);
        }
        if (c->antialias == EXGL_ANTIALIAS_NONE) return dist <= radius ? 255 : 0;
        return uint8(byte(std::min(2*radius, radius+.5-dist)));
    }
};

struct StrokeSpan {
    const Segment* segment;
    int left, right;
};

// Intersect the strip around each segment with the scanline before sampling.
// Merge coverage in bounded tiles, then composite each covered pixel once.
void strokeRow(const exgl_t* c, const Ramp& ramp, const Segment* segments, int count,
               const ExBox& box, int y) {
    StrokeSpan spans[exgl_t::PathCapacity];
    int n = 0;
    for (int i = 0; i < count; ++i) {
        const auto& s = segments[i];
        if (y < s.top || y >= s.bottom) continue;
        int l = std::max(box.l, s.left), r = std::min(box.r, s.right);
        if (l >= r) continue;
        if (s.uy != 0.) {
            const double center = s.x + (y+.5-s.y)*s.ux/s.uy;
            const double reach = (s.radius+.5)/std::abs(s.uy);
            if (center-reach >= r || center+reach <= l) continue;
            if (center-reach > l) l = int(std::floor(center-reach));
            if (center+reach < r) r = int(std::ceil(center+reach));
        }
        spans[n++] = {&s, l, r};
    }
    if (!n) return;
    if (n > 1)
        std::sort(spans, spans+n, [](const StrokeSpan& a, const StrokeSpan& b) { return a.left < b.left; });
    constexpr int tileWidth = 256;
    uint8 cover[tileWidth];
    int left = spans[0].left;
    for (int first = 0; first < n;) {
        left = std::max(left, spans[first].left);
        const int limit = left + tileWidth;
        int right = left;
        for (int i = first; i < n && spans[i].left < limit; ++i) {
            const auto& span = spans[i];
            const auto& s = *span.segment;
            const int end = std::min(limit, span.right);
            if (end > right) {
                std::fill(cover+(right-left), cover+(end-left), uint8(0));
                right = end;
            }
            const double py = y+.5-s.y;
            for (int x = std::max(left, span.left); x < end; ++x) {
                auto& value = cover[x-left];
                if (value != 255) value = std::max(value, s.coverage(c, x+.5-s.x, py));
            }
        }
        for (int x = left; x < right;) {
            const int start = x;
            const uint8 value = cover[x-left];
            ++x;
            while (x < right && cover[x-left] == value) ++x;
            if (value) shade(c, ramp, y, start, x, value);
        }
        left = right;
        while (first < n && spans[first].right <= left) ++first;
    }
}

} // namespace

void exgl_paint_with_alpha(ExglCtx* c, double alpha) {
    if (!c || !c->target || c->error) return;
    const uint32 opacity = byte(alpha);
    if (!opacity) return;
    if (c->op == EXGL_OPERATOR_SOURCE || (c->image && !plainImage(c))) {
        clipped(c, ExBox(0, 0, c->target->width, c->target->height), [&](ExBox box) {
            Ramp ramp;
            if (c->linear) ramp.init(c);
            for (int y = box.t; y < box.b; ++y)
                shade(c, ramp, y, box.l, box.r, opacity);
        });
        return;
    }
    if (c->op != EXGL_OPERATOR_CLEAR && c->image) {
        imageOver(c, opacity);
        return;
    }
    Ramp ramp;
    if (c->op != EXGL_OPERATOR_CLEAR && c->linear) ramp.init(c, opacity);
    clipped(c, ExBox(0, 0, c->target->width, c->target->height), [&](ExBox b) {
        for (int y = b.t; y < b.b; ++y) {
            auto* d = row(c->target, y) + b.l;
            if (c->op == EXGL_OPERATOR_CLEAR) {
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
void exgl_paint(ExglCtx* c) { exgl_paint_with_alpha(c, 1.); }

void exglDrawImage(ExglCtx* c, const ExImage& src, double x, double y, double w, double h) {
    if (!c || !c->target || !src.bits || src.bpp != 32 || src.width <= 0 || src.height <= 0 ||
        !(w > 0. && h > 0.)) return;
    x -= c->ox;
    y -= c->oy;
    const double l = std::max(x, 0.), t = std::max(y, 0.);
    const double r = std::min(x+w, double(c->target->width));
    const double b = std::min(y+h, double(c->target->height));
    if (!(l < r && t < b)) return;
    clipped(c, ExBox(int(l+.5), int(t+.5), int(r+.5), int(b+.5)), [&](ExBox box) {
        for (int j = box.t; j < box.b; ++j) {
            auto* dst = row(c->target, j);
            const auto* in = row(&src, std::clamp(int((j+.5-y)*src.height/h), 0, src.height-1));
            for (int i = box.l; i < box.r; ++i) {
                const int u = std::clamp(int((i+.5-x)*src.width/w), 0, src.width-1);
                dst[i] = exglOver(in[u], dst[i]);
            }
        }
    });
}

void exgl_fill_preserve(ExglCtx* c) {
    if (!c) return;
    if (c->count < 3 || c->overflow || c->error) return;
    Ramp ramp;
    if (c->linear) ramp.init(c);
    if (c->isRectangle()) {
        fillRectangle(c, ramp, c->path[0].x, c->path[0].y, c->path[2].x, c->path[2].y);
        return;
    }
    double left = c->path[0].x, right = left, top = c->path[0].y, bottom = top;
    for (int i = 1; i < c->count; ++i) {
        left = std::min(left, c->path[i].x); right = std::max(right, c->path[i].x);
        top = std::min(top, c->path[i].y); bottom = std::max(bottom, c->path[i].y);
    }
    clipped(c, ExBox(int(std::floor(left)), int(std::floor(top)),
                     int(std::ceil(right)), int(std::ceil(bottom))), [&](ExBox box) {
        // Intersect each contour separately. Sorted crossings handle concave
        // shapes and holes without drawing any translucent pixel twice.
        struct Crossing { double x; int direction; };
        Crossing hits[exgl_t::PathCapacity];
        for (int y = box.t; y < box.b; ++y) {
            int n = 0, first = 0;
            const double cy = y + .5;
            for (int i = 0; i < c->count; ++i) {
                const auto& a = c->path[i];
                if (a.start) first = i;
                const auto& b = c->path[i+1 == c->count || c->path[i+1].start ? first : i+1];
                if ((a.y <= cy) == (b.y <= cy)) continue;
                hits[n++] = {a.x+(cy-a.y)*(b.x-a.x)/(b.y-a.y), b.y > a.y ? 1 : -1};
            }
            std::sort(hits, hits+n, [](Crossing a, Crossing b) { return a.x < b.x; });
            int winding = 0, l = 0;
            for (int i = 0; i < n; ++i) {
                const int x = std::clamp(int(std::ceil(hits[i].x-.5)), box.l, box.r);
                if (winding && l < x) shade(c, ramp, y, l, x, 255);
                if (c->rule == EXGL_FILL_RULE_EVEN_ODD) winding ^= 1;
                else winding += hits[i].direction;
                l = x;
            }
        }
    });
}

void exgl_fill(ExglCtx* c) {
    exgl_fill_preserve(c);
    exgl_new_path(c);
}

void exgl_stroke_preserve(exgl_t* c)
{
    if (!c || c->overflow || c->error || !c->lineWidth || c->count < 2) return;
    Ramp ramp;
    if (c->linear) ramp.init(c);
    Segment segments[exgl_t::PathCapacity];
    int count = 0;
    ExBox bounds(0);
    const auto add = [&](int from, int to, bool first, bool last) {
        auto& s = segments[count];
        if (!s.init(c, c->path[from], c->path[to], first, last)) return;
        bounds.join(s.left, s.top, s.right, s.bottom);
        ++count;
    };
    for (int begin = 0; begin < c->count;) {
        int end = begin+1;
        while (end < c->count && !c->path[end].start) ++end;
        const bool closed = c->path[end-1].close;
        int from = begin;
        for (int i = begin+1; i < end; ++i) {
            // A redundant point on a straight line must not introduce a cap or join.
            if (i+1 < end) {
                const auto& a = c->path[from];
                const auto& b = c->path[i];
                const auto& d = c->path[i+1];
                const double vx = b.x-a.x, vy = b.y-a.y;
                const double wx = d.x-b.x, wy = d.y-b.y;
                if (vx*wy == vy*wx && vx*wx+vy*wy >= 0.) continue;
            }
            add(from, i, !closed && from == begin, !closed && i == end-1);
            from = i;
        }
        if (closed) add(end-1, begin, false, false);
        begin = end;
    }
    if (!count) return;
    const auto& s = segments[0];
    if (count == 1 && s.rectangular(c)) {
        const double cap = c->cap == EXGL_LINE_CAP_SQUARE ? s.radius : 0.;
        const double dx = s.ux ? cap : s.radius, dy = s.uy ? cap : s.radius;
        const double x = s.x + s.ux*s.length, y = s.y + s.uy*s.length;
        fillRectangle(c, ramp, std::min(s.x,x)-dx, std::min(s.y,y)-dy,
                      std::max(s.x,x)+dx, std::max(s.y,y)+dy);
        return;
    }
    clipped(c, bounds, [&](ExBox box) {
        for (int y = box.t; y < box.b; ++y)
            strokeRow(c, ramp, segments, count, box, y);
    });
}

void exgl_stroke(exgl_t* c)
{
    exgl_stroke_preserve(c);
    exgl_new_path(c);
}

void Exgl::fill_rect_rgba(double x, double y, double w, double h, const Color& color) {
    exgl_set_source_rgba(cr(), color.r, color.g, color.b, color.a);
    const auto& m = local.matrix;
    if (local.count || local.overflow || local.newSubpath || m.xy || m.yx) {
        exgl_rectangle(eg(), x, y, w, h);
        exgl_fill(eg());
        return;
    }
    const double l = m.xx*x + m.x0 - local.ox, t = m.yy*y + m.y0 - local.oy;
    const double r = m.xx*(x+w) + m.x0 - local.ox, b = m.yy*(y+h) + m.y0 - local.oy;
    if (!(std::abs(l) <= 1.e8 && std::abs(t) <= 1.e8 &&
          std::abs(r) <= 1.e8 && std::abs(b) <= 1.e8)) return;
    Ramp ramp;
    fillRectangle(cr(), ramp, l, t, r, b);
}

void exglText(ExglCtx* c, const char* text, double x, double y) {
    if (!c || c->error) return;
    exgl_user_to_device(c, &x, &y);
    if (!(std::abs(x) <= 1.e8 && std::abs(y) <= 1.e8)) return;
    TextMask source;
    source.context = c;
    if (c->linear) source.ramp.init(c);
    exglDrawText(c->font, c->fontSize, text, x, y, &source, mask);
}
