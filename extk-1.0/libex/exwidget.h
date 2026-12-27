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

#ifndef __exwidget_h__
#define __exwidget_h__

#include <excallback.h>
#include <exobject.h>
#include <exgeomet.h>
#include <exgdiobj.h>
#include <exregion.h>
#include <exstyle.h>

/////////////////////////////////////////////////////////////////////////////
// Widget constants definition

/* defines for ExWidgetCreate (parent widget parm) */
#define Ex_NoParent			((ExWidget*)0)//1
#define Ex_DefaultParent	((ExWidget*)1)//2
#define Ex_DfltParent		Ex_DefaultParent

enum ExWidgetHelpType
{
	Ex_WIDGET_HELP_TOOLTIP,
	Ex_WIDGET_HELP_WHATS_THIS
};

struct ExWidgetAuxInfo
{
	int x;
	int y;
	int w;
	int h;
	int x_set : 1;
	int y_set : 1;
};

struct ExWidgetShapeInfo
{
	int16 offset_x;
	int16 offset_y;
	ExBitmap* shape_mask;
};

struct ExLayoutInfo
{
	ExArea              area;
	ExRect              rect;
	ExArea              old_ar;
	ExRect              old_rc;
	ExRect              extent;
	ExRect              select;
	short               extent_valid;
	short               border_width;
};

class ExCallbackTable;

/////////////////////////////////////////////////////////////////////////////
// class ExWidget declaration

class ExWidget : public ExObject
{
protected:
	wchar*              name;
	// ExLayoutInfo
	ExArea              area;
	ExRect              rect;			// read-only
	ExArea              old_ar;			// read-only
	ExRect              old_rc;			// read-only
	ExRect              extent;			// read-only : intersect with parent
	ExRect              select;			// read-only
	short               extent_valid;
	short               border_width;
	ExRegion            visible_rgn;
	ExRegion            opaque_rgn;
	ExRegion            damage_rgn;
//	ExRegion            widget_rgn;
//	ExRegion            blind_rgn;		// obscured region stack
	ExDrawFunc          drawfunc;		// Function for draw
	ExCallbackTable*    cb_table;
//	ExCallbackList*     filter_list;
//	ExCallbackList*     handler_list;
//	ExWinmap*           winmap;
//	ExWindow*           window;
	ExWidget*           parent;
	ExWidget*           child_first;	// child first
	ExWidget*           bro_next;		// brother next
	ExWidget*           bro_prev;		// brother prev
	ExWidget*           focus;			// focused child
	void*               data;			// This resource is used internally by FrameWorks as well as by compound widgets.
//	long                refcnt;			// is immortal
//	long                evmask;
//	long                evmode;
	long                eflags;			// Extended flags inherited by all widgets.
	long                flags;			// Common flags used by all widgets.
#if 0 // TBD
public://protected:
	ExRect              canvas;
	ExRect              anchor;			// anchor offset
	long                anchor_flags;
	long                region_field;
	long                resize_flags;	// resize and layout status
	ExSize              pref_size;
	ExSize              min_size;
	ExSize              max_size;
//	short               spare1;
//	short               cursor_type;
//	ExColor             cursor_color;
//	char*               help_topic;
#endif
public:
	long                id;				// identity, index, etc.
	long                value;			// estimate, evaluate, etc.
	long                shape;			// flags for the widget shape
	long                state;			// flags for the widget state
	void*               style;			// Storing style struct
//	void*               exdata;			// Storing extra data
//	void*               pointer;		// Storing arbitrary pointer
	union {
		ulong           usercode;		// Storing arbitrary user code
		void*           userdata;		// Storing arbitrary user data
	};
	#if 0 // ExBasic widget style & resources
	// TBD: 상속클래스에서 위젯리소스 추가 및 관리
	// TBD: 하나씩 추가하다보면 끝도 없으므로 적당히...
	// agent,count,entry,extra,index,misc,param,proxy,quark,setup,track,text,wtext,title,...
	ExWidgetShapeInfo*  shapeinfo;
	ExPixmap*           pixmap;
	ExBitmap*           bitmap;
	ExGC*               owngc;
	// Style
	ExColor             drawcolor;		// The widget's foreground or drawing color.
	ExColor             fillcolor;		// The base fill color for the widget.
	// Resource
	ExRect              border;
	ExRect              margin;
	ExBitmap*           clipmask;
	#endif
public: // allow new & delete
	#if 0//ndef _WIN32_WCE
	static void operator delete (void* ptr) throw() { ::delete[] ptr; }
	static void operator delete[] (void* ptr) throw() { ::delete[] ptr; }
	static void* operator new (std::size_t size) throw(std::bad_alloc) { return ::new char[size]; }
	static void* operator new[] (std::size_t size) throw(std::bad_alloc) { return ::new char[size]; }
	static void operator delete (void*, void* placement) throw() { }
	static void operator delete[] (void*, void* placement) throw() { }
	static void* operator new (std::size_t, void* placement) throw() { return placement; }
	static void* operator new[] (std::size_t, void* placement) throw() { return placement; }
	#else
	static void operator delete (void* ptr) { exfree(ptr); }
	static void operator delete[] (void* ptr) { exfree(ptr); }
	static void* operator new (std::size_t size) { return exalloc(size); }
	static void* operator new[] (std::size_t size) { return exalloc(size); }
	static void operator delete (void*, void* placement) { }
	static void operator delete[] (void*, void* placement) { }
	static void* operator new (std::size_t, void* placement) { return placement; }
	static void* operator new[] (std::size_t, void* placement) { return placement; }
	#endif
public:
	virtual ~ExWidget();
	explicit ExWidget();
//	operator ExWidget* () { return this; }
protected:
	virtual int GetClassFlags(int masks = Ex_True) const {
		return (masks & (Ex_BASIC | Ex_RECTANGULAR | Ex_CONTAINER));
	}
	virtual void Reconstruct();
public: // widget flags operation
	long GetEFlags(long masks = Ex_True) const {
		return (masks & eflags);
	}
	long SetEFlags(long masks, long value = Ex_True) {
		return (eflags = ((~masks & eflags) | (masks & value)));
	}
	long GetFlags(long masks = Ex_True) const {
		return (masks & flags);
	}
	long SetFlags(long masks, long value = Ex_True) {
		return (flags = ((~masks & flags) | (masks & value)));
	}
public: // widget callback operation
	ExCallbackList* GetFilterList();
	void AddFilter(ExCallback& cb, long evmask, int pos = -1);
//	void AddFilters(ExCallback* cbs, long evmask, int num);
	void RemoveFilter(ExCallback& cb, long evmask);
	int  InvokeFilter(ExCallbackInfo* cbinfo, long evmask);

