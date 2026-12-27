/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __gameview_h__
#define __gameview_h__

#include "tetris.h"
#include <extk.h>
#include <ethost.h>

// The host owns the screen and its children. The game uses no native window handles.
class GameView final : public EtScreen {
public:
    static constexpr int Size = 720;
    static GameView* create(EtHost& host, uint32_t seed);
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    const TetrisGame& game() const noexcept { return model; }

private:
    explicit GameView(uint32_t seed) : model(seed) {}
    void build(const ExWindow* window);
    uint32 onKey(EtHost* sender, EtHostKey* offer);
    bool handleKey(const EtKey& key);
    void togglePause();
    void restart();
    void descend(bool hardDrop);
    void updateState();
    uint32 tick(ExTimer*, ExCbInfo*);
    void damageShape(const TetrisGame::Shape& shape);
    void invalidate(int x, int y, int w, int h);
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    void paintBoard(ExCairo& cr) const;
    void paintDashboard(ExCairo& cr) const;
    void block(cr_t* cr, double x, double y, double size, int piece, bool ghost = false) const;

    TetrisGame model;
    ExTimer gravity;
    EtLabel *score = nullptr, *lines = nullptr, *level = nullptr;
    EtProgressBar* progress = nullptr;
    EtXmlButton *pause = nullptr, *reset = nullptr;
    EtHBoxLayout buttons;
    double scale = 1.;
    int left = 0, top = 0;
};

#endif//__gameview_h__
