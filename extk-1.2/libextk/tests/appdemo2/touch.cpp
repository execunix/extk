/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <extk.h>
#include <exwproc.h>
#include "env.h"
#include "message.h"
#include <cassert>
#include <cstdio>

namespace demo2 {
Env env{};
}

namespace {
struct Watch final : ExWatch {
    Watch() : ExWatch("touch") {
        assert(evWake.init());
        exWatchDisp = this;
    }
    ~Watch() override { exWatchDisp = nullptr; }
};

void dispatch()
{
    ExMsg msg;
    while (exMsgList.getMessage(&msg)) {
        DefWndProc(msg);
    }
}
}

int main()
{
    Watch watch;
    auto& env = demo2::env;
    env.fb0_w = 800;
    env.fb0_h = 480;
    env.abs_x_max = env.fb0_w - 1;
    env.abs_y_max = env.fb0_h - 1;
    env.fb0_rotate = 90;
    const auto screen = env.screen();
    const auto size = screen.logicalSize();
    ExWindow window;
    window.init("touch", size.w, size.h);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(size.w, size.h));
    ExApp::mainWnd = &window;
    assert(window.showWindow(0UL));
    dispatch();
    assert(window.area.u.sz == size);

    EtListView list;
    list.init(&window, "list", 3);
    const char* items[] = {"A", "B", "C", "D"};
    list.setItems(items, 4);
    list.setSelect(0);
    ExRect bounds(0, 0, 200, 120);
    list.layout(bounds);
    window.render();

    // One evdev batch crosses a row boundary and returns to its starting row.
    const ExPoint start = screen.toPhysical(ExPoint(50, 60));
    const ExPoint moved = screen.toPhysical(ExPoint(50, 10));
    assert(demo2::EmitTouchEvent(WM_LBUTTONDOWN, start));
    assert(demo2::EmitTouchEvent(WM_MOUSEMOVE, moved));
    assert(demo2::EmitTouchEvent(WM_MOUSEMOVE, start));
    assert(demo2::EmitTouchEvent(WM_LBUTTONUP, start));
    dispatch();
    assert(list.getOffset() == 0 && list.getSelect() == 0);
    assert(!window.getCapture() && !window.getPressed());

    // A tap at the same position must still select the second row.
    assert(demo2::EmitTouchEvent(WM_LBUTTONDOWN, start));
    assert(demo2::EmitTouchEvent(WM_LBUTTONUP, start));
    dispatch();
    assert(list.getSelect() == 1);
    window.destroy();
    ExApp::collect();
    std::puts("appdemo2 fb0 touch tests passed");
}
