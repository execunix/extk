/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "gameview.h"
#include <etplat.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {

constexpr int Cell = 32, BoardX = 44, BoardY = 40;
constexpr int BoardW = Cell * TetrisGame::Width, BoardH = Cell * TetrisGame::Height;
constexpr int Side = 404, SideW = 284;
constexpr uint32 Background = 0xFF101420U, Surface = 0xFF1C2234U;
constexpr uint32 Accent = 0xFF6EF1CDU, Ink = 0xFFF2F5FFU, Muted = 0xFFA3AFC8U;
constexpr uint32 Colors[] = {
    0xFF55D4FFU, 0xFFFFD66BU, 0xFFAE8AFFU, 0xFF66E7ADU,
    0xFFFF7189U, 0xFF668CFFU, 0xFFFFA466U
};

void setNumber(EtLabel* label, int value, int digits) {
    char text[24];
    std::snprintf(text, sizeof(text), "%0*d", digits, value);
    if (label->getText() != text) label->setText(text);
}

} // namespace

GameView* GameView::create(EtHost& host, uint32_t seed) {
    if (!host.window()) return nullptr;
    const auto exe = etExeDir();
    auto root = etDirName(exe);
    if (etBaseName(root) == "out" && (etBaseName(exe) == "dbg" || etBaseName(exe) == "rel")) {
        root = etDirName(root);
    }
#ifdef WIN32
    // Visual Studio places the executable under build-vs*/apptetris/x64/<configuration>.
    if (etBaseName(root) == "x64" && etBaseName(etDirName(root)) == "apptetris") {
        root = etJoinPath(root, "../../..");
    }
#endif
    const std::string resources = etJoinPath(root, "appdemo/res");
    EtRes& res = EtRes::get();
#ifdef WIN32
    const bool hasFontOverride = GetEnvironmentVariableW(L"ET_FONT", nullptr, 0) > 1;
#else
    const char* const font = std::getenv("ET_FONT");
    const bool hasFontOverride = font && *font;
#endif
    if (!res.font("") && !hasFontOverride) {
        const auto path = etJoinPath(resources, "font/NanumSquareEB.ttf");
        std::string error;
        if (etFileExists(path)) (void)res.loadFont("scoreboard", path, error);
    }
    if (!res.ensureDefaultFont(resources)) return nullptr;
    auto* view = new GameView(seed);
    view->setFlags(Ex_FreeMemory);
    view->uiInit(host.window());
    view->build(host.window());
    if (!host.onKey.link(view, &GameView::onKey).linked()) {
        (void)view->destroy();
        return nullptr;
    }
    return view;
}

uint32 GameView::onKey(EtHost* sender, EtHostKey* offer) {
    if (offer->key.code == EtKeyCode::Escape) {
        sender->quit();
        offer->consumed = true;
    } else {
        offer->consumed = handleKey(offer->key);
    }
    return Ex_Continue;
}

void GameView::build(const ExWindow* window) {
    setBg(Background);
    const auto counter = [this](const char* id, uint32 color) {
        auto* label = EtLabel::create(this);
        label->setId(id);
        label->setFg(color);
        return label;
    };
    score = counter("score", Accent);
    lines = counter("lines", Ink);
    level = counter("level", Ink);
    progress = EtProgressBar::create(this);
    progress->setId("progress");
    progress->setMax(10);
    progress->setFg(Accent);

    pause = EtXmlButton::create(this);
    pause->setId("pause");
    pause->setBg(Accent);
    pause->setFg(Background);
    pause->on(EtEvent::Click, [this](EtWidget&, int32) { togglePause(); });
    reset = EtXmlButton::create(this);
    reset->setId("restart");
    reset->setText("Restart   R");
    reset->setFg(Ink);
    reset->setBg(0xFF30394FU);
    reset->on(EtEvent::Click, [this](EtWidget&, int32) { restart(); });
    buttons.addWidget(pause);
    buttons.addWidget(reset);

    const ExRect bounds = window->getRect();
    setGeometry(0, 0, bounds.w, bounds.h);
    gravity.initBound(exWatchDisp, this, &GameView::tick);
    updateState();
}

void GameView::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    EtScreen::setGeometry(x, y, w, h);
    // Keep square cells and center the entire play area, including the controls.
    const int side = std::max(1, std::min(w, h));
    scale = static_cast<double>(side) / Size;
    left = (w - side) / 2;
    top = (h - side) / 2;
    const auto px = [this](int n) { return std::max(1, static_cast<int>(std::lround(scale * n))); };
    const auto place = [&](EtLabel* label, int lx, int ly, int width, int height, int font) {
        label->setGeometry(left + px(lx), top + px(ly), px(width), px(height));
        label->setFontSize(px(font));
    };
    place(score, Side + 18, 133, 245, 53, 40);
    place(lines, Side + 18, 222, 124, 34, 25);
    place(level, Side + 158, 222, 92, 34, 25);
    progress->setGeometry(left + px(Side + 22), top + px(270), px(SideW - 44), px(6));
    for (auto* button : {pause, reset}) {
        button->setFontSize(px(15));
        button->setRadius(px(10));
    }
    buttons.setSpacing(px(12));
    buttons.apply(ExRect(left + px(Side), top + px(636), px(SideW), px(48)));
}

