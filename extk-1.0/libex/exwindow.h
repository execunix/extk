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

#ifndef __exwindow_h__
#define __exwindow_h__

#include <exwidget.h>
#include <eximage.h>
#include <exdebug.h>

/////////////////////////////////////////////////////////////////////////////
// Window constants definition

/*
	Types of windows.

	Ex_WindowRoot
		There is only 1 root window and it is initialized
		at startup. Creating a window of type GDK_WINDOW_ROOT
		is an error.
	Ex_WindowTopLevel
		Windows which interact with the window manager.
	Ex_WindowChild
		Windows which are children of some other type of window.
		(Any other type of window). Most windows are child windows.
	Ex_WindowDialog
		A special kind of toplevel window which interacts with
		the window manager slightly differently than a regular
		toplevel window. Dialog windows should be used for any
		transient window.
	Ex_WindowForeign
		A window that actually belongs to another application
*/
enum ExWindowType
{
	Ex_WindowRoot,
	Ex_WindowTopLevel,
	Ex_WindowChild,
	Ex_WindowDialog,
	Ex_WindowTemp,
	Ex_WindowForeign,
};

/*
	Window attribute mask values.

	Ex_WindowAttrTitle		: The "title" field is valid.
	Ex_WindowAttrX			: The "x" field is valid.
	Ex_WindowAttrY			: The "y" field is valid.
	Ex_WindowAttrCursor		: The "cursor" field is valid.
	Ex_WindowAttrColorMap	: The "colormap" field is valid.
	Ex_WindowAttrVisual		: The "visual" field is valid.
*/
enum ExWindowAttrType
{
	Ex_WindowAttrTitle		= 1 << 1,
	Ex_WindowAttrX			= 1 << 2,
	Ex_WindowAttrY			= 1 << 3,
	Ex_WindowAttrCursor		= 1 << 4,
	Ex_WindowAttrColorMap	= 1 << 5,
	Ex_WindowAttrVisual		= 1 << 6,
	Ex_WindowAttrWMCLASS	= 1 << 7,
	Ex_WindowAttrNOREDIR	= 1 << 8,
	Ex_WindowAttrTypeHint	= 1 << 9,
};

enum ExRenderFlags
{
	Ex_RenderProcess		= 1 << 0,	// TBD
	Ex_RenderInvalid		= 1 << 1,	// TBD
	Ex_RenderRebuild		= 1 << 3,
	Ex_RenderDamaged		= 1 << 4,
	Ex_RenderJoinRoot		= 1 << 5,	// not disjoint
	Ex_RenderRealizing		= 1 << 6,	// TBD
	Ex_RenderReparenting	= 1 << 7,	// TBD
	Ex_RenderDamageMerged	= 1 << 8,	// TBD
	Ex_RenderDamageParent	= 1 << 9,	// TBD
	Ex_CheckWidgetRebuild	= 1 << 18,	// TBD
	Ex_CheckInvalidRegion	= 1 << 19,	// TBD
	Ex_CountVisibleRegion	= 1 << 20,	// TBD
	Ex_SetupVisibleRegion	= 1 << 21,	// TBD
	Ex_MergeDamagedRegion	= 1 << 22,	// TBD
	Ex_FlushPendingUpdate	= 1 << 23,	// TBD
	Ex_PaintPendingUpdate	= 1 << 24,	// TBD
	Ex_ClearPendingUpdate	= 1 << 25,	// TBD
	Ex_StartRenderToFlush	= 1 << 26,	// TBD
	Ex_StartRenderToPaint	= 1 << 27,	// TBD
	Ex_ExposeUpdateRegion	= 1 << 28,	// TBD
	Ex_RenderUpdateRegion	= 1 << 29,	// TBD
	Ex_RenderDirectExpose	= 1 << 30,	// TBD
	Ex_RenderComplete		= 1 << 31,	// TBD
};

/////////////////////////////////////////////////////////////////////////////
// class ExWindow declaration

