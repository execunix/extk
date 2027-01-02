/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exgl.h>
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
    ExglRect rc(wgtres->calcRect());

    if (meter && meter->active()) {
        using Color = ExglColor;
        using Rect = ExglRect;
        const auto& box = rc;
        const Color aqua(.38, .98, .83), white(.95, .99, 1.);
#if CONF_CAIRO
        cairo_set_source_rgba(gl, .015, .054, .095, .89);
        cairo_rectangle(gl, box.x, box.y, box.w, box.h);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(box, Color(.015, .054, .095, .89));
#endif
        const double badge = box.w >= 740 ? 96. : 68.;
#if CONF_CAIRO
        cairo_set_source_rgba(gl, .04, .46, .41, .64);
        cairo_rectangle(gl, box.x, box.y, badge, box.h);
        cairo_fill(gl);
        cairo_set_source_rgba(gl, aqua.r, aqua.g, aqua.b, aqua.a);
        cairo_rectangle(gl, box.x, box.y + box.h - 2., badge, 2.);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(box.x, box.y, badge, box.h, Color(.04, .46, .41, .64));
        gl.fill_rect_rgba(box.x, box.y + box.h - 2., badge, 2., aqua);
#endif
        char values[6][32]{};
        const auto& stats = meter->measureTitle(gl, values);
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 13.);
#else
        gl.set_font(res.f.gothic_B.crf, 13.);
#endif
        exDrawText(gl, "STRESS", white, ExglText::align(stats.badge, Rect(box.x, box.y, badge, box.h)));
        const double w = (box.w - badge) / 6.;
        for (int i = 0; i < 6; ++i) {
            const double x = box.x + badge + i * w;
            if (i) {
#if CONF_CAIRO
                cairo_set_source_rgba(gl, .55, .83, .91, .2);
                cairo_rectangle(gl, x, box.y + 6., 1., box.h - 12.);
                cairo_fill(gl);
#else
                gl.fill_rect_rgba(x, box.y + 6., 1., box.h - 12., Color(.55, .83, .91, .2));
#endif
            }
#if CONF_CAIRO
            cairo_set_font_face(gl, res.f.gothic.crf);
            cairo_set_font_size(gl, 11.);
#else
            gl.set_font(res.f.gothic.crf, 11.);
#endif
            const auto at = ExglText::align(stats.label[i], Rect(x, box.y, w, 15.));
            exDrawText(gl, stats.labels[i], Color(.71, .83, .90), at);
#if CONF_CAIRO
            cairo_set_font_face(gl, res.f.gothic_B.crf);
            cairo_set_font_size(gl, w < 90. ? 13. : 15.);
#else
            gl.set_font(res.f.gothic_B.crf, w < 90. ? 13. : 15.);
#endif
            const Color ink = i == 5 && stats.hasErrors ? Color(1., .55, .38) : i == 1 || i == 3 ? aqua : white;
            exDrawText(gl, values[i], ink, Rect(x, box.y + 14., w, 21.));
        }
        return gl.restoreDraw();
    }
#if CONF_CAIRO
    cairo_set_source_rgba(gl, .2f, .2f, .2f, .5f);
    cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(rc, ExglColor(.2f, .2f, .2f, .5f));
#endif

    rc.w -= 48.f;
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic_B.crf);
    cairo_set_font_size(gl, rc.h * .5f);
#else
    gl.set_font(res.f.gothic_B.crf, rc.h * .5f);
#endif
    const auto pt = ExglText::align(gl.textMetrics(title), rc, ExglText::Right | ExglText::VCenter);
#if 0
    cairo_move_to(gl, pt.x + 2.f, pt.y + 2.f);
    cairo_set_source_rgb(gl, .2f, .2f, .2f);
    cairo_text_path(gl, title);
    cairo_set_line_width(gl, 2.f);
    cairo_stroke(gl);
#else
    exDrawText(gl, title, ExglColor(.2f), ExglPoint(pt.x + 2.f, pt.y + 2.f));
#endif
    exDrawText(gl, title, ExglColor(1.f), pt);
    gl.restoreDraw();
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
        const uint32 argb = 0xff000000U | static_cast<uint32>(reinterpret_cast<uintptr_t>(wgtres));
        for (int i = 0; i < rgn.n_boxes; i++)
            exglBitmapFill(canvas->fbo, localBox(*canvas, rgn.boxes[i]), argb);
#endif
#if 1
        if (res.i.bg0.bits) {
            for (int i = 0; i < damage->n_boxes; i++) {
                const ExBox& bx = damage->boxes[i];
                exglBitmapBlit(canvas->fbo, localBox(*canvas, bx), res.i.bg0, bx.u.ul - img_pt0);
            }
        }
