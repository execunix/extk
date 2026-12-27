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

#include <exapp.h>
#include "excallback_p.h"
#include "excore_p.h"

/////////////////////////////////////////////////////////////////////////////
// local ExWindow realization

/////////////////////////////////////////////////////////////////////////////
// class ExWindow realization

ExWindow::~ExWindow()
{
}

ExWindow::ExWindow()
	: ExWidget()
	, hwnd(NULL)
	, dwStyle(0)
	, dwExStyle(0)
//	, lpClassName(NULL)
//	, lpWindowName(NULL)
	, restore_size(0, 0)
//	, title(NULL)
//	, set_flags(0)
//	, win_flags(0)
	, notify_flags(0)
	, render_flags(0)
	, msg_filter_list()
	, msg_handler_list()
	, flush_func()
	, paint_func()
	, merged_rgn()
	, realiz_rgn()
	, shadow_rgn()
	, update_rgn()
	, origin_pos(0, 0)
	, translation(0, 0)
	, dflt_action(NULL)
	, event(NULL)
	, memgc(NULL)
//	, memdc(NULL)
	, memcr(NULL)
{
	SetFlags(Ex_Opaque); // test
	flush_func = ExFlushFunc(this, &ExWindow::HandleExFlush);
	paint_func = ExPaintFunc(this, &ExWindow::HandleWmPaint);
}

int
ExWindow::Unrealize()
{
	if (!GetFlags(Ex_Realized))
		return 0;
	if (hwnd != NULL)
		ShowWindow(hwnd, SW_HIDE);
	return ExWidget::Unrealize();
}

int
ExWindow::Realize()
{
	int r = ExWidget::Realize();
	if (hwnd != NULL) {
		ShowWindow(hwnd, (dwStyle & WS_CHILD) ? SW_SHOW : SW_SHOWNORMAL);
		if (dwStyle & WS_VISIBLE) {
			ExCore::FlushPendingUpdate();//UpdateWindow(hwnd);
		}
	}
	return r;
}

int
ExWindow::Destroy()
{
	if (GetFlags(Ex_Destroyed))
		return 0;
//	Ref();
	int r = ExWidget::Destroy();
//	ex_core_window_list.remove(this);
	msg_handler_list.clear();
	msg_filter_list.clear();
	if (hwnd != NULL) {
		DestroyWindow(hwnd); // WM_DESTROY
		hwnd = NULL;
	}
	DeleteMemGC();
//	Unref();
	return r;
}

int
ExWindow::Create(LPCTSTR lpWindowName, DWORD dwExStyle, DWORD dwStyle, const ExArea& area)
{
	if (!GetFlags(Ex_Destroyed))
		return -1;
//	LPCTSTR lpClassName = GetClassName();
//	LPCTSTR lpWindowName = GetName();
//	HWND hwndParent = NULL;//parent->GetHwnd();
	HWND hwndParent = parent->GetWindow()->GetHwnd(); // TBD
	HWND hwnd = CreateWindowEx(dwExStyle, GetClassName(), lpWindowName, dwStyle,
		area.x, area.y, area.w, area.h, hwndParent, NULL, ExApp::hInstance, (PVOID)this);
	assert(this->hwnd && this->hwnd == hwnd);
	if (!(this->hwnd && this->hwnd == hwnd))
		return -1;
	if (ExWidget::Create(NULL/*parent*/, lpWindowName, area))
		return -1;
//	ex_core_window_list.push_back(this);
	this->dwExStyle = dwExStyle;
	this->dwStyle = dwStyle;
	return 0;
}

void
ExWindow::AddRenderFlags(long value)
{
	if (this != NULL) {
		render_flags |= value;
		ExCore::root.render_flags |= value;
	}
}

