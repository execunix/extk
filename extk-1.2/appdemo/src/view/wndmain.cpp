/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "osal/osal.h"
#include <algorithm>
#include <cstring>
#include <iterator>
#include "wgtsetup.h"
#include "wndmain.h"
#include "wndtest.h"
#include "message.h"
#include "watch.h"
#include "env.h"
#include "res.h"
#ifdef EX_RENDER_EXGL
#include <exglfont.h>
#endif

bool WgtTitle::init(ExWindow* window) {
    ExRect rc;
    ExWidget::init(window, "WgtTitle", &rc.set(0, 0, 800, 36));
    setTitle(ExCPUTF8(L"Welcome to Rectangles and Callbacks 세계로..."));
    //setTitle("Welcome to Rectangles and Callbacks 세계로...");
    //setTitle("Welcome to Rectangles and Callbacks World.");
    setFlags(Ex_Selectable);
    drawFunc = ExDrawFunc(this, &WgtTitle::onDrawTitle);
    return bool(tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WgtTitle::onLayout), Ex_CbLayout));
}

uint32 WgtTitle::onLayout(WgtTitle* widget, ExCbInfo* cbinfo) {
    //ExRect* expand = (ExRect*)cbinfo->data;
    return Ex_Continue;
}

void WgtTitle::onDrawTitle(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgtres->calcRect());

    if (meter && meter->active()) {
        meter->drawTitle(cr, rc);
        return;
    }
    cr.fill_rect_rgba(rc, ExCairo::Color(.2f, .2f, .2f, .5f));

    rc.w -= 48.f;
    cr.set_font(res.f.gothic_B.crf, rc.h * .5f);
    ExCairo::Point pt = cr.text_align(title, rc, ExCairo::Right | ExCairo::VCenter);
#if 0
    cr_move_to(cr, pt.x + 2.f, pt.y + 2.f);
    cr_set_source_rgb(cr, .2f, .2f, .2f);
    cr_text_path(cr, title);
    cr_set_line_width(cr, 2.f);
    cr_stroke(cr);
#else
    cr.show_text(title, ExCairo::Color(.2f), ExCairo::Point(pt.x + 2.f, pt.y + 2.f));
#endif
    cr.show_text(title, ExCairo::Color(1.f), pt);
}

static uint32
onUnrealized(void* data, ExWidget* w, ExCbInfo* cbinfo) {
    dprint("onUnrealized()\n");
    return Ex_Continue;
}

static uint32
onRealized(WndMain* data, ExWindow* w, ExCbInfo* cbinfo) {
    dprint("onRealized()\n");
    //GetLocalTime(&app.tm);
    return Ex_Continue;
}

static void
onDrawBkgd(void* data, ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    dprint("onDrawBkgd()\n");
}

void WndMain::onDrawBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    if (wgtres == this) {
        ExRegion rgn(*damage);
        rgn.subtract(ExBox(img_pt0.x, img_pt0.y, res.i.bg0.width + img_pt0.x, res.i.bg0.height + img_pt0.y));
#if 1
        for (int i = 0; i < rgn.n_boxes; i++) {
            uint32 fill = ((uint64)wgtres) & 0xffffffU;
            canvas->gc.fillBox(&rgn.boxes[i], fill);
        }
#endif
#if 1
        if (res.i.bg0.bits) {
            for (int i = 0; i < damage->n_boxes; i++) {
                const ExBox& bx = damage->boxes[i];
                canvas->gc.blitRgb(bx.l, bx.t, bx.width(), bx.height(),
                                    &res.i.bg0, bx.l - img_pt0.x, bx.t - img_pt0.y);
            }
        }
#endif
        channels.meter.drawLayers(canvas, damage, wgtres->calcRect());
    } else if (wgtres == &wgtBkgd) {
        if (!res.i.bg1.bits) return;
        if (wgtres->isOpaque()) {
            const ExPoint& pt = wgtres->calcRect().u.pt;
            for (int i = 0; i < damage->n_boxes; i++) {
                const ExBox& bx = damage->boxes[i];
                canvas->gc.blitRgb(bx.l, bx.t, bx.width(), bx.height(),
                                    &res.i.bg1, bx.l - pt.x, bx.t - pt.y);
            }
        } else if (res.i.bg1.crs) {
            ExCairo::Rect rc(wgtres->calcRect());
            ExCairo cr(canvas, damage);
            cr_set_source_surface(cr, res.i.bg1.crs, rc.x, rc.y);
            cr_paint_with_alpha(cr, Res::backgroundAlpha);
        }
    }
}

void WndMain::onDrawTrap(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    static int id = 0;
    static uint32 color[7] = { 0xff, 0xff00, 0xff0000, 0xffff, 0xff00ff, 0xffff00, 0xffffff };
    for (int i = 0; i < damage->n_boxes; i++) {
        ExBox bx = damage->boxes[i];
        bx.move(-canvas->origin.x, -canvas->origin.y);
        canvas->gc.drawBox(&bx, color[id]);
    }
    id = (id < 6) ? id + 1 : 0;
}

#define USE_PATTERN_BTN 1
#define USE_ALPHA_BTN 1

void WndMain::onDrawBtns(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgtres->calcRect());
    ExCairo::Point p2(rc.p2());

    cr_new_path(cr);
    cr_move_to(cr, rc.x + 4, rc.y + 1);
    cr_line_to(cr, p2.x - 4, rc.y + 1);
    cr_line_to(cr, p2.x - 1, rc.y + 4);
    cr_line_to(cr, p2.x - 1, p2.y - 4);
    cr_line_to(cr, p2.x - 4, p2.y - 1);
    cr_line_to(cr, rc.x + 4, p2.y - 1);
    cr_line_to(cr, rc.x + 1, p2.y - 4);
    cr_line_to(cr, rc.x + 1, rc.y + 4);
    cr_close_path(cr);

    ExCairo::Color pc0; // pattern color offset 0.f
    ExCairo::Color pc1; // pattern color offset 1.f
    if (wgtres->getFlags(Ex_PtrEntered)) {
        pc0.setv(112, 224, 224, 255);
        pc1.setv(64, 128, 128, 128);
    } else {
        pc0.setv(64, 128, 128, 255);
        pc1.setv(16, 64, 64, 128);
    }
#if USE_PATTERN_BTN
    cr_pattern_t* crp = cr.linear(rc.x, rc.y, p2.x, p2.y);
#if USE_ALPHA_BTN
    cr_pattern_add_color_stop_rgba(crp, 0.f, pc0.r, pc0.g, pc0.b, pc0.a);
    cr_pattern_add_color_stop_rgba(crp, 1.f, pc1.r, pc1.g, pc1.b, pc1.a);
#else
    cr_pattern_add_color_stop_rgb(crp, 0.f, pc0.r, pc0.g, pc0.b);
    cr_pattern_add_color_stop_rgb(crp, 1.f, pc1.r, pc1.g, pc1.b);
#endif
    cr_set_source(cr, crp);
#else//USE_PATTERN_BTN
#if USE_ALPHA_BTN
    cr_set_source_rgba(cr, pc0.r, pc0.g, pc0.b, .75f);
#else
    cr_set_source_rgb(cr, pc0.r, pc0.g, pc0.b);
#endif
#endif//USE_PATTERN_BTN
    cr_fill_preserve(cr);

    ExCairo::Color lc; // line color
    if (wgtres->getFlags(Ex_Focused)) {
        lc.setv(64, 255, 64, 255);
    } else if (wgtres->getFlags(Ex_ButPressed)) {
        lc.setv(255, 255, 255, 255);
    } else {
        uint32 c = ((uint64)wgtres) & 0xffffff;
        lc.setv(ExRValue(c), ExGValue(c), ExBValue(c), 255);
    }
    cr_set_line_width(cr, wgtres->getFlags(Ex_Focused) ? 3.6f : 1.2f);
    cr_set_line_join(cr, CR_LINE_JOIN_ROUND);
    cr_set_line_cap(cr, CR_LINE_CAP_ROUND);
    cr_set_antialias(cr, CR_ANTIALIAS_GRAY);