	ExCallbackList* GetHandlerList();
	void AddHandler(ExCallback& cb, long evmask, int pos = -1);
//	void AddHandlers(ExCallback* cbs, long evmask, int num);
	void RemoveHandler(ExCallback& cb, long evmask);
	int  InvokeHandler(ExCallbackInfo* cbinfo, long evmask);

	ExCallbackList* AddCallbackType(long cbtype);
	ExCallbackList* GetCallbackList(long cbtype);
//	void SetCallbackList(const ExCallbackList* cblist);
	void AddCallback(ExCallback& cb, long cbtype, int pos = -1);
	void AddCallbacks(ExCallback* cbs, long cbtype, int num);
	void RemoveCallback(ExCallback& cb, long cbtype);
	int  InvokeCallback(ExCallbackInfo* cbinfo, long cbtype);

	void GetDrawFunc(ExDrawFunc& drawfunc) const { drawfunc = this->drawfunc; }
	void SetDrawFunc(const ExDrawFunc& drawfunc) { this->drawfunc = drawfunc; }
	const ExDrawFunc& GetDrawFunc() const { return this->drawfunc; }
	const ExRegion& GetVisibleRegion() { return visible_rgn; } // RO, ValidOnRealized
public:
	virtual int Unrealize();
	virtual int Realize();
	virtual int Destroy();
	int  Create(ExWidget* parent, const wchar* name, const ExArea& area);
//	int  Create(ExWidget* parent, const wchar* name, ExArg* args, int n_args);
//	void Render(ExRegion* damage) { if (drawfunc) drawfunc(this, damage); }
	int  Damage();
	int  DamageRect(const ExRect& clip);
	virtual int ProcLayout(); // TBD ImplInvokeLayout
//	virtual int ProcDeploy(); // TBD
//	void GetPixmap(ExPixmap& pixmap, const ExRect& clip); // TBD
//	void GetImage(ExImage& image, const ExRect& clip); // TBD
	bool IsExtentContainPoint(const ExPoint& pt);
	bool IsSelectContainPoint(const ExPoint& pt);
	virtual bool IsSelectable(const ExPoint& pt) { return IsSelectContainPoint(pt); } // TBD
	ExWidget* GetPointOwner(const ExPoint& pt);
	ExWidget* GetSelectable(const ExPoint& pt);
	ExWidget* GetParent() { return parent; }
	ExWindow* GetWindow();
	ExWindow* GetWindowClass(); // deprecated
	ExWidget* ChildBack();
	ExWidget* ChildFront();
	ExWidget* BroBehind();
	ExWidget* BroInFront();
	ExWidget* GiveFocus(ExEvent* event);
	ExWidget* GetFocus() { return focus; } // TBD
	void      SetFocus(ExWidget* widget) { focus = widget; } // TBD
	const wchar* GetName() const { return name; }
	void         SetName(const wchar* text);
	const ExArea& GetArea() const { return area; }
	const ExRect& GetRect() const { return rect; }
	const ExPoint GetPos() const { return area.pos; }
	const ExSize GetSize() const { return area.size; }
	const ExRect& GetExtent() const { return extent; }
	void SetOpaqueRegion(const ExRegion& op);
	void SetOpaque(long flag /* should be Ex_True or Ex_False */);
	void SetSelect(const ExRect& rect) { select = rect; }
	void SetArea(const ExArea& area);
	void SetSize(const ExSize& size);
	void SetPos(const ExPoint& pos);
//	void SetBitmap(ExBitmap* bitmap);
//	void SetDrawColor(COLORREF drawcolor);
//	void SetFillColor(COLORREF fillcolor);
//	void SetColor(COLORREF drawcolor, COLORREF fillcolor);
	void* GetData() const { return data; }
	void  SetData(void* p) { data = p; }
//	void* GetStyle() const { return style; }
//	void  SetStyle(void* p) { style = p; }
	int  ReparentToBack(ExWidget* parent);
	int  ReparentToFront(ExWidget* parent);
	int  ToBack() { return parent->AttachChildToBack(this); }
	int  ToFront() { return parent->AttachChildToFront(this); }
protected:
	void CalcExtent();
	void CalcOpaque(ExRegion& shadow_rgn);
	virtual void JoinDamage(ExWindow* wnd) { }
	virtual void MarkExpose(ExWindow* wnd, ExRegion* rgn) { }
	void DetachFromParentNoLayout();
	void DetachFromParent();
	void DetachAllChild();
	int  AttachChildToBack(ExWidget* child);
	int  AttachChildToFront(ExWidget* child);
	// TBD
	bool IsFocusable() const { return (flags & Ex_GetsFocus) ? true : false; }
	bool HasFocus() const { return this == this->GetFocusWidget(); }
	bool AcceptFocus() { return this->IsFocusable() && this->SetFocusWidget(this); }
	ExWidget* AcceptFocus(int dir);
	ExWidget* MoveFocus(int dir);
	bool      SetFocusWidget(ExWidget* widget);
	ExWidget* GetFocusWidget() const;
	virtual bool OnGetFocusWidget(ExWidget**) const { return false; }
	virtual bool OnSetFocusWidget(ExWidget*) { return false; }
protected: // TBD
	virtual int  getarg(int id, ExArg* arg) { return 0; }
	virtual int  setarg(int id, const ExArg* arg) { return 0; }
	virtual int  getres(int argc, ExArg* argv) { return 0; }
	virtual int  setres(int argc, const ExArg* argv) { return 0; }
public:
	friend class ExWindow;
	friend class ExBasic;
	friend class ExCore;
public:
	Ex_DECLARE_TYPEINFO(ExWidget, ExObject);
};

