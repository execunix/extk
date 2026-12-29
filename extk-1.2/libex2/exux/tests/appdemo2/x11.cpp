/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "osal/osal.h"
#include <exapp.h>
#include "watch.h"
#include <X11/keysym.h>
#include <cassert>

extern "C" int __wrap_main()
{
    auto& watch = demo2::gWatchGui;
    assert(ExInitProcess(&watch));
    assert(static_cast<ExWatch&>(watch).init(8, 0));
    assert(watch.enter() && ExApp::initX11(&watch));
    ExWindow win;
    win.init("demo", 640, 480);
    auto* const display = ExApp::x11.display;
    const auto handle = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 640, 480, 0, 0, 0);
    win.setHwnd(handle);
    ExApp::mainWnd = &win;
    const auto capacity = exMsgList.capacity();
    for (const size_t spare : {0U, 1U, 2U, 3U, 4U}) {
        exMsgList.clear();
        for (size_t i = spare; i < capacity; ++i) assert(ExPostMessage(ExMsg(handle, WM_APP)));
        // Prepend in reverse order. The space key translates to two messages.
        XEvent key{};
        key.xkey.type = KeyPress;
        key.xkey.display = display;
        key.xkey.window = handle;
        key.xkey.keycode = XKeysymToKeycode(display, XK_space);
        XPutBackEvent(display, &key);
        for (const int type : {ButtonRelease, ButtonPress}) {
            XEvent button{};
            button.xbutton.type = type;
            button.xbutton.window = handle;
            button.xbutton.display = display;
            button.xbutton.button = Button1;
            button.xbutton.time = 123;
            XPutBackEvent(display, &button);
        }
        watch.drainBufferedX11Events();
        ExMsg msg;
        for (size_t i = spare; i < capacity; ++i) {
            assert(exMsgList.getMessage(msg) && msg.message == WM_APP);
        }
        // No further socket notification, even for a partially posted key.
        watch.drainBufferedX11Events();
        assert(exMsgList.getMessage(msg) && msg.message == WM_LBUTTONDOWN && msg.time == 123);
        assert(exMsgList.getMessage(msg) && msg.message == WM_LBUTTONUP && msg.time == 123);
        assert(exMsgList.getMessage(msg) && msg.message == WM_KEYDOWN && msg.wParam == VK_SPACE);
        assert(exMsgList.getMessage(msg) && msg.message == WM_CHAR && msg.wParam == ' ');
        assert(exMsgList.empty());
    }
    ExApp::mainWnd = nullptr;
    win.setHwnd(None);
    XDestroyWindow(display, handle);
    win.destroy();
    ExApp::finiX11(&watch);
    watch.leave();
    static_cast<ExWatch&>(watch).fini();
    ExFiniProcess();
    return 0;
}
