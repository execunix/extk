/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <new>
#include "exwproc.h"
#include "exrender.h"
#include "exwatch.h"
#include "exiconv.h"
#include "exapp.h"
#include <memory>
#include <array>
#ifdef CONF_X11
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#endif

#define logdraw dprint0
#define logdra1 dprint1
#define logdra0 dprint0
#define logproc dprint
#define logpro0 dprint0

// class ExWindow
//
ExWindow::~ExWindow() noexcept {
    //handlerList.clear();
    //filterList.clear();
}

ExWindow::ExWindow() noexcept
    : ExWidget()
    , hwnd(None)
#ifdef WIN32
    , dwStyle(0)
    , dwExStyle(0)
#endif
    , wgtCapture(nullptr)
    , wgtEntered(nullptr)
    , wgtPressed(nullptr)
    , wgtFocused(nullptr)
    , flushFunc()
    , paintFunc()
    , exmsg(nullptr)
    , filterList()
    , handlerList() {
    flags |= Ex_HasOwnGC;
    flushFunc = ExFlushFunc(this, &ExWindow::onExFlush);
    paintFunc = ExFlushFunc(this, &ExWindow::onWmPaint);
}

uint32 ExWindow::init(const char* name, int32 w, int32 h) {
    fullScreen = false;
    ExRect rc(0, 0, w, h);
    if (ExWidget::init(nullptr/*parent*/, name, &rc)) return 1;
    flags |= Ex_Rebuild;
    return 0;
}

ExWindow* // static
ExWindow::create(const char* name, int32 w, int32 h) {
    ExWindow* window = new (std::nothrow) ExWindow();
    if (!window)
        return nullptr;
    window->flags |= Ex_FreeMemory;
    if (window->init(name, w, h)) {
        delete window;
        return nullptr;
    }
    return window;
}

uint32 ExWindow::destroy() {
    if (getFlags(Ex_Destroyed) != 0U) {
        return 1;
    }
    exmsg = nullptr;
    return ExWidget::destroy();
}

void ExWindow::releaseHandle(HWND handle, bool nativeGone) {
    if (handle == None) {
        return;
    }
#ifdef WIN32
    DestroyWindow(handle); // send WM_DESTROY
#endif
#ifdef __linux__
#ifdef CONF_X11
    if (!nativeGone && ExApp::x11.display) {
        (void)XDestroyWindow(ExApp::x11.display, handle);
    }
#endif
    (void)exWndProcMap.detach(handle);
    // A native close can enter here independently of ExWidget::destroy().
    // Keep the sender alive across filters, handlers and nested GUI loops.
    ExApp::DestroyScope scope;
    if (nativeGone) hwnd = None;
    ExApp::addCollectWindow(this);

    ExMsg em(handle, WM_DESTROY, 0, reinterpret_cast<int64>(this));
    ExCbInfo cbinfo(Ex_CbFilter, 0U, &em);
    if ((invokeFilter(&cbinfo) & Ex_Break) == 0U) {
        (void)invokeHandler(&cbinfo(Ex_CbHandler));
    }
    hwnd = None;
    if (ExApp::mainWnd == this) {
        ExApp::mainWnd = nullptr; // stop timer/flush/input exlib proc
        ExQuitMainLoop();
    }
#endif // __linux__
}

#ifdef WIN32
static bool setFrameStyle(HWND handle, int index, DWORD value) {
    SetLastError(ERROR_SUCCESS);
    return SetWindowLongW(handle, index, static_cast<LONG>(value)) != 0 ||
           GetLastError() == ERROR_SUCCESS;
}
#endif

#ifdef CONF_X11
// A new window supplies its initial state before mapping. Once managed, the
// window manager owns _NET_WM_STATE and receives an ADD request, never TOGGLE.
static bool requestFullScreen(Window handle, bool managed) {
    const auto& x11 = ExApp::x11;
    const Atom state = XInternAtom(x11.display, "_NET_WM_STATE", False);
    const Atom full = XInternAtom(x11.display, "_NET_WM_STATE_FULLSCREEN", False);
    if (!managed) {
        XChangeProperty(x11.display, handle, state, XA_ATOM, 32, PropModeAppend,
                        reinterpret_cast<const unsigned char*>(&full), 1);
        return true;
    }
    XEvent event{};
    event.xclient.type = ClientMessage;
    event.xclient.display = x11.display;
    event.xclient.window = handle;
    event.xclient.message_type = state;
    event.xclient.format = 32;
    event.xclient.data.l[0] = 1; // _NET_WM_STATE_ADD
    event.xclient.data.l[1] = static_cast<long>(full);
    event.xclient.data.l[3] = 1; // application
    return XSendEvent(x11.display, x11.root, False,
                      SubstructureRedirectMask | SubstructureNotifyMask, &event) != 0;
}
#endif