inline void
ExWidget::Reconstruct()
{
	this->ExWidget::~ExWidget(); // nonvirtual explicit destructor calls
	this->ExWidget::ExWidget(); // nonvirtual explicit constructor calls
}

inline ExCallbackList*
ExWidget::GetFilterList()
{
	return NULL;
}

inline void
ExWidget::AddFilter(ExCallback& cb, long evmask, int pos)
{
	// TBD: add to Ex_CB_FILTER list
}

inline void
ExWidget::RemoveFilter(ExCallback& cb, long evmask)
{
	// TBD
}

inline int
ExWidget::InvokeFilter(ExCallbackInfo* cbinfo, long evmask)
{
	// TBD
	return 0;
}

inline ExCallbackList*
ExWidget::GetHandlerList()
{
	return NULL;
}

inline void
ExWidget::AddHandler(ExCallback& cb, long evmask, int pos)
{
	// TBD: add to Ex_CB_FILTER list
}

inline void
ExWidget::RemoveHandler(ExCallback& cb, long evmask)
{
	// TBD
}

inline int
ExWidget::InvokeHandler(ExCallbackInfo* cbinfo, long evmask)
{
	// TBD
	return 0;
}

inline void
ExWidget::AddCallback(ExCallback& cb, long cbtype, int pos)
{
	ExCallbackList* cblist = AddCallbackType(cbtype);
	assert(cblist != NULL);
	cblist->Insert(cb, pos);
}

