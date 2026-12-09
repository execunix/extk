/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// EtHost: the platform independent part. The backend (window system) is in
// ethost_x11.cpp, ethost_w32.cpp or ethost_none.cpp; exactly one of them is compiled.

#include "ethost_p.h"
#include "etplat.h"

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

ExWatch& etHostWatch() {
    return gHostWatch;
}

EtHost::EtHost(int argc, char* argv[])
    : ownsApp(true), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
    (void)setlocale(LC_ALL, "");
    etConsoleUtf8();
    dprint_verbose = 0;
    etAppInit(&gHostWatch, argc, argv);
    (void)gHostWatch.init(16UL, 0UL); // main thread only
}

EtHost::EtHost()
    : ownsApp(false), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
}

EtHost::~EtHost() {
    if (ownsApp && !finished) {
        (void)finish(EXIT_FAILURE); // returning from main() without run(): shut down cleanly
    }
    close();
}

ExWindow* EtHost::window() const {
    return win;
}

bool EtHost::hasDisplay() const {
    return plat != nullptr;
}

std::string EtHost::displayName() const {
    return hasDisplay() ? platDisplayName() : std::string();
}

void EtHost::setTitle(const std::string& title) {
    if (win != nullptr && hasDisplay()) {
        platSetTitle(title);
    }
}

bool EtHost::open(const std::string& title, int32 w, int32 h, uint32 fl) {
    if (win != nullptr) {
        return false;
    }
    flags = fl;
    win = new EtHostWindow(this);
    win->initCanvas(title.c_str(), w, h);
    if ((flags & Headless) != 0U) {
        return true;
    }
    return platOpen(title, w, h); // creates plat on success
}

void EtHost::resizeTo(int32 w, int32 h) {
    if (win == nullptr || w <= 0 || h <= 0 || (w == win->width() && h == win->height())) {
        return;
    }
    win->resizeCanvas(w, h);
    if (onResize) {
        onResize(w, h);
    }
}

void EtHost::quit(int rc) {
    exitCode = rc;
    ExQuitMainLoop();
    if (exWatchMain != nullptr) {
        (void)exWatchMain->setHalt();
    }
}

int EtHost::run() {
    int rc = EXIT_FAILURE;
    if (win != nullptr && hasDisplay()) {
        (void)ExMainLoop();
        rc = exitCode;
    }
    return finish(rc);
}

int EtHost::finish(int rc) {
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

void EtHost::close() {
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
    EtRes::get().clear();
    if (plat != nullptr) {
        platFinish();
    }
}
