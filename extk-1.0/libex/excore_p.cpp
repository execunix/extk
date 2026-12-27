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

#include <excore.h>
#include "excore_p.h"

/////////////////////////////////////////////////////////////////////////////
// core private variables

ExWidgetList ex_core_destroyed_list;
ExWidgetList ex_core_floating_list;
ExWidgetList ex_core_toplevel_list;
ExWidgetList ex_core_window_list;
ExWidgetList ex_core_widget_list;
ExWindowMap  ex_core_window_map;

/////////////////////////////////////////////////////////////////////////////
// core private functions

void
ExWindowMapInsert(HWND hwnd, ExWindow* window)
{
	assert(hwnd && window);
	assert(ex_core_window_map.find(hwnd) == ex_core_window_map.end());
//	ex_core_window_map[hwnd] = window;
//	ex_core_window_map.insert(ExWindowMap::value_type(hwnd, window));
	std::pair<ExWindowMap::iterator, bool> pr;
	pr = ex_core_window_map.insert(ExWindowMap::value_type(hwnd, window));
	assert(pr.second == false && pr.first->second == window);
	assert(pr.second == true);
}

void
ExWindowMapRemove(HWND hwnd)
{
	assert(hwnd);
//	ex_core_window_map.erase(hwnd);
	ExWindowMap::iterator i = ex_core_window_map.find(hwnd);
	assert(ex_core_window_map.end() != i);
	if (ex_core_window_map.end() != i)
		ex_core_window_map.erase(i);
}

ExWindow*
ExWindowMapSearch(HWND hwnd)
{
	assert(hwnd);
	ExWindowMap::iterator i = ex_core_window_map.find(hwnd);
	return ex_core_window_map.end() != i ? i->second : NULL;
}

