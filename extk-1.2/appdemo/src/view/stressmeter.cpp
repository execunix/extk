/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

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

const StressMeter::Title& StressMeter::measureTitle(DemoGl& gl, char (&values)[6][32]) {
    if (pendingFrame) {
        ++frames;
        pendingFrame = false;
    }
    if (!badgeFace || badgeFace != res.f.gothic_B.crf) {
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 13.);
#else
        gl.set_font(res.f.gothic_B.crf, 13.);
#endif
        title.badge = gl.textMetrics("STRESS");
        badgeFace = res.f.gothic_B.crf;
    }
    if (!labelFace || labelFace != res.f.gothic.crf) {
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic.crf);
        cairo_set_font_size(gl, 11.);
#else
        gl.set_font(res.f.gothic.crf, 11.);
#endif
        for (int i = 0; i < 6; ++i)
            title.label[i] = gl.textMetrics(Title::labels[i]);
        labelFace = res.f.gothic.crf;
    }
    if (cpu >= 0.) std::snprintf(values[0], sizeof(values[0]), "%.1f%%", cpu);
    else std::snprintf(values[0], sizeof(values[0]), "--");
    std::snprintf(values[1], sizeof(values[1]), "%.0f / %u", measured, target);
    std::snprintf(values[2], sizeof(values[2]), "%.0f", pps);
    std::snprintf(values[3], sizeof(values[3]), "%.2f", mib);
    if (pps > 0.) std::snprintf(values[4], sizeof(values[4]), "%.3f", rtt);
    else std::snprintf(values[4], sizeof(values[4]), "--");
    std::snprintf(values[5], sizeof(values[5]), "%llu", static_cast<unsigned long long>(errors));
    title.hasErrors = errors != 0;
    return title;
}