bool ExWindow::showFullScreen(ulong type, ...) {
    if (getFlags(Ex_Destroyed)) {
        return false;
    }
    const HWND handle = hwnd;
    const ExWindow* const owner = handle != None ? exWndProcMap.search(handle) : nullptr;
    if (owner && owner != this) {
        return false;
    }
#if defined(WIN32) || defined(CONF_X11)
    if (handle != None && !owner) {
        return false;
    }
#endif
#ifdef WIN32
    (void)type; // Reserved, as in the Linux showWindow overload.
    const HMONITOR monitor = handle ? MonitorFromWindow(handle, MONITOR_DEFAULTTONEAREST)
                                    : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!monitor || !GetMonitorInfoW(monitor, &info) ||
        (handle && (GetMenu(handle) || (GetWindowLongW(handle, GWL_STYLE) & WS_CHILD)))) {
        return false;
    }
    const RECT& bounds = info.rcMonitor;
    const ExSize size(bounds.right - bounds.left, bounds.bottom - bounds.top);
#elif defined(CONF_X11)
    const auto& x11 = ExApp::x11;
    XWindowAttributes root{};
    if (!x11.display || !x11.root || !XGetWindowAttributes(x11.display, x11.root, &root)) {
        return false;
    }
    const ExSize size(root.width, root.height);
#else
    // fb0 has no window manager. The application supplies logical pixels after rotation.
    const ExSize size = ExApp::smSize.empty() ? area.u.sz : ExApp::smSize;
#endif
    if (size.empty() || size.w > (INT32_MAX - 31) / 32 || size.w > INT32_MAX / 4 / size.h) {
        return false;
    }
    ExCanvas* allocated = nullptr;
    if (!canvas) {
        std::unique_ptr<ExCanvas> buffer(new (std::nothrow) ExCanvas);
        if (!buffer || !buffer->init(size.w, size.h)) {
            return false;
        }
        allocated = buffer.release();
        canvas = allocated;
    } else if (!exPrepareFullScreenCanvas(*canvas, size)) {
        return false;
    }
    const auto alive = lifetime();
    if (!owner) {
        // WM_CREATE handlers arrange children using the initial client dimensions.
        const ExRect previous = area;
        setArea(ExRect(0, 0, size.w, size.h));
        fullScreen = true;
#ifdef WIN32
        const bool shown = showWindow(0, WS_POPUP, bounds.left, bounds.top);
#else
        const bool shown = showWindow(type, 0, 0);
#endif
        if (!shown && !alive.expired() && hwnd == None) {
            fullScreen = false;
            setArea(previous);
            if (allocated && canvas == allocated) {
                delete canvas;
                canvas = nullptr;
            }
        }
        return shown && !alive.expired();
    }

#ifdef WIN32
    if (IsIconic(handle) || IsZoomed(handle)) {
        (void)ShowWindow(handle, SW_RESTORE);
        if (alive.expired() || hwnd != handle) {
            return false;
        }
    }
    const DWORD style = GetWindowLongW(handle, GWL_STYLE);
    const DWORD extended = GetWindowLongW(handle, GWL_EXSTYLE);
    const DWORD popup = (style & ~(WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL)) | WS_POPUP;
    const DWORD plain = extended & ~(WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE |
                                     WS_EX_DLGMODALFRAME | WS_EX_STATICEDGE);
    if (!setFrameStyle(handle, GWL_STYLE, popup)) {
        return false;
    }
    if (!setFrameStyle(handle, GWL_EXSTYLE, plain)) {
        (void)setFrameStyle(handle, GWL_STYLE, style);
        return false;
    }
    const bool previous = fullScreen;
    fullScreen = true;
    if (!SetWindowPos(handle, HWND_TOP, bounds.left, bounds.top, size.w, size.h,
                      SWP_FRAMECHANGED | SWP_SHOWWINDOW)) {
        if (!alive.expired() && hwnd == handle) {
            fullScreen = previous;
            (void)setFrameStyle(handle, GWL_STYLE, style);
            (void)setFrameStyle(handle, GWL_EXSTYLE, extended);
        }
        return false;
    }
    if (alive.expired() || hwnd != handle) {
        return false;
    }
    dwStyle = popup;
    dwExStyle = plain;
    return UpdateWindow(handle) != FALSE && !alive.expired();
