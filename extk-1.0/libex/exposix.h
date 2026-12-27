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

#ifndef __exposix_h__
#define __exposix_h__

#include <exmacro.h>

#ifdef _WIN32_WCE

#ifdef __cplusplus
extern "C" {
#endif

time_t time(time_t* t);
void abort(void);

#ifdef __cplusplus
}
#endif

#endif

#endif//__exposix_h__
