/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "gameview.h"
#include <exwproc.h>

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

void click(ExWindow& window, ExBasic& button) {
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
    exgl_surface_flush(window.canvas->gc.crs);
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
    ExHost host(argc, argv);
    check(host.open("test", GameView::Size, GameView::Size, ExHost::Headless), "open");
    GameView* view = GameView::create(host, 7);
    check(view != nullptr, "create");
    auto& window = *host.window();
    const auto& game = view->game();
    auto* pause = view->findById("pause");
    auto* reset = view->findById("restart");
    check(pause && reset, "buttons");
    const auto key = [&](ExKeyCode code, char32_t ch = 0, uint32 mods = 0) {
        return host.dispatchKey(ExKey{code, mods, ch, {}});
    };
    window.render();
    const int x = game.pieceX(), y = game.pieceY();
    ExRegion painted;
    check(key(ExKeyCode::Down) && game.pieceY() == y + 1, "soft drop");
    window.render(painted);
    check(!painted.empty() && painted.extent.height() < GameView::Size / 2, "partial drop damage");
    check(key(ExKeyCode::Left) && game.pieceX() == x - 1, "left");
    checkRedraw(window, *view);
    check(key(ExKeyCode::Right) && game.pieceX() == x, "right");
    check(key(ExKeyCode::Up) && game.rotation() == 1, "rotate");
    checkRedraw(window, *view);
    check(!key(ExKeyCode::Char, U'p', ExModCtrl) && !game.paused(), "ignore Ctrl+P");
    check(key(ExKeyCode::Tab) && window.getFocused() == pause, "focus pause");
    check(key(ExKeyCode::Return) && game.paused(), "activate pause");
    check(key(ExKeyCode::Char, U' ') && game.paused() && game.score() == 0, "no drop while paused");
    check(host.resizeHeadless(806, 503) && game.paused(), "pause survives resize");
    click(window, *pause);
    check(!game.paused(), "click resume after resize");
    checkRedraw(window, *view);
    check(key(ExKeyCode::Char, U' ') && game.score() > 0, "hard drop with focused button");
    checkRedraw(window, *view);
    check(key(ExKeyCode::Left), "move on scaled board");
    checkRedraw(window, *view);
    click(window, *reset);
    check(!game.paused() && !game.gameOver() && game.score() == 0, "click restart");
    for (int i = 0; i < TetrisGame::Height && !game.gameOver(); ++i) key(ExKeyCode::Char, U' ');
    check(game.gameOver() && !pause->getEnabled(), "game over disables pause");
    checkRedraw(window, *view);
    check(key(ExKeyCode::Char, U'r') && !game.gameOver() && pause->getEnabled(), "restart");
    check(key(ExKeyCode::Char, U'p') && game.paused(), "pause key");
    check(key(ExKeyCode::Char, U'p') && !game.paused(), "resume key");
    // Win32 delivers printable keys in WM_CHAR with text but no ch value.
    const auto textKey = [&](const char* text, uint32 mods = 0) {
        return host.dispatchKey(ExKey{ExKeyCode::Char, mods, 0, text});
    };
    check(!textKey("pause") && !game.paused(), "ignore multi-character input");
    check(!textKey("p", ExModCtrl) && !game.paused(), "ignore modified text");
    check(textKey("P", ExModShift) && game.paused(), "pause via WM_CHAR");
    check(textKey("p") && !game.paused(), "resume via WM_CHAR");
    check(textKey(" ") && game.score() > 0, "hard drop via WM_CHAR");
    check(textKey("r") && game.score() == 0, "restart via WM_CHAR");
    const auto life = view->lifetime();
    host.close();
    check(life.expired() && !key(ExKeyCode::Down), "close invalidates callbacks");
    std::puts("apptetris UI tests passed");
    return host.finish(EXIT_SUCCESS);
}
