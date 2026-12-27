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

#ifndef __exdevice_h__
#define __exdevice_h__

#include <extype.h>

/* Types for XInput support */
struct ExDeviceKey
{
	uint           keyval;
	ExModifierType modifiers;
};

struct ExDeviceInfo
{
	uint32         deviceid;
	char*          name;
	ExInputSource  source;
	ExInputMode    mode;
	int            has_cursor;		/* TRUE if the X pointer follows device motion */
	int            num_axes;
	ExAxisUse*     axes;			/* Specifies use for each axis */
	int            num_keys;
	ExDeviceKey*   keys;
};

ExDevice* ExDeviceOpen(const char* device_name);

#endif//__exdevice_h__
