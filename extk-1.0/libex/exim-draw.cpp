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

#include <eximage.h>
#include <exdebug.h>

// impl. no clip, no mask, support 32bpp only but fast

void
ExImageFillRectAlphaEx(ExImage* img, const ExRect* rect, uchar alpha, uchar a_out)
{
	dprintf(L"%s\n", __funcw__);
	if (!(img && img->bits))
		return;
	ExRect rc;
	if (img->bpp == 32) {
		if (rect == NULL ||
			rect->empty()) {
			rc.init0();
		} else {
			rc = *rect;
			if (rc.l < 0)
				rc.l = 0;
			if (rc.t < 0)
				rc.t = 0;
			if (rc.r > img->width)
				rc.r = img->width;
			if (rc.b > img->height)
				rc.b = img->height;
		}
		register uchar* p = img->bits;
		register int y = 0;
		for (; y < rc.t; y++) {
			register uchar* p_end = p + img->bpl;
			for (; p < p_end; p += 4)
				p[3] = a_out;
		}
		for (; y < rc.b; y++) {
			register uchar* p_endl = p + rc.l*4;
			register uchar* p_endr = p + rc.r*4;
			register uchar* p_endw = p + img->bpl;
			for (; p < p_endl; p += 4)
				p[3] = a_out;
			for (; p < p_endr; p += 4)
				p[3] = alpha;
			for (; p < p_endw; p += 4)
				p[3] = a_out;
		}
		for (; y < img->height; y++) {
			register uchar* p_end = p + img->bpl;
			for (; p < p_end; p += 4)
				p[3] = a_out;
		}
	}
}

void
ExImageFillRectAlpha(ExImage* img, const ExRect* rect, uchar alpha)
{
	if (!(img && img->bits))
		return;
	ExRect rc;
	if (img->bpp == 32) {
		if (rect) {
			rc = *rect;
			if (rc.l < 0)
				rc.l = 0;
			if (rc.t < 0)
				rc.t = 0;
			if (rc.r > img->width)
				rc.r = img->width;
			if (rc.b > img->height)
				rc.b = img->height;
		} else {
			rc.l = 0;
			rc.t = 0;
			rc.r = img->width;
			rc.b = img->height;
		}
		register int y = rc.t;
		register uchar* p_y = img->bits + img->bpl*y;
		for (; y < rc.b; y++) {
			register uchar* p = p_y + rc.l*4;
			register uchar* q = p_y + rc.r*4;
			for (; p < q; p += 4)
				p[3] = alpha;
			p_y += img->bpl;
		}
	}
}

void
ExImageFillRectRgbEx(ExImage* img, const ExRect* rect, ExColor rgb, ExColor rgb_out)
{
	dprintf(L"%s\n", __funcw__);
	if (!(img && img->bits))
		return;
	ExRect rc;
	if (img->bpp == 32) {
		if (rect == NULL ||
			rect->empty()) {
			rc.init0();
		} else {
			rc = *rect;
			if (rc.l < 0)
				rc.l = 0;
			if (rc.t < 0)
				rc.t = 0;
			if (rc.r > img->width)
				rc.r = img->width;
			if (rc.b > img->height)
				rc.b = img->height;
		}
		register uchar* p = img->bits;
		register int y = 0;
		for (; y < rc.t; y++) {
			register uchar* p_end = p + img->bpl;
			for (; p < p_end; p += 4)
				*(uint32_t*)p = (0xff000000 & *(uint32_t*)p) | rgb_out;
		}
		for (; y < rc.b; y++) {
			register uchar* p_endl = p + rc.l*4;
			register uchar* p_endr = p + rc.r*4;
			register uchar* p_endw = p + img->bpl;
			for (; p < p_endl; p += 4)
				*(uint32_t*)p = (0xff000000 & *(uint32_t*)p) | rgb_out;
			for (; p < p_endr; p += 4)
				*(uint32_t*)p = (0xff000000 & *(uint32_t*)p) | rgb;
			for (; p < p_endw; p += 4)
				*(uint32_t*)p = (0xff000000 & *(uint32_t*)p) | rgb_out;
		}
		for (; y < img->height; y++) {
			register uchar* p_end = p + img->bpl;
			for (; p < p_end; p += 4)
				*(uint32_t*)p = (0xff000000 & *(uint32_t*)p) | rgb_out;
		}
	}
}

