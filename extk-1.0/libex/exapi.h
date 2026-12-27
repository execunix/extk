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

#ifndef __exapi_h__
#define __exapi_h__

#include <ex.h>

//
// core APIs - deprecated
//

inline bool
ExEmitMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	BOOL r = PostMessage(hwnd, message, wParam, lParam);
	return r ? true : false;
}

inline bool
ExEmitKeyEvent(ExWidget* widget, UINT message, int virtkey, long keydata)
{
	HWND hwnd;
	if (widget && widget->GetFlags(Ex_Realized) &&
		(hwnd = widget->GetWindow()->GetHwnd()) != NULL) {
		return ExEmitMessage(hwnd, message, virtkey, keydata);
	}
	return false;
}

inline bool
ExEmitPtrEvent(ExWidget* widget, UINT message, WPARAM wParam, int x, int y)
{
	HWND hwnd;
	if (widget && widget->GetFlags(Ex_Realized) &&
		(hwnd = widget->GetWindow()->GetHwnd()) != NULL) {
		ExPoint pt(widget->GetRect().center());
		x += pt.x;
		y += pt.y;
		SetCursorPos(x, y);
		LPARAM lParam = MAKELPARAM(x, y);
		return ExEmitMessage(hwnd, message, wParam, lParam);
	}
	return false;
}

inline bool
ExEmitButPress(ExWidget* widget, int x, int y)
{
	return (ExEmitPtrEvent(widget, WM_MOUSEMOVE, 0, x, y) &&
			ExEmitPtrEvent(widget, WM_LBUTTONDOWN, 0, x, y));
}

inline bool
ExEmitButRelease(ExWidget* widget, int x, int y)
{
	return ExEmitPtrEvent(widget, WM_LBUTTONUP, 0, x, y);
}

//
// ExTimer APIs - deprecated
//

inline ExTimer*
ExTimerCreate(ExTimer* timer, ExCallback& timer_cb)
{
	//ExTimer* timer = new ExTimer(timer_cb); // alloc new instance
	timer->SetCallback(timer_cb);
	assert(timer != NULL);
	return timer;
}

inline void
ExTimerDelete(ExTimer* timer) // Returns: 0 Success. -1 An error occurred.
{
	timer->Stop();
	//delete timer;
}

inline int
ExTimerStop(ExTimer* timer)
{
	return timer->Stop();
}

inline int
ExTimerStart(ExTimer* timer, ulong initial)
{
	return timer->Start(initial);
}

inline int
ExTimerStart(ExTimer* timer, ulong initial, ulong repeat)
{
	return timer->Start(initial, repeat);
}

//
// ExWidget APIs - deprecated
//

inline long
ExWidgetGetEFlags(ExWidget* widget, long masks = Ex_True)
{
	return widget->GetEFlags(masks);
}

inline long
ExWidgetSetEFlags(ExWidget* widget, long masks, long value = Ex_True)
{
	return widget->SetEFlags(masks, value);
}

inline long
ExWidgetGetFlags(ExWidget* widget, long masks = Ex_True)
{
	return widget->GetFlags(masks);
}

inline long
ExWidgetSetFlags(ExWidget* widget, long masks, long value = Ex_True)
{
	return widget->SetFlags(masks, value);
}

/* Filter/Handler/Callback APIs */

inline void
ExAddFilter(ExWidget* widget, ExCallback& cb, long evmask, int pos = -1)
{
	widget->AddFilter(cb, evmask, pos);
}

inline void
ExRemoveFilter(ExWidget* widget, ExCallback& cb, long evmask)
{
	widget->RemoveFilter(cb, evmask);
}

inline int
ExInvokeFilter(ExWidget* widget, ExCallbackInfo* cbinfo, long evmask)
{
	return widget->InvokeFilter(cbinfo, evmask);
}

inline void
ExAddHandler(ExWidget* widget, ExCallback& cb, long evmask, int pos = -1)
{
	widget->AddHandler(cb, evmask, pos);
}

