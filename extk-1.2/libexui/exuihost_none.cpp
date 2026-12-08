/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// ExUiHost backend: none (Linux framebuffer build). Only Headless hosts can be opened.

#include "exuihost_p.h"

#if !defined(CONF_X11) && !defined(WIN32)

#include <cstdio>

struct ExUiHost::Platform {
};

bool ExUiHost::platOpen(const std::string& title, int32 w, int32 h) {
    (void)title;
    (void)w;
    (void)h;
    fprintf(stderr, "ExUiHost: this build has no display backend (build with CONF_X11=y)\n");
    return false;
}

void ExUiHost::platClose() {
}

void ExUiHost::platFinish() {
    delete plat;
    plat = nullptr;
}

void ExUiHost::platSetTitle(const std::string& title) {
    (void)title;
}

std::string ExUiHost::platDisplayName() const {
    return std::string();
}

void ExUiHost::platResized() {
}

void ExUiHost::platPresent(const ExRegion* updateRgn) {
    (void)updateRgn;
    (void)win->render();
}

#endif // !CONF_X11 && !WIN32
