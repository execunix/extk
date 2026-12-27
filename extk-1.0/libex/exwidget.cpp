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
#include <exarg.h>
#include <eximage.h>
#include "excallback_p.h"
#include "excore_p.h"

#if 0 // sample
static void
s_fill(void* data, ExWidget* widget, const ExRegion* damage)
{
	#if 0
	if (widget->bitmap && *widget->bitmap) { // TBD: apply style class
		ExBmpBlt(ExCore::hdc, widget->GetRect(), widget->bitmap,
			widget->canvas.l, widget->canvas.t, widget->canvas.r, widget->canvas.b);
	} else
	#endif
	if (damage) {
		HDC hdc = ExCore::hdc;
	//	COLORREF c = widget->fillcolor;
	//	HBRUSH hbr = CreateSolidBrush(c ? c : RGB(128,128,128));
		HBRUSH hbr = CreateSolidBrush(RGB(128,128,128));
		for (int i = 0; i < damage->n_rects; i++)
			FillRect(hdc, damage->rects[i], hbr);
		DeleteObject(hbr);
	} else {
		FillRect(ExCore::hdc, widget->GetRect(), ExGdiBrush(128,128,128));
	}
}
#endif

/////////////////////////////////////////////////////////////////////////////
// class ExWidget realization

ExWidget::~ExWidget()
{
	if (cb_table) {
		delete cb_table;
		cb_table = NULL;
	}
	#if 0
	if (owngc) {
		delete owngc;
		owngc = NULL;
	}
	#endif
	if (name) {
		exfree(name);
		name = NULL;
	}
}

ExWidget::ExWidget()
	: ExObject()
	, name(NULL)
	, area(0)
	, rect(0)
	, old_ar(0)
	, old_rc(0)
	, extent(0)
	, select(0)
	, extent_valid(0)
	, border_width(0)
	, visible_rgn()
	, opaque_rgn()
	, damage_rgn()
//	, widget_rgn()
//	, blind_rgn()
	, drawfunc()
	, cb_table(NULL)
//	, filter_list(NULL)
//	, handler_list(NULL)
//	, winmap(NULL)
//	, window(NULL)
	, parent(NULL)
	, child_first(NULL)
	, bro_next(NULL)
	, bro_prev(NULL)
	, focus(NULL)
	, data(NULL)
//	, refcnt(0)
//	, evmask(0)
//	, evmode(0)
	, eflags(0)
	, flags(0)
#if 0 // TBD
	, canvas(0, 0, 0, 0)
	, anchor(0, 0, 0, 0)
	, anchor_flags(0)
	, region_field(0)
	, resize_flags(0)
	, pref_size(0, 0)
	, min_size(0, 0)
	, max_size(0, 0)
//	, spare1(0)
//	, cursor_type(0)
//	, cursor_color(0)
//	, help_topic(NULL)
#endif
	, id(0)
	, value(0)
	, shape(0)
	, state(0)
	, style(NULL)
//	, exdata(NULL)
//	, pointer(NULL)
	, userdata(NULL)
	#if 0 // ExBasic widget style & resources
	, shapeinfo(NULL)
	, pixmap(NULL)
	, bitmap(NULL)
	, owngc(NULL)
	, drawcolor(ExARGB(0x7f,0x7f,0x7f,0x7f))
	, fillcolor(0)
	, border()
	, margin()
	, clipmask(NULL)
	#endif
{
	SetFlags(Ex_Destroyed);
//	SetFlags(Ex_Opaque); // test
//	drawfunc = ExDrawFunc(NULL, &s_fill); // TBD
//	cb_table = new ExCallbackTable();
}

ExCallbackList*
ExWidget::AddCallbackType(long cbtype)
{
	ExCallbackList* cblist;
	if (cb_table == NULL)
		cb_table = new ExCallbackTable();
	assert(cb_table != NULL);
	cblist = cb_table->Insert(cbtype);
	assert(cblist != NULL);
	return cblist;
}

ExCallbackList*
ExWidget::GetCallbackList(long cbtype)
{
	return (cb_table == NULL) ? NULL :
			cb_table->Search(cbtype);
}

/*
ExWidgetExFlags::Ex_ResetExtent	- Ex_RenderRebuild
ExWidgetExFlags::Ex_ResetRegion	- Ex_RenderRebuild
ExWidgetFlags::Ex_Damaged		- Ex_RenderDamaged
ExWidgetFlags::Ex_DamageFamily	- Ex_RenderDamaged
*/

