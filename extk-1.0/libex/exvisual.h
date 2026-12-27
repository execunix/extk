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

#ifndef __exvisual_h__
#define __exvisual_h__

/////////////////////////////////////////////////////////////////////////////
// functions for the graphic classification

class ExVisual
{
public:
	~ExVisual() { }
	ExVisual() { }
public:
	bool Save();
	bool Restore();
};

extern ExVisual exvisual;

#endif//__exvisual_h__
