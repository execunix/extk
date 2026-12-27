/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wndmain_h__
#define __wndmain_h__

#include "env.h"
#include "ffctx.h"

#include <extk.h>
#include <ethost.h>
#include <ctime>

namespace cai {

class CameraTile;

// EtHost owns this screen and its tiles. Monitor outlives the host window.
class CameraView final : public EtScreen {
public:
    static CameraView* create(EtHost& host, const Config& config, Monitor& monitor);
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    void refresh();

private:
    CameraView(const Config& config, Monitor& monitor);
    void build(EtHost& host, int fps);
    void select(int id);
    uint32 onKey(EtHost* host, EtHostKey* offer);
    uint32 tick(ExTimer*, ExCbInfo*);

    Monitor& monitor;
    const int columns, rows;
    std::vector<CameraTile*> tiles;
    EtLabel *title = nullptr, *audio = nullptr, *clockLabel = nullptr;
    EtXmlButton* closeButton = nullptr;
    std::time_t lastTime = 0;
    ExTimer timer;
};

} // namespace cai

#endif//__wndmain_h__