inline void
ExRemoveHandler(ExWidget* widget, ExCallback& cb, long evmask)
{
	widget->RemoveHandler(cb, evmask);
}

inline int
ExInvokeHandler(ExWidget* widget, ExCallbackInfo* cbinfo, long evmask)
{
	return widget->InvokeHandler(cbinfo, evmask);
}

inline void
ExAddCallback(ExWidget* widget, ExCallback& cb, long cbtype, int pos = -1)
{
	widget->AddCallback(cb, cbtype, pos);
}

inline void
ExRemoveCallback(ExWidget* widget, ExCallback& cb, long cbtype)
{
	widget->RemoveCallback(cb, cbtype);
}

inline int
ExInvokeCallback(ExWidget* widget, ExCallbackInfo* cbinfo, long cbtype)
{
	return widget->InvokeCallback(cbinfo, cbtype);
}

inline ExCallbackList*
ExGetCallbackList(ExWidget* widget, long cbtype)
{
	return widget->GetCallbackList(cbtype);
}

inline int
ExCallbackListInvoke(ExCallbackList* cblist, ExObject* object, ExCallbackInfo* cbinfo)
{
	assert(cblist != NULL); // allow null cbinfo or widget (intentional)
	return cblist->Invoke(object, *cbinfo);
}

inline void
ExSetDrawFunc(ExWidget* widget, const ExDrawFunc& drawfunc)
{
	widget->SetDrawFunc(drawfunc);
}

inline void
ExGetDrawFunc(ExWidget* widget, ExDrawFunc* drawfunc)
{
	widget->GetDrawFunc(*drawfunc);
}

inline void
ExSetOpaqueRegion(ExWidget* widget, const ExRegion& op)
{
	widget->SetOpaqueRegion(op);
}

inline void
ExSetOpaque(ExWidget* widget, long flag /* should be Ex_True or Ex_False */)
{
	widget->SetOpaque(flag);
}

inline int
ExWidgetUnrealize(ExWidget* widget) // Returns: 0 Success. -1 An error occurred.
{
	return widget->Unrealize();
}

inline int
ExWidgetRealize(ExWidget* widget) // Returns: 0 Success. -1 An error occurred.
{
	return widget->Realize();
}

inline int
ExWidgetDestroy(ExWidget* widget) // Returns: 0 Success. -1 An error occurred.
{
	return widget->Destroy();
}

inline int
ExWidgetCreate(ExWidget* widget, ExWidget* parent, const wchar* name, const ExArea& area)
{
	return widget->Create(parent, name, area);
}

inline int
ExWidgetCreate(ExWidget* widget, ExWidget* parent, const wchar* name, int x, int y, int w, int h)
{
	return widget->Create(parent, name, ExArea(x, y, w, h));
}

inline ExWidget*
ExWidgetCreate(ExWidget* parent, const wchar* name, int x, int y, int w, int h)
{
	return ExWidgetCreate(parent, name, ExArea(x, y, w, h));
}

inline ExWidget*
ExWidgetPointOwner(ExWidget* widget, const ExPoint& pt)
{
	return widget->GetPointOwner(pt);
}

inline ExWidget*
ExWidgetSelectable(ExWidget* widget, const ExPoint& pt)
{
	return widget->GetSelectable(pt);
}

inline ExWidget*
ExWidgetChildBack(ExWidget* widget)
{
	return widget->ChildBack();
}

inline ExWidget*
ExWidgetChildFront(ExWidget* widget)
{
	return widget->ChildFront();
}

inline ExWidget*
ExWidgetBroBehind(ExWidget* widget)
{
	return widget->BroBehind();//bro_prev;
}

inline ExWidget*
ExWidgetBroInFront(ExWidget* widget)
{
	return widget->BroInFront();//bro_next;
}

inline int
ExReparentToBack(ExWidget* widget, ExWidget* parent)
{
	return widget->ReparentToBack(parent); // TBD
}

inline int
ExReparentToFront(ExWidget* widget, ExWidget* parent)
{
	return widget->ReparentToFront(parent); // TBD
}

