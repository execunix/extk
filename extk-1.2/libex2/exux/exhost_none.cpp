/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// ExHost backend: none (Linux framebuffer build). Only Headless hosts can be opened.

#include "exhost_p.h"

#if !defined(CONF_X11) && !defined(WIN32)

#include <cstdio>

struct ExHost::Platform {
};

bool ExHost::platOpen() {
    fprintf(stderr, "ExHost: this build has no display backend (build with CONF_X11=y)\n");
    return false;
}

void ExHost::platClose() {
}

void ExHost::platFinish() {
    delete plat;
    plat = nullptr;
}

std::string ExHost::platDisplayName() const {
    return std::string();
}

void ExHost::platResized() {
}

void ExHost::platPresent(const ExRegion* updateRgn) {
    (void)updateRgn;
    (void)win->render();
}

#endif // !CONF_X11 && !WIN32