int
ExWidget::Unrealize()
{
	if (!GetFlags(Ex_Realized | Ex_Realizing))
		return 1;
	//assert(!GetFlags(Ex_Destroyed));
	if (this == &ExCore::root) { // is root ?
		ExError(L"%s - root widget.\n", __funcw__);
		return -1;
	}
	if (parent == NULL) {
		ExError(L"%s - null parent.\n", __funcw__);
		return -1;
	}
	ExCallbackList* cblist;
	ExWindow* window = GetWindow();
	ExWidget* w = this; // arg
	ExWidget* c; // child
	do {
core_enter:
		if (ExCore::wgt_capture == w)
			ExCore::wgt_capture = NULL;
		if (ExCore::wgt_entered == w)
			ExCore::wgt_entered = NULL;
		if (ExCore::wgt_pressed == w)
			ExCore::wgt_pressed = NULL;
		if (ExCore::wgt_focused == w)
			ExCore::wgt_focused = NULL;
		w->SetFlags(Ex_Realized | Ex_Realizing, Ex_False);
		c = w->child_first ? w->child_first->bro_prev : NULL;
		while (c) { // front to back iterator
			if (c->GetFlags(Ex_Realized | Ex_Realizing)) {
				w = c;
				goto core_enter;
			}
next_child:
			c = c != w->child_first ? c->bro_prev : NULL;
		}
		#if 1 // 성능상 한군데 몰아서 모으는게 낫다
		window->merged_rgn.combine(w->visible_rgn);
		#endif
		if ((cblist = w->GetCallbackList(Ex_CbUnrealized))) {
			if (cblist->Invoke(w) < 0)
				return -1;
		}
		w->SetEFlags(Ex_EFlagsMaskRO, Ex_False);
		w->visible_rgn.setEmpty();
		w->damage_rgn.setEmpty();
		w->old_rc.init0();
		w->old_ar.init0();
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	if (extent.empty())
		return 0; // no damage area
	#if 0 // TBD
	parent->SetFlags(Ex_Damaged, Ex_True);
	parent->damage_rgn.combine(extent);
	#else
//	window->merged_rgn.combine(extent);
	#endif
	// join opaque
	parent->SetEFlags(Ex_ResetRegion, Ex_True);
	window->AddRenderFlags(Ex_RenderRebuild);
	return 0;
}

int
ExWidget::Realize()
{
	if (GetFlags(Ex_Realized | Ex_Realizing))
		return 1;
	//assert(!GetFlags(Ex_Destroyed));
	if (parent == NULL) {
		ExError(L"%s - null parent.\n", __funcw__);
		return -1;
	}
	if (!parent->GetFlags(Ex_Realized | Ex_Realizing)) {
		ExError(L"%s - parent unrealized.\n", __funcw__);
		return -1;
	}
	ExCallbackList* cblist;
	ExWidget* w = this; // arg
	ExWidget* c; // child
	do {
core_enter:
		w->SetFlags(Ex_Realized | Ex_Realizing, Ex_Realizing);
		if ((cblist = w->GetCallbackList(Ex_CbRealizing))) {
			ExCallbackInfo cbinfo(Ex_CbRealizing, 0, NULL, NULL);
			if (cblist->Invoke(w, cbinfo) < 0)
				return -1;
			if (cbinfo.reason_subtype != 0)
				goto core_leave; // leave to parent and goto next_child
		}
		w->CalcExtent();
		c = w->child_first;
		while (c) { // back to front iterator
			if (!c->GetFlags(Ex_Realized | Ex_Realizing | Ex_Destroyed | Ex_DelayRealize)) {
				w = c;
				goto core_enter;
			}
next_child:
			c = c != w->child_first->bro_prev ? c->bro_next : NULL;
		}
		w->SetFlags(Ex_Realized, Ex_True);
		if ((cblist = w->GetCallbackList(Ex_CbRealized))) {
			if (cblist->Invoke(w) < 0)
				return -1;
		}
core_leave:
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	if (extent.empty())
		return 0; // no damage area
	// CalcExtent() 함수에 의해 render_flags 설정됨
	GetWindow()->AddRenderFlags(Ex_RenderRealizing);
	return 0;//Damage();
}

int
ExWidget::Destroy()
{
	if (GetFlags(Ex_Destroyed))
		return 1;
	if (this == &ExCore::root) { // is root ?
		ExError(L"%s - root widget.\n", __funcw__);
		return -1;
	}
	if (parent == NULL) {
		ExError(L"%s - null parent.\n", __funcw__);
		return -1;
	}
	if (Unrealize() < 0) {
		return -1;
	}
	ExCallbackList* cblist;
	ExWidget* w = this; // arg
	ExWidget* c; // child
	do {
core_enter:
		ex_core_destroyed_list.push_back(w);
		w->SetFlags(Ex_Destroyed, Ex_True);
		c = w->child_first ? w->child_first->bro_prev : NULL;
		while (c) { // front to back iterator
			if (!c->GetFlags(Ex_Destroyed)) {
				w = c;
				goto core_enter;
			}
next_child:
			c = c != w->child_first ? c->bro_prev : NULL;
		}
		if ((cblist = w->GetCallbackList(Ex_CbDestroyed))) {
			if (cblist->Invoke(w) < 0)
				return -1;
		}
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
//	if (parent == &ExCore::root) // is toplevel ?
//		ex_core_toplevel_list.remove(this);
//	ex_core_widget_list.remove(this);
	DetachFromParentNoLayout();
	return 0;
}

int
ExWidget::Create(ExWidget* parent, const wchar* name, const ExArea& area)
{
	if (!GetFlags(Ex_Destroyed)) { // the widget had created - TBD
		ExError(L"%s - widget created.\n", __funcw__);
		return -1;
	}
	if (parent == Ex_DefaultParent)
		parent = &ExCore::root; // TBD
	else if (parent == Ex_NoParent)
		parent = &ExCore::root; // TBD

	if (parent->GetFlags(Ex_Destroyed)) { // invalid parent
		ExError(L"%s - parent destroyed.\n", __funcw__);
		return -1;
	}
	SetFlags(Ex_Destroyed, Ex_False);
	parent->AttachChildToFront(this);
//	ex_core_widget_list.push_back(this);
//	if (parent == &ExCore::root) // is toplevel ?
//		ex_core_toplevel_list.push_back(this);
	this->SetName(name);
	this->area = area;
	return 0;
}

#if 0
int
ExWidget::Create(ExWidget* parent, const wchar* name, ExArg* args, int n_args)
{
	int n = 0;
	while (n < n_args) {
		ExArg& arg = args[n++];
		// TBD:
		switch (arg.type) {
			case 0: break;
			case 1: break;
			default: break;
		}
	}
	this->SetName(name);
	return Create(parent, name, ExArea(0));
}
#endif

int
ExWidget::Damage()
{
//	if (parent == NULL)
//		return -1;
	if (!GetFlags(Ex_Realized))
		return -1;
	SetFlags(Ex_DamageFamily, Ex_True);
	GetWindow()->AddRenderFlags(Ex_RenderDamaged);
	return 0;
}

int
ExWidget::DamageRect(const ExRect& clip)
{
	if (!GetFlags(Ex_Realized))
		return -1;
	if (GetEFlags(Ex_ResetExtent | Ex_ResetRegion) ||
		GetFlags(Ex_DamageFamily | Ex_Obscured))
		return 1;
	ExRegion clip_rgn(clip);
	clip_rgn.intersect(visible_rgn);
	exassert(!visible_rgn.empty()); // TBD : ?
	if (clip_rgn.empty())
		return 1;
#if 0 // TBD
	if (!GetEFlags(Ex_DamageMerged)) {
		SetEFlags(Ex_DamageMerged);
		damage_rgn.copy(clip_rgn);
	} else {
		damage_rgn.combine(clip_rgn);
	}
#else
	damage_rgn.combine(clip_rgn);
	SetFlags(Ex_Damaged, Ex_True);
//	SetEFlags(Ex_DamageMerged, Ex_True); // TBD : ?
#endif
	GetWindow()->AddRenderFlags(Ex_RenderDamaged);
	return 0;
}

/**
Extent Method
-------------
Invokes the Extent method of ExWidget via ExSuperClassCalcExtent().
The resulting extent is then adjusted to account for borders and margins.
The Extent method calculates the widget's opaque rectangle and determines whether
the widget's Ex_Opaque flag is set. The opaque rectangle, widget->opaque_rgn,
indicates:
	- the rectangle under which damage needn't occur if this widget is damaged
	- what should be damaged if this widget changes position or dimension
This rectangle is the area capable of obscuring any widgets beneath. Widgets
completely obscured by another widget aren't drawn.
*/
void
ExWidget::CalcExtent()
{
	ExCallbackList* cblist;
//	if (parent == NULL)
//		return;
//	if (!GetFlags(Ex_Realized | Ex_Realizing))
//		return;
	if ((cblist = GetCallbackList(Ex_CbLayout))) {
		cblist->Invoke(this, ExCallbackInfo(Ex_CbLayout, Ex_LayoutInit, NULL, &area));
	}
	if (ProcLayout() != 0) {
		#if 1
		if (GetClassFlags(Ex_DISJOINT)) {
			rect.l = 0;//area.left();
			rect.t = 0;//area.top();
			rect.r = area.w + rect.l;
			rect.b = area.h + rect.t;
		} else {
			rect.l = area.x + parent->rect.l;
			rect.t = area.y + parent->rect.t;
			rect.r = area.w + rect.l;
			rect.b = area.h + rect.t;
		}
		#else
		rect.l = area.x + parent->rect.l;
		rect.t = area.y + parent->rect.t;
		rect.r = area.w + rect.l;
		rect.b = area.h + rect.t;
		#endif
	}
	if ((cblist = GetCallbackList(Ex_CbLayout))) {
		cblist->Invoke(this, ExCallbackInfo(Ex_CbLayout, Ex_LayoutDone, NULL, &area));
	}
	extent = rect;
	if (extent.intersect(parent->extent)) {
		SetEFlags(Ex_ResetExtent | Ex_ResetRegion, Ex_ResetRegion);
		SetFlags(Ex_DamageFamily | Ex_Damaged | Ex_Obscured, Ex_DamageFamily | Ex_Damaged);
		GetWindow()->AddRenderFlags(Ex_RenderRebuild);
	} else {
		SetEFlags(Ex_ResetExtent | Ex_ResetRegion, Ex_False);
		SetFlags(Ex_DamageFamily | Ex_Damaged | Ex_Obscured, Ex_Obscured);
		// Ex_Obscured : completely outside its parent.
		visible_rgn.setEmpty();
		damage_rgn.setEmpty();
		extent.init0();
	}
	// should Ex_ResetExtent remove
}

/**
Calc Opaque Rect Method
-----------------------
Sets or clears the widget's Ex_Opaque flag based on the widget's fill color, roundness,
and current value of the Ex_RECTANGULAR flag in the widget class structure.

This method is used only by subclasses of ExWidget. It sets or clears the widget's
Ex_Opaque flag and the Ex_RECTANGULAR widget class flag.
When the Ex_Opaque flag is set for a widget, it means the widget draws over the
entire widget extent area. This allows the widget library to be smart about redrawing
the widget, because it knows that nothing beneath the widget needs to be redrawn.
This flag is essential for creating flicker-free effects. If any part of the widget is
transparent(i.e. any widget beneath can be seen), the Ex_Opaque flag must be cleared.
*/
void
ExWidget::CalcOpaque(ExRegion& shadow_rgn)
{
	dprint0(L"  %s %d,%d,%d,%d\n", name ? name : L"null",
		rect.l, rect.t, rect.r, rect.b);
//	if (parent == NULL)
//		return;
//	if (!GetFlags(Ex_Realized))
//		return;
	// should Ex_ResetRegion remove
	SetEFlags(Ex_ResetRegion, Ex_False);
	if (extent.empty())
		return;
	visible_rgn.setRect(extent);
	if (!ex_clip_opaque)
		return;
	visible_rgn.subtract(shadow_rgn);
	// if no drawfunc then it's transparent
	if (!drawfunc)
		return;
	if (GetFlags(Ex_Opaque)) {
		shadow_rgn.combine(extent);
	} else if (!opaque_rgn.empty()) {
		ExRegion clip_rgn(extent);
		opaque_rgn.offset(rect.ul);
		clip_rgn.intersect(opaque_rgn);
		opaque_rgn.offset(-rect.ul);
		shadow_rgn.combine(clip_rgn);
	}
	dprint0(L"  %s visible:%d blind:%d\n", name ? name : L"null",
		visible_rgn.n_rects, shadow_rgn.n_rects);
}

ExWidget*
ExWidget::GetPointOwner(const ExPoint& pt)
{
	ExWidget* w = this; // arg
	ExWidget* c; // child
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
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	return NULL;
}

ExWidget*
ExWidget::GetSelectable(const ExPoint& pt)
{
	ExWidget* w = this; // arg
	ExWidget* c; // child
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
				if (p == this ||
					p->parent == NULL)
					break;
			}
			return w;
		}
core_leave:
		if (w == this ||
			w->parent == NULL) // is root ?
			break;
		c = w;
		w = w->parent;
		goto next_child;
	} while (0);
	return NULL;
}

