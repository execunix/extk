/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exgeomet_h__
#define __exgeomet_h__

#include "extypes.h"

#pragma pack(push, 1)

// ExPoint
//
struct ExPoint {
    int32 x;
    int32 y;
    ExPoint() noexcept {}
    ExPoint(int32 i) noexcept : x(i), y(i) {}
    ExPoint(int32 x, int32 y) noexcept : x(x), y(y) {}
    ExPoint(const ExPoint& pt) noexcept = default;
    ExPoint& operator = (const ExPoint& pt) noexcept = default;
#ifdef WIN32
    ExPoint(const POINT& pt) noexcept : x((int32)pt.x), y((int32)pt.y) {}
    ExPoint& operator = (const POINT& pt) noexcept { x = (int32)pt.x; y = (int32)pt.y; return *this; }
#endif

    void rotccw(ExPoint* dst) const noexcept { const int32 t = x; dst->x = y; dst->y = -t; }
    void rotcw(ExPoint* dst) const noexcept { const int32 t = x; dst->x = -y; dst->y = t; }
    void rotccw() noexcept { this->rotccw(this); }
    void rotcw() noexcept { this->rotcw(this); }
    void neg() noexcept { x = -x; y = -y; }
    ExPoint& set(int32 x, int32 y) noexcept { this->x = x; this->y = y; return *this; }
    bool equal(int32 x, int32 y) const noexcept { return (this->x == x && this->y == y); }
    bool operator == (const ExPoint& pt) const noexcept { return (x == pt.x && y == pt.y); }
    bool operator != (const ExPoint& pt) const noexcept { return (x != pt.x || y != pt.y); }
    ExPoint& operator += (const ExPoint& pt) noexcept { x += pt.x; y += pt.y; return *this; }
    ExPoint& operator -= (const ExPoint& pt) noexcept { x -= pt.x; y -= pt.y; return *this; }
    ExPoint operator + (const ExPoint& pt) const noexcept { return ExPoint(x + pt.x, y + pt.y); }
    ExPoint operator - (const ExPoint& pt) const noexcept { return ExPoint(x - pt.x, y - pt.y); }
    ExPoint operator - () const noexcept { return ExPoint(-x, -y); }
    ExPoint& operator += (const ExSize& sz) noexcept; // reasonable
    ExPoint& operator -= (const ExSize& sz) noexcept; // reasonable

    static int32 dotProduct(const ExPoint& p1, const ExPoint& p2) noexcept {
        return p1.x * p2.x + p1.y * p2.y;
    }
    static int32 crossPruduct(const ExPoint& p1, const ExPoint& p2) noexcept {
        return p1.x * p2.y - p1.y * p2.x;
    }
};

inline ExPoint
operator * (const ExPoint& pt, int32 i) noexcept {
    return ExPoint(pt.x * i, pt.y * i);
}

inline ExPoint
operator / (const ExPoint& pt, int32 i) noexcept {
    return ExPoint(pt.x / i, pt.y / i); // permit devide by 0 exception
}

// ExSize
//
struct ExSize {
    int32 w;
    int32 h;
    ExSize() noexcept {}
    ExSize(int32 i) noexcept : w(i), h(i) {}
    ExSize(int32 w, int32 h) noexcept : w(w), h(h) {}
    ExSize(const ExSize& sz) noexcept = default;
    ExSize& operator = (const ExSize& sz) noexcept = default;
#ifdef WIN32
    ExSize(const SIZE& sz) noexcept : w((int32)sz.cx), h((int32)sz.cy) {}
    ExSize& operator = (const SIZE& sz) noexcept { w = (int32)sz.cx; h = (int32)sz.cy; return *this; }
#endif

    void clamp() noexcept { if (w < 0) { w = 0; } if (h < 0) { h = 0; } }
    ExSize& set(int32 w, int32 h) noexcept { this->w = w; this->h = h; return *this; }
    bool zero() const noexcept { return (this->w == 0 && this->h == 0); }
    bool empty() const noexcept { return (this->w <= 0 || this->h <= 0); }
    bool equal(int32 w, int32 h) const noexcept { return (this->w == w && this->h == h); }
    bool operator == (const ExSize& sz) const noexcept { return (w == sz.w && h == sz.h); }
    bool operator != (const ExSize& sz) const noexcept { return (w != sz.w || h != sz.h); }
    ExSize& operator += (const ExSize& sz) noexcept { w += sz.w; h += sz.h; return *this; }
    ExSize& operator -= (const ExSize& sz) noexcept { w -= sz.w; h -= sz.h; return *this; }
    ExSize operator + (const ExSize& sz) const noexcept { return ExSize(w + sz.w, h + sz.h); }
    ExSize operator - (const ExSize& sz) const noexcept { return ExSize(w - sz.w, h - sz.h); }
    ExSize& operator += (const ExPoint& pt) noexcept; // unreasonable
    ExSize& operator -= (const ExPoint& pt) noexcept; // unreasonable
};