int
ExWindow::CheckInvalidRegion()
{
	// reason: widget realize/unrealize/move/resize/reparent
	// 1. check Ex_ResetExtent
	// 2. check Ex_ResetRegion
	// 3. calc extent recursively
	// 4. mark Ex_ResetRegion
	// 5. calc each visible_rgn
	// 6. merge root damage_rgn
	if (!(render_flags & Ex_RenderRebuild))
		return 0;
	render_flags &= ~Ex_RenderRebuild;
	ExWidget* invalid_extent = NULL;
	ExWidget* invalid_region = NULL;
	ExWidget* w = this; // arg
	ExWidget* c; // child
	do {
core_enter:
		if (!w->GetFlags(Ex_Realized))
			goto core_leave; // leave to parent and goto next_child
		// find Ex_ResetExtent and recalc it
		if (invalid_extent == NULL &&
			w->GetEFlags(Ex_ResetExtent)) {
			if (w->old_ar == w->area && w->old_rc == w->rect) {
				w->SetEFlags(Ex_ResetExtent | Ex_ResetRegion, Ex_False);
			} else {
				invalid_extent = w; // do recurs
			}
		}
		if (invalid_extent) {
			merged_rgn.combine(w->visible_rgn); // merge old_rgn
			if (w->GetFlags(Ex_Opaque) || !w->opaque_rgn.empty()) {
				render_flags |= Ex_RenderRebuild | Ex_RenderDamaged; // join opaque
			}
			w->CalcExtent();
		}
		// find Ex_ResetRegion and recalc it
		if (invalid_region == NULL &&
			w->GetEFlags(Ex_ResetRegion)) {
			render_flags |= Ex_RenderRebuild;
			invalid_region = w; // do recurs
		}
		if (invalid_region) {
			if (w->extent.empty()) {
				w->SetEFlags(Ex_ResetRegion, Ex_False);
				w->SetFlags(Ex_DamageFamily | Ex_Damaged, Ex_False);
			} else if (w->GetFlags(Ex_DamageFamily)) {
				render_flags |= Ex_RenderDamaged;
			}
		}
		c = w->child_first;
		while (c) { // back to front iterator
			w = c;
			goto core_enter;
next_child:
			c = c != w->child_first->bro_prev ? c->bro_next : NULL;
		}
		if (invalid_extent == w)
			invalid_extent = NULL;
		if (invalid_region == w)
			invalid_region = NULL;
core_leave:
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	// TBD use origin
	if (render_flags & Ex_RenderJoinRoot) {
		ExCore::root.merged_rgn.offset(-area.pos);
		ExCore::root.merged_rgn.combine(merged_rgn);
		ExCore::root.merged_rgn.offset(area.pos);
		long carry = render_flags & (Ex_RenderRebuild | Ex_RenderDamaged);
		ExCore::root.render_flags |= carry;
	}
	return 0;
}

int
ExWindow::SetupVisibleRegion()
{
	if (!(render_flags & Ex_RenderRebuild))
		return 0;
	render_flags &= ~Ex_RenderRebuild;
	// calc each visible_rgn
	ExWidget* w = this; // arg
	ExWidget* c; // child
	// TBD use origin
	if (render_flags & Ex_RenderJoinRoot) {
		shadow_rgn.copy(ExCore::root.shadow_rgn);
		shadow_rgn.offset(-area.pos);
	} else {
		shadow_rgn.setEmpty();
	}
	do {
core_enter:
		if (!w->GetFlags(Ex_Realized))
			goto core_leave; // leave to parent and goto next_child
		c = w->child_first ? w->child_first->bro_prev : NULL;
		while (c) { // front to back iterator
			w = c;
			goto core_enter;
next_child:
			c = c != w->child_first ? c->bro_prev : NULL;
		}
		w->CalcOpaque(shadow_rgn);
core_leave:
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	// TBD use origin
	if (render_flags & Ex_RenderJoinRoot) {
		ExCore::root.shadow_rgn.copy(shadow_rgn);
		ExCore::root.shadow_rgn.offset(area.pos);
	}
	return 0;
}

int
ExWindow::MergeDamagedRegion()
{
	// Ex_DamageFamily : combine visible_rgn
	// Ex_Damaged : combine visible_rgn & damage_rgn
	if (!(render_flags & Ex_RenderDamaged))
		return 0;
	render_flags &= ~Ex_RenderDamaged;
	ExWidget* damage_family = NULL;
	ExWidget* realizing = NULL;
	ExWidget* w = this; // arg
	ExWidget* c; // child
	realiz_rgn.setEmpty();
	do {
core_enter:
		if (!w->GetFlags(Ex_Realized))
			goto core_leave; // leave to parent and goto next_child
		if (w->GetFlags(Ex_Realizing)) {
			realiz_rgn.combine(w->visible_rgn);
			if (realizing == NULL)
				realizing = w;
		}
		if (w->GetFlags(Ex_DamageFamily) &&
			damage_family == NULL) {
			damage_family = w;
		}
		if (w->visible_rgn.empty()) {
			w->SetFlags(Ex_DamageFamily | Ex_Damaged, Ex_False);
			w->damage_rgn.setEmpty();
		} else if (damage_family) { // is family mode ?
			w->SetFlags(Ex_DamageFamily | Ex_Damaged, Ex_True);
			w->damage_rgn.setEmpty();
			if (realizing == NULL)
				merged_rgn.combine(w->visible_rgn);
		} else if (w->GetFlags(Ex_Damaged)) {
			if (!realiz_rgn.empty())
				w->damage_rgn.combine(realiz_rgn);
			w->damage_rgn.intersect(w->visible_rgn);
			merged_rgn.combine(w->damage_rgn);
		} else if (realizing == NULL && !realiz_rgn.empty()) {
			w->SetFlags(Ex_Damaged);
			w->damage_rgn.copy(realiz_rgn);
			w->damage_rgn.intersect(w->visible_rgn);
			merged_rgn.combine(w->damage_rgn);
		}
		c = w->child_first;
		while (c) { // back to front iterator
			w = c;
			goto core_enter;
next_child:
			c = c != w->child_first->bro_prev ? c->bro_next : NULL;
		}
		if (damage_family == w)
			damage_family = NULL;
		if (realizing == w)
			realizing = NULL;
core_leave:
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	// TBD use origin
	if (render_flags & Ex_RenderJoinRoot) {
		ExCore::root.merged_rgn.offset(-area.pos);
		ExCore::root.merged_rgn.combine(merged_rgn);
		ExCore::root.merged_rgn.offset(area.pos);
		ExCore::root.realiz_rgn.offset(-area.pos);
		ExCore::root.realiz_rgn.combine(realiz_rgn);
		ExCore::root.realiz_rgn.offset(area.pos);
	}
	return 0;
}

int
ExWindow::FlushPendingUpdate()
{
	int r = 0;
	if (!GetFlags(Ex_Realized) ||
		extent.empty()) {
		goto cleanup;
	}
	CheckInvalidRegion();
	SetupVisibleRegion();
	MergeDamagedRegion();
	merged_rgn.combine(update_rgn); // TBD
	update_rgn.setEmpty();
	if (merged_rgn.empty() &&
		realiz_rgn.empty()) {
		goto cleanup;
	}
	r++;
	ex_flush_serial++;
	flush_func(&merged_rgn);
cleanup:
	ClearPendingUpdate(); // TBD
	return r;
}

int
ExWindow::PaintPendingUpdate()
{
	int r = 0;
	if (!GetFlags(Ex_Realized) ||
		extent.empty()) {
		goto cleanup;
	}
	CheckInvalidRegion();
	SetupVisibleRegion();
	MergeDamagedRegion();
	update_rgn.combine(merged_rgn); // TBD
	if (update_rgn.empty() &&
		realiz_rgn.empty()) {
		goto cleanup;
	}
	r++;
cleanup:
	ex_paint_serial++;
	paint_func(&update_rgn);
	update_rgn.setEmpty();
	ClearPendingUpdate(); // TBD
	return r;
}

int
ExWindow::RenderUpdateRegion(ExRegion* update_rgn)
{
	// reason: WM_PAINT or flush
	// 1. check Ex_DamageFamily
	// 2. mark Ex_Damage
	// 3. calc draw_rgn = clip & visible_rgn
	// 4. calc damage_rgn = draw_rgn & visible_rgn
	// 5. do rendering recursively
	// 6. blit draw_rgn to window
	// remark: Ex_Realizing 포함된 경우 update_rgn->empty() 가능함
	int r = 0;
	ExWidget* w = this; // arg
	ExWidget* c; // child
	do {
core_enter:
		if (!w->GetFlags(Ex_Realized) ||
			w->extent.empty())
			goto core_leave; // leave to parent and goto next_child
		if (w->GetFlags(Ex_Realizing))
			update_rgn->combine(w->visible_rgn);
		if (w->drawfunc && !w->visible_rgn.empty()) {
			if (w->GetFlags(Ex_DamageFamily)) {
				w->damage_rgn.copy(w->visible_rgn);
			} else {
				w->damage_rgn.copy(w->visible_rgn);
				w->damage_rgn.intersect(*update_rgn);
			}
			if (!w->damage_rgn.empty()) {
				w->drawfunc(w, &w->damage_rgn);
				#ifdef Ex_DEBUG
				if (ex_drawfunc_trap)
					ex_drawfunc_trap(w, &w->damage_rgn);
				#endif
				r++;
			}
		}
		c = w->child_first;
		while (c) { // back to front iterator
			w = c;
			goto core_enter;
next_child:
			c = c != w->child_first->bro_prev ? c->bro_next : NULL;
		}
		w->SetFlags(Ex_Realizing | Ex_DamageFamily | Ex_Damaged, Ex_False);
		w->damage_rgn.setEmpty();
core_leave:
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	render_flags &= ~Ex_RenderRealizing;
	return r;
}

int
ExWindow::RenderDirectExpose(ExWidget* begin, ExRegion* expose_rgn)
{
	if (!begin->GetFlags(Ex_Realized))
		return -1;
	if (begin->visible_rgn.empty())
		return 0;
	int r = 0;
	ExRegion damage_rgn;
	ExWidget* w = begin; // arg
	ExWidget* c; // child
	expose_rgn->copy(w->visible_rgn);
	do {
core_enter:
		if (!w->GetFlags(Ex_Realized) ||
			w->GetFlags(Ex_Realizing) ||
			w->extent.empty())
			goto core_leave; // leave to parent and goto next_child
		if (w->drawfunc && !w->visible_rgn.empty()) {
			damage_rgn.copy(w->visible_rgn);
			damage_rgn.intersect(*expose_rgn);
			if (!damage_rgn.empty()) {
				w->drawfunc(w, &damage_rgn);
				#ifdef Ex_DEBUG
				if (ex_drawfunc_trap)
					ex_drawfunc_trap(w, &damage_rgn);
				#endif
				r++;
			}
		}
		c = w->child_first;
		while (c) { // back to front iterator
			w = c;
			goto core_enter;
next_child:
			c = c != w->child_first->bro_prev ? c->bro_next : NULL;
		}
core_leave:
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	return r;
}

int
ExWindow::AttachWindow(HWND hwnd)
{
//	SetWindowLong(hwnd, GWL_USERDATA, (LONG)this); // attach window handle
	ex_core_window_map[hwnd] = this;
	this->hwnd = hwnd;
	return 0;
}

int
ExWindow::DetachWindow(HWND hwnd)
{
//	SetWindowLong(hwnd, GWL_USERDATA, (LONG)NULL); // detach window handle
	ex_core_window_map.erase(hwnd);
	this->hwnd = NULL;
	return 0;
}

void
ExWindow::HandleExFlush(ExRegion* update_rgn)
{
//	ExWindow* window = this;
//	HWND hwnd = window->GetHwnd();
	assert(hwnd != NULL);
	if (hwnd == NULL)
		return;

	ExCore::gc = memgc;
	ExCore::cr = memcr;
	RenderUpdateRegion(update_rgn); // clear pending flush event

	HDC hdc = GetDC(hwnd);
	HRGN hrgn = ExRegionToGdi(hdc, update_rgn);
	ExRect clip(update_rgn->extent);

	BITMAPINFO bmi;
	memset(&bmi, 0, sizeof(BITMAPINFO));
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = memgc->width;
	bmi.bmiHeader.biHeight = -memgc->height;
	bmi.bmiHeader.biPlanes = 1;/*planes=1*/
	bmi.bmiHeader.biBitCount = memgc->bpp;/*16,24,32*/
	bmi.bmiHeader.biCompression = BI_RGB;/*BI_RGB,BI_ALPHABITFIELDS*/
	bmi.bmiHeader.biSizeImage = 0; // This may be set to zero for BI_RGB bitmaps
	SetDIBitsToDevice(hdc, 0, 0, memgc->width, memgc->height,
		0, 0, 0, memgc->height, memgc->bits, &bmi, DIB_RGB_COLORS);
//	BitBlt(hdc, clip.ul.x, clip.ul.y, clip.width(), clip.height(),
//		*memdc, clip.ul.x, clip.ul.y, SRCCOPY);

	SelectClipRgn(hdc, NULL);
	DeleteObject(hrgn);
	ReleaseDC(hwnd, hdc);
	ValidateRect(hwnd, clip);
}

void
ExWindow::HandleWmPaint(ExRegion* update_rgn)
{
//	ExWindow* window = this;
//	HWND hwnd = window->GetHwnd();
	assert(hwnd != NULL);
	if (hwnd == NULL)
		return;

	ExCore::gc = memgc;
	ExCore::cr = memcr;
	RenderUpdateRegion(update_rgn); // clear pending flush event

	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(hwnd, &ps);
	HRGN hrgn = ExRegionToGdi(hdc, update_rgn);
	ExRect clip(update_rgn->extent);
//	ExRect clip(ps.rcPaint);
	#if 0
	ExRect clip(ps.rcPaint);
	// Area 하고 Rect 하고 구별 좀 하지... 빌어머글 게이츠...
	// rcPaint : Specifies a RECT structure that specifies the upper left and lower right corners
	//           of the rectangle in which the painting is requested.
	dprintf(0x40000000, L"[0x%p] WM_PAINT hdc=0x%p x=%d y=%d w=%d h=%d\n",
		hwnd, hdc, clip.ul.x, clip.ul.y, clip.width(), clip.height());
	#endif

	BITMAPINFO bmi;
	memset(&bmi, 0, sizeof(BITMAPINFO));
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = memgc->width;
	bmi.bmiHeader.biHeight = -memgc->height;
	bmi.bmiHeader.biPlanes = 1;/*planes=1*/
	bmi.bmiHeader.biBitCount = memgc->bpp;/*16,24,32*/
	bmi.bmiHeader.biCompression = BI_RGB;/*BI_RGB,BI_ALPHABITFIELDS*/
	bmi.bmiHeader.biSizeImage = 0; // This may be set to zero for BI_RGB bitmaps
	SetDIBitsToDevice(hdc, 0, 0, memgc->width, memgc->height,
		0, 0, 0, memgc->height, memgc->bits, &bmi, DIB_RGB_COLORS);
//	BitBlt(hdc, clip.ul.x, clip.ul.y, clip.width(), clip.height(),
//		*memdc, clip.ul.x, clip.ul.y, SRCCOPY);

	SelectClipRgn(hdc, NULL);
	DeleteObject(hrgn);
	EndPaint(hwnd, &ps);
}

#if 0
#define ID_TIMER_REPEAT_KEY 67152036
#define ID_TIMER_REPEAT_BUT 89932247

void
ExWindow::HandleWmTimer(UINT wTimerID)
{
	ExCallbackList* cblist;
	if (wTimerID == ID_TIMER_REPEAT_KEY) {
		#if 0 // TBD: 키 콜백, 포커스 관리 등등...
		if (ExCore::wgt_focused && ExCore::key_state && ++ExCore::KeyRepeatCnt() > 1) {
			WPARAM wParam = ExCore::key_state;
			LPARAM lParam = ExCore::KeyRepeatCnt()&0xFFFF; // Specifies the repeat count.
		//	lParam |= ((MapVirtualKey(ExCore::key_state,0)&0xFF)<<16); // Specifies the scan code.
			lParam |= (1<<30); // Specifies the previous key state.
		//	lParam |= (1<<31); // Specifies the transition state.
		//	PostMessage(hwnd, WM_KEYDOWN, wParam, lParam);
			if ((cblist = ExCore::wgt_focused->GetCallbackList(Ex_CbRepeat))) {
				ExCallbackInfo cbinfo(Ex_EvKeyPress, ExCore::KeyRepeatCnt(), event);
				if (cblist->Invoke(ExCore::wgt_focused, cbinfo) < 0)
					return;
			}
		}
		#endif
	} else
	if (wTimerID == ID_TIMER_REPEAT_BUT) {
		if (ExCore::wgt_pressed &&
			ExCore::wgt_pressed == ExCore::wgt_entered && ++ExCore::ButRepeatCnt() > 0) {
			if ((cblist = ExCore::wgt_pressed->GetCallbackList(Ex_CbRepeat))) {
				ExCallbackInfo cbinfo(Ex_CbRepeat, ExCore::ButRepeatCnt(), event);
				if (cblist->Invoke(ExCore::wgt_pressed, cbinfo) < 0)
					return;
			}
		}
	}
}
#endif

int
ExWindow::HandleRepeatBut(ExTimer* timer, ExCallbackInfo* cbinfo)
{
	ExCallbackList* cblist;
	if (ExCore::wgt_pressed &&
		ExCore::wgt_pressed == ExCore::wgt_entered && ++ExCore::ButRepeatCnt() > 0) {
		if ((cblist = ExCore::wgt_pressed->GetCallbackList(Ex_CbRepeat))) {
			ExCallbackInfo cbinfo(Ex_CbRepeat, ExCore::ButRepeatCnt(), event);
			return cblist->Invoke(ExCore::wgt_pressed, cbinfo);
		}
	}
	return Ex_Continue;
}

int
ExWindow::HandleRepeatKey(ExTimer* timer, ExCallbackInfo* cbinfo)
{
	// TBD
	return Ex_Continue;
}

int
ExWindow::InvokeWindowProc(MSG& msg, LRESULT& lResult)
{
	UINT& message = msg.message;
	WPARAM& wParam = msg.wParam;
	LPARAM& lParam = msg.lParam;
	ExCallbackList* cblist;

	if (message == WM_MOUSEMOVE) {
		UINT fwKeys = (UINT)wParam;
		LONG xPos = LOWORD(lParam);
		LONG yPos = HIWORD(lParam);
		dprintf(0x40000000, L"[0x%p] WM_MOUSEMOVE     fwKeys=0x%p xPos=%d yPos=%d\n", hwnd, fwKeys, xPos, yPos);
		if (ExCore::wgt_capture != NULL) {
			if (ExCore::wgt_capture == ExCore::wgt_entered &&
				ExCore::wgt_capture == ExCore::wgt_pressed &&
				ExCore::wgt_capture->GetFlags(Ex_Realized)) {
				if ((cblist = ExCore::wgt_capture->GetCallbackList(Ex_CbTrigger))) {
					ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvPtrMove, event);
					return cblist->Invoke(ExCore::wgt_capture, cbinfo);
				}
				return Ex_Continue;
			}
			ExCore::wgt_capture = NULL;
		}
		ExWidget* wgttmp = NULL;
		ExWidget* widget = GetSelectable(ExPoint(xPos, yPos));
		if (ExCore::wgt_entered != widget) {
			wgttmp = ExCore::wgt_entered;
			ExCore::wgt_entered = widget;
			if (wgttmp != NULL) {
				wgttmp->SetEFlags(Ex_PtrEntered, Ex_False);
				if ((cblist = wgttmp->GetCallbackList(Ex_CbTrigger))) {
					ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvPtrLeave, event);
					if (cblist->Invoke(wgttmp, cbinfo) < 0)
						return -1;
				}
				if (wgttmp->GetFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight)
					wgttmp->Damage();
			}
			if (widget != NULL &&
				widget == ExCore::wgt_entered) {
				widget->SetEFlags(Ex_PtrEntered, Ex_True);
				if ((cblist = widget->GetCallbackList(Ex_CbTrigger))) {
					ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvPtrEnter, event);
					if (cblist->Invoke(widget, cbinfo) < 0)
						return -1;
				}
				if (widget->GetFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight)
					widget->Damage();
			} else {
				widget = NULL; // cancel event
			}
		//	ExCore::ButRepeatCnt() = 0; // TBD
		}
		if (widget != NULL) {
			if ((cblist = widget->GetCallbackList(Ex_CbTrigger))) {
				ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvPtrMove, event);
				if (cblist->Invoke(widget, cbinfo) < 0)
					return -1;
			}
		}
		// An application should return zero if it processes this message.
		//lResult = 0;
		return Ex_Continue;
	}
	if (message == WM_LBUTTONDOWN) {
		UINT fwKeys = (UINT)wParam;
		LONG xPos = LOWORD(lParam);
		LONG yPos = HIWORD(lParam);
		dprintf(0x40000000, L"[0x%p] WM_LBUTTONDOWN   fwKeys=0x%p xPos=%d yPos=%d\n", hwnd, fwKeys, xPos, yPos);
		ExWidget* wgttmp = NULL;
		ExWidget* widget = GetSelectable(ExPoint(xPos, yPos));
		ExCore::display.button_x[0] = ExCore::display.button_x[1];
		ExCore::display.button_x[1] = xPos;
		ExCore::display.button_y[0] = ExCore::display.button_y[1];
		ExCore::display.button_y[1] = yPos;
		ExCore::display.button_click_time[0] = ExCore::display.button_click_time[1];
		ExCore::display.button_click_time[1] = ex_tick_count;
		ExCore::display.button_widget[0] = ExCore::display.button_widget[1];
		ExCore::display.button_widget[1] = widget;
		ExCore::display.button_window[0] = ExCore::display.button_window[1];
		ExCore::display.button_window[1] = this;
		if (widget && widget ==
			ExCore::display.button_widget[0] &&
			ExCore::display.double_click_time >
			ExCore::display.button_click_time[1] -
			ExCore::display.button_click_time[0] &&
			ExCore::display.double_click_distance >
			ABS(ExCore::display.button_x[1] - ExCore::display.button_x[0]) +
			ABS(ExCore::display.button_y[1] - ExCore::display.button_y[0])) {
			// TBD: proc double_click_event callback
			ExCore::display.double_click_count++;
			msg.message = WM_LBUTTONDBLCLK;
		} else {
			ExCore::display.double_click_count = 0;
			if (widget && widget !=
				ExCore::display.button_widget[0] &&
				ExCore::display.button_react_delay >
				ExCore::display.button_click_time[1] -
				ExCore::display.button_click_time[0]) {
				return Ex_Continue;
			}
		}
		if (widget && widget != ExCore::wgt_focused &&
			widget->GetFlags(Ex_GetsFocus)) {
			widget->GiveFocus(event);
		}
		if (ExCore::wgt_entered != widget) {
			wgttmp = ExCore::wgt_entered;
			ExCore::wgt_entered = widget;
			if (wgttmp != NULL) {
				wgttmp->SetEFlags(Ex_PtrEntered, Ex_False);
				if ((cblist = wgttmp->GetCallbackList(Ex_CbTrigger))) {
					ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvPtrLeave, event);
					if (cblist->Invoke(wgttmp, cbinfo) < 0)
						return -1;
				}
				if (wgttmp->GetFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight)
					wgttmp->Damage();
			}
			if (widget != NULL &&
				widget == ExCore::wgt_entered) {
				widget->SetEFlags(Ex_PtrEntered, Ex_True);
				if ((cblist = widget->GetCallbackList(Ex_CbTrigger))) {
					ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvPtrEnter, event);
					if (cblist->Invoke(widget, cbinfo) < 0)
						return -1;
				}
				if (widget->GetFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight)
					widget->Damage();
			} else {
				widget = NULL; // cancel event
			}
		}
		ExCore::wgt_pressed = widget;
		if (widget != NULL) {
			ex_but_timer_instant_initial = ex_but_timer_default_initial;
			ex_but_timer_instant_repeat  = ex_but_timer_default_repeat;
			widget->SetEFlags(Ex_ButPressed, Ex_True);
			if ((cblist = widget->GetCallbackList(Ex_CbTrigger))) {
				ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvButPress, event);
				if (cblist->Invoke(widget, cbinfo) < 0)
					return -1;
			}
			if (widget->GetFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight)
				widget->Damage();
			if (widget == ExCore::wgt_pressed) {
			//	SetTimer(hwnd, ID_TIMER_REPEAT_BUT, 99, NULL);
				ExCore::but_timer.timer_cb = ExCallback(this, &ExWindow::HandleRepeatBut); // 왜 안될까?
			//	ExCore::but_timer.timer_cb = ExCallback((ExObject*)this,
			//		(int (ExObject::*)(ExObject*, ExCallbackInfo*))&ExWindow::HandleRepeatBut);
				ExCore::but_timer.Start(ex_but_timer_instant_initial, ex_but_timer_instant_repeat);
				ExCore::ButRepeatCnt() = 0;//-2;
			}
		}
		// An application should return zero if it processes this message.
		//lResult = 0;
		return Ex_Continue;
	}
	#if 0
	if (message == WM_LBUTTONDBLCLK) {
		UINT fwKeys = (UINT)wParam;
		LONG xPos = LOWORD(lParam);
		LONG yPos = HIWORD(lParam);
		dprintf(0x40000000, L"[0x%p] WM_LBUTTONDBLCLK fwKeys=0x%p xPos=%d yPos=%d\n", hwnd, fwKeys, xPos, yPos);
		/*	Only windows that have the CS_DBLCLKS style can receive WM_LBUTTONDBLCLK
			messages, which the OS generates when the user presses, releases, and
			again presses the left mouse button within the time limit for double-clicks
			for the system. Double-clicking the left mouse button actually generates
			the following series of four messages:
				1. WM_LBUTTONDOWN
				2. WM_LBUTTONUP
				3. WM_LBUTTONDBLCLK
				4. WM_LBUTTONUP
		*/
		return Ex_Continue;
	}
	#endif
	if (message == WM_LBUTTONUP) {
		UINT fwKeys = (UINT)wParam;
		LONG xPos = LOWORD(lParam);
		LONG yPos = HIWORD(lParam);
		dprintf(0x40000000, L"[0x%p] WM_LBUTTONUP     fwKeys=0x%p xPos=%d yPos=%d\n", hwnd, fwKeys, xPos, yPos);
		ExWidget* wgttmp = ExCore::wgt_pressed;
		ExCore::but_timer.Stop();
		if (wgttmp != NULL) {
			wgttmp->SetEFlags(Ex_ButPressed, Ex_False);
			if ((cblist = wgttmp->GetCallbackList(Ex_CbTrigger))) {
				ExCallbackInfo cbinfo(Ex_CbTrigger, Ex_EvButRelease, event);
				if (cblist->Invoke(wgttmp, cbinfo) < 0)
					return -1;
			}
			if (wgttmp->GetFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight)
				wgttmp->Damage();
			if (wgttmp != ExCore::wgt_pressed)
				wgttmp = NULL; // cancel event
			else
				ExCore::wgt_pressed = NULL;
		}
		if (wgttmp != NULL &&
			wgttmp == GetSelectable(ExPoint(xPos, yPos))) {
			if (ExCore::ButRepeatCnt() < 0)
				ExCore::ButRepeatCnt() = 0;
			if ((cblist = wgttmp->GetCallbackList(Ex_CbActivate))) {
				ExCallbackInfo cbinfo(Ex_CbActivate, ExCore::ButRepeatCnt(), event);
				if (cblist->Invoke(wgttmp, cbinfo) < 0)
					return -1;
			}
		//	if (ExCore::ButRepeatCnt() == 0)
		//		ExCore::display.button_click_time[1] = GetTickCount();//ex_tick_count;
		}
		// An application should return zero if it processes this message.
		//lResult = 0;
		return Ex_Continue;
	}
	if (message == WM_ACTIVATE) {
		WORD fActive = LOWORD(wParam);
		BOOL fMinimized = (BOOL)HIWORD(wParam);
		HWND hwndPrevious = (HWND)lParam;
		dprintf(0x40000000, L"[0x%p] WM_ACTIVATE fActive=%d fMinimized=%d hwndPrevious=0x%p\n",
			hwnd, fActive, fMinimized, hwndPrevious);
#if 0
		// TBD: set widget flags
		if (fMinimized)
			ExWidget::Unrealize();
		else
			ExWidget::Realize();
#endif
		// An application should return zero if it processes this message.
		//lResult = 0;
		return Ex_Continue;
	}
	lResult = DefWindowProc(hwnd, message, wParam, lParam);
	return Ex_Continue;//Ex_Consume;
}

