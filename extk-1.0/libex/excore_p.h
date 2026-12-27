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

#ifndef __excore_p_h__
#define __excore_p_h__

#include <extype.h>
#include <excore.h>
//#include <exdebug.h>
//#include <exerror.h>
//#include <exevent.h>
//#include <algorithm>
//#include <vector>
#include <list>
#include <map>
//#include <set>
//using namespace std;

//typedef std::list<ExWidget*> ExWidgetList;
class ExWidgetList : public std::list<ExWidget*> { };
class ExWindowMap : public std::map<HWND, ExWindow*> { };

/////////////////////////////////////////////////////////////////////////////
// core private variables

extern ExWidgetList ex_core_destroyed_list;
extern ExWidgetList ex_core_floating_list;
extern ExWidgetList ex_core_toplevel_list;
extern ExWidgetList ex_core_window_list;
extern ExWidgetList ex_core_widget_list;
extern ExWindowMap  ex_core_window_map;

extern ulong ex_comp_value;

/////////////////////////////////////////////////////////////////////////////
// core private functions

ulong ex_core_timer_list_invoke(const ulong ex_tick_count);
void  ex_core_timer_list_clearlist();

#endif//__excore_p_h__