inline ExSize
operator * (const ExSize& sz, int32 i) noexcept {
    return ExSize(sz.w * i, sz.h * i); // permit negative size
}

inline ExSize
operator / (const ExSize& sz, int32 i) noexcept {
    return ExSize(sz.w / i, sz.h / i); // permit devide by 0 exception
}

inline ExPoint
operator + (const ExPoint& pt, const ExSize& sz) noexcept {
    return ExPoint(pt.x + sz.w, pt.y + sz.h); // reasonable
}

inline ExPoint
operator - (const ExPoint& pt, const ExSize& sz) noexcept {
    return ExPoint(pt.x - sz.w, pt.y - sz.h); // reasonable
}

inline ExSize
operator + (const ExSize& sz, const ExPoint& pt) noexcept {
    return ExSize(sz.w + pt.x, sz.h + pt.y); // unreasonable - permit negative size
}

inline ExSize
operator - (const ExSize& sz, const ExPoint& pt) noexcept {
    return ExSize(sz.w - pt.x, sz.h - pt.y); // unreasonable - permit negative size
}

inline ExPoint&
ExPoint::operator += (const ExSize& sz) noexcept {
    this->x += sz.w;
    this->y += sz.h;
    return *this; // reasonable
}

inline ExPoint&
ExPoint::operator -= (const ExSize& sz) noexcept {
    this->x -= sz.w;
    this->y -= sz.h;
    return *this; // reasonable
}

inline ExSize&
ExSize::operator += (const ExPoint& pt) noexcept {
    this->w += pt.x;
    this->h += pt.y;
    return *this; // unreasonable - permit negative size
}

inline ExSize&
ExSize::operator -= (const ExPoint& pt) noexcept {
    this->w -= pt.x;
    this->h -= pt.y;
    return *this; // unreasonable - permit negative size
}

// ExRect
//
struct ExRect {
    union {
        struct { int32 x, y, w, h; }; // x, y, width, height
        struct { ExPoint pt; ExSize sz; } u;
    };
    ExRect() noexcept {}
    ExRect(int32 i) noexcept : x(i), y(i), w(i), h(i) {}
    ExRect(int32 x, int32 y, int32 w, int32 h) noexcept : x(x), y(y), w(w), h(h) {}
    ExRect(const ExPoint& pt, const ExSize& sz) noexcept : x(pt.x), y(pt.y), w(sz.w), h(sz.h) {}
    ExRect(const ExRect& rc) noexcept { u = rc.u; }
    ExRect(const ExBox& bx) noexcept;
    ExRect& operator = (const ExRect& rc) noexcept { u = rc.u; return *this; }
    ExRect& operator = (const ExBox& bx) noexcept;
#ifdef WIN32
    ExRect(const RECT& rc) noexcept;
    ExRect& operator = (const RECT& rc) noexcept;
#endif

    int32 left() const noexcept { return x; }
    int32 top() const noexcept { return y; }
    int32 right() const noexcept { return x + w; }
    int32 bottom() const noexcept { return y + h; }
    int32 width() const noexcept { return w; }
    int32 height() const noexcept { return h; }
    ExPoint center() const noexcept { return ExPoint(x + w / 2, y + h / 2); }
    void center(int32* px, int32* py) const noexcept { *px = (x + w / 2); *py = (y + h / 2); }
    void center(ExPoint& pt) const noexcept { center(&pt.x, &pt.y); }
    void offset(int32 l, int32 t, int32 r, int32 b) noexcept { x += l; y += t; w += (r - l); h += (b - t); }
    void inset(int32 dx, int32 dy) noexcept { x += dx; y += dy; w -= dx * 2; h -= dy * 2; } // should check valid
    void inset(const ExPoint& pt) noexcept { inset(pt.x, pt.y); }
    void move(int32 dx, int32 dy) noexcept { x += dx; y += dy; }
    void move(const ExPoint& pt) noexcept { move(pt.x, pt.y); }
    void init0() noexcept { x = y = w = h = 0; }
    ExRect& set(int32 x, int32 y, int32 w, int32 h) noexcept { this->x = x; this->y = y; this->w = w; this->h = h; return *this; }
    ExRect& set(const ExPoint& pt, const ExSize& sz) noexcept { x = pt.x; y = pt.y; w = sz.w; h = sz.h; return *this; }
    bool valid() const noexcept { return (0 < w && 0 < h); }
    bool empty() const noexcept { return !valid(); }
    bool equal(int32 x, int32 y, int32 w, int32 h) const noexcept { return operator == (ExRect(x, y, w, h)); }
    bool operator == (const ExRect& rc) const noexcept { return (x == rc.x && y == rc.y && w == rc.w && h == rc.h); }
    bool operator != (const ExRect& rc) const noexcept { return (x != rc.x || y != rc.y || w != rc.w || h != rc.h); }

