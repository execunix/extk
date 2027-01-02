/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wndmain_h__
#define __wndmain_h__

#include <extk2.h>
#include "../res.h"
#include "wgtchannels.h"
#include "wgtcoretest.h"
#include "wgtmenu.h"
#include "wgtsetup.h"

#include <array>
#include <cmath>
#include <cstdint>

// Damage boxes are in window coordinates and lie inside the canvas.
inline ExBox localBox(const ExCanvas& canvas, const ExBox& box) noexcept {
    const auto& origin = canvas.origin;
    return ExBox(box.l - origin.x, box.t - origin.y, box.r - origin.x, box.b - origin.y);
}

void drawButtonFace(DemoGl& gl, const ExWgtRes* wgtres, const ExglRect& rc, bool gradient, bool alpha);

namespace DemoAnimation {

constexpr unsigned toyDelayMs = 1U;
constexpr unsigned toyPeriodMs = 50U;
constexpr unsigned fadePeriodMs = 33U;
constexpr unsigned motionPeriodMs = 25U;
constexpr unsigned panelDelayMs = 100U;
constexpr unsigned backDelayMs = 1U;
constexpr double menuOpacity = .75;

inline uint64 motionSteps(uint64 elapsedMs, uint32 delay) noexcept {
    return elapsedMs < delay ? 0U : 1U + (elapsedMs - delay) / motionPeriodMs;
}

struct BackFrame {
    int x = 0;
    int offset = 0;
};

inline BackFrame sampleBack(int startX, uint64 steps) noexcept {
    // x wraps after 181, the background offset after 500.
    return {(startX + static_cast<int>(steps % 182U)) % 182, static_cast<int>(steps % 501U)};
}

struct PanelFrame {
    int x = 0;
    int y = 0;
    bool reverse = false;
};

inline PanelFrame advancePanel(PanelFrame panel, uint64 steps) noexcept {
    // Turn on the first step outside [0, 480]. One round trip takes 964 steps.
    constexpr int span = 482;
    constexpr int cycle = span * 2;
    const int start = panel.reverse ? cycle - (panel.y + 1) : panel.y + 1;
    const int phase = (start + static_cast<int>(steps % cycle)) % cycle;
    const int y = (phase < span ? phase : cycle - phase) - 1;
    return {panel.x + 2 * (y - panel.y), y, phase >= span};
}

struct ToyFrame {
    float alpha = .2f;
    float delta = 1.f;
    float scale = 1.f;
    unsigned text = 0U;

    bool operator==(const ToyFrame& other) const noexcept {
        return alpha == other.alpha && delta == other.delta &&
               scale == other.scale && text == other.text;
    }
};

// Reconstruct the complete frame even if the GUI skipped the previous phase.
inline ToyFrame sampleToy(std::uint64_t elapsedUs) noexcept {
    constexpr double pi = 3.14159265358979323846;
    constexpr unsigned first = toyDelayMs * 1000U;
    constexpr unsigned period = toyPeriodMs * 1000U;
    const auto tick = elapsedUs < first ? 0U : 1U + (elapsedUs - first) / period;
    const unsigned step = static_cast<unsigned>(tick % 101U);
    ToyFrame frame;
    frame.text = static_cast<unsigned>((tick / 101U) % 2U);
    if (step <= 40U) {
        frame.alpha = .2f + .8f * step / 40.f;
        frame.delta = static_cast<float>(std::cos(step * 2 / pi) * (40U - step) / 40.);
    } else {
        const unsigned n = step <= 60U ? 0U : step - 60U;
        frame.alpha = 1.f - n / 40.f;
        frame.delta = 0.f;
        frame.scale = 1.f + n / 20.f;
    }
    return frame;
}

inline double sampleMenuOpacity(std::uint64_t elapsedUs) noexcept {
    constexpr unsigned duration = 20U * fadePeriodMs * 1000U;
    return elapsedUs >= duration ? menuOpacity : menuOpacity * elapsedUs / duration;
}

} // namespace DemoAnimation

class WatchApp;