ExWindow*
ExWidget::GetWindow()
{
	for (ExWidget* p = this; p && p->parent; p = p->parent)
		if (p->GetClassFlags(Ex_DISJOINT))
			return (ExWindow*)p;
	return NULL;
}

ExWindow*
ExWidget::GetWindowClass()
{
	for (ExWidget* p = this; p && p->parent; p = p->parent)
		if (ExIsBase<ExWindow>(p))
			return (ExWindow*)p;
	return NULL;
}

ExWidget*
ExWidget::GiveFocus(ExEvent* event)
{
	ExEvent ev_tmp;
	ExWidget* widget;
	ExCallbackList* cblist;
	if (GetFlags(Ex_Blocked | Ex_Realized) != Ex_Realized)
		return NULL;
	if (this == ExCore::wgt_focused)
		return this;
	if (event == NULL) {
		event = &ev_tmp;//&ExApp::event;
		exmemset4(event, 0, sizeof(ExEvent));
	}
	if (event->processing_flags & Ex_DirectedFocus)
		return NULL;
	event->processing_flags |= Ex_DirectedFocus;
	widget = ExCore::wgt_focused;
	if (ExCore::wgt_focused != NULL) {
		ExCore::wgt_focused = NULL;
		widget->SetEFlags(Ex_GotFocused, Ex_False);
		if ((cblist = widget->GetCallbackList(Ex_CbLostFocus))) {
			if (cblist->Invoke(widget, ExCallbackInfo(Ex_CbLostFocus, 0, event)) < 0)
				return NULL;
		}
		if (widget->GetFlags(Ex_FocusRender))
			widget->Damage();
	}
	widget = this;
	if (ExCore::wgt_focused == NULL) {
		ExCore::wgt_focused = this;
		widget->SetEFlags(Ex_GotFocused, Ex_True);
		if ((cblist = widget->GetCallbackList(Ex_CbGotFocus))) {
			if (cblist->Invoke(widget, ExCallbackInfo(Ex_CbGotFocus, 0, event)) < 0)
				return NULL;
		}
		if (widget->GetFlags(Ex_FocusRender))
			widget->Damage();
	}
	return ExCore::wgt_focused;
}

