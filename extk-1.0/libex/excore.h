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

#ifndef __excore_h__
#define __excore_h__

#include <extype.h>
#include <exdisp.h>
#include <eximage.h>
#include <extimer.h>
#include <exwidget.h>
#include <exwindow.h>
#include <exscreen.h>
#include <exthread.h>

/////////////////////////////////////////////////////////////////////////////
// core class

class ExCore
{
public:
	static int          halt;
	static long         flags;
	static ExImage      surface; // TBD on-screen
	static ExImage      backbuf; // TBD off-screen
	static ExDisplay    display;
	static ExScreen     screen;
	static ExWindow     root;
//	static ExRegion     merged_rgn;
//	static ExRegion     realiz_rgn;
//	static ExRegion     shadow_rgn;
	static ExWidget*    wgt_capture;
	static ExWidget*    wgt_entered; // cause event broken
	static ExWidget*    wgt_pressed; // cause event broken
	static ExWidget*    wgt_focused; // cause event broken
	static ExEvent      final_input;
	static ExTimer      but_timer;
	static ExTimer      key_timer;
	static long         key_state;
	static HDC          hdc; // deprecated
	static ExImage*     gc; // memgc
	static cairo_t*     cr; // memcr

public:
	ExCore();
	static void Fini();
	static void Init();
	static int  GetHalt() { return halt; }
	static int  SetHalt(int r) { return halt = (r | 0x80000000); }
	static void ClearHalt() { halt = 0; }
	static void InitRoot();
	static void InitRoot(const ExRect& disp_rc);
	static void InitRoot(const ExRect& disp_rc, ExImage* surface, ExImage* backbuf);
	static ExWidget* EnumBackToFront(ExWidget* begin, ExWidget* end, ExCallback& cb, ExCallbackInfo* cbinfo);
	static ExWidget* EnumFrontToBack(ExWidget* begin, ExWidget* end, ExCallback& cb, ExCallbackInfo* cbinfo);
	static int  ClearDestroyedList();
	static int  CheckInvalidRegion();
	static int  SetupVisibleRegion();
	static int  MergeDamagedRegion();
	static int  FlushPendingUpdate();
	static ExWidget* GetPointOwner(const ExPoint& pt);
	static ExWidget* GetSelectable(const ExPoint& pt);
	static long& ButRepeatCnt() { return (long&)but_timer.userdata; };
	static long& KeyRepeatCnt() { return (long&)key_timer.userdata; };

public:
	friend class ExWindow;
	friend class ExWidget;
	friend class ExTimer;
};

/////////////////////////////////////////////////////////////////////////////
// core APIs

inline int
ExFlush() // return total flushed count
{
	return ExCore::FlushPendingUpdate();
}

inline bool
ExHasPendingUpdate()
{
	return ExCore::root.HasPendingUpdate();
}

inline ExWindow*
ExGetRootWindow()
{
	return &ExCore::root;
}

inline ExWindow*
ExGetBackWindow()
{
	return (ExWindow*)ExCore::root.ChildBack();
}

inline ExWindow*
ExGetFrontWindow()
{
	return (ExWindow*)ExCore::root.ChildFront();
}

inline ExWidget*
ExEnumBackToFront(ExWidget* begin, ExWidget* end, ExCallback& cb, ExCallbackInfo* cbinfo)
{
	return ExCore::EnumBackToFront(begin, end, cb, cbinfo);
}

inline ExWidget*
ExEnumFrontToBack(ExWidget* begin, ExWidget* end, ExCallback& cb, ExCallbackInfo* cbinfo)
{
	return ExCore::EnumFrontToBack(begin, end, cb, cbinfo);
}

// ExGetCapture()
// ExGetEntered()
// ExGetPressed()
// ExGetFocused()

inline ExWidget*
ExGetCapture()
{
	return ExCore::wgt_capture;
}

inline ExWidget*
ExGetEntered()
{
	return ExCore::wgt_entered;
}

inline ExWidget*
ExGetPressed()
{
	return ExCore::wgt_pressed;
}

inline ExWidget*
ExGetFocused()
{
	return ExCore::wgt_focused;
}

// ExSetCapture() - capture all events
// ExSetEntered() - prevent Ex_CbTrigger
// ExSetPressed() - prevent Ex_CbRepeat/Ex_CbActivate
// ExSetFocused() - prevent Ex_CbGotFocus/Ex_CbLostFocus

inline ExWidget*
ExSetCapture(ExWidget* widget)
{
	ExWidget* wgttmp = ExCore::wgt_capture;
	ExCore::wgt_capture = widget;
	return wgttmp;
}

inline ExWidget*
ExSetEntered(ExWidget* widget)
{
	ExWidget* wgttmp = ExCore::wgt_entered;
	if (wgttmp)
		wgttmp->SetEFlags(Ex_PtrEntered, Ex_False);
	if (widget)
		widget->SetEFlags(Ex_PtrEntered, Ex_True);
	ExCore::wgt_entered = widget;
	return wgttmp;
}

inline ExWidget*
ExSetPressed(ExWidget* widget)
{
	ExWidget* wgttmp = ExCore::wgt_pressed;
//	if (wgttmp)
//		ExCore::but_timer.Stop();
	if (wgttmp)
		wgttmp->SetEFlags(Ex_ButPressed, Ex_False);
	if (widget)
		widget->SetEFlags(Ex_ButPressed, Ex_True);
	ExCore::wgt_pressed = widget;
	return wgttmp;
}