void
ExImageFillRectRgb(ExImage* img, const ExRect* rect, ExColor rgb)
{
	if (!(img && img->bits))
		return;
	ExRect rc;
	if (img->bpp == 32) {
		if (rect) {
			rc = *rect;
			if (rc.l < 0)
				rc.l = 0;
			if (rc.t < 0)
				rc.t = 0;
			if (rc.r > img->width)
				rc.r = img->width;
			if (rc.b > img->height)
				rc.b = img->height;
		} else {
			rc.l = 0;
			rc.t = 0;
			rc.r = img->width;
			rc.b = img->height;
		}
		register int y = rc.t;
		register uchar* p_y = img->bits + img->bpl*y;
		for (; y < rc.b; y++) {
			register uchar* p = p_y + rc.l*4;
			register uchar* q = p_y + rc.r*4;
			for (; p < q; p += 4)
				*(uint32_t*)p = (0xff000000 & *(uint32_t*)p) | rgb;
			p_y += img->bpl;
		}
	}
}

void
ExImageFillRectEx(ExImage* img, const ExRect* rect, ExColor color, ExColor c_out)
{
	dprintf(L"%s\n", __funcw__);
	if (!(img && img->bits))
		return;
	ExRect rc;
	if (img->bpp == 32) {
		if (rect == NULL ||
			rect->empty()) {
			rc.init0();
		} else {
			rc = *rect;
			if (rc.l < 0)
				rc.l = 0;
			if (rc.t < 0)
				rc.t = 0;
			if (rc.r > img->width)
				rc.r = img->width;
			if (rc.b > img->height)
				rc.b = img->height;
		}
		register uchar* p = img->bits;
		register int y = 0;
		for (; y < rc.t; y++) {
			register uchar* p_end = p + img->bpl;
			for (; p < p_end; p += 4)
				*(uint32_t*)p = c_out;
		}
		for (; y < rc.b; y++) {
			register uchar* p_endl = p + rc.l*4;
			register uchar* p_endr = p + rc.r*4;
			register uchar* p_endw = p + img->bpl;
			for (; p < p_endl; p += 4)
				*(uint32_t*)p = c_out;
			for (; p < p_endr; p += 4)
				*(uint32_t*)p = color;
			for (; p < p_endw; p += 4)
				*(uint32_t*)p = c_out;
		}
		for (; y < img->height; y++) {
			register uchar* p_end = p + img->bpl;
			for (; p < p_end; p += 4)
				*(uint32_t*)p = c_out;
		}
	}
}

void
ExImageFillRect(ExImage* img, const ExRect* rect, ExColor color)
{
	if (!(img && img->bits))
		return;
	ExRect rc;
	if (img->bpp == 32) {
		if (rect) {
			rc = *rect;
			if (rc.l < 0)
				rc.l = 0;
			if (rc.t < 0)
				rc.t = 0;
			if (rc.r > img->width)
				rc.r = img->width;
			if (rc.b > img->height)
				rc.b = img->height;
		} else {
			rc.l = 0;
			rc.t = 0;
			rc.r = img->width;
			rc.b = img->height;
		}
		register int y = rc.t;
		register uchar* p_y = img->bits + img->bpl*y;
		for (; y < rc.b; y++) {
			register uchar* p = p_y + rc.l*4;
			register uchar* q = p_y + rc.r*4;
			for (; p < q; p += 4)
				*(uint32_t*)p = color;
			p_y += img->bpl;
		}
	}
}

