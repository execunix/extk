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

#ifndef __exdisp_h__
#define __exdisp_h__

#include <exobject.h>

class ExDisplay : public ExObject
{
public:
	int         type;
	long        flags;
	void*       queued_events;
	void*       queued_tail;
	/* Information for determining if the latest button click is part of a double-click or triple-click */
	long        button_x[2];			/* The last 2 button click positions. */
	long        button_y[2];
	long        double_click_distance;	/* Maximum distance between clicks in pixels */
	long        double_click_count;
	ulong       button_react_delay;
	ulong       button_click_time[2];	/* The last 2 button click times. */
	ulong       double_click_time;		/* Maximum time between clicks in msecs */
	int         button_number[2];		/* The last 2 buttons to be pressed. */
	ExWidget*   button_widget[2];		/* The last 2 widgets to receive button presses. */
	ExWindow*   button_window[2];		/* The last 2 windows to receive button presses. */
	ExDevice*   core_pointer;			/* Core pointer device */
	uint        closed : 1;				/* Whether this display has been closed */
public:
	virtual ~ExDisplay() { }
	explicit ExDisplay() : ExObject(), type(0), flags(0) { }
	explicit ExDisplay(int type) : ExObject(), type(type), flags(0) { }
public:
	long GetFlags(long masks = Ex_True) const {
		return (masks & flags);
	}
	long SetFlags(long masks, long value = Ex_True) {
		return (flags = ((~masks & flags) | (masks & value)));
	}
	void Fini();
	void Init();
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
	// display classification
	virtual const wchar* get_display_name() { return L"ExDisplay"; }
	virtual int          get_n_screens() { return 1; }
	virtual ExScreen*    get_screen(int screen_num) { return NULL; }
	virtual ExScreen*    get_default_screen() { return NULL; }
	/* Signals */
	virtual void close(Bool is_error) { }
public:
	Ex_DECLARE_TYPEINFO(ExDisplay, ExObject);
};

#endif//__exdisp_h__