inline void
ExWidget::AddCallbacks(ExCallback* cbs, long cbtype, int num)
{
	ExCallbackList* cblist = AddCallbackType(cbtype);
	assert(cblist != NULL);
	for (int i = 0; i < num && cbs[i]; i++)
		cblist->Insert(cbs[i], -1); // append to end
}

inline void
ExWidget::RemoveCallback(ExCallback& cb, long cbtype)
{
	ExCallbackList* cblist = GetCallbackList(cbtype);
	if (cblist) cblist->Remove(cb);
}

inline int
ExWidget::InvokeCallback(ExCallbackInfo* cbinfo, long cbtype)
{
	ExCallbackList* cblist = GetCallbackList(cbtype);
	return cblist ? cblist->Invoke(this, cbinfo ? *cbinfo
		: ExCallbackInfo(cbtype)) : Ex_Continue;
}

inline void
ExWidget::SetName(const wchar* text)
{
	if (name)
		exfree(name);
	name = text ? exwcsdup(text) : NULL;
}

#if 0 // TBD
inline void
ExWidget::Expose(HWND hwnd)
{
	InvalidateRect(hwnd, extent, FALSE);
}

inline void
ExWidget::Expose()
{
	Expose(GetWindow()->GetHwnd());
}
#endif

inline int
ExWidget::ProcLayout()
{
	#if 0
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
	return 0;
}

inline bool
ExWidget::IsExtentContainPoint(const ExPoint& pt)
{
	return extent.contain(pt);
}

inline bool
ExWidget::IsSelectContainPoint(const ExPoint& pt)
{
#if 0 // deprecated
	return (!extent.empty() && ExRect(extent.ul - select.ul,
									  extent.lr + select.lr).contain(pt));
#else // more fast
	return (!extent.empty() && ExRect(
			 extent.l - select.l, extent.t - select.t,
			 extent.r + select.r, extent.b + select.b).contain(pt));
#endif
}

inline ExWidget*
ExWidget::ChildBack()
{
	return child_first;
}

inline ExWidget*
ExWidget::ChildFront()
{
	return child_first ? child_first->bro_prev : NULL;
}

inline ExWidget*
ExWidget::BroBehind()
{
	assert(parent);
	if (this != parent->ChildBack())
		return bro_prev;
	return NULL;
}

inline ExWidget*
ExWidget::BroInFront()
{
	assert(parent);
	if (this != parent->ChildFront())
		return bro_next;
	return NULL;
}

inline int
ExWidget::ReparentToBack(ExWidget* parent)
{
	if (parent != NULL &&
		parent != this->parent &&
		parent->GetFlags(Ex_Destroyed) == 0) {
		parent->AttachChildToBack(this);
		return 0;
	}
	// The widget couldn't be reparented.
	return -1;
}

inline int
ExWidget::ReparentToFront(ExWidget* parent)
{
	if (parent != NULL &&
		parent != this->parent &&
		parent->GetFlags(Ex_Destroyed) == 0) {
		parent->AttachChildToFront(this);
		return 0;
	}
	// The widget couldn't be reparented.
	return -1;
}

inline ExWidget*
ExWidgetCreate(ExWidget* parent, const wchar* name, const ExArea& area)
{
	ExWidget* widget = new ExWidget;
	assert(widget);
	widget->SetFlags(Ex_FreeMemory, Ex_True);
	widget->Create(parent, name, area);
	return widget;
}