#else
#ifdef CONF_X11
    XWindowAttributes attr{};
    if (!XGetWindowAttributes(x11.display, handle, &attr)) {
        return false;
    }
    if (!fullScreen && !(root.all_event_masks & SubstructureRedirectMask)) {
        (void)requestFullScreen(handle, false);
    }
    XSelectInput(x11.display, handle, attr.your_event_mask & ~ResizeRedirectMask);
    XSetWindowBorderWidth(x11.display, handle, 0);
    XMoveResizeWindow(x11.display, handle, 0, 0, size.w, size.h);
#endif
    const bool previous = fullScreen;
    fullScreen = true;
    if (area.u.sz != size) {
        // Discard an ordinary window's pending initial size before switching modes.
        (void)exMsgList.filter(WM_SIZE, WM_SIZE, handle);
        ExMsg resized(handle, WM_SIZE);
        resized.sz = size;
        (void)DefWndProc(resized);
        if (alive.expired() || hwnd != handle) return false;
        if (area.u.sz != size || !canvas || !canvas->covers(ExBox(0, 0, size.w, size.h))) {
            fullScreen = previous;
            return false;
        }
    }
    return !alive.expired() && hwnd == handle && showWindow();
#endif
}

bool ExWindow::setTitle(const std::string& title) {
    if (hwnd == None || getFlags(Ex_Destroyed) || title.find('\0') != std::string::npos) {
        return false;
    }
#ifdef WIN32
    wchar_t text[512];
    if (title.size() < 512) {
        if (!title.empty() && !mbs2wcs(text, 512, title.c_str(), -1, CP_UTF8))
            return false;
        return SetWindowTextW(hwnd, title.empty() ? L"" : text) != FALSE;
    }
    std::wstring wide;
    return exUtf8ToWide(title, wide) && SetWindowTextW(hwnd, wide.c_str()) != FALSE;
#elif defined(CONF_X11)
    Display* const display = ExApp::x11.display;
    if (!display || !exValidUtf8(title)) {
        return false;
    }
    const Atom netName = XInternAtom(display, "_NET_WM_NAME", False);
    const Atom encoding = XInternAtom(display, "UTF8_STRING", False);
    std::string storage = title;
    char* text = storage.data();
    XTextProperty utf8{reinterpret_cast<unsigned char*>(text), encoding, 8, title.size()};
    XSetTextProperty(display, hwnd, &utf8, netName);
    // Legacy WMs expect STRING or COMPOUND_TEXT. Keep UTF-8 when the locale
    // cannot represent the entire title.
    XTextProperty legacy{};
    const int result = Xutf8TextListToTextProperty(display, &text, 1, XStdICCTextStyle, &legacy);
    XSetWMName(display, hwnd, result == Success ? &legacy : &utf8);
    if (legacy.value) XFree(legacy.value);
    XFlush(display);
    return true;
#else
    return false;
#endif
}

#ifdef WIN32
bool ExWindow::showWindow(DWORD dwExStyle, DWORD dwStyle, int32 x, int32 y) {
    this->dwExStyle = dwExStyle;
    this->dwStyle = dwStyle;
    flags |= Ex_Rebuild;

    RECT frame{0, 0, area.w, area.h};
    if (!AdjustWindowRectEx(&frame, dwStyle, FALSE, dwExStyle)) {
        return false;
    }
    const ExCPUTF8 className(getClassName());
    std::wstring title;
    if (!exUtf8ToWide(name ? name : "", title)) {
        return false;
    }
    const HWND created = CreateWindowExW(dwExStyle, className.wcs, title.c_str(), dwStyle, x, y,
                                         frame.right - frame.left, frame.bottom - frame.top,
                                         nullptr, nullptr, ExApp::hInstance, this);
    return created && hwnd == created && showWindow();
}

