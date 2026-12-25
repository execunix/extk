/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "gameview.h"
#include <exwproc.h>
#include <cairo/cairo.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "apptetris: %s\n", what);
        std::exit(EXIT_FAILURE);
    }
}

void click(ExWindow& window, EtWidget& button) {
    window.render();
    const ExRect r = button.calcRect();
    for (const auto type : {WM_LBUTTONDOWN, WM_LBUTTONUP}) {
        ExMsg msg(None, type);
        msg.pt.set(r.x + r.w / 2, r.y + r.h / 2);
        ExCbInfo info(Ex_CbUnknown, 0U, &msg);
        ProcWndEvent(&window, &info);
    }
}

// A partial repaint must leave exactly the same pixels as a full redraw.
std::vector<uint8_t> pixels(ExWindow& window) {
    cairo_surface_flush(window.canvas->gc.crs);
    const auto& gc = window.canvas->gc;
    const auto* data = reinterpret_cast<const uint8_t*>(gc.bits);
    return {data, data + gc.height * gc.bpl};
}

void checkRedraw(ExWindow& window, GameView& view) {
    window.render();
    const auto partial = pixels(window);
    view.damage();
    window.render();
    check(pixels(window) == partial, "partial and full redraw differ");
}

} // namespace

int main(int argc, char* argv[]) {
    EtHost host(argc, argv);
    check(host.open("test", GameView::Size, GameView::Size, EtHost::Headless), "open");
    GameView* view = GameView::create(host, 7);
    check(view != nullptr, "create");
    auto& window = *host.window();
    const auto& game = view->game();
    auto* pause = view->findById("pause");
    auto* reset = view->findById("restart");
    check(pause && reset, "buttons");
    const auto key = [&](EtKeyCode code, char32_t ch = 0, uint32 mods = 0) {
        return host.dispatchKey(EtKey{code, mods, ch, {}});
    };
    window.render();
    const int x = game.pieceX(), y = game.pieceY();
    ExRegion painted;
    check(key(EtKeyCode::Down) && game.pieceY() == y + 1, "soft drop");
    window.render(painted);
    check(!painted.empty() && painted.extent.height() < GameView::Size / 2, "partial drop damage");
    check(key(EtKeyCode::Left) && game.pieceX() == x - 1, "left");
    checkRedraw(window, *view);
    check(key(EtKeyCode::Right) && game.pieceX() == x, "right");
    check(key(EtKeyCode::Up) && game.rotation() == 1, "rotate");
    checkRedraw(window, *view);
    check(!key(EtKeyCode::Char, U'p', EtModCtrl) && !game.paused(), "ignore Ctrl+P");
    check(key(EtKeyCode::Tab) && window.getFocused() == pause, "focus pause");
    check(key(EtKeyCode::Return) && game.paused(), "activate pause");
    check(key(EtKeyCode::Char, U' ') && game.paused() && game.score() == 0, "no drop while paused");
    check(host.resizeHeadless(806, 503) && game.paused(), "pause survives resize");
    click(window, *pause);
    check(!game.paused(), "click resume after resize");
    checkRedraw(window, *view);
    check(key(EtKeyCode::Char, U' ') && game.score() > 0, "hard drop with focused button");
    checkRedraw(window, *view);
    check(key(EtKeyCode::Left), "move on scaled board");
    checkRedraw(window, *view);
    click(window, *reset);
    check(!game.paused() && !game.gameOver() && game.score() == 0, "click restart");
    for (int i = 0; i < TetrisGame::Height && !game.gameOver(); ++i) key(EtKeyCode::Char, U' ');
    check(game.gameOver() && !pause->getEnabled(), "game over disables pause");
    checkRedraw(window, *view);
    check(key(EtKeyCode::Char, U'r') && !game.gameOver() && pause->getEnabled(), "restart");
    check(key(EtKeyCode::Char, U'p') && game.paused(), "pause key");
    check(key(EtKeyCode::Char, U'p') && !game.paused(), "resume key");
    // Win32 delivers printable keys in WM_CHAR with text but no ch value.
    const auto textKey = [&](const char* text, uint32 mods = 0) {
        return host.dispatchKey(EtKey{EtKeyCode::Char, mods, 0, text});
    };
    check(!textKey("pause") && !game.paused(), "ignore multi-character input");
    check(!textKey("p", EtModCtrl) && !game.paused(), "ignore modified text");
    check(textKey("P", EtModShift) && game.paused(), "pause via WM_CHAR");
    check(textKey("p") && !game.paused(), "resume via WM_CHAR");
    check(textKey(" ") && game.score() > 0, "hard drop via WM_CHAR");
    check(textKey("r") && game.score() == 0, "restart via WM_CHAR");
    const auto life = view->lifetime();
    host.close();
    check(life.expired() && !key(EtKeyCode::Down), "close invalidates callbacks");
    std::puts("apptetris UI tests passed");
    return host.finish(EXIT_SUCCESS);
}
