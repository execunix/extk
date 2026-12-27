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

void
ExDisplay::Fini()
{
}

void
ExDisplay::Init()
{
	type = 0;
	flags = 0;
	queued_events = NULL;
	queued_tail = NULL;
	button_x[0] = 0;
	button_x[1] = 0;
	button_y[0] = 0;
	button_y[1] = 0;
	double_click_distance = 32;
	double_click_count = 0;
	button_react_delay = 500;
	button_click_time[0] = 0;
	button_click_time[1] = 0;
	double_click_time = 250;
	button_number[0] = 0;
	button_number[1] = 0;
	button_widget[0] = NULL;
	button_widget[1] = NULL;
	button_window[0] = NULL;
	button_window[1] = NULL;
	core_pointer = NULL;
	closed = 0;
}

