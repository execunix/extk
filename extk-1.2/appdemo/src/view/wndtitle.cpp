/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "osal/osal.h"
#include "wndmain.h"

#if defined(WIN32) || defined(CONF_X11)
#include <algorithm>
#ifdef CONF_X11
#include <X11/Xatom.h>
#endif

namespace {

#ifdef WIN32
bool canMove(HWND window) {
    return !IsIconic(window) && !IsZoomed(window);
}

void moveWindow(HWND window, const ExPoint& delta) {
    RECT rect{};
    if (GetWindowRect(window, &rect))
        SetWindowPos(window, nullptr, rect.left + delta.x, rect.top + delta.y, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}
#else
bool canMove(Window window) {
    Display* const display = ExApp::x11.display;
    const Atom state = XInternAtom(display, "_NET_WM_STATE", False);
    Atom type;
    int format;
    unsigned long count, remaining;
    unsigned char* data = nullptr;
    if (XGetWindowProperty(display, window, state, 0, 32, False, XA_ATOM,
                           &type, &format, &count, &remaining, &data) != Success)
        return false;
    bool normal = true;
    if (type == XA_ATOM && format == 32 && count) {
        const Atom* states = reinterpret_cast<const Atom*>(data);
        for (const char* name : {"_NET_WM_STATE_MAXIMIZED_HORZ", "_NET_WM_STATE_MAXIMIZED_VERT",
                                 "_NET_WM_STATE_FULLSCREEN"}) {
            if (std::find(states, states + count, XInternAtom(display, name, False)) != states + count)
                normal = false;
        }
    }
    XFree(data);
    return normal;
}

// XMoveWindow uses the outer frame origin. The input point is client-relative.
bool dragOffset(Window window, const ExPoint& point, ExPoint& offset) {
    const auto& x11 = ExApp::x11;
    Window frame, child;
    int x, y;
    XWindowAttributes attr{};
    if (!XTranslateCoordinates(x11.display, window, x11.root, point.x, point.y, &x, &y, &frame) ||
        !frame || !XGetWindowAttributes(x11.display, frame, &attr) ||
        !XTranslateCoordinates(x11.display, x11.root, frame, x, y, &offset.x, &offset.y, &child))
        return false;
    offset += ExPoint(attr.border_width);
    return true;
}

void moveWindow(Window window, const ExPoint& offset) {
    const auto& x11 = ExApp::x11;
    Window root, child;
    int x, y, localX, localY;
    unsigned int mask;
    // Motion events queued before a move may still have the old local origin.
    if (XQueryPointer(x11.display, window, &root, &child, &x, &y, &localX, &localY, &mask)) {
        XMoveWindow(x11.display, window, x - offset.x, y - offset.y);
        XFlush(x11.display);
    }
}
#endif

} // namespace

uint32 WndMain::onTitle(ExWidget* widget, ExCbInfo* cbinfo) {
    const ExMsg* const msg = cbinfo->exmsg;
    if (!msg) return Ex_Continue;
    if (cbinfo->type == Ex_CbPtrLeave) titleClicked = false;
    if (cbinfo->type != Ex_CbButPress && getCapture() != widget) return Ex_Continue;

    // ExMsg carries the native input timestamp in milliseconds on both desktops.
#ifdef WIN32
    const uint32 interval = GetDoubleClickTime();
    const int dx = GetSystemMetrics(SM_CXDRAG), dy = GetSystemMetrics(SM_CYDRAG);
#else
    constexpr uint32 interval = 400;
    constexpr int dx = 4, dy = 4;
#endif
    const ExPoint delta = msg->pt - titlePress;
    const bool moved = std::abs(delta.x) >= dx || std::abs(delta.y) >= dy;
    if (cbinfo->type == Ex_CbButPress) {
        if (wgtSetup.isFlagVisible() || !canMove(hwnd)) {
            titleClicked = false;
            return Ex_Continue;
        }
#ifdef CONF_X11
        if (!dragOffset(hwnd, msg->pt, titleOffset)) {
            titleClicked = false;
            return Ex_Continue;
        }
#endif
        titleClicked = titleClicked && !moved && msg->time - titlePressTime <= interval;
        titlePress = msg->pt;
        titlePressTime = msg->time;
        titleDragging = false;
        setCapture(widget);
    } else if (cbinfo->type == Ex_CbPtrMove && (titleDragging || moved)) {
        titleDragging = true;
        titleClicked = false;
#ifdef WIN32
        moveWindow(hwnd, delta);
#else
        moveWindow(hwnd, titleOffset);
#endif
    } else if (cbinfo->type == Ex_CbButRelease) {
        setCapture(nullptr);
        if (titleDragging || moved || (msg->flag & Ex_PtrCancelled) ||
            msg->time - titlePressTime > interval || getSelectable(msg->pt) != widget) {
            titleClicked = false;
        } else if (titleClicked) {
            titleClicked = false;
            toggleBorder();
        } else {
            titleClicked = true;
        }
    }
    return Ex_Continue;
}

void WndMain::toggleBorder() {
#ifdef WIN32
    const DWORD style = GetWindowLongW(hwnd, GWL_STYLE);
    const DWORD extended = GetWindowLongW(hwnd, GWL_EXSTYLE);
    const bool show = (style & WS_POPUP) != 0;
    const DWORD next = show ? (style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW
                            : (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP;
    RECT frame{};
    POINT origin{};
    if (!GetClientRect(hwnd, &frame) || !ClientToScreen(hwnd, &origin) ||
        !AdjustWindowRectEx(&frame, next, FALSE, extended)) return;
    OffsetRect(&frame, origin.x, origin.y);
    const LONG width = frame.right - frame.left, height = frame.bottom - frame.top;
    MONITORINFO monitor{};
    monitor.cbSize = sizeof(monitor);
    if (show && GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor)) {
        const RECT& work = monitor.rcWork;
        frame.left = std::clamp(frame.left, work.left, std::max(work.left, work.right - width));
        frame.top = std::clamp(frame.top, work.top, std::max(work.top, work.bottom - height));
    }
    SetLastError(ERROR_SUCCESS);
    if (!SetWindowLongW(hwnd, GWL_STYLE, static_cast<LONG>(next)) &&
        GetLastError() != ERROR_SUCCESS) return;
    if (!SetWindowPos(hwnd, nullptr, frame.left, frame.top, width, height,
                      SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE)) {
        SetWindowLongW(hwnd, GWL_STYLE, static_cast<LONG>(style));
        return;
    }
    dwStyle = next;
    dwExStyle = GetWindowLongW(hwnd, GWL_EXSTYLE);
#else
    Display* const display = ExApp::x11.display;
    XWindowAttributes attr{};
    if (!XGetWindowAttributes(display, hwnd, &attr)) return;
    // The manager draws its decorations separately from the X server border.
    // Explicitly restore MWM_DECOR_ALL; removing the property can leave it hidden.
    const Atom motif = XInternAtom(display, "_MOTIF_WM_HINTS", False);
    const unsigned long hints[5] = {2, 0, borderHidden ? 1UL : 0UL, 0, 0};
    XChangeProperty(display, hwnd, motif, motif, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char*>(hints), 5);
    if (!borderHidden) savedBorder = attr.border_width;
    if (savedBorder) {
        const int border = borderHidden ? savedBorder : 0;
        const int shift = attr.border_width - border;
        XSetWindowBorderWidth(display, hwnd, border);
        XMoveWindow(display, hwnd, attr.x + shift, attr.y + shift);
    }
    borderHidden = !borderHidden;
    XFlush(display);
#endif
    damage();
}
#endif
