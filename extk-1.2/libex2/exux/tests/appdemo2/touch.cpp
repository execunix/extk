/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exux2.h>
#include <exwproc.h>
#include "env.h"
#include "message.h"
#include "lcdout.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>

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

void paint(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.set_source_rgb(1., 0., 0.);
    gl.paint();
    gl.restoreDraw();
}

void checkFrame(int angle)
{
    auto& env = demo2::env;
    env.fb0_w = 80;
    env.fb0_h = 48;
    env.fb0_rotate = angle;
    env.fb0_bpp = 32;
    const int pitch = env.fb0_w + 4;
    env.fb0_bpl = pitch * 4;
    std::vector<uint32> pixels(pitch * env.fb0_h);
    env.fb0_bits = reinterpret_cast<uint8*>(pixels.data());
    const auto screen = env.screen();
    const auto size = screen.logicalSize();
    ExWindow window;
    assert(window.init("display", size.w, size.h) == 0);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(size.w, size.h));
    window.drawFunc = ExDrawFunc(paint, static_cast<void*>(nullptr));
    window.setOpaque(true);
    demo2::LcdOut output;
    assert(output.init());
    output.onFlush(&window, nullptr);
    assert(std::count(pixels.begin(), pixels.end(), 0xffff0000U) == env.fb0_w * env.fb0_h);

    // A one-pixel update must leave all other pixels and row padding alone.
    std::fill(pixels.begin(), pixels.end(), 0U);
    window.damage(ExBox(2, 3, 3, 4));
    output.onFlush(&window, nullptr);
    const ExPoint red = screen.toPhysical(ExPoint(2, 3));
    assert(pixels[red.y * pitch + red.x] == 0xffff0000U);
    assert(std::count(pixels.begin(), pixels.end(), 0U) == int(pixels.size()) - 1);
    assert(output.fini());
    window.destroy();
    env.fb0_bits = nullptr;
}

void dispatch()
{
    ExMsg msg;
    while (exMsgList.getMessage(msg)) {
        DefWndProc(msg);
    }
}
}

int main()
{
    Watch watch;
    for (const int angle : {0, 90, 180, 270}) checkFrame(angle);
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

    ExListView list;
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