#if USE_ALPHA_BTN
    cr_set_source_rgba(cr, lc.r, lc.g, lc.b, lc.a);
#else
    cr_set_source_rgb(cr, lc.r, lc.g, lc.b);
#endif
    cr_stroke(cr);

    // Keep the widget names stable for enum output and callback tracing.
    static constexpr const char* bottom[] = {"List Widgets", "Right Panel", "Move Left", "Move Right", "Exit"};
    static constexpr const char* left[] = {"Animate", "Setup", "Cursor", "Test Window", "Hold to Log", "Draw Trace"};
    const char* text = wgtres->getName();
    for (size_t i = 0; i < std::size(bottom); ++i)
        if (wgtres == &btns0[i]) text = bottom[i];
    for (size_t i = 0; i < std::size(left); ++i)
        if (wgtres == &btns1[i]) text = left[i];
    if (wgtres == &btns2[0]) text = "Run appcore";
    if (wgtres == &btns2[1]) text = channels.active() ? "Disconnect" : "Connect 4";
    cr.set_font(res.f.gothic.crf, 12.f);
    const auto pt = cr.text_align(text, rc);
    cr.show_text(text, ExCairo::Color(0.f), ExCairo::Point(pt.x + 1, pt.y + 1));
    cr.show_text(text, ExCairo::Color(1.f), pt);

#if USE_PATTERN_BTN
    cr_pattern_destroy(crp);
#endif//USE_PATTERN_BTN
}

void WndMain::onDrawPane(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgtres->calcRect());
    if (wgtres->canvas != nullptr && wgtres->canvas != canvas) {
        cr_set_source_surface(cr, wgtres->canvas->gc.crs, rc.x, rc.y);
        cr_paint(cr);
        return;
    }
    ExCairo::Point p2(rc.p2());

    cr_new_path(cr);
    cr_move_to(cr, rc.x + 4, rc.y + 1);
    cr_line_to(cr, p2.x - 4, rc.y + 1);
    cr_line_to(cr, p2.x - 1, rc.y + 4);
    cr_line_to(cr, p2.x - 1, p2.y - 4);
    cr_line_to(cr, p2.x - 4, p2.y - 1);
    cr_line_to(cr, rc.x + 4, p2.y - 1);
    cr_line_to(cr, rc.x + 1, p2.y - 4);
    cr_line_to(cr, rc.x + 1, rc.y + 4);
    cr_close_path(cr);

    ExCairo::Color pc0; // pattern color offset 0.f
    ExCairo::Color pc1; // pattern color offset 1.f
    pc0.setv(128, 128, 128, 255);
    pc1.setv(77, 77, 77, 128);
    if (wgtres == &panes[0]) {
        pc1.r = FD8V(177);
    } else if (wgtres == &panes[1]) {
        pc1.g = FD8V(177);
    } else if (wgtres == &panes[2]) {
        pc1.b = FD8V(177);
    }
#if USE_PATTERN_BTN
    cr_pattern_t* crp = cr.linear(rc.x, rc.y, p2.x, p2.y);
    if (wgtres->isOpaque()) {
        cr_pattern_add_color_stop_rgb(crp, 0.f, pc0.r, pc0.g, pc0.b);
        cr_pattern_add_color_stop_rgb(crp, 1.f, pc1.r, pc1.g, pc1.b);
    } else {
        cr_pattern_add_color_stop_rgba(crp, 0.f, pc0.r, pc0.g, pc0.b, pc0.a);
        cr_pattern_add_color_stop_rgba(crp, 1.f, pc1.r, pc1.g, pc1.b, pc1.a);
    }
    cr_set_source(cr, crp);
#else//USE_PATTERN_BTN
    if (wgtres->isOpaque())
        cr_set_source_rgb(cr, pc1.r, pc1.g, pc1.b);
    else
        cr_set_source_rgba(cr, pc1.r, pc1.g, pc1.b, pc1.a);
#endif//USE_PATTERN_BTN
    cr_fill_preserve(cr);

    ExCairo::Color lc; // line color
    if (wgtres->getFlags(Ex_Focused)) {
        lc.setv(160, 255, 160, 224);
    } else {
        lc.setv(160, 160, 160, 128);
    }
    cr_set_line_width(cr, wgtres->getFlags(Ex_Focused) ? 3.f : 1.f);
    cr_set_line_join(cr, CR_LINE_JOIN_ROUND);
    cr_set_line_cap(cr, CR_LINE_CAP_ROUND);
    cr_set_antialias(cr, CR_ANTIALIAS_GRAY);
    if (wgtres->isOpaque())
        cr_set_source_rgb(cr, lc.r, lc.g, lc.b);
    else
        cr_set_source_rgba(cr, lc.r, lc.g, lc.b, lc.a);
    cr_stroke(cr);

#if USE_PATTERN_BTN
    cr_pattern_destroy(crp);
#endif//USE_PATTERN_BTN
}

bool WndMain::startFrames(WatchApp& app) {
    // One session per window. Check GUI state before taking the Main Watch lock.
    if (frameSession || getFlags(Ex_Destroyed) || toy.getFlags(Ex_Destroyed)) return false;
    backStartX = wgtBackBtn.area.x;
#ifdef WIN32
    frameWindow = getHwnd();
    if (!frameWindow) return false;
#else
    // post() borrows its callback. Keep one binding on the persistent GUI watch
    // and send only a session number, never a pointer into the view.
    if (!gWatchGui.frameDelivery && !gWatchGui.frameDelivery.bind<ExWatch, const void>(
            [](ExWatch*, const void* token) -> uint32 {
                if (gWndMain) gWndMain->presentFrame(static_cast<uint32>(reinterpret_cast<uintptr_t>(token)));
                return Ex_Continue;
            })) return false;
#endif
    const auto lock = app.guard();
    if (ExIsHalt(app.getHalt())) return false;
    static uint32 nextSession = 0;
    if (!++nextSession) ++nextSession;
    frameSession = nextSession;
    frameWatch = &app;
    toyTimer.init(&app, this, &WndMain::updateFrame);
    backBufUpdater.init(&app, this, &WndMain::updateFrame);
    panelTimer.init(&app, this, &WndMain::updateFrame);
    frameRetry.init(&app, this, &WndMain::updateFrame);
    for (size_t i = 0; i < latest.menus.size(); ++i) {
        fadeTimers[i].init(&app, this, &WndMain::updateFrame);
        fadeTimers[i].u32[0] = static_cast<uint32>(i);
    }
    frameStartMs = ExGetTickCount() / 1000U;
    toyTimer.start(DemoAnimation::toyDelayMs, DemoAnimation::toyPeriodMs);
    backBufUpdater.start(DemoAnimation::backDelayMs, DemoAnimation::motionPeriodMs);
    return true;
}

