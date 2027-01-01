/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __stressmeter_h__
#define __stressmeter_h__

#include "../../../appcommon/appgl.h"
#include <extk2.h>

// Owned and sampled on the GUI thread. No drawing takes the Main Watch lock.
class StressMeter {
public:
    struct Totals {
        uint64 replies = 0, bytes = 0, latencyUs = 0, errors = 0;
    };
    void reset();
    bool active() const noexcept { return target != 0; }
    unsigned refresh(unsigned fps, unsigned layers, const Totals& totals);
    unsigned layerCount() const noexcept { return passes; }
    double layerPhase() const noexcept { return phase; }
    struct Title {
        static constexpr const char* labels[] = {"APP CPU", "FPS", "RX pps", "RX MiB/s", "RTT ms", "ERR"};
        ExglTextMetrics badge{}, label[6]{};
        bool hasErrors = false;
    };
    const Title& measureTitle(AppGl& gl, char (&values)[6][32]);

private:
    const AppGl::FontFace* badgeFace = nullptr;
    const AppGl::FontFace* labelFace = nullptr;
    Title title;
    Totals previous;
    uint64 lastTime = 0, lastCpu = 0, due = 0, errors = 0;
    unsigned target = 0, passes = 0, frames = 0;
    bool pendingFrame = false;
    double cpu = -1., measured = 0., pps = 0., mib = 0., rtt = 0., phase = 0.;
};

#endif//__stressmeter_h__
