/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "view/wndmain.h"
#include "env.h"
#include "res.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
void clear(WndMain*, ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage) {
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    const ExglRect rect(widget->calcRect());
#if CONF_CAIRO
    cairo_set_source_rgba(gl, .2, .3, .4, 1.);
    cairo_rectangle(gl, rect.x, rect.y, rect.w, rect.h);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(rect, ExglColor(.2, .3, .4));
#endif
    gl.restoreDraw();
}

// A partial repaint of these translucent widgets must match a full repaint.
void checkPixels(WndMain& win) {
    auto& fbo = win.canvas->fbo;
    const std::vector<uint8> pixels(fbo.bits, fbo.bits + fbo.bpl * fbo.height);
    win.damage(win.calcBox());
    assert(!win.render());
    assert(!std::memcmp(pixels.data(), fbo.bits, pixels.size()));
}

void test() {
    WndMain win;
    assert(!win.ExWindow::init("menu", 800, 480));
    win.canvas = new ExCanvas;
    assert(win.canvas->init(800, 480));
    win.drawFunc = ExDrawFunc(clear, &win);
    auto& setup = win.wgtSetup;
    auto& menu = win.wgtMenu;
    assert(setup.init(win) && menu.init(&win));
    ExRect bar(0, 0, 800, 30);
    menu.layout(bar);
    assert(!win.render());

    ExMsg click(None, WM_LBUTTONDOWN);
    click.pt = ExPoint(8, 8);
    ExCbInfo event(0, 0, &click);
    assert(menu.findMenu(click.pt) == menu.rootMenu.child);
    win.attachTail(&setup);
    setup.setPos(ExPoint(100, 100));
    setup.onLayout(&win, nullptr);
    setup.setVisible(true);
    assert(win.getSelectable(click.pt) == &setup);
    ExRegion painted;
    assert(!win.render(painted) && painted.extent == setup.calcBox());
    assert(setup.isSelectContainPoint(ExPoint(0, 0)) && !setup.isSelectContainPoint(ExPoint(-1, 0)));
    assert(win.getSelectable(ExPoint(799, 479)) == &setup);
    assert(!setup.isSelectable(ExPoint(800, 479)));
    assert(win.getSelectable(ExPoint(505, 115)) == &setup.close);
    assert(menu.onFilter(&win, &event) == Ex_Continue && menu.popList.empty());

    auto& page = setup.page1;
    page.onKey(VK_RIGHT);
    assert(!win.render(painted) && painted.extent.equal(114, 198, 536, 264));
    checkPixels(win);
    page.onKey(VK_DOWN);
    assert(!win.render(painted) && painted.n_boxes == 2 && painted.extent.equal(114, 198, 536, 338));
    checkPixels(win);
    page.onKey(VK_F2);
    assert(!win.render() && page.stressPage());
    page.onKey(VK_DOWN);
    assert(!win.render());
    page.onKey(VK_RIGHT);
    assert(!win.render(painted) && painted.extent.equal(114, 246, 536, 290));
    checkPixels(win);
    page.onKey(VK_F2);
    assert(!win.render());
    page.onKey(VK_END);
    assert(page.stress() && !win.render(painted) && painted.n_boxes == 2);
    checkPixels(win);
    ExRect resized(0, 0, 640, 360);
    win.layout(resized);
    assert(setup.isSelectable(ExPoint(639, 359)) && !setup.isSelectable(ExPoint(640, 359)));
    assert(!win.render() && setup.isSelectContainPoint(ExPoint(639, 359)));
    assert(!setup.isSelectContainPoint(ExPoint(640, 359)));
    win.layout(resized.set(0, 0, 800, 480));
    assert(!win.render());
    setup.setVisible(false);
    setup.detachParent();
    assert(!win.render() && win.getSelectable(click.pt) == menu.rootMenu.child->view);

    assert(menu.onFilter(&win, &event) == Ex_Break && menu.popList.size() == 1);
    assert(!win.render());
    menu.moveMenuFocus(Ex_DirDown);
    assert(!win.render());
    menu.moveMenuFocus(Ex_DirDown);
    assert(!win.render(painted) && !painted.empty() && painted.extent.t >= 30);
    checkPixels(win);
    menu.showPopup(nullptr);
    assert(!win.render() && menu.popList.empty());
    checkPixels(win);
}
}

int main() {
    dprint_verbose = -1;
    env.cwd = ".";
    assert(initRes());
    test();
    finiRes();
    std::puts("menu_setup PASS");
}