void
ExWidget::SetOpaqueRegion(const ExRegion& op)
{
	if (opaque_rgn.equal(op))
		return;
	opaque_rgn.copy(op);
	GetWindow()->AddRenderFlags(Ex_RenderRebuild);
}

void
ExWidget::SetOpaque(long flag)
{
	if (GetFlags(Ex_Opaque) == (Ex_Opaque & flag))
		return;
	SetFlags(Ex_Opaque);
	GetWindow()->AddRenderFlags(Ex_RenderRebuild);
}

void
ExWidget::SetArea(const ExArea& area)
{
	if (GetFlags(Ex_Realized) &&
		GetEFlags(Ex_ResetExtent) == Ex_False) {
		SetEFlags(Ex_ResetExtent, Ex_True);
		GetWindow()->AddRenderFlags(Ex_RenderRebuild);
		old_ar = this->area;
		old_rc = this->rect;
	}
	this->area = area;
}

void
ExWidget::SetSize(const ExSize& size)
{
	if (GetFlags(Ex_Realized) &&
		GetEFlags(Ex_ResetExtent) == Ex_False) {
		SetEFlags(Ex_ResetExtent, Ex_True);
		GetWindow()->AddRenderFlags(Ex_RenderRebuild);
		old_ar = this->area;
		old_rc = this->rect;
	}
	this->area.size = size;
}