#endif
        const unsigned passes = channels.meter.layerCount();
        if (!passes) return;
        const double phase = channels.meter.layerPhase();
        const ExRect box = wgtres->calcRect();
        using Color = ExglColor;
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
        const double alpha = std::min(.11, 1.6 / passes);
        const Color colors[] = {Color(.02, .68, .70, alpha), Color(.09, .32, .86, alpha),
                                Color(.42, .20, .75, alpha), Color(.06, .58, .42, alpha)};
        // Every pass blends real pixels behind the controls. Keep the UI legible
        // even when many overlapping layers are requested.
        for (unsigned i = 0; i < passes; ++i) {
            const double angle = phase + i * 2.399963;
            const double x = box.x + box.w * (.10 + .10 * std::cos(angle));
            const double y = box.y + box.h * (.14 + .14 * std::sin(angle * 2.));
            const auto& fill = colors[i % 4];
#if CONF_CAIRO
            cairo_set_source_rgba(gl, fill.r, fill.g, fill.b, fill.a);
            cairo_rectangle(gl, x, y, box.w * .80, box.h * .72);
            cairo_fill(gl);
            cairo_set_source_rgba(gl, .48, .94, .96, .32);
            cairo_rectangle(gl, x, y, box.w * .80, 1.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(x, y, box.w * .80, box.h * .72, fill);
            gl.fill_rect_rgba(x, y, box.w * .80, 1., Color(.48, .94, .96, .32));
#endif
        }
        gl.restoreDraw();
    } else if (wgtres == &wgtBkgd) {
        if (!res.i.bg1.bits) return;
        if (wgtres->isOpaque()) {
            const ExPoint& pt = wgtres->calcRect().u.pt;
            for (int i = 0; i < damage->n_boxes; i++) {
                const ExBox& bx = damage->boxes[i];
                exglBitmapBlit(canvas->fbo, localBox(*canvas, bx), res.i.bg1, bx.u.ul - pt);
            }
        } else {
            ExglRect rc(wgtres->calcRect());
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
#if CONF_CAIRO
            cairo_set_source_surface(gl, AppGl::surface(res.i.bg1).get(), rc.x, rc.y);
            cairo_paint_with_alpha(gl, Res::backgroundAlpha);
#else
            gl.setSourceSurface(&res.i.bg1, rc.x, rc.y);
            gl.paintWithAlpha(Res::backgroundAlpha);
#endif
            gl.restoreDraw();
        }
    }
}

void WndMain::onDrawTrap(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    static int id = 0;
    static constexpr uint32 color[] = {
        0xff0000ffU, 0xff00ff00U, 0xffff0000U, 0xff00ffffU, 0xffff00ffU, 0xffffff00U, 0xffffffffU
    };
    for (int i = 0; i < damage->n_boxes; i++) {
        const ExBox bx = localBox(*canvas, damage->boxes[i]);
        exglBitmapDrawBox(canvas->fbo, bx, color[id]);
    }
    id = (id < 6) ? id + 1 : 0;
}

#define USE_PATTERN_BTN 1
#define USE_ALPHA_BTN 1

