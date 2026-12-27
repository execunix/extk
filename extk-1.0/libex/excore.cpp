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
#include <excore.h>
#include "excallback_p.h"
#include "excore_p.h"

/////////////////////////////////////////////////////////////////////////////
// core class

int          ExCore::halt = 0;
long         ExCore::flags = 0;
ExImage      ExCore::surface = { 0, };
ExImage      ExCore::backbuf = { 0, };
ExDisplay    ExCore::display;
ExScreen     ExCore::screen;
ExWindow     ExCore::root;
ExWidget*    ExCore::wgt_capture = NULL;
ExWidget*    ExCore::wgt_entered = NULL;
ExWidget*    ExCore::wgt_pressed = NULL;
ExWidget*    ExCore::wgt_focused = NULL;
ExEvent      ExCore::final_input = { 0, };
ExTimer      ExCore::but_timer;
ExTimer      ExCore::key_timer;
long         ExCore::key_state = 0;
HDC          ExCore::hdc = NULL;
ExImage*     ExCore::gc = NULL;
cairo_t*     ExCore::cr = NULL;

static int sm_width  = 800;
static int sm_height = 480;
//static ExCore ex_core;

ExCore::ExCore()
{
	// 인스턴스가 없으므로 안들어옴
	dprintf(L"%s()\n", __funcw__);
}

void
ExCore::Fini()
{
	key_timer.Stop();
	but_timer.Stop();
}

void
ExCore::Init()
{
	#if 1
	sm_width  = GetSystemMetrics(SM_CXSCREEN);
	sm_height = GetSystemMetrics(SM_CYSCREEN);
	#else
	HDC hdc = GetDC(GetDesktopWindow());
	if (hdc != NULL) {
		sm_width  = GetDeviceCaps(hdc, HORZRES);
		sm_height = GetDeviceCaps(hdc, VERTRES);
	}
	#endif
	ExCore::display.Init();
	dprintf(L"%s() display=%p screen=%p width=%d height=%d\n",
		__funcw__, &display, &screen, sm_width, sm_height);
	InitRoot(); // TBD : ExScreen impl...
}

void
ExCore::InitRoot()
{
	InitRoot(ExRect(0, 0, sm_width, sm_height));
}

void
ExCore::InitRoot(const ExRect& disp_rc)
{
	root.name = exwcsdup(L"root");
	root.area = disp_rc;
	root.rect = disp_rc;
	root.old_ar = disp_rc;
	root.old_rc = disp_rc;
	root.extent = disp_rc;
//	root.blind_rgn.setRect(disp_rc);
	root.damage_rgn.setRect(disp_rc);
	root.opaque_rgn.setRect(disp_rc);
	root.visible_rgn.setRect(disp_rc);
	root.eflags = 0;
	root.flags  = Ex_Opaque;
	root.flags |= Ex_Realized;
	root.hwnd   = GetDesktopWindow();
	root.restore_size.w = disp_rc.width();
	root.restore_size.h = disp_rc.height();
//	root.title = exwcsdup(L"DesktopWindow");
}

void
ExCore::InitRoot(const ExRect& disp_rc, ExImage* surface, ExImage* backbuf)
{
//	int width  = disp_rc.width();
//	int height = disp_rc.height();
	if (surface && surface->bits) {
//		width  = surface->width;
//		height = surface->height;
		ExCore::surface = *surface;
	}
	if (backbuf && backbuf->bits) {
		ExCore::backbuf = *backbuf;
	//	ExImageCreate(&backbuf, width, height, Ex_IMAGE_DIRECT_8888);
	}
	InitRoot(disp_rc);
}

