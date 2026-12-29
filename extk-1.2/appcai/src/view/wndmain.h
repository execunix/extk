/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wndmain_h__
#define __wndmain_h__

#include "env.h"
#include "ffctx.h"

#include <exux2.h>
#include <exhost.h>
#include <ctime>

namespace cai {

class CameraTile;

// ExHost owns this screen and its tiles. Monitor outlives the host window.
class CameraView final : public ExScreen {
public:
    static CameraView* create(ExHost& host, const Config& config, Monitor& monitor);
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    void refresh();

private:
    CameraView(const Config& config, Monitor& monitor);
    void build(ExHost& host, int fps);
    void select(int id);
    uint32 onKey(ExHost* host, ExHostKey* offer);
    uint32 tick(ExTimer*, ExCbInfo*);

    Monitor& monitor;
    const int columns, rows;
    std::vector<CameraTile*> tiles;
    ExLabel *title = nullptr, *audio = nullptr, *clockLabel = nullptr;
    ExXmlButton* closeButton = nullptr;
    std::time_t lastTime = 0;
    ExTimer timer;
};

} // namespace cai

#endif//__wndmain_h__