static void drawPanel(DemoGl& gl, const ExglRect& rc, const ExglColor& from,
                      const ExglColor& to, const ExglColor& line, double width, bool gradient) {
    const auto p2 = rc.p2();
    const ExglPoint corners[] = {
        {rc.x + 4, rc.y + 1}, {p2.x - 4, rc.y + 1}, {p2.x - 1, rc.y + 4}, {p2.x - 1, p2.y - 4},
        {p2.x - 4, p2.y - 1}, {rc.x + 4, p2.y - 1}, {rc.x + 1, p2.y - 4}, {rc.x + 1, rc.y + 4}
    };
#if CONF_CAIRO
    cairo_new_path(gl);
    cairo_move_to(gl, corners[0].x, corners[0].y);
    for (size_t i = 1; i < std::size(corners); ++i) cairo_line_to(gl, corners[i].x, corners[i].y);
    cairo_close_path(gl);
    if (gradient) {
        auto* const pattern = cairo_pattern_create_linear(rc.x, rc.y, p2.x, p2.y);
        cairo_pattern_add_color_stop_rgba(pattern, 0., from.r, from.g, from.b, from.a);
        cairo_pattern_add_color_stop_rgba(pattern, 1., to.r, to.g, to.b, to.a);
        cairo_set_source(gl, pattern);
        cairo_pattern_destroy(pattern);
    } else {
        cairo_set_source_rgba(gl, from.r, from.g, from.b, from.a);
    }
    cairo_fill_preserve(gl);
    cairo_set_line_width(gl, width);
    cairo_set_line_join(gl, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(gl, CAIRO_LINE_CAP_ROUND);
    cairo_set_antialias(gl, CAIRO_ANTIALIAS_GRAY);
    cairo_set_source_rgba(gl, line.r, line.g, line.b, line.a);
    cairo_stroke(gl);
#else
    gl.newPath();
    gl.moveTo(corners[0].x, corners[0].y);
    for (size_t i = 1; i < std::size(corners); ++i) gl.lineTo(corners[i].x, corners[i].y);
    gl.closePath();
    if (gradient) {
        ExglPattern pattern(rc.x, rc.y, p2.x, p2.y);
        pattern.addColorStop(0., from.r, from.g, from.b, from.a);
        pattern.addColorStop(1., to.r, to.g, to.b, to.a);
        gl.setSource(pattern);
    } else {
        gl.setSourceRgba(from.r, from.g, from.b, from.a);
    }
    gl.fillPreserve();
    gl.setLineWidth(width);
    gl.round_stroke();
    gl.setSourceRgba(line.r, line.g, line.b, line.a);
    gl.stroke();
#endif
}

void drawButtonFace(DemoGl& gl, const ExWgtRes* wgtres, const ExglRect& rc, bool gradient, bool alpha) {
    ExglColor pc0, pc1, line;
    if (wgtres->getFlags(Ex_PtrEntered)) {
        pc0.setv(112, 224, 224, 255);
        pc1.setv(64, 128, 128, 128);
    } else {
        pc0.setv(64, 128, 128, 255);
        pc1.setv(16, 64, 64, 128);
    }
    if (!alpha) pc1.a = 1.;
    else if (!gradient) pc0.a = .75;

    const bool focused = wgtres->getFlags(Ex_Focused);
    if (focused) {
        line.setv(64, 255, 64, 255);
    } else if (wgtres->getFlags(Ex_ButPressed)) {
        line.setv(255, 255, 255, 255);
    } else {
        const uint32 c = static_cast<uint32>(reinterpret_cast<uintptr_t>(wgtres)) & 0xffffffU;
        line.setv(ExRValue(c), ExGValue(c), ExBValue(c), 255);
    }
    drawPanel(gl, rc, pc0, pc1, line, focused ? 3.6f : 1.2f, gradient);
}

void WndMain::onDrawBtns(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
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
    const ExglRect rc(wgtres->calcRect());
    drawButtonFace(gl, wgtres, rc, USE_PATTERN_BTN, USE_ALPHA_BTN);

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
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic.crf);
    cairo_set_font_size(gl, 12.f);
#else
    gl.set_font(res.f.gothic.crf, 12.f);
#endif
    const auto pt = ExglText::align(gl.textMetrics(text), rc);
    exDrawText(gl, text, ExglColor(0.f), ExglPoint(pt.x + 1, pt.y + 1));
    exDrawText(gl, text, ExglColor(1.f), pt);
    gl.restoreDraw();
}

