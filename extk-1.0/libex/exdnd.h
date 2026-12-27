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

#ifndef __exdnd_h__
#define __exdnd_h__

#include <extype.h>

enum ExDragAction
{
	Ex_ACTION_DEFAULT			= 1 << 0,
	Ex_ACTION_COPY				= 1 << 1,
	Ex_ACTION_MOVE				= 1 << 2,
	Ex_ACTION_LINK				= 1 << 3,
	Ex_ACTION_PRIVATE			= 1 << 4,
	Ex_ACTION_ASK				= 1 << 5
};

enum ExDragProtocol
{
	Ex_DRAG_PROTO_MOTIF,
	Ex_DRAG_PROTO_XDND,
	Ex_DRAG_PROTO_ROOTWIN,		/* A root window with nobody claiming drags */
	Ex_DRAG_PROTO_NONE,			/* Not a valid drag window */
	Ex_DRAG_PROTO_WIN32_DROPFILES, /* The simple WM_DROPFILES dnd */
	Ex_DRAG_PROTO_OLE2,			/* The complex OLE2 dnd (not implemented) */
	Ex_DRAG_PROTO_LOCAL,		/* Intra-app */
};

struct ExDragContext
{
	ExDragProtocol protocol;
	Bool is_source;
	ExWinmap* source_window;
	ExWinmap* dest_window;
	void* targets;
	ExDragAction actions;
	ExDragAction suggested_action;
	ExDragAction action;
	uint32 start_time;
//	void* windowing_data;
};

#endif//__exdnd_h__
