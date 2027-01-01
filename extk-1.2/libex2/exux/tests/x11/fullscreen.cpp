/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extk2.h>
#include <exwproc.h>
#include <X11/Xatom.h>
#include <algorithm>
#include <cassert>
#include <chrono>
#include <thread>

namespace {
struct Watch final : ExWatch {
    Watch() : ExWatch("fullscreen") {
        assert(evWake.init());
        exWatchDisp = this;
    }
    ~Watch() override { exWatchDisp = nullptr; }
};

bool coversScreen(Window handle, const ExSize& size)
{
    const auto& x11 = ExApp::x11;
    XWindowAttributes attr{};
    assert(XGetWindowAttributes(x11.display, handle, &attr));
    if (attr.map_state != IsViewable || attr.border_width != 0 ||
        (attr.your_event_mask & ResizeRedirectMask) || !size.equal(attr.width, attr.height)) {
        return false;
    }
    int x, y;
    Window child;
    assert(XTranslateCoordinates(x11.display, handle, x11.root, 0, 0, &x, &y, &child));
    if (x || y) {
        return false;
    }
    const Atom state = XInternAtom(x11.display, "_NET_WM_STATE", False);
    const Atom full = XInternAtom(x11.display, "_NET_WM_STATE_FULLSCREEN", False);
    Atom type;
    int format;
    unsigned long count, extra;
    unsigned char* data = nullptr;
    assert(XGetWindowProperty(x11.display, handle, state, 0, 64, False, XA_ATOM,
                              &type, &format, &count, &extra, &data) == Success);
    const auto* atoms = reinterpret_cast<const Atom*>(data);
    const bool active = type == XA_ATOM && format == 32 && atoms &&
                        std::count(atoms, atoms + count, full) == 1;
    if (data) {
        XFree(data);
    }
    return active;
}

void checkWindow(bool startWindowed)
{
    const auto& x11 = ExApp::x11;
    const ExSize screen(DisplayWidth(x11.display, x11.screen), DisplayHeight(x11.display, x11.screen));
    ExWindow window;
    assert(!window.showFullScreen());
    window.init("fullscreen", 180, 100);
    int created = 0;
    window.addFilter([](void* data, ExWindow*, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_CREATE) {
            ++*static_cast<int*>(data);
        }
        return Ex_Continue;
    }, &created);
    if (startWindowed) {
        assert(window.showWindow(0UL, 12, 24));
        assert(!window.isFullScreen());
    }
    const Window initial = window.getHwnd();
    assert(window.showFullScreen(0UL));
    const Window handle = window.getHwnd();
    assert(handle != None && (!startWindowed || handle == initial));
    assert(window.showFullScreen());
    ExMsg message;
    while (exMsgList.getMessage(message)) {
        (void)DefWndProc(message);
    }
    for (int pass = 0; pass < 2; ++pass) {
        // A window manager may respond after the X server has mapped the window.
        for (int i = 0; i < 100 && !coversScreen(handle, screen); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        assert(coversScreen(handle, screen));
        assert(created == 1 && window.isFullScreen() && window.getHwnd() == handle);
        assert(window.area.u.sz == screen && window.canvas);
        assert(screen.equal(window.canvas->fbo.width, window.canvas->fbo.height));
        if (pass == 0) {
            assert(window.hideWindow());
            XWindowAttributes attr{};
            assert(XGetWindowAttributes(x11.display, handle, &attr) && attr.map_state == IsUnmapped);
            assert(window.showFullScreen());
        }
    }
    window.destroy();
    assert(!window.isFullScreen() && !window.showFullScreen() && !exWndProcMap.search(handle));
    ExApp::collect();
}
}

int main()
{
    Watch watch;
    assert(ExApp::initX11(&watch));
    {
        uint32 pixels[16]{};
        ExWindow window;
        window.init("fixed", 4, 4);
        window.canvas = new ExCanvas;
        assert(window.canvas->init(4, 4, {pixels, sizeof(pixels)}));
        assert(!window.showFullScreen() && !window.isFullScreen() && window.getHwnd() == None);
        assert(window.area.u.sz.equal(4, 4) && window.canvas->isReady());
        window.destroy();
        ExApp::collect();
    }
    checkWindow(false);
    checkWindow(true);
    assert(ExApp::finiX11(&watch));
}