void
ExWidget::SetPos(const ExPoint& pos)
{
	if (GetFlags(Ex_Realized) &&
		GetEFlags(Ex_ResetExtent) == Ex_False) {
		SetEFlags(Ex_ResetExtent, Ex_True);
		GetWindow()->AddRenderFlags(Ex_RenderRebuild);
		old_ar = this->area;
		old_rc = this->rect;
	}
	this->area.pos = pos;
}

#if 0
void
ExWidget::SetBitmap(ExBitmap* bitmap)
{
	if (this->bitmap != bitmap) {
		this->bitmap = bitmap;
		Damage();
	}
}

void
ExWidget::SetDrawColor(COLORREF drawcolor)
{
	if (this->drawcolor != drawcolor) {
		this->drawcolor = drawcolor;
		Damage();
	}
}

void
ExWidget::SetFillColor(COLORREF fillcolor)
{
	if (this->fillcolor != fillcolor) {
		this->fillcolor = fillcolor;
		Damage();
	}
}

void
ExWidget::SetColor(COLORREF drawcolor, COLORREF fillcolor)
{
	SetDrawColor(drawcolor);
	SetFillColor(fillcolor);
}
#endif

void
ExWidget::DetachFromParentNoLayout()
{
	if (parent == NULL)
		return;
	ExCallbackList* cblist;
	if (focus && GetFlags(Ex_GetsFocus)) {
		if ((cblist = focus->GetCallbackList(Ex_CbLostFocus))) {
			if (cblist->Invoke(focus) < 0)
				return;
		}
#if 0 // TBD
		for (ExWidget* p = parent; p && p->parent; p = p->parent) {
			if (p->focus == focus) {
			//	if ((cblist = p->focus->GetCallbackList(Ex_CbLostFocus))) {
			//		if (cblist->Invoke(p->focus) < 0)
			//			return;
			//	}
				p->focus = NULL;
			}
		}
#endif
		focus = NULL;
	}
	ExWidget* next = NULL;
	if (bro_next != this) { // do we have any brothers
		bro_next->bro_prev = bro_prev;
		bro_prev->bro_next = bro_next;
		next = bro_next;
	}
	if (parent->child_first == this)
		parent->child_first = next;
	parent = bro_next = bro_prev = NULL;
//	this->Unref();
}

