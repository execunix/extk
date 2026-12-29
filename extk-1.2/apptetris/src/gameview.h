/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __gameview_h__
#define __gameview_h__

#include "tetris.h"
#include <exux2.h>
#include <exhost.h>

// The host owns the screen and its children. The game uses no native window handles.
class GameView final : public ExScreen {
public:
    static constexpr int Size = 720;
    static GameView* create(ExHost& host, uint32_t seed);
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    const TetrisGame& game() const noexcept { return model; }

private:
    explicit GameView(uint32_t seed) : model(seed) {}
    void build(const ExWindow* window);
    uint32 onKey(ExHost* sender, ExHostKey* offer);
    bool handleKey(const ExKey& key);
    void togglePause();
    void restart();
    void descend(bool hardDrop);
    void updateState();
    uint32 tick(ExTimer*, ExCbInfo*);
    void damageShape(const TetrisGame::Shape& shape);
    void invalidate(int x, int y, int w, int h);
    void paint(Exgl& cr, const Exgl::Rect& rc) override;
    void paintBoard(Exgl& cr) const;
    void paintDashboard(Exgl& cr) const;
    void block(exgl_t* cr, double x, double y, double size, int piece, bool ghost = false) const;

    TetrisGame model;
    ExTimer gravity;
    ExLabel *score = nullptr, *lines = nullptr, *level = nullptr;
    ExProgressBar* progress = nullptr;
    ExXmlButton *pause = nullptr, *reset = nullptr;
    ExHBoxLayout buttons;
    double scale = 1.;
    int left = 0, top = 0;
};

#endif//__gameview_h__
