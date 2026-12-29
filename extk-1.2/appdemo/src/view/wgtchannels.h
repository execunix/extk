/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wgtchannels_h__
#define __wgtchannels_h__

#include <extk2.h>
#include "watchnet.h"
#include "coretest.h"
#include "stressmeter.h"

class WgtPage1;

class WgtChannels : public ExWidget {
    struct Terminal : ExWidget {
        CoreClient::Trace view;
        unsigned number = 0, pps = 0;
        uint64 lastSample = 0, lastCount = 0;

        void sync(const CoreClient::Trace& next);
        void draw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    };
    CoreTest server;
    std::array<Terminal, WatchNet::Count> terminals;
    ExTimer refresh;
    ExWindow* host = nullptr;
    WatchNet* owner = nullptr;
    const char* watchError = nullptr;
    const WgtPage1* options = nullptr;

    bool updateTerminals();
    void scheduleFrame(unsigned delay);
#ifdef WIN32
    HANDLE frameTimer = nullptr;
    uint32 onFrameReady(ExWatch*, const epoll_event*);
    ExCallback frameReady{this, &WgtChannels::onFrameReady};
    void releaseFrameTimer();
#endif
    void stop();
    void onWidgetDestroyed() override;
    uint32 onTimer(ExTimer*, ExCbInfo*);
public:
    ~WgtChannels() noexcept override;
    StressMeter meter;
    void init(ExWindow& window, WgtPage1& settings);
    void arrange(ExRect space);
    void open(WatchNet& net);
    void close();
    bool active() const noexcept { return owner != nullptr; }
};

#endif//__wgtchannels_h__
