/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// EtHost backend: none (Linux framebuffer build). Only Headless hosts can be opened.

#include "ethost_p.h"

#if !defined(CONF_X11) && !defined(WIN32)

#include <cstdio>

struct EtHost::Platform {
};

bool EtHost::platOpen(const std::string& title, int32 w, int32 h) {
    (void)title;
    (void)w;
    (void)h;
    fprintf(stderr, "EtHost: this build has no display backend (build with CONF_X11=y)\n");
    return false;
}

void EtHost::platClose() {
}

void EtHost::platFinish() {
    delete plat;
    plat = nullptr;
}

void EtHost::platSetTitle(const std::string& title) {
    (void)title;
}

std::string EtHost::platDisplayName() const {
    return std::string();
}

void EtHost::platResized() {
}

void EtHost::platPresent(const ExRegion* updateRgn) {
    (void)updateRgn;
    (void)win->render();
}

#endif // !CONF_X11 && !WIN32