void
ExWidget::DetachFromParent()
{
	if (parent != NULL) {
		ExWidget* parent = this->parent;
		DetachFromParentNoLayout();
	//	parent->ProcLayout();
	}
}

void
ExWidget::DetachAllChild()
{
	while (child_first) {
		child_first->DetachFromParentNoLayout();
	}
}

int
ExWidget::AttachChildToBack(ExWidget* child)
{
	assert(this && child && this != child);
	if (!(this && child && this != child))
		return -1;
	if (child == ChildBack())
		return 1;
//	child->Ref();
	child->DetachFromParentNoLayout();
	if (child_first == NULL) {
		child->bro_next = child;
		child->bro_prev = child;
	} else {
		child->bro_next = child_first;
		child->bro_prev = child_first->bro_prev;
		child_first->bro_prev->bro_next = child;
		child_first->bro_prev = child;
	}
	child_first = child;
	child->parent = this;
//	ProcLayout();
#if 1 // TBD
	if (child->GetFlags(Ex_Realized) &&
		child->GetEFlags(Ex_ResetExtent) == Ex_False) {
		child->SetEFlags(Ex_ResetExtent, Ex_True);
		GetWindow()->AddRenderFlags(Ex_RenderRebuild);
		child->old_ar = child->area;
		child->old_rc = child->rect;
		child->rect.init0(); // invalidate rect
	}
#endif
	return 0;
}

int
ExWidget::AttachChildToFront(ExWidget* child)
{
	assert(this && child && this != child);
	if (!(this && child && this != child))
		return -1;
	if (child == ChildFront())
		return 1;
//	child->Ref();
	child->DetachFromParentNoLayout();
	if (child_first == NULL) {
		child_first = child;
		child->bro_next = child;
		child->bro_prev = child;
	} else {
		child->bro_next = child_first;
		child->bro_prev = child_first->bro_prev;
		child_first->bro_prev->bro_next = child;
		child_first->bro_prev = child;
	}
	child->parent = this;
//	ProcLayout();
#if 1 // TBD
	if (child->GetFlags(Ex_Realized) &&
		child->GetEFlags(Ex_ResetExtent) == Ex_False) {
		child->SetEFlags(Ex_ResetExtent, Ex_True);
		GetWindow()->AddRenderFlags(Ex_RenderRebuild);
		child->old_ar = child->area;
		child->old_rc = child->rect;
		child->rect.init0(); // invalidate rect
	}
#endif
	return 0;
}

