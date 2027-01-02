/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "osal/osal.h"
#include "wgtchannels.h"
#include "wgtsetup.h"
#include "res.h"
#include "watch.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

WgtChannels::~WgtChannels() noexcept {
    stop();
#ifdef WIN32
    releaseFrameTimer();
#endif
}

void WgtChannels::init(ExWindow& window, WgtPage1& settings) {
    host = &window;
    options = &settings;
    settings.stressTimer = &refresh;
    ExWidget::init(nullptr, "Channels");
    setFlags(Ex_Visible, Ex_BitFalse);
    static constexpr const char* names[] = {"TCP1", "TCP2", "TCP3", "TCP4"};
    for (unsigned i = 0; i < terminals.size(); ++i) {
        auto& term = terminals[i];
        term.number = i + 1;
        term.init(this, names[i]);
        term.setFlags(Ex_Selectable);
        term.drawFunc = ExDrawFunc(&term, &Terminal::draw);
    }
    refresh.initBound(exWatchDisp, window.lifetime(), this, &WgtChannels::onTimer);
}

void WgtChannels::arrange(ExRect space) {
    layout(space);
    const int w = space.w / 2, h = space.h / 2;
    for (int i = 0; i < 4; ++i) {
        ExRect rect((i % 2) * w, (i / 2) * h, i % 2 ? space.w - w : w, i / 2 ? space.h - h : h);
        rect.inset(2, 2);
        terminals[i].layout(rect);
    }
}

void WgtChannels::open(WatchNet& net) {
    owner = &net;
    host->attachTail(this);
    setVisible(true);
    server.stop(); // Finish a previous disconnect on an immediate restart.
    for (auto& term : terminals) {
        term.view = {};
        term.pps = 0;
        term.lastSample = term.lastCount = 0;
    }
    watchError = nullptr;
    if (server.startServer() && !owner->init()) {
        watchError = "WatchNet failed";
        server.stop();
    }
    if (options->stress()) meter.reset();
    refresh.start(10);
}

void WgtChannels::stop() {
    if (!owner) return;
    (void)owner->fini();
    server.requestStop();
    owner = nullptr;
}

void WgtChannels::close() {
    stop();
    if (options->stress()) meter.reset();
    refresh.start(1);
    setVisible(false);
    detachParent();
}

void WgtChannels::onWidgetDestroyed() {
    stop();
    refresh.fini();
#ifdef WIN32
    releaseFrameTimer();
#endif
}

#ifdef WIN32
void WgtChannels::releaseFrameTimer() {
    if (frameTimer) {
        (void)gWatchGui.ioDel(frameTimer);
        CloseHandle(frameTimer);
        frameTimer = nullptr;
    }
}

uint32 WgtChannels::onFrameReady(ExWatch*, const epoll_event*) {
    refresh.start(0);
    return Ex_Continue;
}
#endif

void WgtChannels::scheduleFrame(unsigned delay) {
#if defined(WIN32) && defined(CREATE_WAITABLE_TIMER_HIGH_RESOLUTION)
    // GetTickCount64 can advance in steps longer than a 120 Hz frame.
    // Wake just the GUI watch, without changing system timer resolution.
    if (!frameTimer) {
        frameTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                            TIMER_MODIFY_STATE | SYNCHRONIZE);
        if (frameTimer && !gWatchGui.ioAdd(frameReady, frameTimer)) {
            CloseHandle(frameTimer);
            frameTimer = nullptr;
        }
    }
    if (frameTimer) {
        LARGE_INTEGER due{};
        due.QuadPart = -10000LL * delay;
        if (SetWaitableTimer(frameTimer, &due, 0, nullptr, nullptr, FALSE)) return;
        releaseFrameTimer();
    }
#endif
    refresh.start(delay);
}