void WndMain::onDrawPane(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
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
    ExglRect rc(wgtres->calcRect());
    if (wgtres->canvas != nullptr && wgtres->canvas != canvas) {
#if CONF_CAIRO
        cairo_set_source_surface(gl, AppGl::surface(wgtres->canvas->fbo).get(), rc.x, rc.y);
        cairo_paint(gl);
#else
        gl.setSourceSurface(&wgtres->canvas->fbo, rc.x, rc.y);
        gl.paint();
#endif
        return gl.restoreDraw();
    }
    ExglColor pc0, pc1, line;
    pc0.setv(128, 128, 128, 255);
    pc1.setv(77, 77, 77, 128);
    if (wgtres == &panes[0]) {
        pc1.r = FD8V(177);
    } else if (wgtres == &panes[1]) {
        pc1.g = FD8V(177);
    } else if (wgtres == &panes[2]) {
        pc1.b = FD8V(177);
    }
    const bool focused = wgtres->getFlags(Ex_Focused);
    if (focused) line.setv(160, 255, 160, 224);
    else line.setv(160, 160, 160, 128);
    if (wgtres->isOpaque()) pc1.a = line.a = 1.;
    drawPanel(gl, rc, USE_PATTERN_BTN ? pc0 : pc1, pc1, line, focused ? 3.f : 1.f, USE_PATTERN_BTN);
    gl.restoreDraw();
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
#if !CONF_CAIRO
    // Both strings are ASCII. Match Cairo's 16x layout matrix without
    // building a scaled font or a temporary glyph array on every tick.
    double width = fs * .5;
    for (const char* p = str; p[1]; ++p)
        width += exglAdvance16(res.f.gothic_B.crf, *p) * toyFrame.scale;
    const auto center = bx.center();
    const double delta = toyFrame.delta * (bx.height()/2 * .9f);
    double x = center.x - width * .5;
    gl.set_font(res.f.gothic_B.crf, fs);
    gl.setSourceRgba(1, 1, 1, toyFrame.alpha);
    for (int i = 0; str[i]; ++i) {
        const char glyph[] = {str[i], 0};
        gl.gc()->drawText(glyph, x, center.y + fs * .5 + (i % 2 ? delta : -delta));
        x += exglAdvance16(res.f.gothic_B.crf, str[i]) * toyFrame.scale;
    }
#else
    cairo_status_t status;
    cairo_matrix_t font_matrix, ctm;
    cairo_matrix_init_scale(&ctm, fs, fs);
    cairo_matrix_init_scale(&font_matrix, fs, fs);
    cairo_font_options_t* options = cairo_font_options_create();
    cairo_glyph_t* glyphs = NULL;
    int num_glyphs = 0;
    int len = (int)strlen(str);
    float delta = bx.height()/2 * .9f;
    cairo_scaled_font_t* scaled_font = cairo_scaled_font_create(res.f.gothic_B.crf,
        &font_matrix, &ctm, options);
    status = cairo_scaled_font_text_to_glyphs(scaled_font, 0, 0, str, len,
                    &glyphs, &num_glyphs, nullptr, nullptr, nullptr);
    if (status == CAIRO_STATUS_SUCCESS && num_glyphs > 0) {
        for (int i = 0; i < num_glyphs; i++) {
            glyphs[i].y += toyFrame.delta * (i % 2 ? delta : -delta);
            glyphs[i].x *= toyFrame.scale;
        }
        ExPoint p = bx.center();
        double w = glyphs[num_glyphs - 1].x + fs / 2.f;
        cairo_translate(gl, p.x - w / 2.f, p.y + fs / 2.f);
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, fs);
        cairo_set_source_rgba(gl, 1, 1, 1, toyFrame.alpha);
        cairo_show_glyphs(gl, glyphs, num_glyphs);
    }
    cairo_glyph_free(glyphs);
    cairo_scaled_font_destroy(scaled_font);
    cairo_font_options_destroy(options);
#endif
    gl.restoreDraw();
}

void WndMain::onDrawBackBuf(ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage) {
    if (w == &wgtBackViewer &&
        !wndBackBuf.canvas->frameFailed() && wndBackBuf.canvas->fbo.bits) {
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
        ExglRect rc(w->calcRect());
#if CONF_CAIRO
        cairo_set_source_surface(gl, AppGl::surface(wndBackBuf.canvas->fbo).get(), rc.x, rc.y);
        cairo_paint_with_alpha(gl, .75); // for alpha blend
#else
        gl.setSourceSurface(&wndBackBuf.canvas->fbo, rc.x, rc.y);
        gl.paintWithAlpha(.75); // for alpha blend
#endif
        gl.restoreDraw();
    }
    if (w == &wndBackBuf &&
        res.i.bg1.bits) { // draw to wndBackBuf canvas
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
        ExglPoint pt(-backBufCnt, -backBufCnt);
#if CONF_CAIRO
        cairo_set_source_surface(gl, AppGl::surface(res.i.bg1).get(), 1.5f * pt.x, pt.y);
        cairo_paint_with_alpha(gl, .75); // for alpha blend
#else
        gl.setSourceSurface(&res.i.bg1, 1.5f * pt.x, pt.y);
        gl.paintWithAlpha(.75); // for alpha blend
#endif
        gl.restoreDraw();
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
        auto* const layer = panes[0].canvas;
        if (!layer) return Ex_Break;
#if CONF_CAIRO
        if (!layer->ensureSize(ar.w, ar.h)) return Ex_Break;
#else
        if (!layer->resize(ar.w, ar.h)) return Ex_Break;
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
    if (wndBackBuf.render() != 0U) return;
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

    // Reserve the largest layout (12% bottom pane) and the initial 760x60.
    panes[0].canvas = new ExCanvas;
    if (!panes[0].canvas->init(std::max(760, env.sm_w),
                               std::max(60, env.sm_h * 12 / 100))) return -1;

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
    toy.drawFunc = ExDrawFunc(this, &WndMain::onDrawToy);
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