    bool contain(const ExPoint& pt) const noexcept;
    bool contain(const ExRect& rc) const noexcept;
    bool contain(int32 x, int32 y) const noexcept { return contain(ExPoint(x, y)); }
    bool contain(int32 x, int32 y, int32 w, int32 h) const noexcept;
};

// ExBox
//
struct ExBox {
    union {
        struct { int32 x1, y1, x2, y2; }; // box segment for clip region
        struct { int32 l, t, r, b; }; // left, top, right, bottom
        struct { ExPoint ul, lr; } u; // upper-left corner, lower-right corner
    };
    ExBox() noexcept {}
    ExBox(int32 i) noexcept : l(i), t(i), r(i), b(i) {}
    ExBox(int32 l, int32 t, int32 r, int32 b) noexcept : l(l), t(t), r(r), b(b) {}
    ExBox(const ExPoint& ul, const ExPoint& lr) noexcept : l(ul.x), t(ul.y), r(lr.x), b(lr.y) {}
    ExBox(const ExRect& rc) noexcept : l(rc.x), t(rc.y), r(rc.right()), b(rc.bottom()) {}
    ExBox(const ExBox& bx) noexcept { u = bx.u; }
    ExBox& operator = (const ExBox& bx) noexcept { u = bx.u; return *this; }
    ExBox& operator = (const ExRect& rc) noexcept;
#ifdef WIN32
    ExBox(const RECT& rc) noexcept;
    ExBox& operator = (const RECT& rc) noexcept;
#endif

    int32 left() const noexcept { return l; }
    int32 top() const noexcept { return t; }
    int32 right() const noexcept { return r; }
    int32 bottom() const noexcept { return b; }
    int32 width() const noexcept { return r - l; }
    int32 height() const noexcept { return b - t; }
    ExSize size() const noexcept { return ExSize(r - l, b - t); }
    ExPoint center() const noexcept { return ExPoint((l + r) / 2, (t + b) / 2); }
    void center(int32* px, int32* py) const noexcept { *px = (l + r) / 2; *py = (t + b) / 2; }
    void center(ExPoint& pt) const noexcept { center(&pt.x, &pt.y); }
    void offset(int32 l, int32 t, int32 r, int32 b) noexcept { x1 += l; y1 += t; x2 += r; y2 += b; }
    void inset(int32 dx, int32 dy) noexcept { l += dx; t += dy; r -= dx; b -= dy; } // should check valid or sort
    void inset(const ExPoint& pt) noexcept { inset(pt.x, pt.y); }
    void move(int32 dx, int32 dy) noexcept { l += dx; t += dy; r += dx; b += dy; }
    void move(const ExPoint& pt) noexcept { move(pt.x, pt.y); }
    void init0() noexcept { l = t = r = b = 0; }
    void sort() noexcept { if (l > r) { exswap<int32>(l, r); } if (t > b) { exswap<int32>(t, b); } }
    ExBox& set(int32 l, int32 t, int32 r, int32 b) noexcept { this->l = l; this->t = t; this->r = r; this->b = b; return *this; }
    ExBox& set(const ExPoint& ul, const ExPoint& lr) noexcept { l = ul.x; t = ul.y; r = lr.x; b = lr.y; return *this; }
    bool valid() const noexcept { return (l < r && t < b); }
    bool empty() const noexcept { return !valid(); }
    bool equal(int32 l, int32 t, int32 r, int32 b) const noexcept { return operator == (ExBox(l, t, r, b)); }
    bool operator == (const ExBox& bx) const noexcept { return (l == bx.l && t == bx.t && r == bx.r && b == bx.b); }
    bool operator != (const ExBox& bx) const noexcept { return (l != bx.l || t != bx.t || r != bx.r || b != bx.b); }