bool ExWindow::showWindow() {
    if (!hwnd) {
        return false;
    }
    // ShowWindow reports the previous visibility, including false on first show.
    (void)ShowWindow(hwnd, (dwStyle & WS_CHILD) ? SW_SHOW : SW_SHOWNORMAL);
    return hwnd && UpdateWindow(hwnd) != FALSE;
}

bool ExWindow::hideWindow() {
    bool r = false;
    if (hwnd != nullptr) {
        r = ShowWindow(hwnd, SW_HIDE);
    }
    return r;
}
#endif

#ifdef __linux__
bool ExWindow::showWindow(ulong type, int32 x, int32 y) {
    return showWindow(type, x, y, true);
}

bool ExWindow::showWindow(ulong type, int32 x, int32 y, bool legacyResize) {
#ifdef CONF_X11
    ExApp::EnvX11& x11 = ExApp::x11;

    int64 event_mask = 0;
    event_mask |= KeyPressMask | KeyReleaseMask;
    event_mask |= ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
    event_mask |= EnterWindowMask | LeaveWindowMask | FocusChangeMask;
    event_mask |= ExposureMask | StructureNotifyMask;
    if (legacyResize && !fullScreen) {
        event_mask |= ResizeRedirectMask;
    }
    // event_mask |= SubstructureNotifyMask;

    uint64 value_mask = 0;
    value_mask |= CWBackPixmap | CWBackPixel;
    value_mask |= CWBorderPixel | CWBackingStore;
    value_mask |= CWEventMask;
    // value_mask |= CWColormap; // only if 8-bpp mode

    // create parent window
    XSetWindowAttributes attr;
    attr.background_pixmap = None; //ParentRelative;
    attr.background_pixel = BlackPixel(x11.display, 0);
    //attr.border_pixmap = CopyFromParent;
    attr.border_pixel = WhitePixel(x11.display, 0);
    //attr.bit_gravity = ForgetGravity;
    //attr.win_gravity = NorthWestGravity;
    attr.backing_store = Always; //NotUseful;
    //attr.backing_planes = All ones;
    //attr.backing_pixel = zero;
    //attr.save_under = False;
    attr.event_mask = event_mask;
    //attr.do_not_propagate_mask = empty set;
    //attr.override_redirect = False;
    attr.colormap = CopyFromParent;
    //attr.cursor = None;
    hwnd = XCreateWindow(x11.display, x11.root,
        x, y, this->area.w, this->area.h, fullScreen ? 0 : 2, x11.depth,
        InputOutput, x11.visual, value_mask, &attr);

    if (fullScreen) {
        (void)requestFullScreen(hwnd, false);
    }
    // WM_PROTOCOLS is the property name. Only advertise implemented protocols.
    Atom protocols[] = { x11.wm_atom[ExApp::WM_DELETE_WINDOW], x11.wm_atom[ExApp::WM_TAKE_FOCUS] };
    XSetWMProtocols(x11.display, hwnd, protocols, 2);
    (void)setTitle(name ? name : "");
#else
    // The framebuffer has no native window ID. Preserve explicit handles.
    if (hwnd == None) {
        hwnd = reinterpret_cast<HWND>(this);
    }
#endif
    (void)exWndProcMap.attach(hwnd, this);

    const auto alive = lifetime();
    ExMsg em(hwnd, WM_CREATE, 0, reinterpret_cast<int64>(this));
    ExCbInfo cbinfo(Ex_CbFilter, 0U, &em);
    if ((invokeFilter(&cbinfo) & Ex_Break) == 0U && !alive.expired()) {
        (void)invokeHandler(&cbinfo(Ex_CbHandler));
    }
    if (alive.expired()) {
        return false; // a creation callback destroyed the window
    }
#ifdef CONF_X11
    if (!legacyResize) {
        return showWindow(); // WM_SIZE would apply the legacy minimum to the host canvas.
    }
#endif
    ExMsg size(hwnd, WM_SIZE);
    size.sz = area.u.sz;
    if (!ExPostMessage(size, alive)) {
        // Leave no registered handle behind if the initial size cannot be queued.
        (void)exWndProcMap.detach(hwnd);
#ifdef CONF_X11
        (void)XDestroyWindow(x11.display, hwnd);
#endif
        hwnd = None;
        return false;
    }
    return showWindow();
}

