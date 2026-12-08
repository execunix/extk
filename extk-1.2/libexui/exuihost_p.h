/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exuihost_p_h__
#define __exuihost_p_h__

// Private to the ExUiHost implementation (exuihost*.cpp).

#include "exuihost.h"

// The top level window: backdrop, canvas; presenting is done by the backend.
//
class ExUiHostWindow : public ExWindow {
public:
    explicit ExUiHostWindow(ExUiHost* h) noexcept : ExWindow(), host(h) {}

    void initCanvas(const char* name, int32 w, int32 h) {
        (void)init(name, w, h);
        canvas = new ExCanvas;
        (void)canvas->init(w, h);
        drawFunc = ExDrawFunc(this, &ExUiHostWindow::onDrawBackdrop);
        flushFunc = ExFlushFunc(this, &ExUiHostWindow::onFlushHost);
        setOpaque(true);
    }

    void resizeCanvas(int32 w, int32 h) {
        (void)canvas->resize(w, h);
        setArea(ExRect(0, 0, w, h));
        host->platResized();
    }

    int32 width() const { return area.w; }
    int32 height() const { return area.h; }

    void onDrawBackdrop(ExCanvas* cv, const ExWgtRes* wgtres, const ExRegion* damage) {
        ExCairo cr(cv, damage);
        const uint32 c = host->backdrop;
        cr.fill_rect_rgba(ExCairo::Rect(wgtres->calcRect()),
                          ExCairo::Color(FD8V((c >> 16) & 0xFFU), FD8V((c >> 8) & 0xFFU), FD8V(c & 0xFFU), 1.));
    }

    void onFlushHost(ExUiHostWindow* w, const ExRegion* updateRgn) {
        if (host->onFrame) {
            host->onFrame();
        }
        host->platPresent(updateRgn);
    }

    // backends call the default Win32 flush (render + SetDIBitsToDevice)
    void defaultFlush(const ExRegion* updateRgn) { onExFlush(this, updateRgn); }

    ExUiHost* host;
};

// Main-thread watch used by the (argc, argv) host.
ExWatch& exuiHostWatch();

#endif//__exuihost_p_h__
