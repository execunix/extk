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

#ifndef __exevent_h__
#define __exevent_h__

#include <extype.h>
#include <exthread.h>
#include <exgeomet.h>

struct ExEvent
{
	long            type;
	short           subtype;
	short           processing_flags;
	void*           emitter;		// 이벤트 발생자: GWES(=NULL),위젯,...
	void*           collector;		// 이벤트 수신자: 필터,콜백,...
	short           input_group;
	short           flags;
	long            serial;			// TBD...
	long            timestamp;
	ExPoint         translation;
	short           num_rects;
	short           data_len;
	void*           data;			// windows message, etc...
	MSG             msg;
};

struct ExModalCtrl
{
	long            flags;
	long            level;
	void*           result;
	ExThreadCond*   cond;
	ExModalCtrl**   prev;
	ExModalCtrl*    next;
};

enum ExEventProcessingFlags
{
	Ex_ProcFakeEvent	= 1 << 0,	// RO
	Ex_ProcBackEvent	= 1 << 1,	// RO
	Ex_EventConsumed	= 1 << 2,	// RO
	Ex_DirectedFocus	= 1 << 3,	// RO
	Ex_FocusBranch		= 1 << 4,	// RO
	Ex_TypeSpecific		= 0x0ff0,	// RO
	Ex_UserReserved		= 0xf000,	// RO
};

typedef int (*ExEventFunc)(ExEvent& event);

extern ExEventFunc ex_event_func;

inline void
ExSetEventFunc(ExEventFunc func)
{
	ex_event_func = func;
}

int   ExModalUnblock(ExModalCtrl* ctrl, void* result);
void* ExModalBlock(ExModalCtrl* ctrl, long flags);
int   PhEventRead(ExEvent& event);

/**
ExModalUnblock()
	Stop a modal loop
Description:
	ExModalUnblock() causes the corresponding ExModalBlock() call to return the
	value passed to the result argument. If you call PtModalUnblock() more than
	once before PtModalBlock() returns, only the first call matters; don't call
	PtModalUnblock() after PtModalBlock() has returned.
Returns:
	0	Success.
	-1	An error occurred.
*/

/**
ExModalBlock()
	Start a modal loop
Description:
	ExModalBlock() implements a modal loop.
	ExModalBlock() doesn't return until ExModalUnblock() is called with the same
	value of its ctrl argument. The structure pointed to by ctrl doesn't need to
	be initialized in any special way.
Returns:
	NULL on error, or the value passed as the second argument to ExModalUnblock()
	(don't use NULL or you won't be able to recognize a failure).
*/

/**
PhEventRead()
	Provide asynchronous event notification
Description:
	This function provides an asynchronous event-notification mechanism.
Returns:
	0	no messages are available
	1	a message is available
*/

#endif//__exevent_h__