bool ExWindow::showWindow() {
#ifdef CONF_X11
    ExApp::EnvX11& x11 = ExApp::x11;
    if (fullScreen) {
        XMapRaised(x11.display, hwnd);
        // A manager can clear the state on unmap. Send ADD after the map request.
        const bool requested = requestFullScreen(hwnd, true);
        XFlush(x11.display);
        return requested;
    } else {
        XMapWindow(x11.display, hwnd);
    }
#endif
    return true;
}

bool ExWindow::hideWindow() {
#ifdef CONF_X11
    if (!ExApp::x11.display || hwnd == None) {
        return false;
    }
    XUnmapWindow(ExApp::x11.display, hwnd);
    XFlush(ExApp::x11.display);
#endif
    return true;
}
#endif // __linux__

ExWidget* ExWindow::giveFocus(ExWidget* newFocus) {
    if (newFocus == wgtFocused) {
        return wgtFocused;
    }
    const auto canFocus = [this](const ExWidget* w) {
        return !w->getFlags(Ex_Blocked | Ex_Destroyed) && w->isVisible() && w->getWindow() == this;
    };
    if (newFocus && !canFocus(newFocus)) {
        return wgtFocused;
    }

    // A listener may destroy or move any member of either path.
    struct Node {
        ExWidget* widget;
        ExWeakLife alive;
    };
    // Nested focus changes reserve disjoint slices. Refuse an overlong path
    // before changing focus and release all borrowed life tokens on return.
    static thread_local std::array<Node, 256> nodes{};
    static thread_local size_t used = 0;
    struct Path {
        const size_t first = used;
        size_t count = 0;
        ~Path() {
            while (used > first) nodes[--used] = {};
        }
        size_t size() const noexcept { return count; }
        const Node* begin() const noexcept { return nodes.data() + first; }
        const Node* end() const noexcept { return begin() + count; }
        const Node& operator[](size_t index) const noexcept { return begin()[index]; }
    };
    const auto capture = [](Path& path, ExWidget* w, bool focusedOnly) {
        for (; w; w = w->parent) {
            // A nested request must not notify the same losing widget twice.
            if (!focusedOnly || w->getFlags(Ex_Focused)) {
                if (used == nodes.size()) return false;
                nodes[used++] = {w, w->lifetime()};
                ++path.count;
            }
            if (w->isClassDisjoint()) break;
        }
        return true;
    };
    ExWidget* const previous = wgtFocused;
    Path lost;
    if (!capture(lost, previous, true)) {
        dprint1("WARN ExWindow::giveFocus path full (%zu)\n", used);
        return wgtFocused;
    }
    Path got;
    if (!capture(got, newFocus, false)) {
        dprint1("WARN ExWindow::giveFocus path full (%zu)\n", used);
        return wgtFocused;
    }
    const uint32 revision = ++focusRevision;
    size_t leave = lost.size(), enter = got.size();
    while (leave && enter && lost[leave - 1].widget == got[enter - 1].widget) {
        --leave;
        --enter;
    }
    if (newFocus && enter == 0) {
        enter = 1; // the parent itself becomes the focus target
    }

    const auto mark = [](ExWidget* w, bool focused) {
        w->setFlags(Ex_Focused, focused ? Ex_Focused : Ex_BitFalse);
        if (w->getFlags(Ex_FocusRender)) {
            w->damage();
        }
    };
    for (size_t i = 0; i < leave; ++i) {
        mark(lost[i].widget, false);
    }

    ExCbInfo cbinfo(Ex_CbLostFocus, 0, nullptr, newFocus);
    for (size_t i = 0; i < leave; ++i) {
        if (!lost[i].alive.expired()) {
            cbinfo.subtype = lost[i].widget == previous ? 1 : 0;
            lost[i].widget->invokeListener(Ex_CbLostFocus, &cbinfo);
        }
        if (revision != focusRevision || (wgtFocused && wgtFocused != previous)) {
            return wgtFocused; // a listener moved or explicitly cleared focus
        }
    }

    // Never restore a target that a lost-focus listener removed or reparented.
    ExWidget* current = newFocus;
    for (const auto& node : got) {
        if (node.alive.expired() || node.widget != current || !current->isFlagVisible() ||
            (current == newFocus && current->getFlags(Ex_Blocked))) {
            wgtFocused = nullptr;
            for (size_t i = leave; i < lost.size(); ++i) {
                if (!lost[i].alive.expired()) {
                    mark(lost[i].widget, false);
                }
            }
            return nullptr;
        }
        current = current->parent;
    }

    wgtFocused = newFocus;
    for (size_t i = enter; i > 0; --i) {
        mark(got[i - 1].widget, true);
    }
    cbinfo.type = Ex_CbGotFocus;
    for (size_t i = enter; i > 0 && revision == focusRevision && wgtFocused == newFocus; --i) {
        const Node& node = got[i - 1];
        if (!node.alive.expired()) {
            cbinfo.subtype = i == 1 ? 1 : 0;
            node.widget->invokeListener(Ex_CbGotFocus, &cbinfo);
        }
    }
    return wgtFocused;
}

