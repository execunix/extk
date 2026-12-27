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

#ifndef __exdraw_h__
#define __exdraw_h__

#include <exgraph.h>
#include <exobject.h>

struct ExTrapezoid
{
	double y1, x11, x21, y2, x12, x22;
};

class ExDrawable : public ExObject
{
public:
	int     type;
	long    flags;
public:
	virtual ~ExDrawable() { }
	explicit ExDrawable() : ExObject(), type(0), flags(0) { }
	explicit ExDrawable(int type) : ExObject(), type(type), flags(0) { }
public:
	long GetFlags(long masks = Ex_True) const {
		return (masks & flags);
	}
	long SetFlags(long masks, long value = Ex_True) {
		return (flags = ((~masks & flags) | (masks & value)));
	}
public:
	/* seldomly overidden */
	virtual ExObject* constructor(uint n_construct_properties, void* construct_properties) { return NULL; }
	/* overridable methods */
	virtual void set_property(uint property_id, const void* value, ExParamSpec* pspec) { }
	virtual void get_property(uint property_id, void* value, ExParamSpec* pspec) { }
	virtual void dispose() { }
	virtual void finalize() { }
	/* seldomly overidden */
	virtual void dispatch_properties_changed(uint n_pspecs, ExParamSpec** pspecs) { }
	/* signals */
	virtual void notify(ExParamSpec* pspec) { }
	/* called when done constructing */
	virtual void constructed() { }
	// drawable classification
//	virtual ExGC* create_gc(ExGCValues* values, ExGCValuesMask mask);
	virtual void draw_rectangle(ExGC* gc, Bool filled, int x, int y, int width, int height) { }
	virtual void draw_arc(ExGC* gc, Bool filled, int x, int y, int width, int height, int angle1, int angle2) { }
	virtual void draw_polygon(ExGC* gc, Bool filled, ExPoint* points, int npoints) { }
	virtual void draw_text(ExFont* font, ExGC* gc, int x, int y, const char* text, int text_length) { }
	virtual void draw_text_wc(ExFont* font, ExGC* gc, int x, int y, const wchar* text, int text_length) { }
	virtual void draw_drawable(ExGC* gc, ExDrawable* src, int xsrc, int ysrc, int xdest, int ydest, int width, int height) { }
	virtual void draw_points(ExGC* gc, ExPoint* points, int npoints) { }
//	virtual void draw_segments(ExGC* gc, ExSegment* segs, int nsegs) { }
	virtual void draw_lines(ExGC* gc, ExPoint* points, int npoints) { }
	virtual void draw_glyphs(ExGC* gc, void* font, int x, int y, void* glyphs) { }
	virtual void draw_image(ExGC* gc, ExImage* image, int xsrc, int ysrc, int xdest, int ydest, int width, int height) { }
	virtual int  get_depth() { return 0; }
	virtual void get_size(int* width, int* height) { }
	virtual void set_colormap(ExColormap* cmap) { }
	virtual ExColormap* get_colormap() { return NULL; }
	virtual ExVisual*   get_visual() { return NULL; }
	virtual ExScreen*   get_screen() { return NULL; }
	virtual ExImage*    get_image(int x, int y, int width, int height) { return NULL; }
	virtual ExRegion*   get_clip_region() { return NULL; }
	virtual ExRegion*   get_visible_region() { return NULL; }
	virtual ExDrawable* get_composite_drawable(int x, int y, int width, int height, int* composite_x_offset, int* composite_y_offset) { return NULL; }
//	virtual void draw_pixbuf(ExGC* gc, ExPixbuf* pixbuf, int src_x, int src_y, int dest_x, int dest_y, int width, int height, ExRgbDither dither, int x_dither, int y_dither) { return NULL; }
	virtual ExImage* _copy_to_image(ExImage* image, int src_x, int src_y, int dest_x, int dest_y, int width, int height);
//	virtual void draw_glyphs_transformed(ExGC* gc, PangoMatrix* matrix, PangoFont* font, int x, int y, PangoGlyphString* glyphs) { }
	virtual void draw_trapezoids(ExGC* gc, ExTrapezoid* trapezoids, int n_trapezoids) { }
	virtual cairo_surface_t* ref_cairo_surface() { return NULL; }
public:
	Ex_DECLARE_TYPEINFO(ExDrawable, ExObject);
};

#endif//__exdraw_h__