void GameView::updateState() {
    setNumber(score, model.score(), 6);
    setNumber(lines, model.lines(), 2);
    setNumber(level, model.level(), 2);
    if (progress->getValue() != model.lines() % 10) progress->setValue(model.lines() % 10);
    const char* const text = model.paused() ? "Resume   P" : "Pause   P";
    if (pause->getText() != text) pause->setText(text);
    pause->setEnabled(!model.gameOver());
    if (model.paused() || model.gameOver()) {
        gravity.stop();
    } else {
        gravity.start(model.gravityMs());
    }
}

void GameView::restart() {
    model.restart();
    updateState();
    damage();
}

void GameView::togglePause() {
    if (model.gameOver()) return;
    model.togglePause();
    updateState();
    invalidate(BoardX, BoardY, BoardW, BoardH);
}

// ExWidget::damage takes canvas coordinates. Round outwards at fractional scales.
void GameView::invalidate(int x, int y, int w, int h) {
    const int ox = getX() + left, oy = getY() + top;
    damage(ExBox(ox + static_cast<int>(std::floor(x * scale)),
                 oy + static_cast<int>(std::floor(y * scale)),
                 ox + static_cast<int>(std::ceil((x + w) * scale)),
                 oy + static_cast<int>(std::ceil((y + h) * scale))));
}

void GameView::damageShape(const TetrisGame::Shape& shape) {
    for (const auto& cell : shape) {
        if (cell.y >= 0) invalidate(BoardX + cell.x * Cell, BoardY + cell.y * Cell, Cell, Cell);
    }
}

void GameView::descend(bool hardDrop) {
    if (model.gameOver() || model.paused()) return;
    const auto before = model.activeCells();
    const int oldY = model.pieceY();
    if (hardDrop) model.hardDrop();
    else model.stepDown();
    if (!hardDrop && !model.gameOver() && model.pieceY() == oldY + 1) {
        // Soft drop does not postpone a pending gravity tick.
        damageShape(before);
        damageShape(model.activeCells());
        if (!gravity.isActive()) gravity.start(model.gravityMs());
    } else {
        // A lock can clear multiple rows. The next piece gets a full interval.
        updateState();
        invalidate(BoardX, BoardY, BoardW, BoardH);
        invalidate(Side, 312, SideW, 116);
    }
}

uint32 GameView::tick(ExTimer*, ExCbInfo*) {
    descend(false);
    return Ex_Continue;
}

bool GameView::handleKey(const EtKey& key) {
    if (key.mods & (EtModCtrl | EtModAlt)) return false;
    switch (key.code) {
        case EtKeyCode::Char:
            // Win32 WM_CHAR delivers printable keys as UTF-8 text without a key code.
            if (!key.ch && key.text.size() != 1) return false;
            switch (key.ch ? key.ch : static_cast<char32_t>(key.text.front())) {
                case U'p': case U'P': togglePause(); return true;
                case U'r': case U'R': restart(); return true;
                case U' ': descend(true); return true;
                default: return false;
            }
        case EtKeyCode::Down:
            descend(false);
            return true;
        case EtKeyCode::Left:
        case EtKeyCode::Right:
        case EtKeyCode::Up: {
            const auto before = model.activeCells();
            const auto ghost = model.landingCells();
            const bool moved = key.code == EtKeyCode::Up ? model.rotate()
                : model.move(key.code == EtKeyCode::Left ? -1 : 1);
            if (moved) {
                damageShape(before);
                damageShape(ghost);
                damageShape(model.activeCells());
                damageShape(model.landingCells());
            }
            return true;
        }
        default: return false; // Tab and Enter use the toolkit's focus and button handling.
    }
}

void GameView::block(cr_t* cr, double x, double y, double size, int piece, bool ghost) const {
    const uint32 color = Colors[piece];
    const ExCairo::Rect face(x + 1.5, y + 1.5, size - 3., size - 3.);
    if (ghost) {
        fillRoundRect(cr, face, 4., color & 0x20FFFFFFU);
        strokeRoundRect(cr, face, 4., 1.5, color & 0xACFFFFFFU);
        return;
    }
    fillRoundRect(cr, face, 4., color);
    fillRoundRect(cr, {x + 2., y + size - 7., size - 4., 5.}, 2., 0x35101420U);
    fillRoundRect(cr, {x + 4., y + 3., size - 8., 3.}, 1.5, 0x70FFFFFFU);
}

