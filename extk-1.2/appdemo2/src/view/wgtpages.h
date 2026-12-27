/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtpages_h__
#define __wgtpages_h__

#include <ex2.h>
#include <etsurface.h>
#include <memory>
#include "wgtbutton.h"

namespace demo2 {

class WndMain;

// The content pages of the main window. Exactly one of them is visible at a
// time, the window shows and hides them with ExWidget::setVisible().
//
// Every page follows the same shape:
//   - init(parent) creates the children and registers the callbacks
//   - an Ex_CbLayout listener places the children, so the page follows any
//     window size without a single hard coded screen position
//   - an Ex_CbActivate listener of the page handles every child button, the
//     children are compared by address
//   - a draw function paints the page background and the dynamic values

// WgtPageWidgets - the widget and the callback demo.
/** @brief 카운터, 터치 범위, 임시 입력 필터를 시연하는 페이지다. */
class WgtPageWidgets : public ExWidget {
private:
    WgtButton btn_dec;
    WgtButton btn_inc;
    WgtButton btn_reset;
    WgtButton btn_toggle;
    ExWidget  gauge;        // drawn by this page, it owns no logic
    ExWidget  hit_demo;
    ExWidget  filter_demo;
    WgtButton hit_target;
    WgtButton filter_button;
    ExCallbackHandle inputFilter;
    ExPoint   filter_point{0};
    bool      filter_sampled = false;
    uint32    hit_count = 0;
    int32     counter;      // 0..counter_max, shown by the gauge

    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onInputFilter(ExWindow* window, ExCbInfo* cbinfo);
    void addCounter(const int32 delta);
    void setInputFilter(bool enabled);
    void refreshFilterButton();
public:
    static constexpr int32 counter_max = 100;

    ~WgtPageWidgets() noexcept override = default;
    explicit WgtPageWidgets() noexcept : ExWidget(), counter(40) {}

    [[nodiscard]] bool init(ExWidget* const parent);
    void refreshStrings();
    void stopInputFilter();
    int32 getCounter() const noexcept { return counter; }
};

// WgtPageAnim - the wind-up robot and partial repair demo.
//
// The main thread samples the phase. The GUI presents pre-rendered frames.
// The worker receives a producer handle and a copy of the next pose and colors.
/** @brief 태엽 로봇을 움직이며 애니메이션과 부분 갱신을 시연하는 페이지다. */
class WgtPageAnim : public ExWidget {
private:
    WndMain& mainWindow;
    WgtButton btn_run;
    WgtButton btn_slower;
    WgtButton btn_faster;
    ExWidget  stage;
    EtSurface robot;
    struct RobotWorker;
    std::unique_ptr<RobotWorker> worker;
    void updateMotion();
    void prepareFrame();
    uint64    frame = 0;
    int32     phase;        // 0..359 degree
    int32     step;         // degree per tick, 1..30
    bool      running;
    bool      paused;       // the Stop button preserves its state between pages

    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
public:
    ~WgtPageAnim() noexcept override;
    explicit WgtPageAnim(WndMain& window) noexcept;

    [[nodiscard]] bool init();
    void refreshStrings();
    void setRunning(const bool run);
    void applyMotion(uint64 tick, int32 nextPhase);
    bool isRunning() const noexcept { return running; }
};

// WgtPageAbout - the environment report and the modal dialog demo.
/** @brief 프로그램 정보와 드래그 가능한 이미지, 팝업 버튼을 표시한다. */
class WgtPageAbout : public ExWidget {
private:
    ExWidget  image;
    WgtButton btn_popup;
    WgtButton btn_quit;
    ExPoint   image_grab{0};
    float64   image_x_fraction = 1.;
    float64   image_y_fraction = 1.;

    ExRect imageBounds() const noexcept;
    void layoutImage();
    void moveImage(const ExPoint& pointer);
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onImagePointer(ExWidget* widget, ExCbInfo* cbinfo);
public:
    ~WgtPageAbout() noexcept override = default;
    explicit WgtPageAbout() noexcept : ExWidget() {}

    [[nodiscard]] bool init(ExWidget* const parent);
    void refreshStrings();
    void cancelImageDrag();
};

} // namespace demo2

#endif//__wgtpages_h__