class ExWindow : public ExWidget
{
protected:
	HWND                hwnd;
	DWORD               dwStyle;
	DWORD               dwExStyle;
//	LPCTSTR             lpClassName;
//	LPCTSTR             lpWindowName;
	ExSize              restore_size;
//	wchar*              title;
//	long                set_flags;		// Setting,AreaSet
//	long                win_flags;		// Maxing,Taskbar,ForceFront,Extenting
	long                notify_flags;	// EventPending,...
	long                render_flags;
	ExMsgCallbackList   msg_filter_list;
	ExMsgCallbackList   msg_handler_list;
protected:
	ExFlushFunc         flush_func;
	ExPaintFunc         paint_func;
	ExRegion            merged_rgn;
	ExRegion            realiz_rgn;
	ExRegion            shadow_rgn;
	ExRegion            update_rgn;
public:
	ExPoint             origin_pos;
	ExPoint             translation;
	ExWidget*           dflt_action;
	ExEvent*            event;
	ExImage*            memgc;
//	ExMemDC*            memdc;
	cairo_t*            memcr;
public: // allow new & delete
	static void operator delete (void* ptr) { exfree(ptr); }
	static void operator delete[] (void* ptr) { exfree(ptr); }
	static void* operator new (std::size_t size) { return exalloc(size); }
	static void* operator new[] (std::size_t size) { return exalloc(size); }
	static void operator delete (void*, void* placement) { }
	static void operator delete[] (void*, void* placement) { }
	static void* operator new (std::size_t, void* placement) { return placement; }
	static void* operator new[] (std::size_t, void* placement) { return placement; }
public:
	virtual ~ExWindow();
	explicit ExWindow();
//	operator ExWindow* () { return this; }
protected:
	virtual int GetClassFlags(int masks = Ex_True) const {
		return (masks & (Ex_BASIC | Ex_RECTANGULAR | Ex_CONTAINER | Ex_DISJOINT));
	}
	virtual void Reconstruct();
public: // window callback operation (event filter and handler)
	int  InvokeMsgFilter(MSG& msg, LRESULT& lResult);
	void RemoveMsgFilter(ExMsgCallback& msg_cb);
	void AddMsgFilter(ExMsgCallback& msg_cb, int pos = -1);
	int  InvokeMsgHandler(MSG& msg, LRESULT& lResult);
	void RemoveMsgHandler(ExMsgCallback& msg_cb);
	void AddMsgHandler(ExMsgCallback& msg_cb, int pos = -1);
public:
	virtual int Unrealize(); // ShowWindow(hwnd, SW_HIDE); ExWidget::Unrealize();
	virtual int Realize(); // ExWidget::Realize(); ShowWindow(hwnd, SW_SHOWNORMAL); ExFlush();
	virtual int Destroy(); // ExWidget::Destroy(); DestroyWindow(hwnd);
	int  Create(LPCTSTR lpWindowName, DWORD dwExStyle, DWORD dwStyle, const ExArea& area); // CreateWindowEx(); ExWidget::Create(parent);
//	int  Create(ExWidget* parent, const wchar* name, const ExArea& area); // NO HWND
	HWND GetHwnd() const { return this ? hwnd : NULL; }
	virtual int ProcLayout(); // TBD ImplInvokeLayout
//	virtual int ProcDeploy(); // TBD
	virtual int DeleteMemGC();
	virtual int CreateMemGC(int width, int height, int shmem);
	const ExFlushFunc& GetFlushFunc() const { return flush_func; }
	void GetFlushFunc(ExFlushFunc& flush) const { flush = flush_func; }
	void SetFlushFunc(const ExFlushFunc& flush) { flush_func = flush; }
	const ExPaintFunc& GetPaintFunc() const { return paint_func; }
	void GetPaintFunc(ExPaintFunc& paint) const { paint = paint_func; }
	void SetPaintFunc(const ExPaintFunc& paint) { paint_func = paint; }
	void SubUpdateRegion(const ExRegion& rgn) { update_rgn.subtract(rgn); }
	void AddUpdateRegion(const ExRegion& rgn) { update_rgn.combine(rgn); }
	ExRegion& GetUpdateRegion() { return update_rgn; }
	bool HasPendingUpdate();
protected:
	void AddRenderFlags(long value);
	int  CheckInvalidRegion();
	int  SetupVisibleRegion();
	int  MergeDamagedRegion();
	int  FlushPendingUpdate();
	int  PaintPendingUpdate();
	void ClearPendingUpdate() {
		merged_rgn.setEmpty();
		realiz_rgn.setEmpty();
		render_flags &= ~(
			Ex_RenderRebuild |
			Ex_RenderDamaged);
	}
//	int  StartRenderToFlush(); // deprecated
//	int  ExposeUpdateRegion(ExRegion* update_rgn); // deprecated
public: // TBD handle flush & paint °£¼ÒÈ­
	int  RenderUpdateRegion(ExRegion* update_rgn);
	int  RenderDirectExpose(ExWidget* begin, ExRegion* expose_rgn);
	int  Flush() { return FlushPendingUpdate(); }
protected:
	int  AttachWindow(HWND hwnd);
	int  DetachWindow(HWND hwnd);
	void HandleExFlush(ExRegion* update_rgn);
	void HandleWmPaint(ExRegion* update_rgn);
//	void HandleWmErase(MSG& msg);
//	void HandleWmTimer(UINT wTimerID);
	int  HandleRepeatBut(ExTimer* timer, ExCallbackInfo* cbinfo);
	int  HandleRepeatKey(ExTimer* timer, ExCallbackInfo* cbinfo);
	int  InvokeWindowProc(MSG& msg, LRESULT& lResult);
	static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
//	static LPCTSTR GetClassName() { return *GetDynamicTypeInfo(); } // TBD
	static LPCTSTR GetClassName() { return *GetStaticTypeInfo(); }
	static ATOM ClassInit(HINSTANCE hInstance);
public:
	friend class ExWidget;
	friend class ExBasic;
	friend class ExCore;
	friend class ExApp;
public:
	Ex_DECLARE_TYPEINFO(ExWindow, ExWidget);
};

