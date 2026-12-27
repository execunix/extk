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

#ifndef __ex_h__
#define __ex_h__

#include <exapp.h>
#include <exarg.h>
#include <exbutton.h>
#include <excairo.h>
#include <excolor.h>
#include <excore.h>
#include <exdebug.h>
#include <exdevice.h>
#include <exdialog.h>
#include <exdisp.h>
#include <exdnd.h>
#include <exdraw.h>
#include <exerror.h>
#include <exevent.h>
#include <exgeomet.h>
#include <exgraph.h>
#include <eximage.h>
#include <exinput.h>
#include <exlabel.h>
#include <exlist.h>
#include <exmemory.h>
#include <exobject.h>
#include <expixmap.h>
#include <exposix.h>
#include <exregion.h>
#include <exscreen.h>
#include <exsearch.h>
#include <exsignal.h>
#include <exslice.h>
#include <exstyle.h>
#include <exthread.h>
#include <extimer.h>
#include <exutil.h>
#include <exvisual.h>
#include <exwidget.h>
#include <exwindow.h>

namespace ex
{
	static const char* lib_name = "ExLib";
	static const int lib_ver = 0x20050101;
}

#endif//__ex_h__
