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

#ifndef __exarg_h__
#define __exarg_h__

#include <excore.h>
#include <exgeomet.h>

struct ExArg
{
	long type;
	union {
		long        data[2];
		char        char_data;
		uchar       uchar_data;
		Bool        bool_data;
		int         int_data;
		uint        uint_data;
		long        long_data;
		ulong       ulong_data;
		float       float_data;
		double      double_data;
		char*       string_data;
		void*       object_data;
		void*       pointer_data;
		struct { ExCallback callback_data; };
	};
//	long len;
};

struct ExParamSpec
{
	int type;
};

struct ExSelectionData
{
	ExAtom selection;
	ExAtom target;
	ExAtom type;
	int format;
	uchar* data;
	int length;
	ExDisplay* display;
};

struct ExTargetEntry
{
	char* target;
	uint flags;
	uint info;
};

struct ExTargetList
{
	void* list;
	uint ref_count;
};

struct ExTargetPair
{
	ExAtom target;
	uint flags;
	uint info;
};

struct ExTooltip
{
	ExWidget* window;
	ExWidget* alignment;
	ExWidget* box;
	ExWidget* image;
	ExWidget* label;
	ExWidget* custom_widget;

	ExWindow* current_window;
	ExWidget* keyboard_widget;

	ExWidget* tooltip_widget;
	ExWinmap* toplevel_window;

	double last_x;
	double last_y;
	ExWinmap* last_window;

	uint timeout_id;
	uint browse_mode_timeout_id;

	ExRect tip_area;

	uint browse_mode_enabled : 1;
	uint keyboard_mode_enabled : 1;
	uint tip_area_set : 1;
	uint custom_was_reset : 1;
};

#endif//__exarg_h__