#if 0 // tbd
inline ExWidget*
ExWidgetCreate(ExWidget* parent, const wchar* name, ExArg* args, int n_args)
{
	ExWidget* widget = new ExWidget;
	assert(widget);
	widget->SetFlags(Ex_FreeMemory, Ex_True);
	widget->Create(parent, name, args, n_args);
	return widget;
}
#endif

/**
ExWidget
	A superclass of widget resources for all widgets
Description:
	ExWidget is the fundamental superclass.
	All widgets belong to a subclass of ExWidget.
	The ExWidget supperclass provides basic resources for all widgets.
	It provides the fundamental callbacks for:
		* getting/losing focus
		* activating
		* button press, release, and repeat
	Also, ExWidget supports:
		* toggle buttons
		* autohighlighting
	and provides resources for:
		* margins
		* bevel colors
		* outline and inline colors
		* draw color
		* fill color
		* fill pattern
Geometry:
	Geometry refers to the size and location of the widget.
Resources:
	Widget shapes
*/

/**
ExWidget::GetCallbackList()
	Get a callback list
Arguments:
	widget	The widget pointer to get the callback list from.
	cbtype	The callback list type to return.
Description:
	This function returns the requested callback list of cb_type.
Returns:
	A pointer to a ExCallbackList if the callback list type exists, NULL otherwise.
*/

/**
ExCallbackList::Invoke()
	Invoke a callback list
Arguments:
	cblist	The list of callbacks to invoke.
	object	The widget pointer to pass to the callbacks as the first argument.
	cbinfo	A pointer to a ExCallbackInfo structure that's passed to each callback
			in the list as the third argument.
Description:
	This function invokes the provided callback list cb_list.
Returns:
	A return status from the callback list:
		Ex_Continue
		Ex_Halt
		Ex_End
	If the returned status is Ex_End, have your function consume the event (i.e. return Ex_End).
*/

/**
ExWidget::InvokeCallback()
	Invoke a callback list of a specific type
Arguments:
	widget	The widget pointer to pass to the callbacks as the first argument.
	cbinfo	A pointer to a ExCallbackInfo structure that's passed to each callback
			in the list as the third argument.
	type	The type of callback list to invoke, for example Ex_CbActivate.
Description:
	This function invokes a callback list of type for a widget. It's a convenience
	function that you can use instead of GetCallbackList() and ExCallbackList::Invoke().
Returns:
	A return status from the callback list:
		Ex_Continue
		Ex_Halt
		Ex_End
	If the returned status is Ex_End, have your function consume the event (i.e. return Ex_End).
*/

/**
ExWidget::Unrealize()
Description:
	This function unrealizes the specified widget and all its children: the widgets are removed from the display,
	and the widget engine will no longer invoke their callbacks.
	Unrealized widgets still exist in the widget hierarchy and can be realized again.
Returns:
	0	Successful completion.
	-1	An error occurred.
*/

/**
ExWidget::Realize()
Description:
	This function makes a widget and its children visible to the user and possibly interactive.
	To create a hierarchy of widgets, you typically make successive calls to PtCreateWidget(),
	and then call PtRealizeWidget(), passing it the root of the hierarchy.
	--------------------------------------------------------------------------------
	Some widgets (for example, menus) have Pt_DELAY_REALIZE set in their Pt_ARG_FLAGS.
	Such delay-realized widgets aren't visibly rendered when their ancestors are realized.
	Although they're present in the hierarchy, delay-realized widgets become visible only
	when the application realizes them specifically with a call to PtRealizeWidget().
	An application might do this, for example, if the user requested it to activate a menu.
	--------------------------------------------------------------------------------
Returns:
	0	Success.
	-1	Out of memory, or an invalid widget class was specified.
*/

/**
ExWidget::Destroy()
	Remove a widget from the widget family hierarchy
Description:
	This function performs the following on the specified widget:
		- unrealizes it, if necessary
		- destroys its children
		- removes it from the widget family hierarchy
		- flags it for destruction by adding it to the destroyed list.
	The widget's resources aren't freed until the return of ExEventHandler().
	--------------------------------------------------------------------------------
	You might get callbacks from the widget after ExWidgetDestroy() has returned.
	To determine if this is happening, check the widget's Ex_Destroyed flag.
	For example:
	if (widget->GetFlags(Ex_Destroyed))
	{
		return Ex_Continue;
	}
	--------------------------------------------------------------------------------
Returns:
	0	Success.
	-1	An error occurred.
*/