bool WgtChannels::updateTerminals() {
    if (!server.poll()) return false;
    if (!server.port() || server.configuring()) return true;

    // One confirmed setting applies to every socket on the shared listener.
    // Pipe I/O and repainting always happen outside the WatchNet lock.
    WatchNet::Snapshots views{};
    const unsigned rate = options->rate(), bytes = options->packetSize();
    const unsigned window = options->stress() ? options->inFlight() : 0;
    if (rate != server.rate() || bytes != server.packetSize() || window != server.window()) {
        const auto state = owner->pauseStatus(views);
        if (state == WatchNet::Pause::Aborted) {
            watchError = "Unverified requests. Disconnect and reconnect.";
            return false;
        }
        if (state == WatchNet::Pause::Verified && !server.configure(rate, bytes, window)) return false;
    } else if (!owner->syncChannels(server.port(), rate, bytes, std::max(1U, window), views)) {
        watchError = "WatchNet failed";
        return false;
    }
    for (size_t i = 0; i < terminals.size(); ++i) terminals[i].sync(views[i]);
    return true;
}

uint32 WgtChannels::onTimer(ExTimer*, ExCbInfo*) {
    bool pending = false;
    if (owner) {
        if (server.running() && !updateTerminals()) {
            (void)owner->fini();
            server.stop();
            for (auto& term : terminals) term.damage();
        }
    } else {
        pending = server.poll(); // Reap the server without blocking Disconnect.
    }
    if (options->stress()) {
        StressMeter::Totals totals;
        if (owner) {
            totals.errors = !server.running();
            for (const auto& term : terminals) {
                totals.replies += term.view.received;
                totals.bytes += term.view.receivedBytes;
                totals.latencyUs += term.view.totalUs;
                totals.errors += term.view.errors;
            }
        }
        const unsigned delay = meter.refresh(options->fps(), options->layers(), totals);
        host->damage();
        scheduleFrame(delay);
    } else {
#ifdef WIN32
        releaseFrameTimer();
#endif
        if (meter.active()) {
            meter.reset();
            host->damage();
        }
        if (owner || pending) refresh.start(33);
    }
    return Ex_Continue;
}

void WgtChannels::Terminal::sync(const CoreClient::Trace& next) {
    const auto count = view.received, errors = view.errors;
    const auto state = view.state;
    view = next;
    bool redraw = view.received != count || view.errors != errors || view.state != state;
    const uint64 now = core::measurementTick();
    if (!lastSample) lastSample = now;
    if (now - lastSample >= 1000000U) {
        const uint64 duration = now - lastSample;
        pps = static_cast<unsigned>(((view.received - lastCount) * 1000000U + duration / 2) / duration);
        lastCount = view.received;
        lastSample = now;
        redraw = true;
    }
    if (redraw) damage();
}

void WgtChannels::Terminal::draw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage) {
    using Color = ExglColor;
    using Rect = ExglRect;
    using Trace = CoreClient::Trace;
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
    const double x = box.x, y = box.y, w = box.w, h = box.h;
    const Color white(.97, .99, 1.), muted(.78, .87, .92), warning(1., .70, .52);
    const Color accents[] = {Color(.32, .94, .83), Color(.54, .83, 1.),
                             Color(.83, .73, 1.), Color(1., .82, .50)};
    const auto& accent = accents[number - 1];
#if CONF_CAIRO
    cairo_set_source_rgba(gl, .015, .055, .10, .68);
    cairo_rectangle(gl, box.x, box.y, box.w, box.h);
    cairo_fill(gl);
    cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, .14);
    cairo_rectangle(gl, x, y, w, 25.);
    cairo_fill(gl);
    cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
    cairo_rectangle(gl, x, y, 3., 25.);
    cairo_fill(gl);
    cairo_set_source_rgba(gl, .01, .04, .07, .42);
    cairo_rectangle(gl, x, y + h - 21, w, 21.);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(box, Color(.015, .055, .10, .68));
    gl.fill_rect_rgba(x, y, w, 25., Color(accent.r, accent.g, accent.b, .14));
    gl.fill_rect_rgba(x, y, 3., 25., accent);
    gl.fill_rect_rgba(x, y + h - 21, w, 21., Color(.01, .04, .07, .42));
