/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// ExUiHost: the platform independent part. The backend (window system) is in
// exuihost_x11.cpp, exuihost_w32.cpp or exuihost_none.cpp; exactly one of them is compiled.

#include "exuihost_p.h"
#include "exuiplat.h"

#include <clocale>
#include <cstdio>
#include <cstdlib>

namespace {

class HostWatch : public ExWatch {
public:
    HostWatch() noexcept : ExWatch("UiHost") {}
    bool cleanup() {
        tid = 0U; // the main thread is not joinable
        return ExWatch::fini();
    }
};

HostWatch gHostWatch;

} // namespace

ExWatch& exuiHostWatch() {
    return gHostWatch;
}

ExUiHost::ExUiHost(int argc, char* argv[])
    : ownsApp(true), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
    (void)setlocale(LC_ALL, "");
    exuiConsoleUtf8();
    dprint_verbose = 0;
    exuiAppInit(&gHostWatch, argc, argv);
    (void)gHostWatch.init(16UL, 0UL); // main thread only
}

ExUiHost::ExUiHost()
    : ownsApp(false), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
}

ExUiHost::~ExUiHost() {
    if (ownsApp && !finished) {
        (void)finish(EXIT_FAILURE); // returning from main() without run(): shut down cleanly
    }
    close();
}

ExWindow* ExUiHost::window() const {
    return win;
}

bool ExUiHost::hasDisplay() const {
    return plat != nullptr;
}

std::string ExUiHost::displayName() const {
    return hasDisplay() ? platDisplayName() : std::string();
}

void ExUiHost::setTitle(const std::string& title) {
    if (win != nullptr && hasDisplay()) {
        platSetTitle(title);
    }
}

bool ExUiHost::open(const std::string& title, int32 w, int32 h, uint32 fl) {
    if (win != nullptr) {
        return false;
    }
    flags = fl;
    win = new ExUiHostWindow(this);
    win->initCanvas(title.c_str(), w, h);
    if ((flags & Headless) != 0U) {
        return true;
    }
    return platOpen(title, w, h); // creates plat on success
}

void ExUiHost::resizeTo(int32 w, int32 h) {
    if (win == nullptr || w <= 0 || h <= 0 || (w == win->width() && h == win->height())) {
        return;
    }
    win->resizeCanvas(w, h);
    if (onResize) {
        onResize(w, h);
    }
}

void ExUiHost::quit(int rc) {
    exitCode = rc;
    ExQuitMainLoop();
    if (exWatchMain != nullptr) {
        (void)exWatchMain->setHalt();
    }
}

int ExUiHost::run() {
    int rc = EXIT_FAILURE;
    if (win != nullptr && hasDisplay()) {
        (void)ExMainLoop();
        rc = exitCode;
    }
    return finish(rc);
}

int ExUiHost::finish(int rc) {
    close();
    if (ownsApp && !finished) {
        finished = true;
        fflush(stdout);
        fflush(stderr);
        (void)gHostWatch.cleanup();
        ExApp::fini(rc); // does not return
    }
    return rc;
}

void ExUiHost::close() {
    if (win == nullptr) {
        return;
    }
    if (plat != nullptr) {
        platClose();
    }
    if (ExApp::mainWnd == win) {
        ExApp::mainWnd = nullptr;
    }
    (void)win->destroy();
    ExApp::collect();
    delete win;
    win = nullptr;
    ExUiRes::get().clear();
    if (plat != nullptr) {
        platFinish();
    }
}