void
ExImageBlitAlpha(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy)
{
	// 대충임시땜빵 32bpp only.
	assert(dstimg != srcimg);
	assert(dstimg->bpp == 32 && srcimg->bpp == 32);
	if (sx < 0) { dx -= sx; w += sx; sx = 0; }
	if (sy < 0) { dy -= sy; h += sy; sy = 0; }
	if ((sx + w) > srcimg->width) w = srcimg->width - sx;
	if ((sy + h) > srcimg->height) h = srcimg->height - sy;
	if (dx < 0) { sx -= dx; w += dx; dx = 0; }
	if (dy < 0) { sy -= dy; h += dy; dy = 0; }
	if ((dx + w) > dstimg->width) w = dstimg->width - dx;
	if ((dy + h) > dstimg->height) h = dstimg->height - dy;
	if (w <= 0 || h <= 0) return; // 휴...고라파...
	size_t spnext = srcimg->bpl - w*4;
	size_t dpnext = dstimg->bpl - w*4;
	uchar* sp = srcimg->bits + srcimg->bpl*sy + sx*4;
	uchar* dp = dstimg->bits + dstimg->bpl*dy + dx*4;
	while (h--) {
		int width = w;
		while (width--) {
			dp[3] = sp[3];
			sp += 4;
			dp += 4;
		}
		sp += spnext;
		dp += dpnext;
	}
}

void
ExImageBlitRgb(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy)
{
	// 대충임시땜빵 32bpp only.
	assert(dstimg != srcimg);
	assert(dstimg->bpp == 32 && srcimg->bpp == 32);
	if (sx < 0) { dx -= sx; w += sx; sx = 0; }
	if (sy < 0) { dy -= sy; h += sy; sy = 0; }
	if ((sx + w) > srcimg->width) w = srcimg->width - sx;
	if ((sy + h) > srcimg->height) h = srcimg->height - sy;
	if (dx < 0) { sx -= dx; w += dx; dx = 0; }
	if (dy < 0) { sy -= dy; h += dy; dy = 0; }
	if ((dx + w) > dstimg->width) w = dstimg->width - dx;
	if ((dy + h) > dstimg->height) h = dstimg->height - dy;
	if (w <= 0 || h <= 0) return; // 휴...고라파...
	size_t spnext = srcimg->bpl - w*4;
	size_t dpnext = dstimg->bpl - w*4;
	uchar* sp = srcimg->bits + srcimg->bpl*sy + sx*4;
	uchar* dp = dstimg->bits + dstimg->bpl*dy + dx*4;
	while (h--) {
		int width = w;
		while (width--) {
			// ARM 프로세서는 바이트 연산보다 머신워드(32bit)쉬프트조합 연산이 더 빠르다.
			uint32_t src = 0x00ffffff & *(uint32_t*)sp;
			uint32_t dst = 0xff000000 & *(uint32_t*)dp;
			*(uint32_t*)dp = src | dst;
		//	dp[0] = sp[0];
		//	dp[1] = sp[1];
		//	dp[2] = sp[2];
			sp += 4;
			dp += 4;
		}
		sp += spnext;
		dp += dpnext;
	}
}

void
ExImageBlit(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy)
{
	// 제대로하려면클리핑마스킹래스터오피비피피모드펑션테이블기타등등..
	// 대충임시땜빵 32bpp only. 그런대로 빠름
	assert(dstimg != srcimg);
	assert(dstimg->bpp == 32 && srcimg->bpp == 32);
	if (sx < 0) { dx -= sx; w += sx; sx = 0; }
	if (sy < 0) { dy -= sy; h += sy; sy = 0; }
	if ((sx + w) > srcimg->width) w = srcimg->width - sx;
	if ((sy + h) > srcimg->height) h = srcimg->height - sy;
	if (dx < 0) { sx -= dx; w += dx; dx = 0; }
	if (dy < 0) { sy -= dy; h += dy; dy = 0; }
	if ((dx + w) > dstimg->width) w = dstimg->width - dx;
	if ((dy + h) > dstimg->height) h = dstimg->height - dy;
	if (w <= 0 || h <= 0) return; // 휴...고라파...
	// TBD 하려니 장난아니군ㅠㅠ pixman lib나 써야겠다...
//	pixman_blt((uint32_t*)srcimg->bits, (uint32_t*)dstimg->bits,
//		srcimg->bpl, dstimg->bpl,srcimg->bpp, dstimg->bpp,
//		dr.l+sx-dx, dr.t+sy-dy, dr.l, dr.t, dr.width(), dr.height()); // 젠장 x86 전용이네
	size_t spnext = srcimg->bpl - w*4;
	size_t dpnext = dstimg->bpl - w*4;
	uchar* sp = srcimg->bits + srcimg->bpl*sy + sx*4;
	uchar* dp = dstimg->bits + dstimg->bpl*dy + dx*4;
	while (h--) {
		int width = w;
		while (width--) {
			*(uint32_t*)dp = *(uint32_t*)sp;
			sp += 4;
			dp += 4;
		}
		sp += spnext;
		dp += dpnext;
	}
}

