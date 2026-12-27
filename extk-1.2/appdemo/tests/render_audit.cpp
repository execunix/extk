/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// GNU ld wrapper around the two ExRender::render overloads. Audit the
// calling thread only. X11/driver output occurs after these functions.
#include <cstdio>
#include "render_alloc.h"

class ExCanvas;
class ExWidget;
struct ExRegion;
namespace {
size_t frames;
struct Scope {
    bool previous = counting;
    Scope() { counting = true; }
    ~Scope() {
        counting = previous;
        if (!previous) ++frames;
    }
};

struct Report {
    ~Report() {
        fprintf(stderr, "AUDIT frames=%zu alloc=%zu free=%zu bytes=%zu\n",
                frames, allocations, releases, bytes);
    }
} report;
}

extern "C" {
void __real__ZN8ExRender6renderEP8ExCanvasP8ExWidget(ExCanvas*, ExWidget*);
void __real__ZN8ExRender6renderEP8ExCanvasP8ExWidgetP8ExRegion(ExCanvas*, ExWidget*, ExRegion*);
void __wrap__ZN8ExRender6renderEP8ExCanvasP8ExWidget(ExCanvas* c, ExWidget* w) {
    Scope watch;
    __real__ZN8ExRender6renderEP8ExCanvasP8ExWidget(c, w);
}
void __wrap__ZN8ExRender6renderEP8ExCanvasP8ExWidgetP8ExRegion(ExCanvas* c, ExWidget* w, ExRegion* r) {
    Scope watch;
    __real__ZN8ExRender6renderEP8ExCanvasP8ExWidgetP8ExRegion(c, w, r);
}
}