LRESULT CALLBACK
ExWindow::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	MSG msg;
	LRESULT lResult = 0;
	ExWindow* window = NULL;
#if 0
	MSG& m = ExApp::event.msg;
	dprintf(L"hwnd=%p,%p msg=%p,%p wp=%p,%p lp=%p,%p\n",
		m.hwnd, hwnd, m.message, message, m.wParam, wParam, m.lParam, lParam);
#endif
	//ExEnter(); // TBD
	if (message == WM_CREATE) {
		dprintf(0x40000000, L"[0x%p] WM_CREATE\n", hwnd);
		window = (ExWindow*)((LPCREATESTRUCT)lParam)->lpCreateParams;
		assert(window && !window->hwnd);
		window->AttachWindow(hwnd);
		// If an application processes this message, it should return 0 to continue creation of the window.
		// If the application returns -1, the window is destroyed and the CreateWindowEx or CreateWindow function returns a NULL handle.
		//lResult = 0;
		goto leave;
	} else {
	//	window = (ExWindow*)GetWindowLong(hwnd, GWL_USERDATA);
		window = ex_core_window_map[hwnd]; // GetWindowLong API보다 stl map이 더 빠를수도...
		assert(window && window->hwnd == hwnd);
	}
	if (!(window && window->hwnd == hwnd)) {
		lResult = DefWindowProc(hwnd, message, wParam, lParam);
		goto leave;
	}
	if (message == WM_DESTROY) {
		dprintf(0x40000000, L"[0x%p] WM_DESTROY\n", hwnd);
		if (window == ExGetMainWnd())
			PostQuitMessage(ExApp::retcode);
		window->DetachWindow(hwnd);
		// An application should return zero if it processes this message.
		//lResult = 0;
		goto leave;
	}
	#if 0
	if (message == WM_TIMER) { // timer do not filtering for speed
		//dprintf(0x40000000, L"[0x%p] WM_TIMER wParam=%d\n", hwnd, wParam);
		//window->HandleWmTimer((UINT)wParam);
		// An application should return zero if it processes this message.
		//lResult = 0;
		goto leave;
	}
	#endif
	if (message == WM_PAINT) {
		window->PaintPendingUpdate();
		// An application should return zero if it processes this message.
		//lResult = 0;
		goto leave;
	}
	if (message == WM_ERASEBKGND) {
		#if 0
		HDC hdc = (HDC)wParam;
		dprintf(0x40000000, L"[0x%p] WM_ERASEBKGND hdc=0x%p\n", hwnd, hdc);
		#endif
		// An application should return nonzero if it erases the background; otherwise, it should return zero.
		lResult = 1;
		goto leave;
	}
	#if 0 // secure FindWindow()
	if (message == WM_GETTEXTLENGTH)
		goto leave;
	if (message == WM_GETTEXT)
		goto leave;
	#endif
	if (message == WM_ExEvEmit) { // emitted msg is key,btn,...
		window->event = (ExEvent*)lParam;
		assert(hwnd == window->event->msg.hwnd);
		message = window->event->msg.message;
		wParam = window->event->msg.wParam;
		lParam = window->event->msg.lParam;
		msg = window->event->msg;
	} else {
		window->event = &ExApp::event;
		msg.hwnd = hwnd;
		msg.message = message;
		msg.wParam = wParam;
		msg.lParam = lParam;
		msg.time = window->event->msg.time;
		msg.pt = window->event->msg.pt;
	}
	if (message == WM_KEYDOWN) {
		if (ExCore::key_state == (int)wParam &&
			(lParam&0xC0000000) == 0x40000000) {
			lParam = ((lParam&0xFFFF0000)|(++ExCore::KeyRepeatCnt()&0xFFFF));
		} else {
			ExCore::KeyRepeatCnt() = 1;
			ExCore::key_state = (int)wParam;
		}
	} else
	if (message == WM_KEYUP) {
		ExCore::KeyRepeatCnt() = 0;
		ExCore::key_state = 0;
	}
	// TBD: detect dnd
	if (window->InvokeMsgFilter (msg, lResult) & Ex_Consume)
		goto leave;
	if (window->InvokeWindowProc(msg, lResult) & Ex_Consume)
		goto leave;
	if (window->InvokeMsgHandler(msg, lResult) & Ex_Consume)
		goto leave;