// 그림 그리는 함수의 전달인자는 일반적으로 지역변수로 재사용되는 경우가 많으므로
// 경우에 따라서는 구조체포인터를 전달하여 스택에 지역변수를 따로 만드는 방식보다
// 함수호출할 때 그냥 쭈욱 풀어서 전달하는게 성능상 더 낫다. 쓰기는 불편하지만..

/* WARNING: This file is generated by combine.pl from combine.inc.
   Please edit one of those files rather than this one. */

#define COMPONENT_SIZE 8
#define MASK 0xff
#define ONE_HALF 0x80

#define A_SHIFT 8 * 3
#define R_SHIFT 8 * 2
#define G_SHIFT 8
#define A_MASK 0xff000000
#define R_MASK 0xff0000
#define G_MASK 0xff00

#define RB_MASK 0xff00ff
#define AG_MASK 0xff00ff00
#define RB_ONE_HALF 0x800080
#define RB_MASK_PLUS_ONE 0x10000100

#define ALPHA_8(x) ((x) >> A_SHIFT)
#define RED_8(x) (((x) >> R_SHIFT) & MASK)
#define GREEN_8(x) (((x) >> G_SHIFT) & MASK)
#define BLUE_8(x) ((x) & MASK)

/*
 * Helper macros.
 */

#define MUL_UN8(a, b, t)						\
    ((t) = (a) * (b) + ONE_HALF, ((((t) >> G_SHIFT ) + (t) ) >> G_SHIFT ))

#define DIV_UN8(a, b)							\
    (((uint16_t) (a) * MASK) / (b))

#define ADD_UN8(x, y, t)				     \
    ((t) = x + y,					     \
     (uint32_t) (uint8_t) ((t) | (0 - ((t) >> G_SHIFT))))

#define DIV_ONE_UN8(x)							\
    (((x) + ONE_HALF + (((x) + ONE_HALF) >> G_SHIFT)) >> G_SHIFT)

/*
 * The methods below use some tricks to be able to do two color
 * components at the same time.
 */

/*
 * x_rb = (x_rb * a) / 255
 */
#define UN8_rb_MUL_UN8(x, a, t)						\
    do									\
    {									\
	t  = ((x) & RB_MASK) * (a);					\
	t += RB_ONE_HALF;						\
	x = (t + ((t >> G_SHIFT) & RB_MASK)) >> G_SHIFT;		\
	x &= RB_MASK;							\
    } while (0)

/*
 * x_rb = min (x_rb + y_rb, 255)
 */
#define UN8_rb_ADD_UN8_rb(x, y, t)					\
    do									\
    {									\
	t = ((x) + (y));						\
	t |= RB_MASK_PLUS_ONE - ((t >> G_SHIFT) & RB_MASK);		\
	x = (t & RB_MASK);						\
    } while (0)

/*
 * x_rb = (x_rb * a_rb) / 255
 */
#define UN8_rb_MUL_UN8_rb(x, a, t)					\
    do									\
    {									\
	t  = (x & MASK) * (a & MASK);					\
	t |= (x & R_MASK) * ((a >> R_SHIFT) & MASK);			\
	t += RB_ONE_HALF;						\
	t = (t + ((t >> G_SHIFT) & RB_MASK)) >> G_SHIFT;		\
	x = t & RB_MASK;						\
    } while (0)