// Timer callbacks already own the Main Watch lock. GUI code holds it only
// while copying values or changing a reservation, never during a redraw.
uint32 WndMain::updateFrame(ExTimer* timer, ExCbInfo*) {
    if (!frameWatch || ExIsHalt(gWatchGui.getHalt())) return Ex_Break;
    const uint64 now = ExGetTickCount() / 1000U;
    bool repeat = true;
    if (timer == &toyTimer) {
        const auto frame = DemoAnimation::sampleToy((now - frameStartMs) * 1000U);
        if (frame == latest.toy) return Ex_Continue;
        latest.toy = frame;
    } else if (timer == &backBufUpdater) {
        const uint64 steps = DemoAnimation::motionSteps(now - frameStartMs, DemoAnimation::backDelayMs);
        latest.back = DemoAnimation::sampleBack(backStartX, steps);
        latest.updateBack = true;
    } else if (timer == &panelTimer) {
        const uint64 steps = DemoAnimation::motionSteps(now - panelStartMs, DemoAnimation::panelDelayMs);
        if (steps <= panelSteps) return Ex_Continue;
        latest.panel = DemoAnimation::advancePanel(latest.panel, steps - panelSteps);
        latest.movePanel = true;
        panelSteps = steps;
    } else if (timer == &frameRetry) {
        postFrame();
        return Ex_Break;
    } else {
        Fade& fade = latest.menus[timer->u32[0]];
        if (!fade.id) return Ex_Break;
        fade.opacity = DemoAnimation::sampleMenuOpacity((now - fade.startMs) * 1000U);
        repeat = fade.opacity < DemoAnimation::menuOpacity;
    }
    frameChanged = true;
    postFrame();
    return repeat ? Ex_Continue : Ex_Break;
}

void WndMain::postFrame() {
    if (!frameWatch || !frameChanged || framePending || presenting || ExIsHalt(gWatchGui.getHalt())) return;
#ifdef WIN32
    framePending = PostMessageW(frameWindow, WM_APP_FRAME, frameSession, 0) != FALSE;
#else
    framePending = gWatchGui.post(gWatchGui.frameDelivery,
                                 reinterpret_cast<const void*>(static_cast<uintptr_t>(frameSession)));
#endif
    // The last sample of a fade may have no other timer to wake it.
    if (!framePending && !frameRetry.isActive()) frameRetry.start(1U);
}

void WndMain::finishFrame() {
    if (!frameWatch) return;
    const auto lock = frameWatch->guard();
    presenting = false;
    postFrame();
}

void WndMain::stopFrames() {
#ifdef WIN32
    setCursor.fini();
#endif
    if (!frameWatch) return;
    const auto lock = frameWatch->guard();
    frameWatch = nullptr; // Prevent repeats and any further popup registrations.
    framePending = frameChanged = false;
    panelMoving = false;
    frameRetry.fini();
    backBufUpdater.fini();
    panelTimer.fini();
    toyTimer.fini();
    for (auto& timer : fadeTimers) timer.fini();
    latest = {};
#ifdef WIN32
    frameWindow = nullptr;
#endif
}

uint32 WndMain::onToyDestroyed(ExWidget*, ExCbInfo*) {
    if (frameWatch) {
        const auto lock = frameWatch->guard();
        toyTimer.fini();
    }
    return Ex_Remove;
}

uint64 WndMain::startFade() {
    if (!frameWatch) return 0;
    const auto lock = frameWatch->guard();
    for (size_t i = 0; i < latest.menus.size(); ++i) {
        Fade& fade = latest.menus[i];
        if (fade.id) continue;
        if (!++nextFade) ++nextFade;
        fade = {nextFade, ExGetTickCount() / 1000U, 0.};
        fadeTimers[i].start(DemoAnimation::fadePeriodMs, DemoAnimation::fadePeriodMs);
        return fade.id;
    }
    return 0;
}

void WndMain::stopFade(uint64 id) {
    if (!frameWatch) return;
    const auto lock = frameWatch->guard();
    for (size_t i = 0; i < latest.menus.size(); ++i) {
        if (latest.menus[i].id != id) continue;
        fadeTimers[i].stop();
        latest.menus[i] = {};
        break;
    }
}

void WndMain::setPanelMotion(bool moving) {
    if (!frameWatch) return;
    // The displayed position and direction are authoritative after a pause or layout.
    const DemoAnimation::PanelFrame panel{panes[1].area.x, panes[1].area.y, panelReverse};
    const auto lock = frameWatch->guard();
    latest.movePanel = false;
    if (moving) {
        const uint64 now = ExGetTickCount() / 1000U;
        if (!panelMoving) {
            panelStartMs = now;
            panelTimer.start(DemoAnimation::panelDelayMs, DemoAnimation::motionPeriodMs);
        }
        latest.panel = panel;
        panelSteps = DemoAnimation::motionSteps(now - panelStartMs, DemoAnimation::panelDelayMs);
    } else {
        panelTimer.stop();
    }
    panelMoving = moving;
}

void WndMain::presentFrame(uint32 session) {
    if (!frameWatch) return;
    const ExWeakLife alive = lifetime();
    if (alive.expired()) return;
    Frame frame;
    char status[192]{};
    {
        const auto lock = frameWatch->guard();
        if (session != frameSession || !framePending || presenting) return;
        presenting = true;
        framePending = frameChanged = false;
        frame = latest;
        if (*frameWatch->coreStatus())
            exstrncpy(status, frameWatch->coreStatus(), sizeof(status) - 1);
        latest.updateBack = latest.movePanel = false;
    }
    struct Finish {
        WndMain& window;
        const ExWeakLife& alive;
        ~Finish() { if (!alive.expired()) window.finishFrame(); }
    } finish{*this, alive};
    if (this != ExApp::mainWnd || getFlags(Ex_Destroyed) ||
        ExIsHalt(gWatchGui.getHalt())) return;
    bool redraw = false;
    if (*status && std::strcmp(wgtTitle.title, status)) {
        wgtTitle.setTitle(status);
        wgtTitle.damage();
        redraw = true;
    }
    if (!toy.getFlags(Ex_Destroyed) && !(toyFrame == frame.toy)) {
        toyFrame = frame.toy;
        toy.damage();
        redraw = true;
    }
    for (const auto& fade : frame.menus) {
        if (fade.id && wgtMenu.setPopupOpacity(fade.id, fade.opacity)) redraw = true;
    }
    if (frame.movePanel && panelMoving && !panes[1].getFlags(Ex_Destroyed)) {
        panelReverse = frame.panel.reverse;
        panes[1].setPos(ExPoint(frame.panel.x, frame.panel.y));
        redraw = true;
    }
    if (frame.updateBack && !wndBackBuf.getFlags(Ex_Destroyed) && !wgtBackBtn.getFlags(Ex_Destroyed)) {
        backBufCnt = frame.back.offset;
        ExRect ar = wgtBackBtn.area;
        ar.x = frame.back.x;
        wgtBackBtn.setArea(ar);
        wndBackBuf.damage();
        wndBackBuf.flush();
        if (alive.expired()) return;
        redraw = true;
    }
#ifdef WIN32
    // The native move/size loop may not return to ExMainLoop for seconds.
    if (redraw && canvas) flush();
#else
    (void)redraw; // ExMainLoop flushes after draining posts.
#endif
}

#ifdef WIN32
uint32 WndMain::onFrame(WndMain*, ExCbInfo* cbinfo) {
    if (cbinfo->exmsg->message != WM_APP_FRAME) return Ex_Continue;
    cbinfo->exmsg->lResult = 0;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    try {
#endif
        presentFrame(static_cast<uint32>(cbinfo->exmsg->wParam));
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    } catch (...) {
        // Do not unwind across the native window procedure.
        gWatchGui.failDispatch();
    }
#endif
    return Ex_Break;
}
#endif