void GameView::paintBoard(ExCairo& canvas) const {
    cr_t* const cr = canvas.cr();
    const ExCairo::Rect frame(BoardX - 12, BoardY - 12, BoardW + 24, BoardH + 24);
    fillRoundRect(cr, frame, 18., Surface);
    strokeRoundRect(cr, frame, 18., 1., 0xFF333D56U);
    cr_save(cr);
    cr_translate(cr, BoardX, BoardY);
    cr_rectangle(cr, 0, 0, BoardW, BoardH);
    cr_clip(cr);
    cr_set_source_rgb(cr, .045, .060, .102);
    cr_paint(cr);
    cr_set_line_width(cr, 1.);
    cr_set_source_rgba(cr, .56, .65, .84, .12);
    for (int x = 1; x < TetrisGame::Width; ++x) {
        cr_move_to(cr, Cell * x + .5, 0);
        cr_line_to(cr, Cell * x + .5, BoardH);
    }
    for (int y = 1; y < TetrisGame::Height; ++y) {
        cr_move_to(cr, 0, Cell * y + .5);
        cr_line_to(cr, BoardW, Cell * y + .5);
    }
    cr_stroke(cr);

    const auto& board = model.board();
    for (int y = 0; y < TetrisGame::Height; ++y) {
        for (int x = 0; x < TetrisGame::Width; ++x) {
            if (board[y][x]) block(cr, x * Cell, y * Cell, Cell, board[y][x] - 1);
        }
    }
    if (!model.gameOver()) {
        for (const auto& c : model.landingCells()) block(cr, c.x * Cell, c.y * Cell, Cell, model.piece(), true);
        for (const auto& c : model.activeCells()) block(cr, c.x * Cell, c.y * Cell, Cell, model.piece());
    }
    if (model.paused() || model.gameOver()) {
        const bool over = model.gameOver();
        cr_set_source_rgba(cr, .02, .03, .06, .68);
        cr_paint(cr);
        fillRoundRect(cr, {24, 259, BoardW - 48, 122}, 14., Surface);
        drawText(canvas, over ? "GAME OVER" : "PAUSED", {0, 275, BoardW, 50},
                 EtAlignCenter, EtAlignMiddle, over ? Colors[4] : Accent, 29.);
        drawText(canvas, over ? "Press R to restart" : "Press P to resume", {0, 327, BoardW, 32},
                 EtAlignCenter, EtAlignMiddle, Ink, 16.);
    }
    cr_restore(cr);
}

void GameView::paintDashboard(ExCairo& canvas) const {
    cr_t* const cr = canvas.cr();
    cr_save(cr);
    cr_translate(cr, Side, 0);
    const auto caption = [&](const char* title, int x, int y) {
        drawText(canvas, title, {x, y, 108, 22}, EtAlignLeft, EtAlignMiddle, Muted, 13.);
    };

    // A small block motif heads the score column.
    for (int i = 0; i < 3; ++i) fillRoundRect(cr, {4 + i * 17, 38, 15, 15}, 3., Accent);
    fillRoundRect(cr, {21, 55, 15, 15}, 3., Accent);
    drawText(canvas, "TETRIS", {74, 21, 210, 64}, EtAlignLeft, EtAlignMiddle, Ink, 38.);

    fillRoundRect(cr, {0, 94, SideW, 204}, 16., Surface);
    caption("SCORE", 22, 112);
    caption("LINES", 22, 199);
    caption("LEVEL", 162, 199);
    fillRoundRect(cr, {137, 207, 1, 40}, 0., 0xFF38435BU);

    fillRoundRect(cr, {0, 312, SideW, 116}, 16., Surface);
    caption("NEXT", 22, 359);
    const auto next = model.nextCells();
    int x1 = 4, y1 = 4, x2 = 0, y2 = 0;
    for (const auto& cell : next) {
        x1 = std::min(x1, cell.x);
        y1 = std::min(y1, cell.y);
        x2 = std::max(x2, cell.x);
        y2 = std::max(y2, cell.y);
    }
    for (const auto& cell : next) {
        block(cr, 184 + (2 * cell.x - x1 - x2 - 1) * 15,
              370 + (2 * cell.y - y1 - y2 - 1) * 15, 30, model.nextPiece());
    }

    static constexpr const char* commands[] = {"Move", "Rotate", "Soft drop", "Hard drop"};
    static constexpr const char* keys[] = {"Left  /  Right", "Up", "Down", "Space"};
    for (int i = 0; i < 4; ++i) {
        const int y = 452 + i * 42;
        drawText(canvas, commands[i], {4, y, 144, 30}, EtAlignLeft, EtAlignMiddle, Muted, 16.);
        const int w = i == 0 ? 112 : 76;
        const ExCairo::Rect box(SideW - w - 3, y, w, 30);
        fillRoundRect(cr, box, 7., Surface);
        drawText(canvas, keys[i], box, EtAlignCenter, EtAlignMiddle, Ink, 14.);
    }
    cr_restore(cr);
}

void GameView::paint(ExCairo& canvas, const ExCairo::Rect& rc) {
    paintFrame(canvas, rc);
    cr_t* const cr = canvas.cr();
    cr_save(cr);
    cr_translate(cr, rc.x + left, rc.y + top);
    cr_scale(cr, scale, scale);
    double x1, y1, x2, y2;
    cr_clip_extents(cr, &x1, &y1, &x2, &y2);
    if (x1 < Side) paintBoard(canvas);
    if (x2 > Side) paintDashboard(canvas);
    cr_restore(cr);
}