inline int
ExWidgetToBack(ExWidget* widget)
{
	assert(widget && widget->GetParent());
	return widget->ToBack();
}

inline int
ExWidgetToFront(ExWidget* widget)
{
	assert(widget && widget->GetParent());
	return widget->ToFront();
}

inline int
ExWidgetDamage(ExWidget* widget)
{
	return widget->Damage();
}

inline ExWidget*
ExGiveFocus(ExWidget* widget)
{
	return widget->GiveFocus(NULL);
}

inline ExWidget* ExGetParent(ExWidget* widget) { return widget->GetParent(); }
inline ExWindow* ExGetWindow(ExWidget* widget) { return widget->GetWindow(); }
inline const wchar* ExWidgetName(ExWidget* widget) { return widget ? widget->GetName() ? widget->GetName() : L"(null)" : L"(-_-;)"; }
inline void ExWidgetSetName(ExWidget* widget, const wchar* text) { return widget->SetName(text); }
inline void ExWidgetSetSelect(ExWidget* widget, const ExRect& rect) { widget->SetSelect(rect); }
inline void ExWidgetSetArea(ExWidget* widget, const ExArea& area) { widget->SetArea(area); }
inline void ExWidgetSetSize(ExWidget* widget, const ExSize& size) { widget->SetSize(size); }
inline void ExWidgetSetPos(ExWidget* widget, const ExPoint& pos) { widget->SetPos(pos); }
inline void ExWidgetSetSelect(ExWidget* widget, int l, int t, int r, int b) { widget->SetSelect(ExRect(l, t, r, b)); }
inline void ExWidgetSetArea(ExWidget* widget, int x, int y, int w, int h) { widget->SetArea(ExArea(x, y, w, h)); }
inline void ExWidgetSetSize(ExWidget* widget, int w, int h) { widget->SetSize(ExSize(w, h)); }
inline void ExWidgetSetPos(ExWidget* widget, int x, int y) { widget->SetPos(ExPoint(x, y)); }

//
// ExWindow APIs - deprecated
//

inline int
ExInvokeMsgFilter(ExWindow* window, MSG& msg, LRESULT& lResult)
{
	return window->InvokeMsgFilter(msg, lResult);
}

inline void
ExRemoveMsgFilter(ExWindow* window, ExMsgCallback& msg_cb)
{
	window->RemoveMsgFilter(msg_cb);
}

inline void
ExAddMsgFilter(ExWindow* window, ExMsgCallback& msg_cb, int pos = -1)
{
	window->AddMsgFilter(msg_cb, pos);
}

inline int
ExInvokeMsgHandler(ExWindow* window, MSG& msg, LRESULT& lResult)
{
	return window->InvokeMsgHandler(msg, lResult);
}

inline void
ExRemoveMsgHandler(ExWindow* window, ExMsgCallback& msg_cb)
{
	window->RemoveMsgHandler(msg_cb);
}

inline void
ExAddMsgHandler(ExWindow* window, ExMsgCallback& msg_cb, int pos = -1)
{
	window->AddMsgHandler(msg_cb, pos);
}

inline int
ExWindowCreate(ExWindow* window, LPCTSTR lpWindowName, DWORD dwExStyle, DWORD dwStyle, const ExArea& area)
{
	return window->Create(lpWindowName, dwExStyle, dwStyle, area);
}

inline int
ExWindowCreate(ExWindow* window, LPCTSTR lpWindowName, DWORD dwExStyle, DWORD dwStyle, int x, int y, int w, int h)
{
	return window->Create(lpWindowName, dwExStyle, dwStyle, ExArea(x, y, w, h));
}

inline ExWindow*
ExWindowCreate(LPCTSTR lpWindowName, DWORD dwExStyle, DWORD dwStyle, int x, int y, int w, int h)
{
	return ExWindowCreate(lpWindowName, dwExStyle, dwStyle, ExArea(x, y, w, h));
}

inline HWND
ExGetHwnd(ExWindow* window)
{
	return window->GetHwnd();
}

#endif//__exapi_h__
