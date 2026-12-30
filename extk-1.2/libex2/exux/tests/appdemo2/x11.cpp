/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "osal/osal.h"
#include <exapp.h>
#include <exwproc.h>
#include "res.h"
#include "watch.h"
#include "view/wgtmenu.h"
#include "view/wgtuseredit.h"
#include <X11/keysym.h>
#include <cassert>
#include <cstring>
#include <vector>

static void background(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    Exgl cr(canvas, damage);
    exgl_set_source_rgb(cr, .2, .3, .4);
    exgl_paint(cr);
}

static void testDamage(int32 width, const ExPoint& delta, const ExPoint& intermediate = ExPoint(0))
{
    ExWindow win;
    win.init("damage", width, 480);
    win.canvas = new ExCanvas;
    assert(win.canvas->init(&win));
    win.drawFunc = ExDrawFunc(background, static_cast<void*>(nullptr));
    demo2::WgtMenu menu;
    assert(menu.init(&win));
    ExRect bounds(8, 8, 184, 440);
    menu.layout(bounds);
    assert(win.render() == 0U);
    ExRegion painted;
    menu.setCurrentPage(1);
    assert(win.render(painted) == 0U);
    assert(painted.contain(menu.getPageItem(0)->getBox()) == Ex_OverlapIn);
    assert(painted.contain(menu.getPageItem(1)->getBox()) == Ex_OverlapIn);
    assert(painted.contain(menu.getPageItem(2)->getBox()) == Ex_OverlapOut);
    menu.setCurrentPage(1);
    assert(win.render(painted) == 0U && painted.empty());
    menu.setExpanded(true);
    assert(win.render(painted) == 0U && !painted.empty());
    assert(painted.contain(menu.getPageItem(0)->getBox()) == Ex_OverlapOut);

    menu.setVisible(false);
    demo2::WgtUserEdit edit;
    assert(edit.init(&win) && edit.open());
    assert(win.render(painted) == 0U && painted.contain(0, 0));
    assert(win.getSelectable(ExPoint(12, 12)) == &edit);
    const auto* field = edit.getChildHead();
    const ExPoint start = field->area.u.pt;
    const ExRect panel((width - 600) / 2, 72, 600, 336);
    const ExPoint title(panel.x + 10, panel.y + 10);
    uint32 stamp = 1000;
    const auto pointer = [&](int type, const ExPoint& offset) {
        ExMsg msg(None, type);
        msg.pt = title + offset;
        msg.time = ++stamp;
        ExCbInfo info(Ex_CbUnknown, 0U, &msg);
        ProcWndEvent(&win, &info);
    };
    pointer(WM_LBUTTONDOWN, ExPoint(0));
    assert(win.getCapture() == &edit);
    if (intermediate != ExPoint(0)) pointer(WM_MOUSEMOVE, intermediate);
    pointer(WM_LBUTTONUP, delta);
    assert(!win.getCapture() && field->area.u.pt == start + delta);
    assert(win.render(painted) == 0U && !painted.contain(0, 0));
    ExBox previous(panel);
    previous.inset(-1, -1);
    ExBox current(previous);
    current.move(delta);
    assert(painted.contain(previous) == Ex_OverlapIn && painted.contain(current) == Ex_OverlapIn);
    if (!ExBox::isIntersect(previous, current)) {
        ExRegion expected(previous);
        expected.combine(current);
        assert(painted == expected); // Leave the gap between disjoint panels untouched.
    } else if (intermediate == ExPoint(0)) {
        assert(painted.n_boxes == 1);
    }
    assert(win.getSelectable(field->getRect().center()) == field);

    // The translucent panel and its outer stroke must match a full redraw.
    const auto& gc = win.canvas->gc;
    const std::vector<uint8> partial(gc.bits, gc.bits + gc.getBitsSize());
    win.damage(ExBox(win.area));
    assert(win.render() == 0U && !std::memcmp(partial.data(), gc.bits, partial.size()));
    // Damage beside the title must not draw text again outside the requested clips.
    win.damage(ExBox(current.l + 2, current.t + 2, current.l + 8, current.t + 8));
    win.damage(ExBox(current.l + 2, current.t + 20, current.l + 8, current.t + 26));
    assert(win.render(painted) == 0U && painted.n_boxes == 2);
    assert(!std::memcmp(partial.data(), gc.bits, partial.size()));

    // Switching keypads must not invalidate the entire scrim.
    for (const char* mode : {"user_mode_cheonjiin", "user_mode_dubeolsik"}) {
        auto* button = edit.getChildHead();
        while (button && std::strcmp(button->getName(), mode)) button = button->getBroNext();
        assert(button);
        button->invokeListener(Ex_CbActivate);
        assert(button->getFlags(Ex_Set));
        assert(win.render(painted) == 0U && !painted.empty() && !painted.contain(0, 0));
    }
    edit.reject();
    assert(win.render(painted) == 0U && painted.contain(0, 0));
    win.destroy();
    ExApp::collect();
}

extern "C" int __wrap_main()
{
    auto& watch = demo2::gWatchGui;
    assert(ExInitProcess(&watch));
    assert(static_cast<ExWatch&>(watch).init(8, 0));
    assert(watch.enter() && ExApp::initX11(&watch));
    std::strcpy(demo2::env.cwd, ".");
    assert(demo2::initRes() && demo2::res.f.gothic.crf && demo2::res.f.gothic_B.crf);
    testDamage(800, {40, 25});
    // One paint can follow several pointer events or a jump to a disjoint position.
    for (const auto language : {demo2::UiLanguage::Korean, demo2::UiLanguage::English}) {
        demo2::applyUiSettings({demo2::UiTheme::Night, language});
        testDamage(800, {12, -27});
        testDamage(800, {-21, -35}, {-3, -4});
        testDamage(2000, {650, -31});
    }
    testDamage(2000, {650, 0});
    assert(demo2::finiRes());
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
