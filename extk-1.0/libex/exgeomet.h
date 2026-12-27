/* Ex Library.
   Copyright (C) 2001-2006 C.H Park <execunix@gmail.com>

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#ifndef __exgeomet_h__
#define __exgeomet_h__

#include <extype.h>

/////////////////////////////////////////////////////////////////////////////
// ExPoint

struct ExPoint
{
	int x, y;

	ExPoint() { }
//	ExPoint() : x(0), y(0) { }
	ExPoint(int i) : x(i), y(i) { }
	ExPoint(int x, int y) : x(x), y(y) { }
	ExPoint(const POINT& pt) : x(pt.x), y(pt.y) { }
	ExPoint(const ExPoint& pt) : x(pt.x), y(pt.y) { }
	ExPoint& operator = (const POINT& pt) { x = pt.x; y = pt.y; return *this; }
	ExPoint& operator = (const ExPoint& pt) { x = pt.x; y = pt.y; return *this; }

	void rotccw(ExPoint* dst) const { int t = x; dst->x = y; dst->y = -t; }
	void rotcw(ExPoint* dst) const { int t = x; dst->x = -y; dst->y = t; }
	void rotccw() { this->rotccw(this); }
	void rotcw() { this->rotcw(this); }
	void neg() { x = -x; y = -y; }
	void set(int x, int y) { this->x = x; this->y = y; }
	bool equal(int x, int y) const { return (this->x == x && this->y == y); }
	bool operator == (const ExPoint& pt) const { return (x == pt.x && y == pt.y); }
	bool operator != (const ExPoint& pt) const { return (x != pt.x || y != pt.y); }
	ExPoint& operator += (const ExPoint& pt) { x += pt.x; y += pt.y; return *this; }
	ExPoint& operator -= (const ExPoint& pt) { x -= pt.x; y -= pt.y; return *this; }
	ExPoint& operator += (const POINT& pt) { x += pt.x; y += pt.y; return *this; }
	ExPoint& operator -= (const POINT& pt) { x -= pt.x; y -= pt.y; return *this; }
	ExPoint operator + (const ExPoint& pt) const { return ExPoint(x + pt.x, y + pt.y); }
	ExPoint operator - (const ExPoint& pt) const { return ExPoint(x - pt.x, y - pt.y); }
	ExPoint operator + (const POINT& pt) const { return ExPoint(x + pt.x, y + pt.y); }
	ExPoint operator - (const POINT& pt) const { return ExPoint(x - pt.x, y - pt.y); }
	ExPoint operator - () const { return ExPoint(-x, -y); }
	operator POINT () const { return *(POINT*)this; }
	ExPoint& operator += (const ExSize& sz); // reasonable
	ExPoint& operator -= (const ExSize& sz); // reasonable
};

inline int
ExPointDotProduct(const ExPoint& p1, const ExPoint& p2)
{
	return p1.x*p2.x + p1.y*p2.y;
}

inline int
ExPointCrossPruduct(const ExPoint& p1, const ExPoint& p2)
{
	return p1.x*p2.y - p1.y*p2.x;
}

inline POINT
operator + (const POINT& p1, const ExPoint& p2)
{
	POINT pt;
	pt.x = p1.x + p2.x;
	pt.y = p1.y + p2.y;
	return pt;
}

inline POINT
operator - (const POINT& p1, const ExPoint& p2)
{
	POINT pt;
	pt.x = p1.x - p2.x;
	pt.y = p1.y - p2.y;
	return pt;
}

inline ExPoint
operator * (const ExPoint& pt, int i)
{
	return ExPoint(pt.x*i, pt.y*i);
}

inline ExPoint
operator / (const ExPoint& pt, int i)
{
	return ExPoint(pt.x/i, pt.y/i); // permit devide by 0 exception
}

/////////////////////////////////////////////////////////////////////////////
// ExSize

struct ExSize
{
	int w, h;

	ExSize() { }
//	ExSize() : w(0), h(0) { }
	ExSize(int i) : w(i), h(i) { }
	ExSize(int w, int h) : w(w), h(h) { }
	ExSize(const SIZE& sz) : w(sz.cx), h(sz.cy) { }
	ExSize(const ExSize& sz) : w(sz.w), h(sz.h) { }
	ExSize& operator = (const SIZE& sz) { w = sz.cx; h = sz.cy; return *this; }
	ExSize& operator = (const ExSize& sz) { w = sz.w; h = sz.h; return *this; }

	void clamp() { if (w < 0) w = 0; if (h < 0) h = 0; }
	void set(int w, int h) { this->w = w; this->h = h; }
	bool zero() const { return (this->w == 0 && this->h == 0); }
	bool empty() const { return (this->w <= 0 || this->h <= 0); }
	bool equal(int w, int h) const { return (this->w == w && this->h == h); }
	bool operator == (const ExSize& sz) const { return (w == sz.w && h == sz.h); }
	bool operator != (const ExSize& sz) const { return (w != sz.w || h != sz.h); }
	ExSize& operator += (const ExSize& sz) { w += sz.w; h += sz.h; return *this; }
	ExSize& operator -= (const ExSize& sz) { w -= sz.w; h -= sz.h; return *this; }
	ExSize& operator += (const SIZE& sz) { w += sz.cx; h += sz.cy; return *this; }
	ExSize& operator -= (const SIZE& sz) { w -= sz.cx; h -= sz.cy; return *this; }
	ExSize operator + (const ExSize& sz) { return ExSize(w + sz.w, h + sz.h); }
	ExSize operator - (const ExSize& sz) { return ExSize(w - sz.w, h - sz.h); }
	ExSize operator + (const SIZE& sz) { return ExSize(w + sz.cx, h + sz.cy); }
	ExSize operator - (const SIZE& sz) { return ExSize(w - sz.cx, h - sz.cy); }
	operator SIZE () const { return *(SIZE*)this; }
	ExSize& operator += (const ExPoint& pt); // unreasonable
	ExSize& operator -= (const ExPoint& pt); // unreasonable
};

inline SIZE
operator + (const SIZE& s1, const ExSize& s2)
{
	SIZE sz;
	sz.cx = s1.cx + s2.w;
	sz.cy = s1.cy + s2.h;
	return sz;
}

inline SIZE
operator - (const SIZE& s1, const ExSize& s2)
{
	SIZE sz;
	sz.cx = s1.cx - s2.w;
	sz.cy = s1.cy - s2.h;
	return sz;
}

inline ExSize
operator * (const ExSize& sz, int i)
{
	return ExSize(sz.w*i, sz.h*i); // permit negative size
}

inline ExSize
operator / (const ExSize& sz, int i)
{
	return ExSize(sz.w/i, sz.h/i); // permit devide by 0 exception
}

inline ExPoint
operator + (const ExPoint& pt, const ExSize& sz)
{
	return ExPoint(pt.x + sz.w, pt.y + sz.h); // reasonable
}

inline ExPoint
operator - (const ExPoint& pt, const ExSize& sz)
{
	return ExPoint(pt.x - sz.w, pt.y - sz.h); // reasonable
}

inline ExSize
operator + (const ExSize& sz, const ExPoint& pt)
{
	return ExSize(sz.w + pt.x, sz.h + pt.y); // unreasonable - permit negative size
}

inline ExSize
operator - (const ExSize& sz, const ExPoint& pt)
{
	return ExSize(sz.w - pt.x, sz.h - pt.y); // unreasonable - permit negative size
}

inline ExPoint&
ExPoint::operator += (const ExSize& sz)
{
	this->x += sz.w;
	this->y += sz.h;
	return *this; // reasonable
}

inline ExPoint&
ExPoint::operator -= (const ExSize& sz)
{
	this->x -= sz.w;
	this->y -= sz.h;
	return *this; // reasonable
}

inline ExSize&
ExSize::operator += (const ExPoint& pt)
{
	this->w += pt.x;
	this->h += pt.y;
	return *this; // unreasonable - permit negative size
}

inline ExSize&
ExSize::operator -= (const ExPoint& pt)
{
	this->w -= pt.x;
	this->h -= pt.y;
	return *this; // unreasonable - permit negative size
}

/////////////////////////////////////////////////////////////////////////////
// ExArea

struct ExArea
{
	union {
		struct { int x, y, w, h; }; // x, y, width, height
		struct { ExPoint pos; ExSize size; };
	};

	ExArea() { }
//	ExArea() : x(0), y(0), w(0), h(0) { }
	ExArea(int i) : x(i), y(i), w(i), h(i) { }
	ExArea(int x, int y, int w, int h) : x(x), y(y), w(w), h(h) { }
	ExArea(const ExPoint& pt, const ExSize& sz) : x(pt.x), y(pt.y), w(sz.w), h(sz.h) { }
	ExArea(const ExArea& ar) : x(ar.x), y(ar.y), w(ar.w), h(ar.h) { }
	ExArea(const ExRect& rc);// : x(rc.l), y(rc.t), w(rc.r - rc.l), h(rc.b - rc.t) { }
	ExArea(const RECT& rc) : x(rc.left), y(rc.top), w(rc.right - rc.left), h(rc.bottom - rc.top) { }
	ExArea& operator = (const ExArea& ar) { x = ar.x; y = ar.y; w = ar.w; h = ar.h; return *this; }
	ExArea& operator = (const ExRect& rc);
	ExArea& operator = (const RECT& rc);

	int left  () const { return x; }
	int top   () const { return y; }
	int right () const { return x + w; }
	int bottom() const { return y + h; }
	int width () const { return w; }
	int height() const { return h; }
	ExPoint center() const { return ExPoint(x + w/2, y + h/2); }
	void center(int* px, int* py) const { *px = (x + w/2); *py = (y + h/2); }
	void offset(int dx, int dy) { this->x += dx; this->y += dy; }
	void inset (int dx, int dy) { this->x += dx; this->y += dy; this->w -= dx*2; this->h -= dy*2; } // should check valid
	void center(ExPoint& pt) const { center(&pt.x, &pt.y); }
	void offset(const ExPoint& pt) { offset(pt.x, pt.y); }
	void inset (const ExPoint& pt) { inset(pt.x, pt.y); }
	void left  (int l) { this->x = l; }
	void top   (int t) { this->y = t; }
	void right (int r) { this->w = r - this->x; }
	void bottom(int b) { this->h = b - this->y; }
	void width (int w) { this->w = w; }
	void height(int h) { this->h = h; }
	void init0() { this->x = this->y = this->w = this->h = 0; }
	void set(int x, int y, int w, int h) { this->x = x; this->y = y; this->w = w; this->h = h; }
	void set(const ExPoint& pt, const ExSize& sz) { x = pt.x; y = pt.y; w = sz.w; h = sz.h; }
	bool valid() const { return (w > 0 && h > 0); }
	bool empty() const { return (w <= 0 || h <= 0); }
	bool equal(int x, int y, int w, int h) const { return (this->x == x && this->y == y && this->w == w && this->h == h); }
	bool operator == (const ExArea& ar) const { return (x == ar.x && y == ar.y && w == ar.w && h == ar.h); }
	bool operator != (const ExArea& ar) const { return (x != ar.x || y != ar.y || w != ar.w || h != ar.h); }
	operator RECT* () const { return (RECT*)this; }
	// M$에서 Area와 Rect를 공용으로 쓰므로 명시적 변환함수 정의
	RECT& ToArea(RECT& rc) const { rc.left = x; rc.top = y; rc.right = w; rc.bottom = h; return rc; }
	RECT ToArea() const { RECT rc; rc.left = x; rc.top = y; rc.right = w; rc.bottom = h; return rc; }
	RECT& ToRect(RECT& rc) const { rc.left = x; rc.top = y; rc.right = x + w; rc.bottom = y + h; return rc; }
	RECT ToRect() const { RECT rc; rc.left = x; rc.top = y; rc.right = x + w; rc.bottom = y + h; return rc; }

	bool contain(int x, int y) const;
	bool contain(const ExPoint& pt) const;
	bool contain(int x, int y, int w, int h) const;
	bool contain(const ExArea& ar) const;
	bool containNoEmptyCheck(int x, int y, int w, int h) const;
	bool intersectNoEmptyCheck(const ExArea& a1, const ExArea& a2);
	bool intersect(const ExArea& a1, const ExArea& a2);
	bool intersect(int x, int y, int w, int h);
	bool intersect(const ExArea& ar);
	static bool IsIntersect(const ExArea& a1, const ExArea& a2);
	void join(int x, int y, int w, int h);
	void join(const ExArea& ar);
};

/////////////////////////////////////////////////////////////////////////////
// ExRect

struct ExRect
{
	union {
		struct { int l, t, r, b; }; // left, top, right, bottom
		struct { ExPoint ul, lr; }; // upper-left corner, lower-right corner
	//	struct { ExPoint lt, rb; }; // left-top corner, right-bottom corner
		struct { int x1, y1, x2, y2; }; // box segment for clip region
	};

	ExRect() { }
//	ExRect() : l(0), t(0), r(0), b(0) { }
	ExRect(int i) : l(i), t(i), r(i), b(i) { }
	ExRect(int l, int t, int r, int b) : l(l), t(t), r(r), b(b) { }
	ExRect(const ExPoint& ul, const ExPoint& lr) : l(ul.x), t(ul.y), r(lr.x), b(lr.y) { }
	ExRect(const ExArea& ar) : l(ar.x), t(ar.y), r(ar.right()), b(ar.bottom()) { }
	ExRect(const ExRect& rc) : l(rc.l), t(rc.t), r(rc.r), b(rc.b) { }
	ExRect(const RECT& rc) : l(rc.left), t(rc.top), r(rc.right), b(rc.bottom) { }
	ExRect& operator = (const ExRect& rc) { l = rc.l; t = rc.t; r = rc.r; b = rc.b; return *this; }
	ExRect& operator = (const ExArea& ar);
	ExRect& operator = (const RECT& rc);

	int left  () const { return l; }
	int top   () const { return t; }
	int right () const { return r; }
	int bottom() const { return b; }
	int width () const { return r - l; }
	int height() const { return b - t; }
	ExSize size() const { return ExSize(r - l, b - t); }
	ExPoint center() const { return ExPoint((l + r)/2, (t + b)/2); }
	void center(int* px, int* py) const { *px = (l + r)/2; *py = (t + b)/2; }
	void offset(int dx, int dy) { this->l += dx; this->t += dy; this->r += dx; this->b += dy; }
	void inset (int dx, int dy) { this->l += dx; this->t += dy; this->r -= dx; this->b -= dy; } // should check valid or sort
	void center(ExPoint& pt) const { center(&pt.x, &pt.y); }
	void offset(const ExPoint& pt) { offset(pt.x, pt.y); }
	void inset (const ExPoint& pt) { inset(pt.x, pt.y); }
	void left  (int l) { this->l = l; }
	void top   (int t) { this->t = t; }
	void right (int r) { this->r = r; }
	void bottom(int b) { this->b = b; }
	void width (int w) { this->r = this->l + w; }
	void height(int h) { this->b = this->t + h; }
	void init0() { this->l = this->t = this->r = this->b = 0; }
	void sort() { if (l > r) ex_swap<int>(l, r); if (t > b) ex_swap<int>(t, b); }
	void set(int l, int t, int r, int b) { this->l = l; this->t = t; this->r = r; this->b = b; }
	void set(const ExPoint& ul, const ExPoint& lr) { l = ul.x; t = ul.y; r = lr.x; b = lr.y; }
	bool valid() const { return (l < r && t < b); }
	bool empty() const { return (l >= r || t >= b); }
	bool equal(int l, int t, int r, int b) const { return (this->l == l && this->t == t && this->r == r && this->b == b); }
	bool operator == (const ExRect& rc) const { return (l == rc.l && t == rc.t && r == rc.r && b == rc.b); }
	bool operator != (const ExRect& rc) const { return (l != rc.l || t != rc.t || r != rc.r || b != rc.b); }
//	operator pixman_box32_t* () const { return (pixman_box32_t*)this; } // 쫑 with RECT* ()
	pixman_box32_t* box32() const { return (pixman_box32_t*)this; }
	operator RECT* () const { return (RECT*)this; }
	// M$에서 Area와 Rect를 공용으로 쓰므로 명시적 변환함수 정의
	RECT& ToArea(RECT& rc) const { rc.left = l; rc.top = t; rc.right = r - l; rc.bottom = b - t; return rc; }
	RECT ToArea() const { RECT rc; rc.left = l; rc.top = t; rc.right = r - l; rc.bottom = b - t; return rc; }
	RECT& ToRect(RECT& rc) const { rc.left = l; rc.top = t; rc.right = r; rc.bottom = b; return rc; }
	RECT ToRect() const { RECT rc; rc.left = l; rc.top = t; rc.right = r; rc.bottom = b; return rc; }

	bool contain(int x, int y) const;
	bool contain(const ExPoint& pt) const;
	bool contain(int l, int t, int r, int b) const;
	bool contain(const ExRect& rc) const;
	bool containNoEmptyCheck(int l, int t, int r, int b) const;
	bool intersectNoEmptyCheck(const ExRect& r1, const ExRect& r2);
	bool intersect(const ExRect& r1, const ExRect& r2);
	bool intersect(int l, int t, int r, int b);
	bool intersect(const ExRect& rc);
	static bool IsIntersect(const ExRect& r1, const ExRect& r2);
	void join(int l, int t, int r, int b);
	void join(const ExRect& rc);
};

//
// area & rect cross assign operators (also copy constructors)
//
inline
ExArea::ExArea(const ExRect& rc)
	: x(rc.l)
	, y(rc.t)
	, w(rc.r - rc.l)
	, h(rc.b - rc.t)
{
}

inline ExArea&
ExArea::operator = (const ExRect& rc)
{
	x = rc.l;
	y = rc.t;
	w = rc.r - rc.l;
	h = rc.b - rc.t;
	return *this;
}

inline ExRect&
ExRect::operator = (const ExArea& ar)
{
	l = ar.x;
	t = ar.y;
	r = ar.x + ar.w;
	b = ar.y + ar.h;
	return *this;
}

inline ExArea&
ExArea::operator = (const RECT& rc)
{
	x = rc.left;
	y = rc.top;
	w = rc.right - rc.left;
	h = rc.bottom - rc.top;
	return *this;
}

inline ExRect&
ExRect::operator = (const RECT& rc)
{
	l = rc.left;
	t = rc.top;
	r = rc.right;
	b = rc.bottom;
	return *this;
}

//
// rect & area op funcs
//
inline bool
ExRect::contain(int x, int y) const
{
	return ((uint)(x - l) < (uint)(r - l) &&
			(uint)(y - t) < (uint)(b - t));
}

inline bool
ExArea::contain(int x, int y) const
{
	return ((uint)(x - this->x) < (uint)w &&
			(uint)(y - this->y) < (uint)h);
}

inline bool
ExRect::contain(const ExPoint& pt) const
{
	return ((uint)(pt.x - l) < (uint)(r - l) &&
			(uint)(pt.y - t) < (uint)(b - t));
}

inline bool
ExArea::contain(const ExPoint& pt) const
{
	return ((uint)(pt.x - this->x) < (uint)w &&
			(uint)(pt.y - this->y) < (uint)h);
}

inline bool
ExRect::contain(int l, int t, int r, int b) const
{
	return (l < r && t < b && !this->empty() &&
			this->l <= l && this->t <= t &&
			this->r >= r && this->b >= b);
}

inline bool
ExArea::contain(int x, int y, int w, int h) const
{
//	ExRect rc(*this);
//	return rc.contain(x, y, x + w, y + h);
	return ExRect(*this).contain(x, y, x + w, y + h);
}

inline bool
ExRect::contain(const ExRect& rc) const
{
	return (!rc.empty() && !this->empty() &&
			l <= rc.l && t <= rc.t &&
			r >= rc.r && b >= rc.b);
}

inline bool
ExArea::contain(const ExArea& ar) const
{
//	ExRect rc(*this);
//	return rc.contain(ExRect(ar));
	return ExRect(*this).contain(ExRect(ar));
}

inline bool
ExRect::containNoEmptyCheck(int l, int t, int r, int b) const
{
	assert(l < r && t < b);
	assert(this->l < this->r && this->t < this->b);
	return (this->l <= l && this->t <= t &&
			this->r >= r && this->b >= b);
}

inline bool
ExArea::containNoEmptyCheck(int x, int y, int w, int h) const
{
//	ExRect rc(*this);
//	return rc.containNoEmptyCheck(x, y, x + w, y + h);
	return ExRect(*this).containNoEmptyCheck(x, y, x + w, y + h);
}

inline bool
ExRect::intersectNoEmptyCheck(const ExRect& r1, const ExRect& r2)
{
	assert(&r1 && &r2);
	assert(!r1.empty() && !r2.empty());
	if (r1.l < r2.r && r2.l < r1.r &&
		r1.t < r2.b && r2.t < r1.b) {
		l = ex_max<const int>(r1.l, r2.l);
		t = ex_max<const int>(r1.t, r2.t);
		r = ex_min<const int>(r1.r, r2.r);
		b = ex_min<const int>(r1.b, r2.b);
		return true;
	}
	return false;
}

inline bool
ExArea::intersectNoEmptyCheck(const ExArea& a1, const ExArea& a2)
{
	ExRect rc(*this);
	bool r = rc.intersectNoEmptyCheck(ExRect(a1), ExRect(a2));
	if (r) *this = rc;
	return r;
}

inline bool
ExRect::intersect(const ExRect& r1, const ExRect& r2)
{
//	assert(&r1 && &r2);
	if (!r1.empty() && !r2.empty() &&
		r1.l < r2.r && r2.l < r1.r &&
		r1.t < r2.b && r2.t < r1.b) {
		l = ex_max<const int>(r1.l, r2.l);
		t = ex_max<const int>(r1.t, r2.t);
		r = ex_min<const int>(r1.r, r2.r);
		b = ex_min<const int>(r1.b, r2.b);
		return true;
	}
	return false;
}

inline bool
ExArea::intersect(const ExArea& a1, const ExArea& a2)
{
	ExRect rc(*this);
	bool r = rc.intersect(ExRect(a1), ExRect(a2));
	if (r) *this = rc;
	return r;
}

inline bool
ExRect::intersect(int l, int t, int r, int b)
{
	if (l < r && t < b && !this->empty() &&
		this->l < r && l < this->r &&
		this->t < b && t < this->b) {
		if (this->l < l) this->l = l;
		if (this->t < t) this->t = t;
		if (this->r > r) this->r = r;
		if (this->b > b) this->b = b;
		return true;
	}
	return false;
}

inline bool
ExArea::intersect(int x, int y, int w, int h)
{
	ExRect rc(*this);
	bool r = rc.intersect(x, y, x + w, y + h);
	if (r) *this = rc;
	return r;
}

inline bool
ExRect::intersect(const ExRect& rc)
{
//	assert(&rc);
	return this->intersect(rc.l, rc.t, rc.r, rc.b);
}

inline bool
ExArea::intersect(const ExArea& ar)
{
//	assert(&ar);
	return this->intersect(ar.x, ar.y, ar.w, ar.h);
}

inline bool
ExRect::IsIntersect(const ExRect& r1, const ExRect& r2)
{
	return (!r1.empty() && !r2.empty() &&
			r1.l < r2.r && r2.l < r1.r &&
			r1.t < r2.b && r2.t < r1.b);
}

inline bool
ExArea::IsIntersect(const ExArea& a1, const ExArea& a2)
{
	return ExRect::IsIntersect(ExRect(a1), ExRect(a2));
}

#define ExRectIsIntersect ExRect::IsIntersect
#define ExAreaIsIntersect ExArea::IsIntersect

inline void
ExRect::join(int l, int t, int r, int b)
{
	if (l >= r || t >= b)
		return;
	if (this->l >= this->r || this->t >= this->b)
		this->set(l, t, r, b);
	else {
		if (this->l > l) this->l = l;
		if (this->t > t) this->t = t;
		if (this->r < r) this->r = r;
		if (this->b < b) this->b = b;
	}
}

inline void
ExArea::join(int x, int y, int w, int h)
{
	if (0 >= w || 0 >= h)
		return;
	if (0 >= this->w || 0 >= this->h)
		this->set(x, y, w, h);
	else {
		int r = x + w;
		int b = y + h;
		int this_r = this->right();
		int this_b = this->bottom();
		if (this->x > x) this->x = x;
		if (this->y > y) this->y = y;
		if (this_r < r) this->right(r);
		if (this_b < b) this->bottom(b);
	}
}

inline void
ExRect::join(const ExRect& rc)
{
	this->join(rc.l, rc.t, rc.r, rc.b);
}

inline void
ExArea::join(const ExArea& ar)
{
	this->join(ar.x, ar.y, ar.w, ar.h);
}

//
// contain point funcs
//
#if 1 // deprecated
inline bool
ExRectContainPoint(int left, int top, int right, int bottom, int x, int y)
{
	return ExRect(left, top, right, bottom).contain(x, y);
}

inline bool
ExRectContainPoint(const ExRect& rc, const ExPoint& pt)
{
	return rc.contain(pt);
}

inline bool
ExAreaContainPoint(const ExArea& ar, const ExPoint& pt)
{
	return ar.contain(pt);
}

inline bool
ExRectContainPoint(const RECT& rc, const POINT& pt)
{
	return ExRect(rc).contain(ExPoint(pt));
}

inline bool
ExAreaContainPoint(const RECT& rc, const POINT& pt)
{
	return ExArea(rc).contain(ExPoint(pt));
}
#endif

/////////////////////////////////////////////////////////////////////////////
// ExArc

struct ExArc
{
	short x, y;
	unsigned short w, h;
	short angle1, angle2;

	ExArc() { }
//	ExArc() : x(0), y(0), w(0), h(0), angle1(0), angle2(0) { }
};

/////////////////////////////////////////////////////////////////////////////
// ExSpan

struct ExSpan
{
	int x, y, w;

	ExSpan() { }
//	ExSpan() : x(0), y(0), w(0) { }
	ExSpan(int x, int y, int w) : x(x), y(y), w(w) { }
};

/////////////////////////////////////////////////////////////////////////////
// ExTile

struct ExTile
{
	ExRect rect;
	ExTile* next;

	ExTile() { }
//	ExTile() : rect(0, 0, 0, 0), next(NULL) { }
	ExTile(const ExArea& ar) : rect(ar), next(NULL) { }
	ExTile(const ExRect& rc) : rect(rc), next(NULL) { }
	// TBD
};

#endif//__exgeomet_h__
