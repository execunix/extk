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

#include <exevent.h>

/**
ExEventPeek()
	Provide asynchronous event notification
Description:
	This function provides an asynchronous event-notification mechanism.
Returns:
	0	no messages are available
	1	a message is available
*/
static int
ExEventPeek(ExEvent& event)
{
	BOOL bRet;
	ExLeave();
	bRet = PeekMessage(&event.msg, NULL, 0, 0, PM_REMOVE);
	ExEnter();
	#if 0
	if (bRet != FALSE &&
		event.msg.message == WM_MOUSEMOVE) {
		HWND hwnd = event.msg.hwnd;
		while (PeekMessage(&event.msg, hwnd,
			WM_MOUSEMOVE, WM_MOUSEMOVE, PM_REMOVE)) {
			; // 연속발생 WM_MOUSEMOVE 제거
		}
	}
	#endif
	return bRet;
}

ExEventFunc ex_event_func = &ExEventPeek;

int
PhEventRead(ExEvent& event)
{
	return ex_event_func(event);
}

