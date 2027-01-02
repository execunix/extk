/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exgl.h"
#include "exglbitmap.h"
#include "exglblend.h"
#include "exglfont.h"
#include "eximage.h"
#include <algorithm>
#include <climits>
#include <cmath>

namespace {
using Vertex = ExglCtx::Vertex;

uint32 byte(double c) {
    return !(c > 0.) ? 0 : c >= 1. ? 255 : uint32(c * 255. + .5);
}

// Drawing coordinates are local to the target after subtracting its origin.
// The region is already canonical (disjoint boxes), so a pixel is blended once.
template<class F>
void visitClipped(const ExglCtx* gc, ExBox bounds, F visit) {
    if (!bounds.intersect(0, 0, gc->target->width, gc->target->height)) return;
    if (gc->clipped && !bounds.intersect(gc->clipBox)) return;
    if (gc->clipObj && !bounds.intersect(*gc->clipObj)) return;
    const auto draw = [&](const ExBox& box) {
        if (gc->target->flags & ExglBitmapAlphaMask)
            exglBitmapInvalidate(*gc->target);
        visit(box);
    };
    if (!gc->damage) {
        draw(bounds);
        return;
    }
    for (int i = 0; i < gc->damage->n_boxes; ++i) {
        ExBox b = gc->damage->boxes[i];
        if (gc->intersectDamage(b, bounds)) draw(b);
    }
}

// CLEAR never reads the current pattern, even if it aliases the target.
template<class F>
void drawClipped(const ExglCtx* gc, ExBox bounds, F visit) {
    if (gc->error != ExglStatus::Ok || !gc->target) return;
    if (gc->image && gc->op != ExglOperator::Clear) {
        if (!exglBitmapCanTransfer(*gc->target, *gc->image)) return;
    } else if (!ExglSource::from(*gc->target).valid()) {
        return;
    }
    visitClipped(gc, bounds, visit);
}

uint32* row(const ExImage* image, int y) {
    return reinterpret_cast<uint32*>(image->bits + size_t(y) * image->bpl);
}

// The two outer samples have a transparent neighbor.
uint32 filteredPixel(const uint32* in, int width, int x, uint32 fraction) noexcept {
    const uint32 p = x > 0 ? in[x-1] : 0;
    const uint32 q = x < width ? in[x] : 0;
    return exglScale(p, fraction) + exglScale(q, 255-fraction);
}

// Integer translations cover the main scene. The scrolling back buffer
// also uses half-pixel horizontal offsets, with transparent pixels outside.
void imageOver(const ExglCtx* gc, const ExImage* src, double x, double y, uint32 alpha) {
    if ((src->flags & ExglBitmapTransparent) || !exglBitmapCanTransfer(*gc->target, *src)) return;
    const double l = std::floor(x), t = std::floor(y + .5);
    if (!(l >= -double(src->width) && t > -double(src->height) &&
          l < gc->target->width && t < gc->target->height)) return;
    const int sx = int(l), sy = int(t);
    const uint32 f = byte(x - l);
    visitClipped(gc, ExBox(sx, sy, sx+src->width+(f != 0), sy+src->height), [&](ExBox b) {
        const int start = b.l - sx;
        if (!f && alpha == 255) {
            exglBitmapBlitClipped(ExglBitmap::from(*gc->target), b, *src, start, b.t - sy, ExglBlitMode::Over);
            return;
        }
        const int width = b.width();
        const bool opaque = (src->flags & ExglBitmapOpaque) != 0;
        for (int y = b.t; y < b.b; ++y) {
            auto* dst = row(gc->target, y) + b.l;
            const auto* in = row(src, y-sy);
            if (!f) {
                exglBlendComposite(dst, in+start, width, alpha, opaque);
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
                    exglBlendHalfPixel(dst+first, in+(start+first-1), last-first, alpha, opaque);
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

    void init(const ExglCtx* gc, uint32 opacity = 255) {
        const auto& g = gc->gradient;
        if (!g.count()) {
            std::fill_n(table, 256, 0U);
            dx = dy = origin = 0.;
            return;
        }
        const double vx = g.x1() - g.x0(), vy = g.y1() - g.y0();
        const double square = vx*vx + vy*vy;
        const double factor = square ? 255. / square : 0.;
        const auto& m = gc->sourceMatrix;
        dx = (vx*m.xx() + vy*m.yx()) * factor;
        dy = (vx*m.xy() + vy*m.yy()) * factor;
        origin = (gc->ox+.5)*dx + (gc->oy+.5)*dy +
            ((m.x0()-g.x0())*vx + (m.y0()-g.y0())*vy)*factor + .5;
        int j = 0;
        for (int i = 0; i < 256; ++i) {
            const double u = i / 255.;
            while (j+1 < g.count() && u >= g.stop(j+1).offset) ++j;
            const auto& a = g.stop(j);
            const auto& b = g.stop(j+1 < g.count() ? j+1 : j);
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
            d[x] = exglOverPremultiplied(p, d[x]);
        }
    }
};

bool plainImage(const ExglCtx* gc)
{
    return gc->sourceMatrix.isIdentity();
}

uint32 sampleImage(const ExglCtx* gc, int x, int y) noexcept {
    const auto* s = gc->image;
    if (!s->bits) return 0;
    const auto& m = gc->sourceMatrix;
    if (m.isTranslation()) {
        // Use the same horizontal filter and vertical rounding as imageOver.
        const double offset = gc->imageX - m.x0();
        const double left = std::floor(offset);
        const double u = x - left, v = y - std::floor(gc->imageY - m.y0() + .5);
        if (!(u >= 0 && u <= s->width && v >= 0 && v < s->height)) return 0;
        return filteredPixel(row(s, int(v)), s->width, int(u), byte(offset-left));
    }
    double u = x+.5+gc->ox, v = y+.5+gc->oy;
    m.transformPoint(u, v);
    u -= gc->imageX + gc->ox;
    v -= gc->imageY + gc->oy;
    return u >= 0 && v >= 0 && u < s->width && v < s->height ? row(s, int(v))[int(u)] : 0;
}

void shade(const ExglCtx* gc, const Ramp& ramp, int y, int l, int r, uint32 coverage)
{
    auto* d = row(gc->target, y);
    if (gc->op == ExglOperator::Over && !gc->image) {
        if (!gc->linear) {
            exglBlendSolid(d+l, r-l, exglScale(gc->color, coverage));
            return;
        }
        if (coverage == 255) {
            ramp.span(d, y, l, r);
            return;
        }
    }
    for (int x = l; x < r; ++x) {
        uint32 p = gc->color;
        if (gc->op == ExglOperator::Clear) p = 0;
        else if (gc->image) p = sampleImage(gc, x, y);
        else if (gc->linear) {
            p = ramp.table[Ramp::index(ramp.origin + x*ramp.dx + y*ramp.dy)];
        }
        const uint32 src = exglScale(p, coverage);
        if (gc->op != ExglOperator::Over)
            d[x] = src + exglScale(d[x], 255-coverage);
        else if (gc->image)
            d[x] = exglOver(src, d[x]);
        else
            d[x] = exglOverPremultiplied(src, d[x]);
    }
}

struct TextMask {
    const ExglCtx* gc;
    Ramp ramp;
};

void mask(void* user, int x, int y, int w, int h, const uint8* pixels) {
    const auto& text = *static_cast<const TextMask*>(user);
    const auto* const gc = text.gc;
    const bool simple = gc->op == ExglOperator::Over && !gc->linear && !gc->image;
    // The public color field can also be written directly. Check once per mask.
    const uint32 color = gc->color;
    const uint32 alpha = ExAValue(color);
    const bool premultiplied = simple && ExRValue(color) <= alpha &&
        ExGValue(color) <= alpha && ExBValue(color) <= alpha;
    drawClipped(gc, ExBox(x, y, x+w, y+h), [&](ExBox b) {
        for (int j = b.t; j < b.b; ++j) {
            auto* d = row(gc->target, j);
            const auto* a = pixels + size_t(j-y)*w;
            for (int i = b.l; i < b.r; ++i) {
                const uint32 coverage = a[i-x];
                if (!coverage) continue;
                if (premultiplied)
                    d[i] = exglOverPremultiplied(exglScale(color, coverage), d[i]);
                else if (simple)
                    d[i] = exglOver(exglScale(color, coverage), d[i]);
                else
                    shade(gc, text.ramp, j, i, i+1, coverage);
            }
        }
    });
}

// Rectangles share the same pixel coverage for fill, fill_rect_rgba and
// axis-aligned strokes. Only the edge rows and columns need fractional masks.
void fillRectangle(const ExglCtx* gc, const Ramp& ramp, double l, double t, double r, double b) {
    if (l > r) std::swap(l, r);
    if (t > b) std::swap(t, b);
    if (gc->antialias == ExglAntialias::Disabled) {
        l = std::ceil(l-.5); t = std::ceil(t-.5);
        r = std::ceil(r-.5); b = std::ceil(b-.5);
    }
    if (!(l < r && t < b)) return;
    const ExBox bounds(int(std::floor(l)), int(std::floor(t)), int(std::ceil(r)), int(std::ceil(b)));
    drawClipped(gc, bounds, [&](ExBox box) {
        const bool first = l > box.l, last = r < box.r;
        if (!first && !last && t <= box.t && b >= box.b &&
            gc->op == ExglOperator::Over && !gc->image && !gc->linear) {
            for (int y = box.t; y < box.b; ++y)
                exglBlendSolid(row(gc->target, y)+box.l, box.width(), gc->color);
            return;
        }
        for (int y = box.t; y < box.b; ++y) {
            const double height = std::min(b, y+1.) - std::max(t, double(y));
            if (first) {
                const double width = std::min(r, box.l+1.) - l;
                shade(gc, ramp, y, box.l, box.l+1, byte(height*width));
            }
            if (box.l+first < box.r-last)
                shade(gc, ramp, y, box.l+first, box.r-last, byte(height));
            if (last && !(first && box.width() == 1))
                shade(gc, ramp, y, box.r-1, box.r, byte(height*(r-box.r+1.)));
        }
    });
}

// Unit tangent and device-space radius, computed once per segment.
struct Segment {
    double x, y, ux, uy, length, radius;
    int left, top, right, bottom;
    bool begin, end;

    bool init(const ExglCtx* gc, const Vertex& a, const Vertex& b, bool first, bool last) noexcept {
        const double vx = b.x-a.x, vy = b.y-a.y;
        length = std::hypot(vx, vy);
        if (!length) return false;
        x = a.x;
        y = a.y;
        ux = vx/length;
        uy = vy/length;
        const auto& m = gc->getMatrix();
        const double scale = std::hypot(m.xx()*uy-m.yx()*ux, m.xy()*uy-m.yy()*ux);
        radius = std::min(1.e8, gc->lineWidth*scale*.5);
        const double pad = radius*1.5+1.;
        left = int(std::floor(std::min(x,b.x)-pad));
        top = int(std::floor(std::min(y,b.y)-pad));
        right = int(std::ceil(std::max(x,b.x)+pad));
        bottom = int(std::ceil(std::max(y,b.y)+pad));
        begin = first;
        end = last;
        return true;
    }

    bool rectangular(const ExglCtx* gc) const noexcept {
        return begin && end && gc->cap != ExglLineCap::Round && (!ux || !uy);
    }

    uint8 coverage(const ExglCtx* gc, double px, double py) const noexcept {
        // Match fillRectangle's half-open pixel-center test for independent
        // horizontal and vertical lines, even when the path has other strokes.
        if (gc->antialias == ExglAntialias::Disabled && rectangular(gc)) {
            const double across = ux ? py : px;
            const double along = ux ? px : py;
            const double cap = gc->cap == ExglLineCap::Square ? radius : 0.;
            const double delta = (ux ? ux : uy) * length;
            return across >= -radius && across < radius &&
                   along >= std::min(0., delta) - cap && along < std::max(0., delta) + cap ? 255 : 0;
        }
        const double along = px*ux + py*uy;
        double dist = std::abs(px*uy - py*ux);
        if (along < 0. || along > length) {
            const double extra = along < 0. ? -along : along-length;
            if (along < 0. ? begin : end) {
                if (gc->cap == ExglLineCap::Butt) return 0;
                if (gc->cap == ExglLineCap::Round) dist = std::hypot(dist, extra);
                else dist = std::max(dist, extra);
            } else if (gc->join == ExglLineJoin::Round) dist = std::hypot(dist, extra);
            else if (gc->join == ExglLineJoin::Bevel) dist += extra;
            else dist = std::max(dist, extra);
        }
        if (gc->antialias == ExglAntialias::Disabled) return dist <= radius ? 255 : 0;
        return uint8(byte(std::min(2*radius, radius+.5-dist)));
    }
};

struct StrokeSpan {
    const Segment* segment;
    int left, right;
};

// Intersect the strip around each segment with the scanline before sampling.
// Merge coverage in bounded tiles, then composite each covered pixel once.
void strokeRow(const ExglCtx* gc, const Ramp& ramp, const Segment* segments, int count,
               const ExBox& box, int y) {
    StrokeSpan spans[ExglCtx::PathCapacity];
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
                if (value != 255) value = std::max(value, s.coverage(gc, x+.5-s.x, py));
            }
        }
        for (int x = left; x < right;) {
            const int start = x;
            const uint8 value = cover[x-left];
            ++x;
            while (x < right && cover[x-left] == value) ++x;
            if (value) shade(gc, ramp, y, start, x, value);
        }
        left = right;
        while (first < n && spans[first].right <= left) ++first;
    }
}

} // namespace

void ExglCtx::paintWithAlpha(double alpha) {
    if (!target || error != ExglStatus::Ok) return;
    const uint32 opacity = byte(alpha);
    if (!opacity) return;
    if (op == ExglOperator::Source || (image && !plainImage(this))) {
        drawClipped(this, ExBox(0, 0, target->width, target->height), [&](ExBox box) {
            Ramp ramp;
            if (linear) ramp.init(this);
            for (int y = box.t; y < box.b; ++y)
                shade(this, ramp, y, box.l, box.r, opacity);
        });
        return;
    }
    if (op != ExglOperator::Clear && image) {
        imageOver(this, image, imageX, imageY, opacity);
        return;
    }
    Ramp ramp;
    if (op != ExglOperator::Clear && linear) ramp.init(this, opacity);
    drawClipped(this, ExBox(0, 0, target->width, target->height), [&](ExBox b) {
        for (int y = b.t; y < b.b; ++y) {
            auto* d = row(target, y) + b.l;
            if (op == ExglOperator::Clear) {
                if (opacity == 255) std::fill_n(d, b.width(), 0U);
                else for (int x = 0; x < b.width(); ++x) d[x] = exglScale(d[x], 255 - opacity);
            } else if (linear) {
                ramp.span(row(target, y), y, b.l, b.r);
            } else {
                exglBlendSolid(d, b.width(), exglScale(color, opacity));
            }
        }
    });
}
void ExglCtx::paint() { paintWithAlpha(1.); }

void ExglCtx::drawImage(const ExImage& src, double x, double y, double w, double h) noexcept {
    if (!target || error != ExglStatus::Ok || !(w > 0. && h > 0.) ||
        !std::isfinite(w) || !std::isfinite(h)) return;
    x -= ox;
    y -= oy;
    if (w == src.width && h == src.height && x == std::floor(x) && y == std::floor(y)) {
        imageOver(this, &src, x, y, 255);
        return;
    }
    if ((src.flags & ExglBitmapTransparent) || !exglBitmapCanTransfer(*target, src)) return;
    const double l = std::max(x, 0.), t = std::max(y, 0.);
    const double r = std::min(x+w, double(target->width));
    const double b = std::min(y+h, double(target->height));
    if (!(l < r && t < b)) return;
    visitClipped(this, ExBox(int(l+.5), int(t+.5), int(r+.5), int(b+.5)), [&](ExBox box) {
        for (int j = box.t; j < box.b; ++j) {
            auto* dst = row(target, j);
            const auto* in = row(&src, int(std::clamp((j+.5-y)*src.height/h, 0., double(src.height-1))));
            for (int i = box.l; i < box.r; ++i) {
                const int u = int(std::clamp((i+.5-x)*src.width/w, 0., double(src.width-1)));
                dst[i] = exglOver(in[u], dst[i]);
            }
        }
    });
}

void ExglCtx::fillPreserve() {
    if (count < 3 || overflow || error != ExglStatus::Ok) return;
    Ramp ramp;
    if (linear) ramp.init(this);
    if (isRectangle()) {
        fillRectangle(this, ramp, path[0].x, path[0].y, path[2].x, path[2].y);
        return;
    }
    double left = path[0].x, right = left, top = path[0].y, bottom = top;
    for (int i = 1; i < count; ++i) {
        left = std::min(left, path[i].x); right = std::max(right, path[i].x);
        top = std::min(top, path[i].y); bottom = std::max(bottom, path[i].y);
    }
    drawClipped(this, ExBox(int(std::floor(left)), int(std::floor(top)),
                     int(std::ceil(right)), int(std::ceil(bottom))), [&](ExBox box) {
        // Intersect each contour separately. Sorted crossings handle concave
        // shapes and holes without drawing any translucent pixel twice.
        struct Crossing { double x; int direction; };
        Crossing hits[ExglCtx::PathCapacity];
        for (int y = box.t; y < box.b; ++y) {
            int n = 0, contourStart = 0;
            const double cy = y + .5;
            for (int i = 0; i < count; ++i) {
                const auto& a = path[i];
                if (a.start) contourStart = i;
                const auto& b = path[i+1 == count || path[i+1].start ? contourStart : i+1];
                if ((a.y <= cy) == (b.y <= cy)) continue;
                hits[n++] = {a.x+(cy-a.y)*(b.x-a.x)/(b.y-a.y), b.y > a.y ? 1 : -1};
            }
            std::sort(hits, hits+n, [](Crossing a, Crossing b) { return a.x < b.x; });
            int winding = 0, l = 0;
            for (int i = 0; i < n; ++i) {
                const int x = std::clamp(int(std::ceil(hits[i].x-.5)), box.l, box.r);
                if (winding && l < x) shade(this, ramp, y, l, x, 255);
                if (rule == ExglFillRule::EvenOdd) winding ^= 1;
                else winding += hits[i].direction;
                l = x;
            }
        }
    });
}

void ExglCtx::fill() {
    fillPreserve();
    newPath();
}

void ExglCtx::strokePreserve()
{
    if (overflow || error != ExglStatus::Ok || !lineWidth || count < 2) return;
    Ramp ramp;
    if (linear) ramp.init(this);
    Segment segments[ExglCtx::PathCapacity];
    int segmentCount = 0;
    ExBox bounds(0);
    const auto add = [&](int from, int to, bool isFirst, bool last) {
        auto& s = segments[segmentCount];
        if (!s.init(this, path[from], path[to], isFirst, last)) return;
        bounds.join(s.left, s.top, s.right, s.bottom);
        ++segmentCount;
    };
    for (int begin = 0; begin < count;) {
        int end = begin+1;
        while (end < count && !path[end].start) ++end;
        const bool closed = path[end-1].close;
        int from = begin;
        for (int i = begin+1; i < end; ++i) {
            // A redundant point on a straight line must not introduce a cap or join.
            if (i+1 < end) {
                const auto& a = path[from];
                const auto& b = path[i];
                const auto& d = path[i+1];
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
    if (!segmentCount) return;
    const auto& s = segments[0];
    if (segmentCount == 1 && s.rectangular(this)) {
        const double capRadius = cap == ExglLineCap::Square ? s.radius : 0.;
        const double dx = s.ux ? capRadius : s.radius, dy = s.uy ? capRadius : s.radius;
        const double x = s.x + s.ux*s.length, y = s.y + s.uy*s.length;
        fillRectangle(this, ramp, std::min(s.x,x)-dx, std::min(s.y,y)-dy,
                      std::max(s.x,x)+dx, std::max(s.y,y)+dy);
        return;
    }
    drawClipped(this, bounds, [&](ExBox box) {
        for (int y = box.t; y < box.b; ++y)
            strokeRow(this, ramp, segments, segmentCount, box, y);
    });
}

void ExglCtx::stroke()
{
    strokePreserve();
    newPath();
}

void ExglCtx::fill_rect_rgba(double x, double y, double w, double h, const ExglColor& c) {
    setSourceRgba(c.r, c.g, c.b, c.a);
    const auto& m = getMatrix();
    if (count || overflow || subpathPending || m.xy() || m.yx()) {
        rectangle(x, y, w, h);
        fill();
        return;
    }
    const double l = m.xx()*x + m.x0() - ox, t = m.yy()*y + m.y0() - oy;
    const double r = m.xx()*(x+w) + m.x0() - ox, b = m.yy()*(y+h) + m.y0() - oy;
    if (!(std::abs(l) <= 1.e8 && std::abs(t) <= 1.e8 &&
          std::abs(r) <= 1.e8 && std::abs(b) <= 1.e8)) return;
    Ramp ramp;
    fillRectangle(this, ramp, l, t, r, b);
}

void ExglCtx::drawText(const char* text, double x, double baseline) {
    if (error != ExglStatus::Ok) return;
    userToDevice(x, baseline);
    if (!(std::abs(x) <= 1.e8 && std::abs(baseline) <= 1.e8)) return;
    TextMask source;
    source.gc = this;
    if (linear) source.ramp.init(this);
    exglDrawText(font, fontSize, text, x, baseline, &source, mask);
}

void ExglCtx::blitGlyph(const ExglGlyph& glyph, double x, double baseline) {
    if (error != ExglStatus::Ok || !glyph.mask || glyph.width <= 0 || glyph.height <= 0) return;
    userToDevice(x, baseline);
    x = std::floor(x + .5) + glyph.left;
    baseline = std::floor(baseline + .5) + glyph.top;
    if (!(x >= INT_MIN && x <= INT_MAX - glyph.width && baseline >= INT_MIN && baseline <= INT_MAX - glyph.height)) return;
    TextMask source;
    source.gc = this;
    if (linear) source.ramp.init(this);
    mask(&source, int(x), int(baseline), glyph.width, glyph.height, glyph.mask);
}