class WgtTitle : public ExWidget {
public:
    char title[256];
    StressMeter* meter = nullptr;
public:
    ~WgtTitle() noexcept override = default;
    WgtTitle() : ExWidget() {}
public:
    bool init(ExWindow* window);
    void setTitle(const char* str) {
        exstrncpy(title, str, 255);
        title[255] = 0;
    }
    uint32 onLayout(WgtTitle* widget, ExCbInfo* cbinfo);
    void onDrawTitle(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
};

class WndMain : public ExWindow {
    // File/Edit/etc. and their submenus are the two levels in WgtMenu::load().
    struct Fade {
        uint64 id = 0;
        uint64 startMs = 0;
        double opacity = 0.;
    };
    struct Frame {
        DemoAnimation::ToyFrame toy;
        DemoAnimation::BackFrame back;
        DemoAnimation::PanelFrame panel;
        bool updateBack = false, movePanel = false;
        std::array<Fade, 2> menus{};
    } latest;
    ExTimer toyTimer, backBufUpdater, panelTimer, fadeTimers[2], frameRetry;
    uint64 frameStartMs = 0, panelStartMs = 0, panelSteps = 0, nextFade = 0;
    int backStartX = 0;
    bool panelMoving = false, panelReverse = false; // GUI thread only
    int savedPanelX = 0;
    WgtChannels channels;
    uint32 frameSession = 0;
    WatchApp* frameWatch = nullptr;
    bool framePending = false, presenting = false, frameChanged = false;
#ifdef WIN32
    HWND frameWindow = nullptr;
    ExTimer setCursor; // Real pointer input stays on the GUI thread.
#endif
    uint32 updateFrame(ExTimer* timer, ExCbInfo*);
    void setPanelMotion(bool moving);
    void postFrame();
    void finishFrame();
    void presentFrame(uint32 session);
    uint32 onToyDestroyed(ExWidget*, ExCbInfo*);
    bool startFrames(WatchApp& app);
#if defined(WIN32) || defined(CONF_X11)
    ExPoint titlePress{0};
    uint32 titlePressTime = 0;
    bool titleClicked = false;
    bool titleDragging = false;
    uint32 onTitle(ExWidget* widget, ExCbInfo* cbinfo);
    void toggleBorder();
#endif
#ifdef CONF_X11
    ExPoint titleOffset{0};
    unsigned int savedBorder = 0;
    bool borderHidden = false;
#endif
public:
    void stopFrames();
    uint64 startFade();
    void stopFade(uint64 id);
#ifdef CONF_X11
    bool x11Mapped = false;
#endif
    ExWidget panes[3];
    ExWidget btns0[5];
    ExWidget btns1[6];
    ExWidget btns2[6];
    ExWidget wgtBkgd;
    ExPoint img_pt0;
    ExWindow wndBackBuf;
    ExWidget wgtBackBtn;
    ExWidget wgtBackViewer;
    int backBufCnt;
    ExCallbackHandle mainHandler;
    WgtSetup wgtSetup;
    WgtMenu wgtMenu;
    WgtTitle wgtTitle;
    WgtCoreTest coreTest;
    const uint32 WM_APP_TEST = ExRegAppMessage();
public:
    ~WndMain() noexcept override { stopFrames(); }
    WndMain() : ExWindow() {}
public:
    int start(WatchApp& app);
    bool initBtn(ExWidget* parent, ExWidget* btn, const char* name);
    void onExFlush(WndMain* w, const ExRegion* updateRgn) { ExWindow::onExFlush(w, updateRgn); } // apitest
    void onWmPaint(WndMain* w, const ExRegion* updateRgn) { ExWindow::onWmPaint(w, updateRgn); } // apitest
    uint32 onDestroyed(WndMain* w, ExCbInfo* cbinfo);
    uint32 onLayout(WndMain* widget, ExCbInfo* cbinfo);
    uint32 onFocused(WndMain* widget, ExCbInfo* cbinfo);
    uint32 onActMain(WndMain* widget, ExCbInfo* cbinfo);
    uint32 onActBkgd(WndMain* widget, ExCbInfo* cbinfo);
    uint32 onActBtns(ExWidget* widget, ExCbInfo* cbinfo);
    void onDrawBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawTrap(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawBtns(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawPane(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onRbtnDown(WndMain* w, ExCbInfo* cbinfo);
    uint32 onHandler(WndMain* w, ExCbInfo* cbinfo);
    uint32 onFilter(WndMain* w, ExCbInfo* cbinfo);
    ExWidget* moveFocus(int dir);
    ExWidget toy;
    DemoAnimation::ToyFrame toyFrame;
#ifdef WIN32
    const uint32 WM_APP_FRAME = ExRegAppMessage();
    uint32 onFrame(WndMain*, ExCbInfo* cbinfo);
#endif
    void onDrawToy(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onFlushBackBuf(WndMain* w, const ExRegion* updateRgn);
    void onDrawBackBuf(ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage);
    uint32 onBackViewMove(WndMain* widget, ExCbInfo* cbinfo);
};

extern WndMain* gWndMain;

#endif//__wndmain_h__