inline void
ExWindow::Reconstruct()
{
	this->ExWindow::~ExWindow(); // nonvirtual explicit destructor calls
	this->ExWindow::ExWindow(); // nonvirtual explicit constructor calls
}

inline int
ExWindow::InvokeMsgFilter(MSG& msg, LRESULT& lResult)
{
	return msg_filter_list.Invoke(this, msg, lResult);
}

inline void
ExWindow::RemoveMsgFilter(ExMsgCallback& msg_cb)
{
	assert(msg_cb);
	msg_filter_list.Remove(msg_cb);
}

inline void
ExWindow::AddMsgFilter(ExMsgCallback& msg_cb, int pos)
{
	assert(msg_cb);
	msg_filter_list.Insert(msg_cb, pos);
}

inline int
ExWindow::InvokeMsgHandler(MSG& msg, LRESULT& lResult)
{
	return msg_handler_list.Invoke(this, msg, lResult);
}

inline void
ExWindow::RemoveMsgHandler(ExMsgCallback& msg_cb)
{
	assert(msg_cb);
	msg_handler_list.Remove(msg_cb);
}

inline void
ExWindow::AddMsgHandler(ExMsgCallback& msg_cb, int pos)
{
	assert(msg_cb);
	msg_handler_list.Insert(msg_cb, pos);
}

inline int
ExWindow::ProcLayout()
{
	rect.l = 0;//area.left();
	rect.t = 0;//area.top();
	rect.r = area.w + rect.l;
	rect.b = area.h + rect.t;
	return 0;
}

inline int
ExWindow::DeleteMemGC()
{
	if (memcr) {
		cairo_destroy(memcr);
		memcr = NULL;
	}
	if (memgc) {
		ExImageRelease(memgc);
		memgc = NULL;
	}
	return 0;
}

inline int
ExWindow::CreateMemGC(int width, int height, int shmem)
{
	DeleteMemGC();
	long flags = shmem ? Ex_ImageUseShmem : Ex_ImageUseLocal;
	memgc = ExImageCreate(NULL, width, height, Ex_IMAGE_DIRECT_8888, flags);
	if (!memgc) {
		dprint1("%s(%d,%d,%d) %s\n", __func__, width, height, shmem, "ExImageCreate fail");
		return -1;
	}
	cairo_status_t status;
	cairo_format_t format = CAIRO_FORMAT_ARGB32;
	int stride = cairo_format_stride_for_width(format, memgc->width);
	cairo_surface_t* crs_image = cairo_image_surface_create_for_data(
		memgc->bits, format, memgc->width, memgc->height, stride);
	assert(stride == memgc->bpl);
//	static const cairo_user_data_key_t key;
//	cairo_surface_set_user_data(crs_image, &key, memgc->bits, (cairo_destroy_func_t)free);
//	cairo_content_t crc_image = cairo_surface_get_content(crs_image);
//	assert(crc_image == CAIRO_CONTENT_COLOR_ALPHA);
	status = cairo_surface_status(crs_image);
	if (status == CAIRO_STATUS_SUCCESS) {
		memcr = cairo_create(crs_image);
		status = cairo_status(memcr);
	}
	cairo_surface_destroy(crs_image); // unref
	if (status == CAIRO_STATUS_SUCCESS) {
		Damage();
		return 0;
	}
	dprint1("%s(%d,%d,%d) %s\n", __func__, width, height, shmem, cairo_status_to_string(status));
	DeleteMemGC();
	return -1;
}

inline bool
ExWindow::HasPendingUpdate()
{
	return (render_flags & (Ex_RenderRebuild | Ex_RenderDamaged)) != 0;
}

inline ExWindow*
ExWindowCreate(LPCTSTR lpWindowName, DWORD dwExStyle, DWORD dwStyle, const ExArea& area)
{
	ExWindow* window = new ExWindow;
	assert(window);
	window->SetFlags(Ex_FreeMemory, Ex_True);
	window->Create(lpWindowName, dwExStyle, dwStyle, area);
	return window;
}

#endif//__exwindow_h__
