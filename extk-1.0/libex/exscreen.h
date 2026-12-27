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

#ifndef __exscreen_h__
#define __exscreen_h__

#include <exobject.h>

class ExScreen : public ExObject
{
public:
	int     type;
	long    flags;
	uint    closed : 1;
	ExGC*   normal_gcs[32];
	ExGC*   exposure_gcs[32];
	cairo_font_options_t* font_options;
	double  resolution; /* pixels/points scale factor for fonts */
public:
	virtual ~ExScreen() { }
	explicit ExScreen() : ExObject(), type(0), flags(0) { }
	explicit ExScreen(int type) : ExObject(), type(type), flags(0) { }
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
	// screen classification
	virtual void size_changed() { }
	virtual void monitors_changed() { }
	virtual void composited_changed() { }
public:
	Ex_DECLARE_TYPEINFO(ExScreen, ExObject);
};

ExColormap* ExScreenGetDefaultColormap(ExScreen* screen);
void        ExScreenSetDefaultColormap(ExScreen* screen, ExColormap* colormap);
ExColormap* ExScreenGetSystemColormap(ExScreen* screen);
ExVisual*   ExScreenGetSystemVisual(ExScreen* screen);
ExColormap* ExScreenGetRgbaColormap(ExScreen* screen);
ExVisual*   ExScreenGetRgbaVisual(ExScreen* screen);
ExColormap* ExScreenGetRgbColormap(ExScreen* screen);
ExVisual*   ExScreenGetRgbVisual(ExScreen* screen);
Bool        ExScreenIsComposited(ExScreen* screen);

ExWindow*   ExScreenGetRootWindow(ExScreen* screen);
ExDisplay*  ExScreenGetDisplay(ExScreen* screen);
int         ExScreenGetNumber(ExScreen* screen);
int         ExScreenGetWidth(ExScreen* screen);
int         ExScreenGetHeight(ExScreen* screen);

int         ExScreenGetMonitorNumber(ExScreen* screen);
void        ExScreenGetMonitorArea(ExScreen* screen, int monitor_num, ExArea* dest);
int         ExScreenGetMonitorAtPoint(ExScreen* screen, int x, int y);
int         ExScreenGetMonitorAtWindow(ExScreen* screen, ExWindow* window);
void        ExScreenBroadcastClientMessage(ExScreen* screen, ExEvent* event);

ExScreen*   ExScreenGetDefault(void);
void        ExScreenSetFontOptions(ExScreen* screen, const cairo_font_options_t* options);
const cairo_font_options_t* ExScreenGetFontOptions(ExScreen* screen);
ExWindow*   ExScreenGetActiveWindow(ExScreen* screen);
double      ExScreenGetResolution(ExScreen* screen);
void        ExScreenSetResolution(ExScreen* screen, double dpi);

#endif//__exscreen_h__
