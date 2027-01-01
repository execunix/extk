/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exhost_p_h__
#define __exhost_p_h__

// Private to the ExHost implementation (exhost*.cpp).

#include "exhost.h"
#include "exbasic.h"

#include <memory>

// The top level window: backdrop, canvas; presenting is done by the backend.
//
class ExHostWindow : public ExWindow {
public:
    explicit ExHostWindow(ExHost* h) noexcept : ExWindow(), host(h) {}

    bool initCanvas(const char* name, int32 w, int32 h) {
        (void)init(name, w, h);
        canvas = new ExCanvas;
        if (!canvas->init(w, h)) return false;
        drawFunc = ExDrawFunc(this, &ExHostWindow::onDrawBackdrop);
        flushFunc = ExFlushFunc(this, &ExHostWindow::onFlushHost);
        setOpaque(true);
        return true;
    }

    bool resizeCanvas(int32 w, int32 h) {
        std::unique_ptr<ExCanvas> previous;
        // Reuse the buffer only if the new area fits in both dimensions. Combining the
        // largest width and height from different sizes wastes space on aspect changes.
        if (w > canvas->fbo.width || h > canvas->fbo.height) {
            auto next = std::make_unique<ExCanvas>();
            if (!next->init(w, h)) return false;
            next->origin = canvas->origin;
            next->dc = canvas->dc;
            // Keep the existing pixels alive until the backend releases its reference.
            previous.reset(canvas);
            canvas = next.release();
        }
        setArea(ExRect(0, 0, w, h));
        for (ExWidget* child = getChildHead(); child != nullptr; child = child->getBroNext()) {
            if (ExIsBase<ExScreen>(child)) {
                static_cast<ExScreen*>(child)->setGeometry(0, 0, w, h);
            }
        }
        host->platResized();
        return true;
    }

    int32 width() const noexcept { return area.w; }
    int32 height() const noexcept { return area.h; }

    void onDrawBackdrop(ExCanvas* cv, const ExWgtRes* wgtres, const ExRegion* damage) {
        ExglCtx& gl = cv->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        const uint32 c = host->backdrop;
        gl.fill_rect_rgba(ExglCtx::Rect(wgtres->calcRect()),
                          ExglCtx::Color(FD8V((c >> 16) & 0xFFU), FD8V((c >> 8) & 0xFFU), FD8V(c & 0xFFU), 1.));
        gl.restoreDraw();
    }

    void onFlushHost(ExHostWindow* w, const ExRegion* updateRgn) {
        if (host->onFrame.linked()) {
            const auto alive = lifetime();
            ExHostFrame frame;
            if (!host->onFrame.invoke(host, &frame) || alive.expired()) return;
        }
        host->platPresent(updateRgn);
    }

    // backends call the default Win32 flush (render + SetDIBitsToDevice)
    void defaultFlush(const ExRegion* updateRgn) { onExFlush(this, updateRgn); }

    ExHost* host;
};

#endif//__exhost_p_h__