ExWidget* ExWindow::moveFocus(uint32 dir) { // sample
    if (wgtFocused == nullptr) {
        if (dir == Ex_DirUp || dir == Ex_DirLeft) {
            return giveFocus(this);
        }
        return giveFocus(last());
    }
    switch (dir) {
        case Ex_DirUp: {
            if (wgtFocused->broPrev && wgtFocused->broPrev != wgtFocused) {
                return giveFocus(wgtFocused->broPrev);
            }
            break;
        }
        case Ex_DirDown: {
            if (wgtFocused->broNext && wgtFocused->broNext != wgtFocused) {
                return giveFocus(wgtFocused->broNext);
            }
            break;
        }
        case Ex_DirLeft: {
            if (wgtFocused->parent) {
                return giveFocus(wgtFocused->parent);
            }
            break;
        }
        case Ex_DirRight: {
            if (wgtFocused->childHead) {
                return giveFocus(wgtFocused->childHead);
            }
            break;
        }
    }
    return wgtFocused;
}

uint32 ExWindow::render() {
    if (!canvas) return 1U;
    ExRender::render(canvas, this);
    return canvas->frameFailed() ? 1U : 0U;
}

uint32 ExWindow::render(ExRegion& painted) {
    if (!canvas) {
        painted.setEmpty();
        return 1U;
    }
    ExRender::render(canvas, this, &painted);
    return canvas->frameFailed() ? 1U : 0U;
}

uint32 ExWindow::flush() {
    exassert(canvas != nullptr);
    flushFunc(this, &canvas->update);
    //canvas->update.setEmpty();
    return 0;
}

uint32 ExWindow::paint() {
    exassert(canvas != nullptr);
    paintFunc(this, &canvas->update);
    //canvas->update.setEmpty();
    return 0;
}

#define GDICLIP_FLUSH
#define GDICLIP_PAINT

void ExWindow::onExFlush(ExWindow* window, const ExRegion* updateRgn) {
#ifdef WIN32
    // Drawing consumes updateRgn, which aliases canvas->update.
    ExRegion painted;
    if (render(painted) || painted.empty() || !(hwnd && canvas))
        return;

    HDC hdc = GetDC(hwnd);
#ifdef GDICLIP_FLUSH
    HRGN hrgn = ExRegionToGdi(hdc, &painted);
#endif
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(BITMAPINFO));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = canvas->fbo.bpl / 4; // DIB row pitch, including padding
    bmi.bmiHeader.biHeight = -canvas->fbo.height;
    bmi.bmiHeader.biPlanes = 1;/*planes=1*/
    bmi.bmiHeader.biBitCount = canvas->fbo.bpp;/*16,24,32*/
    bmi.bmiHeader.biCompression = BI_RGB;/*BI_RGB,BI_ALPHABITFIELDS*/
    bmi.bmiHeader.biSizeImage = 0; // This may be set to zero for BI_RGB bitmaps
    SetDIBitsToDevice(hdc, 0, 0, canvas->fbo.width, canvas->fbo.height,
                      0, 0, 0, canvas->fbo.height, canvas->fbo.bits, &bmi, DIB_RGB_COLORS);