#endif
    char text[64];
    std::snprintf(text, sizeof(text), "CH %02u", number);
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic_B.crf);
    cairo_set_font_size(gl, 16.);
#else
    gl.set_font(res.f.gothic_B.crf, 16.);
#endif
    exDrawText(gl, text, accent, Rect(x + 8, y, w - 16, 25.), ExglText::Left);
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic.crf);
    cairo_set_font_size(gl, 12.);
#else
    gl.set_font(res.f.gothic.crf, 12.);
#endif
    const auto& group = *static_cast<const WgtChannels*>(getParent());
    const auto& server = group.server;
    const bool failed = !server.running() || view.state == Trace::Failed;
    const bool retry = view.state == Trace::Retrying;
    const char* status = "Connecting";
    if (failed) status = "Stopped";
    else if (retry) status = "Retrying";
    else if (view.state == Trace::Online) {
        std::snprintf(text, sizeof(text), "TCP  %u", unsigned(server.port()));
        status = text;
    }
    exDrawText(gl, status, failed || retry ? warning : white, Rect(x + 8, y, w - 16, 25.), ExglText::Right);
    if (failed) {
        const char* reason = group.watchError ? group.watchError :
            server.error().empty() ? "Socket init failed" : server.error().c_str();
        int row = 0;
        while (*reason && 25 + (row + 1) * 16 <= h) {
            size_t len = std::min<size_t>(std::strlen(reason), 19);
            if (reason[len]) {
                while (len && reason[len] != ' ') --len;
                if (!len) len = 19;
            }
            std::snprintf(text, sizeof(text), "%.*s", int(len), reason);
            exDrawText(gl, text, warning, Rect(x + 7, y + 25 + row * 16, w - 14, 16.), ExglText::Left);
            reason += len;
            while (*reason == ' ') ++reason;
            ++row;
        }
        return gl.restoreDraw();
    }

    // Reserve the full first column for long sequence numbers on small displays.
    const bool compact = w < 184 || (w < 242 && view.received >= 1000000U);
    const Rect footer(x + 7, y + h - 21, w - 14, 21.);
    std::snprintf(text, sizeof(text), "%u pps", pps);
    exDrawText(gl, text, accent, footer, ExglText::Left);
    if (compact && view.received) {
        const auto& last = view.replies[(view.received - 1) % view.replies.size()];
        std::snprintf(text, sizeof(text), "%u B", last.bytes);
        exDrawText(gl, text, white, Rect(footer.x + 14, footer.y, footer.w - 14, footer.h));
    }
    std::snprintf(text, sizeof(text), "ERR  %llu", static_cast<unsigned long long>(view.errors));
    exDrawText(gl, text, view.errors ? warning : muted, footer, ExglText::Right);
    const int rows = std::max(0, int((h - 48) / 16));
    const size_t count = std::min<uint64>(view.received, std::min<size_t>(rows, view.replies.size()));
    for (size_t i = 0; i < count; ++i) {
        const auto& reply = view.replies[(view.received - count + i) % view.replies.size()];
        const Rect row(x + 7, y + 26 + i * 16, w - 14, 16.);
        const bool newest = i + 1 == count;
        if (newest) {
#if CONF_CAIRO
            cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, .13);
            cairo_rectangle(gl, x, row.y, w, row.h);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(x, row.y, w, row.h, Color(accent.r, accent.g, accent.b, .13));
#endif
        }
        std::snprintf(text, sizeof(text), "RX %u", reply.seq);
        exDrawText(gl, text, newest ? accent : white, row, ExglText::Left);
        if (!compact) {
            std::snprintf(text, sizeof(text), "%u B", reply.bytes);
            exDrawText(gl, text, muted, row);
        }
        if (reply.us >= 10000U) std::snprintf(text, sizeof(text), "%u ms", (reply.us + 500U) / 1000U);
        else std::snprintf(text, sizeof(text), "%u us", reply.us);
        exDrawText(gl, text, white, row, ExglText::Right);
    }
    gl.restoreDraw();
}
