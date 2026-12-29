/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../../appcommon/appgl.h"
#include "osal/osal.h"
#include "stressmeter.h"
#include "res.h"
#include "../../../appcore/src/protocol.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#ifndef WIN32
#include <ctime>
#include <unistd.h>
#endif

namespace {
using Color = AppGl::Color;
using Rect = AppGl::Rect;

uint64 processUs() {
#ifdef WIN32
    FILETIME start{}, end{}, kernel{}, user{};
    if (!GetProcessTimes(GetCurrentProcess(), &start, &end, &kernel, &user)) return 0;
    const auto ticks = [](const FILETIME& v) {
        return (static_cast<uint64>(v.dwHighDateTime) << 32) | v.dwLowDateTime;
    };
    return (ticks(kernel) + ticks(user)) / 10;
#else
    timespec value{};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &value)) return 0;
    return static_cast<uint64>(value.tv_sec) * 1000000U + value.tv_nsec / 1000;
#endif
}

unsigned processors() {
#ifdef WIN32
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    return std::max(1U, static_cast<unsigned>(info.dwNumberOfProcessors));
#else
    return static_cast<unsigned>(std::max(1L, sysconf(_SC_NPROCESSORS_ONLN)));
#endif
}
} // namespace

void StressMeter::reset() {
    *this = StressMeter{};
}

unsigned StressMeter::refresh(unsigned fps, unsigned layers, const Totals& totals) {
    const uint64 now = core::measurementTick();
    if (!lastTime || target != fps || passes != layers || totals.replies < previous.replies) {
        reset();
        target = fps;
        passes = layers;
        due = lastTime = now;
        lastCpu = processUs();
        previous = totals;
    }
    errors = totals.errors;
    const uint64 elapsed = now - lastTime;
    if (elapsed >= 1000000U) {
        const uint64 currentCpu = processUs();
        const uint64 count = totals.replies - previous.replies;
        const double seconds = elapsed / 1000000.;
        cpu = lastCpu && currentCpu >= lastCpu
            ? 100. * (currentCpu - lastCpu) / elapsed / processors() : -1.;
        measured = frames / seconds;
        pps = count / seconds;
        mib = (totals.bytes - previous.bytes) / (1048576. * seconds);
        rtt = count ? (totals.latencyUs - previous.latencyUs) / (1000. * count) : 0.;
        previous = totals;
        frames = 0;
        lastTime = now;
        lastCpu = currentCpu;
    }
    // Count only scheduled updates that reach the title draw callback.
    pendingFrame = true;
    phase = (now % 12000000U) * (6.283185307179586 / 12000000.);
    const unsigned period = 1000000U / fps;
    due += period;
    if (due <= now) due = now + period;
    return std::max(1U, core::remainingMs(due, now));
}

void StressMeter::drawTitle(AppGl& cr, const Rect& box) {
    if (pendingFrame) {
        ++frames;
        pendingFrame = false;
    }
    const Color aqua(.38, .98, .83), white(.95, .99, 1.);
    cr.fill_rect_rgba(box, Color(.015, .054, .095, .89));
    const double badge = box.w >= 740 ? 96. : 68.;
    cr.fill_rect_rgba(box.x, box.y, badge, box.h, Color(.04, .46, .41, .64));
    cr.fill_rect_rgba(box.x, box.y + box.h - 2., badge, 2., aqua);
    cr.set_font(res.f.gothic_B.crf, 13.);
    cr.show_text("STRESS", white, Rect(box.x, box.y, badge, box.h));
    const char* labels[] = {"APP CPU", "FPS", "RX pps", "RX MiB/s", "RTT ms", "ERR"};
    char values[6][32]{};
    if (cpu >= 0.) std::snprintf(values[0], sizeof(values[0]), "%.1f%%", cpu);
    else std::snprintf(values[0], sizeof(values[0]), "--");
    std::snprintf(values[1], sizeof(values[1]), "%.0f / %u", measured, target);
    std::snprintf(values[2], sizeof(values[2]), "%.0f", pps);
    std::snprintf(values[3], sizeof(values[3]), "%.2f", mib);
    if (pps > 0.) std::snprintf(values[4], sizeof(values[4]), "%.3f", rtt);
    else std::snprintf(values[4], sizeof(values[4]), "--");
    std::snprintf(values[5], sizeof(values[5]), "%llu", static_cast<unsigned long long>(errors));
    const double w = (box.w - badge) / 6.;
    for (int i = 0; i < 6; ++i) {
        const double x = box.x + badge + i * w;
        if (i) cr.fill_rect_rgba(x, box.y + 6., 1., box.h - 12., Color(.55, .83, .91, .2));
        cr.set_font(res.f.gothic.crf, 11.);
        cr.show_text(labels[i], Color(.71, .83, .90), Rect(x, box.y, w, 15.));
        cr.set_font(res.f.gothic_B.crf, w < 90. ? 13. : 15.);
        const Color ink = i == 5 && errors ? Color(1., .55, .38) : i == 1 || i == 3 ? aqua : white;
        cr.show_text(values[i], ink, Rect(x, box.y + 14., w, 21.));
    }
}

void StressMeter::drawLayers(ExCanvas* canvas, const ExRegion* damage, const ExRect& box) const {
    if (!passes) return;
    AppGl cr(canvas, damage);
    const double alpha = std::min(.11, 1.6 / passes);
    const Color colors[] = {Color(.02, .68, .70, alpha), Color(.09, .32, .86, alpha),
                            Color(.42, .20, .75, alpha), Color(.06, .58, .42, alpha)};
    // Every pass blends real pixels behind the controls. Keep the UI legible
    // even when many overlapping layers are requested.
    for (unsigned i = 0; i < passes; ++i) {
        const double angle = phase + i * 2.399963;
        const double x = box.x + box.w * (.10 + .10 * std::cos(angle));
        const double y = box.y + box.h * (.14 + .14 * std::sin(angle * 2.));
        cr.fill_rect_rgba(x, y, box.w * .80, box.h * .72, colors[i % 4]);
        cr.fill_rect_rgba(x, y, box.w * .80, 1., Color(.48, .94, .96, .32));
    }
}