    bool contain(const ExPoint& pt) const noexcept;
    bool contain(const ExBox& bx) const noexcept;
    bool contain(int32 x, int32 y) const noexcept { return contain(ExPoint(x, y)); }
    bool contain(int32 l, int32 t, int32 r, int32 b) const noexcept { return contain(ExBox(l, t, r, b)); }
    static bool isIntersect(const ExBox& b1, const ExBox& b2) noexcept;
    bool intersect(const ExBox& bx) noexcept;
    bool intersect(const ExBox& b1, const ExBox& b2) noexcept;
    bool intersect(int32 l, int32 t, int32 r, int32 b) noexcept {
        return intersect(ExBox(l, t, r, b));
    }
    void join(const ExBox& bx) noexcept;
    void join(int32 l, int32 t, int32 r, int32 b) noexcept {
        join(ExBox(l, t, r, b));
    }
};

// rect & box cross assign operators (also copy constructors)
//
inline
ExRect::ExRect(const ExBox& bx) noexcept
    : x(bx.l)
    , y(bx.t)
    , w(bx.r - bx.l)
    , h(bx.b - bx.t) {}

inline ExRect&
ExRect::operator = (const ExBox& bx) noexcept {
    x = bx.l;
    y = bx.t;
    w = bx.r - bx.l;
    h = bx.b - bx.t;
    return *this;
}

inline ExBox&
ExBox::operator = (const ExRect& rc) noexcept {
    l = rc.x;
    t = rc.y;
    r = rc.x + rc.w;
    b = rc.y + rc.h;
    return *this;
}

#ifdef WIN32
inline
ExRect::ExRect(const RECT& rc) noexcept
    : x((int32)rc.left)
    , y((int32)rc.top)
    , w((int32)(rc.right - rc.left))
    , h((int32)(rc.bottom - rc.top)) {}

inline
ExBox::ExBox(const RECT& rc) noexcept
    : l((int32)rc.left)
    , t((int32)rc.top)
    , r((int32)rc.right)
    , b((int32)rc.bottom) {}

inline ExRect&
ExRect::operator = (const RECT& rc) noexcept {
    x = (int32)rc.left;
    y = (int32)rc.top;
    w = (int32)(rc.right - rc.left);
    h = (int32)(rc.bottom - rc.top);
    return *this;
}

inline ExBox&
ExBox::operator = (const RECT& rc) noexcept {
    l = (int32)rc.left;
    t = (int32)rc.top;
    r = (int32)rc.right;
    b = (int32)rc.bottom;
    return *this;
}
#endif

// rect & box op funcs
//
inline bool
ExBox::contain(const ExPoint& pt) const noexcept {
    return ((uint)(pt.x - l) < (uint)(r - l) &&
            (uint)(pt.y - t) < (uint)(b - t));
}

inline bool
ExRect::contain(const ExPoint& pt) const noexcept {
    return ((uint)(pt.x - x) < (uint)w &&
            (uint)(pt.y - y) < (uint)h);
}

inline bool
ExBox::contain(const ExBox& bx) const noexcept {
    return (!bx.empty() && !empty() &&
            l <= bx.l && t <= bx.t &&
            r >= bx.r && b >= bx.b);
}

inline bool
ExRect::contain(const ExRect& rc) const noexcept {
    return ExBox(*this).contain(ExBox(rc));
}

inline bool
ExRect::contain(int32 x, int32 y, int32 w, int32 h) const noexcept {
    return ExBox(*this).contain(x, y, x + w, y + h);
}

// contain point funcs
//
#if 0 // deprecated
inline bool
ExContainPoint(int32 left, int32 top, int32 right, int32 bottom, int32 x, int32 y) {
    return ExBox(left, top, right, bottom).contain(x, y);
}

#ifdef WIN32
inline bool
ExContainPoint(const RECT& rc, const POINT& pt) {
    return ExBox(rc).contain(ExPoint(pt));
}
#endif
#endif

// ExArc
//
struct ExArc {
    int32 x, y;
    uint32 w, h;
    int32 angle1, angle2;

    ExArc() noexcept {}
    ExArc(short x, short y) noexcept : x(x), y(y), w(0U), h(0U), angle1(0), angle2(0) {}
    // tbd
};

// ExSpan
//
struct ExSpan {
    int32 x, y, w;

    ExSpan() noexcept {}
    ExSpan(int32 x, int32 y, int32 w) noexcept : x(x), y(y), w(w) {}
    // tbd
};

// ExTile
//
struct ExTile {
    ExBox box;
    ExTile* next;

    ExTile() noexcept {}
    ExTile(const ExRect& rc) noexcept : box(rc), next(nullptr) {}
    ExTile(const ExBox& bx) noexcept : box(bx), next(nullptr) {}
    // tbd
};

#pragma pack(pop)

#endif//__exgeomet_h__