/**
ExWidget::Create()
	Create a widget
Description:
	This function creates a widget in the current widget hierarchy.
	The class argument points to the desired widget class.
	The parent argument specifies the parent widget.
	It can be a pointer to the parent widget or one of:
		- Ex_DefaultParent -- use the default parent, which is the most recently created container.
		- Ex_NoParent
	The n_args argument contains the number of arguments being passed to the widget library
	and the args argument points to an array containing n_args PtArg_t entries.
	Since this function modifies and allocates only local data structures, it doesn't result in any
	interaction with the Photon Manager. The user doesn't see the widget until it's realized.
	--------------------------------------------------------------------------------
	Widgets that belong to the PtContainer class become the current parent widget when created.
	If you're creating multiple PtContainer-class widgets, make sure each one is placed in the correct container.
	To do this, either specify the desired parent in parent or call PtSetParentWidget().
	--------------------------------------------------------------------------------
Returns:
	A pointer to the newly created widget, or NULL if an error occurs.
*/

/**
ExWidget::Damage()
	Mark a widget as damaged so it will be redrawn
Description:
	This function adds the specified widget's extent to the damage list of the widget's first
	window parent. This effectively marks the widget as being damaged so that it will be redrawn.
	The widget library takes care of updating widgets whenever resources are modified; you don't
	normally need to use this function unless you're using a PtRaw widget and want it to redraw
	and repair itself.
	If you want the widget to be redrawn immediately, call ExFlush() after calling ExWidgetDamage().
Returns:
	0	Successful completion.
	-1	An error occurred.
*/

/**
ExWidget::GiveFocus()
	Give focus to a widget
Description:
	This function gives focus to the specified widget, even if the widget's
	Ex_GetsFocus flag isn't set.
	If the widget is a ExWindow, use ExWindowFocus() instead of this function.
	The event argument is a pointer to a ExEvent structure that describes the event
	that will be passed to the lost-focus callback of the widget losing focus and
	to the got-focus callback of the widget getting focus. If event is NULL, this
	function generates a ExEvent structure filled with zeros for you.
Returns:
	A pointer to the newly focused widget. This is usually the same as the widget
	argument, but it could be NULL if one of the following is true:
	- The widget argument is NULL.
	- The given widget is disjoint (e.g. a window).
	- The widget is blocked; that is, it has Ex_Blocked set in its flags resource.
	- The widget has been destroyed before the attempt to give it focus.
	- The event passed (if not NULL) has already caused focus to change, as indicated by:
		event->processing_flags & Ex_DirectedFocus
	This function could also return a pointer to a different widget if that widget for
	some reason refused to relinquish focus (i.e. its Ex_CbLostFocus callback returned
	Ex_End). This usually happens if the requirements of an entry field haven't been
	met and must be met before any other action can be taken.
*/

/**
ExWidget::ChildBack()
	Get the child that's farthest back in a container
ExWidget::ChildFront()
	Get the child at the very front of a container
ExWidget::BroBehind()
	Get the brother behind a widget
ExWidget::BroInFront()
	Get the brother in front of a widget
* Usage:
	- BackToFront
		for (ExWidget* wgt = btn->ChildBack(); wgt; wgt = wgt->BroInFront())
	- FrontToBack
		for (ExWidget* wgt = btn->ChildFront(); wgt; wgt = wgt->BroBehind())
*/

/**
ExWidget::ToBack()
	Move a widget behind all its brothers
Description:
	This function moves the specified widget behind of all its brothers (i.e. away from the
	user). All of widget's children are moved too. Any widgets damaged as a result of this
	operation are automatically repaired.
Returns:
	0	Successful completion.
	-1	An error occurred.
*/

/**
ExWidget::ToFront()
	Move a widget in front of all its brothers
Description:
	This function moves the specified widget in front of all its brothers (i.e. toward the
	user). All of widget's children are moved too. Any widgets damaged as a result of this
	operation are automatically repaired.
Returns:
	0	Successful completion.
	-1	An error occurred.
*/

#endif//__exwidget_h__