void WndMain::onDrawToy(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    static const float fs = 16.; // font_size
    static const char* strtbl[2] = {
        "ExeCUnix Project for the Embedded Unix",
        "C.H Park <execunix@gmail.com>"
    };

    const ExBox& bx = wgtres->calcBox();
    const char* const str = strtbl[toyFrame.text];

#ifdef EX_RENDER_EXGL
    // Both strings are ASCII. Match Cairo's 16x layout matrix without
    // building a scaled font or a temporary glyph array on every tick.
    double width = fs * .5;
    for (const char* p = str; p[1]; ++p)
        width += exglAdvance16(res.f.gothic_B.crf, *p) * toyFrame.scale;
    const auto center = bx.center();
    const double delta = toyFrame.delta * (bx.height()/2 * .9f);
    double x = center.x - width * .5;
    ExCairo cr(canvas, damage);
    cr.set_font(res.f.gothic_B.crf, fs);
    cr_set_source_rgba(cr, 1, 1, 1, toyFrame.alpha);
    for (int i = 0; str[i]; ++i) {
        const char glyph[] = {str[i], 0};
        exglText(cr, glyph, x, center.y + fs * .5 + (i % 2 ? delta : -delta));
        x += exglAdvance16(res.f.gothic_B.crf, str[i]) * toyFrame.scale;
    }
#else
    cr_status_t status;
    cr_matrix_t font_matrix, ctm;
    cr_matrix_init_scale(&ctm, fs, fs);
    cr_matrix_init_scale(&font_matrix, fs, fs);
    cr_font_options_t* options = cr_font_options_create();
    cr_glyph_t* glyphs = NULL;
    int num_glyphs = 0;
    int len = (int)strlen(str);
    float delta = bx.height()/2 * .9f;
    cr_scaled_font_t* scaled_font = cr_scaled_font_create(res.f.gothic_B.crf,
        &font_matrix, &ctm, options);
    status = cr_scaled_font_text_to_glyphs(scaled_font, 0, 0, str, len,
                    &glyphs, &num_glyphs);
    if (status == CR_STATUS_SUCCESS) {
        for (int i = 0; i < num_glyphs; i++) {
            glyphs[i].y += toyFrame.delta * (i % 2 ? delta : -delta);
            glyphs[i].x *= toyFrame.scale;
        }
        ExPoint p = bx.center();
        double w = glyphs[num_glyphs - 1].x + fs / 2.f;
        ExCairo cr(canvas, damage);
        cr_translate(cr, p.x - w / 2.f, p.y + fs / 2.f);
        cr.set_font(res.f.gothic_B.crf, fs);
        cr_set_source_rgba(cr, 1, 1, 1, toyFrame.alpha);
        cr_show_glyphs(cr, glyphs, num_glyphs);
        cr_glyph_free(glyphs);
    }
    cr_scaled_font_destroy(scaled_font);
    cr_font_options_destroy(options);
#endif
}

void WndMain::onDrawBackBuf(ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage) {
    if (w == &wgtBackViewer &&
        wndBackBuf.canvas->gc.crs) {
        ExCairo cr(canvas, damage);
        ExCairo::Rect rc(w->calcRect());
        cr_set_source_surface(cr, wndBackBuf.canvas->gc.crs, rc.x, rc.y);
        cr_paint_with_alpha(cr, .75); // for alpha blend
        return;
    }
    if (w == &wndBackBuf &&
        res.i.bg1.crs) { // draw to wndBackBuf canvas
        ExCairo cr(canvas, damage);
        ExCairo::Point pt(-backBufCnt, -backBufCnt);
        cr_set_source_surface(cr, res.i.bg1.crs, 1.5f * pt.x, pt.y);
        cr_paint_with_alpha(cr, .75); // for alpha blend
        return;
    }
}