#ifdef GDICLIP_FLUSH
    SelectClipRgn(hdc, nullptr);
    DeleteObject(hrgn);
#endif
    ReleaseDC(hwnd, hdc);
#if 1
    ValidateRect(hwnd, nullptr);
#else
    RECT clip;
    clip.left = updateRgn->extent.l;
    clip.top = updateRgn->extent.t;
    clip.right = updateRgn->extent.r;
    clip.bottom = updateRgn->extent.b;
    ValidateRect(hwnd, &clip);
#endif
#endif // WIN32
}

void ExWindow::onWmPaint(ExWindow* window, const ExRegion* updateRgn) {
#ifdef WIN32
    const bool complete = render() == 0;

    exassert(hwnd && canvas);

    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    if (!complete) {
        EndPaint(hwnd, &ps);
        return;
    }
#ifdef GDICLIP_PAINT
    RECT* clip = &ps.rcPaint;
    HRGN hrgn = CreateRectRgnIndirect(clip);
    SelectClipRgn(hdc, hrgn);
    // rcPaint : Specifies a RECT structure that specifies the upper left and lower right corners
    //           of the rectangle in which the painting is requested.
    logdraw("[0x%p] WM_PAINT hdc=0x%p x=%d y=%d w=%d h=%d\n",
            hwnd, hdc, clip->left, clip->top, clip->right - clip->left, clip->bottom - clip->top);
#endif

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(BITMAPINFO));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = canvas->fbo.bpl / 4; // DIB row pitch, including padding
    bmi.bmiHeader.biHeight = -canvas->fbo.height;
    bmi.bmiHeader.biPlanes = 1;/*planes=1*/
    bmi.bmiHeader.biBitCount = canvas->fbo.bpp;/*16,24,32*/
    bmi.bmiHeader.biCompression = BI_RGB;/*BI_RGB,BI_ALPHABITFIELDS*/
    bmi.bmiHeader.biSizeImage = 0; // This may be set to zero for BI_RGB bitmaps
    SetDIBitsToDevice(hdc, 0, 0, canvas->fbo.width, canvas->fbo.height,
                      0, 0, 0, canvas->fbo.height, canvas->fbo.bits, &bmi, DIB_RGB_COLORS);

#ifdef GDICLIP_PAINT
    SelectClipRgn(hdc, nullptr);
    DeleteObject(hrgn);
#endif
    EndPaint(hwnd, &ps);
#endif // WIN32
}

uint32 ExWindow::onRepeatBut(ExTimer* timer, ExCbInfo* cbinfo) {
    if (wgtPressed &&
        wgtPressed == wgtEntered && ++ExApp::butRepeatCnt() > 0) {
        if (!wgtPressed->listenerList.empty()) {
            ExMsg snapshot = repeatMsg;
            ExCbInfo repeat = *cbinfo;
            repeat.exmsg = &snapshot;
            repeat.set(Ex_CbButRepeat, ExApp::butRepeatCnt());
            return wgtPressed->invokeListener(Ex_CbActivate, &repeat);
        }
    }
    return Ex_Continue;
}

uint32 ExWindow::onRepeatKey(ExTimer* timer, ExCbInfo* cbinfo) {
    // tbd
    return Ex_Continue;
}

#ifdef WIN32
ATOM // static
ExWindow::initClass(HINSTANCE hInstance) {
    static ATOM wcid = 0;

    if (wcid == 0) {
        const ExCPUTF8 className(getClassName());
        WNDCLASSW wc;
        wc.style = /*CS_DBLCLKS | */CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = &DefWndProc;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        wc.hInstance = hInstance;
        wc.hIcon = 0;//LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APPWGT));
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = 0;//(HBRUSH)GetStockObject(HOLLOW_BRUSH);
        wc.lpszMenuName = 0;//MAKEINTRESOURCE(IDC_APPDEMO);
        wc.lpszClassName = className.wcs;
        wcid = RegisterClassW(&wc);
        dprint("initClass(0x%p) wcid=0x%x\n", hInstance, static_cast<unsigned>(wcid));
    }
    return wcid;
}
#endif // WIN32

ExDrawFunc exDrawFuncTrap;
