/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exwindow_h__
#define __exwindow_h__

#include "exmessage.h"
#include "exwidget.h"
#include "excanvas.h"
#include "excbfunc.h"
#include "exthread.h"
#include <string>

// Window constants definition
//
enum ExRenderFlags {
    Ex_RenderRebuild = 1U << 3,
    Ex_RenderDamaged = 1U << 4,
};

// class ExWindow
//
class ExWindow : public ExWidget {
private:
    Pending detachNode;
    bool fullScreen = false;
#ifdef WIN32
    friend LRESULT CALLBACK DefWndProc(HWND, UINT, WPARAM, LPARAM);
    uint16 pendingHigh = 0;
#endif
    uint32 focusRevision = 0;
    void releaseHandle(HWND handle, bool nativeGone = false);
#ifdef CONF_X11
    friend int64 DefWndProc(ExMsg& em);
#endif
protected:
    HWND        hwnd;
#ifdef WIN32
    DWORD       dwStyle;
    DWORD       dwExStyle;
#endif
protected:
    ExWidget*   wgtCapture;
    ExWidget*   wgtEntered;
    ExWidget*   wgtPressed;
    ExWidget*   wgtFocused; // focused child
public:
    ExWidget* getCapture() const noexcept { return wgtCapture; }
    ExWidget* getEntered() const noexcept { return wgtEntered; }
    ExWidget* getPressed() const noexcept { return wgtPressed; }
    ExWidget* getFocused() const noexcept { return wgtFocused; }
    void setCapture(ExWidget* wgt) noexcept { wgtCapture = wgt; }
    void setEntered(ExWidget* wgt) noexcept { wgtEntered = wgt; }
    void setPressed(ExWidget* wgt) noexcept { wgtPressed = wgt; }
    void setFocused(ExWidget* wgt) noexcept { wgtFocused = wgt; }
public:
    ExFlushFunc flushFunc;
    ExFlushFunc paintFunc;
    ExMsg*      exmsg; // valid only during dispatch
    ExMsg       repeatMsg{None}; // owned button press for deferred repeats
#if 0 // Instance management will depend entirely on the programmer.
protected: // now allow new & delete
    static void operator delete (void* ptr) { free(ptr); }
    static void operator delete[](void* ptr) { free(ptr); }
    static void* operator new (std::size_t size) { return malloc(size); }
    static void* operator new[](std::size_t size) { return malloc(size); }
    static void operator delete (void*, void* placement) {}
    static void operator delete[](void*, void* placement) {}
    static void* operator new (std::size_t, void* placement) { return placement; }
    static void* operator new[](std::size_t, void* placement) { return placement; }
#endif
public:
    ~ExWindow() noexcept override;
    explicit ExWindow() noexcept;
    uint32 init(const char* name, int32 w, int32 h);
    static ExWindow* create(const char* name, int32 w, int32 h);
    uint32 destroy() override;
    // Update a native window caption without changing the widget name.
    bool setTitle(const std::string& title); // UTF-8
    // Enter full screen or raise the existing window. Extra arguments are reserved.
    bool showFullScreen(ulong type = 0UL, ...);
    bool isFullScreen() const noexcept {
        return fullScreen && hwnd != None && !getFlags(Ex_Destroyed);
    }
#ifdef WIN32
    bool showWindow(DWORD dwExStyle, DWORD dwStyle, int32 x = CW_USEDEFAULT, int32 y = CW_USEDEFAULT);
    bool showWindow(); // ShowWindow(hwnd, SW_SHOWNORMAL); flush();
    bool hideWindow(); // ShowWindow(hwnd, SW_HIDE);
#endif
#ifdef __linux__
    bool showWindow(ulong type, int32 x = 0, int32 y = 0);
    // A resizable X11 host handles ConfigureNotify and its own initial layout.
    bool showWindow(ulong type, int32 x, int32 y, bool legacyResize);
    bool showWindow(); // XMapWindow(...)
    bool hideWindow(); // XUnmapWindow(...);
#endif
protected:
    uint32 getClassFlags(uint32 masks = Ex_BitTrue) const override {
        return (masks & (Ex_RECTANGULAR | Ex_CONTAINER | Ex_DISJOINT));
    }
    void reconstruct() override {
        this->~ExWindow(); // nonvirtual explicit destructor calls
        new (this) ExWindow(); // nonvirtual explicit constructor calls
    }
public:
    HWND getHwnd() const noexcept { return hwnd; }
    void setHwnd(HWND h) noexcept { hwnd = h; }
    ExWidget* giveFocus(ExWidget* newFocus);
    ExWidget* moveFocus(uint32 dir); // sample
public:
    // Zero means the back buffer is complete. Never present a failed frame.
    uint32 render();
    uint32 render(ExRegion& painted);
    uint32 flush(); // App Callback: GetDC-render-ReleaseDC
    uint32 paint(); // WM_PAINT: BeginPaint-render-EndPaint
protected: // window callback internal
    using CallbackList = ExCallback::List<1>;
    CallbackList filterList;
    CallbackList handlerList;
public: // window message callback operation (exmsg filter and handler)
    void addFilter(uint32(*f)(void*, ExWindow*, ExCbInfo*), void* d, const uint8 prio = 5U) { // lambda
        filterList.emplace(f, d, 0, prio);
    }
    template <typename A, class W/*inherit ExWidget*/, typename C/*inherit ExCbInfo*/>
    void addFilter(uint32(*f)(A*, W*, C*), A* d, const uint8 prio = 5U) {
        static_assert(std::is_base_of<ExWidget, W>::value, "W must be derived from ExWidget");
        static_assert(std::is_base_of<ExCbInfo, C>::value, "C must be derived from ExCbInfo");
        filterList.emplace(f, d, 0, prio);
    }
    template <typename A, class W/*inherit ExWidget*/, typename C/*inherit ExCbInfo*/>
    void addFilter(A* d, uint32(A::*f)(W*, C*), const uint8 prio = 5U) {
        static_assert(std::is_base_of<ExWidget, W>::value, "W must be derived from ExWidget");
        static_assert(std::is_base_of<ExCbInfo, C>::value, "C must be derived from ExCbInfo");
        filterList.emplace(d, f, 0, prio);
    }
    [[nodiscard]] ExCallbackHandle tryAddFilterCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                              uint8 prio = 5U) noexcept {
        return filterList.tryAddCopy(pool, src, 0, prio);
    }
    bool addFilter(ExCallback&&, uint8 prio = 5U) = delete;
    bool addFilter(ExCallback& cb, uint8 prio = 5U) noexcept {
        return filterList.add(cb, 0, prio);
    }
    void removeFilter(const ExCallback& cb) {
        filterList.remove(0, cb);
    }
    uint32 invokeFilter(const ExCbInfo* const cbinfo) {
        return filterList.invoke(exWatchDisp, 0, this, cbinfo);
    }

    void addHandler(uint32(*f)(void*, ExWindow*, ExCbInfo*), void* d, const uint8 prio = 5U) { // lambda
        handlerList.emplace(f, d, 0, prio);
    }
    template <typename A, class W/*inherit ExWidget*/, typename C/*inherit ExCbInfo*/>
    void addHandler(uint32(*f)(A*, W*, C*), A* d, const uint8 prio = 5U) {
        static_assert(std::is_base_of<ExWidget, W>::value, "W must be derived from ExWidget");
        static_assert(std::is_base_of<ExCbInfo, C>::value, "C must be derived from ExCbInfo");
        handlerList.emplace(f, d, 0, prio);
    }
    template <typename A, class W/*inherit ExWidget*/, typename C/*inherit ExCbInfo*/>
    void addHandler(A* d, uint32(A::*f)(W*, C*), const uint8 prio = 5U) {
        static_assert(std::is_base_of<ExWidget, W>::value, "W must be derived from ExWidget");
        static_assert(std::is_base_of<ExCbInfo, C>::value, "C must be derived from ExCbInfo");
        handlerList.emplace(d, f, 0, prio);
    }
    [[nodiscard]] ExCallbackHandle tryAddHandlerCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                              uint8 prio = 5U) noexcept {
        return handlerList.tryAddCopy(pool, src, 0, prio);
    }
    bool addHandler(ExCallback&&, uint8 prio = 5U) = delete;
    bool addHandler(ExCallback& cb, uint8 prio = 5U) noexcept {
        return handlerList.add(cb, 0, prio);
    }
    void removeHandler(const ExCallback& cb) {
        handlerList.remove(0, cb);
    }
    uint32 invokeHandler(const ExCbInfo* const cbinfo) {
        return handlerList.invoke(exWatchDisp, 0, this, cbinfo);
    }