uint32 WndMain::onLayout(WndMain* widget, ExCbInfo* cbinfo) {
    dprint("%s(%s) %d (%d,%d-%dx%d)\n", _func_, widget->getName(),
           cbinfo->subtype, widget->area.x, widget->area.y, widget->area.w, widget->area.h);
    ExRect ar(0, 0, widget->area.w, widget->area.h);
    ExRect rc;
    if (widget == this) {
        wgtTitle.layout(rc.set(ar.x, ar.y, ar.w, 36));
        ar.offset(0, 36, 0, 0);
        wgtMenu.layout(rc.set(ar.x, ar.y, ar.w, 30));
        ar.offset(0, 30, 0, 0);
        ar.inset(16, 16);
        ExRect a0(ar.x, ar.y, ar.w, ar.h * 12 / 100); a0.y += (ar.h * 88 / 100);
        ExRect a1(ar.x, ar.y, ar.w * 18 / 100, ar.h * 84 / 100);
        ExRect a2(ar.x, ar.y, ar.w * 18 / 100, ar.h * 84 / 100); a2.x += (ar.w * 82 / 100);
        panes[0].layout(a0); // do recurs here
        panes[1].layout(a1); // do recurs here
        if (panelMoving) setPanelMotion(true);
        coreTest.arrange(ExRect(a1.x + a1.w, a1.y, a2.x - a1.x - a1.w, a1.h));
        savedPanelX = a2.x;
        if (channels.active()) a2.x = area.w / 2 - a2.w - 8;
        panes[2].layout(a2); // do recurs here
        channels.arrange(ExRect(area.w / 2, 70, area.w - area.w / 2 - 4, a0.y - 74));
        toy.setPos(ExPoint(ar.center().x - toy.area.w / 2,
                           ar.center().y - toy.area.h / 2));
#if 1 // test opaque
        ExBox opaqBox(0, 0, a0.w, a0.h);
        opaqBox.l += 8; opaqBox.t += 2;
        opaqBox.r -= 8; opaqBox.b -= 2;
        panes[0].setOpaqueRegion(ExRegion(opaqBox));
#else
        //panes[0].setFlags(Ex_Opaque);
#endif
    } else if (widget == &panes[0]) {
#ifdef EX_RENDER_EXGL
        if (!panes[0].canvas || !panes[0].canvas->resize(ar.w, ar.h)) return Ex_Break;
#else
        if (panes[0].canvas == nullptr) {
            panes[0].canvas = new ExCanvas;
        }
        if (panes[0].canvas->gc.width < ar.w ||
            panes[0].canvas->gc.height < ar.h) {
            panes[0].canvas->resize(ar.w, ar.h);
        }
#endif
        float margin_w = ar.w * 2 / 100.f; // 2 %
        float margin_h = ar.h * 8 / 100.f; // 8 %
        ar.inset((int)margin_w, (int)margin_h);
        float gap_x = ar.w * 3 / 100.f; // 3 %
        float grid_x = (ar.w + gap_x) / 5;
        float p_x = (float)ar.x;
        ExSize sz((int)(grid_x - gap_x), ar.h);
        for (int i = 0; i < 5; i++) {
            btns0[i].layout(rc.set(ExPoint((int)p_x, ar.y), sz));
            p_x += grid_x;
        }
    } else if (widget == &panes[1] || widget == &panes[2]) {
        float margin_w = ar.w * 8 / 100.f; // 8 %
        float margin_h = ar.h * 3 / 100.f; // 3 %
        ar.inset((int)margin_w, (int)margin_h);
        float gap_y = ar.h * 4 / 100.f; // 4 %
        float grid_y = (ar.h + gap_y) / 6;
        float p_y = (float)ar.y;
        ExSize sz(ar.w, (int)(grid_y - gap_y));
        ExWidget* btns = widget == &panes[1] ? btns1 : btns2;
        for (int i = 0; i < 6; i++) {
            btns[i].layout(rc.set(ExPoint(ar.x, (int)p_y), sz));
            p_y += grid_y;
        }
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

uint32 WndMain::onActMain(WndMain* widget, ExCbInfo* cbinfo) {
    if (widget == this) {
        static ExPoint but_pt(0);
        ExPoint msg_pt(cbinfo->exmsg->pt);
        if (cbinfo->type == Ex_CbButPress) {
            but_pt = msg_pt; // memory press point
            setCapture(widget);
        } else if (cbinfo->type == Ex_CbPtrMove &&
                   widget->getFlags(Ex_ButPressed)) {
            img_pt0 += (msg_pt - but_pt);
            but_pt = msg_pt;
            damage();
        }
        return Ex_Continue;
    } else if (widget == &panes[0]) {
        static ExPoint but_pt(0);
        ExPoint msg_pt(cbinfo->exmsg->pt);
        if (cbinfo->type == Ex_CbButPress) {
            but_pt = msg_pt; // memory press point
            setCapture(widget);
        } else if (cbinfo->type == Ex_CbPtrMove &&
                   widget->getFlags(Ex_ButPressed)) {
            ExPoint pt = widget->area.u.pt;
            pt += (msg_pt - but_pt);
            but_pt = msg_pt;
            widget->setPos(pt);
        }
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WndMain::onActBkgd(WndMain* widget, ExCbInfo* cbinfo) {
    if (widget == &wgtBkgd) {
        static ExPoint but_pt(0);
        ExPoint msg_pt(cbinfo->exmsg->pt);
        if (cbinfo->type == Ex_CbButPress) {
            but_pt = msg_pt; // memory press point
            //widget->toFront();
            setCapture(widget);
        } else if (cbinfo->type == Ex_CbPtrMove &&
                   widget->getFlags(Ex_ButPressed)) {
            ExPoint pt(wgtBkgd.area.u.pt);
            pt += (msg_pt - but_pt);
            but_pt = msg_pt;
            wgtBkgd.setPos(pt);
        }
        return Ex_Continue;
    }
    return Ex_Continue;
}

static uint32
onEnum(void* data, ExWidget* widget, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbEnumEnter) {
        dprint("enum: %s enter\n", widget->getName());
        return widget->isFlagVisible() ? Ex_Continue : Ex_Discard;
    }
    if (cbinfo->type == Ex_CbEnumLeave) {
        dprint("enum: %s leave\n", widget->getName());
        return widget->isFlagVisible() ? Ex_Continue : Ex_Discard;
    }
    dprint("enum: %s invalid *****************\n", widget->getName());
    return Ex_Break;
}

uint32 WndMain::onActBtns(ExWidget* widget, ExCbInfo* cbinfo) {
    dprint0("WndMain::onActBtns %s %d %d\n",
            widget->getName(), cbinfo->type, cbinfo->subtype);
    if (cbinfo->type == Ex_CbButPress) {
        giveFocus(widget);
    }
    if (widget == &btns0[0]) {
        if (cbinfo->type == Ex_CbActivate) {
            dprint("*** enumBackToFront\n");
            enumBackToFront(this, this, ExCallback(onEnum, (void*)NULL), NULL);
            dprint("*** enumFrontToBack\n");
            enumFrontToBack(this, this, ExCallback(onEnum, (void*)NULL), NULL);
            return Ex_Continue;
        }
    }
    if (widget == &btns0[1]) {
        if (cbinfo->type == Ex_CbActivate) {
            panes[2].setVisible(!panes[2].isFlagVisible());
            return Ex_Continue;
        }
    }
    if (widget == &btns0[2] || widget == &btns0[3]) {
        if ((cbinfo->type == Ex_CbActivate && cbinfo->subtype == 0) ||
            cbinfo->type == Ex_CbButRepeat) {
            const auto& panel = panes[2].area;
            int x = panel.x + (widget == &btns0[2] ? -10 : 10);
            if (channels.active()) x = std::clamp(x, 0, std::max(0, area.w / 2 - panel.w - 8));
            panes[2].setPos(ExPoint(x, panel.y));
            return Ex_Continue;
        }
    }
    if (widget == &btns0[4]) {
        if (cbinfo->type == Ex_CbActivate) {
            dprint("Ex_Halt\n");
            return Ex_Halt;
        }
    }
    if (widget == &btns1[0]) {
        if (cbinfo->type == Ex_CbActivate) {
            setPanelMotion(!panelMoving);
            return Ex_Continue;
        }
    }
    if (widget == &btns1[1]) {
        if (cbinfo->type == Ex_CbActivate) {
            wgtSetup.showModal(*this, 300, 200);
            return Ex_Continue;
        }
    }
    if (widget == &btns1[2]) {
        if (cbinfo->type == Ex_CbActivate) {
            #ifdef WIN32
            if (setCursor.isActive())
                setCursor.stop();
            else
                setCursor.start(1000U, 1000U);
            #endif // WIN32
            return Ex_Continue;
        }
    }
    if (widget == &btns1[3]) {
        if (cbinfo->type == Ex_CbActivate) {
            WndTest* wndTest = new WndTest;
            wndTest->setFlags(Ex_FreeMemory);
            if (wndTest->start() != 0) wndTest->destroy();
            return Ex_Continue;
        }
    }
    if (widget == &btns1[4]) {
        if (cbinfo->type == Ex_CbButRepeat) {
            dprint("Ex_CbButRepeat %d\n", cbinfo->subtype);
            return Ex_Continue;
        }
    }
    if (widget == &btns1[5]) {
        if (cbinfo->type == Ex_CbActivate) {
            if (!exDrawFuncTrap) {
                exDrawFuncTrap = ExDrawFunc(this, &WndMain::onDrawTrap);
            } else {
                exDrawFuncTrap = ExDrawFunc();
                damage();
            }
            return Ex_Continue;
        }
    }
    if (widget == &btns2[0] && cbinfo->type == Ex_CbActivate && !wgtSetup.isFlagVisible())
        coreTest.run(*this);
    if (widget == &btns2[1] && cbinfo->type == Ex_CbActivate && !wgtSetup.isFlagVisible() && frameWatch) {
        const auto& panel = panes[2].area;
        if (channels.active()) {
            channels.close();
            panes[2].setPos(ExPoint(savedPanelX, panel.y));
        } else {
            savedPanelX = panel.x;
            panes[2].setPos(ExPoint(area.w / 2 - panel.w - 8, panel.y));
            channels.open(gWatchNet);
            if (coreTest.isFlagVisible()) coreTest.toFront();
        }
        widget->damage();
    }
    return Ex_Continue;
}

bool WndMain::initBtn(ExWidget* parent, ExWidget* btn, const char* name) {
    btn->init(parent, name, NULL);
    //btn->setFlags(Ex_Opaque); // test
    btn->setFlags(Ex_FocusRender);
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight);
    btn->drawFunc = ExDrawFunc(this, &WndMain::onDrawBtns);
    return bool(btn->tryAddListenerCopy(gWatchGui.cbpool,
                                          ExCallback(this, &WndMain::onActBtns), Ex_CbActivate));
}

uint32 WndMain::onDestroyed(WndMain* w, ExCbInfo* cbinfo) {
    dprint("%s()\n", _func_);
    exassert(w == this);
    stopFrames();
    // finiRes();
    // saveEnv();
    return Ex_Continue;
}

uint32 WndMain::onRbtnDown(WndMain* w, ExCbInfo* cbinfo) {
    if (cbinfo->exmsg->message == WM_RBUTTONDOWN) {
        ExWidget* w = getPointOwner(cbinfo->exmsg->pt);
        if (w == &wgtBackViewer ||
            w == &wgtBkgd) {
            w->toBack();
        }
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WndMain::onHandler(WndMain* w, ExCbInfo* cbinfo) {
    dprint("handler WM_0x%04x:0x%04x\n", cbinfo->exmsg->message, cbinfo->exmsg->wParam);
    return Ex_Continue;
}

uint32 WndMain::onFilter(WndMain* w, ExCbInfo* cbinfo) {
    dprint("filter WM_0x%04x\n", cbinfo->exmsg->message);
    #if 1 // test
    // filter and handler can be installed intersection each other
    static int i = 0;
    ++i;
    if (i == 20) {
        mainHandler.unbind();
    } else if (i == 40) {
        PostMessage(w->getHwnd(), WM_APP_TEST, 0, 0);
        mainHandler = tryAddHandlerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onHandler));
        i = 0;
    }
    #endif
    #if defined(WIN32) || defined(CONF_X11)
    if (cbinfo->exmsg->message == WM_KILLFOCUS ||
        (cbinfo->exmsg->message == WM_SHOWWINDOW && !cbinfo->exmsg->wParam)) {
        titleClicked = false;
        if (getCapture() == &wgtTitle) setCapture(nullptr);
    }
    #endif
    #ifdef CONF_X11
    if (cbinfo->exmsg->message == WM_SHOWWINDOW) {
        x11Mapped = cbinfo->exmsg->wParam != 0;
        if (x11Mapped) damage();
    } else if (cbinfo->exmsg->message == WM_PAINT) {
        damage();
    }
    if (cbinfo->exmsg->message == WM_SIZE) {
        // This demo shares a fixed-size canvas with its XImage.
        const ExSize size = cbinfo->exmsg->sz;
        const int32 width = std::clamp(size.w, 640, env.fb0_w);
        const int32 height = std::clamp(size.h, 360, env.fb0_h);
        if (!size.equal(width, height)) {
            XResizeWindow(ExApp::x11.display, getHwnd(), width, height);
            return Ex_Break;
        }
    }
    #endif
    #ifdef WIN32
    if (cbinfo->exmsg->message == WM_WINDOWPOSCHANGED && !IsIconic(hwnd)) {
        // Startup uses the client dimensions and a borderless window.
        env.wnd.show = IsZoomed(hwnd) ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
        RECT client{};
        POINT origin{};
        if (env.wnd.show == SW_SHOWNORMAL && GetClientRect(hwnd, &client) &&
            ClientToScreen(hwnd, &origin)) {
            env.wnd.w = client.right;
            env.wnd.h = client.bottom;
            env.wnd.x = origin.x;
            env.wnd.y = origin.y;
        }
        return Ex_Continue;
    }
    if (cbinfo->exmsg->message == WM_ACTIVATE) {
        #if 0 // DWM frame extend test
        // extend the frame into the client area
        MARGINS margins = { -1, -1, -1, -1 };
        //margins.cxLeftWidth = 8; // 0;
        //margins.cxRightWidth = 8;
        //margins.cyBottomHeight = 20;
        //margins.cyTopHeight = 20;
        HRESULT hr = DwmExtendFrameIntoClientArea(hwnd, &margins);
        if (!SUCCEEDED(hr)) {
            dprint("%s: %s fail.\n", _func_, "DwmExtendFrameIntoClientArea");
        }
        #endif
        //cbinfo->exmsg->lResult = 0;
        return Ex_Continue;
    }
    #endif // WIN32
    if (cbinfo->exmsg->message == WM_KEYDOWN) {
        ExCbInfo cbinfo2(0);
        switch (cbinfo->exmsg->wParam) {
            case VK_UP:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_UP");
                moveFocus(Ex_DirUp);
                break;
            case VK_DOWN:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_DOWN");
                moveFocus(Ex_DirDown);
                break;
            case VK_LEFT:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_LEFT");
                moveFocus(Ex_DirLeft);
                break;
            case VK_RIGHT:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_RIGHT");
                moveFocus(Ex_DirRight);
                break;
            case VK_SPACE:
            case VK_RETURN:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_RETURN");
                if (wgtFocused != nullptr) {
                    wgtFocused->invokeListener(Ex_CbActivate, &cbinfo2(Ex_CbActivate, 0, cbinfo->exmsg));
                }
                break;
            case VK_ESCAPE:
                if (coreTest.getParent()) {
                    coreTest.close();
                    return Ex_Break;
                }
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_ESCAPE");
                ExQuitMainLoop();
                return Ex_Halt;
            case VK_HOME:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_HOME");
                moveFocus(Ex_DirHome);
                break;
            case VK_BACK:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_BACK");
                moveFocus(Ex_DirBack);
                break;
            case VK_TAB: {
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_TAB");
                #ifdef WIN32
                const bool reverse = GetKeyState(VK_SHIFT) < 0;
                #else
                const bool reverse = (cbinfo->exmsg->lParam & Ex_KeyModShift) != 0;
                #endif
                moveFocus(reverse ? Ex_DirTabPrev : Ex_DirTabNext);
                break;
            }
        }
        return Ex_Continue;
    }
    return Ex_Continue;
}

ExWidget* WndMain::moveFocus(int dir) {
    if (dir == Ex_DirHome || dir == Ex_DirBack) {
        return giveFocus(&btns1[0]);
    }
    if (wgtFocused == nullptr) {
        if (dir == Ex_DirDown || dir == Ex_DirRight || dir == Ex_DirTabNext)
            return giveFocus(this);
        return giveFocus(last());
    }
    ExWidget* focusmap[][9] = { // tbd
        // target     up         down       left       right      tabprev    tabnext
        { &btns0[0], &panes[1], &panes[1], &btns0[4], &btns0[1], &panes[2], &panes[1] },
        { &btns0[1], &panes[1], &panes[1], &btns0[0], &btns0[2], &panes[2], &panes[1] },
        { &btns0[2], &panes[1], &panes[1], &btns0[1], &btns0[3], &panes[2], &panes[1] },
        { &btns0[3], &panes[2], &panes[2], &btns0[2], &btns0[4], &panes[2], &panes[1] },
        { &btns0[4], &panes[2], &panes[2], &btns0[3], &btns0[0], &panes[2], &panes[1] },
        { &btns1[0], &btns1[5], &btns1[1], &panes[2], &panes[2], &panes[0], &panes[2] },
        { &btns1[1], &btns1[0], &btns1[2], &panes[2], &panes[2], &panes[0], &panes[2] },
        { &btns1[2], &btns1[1], &btns1[3], &panes[2], &panes[2], &panes[0], &panes[2] },
        { &btns1[3], &btns1[2], &btns1[4], &panes[2], &panes[2], &panes[0], &panes[2] },
        { &btns1[4], &btns1[3], &btns1[5], &panes[2], &panes[2], &panes[0], &panes[2] },
        { &btns1[5], &btns1[4], &btns1[0], &panes[2], &panes[2], &panes[0], &panes[2] },
        { &btns2[0], &btns2[5], &btns2[1], &panes[1], &panes[1], &panes[1], &panes[0] },
        { &btns2[1], &btns2[0], &btns2[2], &panes[1], &panes[1], &panes[1], &panes[0] },
        { &btns2[2], &btns2[1], &btns2[3], &panes[1], &panes[1], &panes[1], &panes[0] },
        { &btns2[3], &btns2[2], &btns2[4], &panes[1], &panes[1], &panes[1], &panes[0] },
        { &btns2[4], &btns2[3], &btns2[5], &panes[1], &panes[1], &panes[1], &panes[0] },
        { &btns2[5], &btns2[4], &btns2[0], &panes[1], &panes[1], &panes[1], &panes[0] },
        { NULL, },
    };
    int i = 0;
    while (focusmap[i][0] && focusmap[i][0] != wgtFocused) i++;
    if (!focusmap[i][0]) {
        dprint("Where did the focus go?\n");
        return giveFocus(&btns1[0]);
    }

    ExWidget* newFocus = nullptr;
    switch (dir) {
        case Ex_DirUp: newFocus = focusmap[i][1]; break;
        case Ex_DirDown: newFocus = focusmap[i][2]; break;
        case Ex_DirLeft: newFocus = focusmap[i][3]; break;
        case Ex_DirRight: newFocus = focusmap[i][4]; break;
        case Ex_DirTabPrev: newFocus = focusmap[i][5]; break;
        case Ex_DirTabNext: newFocus = focusmap[i][6]; break;
        default: return wgtFocused;
    }
    if (!newFocus->isVisible()) {
        newFocus = this;
    }
    return giveFocus(newFocus);
}

uint32 WndMain::onFocused(WndMain* widget, ExCbInfo* cbinfo) {
    static ExWidget* losted[3] = { NULL, };
    if (cbinfo->type == Ex_CbLostFocus) {
        // memory focused child
        if (cbinfo->subtype == 0) {
            if (widget == this) {
                ;
            } else if (widget == &panes[0]) {
                losted[0] = wgtFocused;
            } else if (widget == &panes[1]) {
                losted[1] = wgtFocused;
            } else if (widget == &panes[2]) {
                losted[2] = wgtFocused;
            }
        }
    } else if (cbinfo->type == Ex_CbGotFocus) {
        // subtype 0 - indirect
        // subtype 1 - direct
        if (cbinfo->subtype == 1) {
            if (widget == this) {
                giveFocus(&panes[0]); // tbd - define home
            } else if (widget == &panes[0]) {
                giveFocus(losted[0] ? losted[0] : &btns0[0]);
            } else if (widget == &panes[1]) {
                giveFocus(losted[1] ? losted[1] : &btns1[0]);
            } else if (widget == &panes[2]) {
                giveFocus(losted[2] ? losted[2] : &btns2[0]);
            }
        }
    }
    return Ex_Continue;
}

void WndMain::onFlushBackBuf(WndMain* w, const ExRegion* updateRgn) {
    // updateRgn is filled after render call.
    wndBackBuf.render();
    // update to pseudo display.
#if 1
    wgtBackViewer.damage();
#else
    // When using a real secondary display ...
    ExBox clip(updateRgn->extent);
    clip.move(wgtBackViewer.calcRect().pt);
    wgtBackViewer.damage(clip);
#endif
}

uint32 WndMain::onBackViewMove(WndMain* widget, ExCbInfo* cbinfo) {
    static ExPoint but_pt(0);
    exassert(widget == &wgtBackViewer);
    if (cbinfo->type == Ex_CbButPress) {
        but_pt = cbinfo->exmsg->pt; // memory press point
        widget->toFront();
        if (channels.active()) {
            panes[2].toFront();
            channels.toFront();
            if (coreTest.isFlagVisible()) coreTest.toFront();
        }
        setCapture(widget);
    } else if (cbinfo->type == Ex_CbPtrMove &&
               widget->getFlags(Ex_ButPressed)) {
        ExPoint pt(wgtBackViewer.area.u.pt);
        pt.x += cbinfo->exmsg->pt.x - but_pt.x;
        pt.y += cbinfo->exmsg->pt.y - but_pt.y;
        but_pt = cbinfo->exmsg->pt;
        wgtBackViewer.setPos(pt);
    }
    return Ex_Continue;
}

class FlushTest { // apitest
    int test;
public:
    void onFlush(WndMain* w, const ExRegion* updateRgn) {}
};

#define FLUSH_TEST() //do { flush(); Sleep(1000); } while (0)
#define DISP_AT_ONCE 1

int WndMain::start(WatchApp& app) {
    ExRect rc;

    dprint("%s() %s\n", _fsig_, _fileline_);
    #ifdef CONF_X11
    env.wnd.w = std::clamp(env.wnd.w, 640, env.fb0_w);
    env.wnd.h = std::clamp(env.wnd.h, 360, env.fb0_h);
    #endif
    this->init("AppDemoWndMain", env.wnd.w, env.wnd.h);

    // init canvas
    canvas = new ExCanvas;
    //canvas->init(ExApp::smSize.w, ExApp::smSize.h);
    if (!canvas->init(env.sm_w, env.sm_h)) return -1;

    ExApp::mainWnd = this;

    backBufCnt = 0;
    img_pt0.set(0, 0);

    drawFunc = ExDrawFunc(&::onDrawBkgd, (void*)this); // test
    drawFunc = ExDrawFunc(this, &WndMain::onDrawBkgd);

    #ifdef WIN32
    FlushTest flushTest;
    flushFunc = ExFlushFunc(&flushTest, &FlushTest::onFlush); // apitest
    flushFunc = ExFlushFunc(this, &WndMain::onExFlush); // apitest
    paintFunc = ExFlushFunc(this, &WndMain::onWmPaint); // apitest
    flushFunc = ExFlushFunc((ExWindow*)this, &ExWindow::onExFlush);
    paintFunc = ExFlushFunc((ExWindow*)this, &ExWindow::onWmPaint);
    #endif // WIN32
#if DISP_AT_ONCE
    ;
#else
    showWindow(0, WS_OVERLAPPEDWINDOW | WS_VISIBLE); // show logo
    // ==> render() #1
    Sleep(500); // test
#endif
    setFlags(Ex_Selectable);

    wgtBkgd.init(this, "res.i.bg1", &rc.set(300, 300, res.i.bg1.width, res.i.bg1.height));
    if (!wgtBkgd.tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onActBkgd), Ex_CbActivate)) return -1;
    wgtBkgd.drawFunc = ExDrawFunc(this, &WndMain::onDrawBkgd);
    wgtBkgd.setFlags(Ex_Selectable);
    //wgtBkgd.setFlags(Ex_Opaque);
    FLUSH_TEST();
    // ==> render() #2

    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onDestroyed), Ex_CbDestroyed)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(&onUnrealized, static_cast<void*>(this)), Ex_CbUnrealized)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(&onRealized, this), Ex_CbRealized)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onLayout), Ex_CbLayout)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onFocused), Ex_CbGotFocus)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onActMain), Ex_CbActivate)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(+[](void* data, ExWidget* widget, ExCbInfo* cbinfo)->uint32 {
        dprint("%s Activate %d,%d\n", widget->getName(), cbinfo->type, cbinfo->subtype);
        return Ex_Continue; }, static_cast<void*>(this)), Ex_CbActivate)) return -1;

    panes[0].init(this, "pan0", &rc.set(20, 400, 760, 60));
    panes[1].init(this, "pan1", &rc.set(20, 20, 120, 360));
    panes[2].init(this, "pan2", &rc.set(660, 20, 120, 360));
    panes[0].drawFunc = ExDrawFunc(this, &WndMain::onDrawPane);
    panes[1].drawFunc = ExDrawFunc(this, &WndMain::onDrawPane);
    panes[2].drawFunc = ExDrawFunc(this, &WndMain::onDrawPane);
    const ExCallback layoutPane(this, &WndMain::onLayout);
    const ExCallback focusPane(this, &WndMain::onFocused);
    for (auto& pane : panes) {
        if (!pane.tryAddListenerCopy(gWatchGui.cbpool, layoutPane, Ex_CbLayout) ||
            !pane.tryAddListenerCopy(gWatchGui.cbpool, focusPane, Ex_CbGotFocus) ||
            !pane.tryAddListenerCopy(gWatchGui.cbpool, focusPane, Ex_CbLostFocus)) return -1;
    }
    panes[0].setFlags(Ex_FocusRender);
    panes[1].setFlags(Ex_FocusRender);
    panes[2].setFlags(Ex_FocusRender);

