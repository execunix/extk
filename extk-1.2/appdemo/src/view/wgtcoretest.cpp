/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "osal/osal.h"
#include "wgtcoretest.h"
#include "res.h"
#include "watch.h"
#include <algorithm>

bool WgtCoreTest::init() {
    ExWidget::init(nullptr, "AppcoreResults");
    setFlags(Ex_Visible, Ex_BitFalse);
    setFlags(Ex_Selectable);
    drawFunc = ExDrawFunc(this, &WgtCoreTest::onDraw);
    dismiss.init(this, "DismissResults");
    dismiss.setFlags(Ex_Selectable | Ex_AutoHighlight);
    dismiss.drawFunc = ExDrawFunc(this, &WgtCoreTest::onDraw);
    pollTimer.initBound(exWatchDisp, this, &WgtCoreTest::onTimer);
    return bool(dismiss.tryAddListenerCopy(gWatchGui.cbpool,
                ExCallback(this, &WgtCoreTest::onDismiss), Ex_CbActivate));
}

void WgtCoreTest::arrange(const ExRect& space) {
    const int w = std::min(480, space.w - 12);
    const int h = std::min(268, space.h);
    ExRect rect(space.x + (space.w - w) / 2, space.y + (space.h - h) / 2, w, h);
    layout(rect);
    dismiss.layout(rect.set(w - 76, 7, 64, 24));
}

void WgtCoreTest::run(ExWindow& window) {
    if (test.running()) return;
    if (!getParent()) window.attachTail(this);
    setVisible(true);
    report = {};
    if (test.start()) pollTimer.start(10, 30);
    damage();
    dismiss.damage();
}

uint32 WgtCoreTest::onTimer(ExTimer*, ExCbInfo*) {
    if (test.poll()) return Ex_Continue;
    report.read(test.output(), test.exitCode());
    damage();
    dismiss.damage();
    return Ex_Break;
}

void WgtCoreTest::onWidgetDestroyed() {
    pollTimer.fini();
    test.stop();
}

void WgtCoreTest::close() {
    pollTimer.stop();
    test.stop();
    setVisible(false);
    detachParent();
}

uint32 WgtCoreTest::onDismiss(ExWidget*, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) close();
    return Ex_Continue;
}

void WgtCoreTest::onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage) {
    using Color = ExglColor;
    using Rect = ExglRect;
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    const Rect box(widget->calcRect());
    const Color white(.94, .98, 1.);
    const Color muted(.65, .76, .80);
    const Color line(.19, .31, .35);
    const Color colors[] = {Color(.38, .93, .73), Color(1., .53, .50), Color(1., .81, .42)};
    const char* const labels[] = {"PASS", "FAIL", "SKIP"};
    if (widget == &dismiss) {
        const auto fill = widget->getFlags(Ex_PtrEntered) ? Color(.23, .48, .52) : line;
#if CONF_CAIRO
        cairo_set_source_rgba(gl, fill.r, fill.g, fill.b, fill.a);
        cairo_rectangle(gl, box.x, box.y, box.w, box.h);
        cairo_fill(gl);
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 12.);
#else
        gl.fill_rect_rgba(box, fill);
        gl.set_font(res.f.gothic_B.crf, 12.);
#endif
        exDrawText(gl, test.running() ? "Stop" : "Close", white, box);
        return gl.restoreDraw();
    }
    const double x = box.x, y = box.y, w = box.w, h = box.h;
#if CONF_CAIRO
    cairo_set_source_rgba(gl, .025, .07, .11, .88);
    cairo_rectangle(gl, box.x, box.y, box.w, box.h);
    cairo_fill(gl);
    cairo_set_source_rgba(gl, .10, .29, .33, .62);
    cairo_rectangle(gl, x, y, w, 38.);
    cairo_fill(gl);
    cairo_set_font_face(gl, res.f.gothic_B.crf);
    cairo_set_font_size(gl, 16.);
#else
    gl.fill_rect_rgba(box, Color(.025, .07, .11, .88));
    gl.fill_rect_rgba(x, y, w, 38., Color(.10, .29, .33, .62));
    gl.set_font(res.f.gothic_B.crf, 16.);
#endif
    exDrawText(gl, "appcore   /   Self-test", white, Rect(x + 14, y, w - 96, 38.), ExglText::Left);

    const bool running = test.running();
    if (running || !test.error().empty() || !report.used) {
        char text[96];
        if (running) std::snprintf(text, sizeof(text), "Running appcore self-test ...");
        else if (!test.error().empty()) std::snprintf(text, sizeof(text), "%s", test.error().c_str());
        else std::snprintf(text, sizeof(text), "No test results (exit %d)", test.exitCode());
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 14.);
#else
        gl.set_font(res.f.gothic_B.crf, 14.);
#endif
        exDrawText(gl, text, running ? white : colors[CoreReport::Fail], Rect(x, y + 38, w, h - 38));
        return gl.restoreDraw();
    }

#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic_B.crf);
    cairo_set_font_size(gl, 14.);
#else
    gl.set_font(res.f.gothic_B.crf, 14.);
#endif
    char text[64];
    if (report.complete) {
        for (int i = 0; i < 3; ++i) {
            std::snprintf(text, sizeof(text), "%u  %s", report.counts[i], labels[i]);
            exDrawText(gl, text, colors[i], Rect(x + i * w / 3, y + 38, w / 3, 32.));
        }
    } else {
        std::snprintf(text, sizeof(text), "Incomplete report (exit %d)", test.exitCode());
        exDrawText(gl, text, colors[CoreReport::Fail], Rect(x, y + 38, w, 32.));
    }
#if CONF_CAIRO
    cairo_set_source_rgba(gl, line.r, line.g, line.b, line.a);
    cairo_rectangle(gl, x + 12, y + 70, w - 24, 1.);
    cairo_fill(gl);
    cairo_rectangle(gl, x + w / 2, y + 78, 1., h - 90);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(x + 12, y + 70, w - 24, 1., line);
    gl.fill_rect_rgba(x + w / 2, y + 78, 1., h - 90, line);
#endif
    const double rowHeight = (h - 80) / 6;
    for (size_t i = 0; i < report.used; ++i) {
        const auto& row = report.rows[i];
        const double l = x + 14 + (i / 6) * (w / 2);
        const double t = y + 75 + (i % 6) * rowHeight;
        const double width = w / 2 - 28;
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic.crf);
        cairo_set_font_size(gl, 12.);
#else
        gl.set_font(res.f.gothic.crf, 12.);
#endif
        exDrawText(gl, row.name, white, Rect(l, t, width, rowHeight), ExglText::Left);
        exDrawText(gl, row.duration, muted, Rect(l, t, width - 47, rowHeight), ExglText::Right);
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 12.);
#else
        gl.set_font(res.f.gothic_B.crf, 12.);
#endif
        exDrawText(gl, labels[row.verdict], colors[row.verdict], Rect(l, t, width, rowHeight), ExglText::Right);
    }
    gl.restoreDraw();
}