ExWidget*
ExWidget::AcceptFocus(int dir)
{
	if (dir > 0) { // next
		if (this->AcceptFocus())
			return this;
		ExWidget* focus;
		for (ExWidget* child = ChildBack(); child; child = child->BroInFront())
			if ((focus = child->AcceptFocus(dir)) != NULL)
				return focus;
	} else { // prev
		ExWidget* focus;
		for (ExWidget* child = ChildFront(); child; child = child->BroBehind())
			if ((focus = child->AcceptFocus(dir)) != NULL)
				return focus;
		if (this->AcceptFocus())
			return this;
	}
	return NULL;
}

ExWidget*
ExWidget::MoveFocus(int dir)
{
	ExWidget* focus = this->GetFocusWidget();
	if (focus == NULL) {
		focus = this;
		while (focus->parent)
			focus = focus->parent;
	}
	ExWidget* child;
	ExWidget* parent;
	if (dir > 0) { // next
		parent = focus;
		child = focus->child_first;
		if (child)
			goto FIRST_CHILD;
		else
			goto NEXT_SIB;

		do {
			while (child != parent->child_first) {
FIRST_CHILD:
				if ((focus = child->AcceptFocus(dir)) != NULL)
					return focus;
			}
NEXT_SIB:
			child = parent->bro_next;
			parent = parent->parent;
		} while (parent != NULL);
	} else { // prev
		parent = focus->parent;
		if (parent = NULL)
			return focus->AcceptFocus(dir);
		else {
			child = focus;
			while (parent) {
				while (child != parent->child_first) {
					child = child->bro_prev;
					if ((focus = child->AcceptFocus(dir)) != NULL)
						return focus;
				}
				if (parent->AcceptFocus())
					return parent;
				child = parent;
				parent = parent->parent;
			}
		}
	}
	return NULL;
}

bool
ExWidget::SetFocusWidget(ExWidget* widget)
{
	ExWidget* wgt = this;
	do {
		if (wgt->OnSetFocusWidget(widget))
			return true;
	} while ((wgt = wgt->parent) != NULL);
	return false;
}

ExWidget*
ExWidget::GetFocusWidget() const
{
	ExWidget* focus = NULL;
	const ExWidget* wgt = this;
	do {
		if (wgt->OnGetFocusWidget(&focus))
			break;
	} while ((wgt = wgt->parent) != NULL);
	return focus;
}

//#ifdef Ex_DEBUG
void
exwidget_apitest()
{
	ExWidget wgt_test[100];
	wgt_test[0].Create(Ex_NoParent, L"test0", ExArea(0, 0, 800, 480));
	wgt_test[1].Create(&wgt_test[0], L"test1", ExArea(10, 10, 100, 100));
	wgt_test[2].Create(&wgt_test[0], L"test2", ExArea(200, 200, 100, 120));
	wgt_test[0].Realize();
	wgt_test[0].Destroy();
	//ExWidget* top = new ExWidget(Ex_NoParent, L"top", ExArea(0, 0, 800, 480));
	//ExWidget* ch1 = new ExWidget(top, L"ch1", ExArea(100, 100, 100, 100));
	//ExWidget* ch2 = new ExWidget(top, L"ch2", ExArea(200, 200, 100, 100));
	ExWidget* top = new ExWidget;
	ExWidget* ch1 = new ExWidget;
	ExWidget* ch2 = new ExWidget;
	top->Create(Ex_NoParent, L"top", ExArea(0, 0, 800, 480));
	ch1->Create(top, L"ch1", ExArea(100, 100, 100, 100));
	ch2->Create(top, L"ch2", ExArea(200, 200, 100, 100));
	ExWidget* child = top->ChildBack();
	top->Destroy();
	delete ch2;
	delete ch1;
	delete top;
	//ExWidget* mains = new ExWidget[100];
	//ExWidget* main = new ExWidget;
	//delete[] mains;
	//delete main;
}
//#endif