public:
    void onExFlush(ExWindow* window, const ExRegion* updateRgn);
    void onWmPaint(ExWindow* window, const ExRegion* updateRgn);
    uint32 onRepeatBut(ExTimer* timer, ExCbInfo* cbinfo);
    uint32 onRepeatKey(ExTimer* timer, ExCbInfo* cbinfo);
public:
#ifdef WIN32
    static LPCSTR getClassName() { return "ExWindow"; }
    static ATOM initClass(HINSTANCE hInstance); // customizable
#endif
public:
    friend class ExWidget;
    friend class ExApp;
public:
    Ex_DECLARE_TYPEINFO(ExWindow, ExWidget);
};

/**
ExWindow::giveFocus()
    Give focus to a widget
Description:
    This function gives focus to the specified widget.
    The exmsg argument is a pointer to a ExCbInfo structure that describes the exmsg
    that will be passed to the lost-focus callback of the widget losing focus and
    to the got-focus callback of the widget getting focus. If exmsg is NULL, this
    function generates a ExCbInfo structure filled with zeros for you.
Returns:
    A pointer to the newly focused widget. This is usually the same as the widget
    argument, but it could be NULL if one of the following is true:
    - The widget argument is NULL.
    - The given widget is disjoint (e.g. a window).
    - The widget is blocked; that is, it has Ex_Blocked set in its flags resource.
    - The widget has been destroyed before the attempt to give it focus.
    This function could also return a pointer to a different widget if that widget for
    some reason refused to relinquish focus (i.e. its Ex_CbLostFocus callback returned
    Ex_TBD???). This usually happens if the requirements of an entry field haven't been
    met and must be met before any other action can be taken.
*/

extern ExDrawFunc exDrawFuncTrap;

#endif//__exwindow_h__