leave:
	//ExLeave(); // TBD
	return lResult;
}

ATOM
ExWindow::ClassInit(HINSTANCE hInstance)
{
	static ATOM wcid = 0;

	if (wcid == 0) {
		WNDCLASS wc;
	//	wc.style			= CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
		wc.style			= CS_HREDRAW | CS_VREDRAW;
		wc.lpfnWndProc		= (WNDPROC)WindowProc;
		wc.cbClsExtra		= 0;
		wc.cbWndExtra		= 0;
		wc.hInstance		= hInstance;
		wc.hIcon			= 0;//LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APPWGT));
		wc.hCursor			= 0;
		wc.hbrBackground	= 0;//(HBRUSH)GetStockObject(HOLLOW_BRUSH);
		wc.lpszMenuName		= 0;
		wc.lpszClassName	= GetClassName();
		wcid = RegisterClass(&wc);
		dprintf(L"ClassInit(%s,0x%p) wcid=0x%p\n", GetClassName(), hInstance, wcid);
	}
	return wcid;
}

//#ifdef Ex_DEBUG
void
exwindow_apitest()
{
	ExWindow wnd_test[100];
	ExWidget wgt_test[100];
	wnd_test[0].Create(L"TopWindow", 0, 0, ExArea(0, 0, 800, 480));
	wgt_test[0].Create(&wnd_test[0], L"Child1", ExArea(10, 10, 100, 10));
	wgt_test[1].Create(&wnd_test[0], L"Child2", ExArea(10, 40, 100, 20));
	wnd_test[0].Realize();
	wnd_test[0].Destroy();
	//ExWindow* top = ExWindowCreate(L"TopWindow", 0, 0, ExArea(0, 0, 800, 480));
	//ExWidget* ch1 = ExWidgetCreate(top, L"Child1", ExArea(10, 10, 100, 20));
	//ExWidget* ch2 = ExWidgetCreate(top, L"Child2", ExArea(10, 40, 100, 20));
	ExWindow* top = new ExWindow;
	ExWidget* ch1 = new ExWidget;
	ExWidget* ch2 = new ExWidget;
	top->Create(L"TopWindow", 0, 0, ExArea(0, 0, 800, 480));
	ch1->Create(top, L"Child1", ExArea(10, 10, 100, 20));
	ch2->Create(top, L"Child1", ExArea(10, 40, 100, 20));
	ExWidget* child = top->ChildBack();
	top->Destroy();
	delete ch2;
	delete ch1;
	delete top;
	//ExWindow* mains = new ExWindow[100];
	//ExWindow* main = new ExWindow;
	//delete[] mains;
	//delete main;
}
//#endif