#ifdef EX_RENDER_EXGL
    // Reserve the largest layout (12% bottom pane) and the initial 760x60.
    panes[0].canvas = new ExCanvas;
    if (!panes[0].canvas->init(std::max(760, env.sm_w),
                               std::max(60, env.sm_h*12/100))) return -1;
#endif

    if (!panes[0].tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onActMain), Ex_CbActivate)) return -1;
    panes[0].setFlags(Ex_HasOwnGC | Ex_Selectable);
    panes[2].setFlags(Ex_Visible, Ex_BitFalse);
    FLUSH_TEST();

    if (!initBtn(&panes[0], &btns0[0], "btns0-0")) return -1;
    if (!initBtn(&panes[0], &btns0[1], "btns0-1")) return -1;
    if (!initBtn(&panes[0], &btns0[2], "btns0-2")) return -1;
    if (!initBtn(&panes[0], &btns0[3], "btns0-3")) return -1;
    if (!initBtn(&panes[0], &btns0[4], "btns0-4")) return -1;

    if (!initBtn(&panes[1], &btns1[0], "btns1-0")) return -1;
    if (!initBtn(&panes[1], &btns1[1], "btns1-1")) return -1;
    if (!initBtn(&panes[1], &btns1[2], "btns1-2")) return -1;
    if (!initBtn(&panes[1], &btns1[3], "btns1-3")) return -1;
    if (!initBtn(&panes[1], &btns1[4], "btns1-4")) return -1;
    if (!initBtn(&panes[1], &btns1[5], "btns1-5")) return -1;

    if (!initBtn(&panes[2], &btns2[0], "btns2-0")) return -1;
    if (!initBtn(&panes[2], &btns2[1], "btns2-1")) return -1;
    if (!initBtn(&panes[2], &btns2[2], "btns2-2")) return -1;
    if (!initBtn(&panes[2], &btns2[3], "btns2-3")) return -1;
    if (!initBtn(&panes[2], &btns2[4], "btns2-4")) return -1;
    if (!initBtn(&panes[2], &btns2[5], "btns2-5")) return -1;

    FLUSH_TEST();

    toyFrame = {};
    if (!toy.drawFunc.reset() || !toy.drawFunc.bind(
            [this](ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
                onDrawToy(canvas, wgt, damage);
            })) return -1;
    toy.init(this, "toy", &rc.set(360, 300, 600, 80));

    if (!toy.tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onToyDestroyed),
                                Ex_CbDestroyed)) return -1;
