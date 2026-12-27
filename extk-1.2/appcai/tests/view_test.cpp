/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "view/wndmain.h"

#include <exwproc.h>
#include <cairo.h>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

void check(bool ok, const char* what)
{
    if (!ok) {
        std::fprintf(stderr, "appcai: %s\n", what);
        std::exit(EXIT_FAILURE);
    }
}

void click(ExWindow& window, const EtWidget& tile)
{
    window.render();
    const auto r = tile.calcRect();
    for (const auto type : {WM_LBUTTONDOWN, WM_LBUTTONUP}) {
        ExMsg message(None, type);
        message.pt.set(r.x + r.w / 2, r.y + r.h / 2);
        ExCbInfo info(Ex_CbUnknown, 0U, &message);
        ProcWndEvent(&window, &info);
    }
}

std::vector<uint8_t> pixels(ExWindow& window)
{
    window.render();
    const auto& gc = window.canvas->gc;
    cairo_surface_flush(gc.crs);
    const auto* first = reinterpret_cast<const uint8_t*>(gc.bits);
    return {first, first + gc.height * gc.bpl};
}

void checkRedraw(ExWindow& window, cai::CameraView& view)
{
    const auto partial = pixels(window);
    view.damage();
    check(pixels(window) == partial, "partial and full repaint differ");
}

void checkGrid(EtHost& host, int columns, int rows)
{
    cai::Config config;
    config.columns = columns;
    config.rows = rows;
    cai::Monitor monitor(false);
    check(host.open("appcai test", 1280, 720, EtHost::Headless), "open canvas");
    auto* view = cai::CameraView::create(host, config, monitor);
    check(view && monitor.selected() == 0, "initial selection");
    auto& window = *host.window();
    const auto key = [&](EtKeyCode code, uint32 mods = 0) {
        return host.dispatchKey(EtKey{code, mods, 0, {}});
    };
    auto* first = view->findById("cam-0");
    const int lastId = config.count() - 1;
    auto* last = view->findById("cam-" + std::to_string(lastId));
    check(first && last && !view->findById("cam-" + std::to_string(config.count())), "grid size");
    window.render();
    check(key(EtKeyCode::End) && monitor.selected() == lastId, "end");
    check(key(EtKeyCode::Tab) && monitor.selected() == 0, "wrap");
    check(key(EtKeyCode::Tab, EtModShift) && monitor.selected() == lastId, "reverse wrap");
    check(key(EtKeyCode::Home) && monitor.selected() == 0, "home");
    check(key(EtKeyCode::Up) && monitor.selected() == config.count() - columns, "row up");
    check(key(EtKeyCode::Down) && monitor.selected() == 0, "row down");
    check(key(EtKeyCode::Left) && monitor.selected() == lastId, "previous");
    check(key(EtKeyCode::Right) && monitor.selected() == 0, "next");
    checkRedraw(window, *view);
    for (const auto size : {ExSize(803, 507), ExSize(157, 84), ExSize(1117, 641)}) {
        check(host.resizeHeadless(size.w, size.h), "resize");
        check(first->getX() >= 0 && first->getY() >= 0 &&
              last->getX() + last->getW() <= size.w && last->getY() + last->getH() <= size.h,
              "grid outside canvas");
        click(window, *last);
        check(monitor.selected() == lastId, "click last after resize");
        checkRedraw(window, *view);
        click(window, *first);
        check(monitor.selected() == 0, "click first after resize");
        checkRedraw(window, *view);
    }
    const auto life = view->lifetime();
    host.close();
    check(life.expired() && !key(EtKeyCode::Home), "release screen and keyboard connection");
}

} // namespace

int main(int argc, char* argv[])
{
    EtHost host(argc, argv);
    checkGrid(host, 5, 5);
    checkGrid(host, 3, 2);
    checkGrid(host, 1, 1);
    std::puts("appcai view tests passed");
    return host.finish(EXIT_SUCCESS);
}