ExWidget*
ExCore::EnumBackToFront(ExWidget* begin, ExWidget* end, ExCallback& cb, ExCallbackInfo* cbinfo)
{
	int r;
	ExCallbackInfo ci(0);
	if (cbinfo == NULL)
		cbinfo = &ci;
	ExWidget* w = begin ? begin : &root; // arg
	ExWidget* c; // child
	do {
core_enter:
		cbinfo->reason = Ex_CbEnumEnter;
		r = cb(w, cbinfo);
		if (r == Ex_End)
			return w;
		if (r != Ex_Continue)
			goto core_leave; // leave to parent and goto next_child
		c = w->child_first;
		while (c) { // back to front iterator
			w = c;
			goto core_enter;
next_child:
			c = c != w->child_first->bro_prev ? c->bro_next : NULL;
		}
		cbinfo->reason = Ex_CbEnumLeave;
		r = cb(w, cbinfo);
		if (r == Ex_End)
			return w;
core_leave:
		if (w == end ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	return w;
}

ExWidget*
ExCore::EnumFrontToBack(ExWidget* begin, ExWidget* end, ExCallback& cb, ExCallbackInfo* cbinfo)
{
	int r;
	ExCallbackInfo ci(0);
	if (cbinfo == NULL)
		cbinfo = &ci;
	ExWidget* w = begin ? begin : &root; // arg
	ExWidget* c; // child
	do {
core_enter:
		cbinfo->reason = Ex_CbEnumEnter;
		r = cb(w, cbinfo);
		if (r == Ex_End)
			return w;
		if (r != Ex_Continue)
			goto core_leave; // leave to parent and goto next_child
		c = w->child_first ? w->child_first->bro_prev : NULL;
		while (c) { // front to back iterator
			w = c;
			goto core_enter;
next_child:
			c = c != w->child_first ? c->bro_prev : NULL;
		}
		cbinfo->reason = Ex_CbEnumLeave;
		r = cb(w, cbinfo);
		if (r == Ex_End)
			return w;
core_leave:
		if (w == end ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	return w;
}

#if 0  // deprecated
int
ExCore::RecursBackToFront(ExWidget* widget)
{
	int r = 0;
	dprintf(L"+ %s\n", widget->name ? widget->name : L"null");
	/* do enter
	set_flag();
	*/
	for (ExWidget* child = widget->child_first; child;
		child = child != widget->child_first->bro_prev ? child->bro_next : NULL) {
		if (child->GetFlags(Ex_Realized)) {
			if (RecursBackToFront(child) < 0) {
				return r;
			}
		}
	}
	/* do leave
	if (callback()) {
		r = -1;
		return r;
	}*/
	dprintf(L"- %s\n", widget->name ? widget->name : L"null");
	return r;
}

int
ExCore::RecursFrontToBack(ExWidget* widget)
{
	int r = 0;
	dprintf(L"+ %s\n", widget->name ? widget->name : L"null");
	/* do enter
	set_flag();
	*/
	for (ExWidget* child = widget->child_first ? widget->child_first->bro_prev : NULL; child;
		child = child != widget->child_first ? child->bro_prev : NULL) {
		if (child->GetFlags(Ex_Realized)) {
			if (RecursFrontToBack(child) < 0) {
				return r;
			}
		}
	}
	/* do leave
	if (callback()) {
		r = -1;
		return r;
	}*/
	dprintf(L"- %s\n", widget->name ? widget->name : L"null");
	return r;
}
#endif

int
ExCore::ClearDestroyedList()
{
	if (!ex_core_destroyed_list.empty()) {
		ExWidgetList::iterator i = ex_core_destroyed_list.begin();
		while (i != ex_core_destroyed_list.end()) {
			ExWidget* widget = *i++;
			long flags = widget->GetFlags();
			assert(widget->GetFlags(Ex_Destroyed));
			assert(!widget->parent && !widget->child_first && !widget->bro_next && !widget->bro_prev);
			ExCallbackList* cblist = widget->GetCallbackList(Ex_CbIsDestroyed);
			ExCallbackTable* cb_table = widget->cb_table;
			widget->cb_table = NULL; // detach cb_table
			if (cblist != NULL &&
				cblist->Invoke(widget) < 0)
				return -1;
			if (cb_table != NULL)
				delete cb_table;
			if (flags & Ex_FreeMemory)
				delete widget;
			//else
			//	widget->Reconstruct();
		}
		ex_core_destroyed_list.clear();
	}
	return 0;
}

int
ExCore::CheckInvalidRegion()
{
	if (!(root.render_flags & Ex_RenderRebuild))
		return 0;
	root.render_flags &= ~Ex_RenderRebuild;
	for (ExWidget* w = root.ChildBack(); w; w = w->BroInFront()) {
		if (w->GetClassFlags(Ex_DISJOINT) &&
			w->GetFlags(Ex_Realized)) {
			ExWindow* window = (ExWindow*)w;
			#if 0
			if (window->render_flags & Ex_RenderJoinRoot) {
				merged_rgn.offset(-w->area.pos);
				///
			}
			#endif
			window->CheckInvalidRegion();
			#if 0
			if (window->render_flags & Ex_RenderJoinRoot) {
				merged_rgn.offset(w->area.pos);
				///
			}
			#endif
		}
	}
	return 0;
}

int
ExCore::SetupVisibleRegion()
{
	if (!(root.render_flags & Ex_RenderRebuild))
		return 0;
	root.render_flags &= ~Ex_RenderRebuild;
	for (ExWidget* w = root.ChildFront(); w; w = w->BroBehind()) {
		if (w->GetClassFlags(Ex_DISJOINT) &&
			w->GetFlags(Ex_Realized)) {
			ExWindow* window = (ExWindow*)w;
			window->SetupVisibleRegion();
		}
	}
	return 0;
}

int
ExCore::MergeDamagedRegion()
{
	if (!(root.render_flags & Ex_RenderDamaged))
		return 0;
	root.render_flags &= ~Ex_RenderDamaged;
	for (ExWidget* w = root.ChildBack(); w; w = w->BroInFront()) {
		if (w->GetClassFlags(Ex_DISJOINT) &&
			w->GetFlags(Ex_Realized)) {
			ExWindow* window = (ExWindow*)w;
			window->MergeDamagedRegion();
		}
	}
	return 0;
}

int
ExCore::FlushPendingUpdate()
{
	if (!root.HasPendingUpdate() ||
		!root.child_first)
		return -1;
	#if 1
	int r = 0;
	for (ExWidget* w = root.ChildBack(); w; w = w->BroInFront()) {
		if (w->GetClassFlags(Ex_DISJOINT) &&
			w->GetFlags(Ex_Realized)) {
			ExWindow* window = (ExWindow*)w;
			r += window->FlushPendingUpdate();
		}
	}
	#else
	CheckInvalidRegion();
	SetupVisibleRegion();
	MergeDamagedRegion();
	if (root.merged_rgn.empty() &&
		root.realiz_rgn.empty())
		return 0;
	int r = FlushPendingUpdate();
	////
	#endif
	root.ClearPendingUpdate();
	return r;
}

ExWidget*
ExCore::GetPointOwner(const ExPoint& pt)
{
	ExWidget* c; // child
	ExWidget* w = &root; // arg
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
		if (w->IsSelectable(pt))
			return w;
core_leave:
		if (w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	return NULL;
}

ExWidget*
ExCore::GetSelectable(const ExPoint& pt)
{
	ExWidget* c; // child
	ExWidget* w = &root; // arg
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
		if (w->GetFlags(Ex_Selectable | Ex_AutoHighlight) &&
			w->IsSelectable(pt)) {
			for (ExWidget* p = w; ; p = p->parent) {
				if (p->GetFlags(Ex_Blocked))
					return NULL;
				if (p->parent == NULL)
					break;
			}
			return w;
		}
core_leave:
		if (w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	return NULL;
}

/////////////////////////////////////////////////////////////////////////////
// core context variables

ulong		ex_tick_count = 0;
ulong		ex_clip_opaque = 1;
ulong		ex_flush_serial = 0;
ulong		ex_paint_serial = 0;

ulong		ex_but_timer_default_initial = 250;
ulong		ex_but_timer_default_repeat  = 100;
ulong		ex_key_timer_default_initial = 250;
ulong		ex_key_timer_default_repeat  = 100;

ulong		ex_but_timer_instant_initial = 0;
ulong		ex_but_timer_instant_repeat  = 0;
ulong		ex_key_timer_instant_initial = 0;
ulong		ex_key_timer_instant_repeat  = 0;

ExDrawFunc	ex_drawfunc_trap;
ExCallback	ex_cbexcept_trap; // ExCallbackInfo(Ex_CbException, func, arg, msg)

/////////////////////////////////////////////////////////////////////////////
// core context functions

#if 1 // TBD
int
ExIsFluxing(ExWidget* container)
{
	return 0;
}

int
ExStartFlux(ExWidget* container)
{
	return 0;
}

int
ExEndFlux(ExWidget* container)
{
	return 0;
}

int
ExContainerHold(ExWidget* container)
{
	return 0;
}

int
ExContainerRelease(ExWidget* container)
{
	return 0;
}
#endif

int
ExLinkTimerStop(ExTimer* link, ExObject* object, ExCallbackInfo* cbinfo)
{
	assert(link != NULL);
	if (link != NULL) {
		assert(ExIsBase<ExTimer>(link));
		link->Stop();
	}
	return Ex_Continue;
}

int
ExLinkDestroy(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo)
{
	assert(link != NULL);
	if (link != NULL) {
		assert(ExIsBase<ExWidget>(link));
		link->Destroy();
	}
	return Ex_Continue;
}

int
ExLinkUnrealize(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo)
{
	assert(link != NULL);
	if (link != NULL) {
		assert(ExIsBase<ExWidget>(link));
		link->Unrealize();
	}
	return Ex_Continue;
}

int
ExLinkRealize(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo)
{
	assert(link != NULL);
	if (link != NULL) {
		assert(ExIsBase<ExWidget>(link));
		link->Realize();
	}
	return Ex_Continue;
}

int
ExLinkDamage(ExWidget* link, ExObject* object, ExCallbackInfo* cbinfo)
{
	assert(link != NULL);
	if (link != NULL) {
		assert(ExIsBase<ExWidget>(link));
		link->Damage();
	}
	return Ex_Continue;
}

/////////////////////////////////////////////////////////////////////////////
// core message functions

#if 0 // TBD
void
ExSetEvent(ExEvent* ev, HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	// TBD...
	ev->msg.hwnd = hwnd;
	ev->msg.message = message;
	ev->msg.wParam = wParam;
	ev->msg.lParam = lParam;
	ev->msg.time = GetTickCount();
	ev->msg.pt.x = 0;
	ev->msg.pt.y = 0;
}

int
ExEmitEvGWES(ExEvent* ev, UINT message, WPARAM wParam, LPARAM lParam)
{
	// TBD...
	message = ExSetEvGWES(message);
	ExApp::event.emitter = ev->emitter;
	BOOL r = PostMessage(ev->msg.hwnd, message, wParam, lParam);
	return r ? 0 : -1;
}

int
ExEmit(ExEvent* ev, ExRect* rects, void* data)
{
	// TBD...
	BOOL r = PostMessage(ev->msg.hwnd, WM_ExEvEmit, 0, (LPARAM)ev);
	return r ? 0 : -1;
}
#endif

/////////////////////////////////////////////////////////////////////////////
// ex_hdc_list : TBD

#if 0
static std::list<HDC> ex_hdc_list;

void tbd_ExPushHdc(HDC hdc)
{
	ex_hdc_list.push_back(hdc);
}

void tbd_ExPopHdc()
{
	if (!ex_hdc_list.empty())
		ex_hdc_list.pop_back();
}

HDC tbd_ExGetHdc()
{
	return ex_hdc_list.empty() ? NULL : ex_hdc_list.back();
}
#endif

class TestClass
{
public:
	int cb1(ExObject* object, ExCallbackInfo* cbinfo) { return 0; }
	virtual int cb2(ExObject* object, ExCallbackInfo* cbinfo) { return 0; }
	static int cb3(void* data, ExObject* object, ExCallbackInfo* cbinfo) { return 0; }
};

static int func(void* data, ExObject* object, ExCallbackInfo* cbinfo)
{
	object = object;
	cbinfo = cbinfo;
	return 0;
}

TestClass test_class;

ExCallback cb_list[8];

void add_callback(ExCallback& cb)
{
	static int i = 0;
	cb_list[i++] = cb;
}

void
excore_apitest()
{
	int r;

	ExCallback cb0(NULL, func);
	r = cb0(NULL, NULL);
	dprintf(L"r = %d\n", r);

	ExCallback cb3(&test_class, &TestClass::cb3);
	r = cb3(NULL, NULL);
	dprintf(L"r = %d\n", r);

	ExCallback cb2(&test_class, &TestClass::cb2);
	r = cb2(NULL, NULL);
	dprintf(L"r = %d\n", r);

	ExCallback cb1(&test_class, &TestClass::cb1);
	r = cb1(NULL, NULL);
	dprintf(L"r = %d\n", r);

	add_callback(cb0);
	add_callback(cb1);
	add_callback(cb2);
	add_callback(cb3);

	cb_list[0](NULL, NULL);
	cb_list[1](NULL, NULL);
	cb_list[2](NULL, NULL);
	cb_list[3](NULL, NULL);
}