/*
 * x_c = (x_c * a) / 255
 */
#define UN8x4_MUL_UN8(x, a)						\
    do									\
    {									\
	uint32_t r1, r2, t;						\
									\
	r1 = (x);							\
	UN8_rb_MUL_UN8 (r1, a, t);					\
									\
	r2 = (x) >> G_SHIFT;						\
	UN8_rb_MUL_UN8 (r2, a, t);					\
									\
	x = r1 | (r2 << G_SHIFT);					\
    } while (0)

/*
 * x_c = (x_c * a) / 255 + y_c
 */
#define UN8x4_MUL_UN8_ADD_UN8x4(x, a, y)				\
    do									\
    {									\
	uint32_t r1, r2, r3, t;						\
									\
	r1 = (x);							\
	r2 = (y) & RB_MASK;						\
	UN8_rb_MUL_UN8 (r1, a, t);					\
	UN8_rb_ADD_UN8_rb (r1, r2, t);					\
									\
	r2 = (x) >> G_SHIFT;						\
	r3 = ((y) >> G_SHIFT) & RB_MASK;				\
	UN8_rb_MUL_UN8 (r2, a, t);					\
	UN8_rb_ADD_UN8_rb (r2, r3, t);					\
									\
	x = r1 | (r2 << G_SHIFT);					\
    } while (0)

/*
 * x_c = (x_c * a + y_c * b) / 255
 */
#define UN8x4_MUL_UN8_ADD_UN8x4_MUL_UN8(x, a, y, b)			\
    do									\
    {									\
	uint32_t r1, r2, r3, t;						\
									\
	r1 = x;								\
	r2 = y;								\
	UN8_rb_MUL_UN8 (r1, a, t);					\
	UN8_rb_MUL_UN8 (r2, b, t);					\
	UN8_rb_ADD_UN8_rb (r1, r2, t);					\
									\
	r2 = (x >> G_SHIFT);						\
	r3 = (y >> G_SHIFT);						\
	UN8_rb_MUL_UN8 (r2, a, t);					\
	UN8_rb_MUL_UN8 (r3, b, t);					\
	UN8_rb_ADD_UN8_rb (r2, r3, t);					\
									\
	x = r1 | (r2 << G_SHIFT);					\
    } while (0)

/*
 * x_c = (x_c * a_c) / 255
 */
#define UN8x4_MUL_UN8x4(x, a)						\
    do									\
    {									\
	uint32_t r1, r2, r3, t;						\
									\
	r1 = x;								\
	r2 = a;								\
	UN8_rb_MUL_UN8_rb (r1, r2, t);					\
									\
	r2 = x >> G_SHIFT;						\
	r3 = a >> G_SHIFT;						\
	UN8_rb_MUL_UN8_rb (r2, r3, t);					\
									\
	x = r1 | (r2 << G_SHIFT);					\
    } while (0)

/*
 * x_c = (x_c * a_c) / 255 + y_c
 */
#define UN8x4_MUL_UN8x4_ADD_UN8x4(x, a, y)				\
    do									\
    {									\
	uint32_t r1, r2, r3, t;						\
									\
	r1 = x;								\
	r2 = a;								\
	UN8_rb_MUL_UN8_rb (r1, r2, t);					\
	r2 = y & RB_MASK;						\
	UN8_rb_ADD_UN8_rb (r1, r2, t);					\
									\
	r2 = (x >> G_SHIFT);						\
	r3 = (a >> G_SHIFT);						\
	UN8_rb_MUL_UN8_rb (r2, r3, t);					\
	r3 = (y >> G_SHIFT) & RB_MASK;					\
	UN8_rb_ADD_UN8_rb (r2, r3, t);					\
									\
	x = r1 | (r2 << G_SHIFT);					\
    } while (0)

/*
 * x_c = (x_c * a_c + y_c * b) / 255
 */