#ifdef WIN32
    setCursor.init(exWatchDisp, [](void*, ExTimer* timer, ExCbInfo*) -> uint32 {
        POINT pt;
        const int delta = ++timer->u32[0] & 1U ? -5 : 5;
        if (GetCursorPos(&pt)) SetCursorPos(pt.x + delta, pt.y + delta);
        return Ex_Continue;
    }, static_cast<void*>(nullptr));
    if (!tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onFrame), 0U)) return -1;
#endif

    if (!tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onFilter))) return -1;
    mainHandler = tryAddHandlerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onHandler));
    if (!mainHandler) return -1;
    if (!tryAddHandlerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onRbtnDown))) return -1;

    wndBackBuf.init("wndBackBuf", 360, 240);
    wndBackBuf.canvas = new ExCanvas;
    if (!wndBackBuf.canvas->init(&wndBackBuf)) return -1;
    wndBackBuf.flushFunc = ExFlushFunc(this, &WndMain::onFlushBackBuf);
    wgtBackBtn.init(&wndBackBuf, "wgtBackBtn", &rc.set(20, 20, 120, 40));
    wndBackBuf.drawFunc = ExDrawFunc(this, &WndMain::onDrawBackBuf);
    wgtBackBtn.drawFunc = ExDrawFunc(this, &WndMain::onDrawBtns);
    wndBackBuf.flush();

    wgtBackViewer.init(this, "wgtBackViewer", &rc.set(80, 40, 360, 240));
    if (!wgtBackViewer.tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onBackViewMove), Ex_CbActivate)) return -1;
    wgtBackViewer.drawFunc = ExDrawFunc(this, &WndMain::onDrawBackBuf);
    wgtBackViewer.setFlags(Ex_Selectable);
    // Keep the button labels and hit targets above the initial backbuffer view.
    panes[1].toFront();
    panes[2].toFront();

    if (!wgtSetup.init(*this) || !wgtMenu.init(this) || !wgtTitle.init(this) || !coreTest.init()) return -1;
    channels.init(*this, wgtSetup.page1);
    wgtTitle.meter = &channels.meter;
