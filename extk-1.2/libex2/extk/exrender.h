/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exrender_h__
#define __exrender_h__

#include "exwindow.h"

// ExRender
//
struct ExRender {

    // Compatibility entry point. Widget callbacks always run on the GUI thread.
    static void render4MT(ExCanvas* canvas, ExWidget* widget);

    struct Culling4ST {
        ExRegion exposeAcc;
        ExRegion opaqueAcc;
        bool failed = false;
        void startCull(ExWidget* w, ExCanvas* canvas);
        void visit(ExWidget* w, bool inherited, ExCanvas* target);
        void contents(ExWidget* w, bool changed, ExCanvas* target);
        void layer(ExWidget* w, bool changed, ExBox oldExtent);
        static void hide(ExWidget* w) noexcept;
    };
    struct Drawing4ST {
        ExCanvas* canvas;
        ExRegion damageRgn;
        explicit Drawing4ST(ExCanvas* canvas) noexcept : canvas(canvas), damageRgn() {}
        void startDraw(ExWidget* w);
        void drawWidget(ExWidget* w, const ExRegion& visible);
        void drawRecurs(ExWidget* w); // back to front
    };
    static void render(ExCanvas* canvas, ExWidget* widget);
    // Receives the final damage after culling. Use a region separate from canvas->update.
    static void render(ExCanvas* canvas, ExWidget* widget, ExRegion* painted);
private:
    static void discard(ExCanvas* canvas, ExWidget* root, ExRegion* painted) noexcept;

};

#endif//__exrender_h__