inline ExWidget*
ExSetFocused(ExWidget* widget)
{
	ExWidget* wgttmp = ExCore::wgt_focused;
	if (wgttmp)
		wgttmp->SetEFlags(Ex_GotFocused, Ex_False);
	if (widget)
		widget->SetEFlags(Ex_GotFocused, Ex_True);
	ExCore::wgt_focused = widget;
	return wgttmp;
}

inline void ExCancelPtrEvent() { ExSetEntered(NULL); } // TBD
inline void ExCancelButEvent() { ExSetPressed(NULL); } // TBD
inline void ExCancelKeyEvent() { ExSetFocused(NULL); } // TBD

// ExGetVirtualKeyDown()
// ExGetButRepeatCount()
// ExGetKeyRepeatCount()
// ExGetDoubleClickCount()
// ExSetDoubleClickCount()
// ExSetDoubleClickTime()
// ExSetDoubleClickDistance()
// ExSetButtonReactDelay()

inline long
ExGetVirtualKeyDown()
{
	return ExCore::key_state;
}

inline long
ExGetButRepeatCount()
{
	return ExCore::ButRepeatCnt();
}

inline long
ExGetKeyRepeatCount()
{
	return ExCore::KeyRepeatCnt();
}

inline long
ExGetDoubleClickCount()
{
	if (GetTickCount() -
		ExCore::display.button_click_time[1] >
		ExCore::display.double_click_time)
		ExCore::display.double_click_count = 0;
	return ExCore::display.double_click_count;
}

inline void
ExSetDoubleClickCount(long double_click_count)
{
	ExCore::display.double_click_count = double_click_count;
}

inline void
ExSetDoubleClickTime(ulong double_click_time)
{
	ExCore::display.double_click_time = double_click_time;
}

inline void
ExSetDoubleClickDistance(long double_click_distance)
{
	ExCore::display.double_click_distance = double_click_distance;
}

inline void
ExSetButtonReactDelay(ulong button_react_delay)
{
	ExCore::display.button_react_delay = button_react_delay;
}

/////////////////////////////////////////////////////////////////////////////
// core context variables

extern	ulong		ex_tick_count;
extern	ulong		ex_clip_opaque;
extern	ulong		ex_flush_serial;
extern	ulong		ex_paint_serial;

extern	ulong		ex_but_timer_default_initial;
extern	ulong		ex_but_timer_default_repeat;
extern	ulong		ex_key_timer_default_initial;
extern	ulong		ex_key_timer_default_repeat;

extern	ulong		ex_but_timer_instant_initial;
extern	ulong		ex_but_timer_instant_repeat;
extern	ulong		ex_key_timer_instant_initial;
extern	ulong		ex_key_timer_instant_repeat;

extern	ExDrawFunc	ex_drawfunc_trap;

/////////////////////////////////////////////////////////////////////////////
// core context functions

#if 1 // TBD
// Determine whether a container or its family is in flux
int ExIsFluxing(ExWidget* container);
// Prevent repairs to a container widget and its children
int ExStartFlux(ExWidget* container);
// Decrement the flux count for a container
int ExEndFlux(ExWidget* container);
// Prevent repairs to a container widget and its children
int ExContainerHold(ExWidget* container);
// Decrement the flux count for a container, potentially damaging the container
int ExContainerRelease(ExWidget* container);
#endif

int ExLinkTimerStop(ExTimer* link, ExObject* object, ExCallbackInfo* cbinfo);
int ExLinkDestroy(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo);
int ExLinkUnrealize(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo);
int ExLinkRealize(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo);
int ExLinkDamage(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo);

void      ExWindowMapInsert(HWND hwnd, ExWindow* window);
void      ExWindowMapRemove(HWND hwnd);
ExWindow* ExWindowMapSearch(HWND hwnd);

/////////////////////////////////////////////////////////////////////////////
// core message constants

// WM_GWES 0x0000~0x03FF : Messages reserved for use by the system
// WM_USER 0x0400~0x7FFF : Integer messages for use by private window classes
// WM_APP  0x8000~0xBFFF : Messages available for use by applications

#define WM_ExEvGWES	0xB000 // (WM_APP+0x3000)
#define WM_ExEvEmit	0xBFFE // (WM_APP+0x3FFE)
#define WM_ExEvWake	0xBFFF // (WM_APP+0x3FFF)

/////////////////////////////////////////////////////////////////////////////
// core message functions

inline bool ExIsEvGWES(UINT message) { return (message & WM_ExEvGWES) == WM_ExEvGWES; }
inline UINT ExGetEvGWES(UINT message) { return message - WM_ExEvGWES; }
inline UINT ExSetEvGWES(UINT message) { return message + WM_ExEvGWES; }

#if 0 // TBD
void ExSetEvent(ExEvent* ev, HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
int  ExEmitEvGWES(ExEvent* ev, UINT message, WPARAM wParam, LPARAM lParam);
int  ExEmit(ExEvent* ev, ExRect* rects, void* data);
#endif

inline void
ExWakeupMainThread()
{
	if (!ExIsMainThread())
		PostThreadMessage(ex_main_thread.idThread, WM_ExEvWake, 0, 0); // wakeup
}

#endif//__excore_h__