#if defined(WIN32) || defined(CONF_X11)
    if (!wgtTitle.tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onTitle),
                                     Ex_CbActivate)) return -1;
#endif

#if DISP_AT_ONCE
    if (!tryAddFilterCopy(gWatchGui.cbpool, ExCallback(+[](void* data, ExWindow* window, ExCbInfo* cbinfo)->uint32 {
        dprint("[%s] WM_0x%04x\n", window->getName(), cbinfo->exmsg->message);
        if (cbinfo->exmsg->message == WM_CREATE) {
            cbinfo->exmsg->lResult = 0;
            #ifdef WIN32
            RECT r;
            // The right and bottom members contain the width and height of the window.
            GetClientRect(cbinfo->exmsg->hwnd, &r);
            ExRect rc(r);
            #else // linux - tbd
            ExRect rc(0, 0, env.wnd.w, env.wnd.h);
            #endif // WIN32
            dprint("GetClientRect %d,%d-%dx%d\n",
                   rc.x, rc.y, rc.w, rc.h);
            window->layout(rc);
            // To remove an anonymous callback, simply return Ex_Remove.
            return Ex_Break | Ex_Remove;
        }
#if 0 // window caption remove or change
        if (cbinfo->exmsg->message == WM_NCCALCSIZE) {
            RECT* r = (RECT*)cbinfo->exmsg->lParam;
            //NCCALCSIZE_PARAMS* rc = (NCCALCSIZE_PARAMS*)lParam;
            dprint("[0x%p] WM_NCCALCSIZE wParam=%d %d,%d-%d,%d\n",
                   cbinfo->exmsg->hwnd, cbinfo->exmsg->wParam,
                   r->left, r->top, r->right, r->bottom);
            //r->top += 31;
            //r->left += 8;
            //r->right -= 8;
            //r->bottom -= 8;
            cbinfo->exmsg->lResult = 0;
            return Ex_Break;
        }
#endif
        return Ex_Continue; }, static_cast<void*>(this)))) return -1;
    #ifdef WIN32
    const bool maximize = env.wnd.show == SW_SHOWMAXIMIZED;
    if (!showWindow(0, WS_POPUP | WS_VISIBLE, env.wnd.x, env.wnd.y)) return -1;
    #if 1
    // 윈도우를 Layered Window로 변경.
    LONG lStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
    SetWindowLong(hwnd, GWL_EXSTYLE, lStyle | WS_EX_LAYERED);
    // 전체 윈도우를 반투명하게 (예: 128 → 50% 투명)
    SetLayeredWindowAttributes(hwnd, 0, 234, LWA_ALPHA);
    #endif
    if (!setTitle(res.s.title))
        return -1;
    if (maximize) {
        // Keep the system restore button accessible after a maximized restart.
        toggleBorder();
        ShowWindow(hwnd, SW_SHOWMAXIMIZED);
    }
    #else
    exassert2(gWndMain == this, _fileline_);
    #ifdef CONF_X11
    // Let the manager resize the frame and use the confirmed client geometry.
    if (!showWindow(0UL, 0, 100, false)) return -1;
    XSizeHints hints{};
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = 640;
    hints.min_height = 360;
    hints.max_width = env.fb0_w;
    hints.max_height = env.fb0_h;
    XSetWMNormalHints(ExApp::x11.display, getHwnd(), &hints);
    #else
    if (!showWindow(0UL, 0, 100)) return -1;
    #endif
    //this->setVisible(true);
    //(void)this->damage();
    #endif // WIN32
#else
    layout(area);
    if (damage() != 0) return -1;
#endif
    return startFrames(app) ? 0 : -1;
}

WndMain* gWndMain = NULL;