#define UN8x4_MUL_UN8x4_ADD_UN8x4_MUL_UN8(x, a, y, b)			\
    do									\
    {									\
	uint32_t r1, r2, r3, t;						\
									\
	r1 = x;								\
	r2 = a;								\
	UN8_rb_MUL_UN8_rb (r1, r2, t);					\
	r2 = y;								\
	UN8_rb_MUL_UN8 (r2, b, t);					\
	UN8_rb_ADD_UN8_rb (r1, r2, t);					\
									\
	r2 = x >> G_SHIFT;						\
	r3 = a >> G_SHIFT;						\
	UN8_rb_MUL_UN8_rb (r2, r3, t);					\
	r3 = y >> G_SHIFT;						\
	UN8_rb_MUL_UN8 (r3, b, t);					\
	UN8_rb_ADD_UN8_rb (r2, r3, t);					\
									\
	x = r1 | (r2 << G_SHIFT);					\
    } while (0)

/*
   x_c = min(x_c + y_c, 255)
 */
#define UN8x4_ADD_UN8x4(x, y)						\
    do									\
    {									\
	uint32_t r1, r2, r3, t;						\
									\
	r1 = x & RB_MASK;						\
	r2 = y & RB_MASK;						\
	UN8_rb_ADD_UN8_rb (r1, r2, t);					\
									\
	r2 = (x >> G_SHIFT) & RB_MASK;					\
	r3 = (y >> G_SHIFT) & RB_MASK;					\
	UN8_rb_ADD_UN8_rb (r2, r3, t);					\
									\
	x = r1 | (r2 << G_SHIFT);					\
    } while (0)

static inline uint32_t
over (uint32_t src,
      uint32_t dest)
{
    uint32_t a = ~src >> 24;

    UN8x4_MUL_UN8_ADD_UN8x4 (dest, a, src);

    return dest;
}

void
ExImageAlphaBlendOver(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy)
{
	// 대충임시땜빵 32bpp only.
	assert(dstimg != srcimg);
	assert(dstimg->bpp == 32 && srcimg->bpp == 32);
	if (sx < 0) { dx -= sx; w += sx; sx = 0; }
	if (sy < 0) { dy -= sy; h += sy; sy = 0; }
	if ((sx + w) > srcimg->width) w = srcimg->width - sx;
	if ((sy + h) > srcimg->height) h = srcimg->height - sy;
	if (dx < 0) { sx -= dx; w += dx; dx = 0; }
	if (dy < 0) { sy -= dy; h += dy; dy = 0; }
	if ((dx + w) > dstimg->width) w = dstimg->width - dx;
	if ((dy + h) > dstimg->height) h = dstimg->height - dy;
	if (w <= 0 || h <= 0) return; // 휴...고라파...
	size_t spnext = srcimg->bpl - w*4;
	size_t dpnext = dstimg->bpl - w*4;
	uchar* sp = srcimg->bits + srcimg->bpl*sy + sx*4;
	uchar* dp = dstimg->bits + dstimg->bpl*dy + dx*4;
	while (h--) {
		int width = w;
		while (width--) {
			if (sp[3] == 0xff) {
				*(uint32_t*)dp = *(uint32_t*)sp;
			} else if (*(uint32_t*)sp) {
				// dst = (dst * alpha) / 255 + src
				// ARM 프로세서는 바이트 연산보다 머신워드(32bit)쉬프트조합 연산이 더 빠르다.
				*(uint32_t*)dp = over(*(uint32_t*)sp, *(uint32_t*)dp);
				// 이렇게 해도 pixman simd 보다 느리군...
			}
			sp += 4;
			dp += 4;
		}
		sp += spnext;
		dp += dpnext;
	}
}

void
ExImageAlphaBlend(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy, long op)
{
	// TBD...는 하지말고 그냥 있는거나 쓸까...
	if (op == Ex_ImageOpOver) { // Over
		ExImageAlphaBlendOver(dstimg, dx, dy, w, h, srcimg, sx, sy);
	} else { // Copy
		ExImageBlit(dstimg, dx, dy, w, h, srcimg, sx, sy);
	}
}
