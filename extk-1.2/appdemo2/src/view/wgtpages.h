//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _wgtpages_h_
#define _wgtpages_h_

#include <ex.h>
#include "wgtbutton.h"

namespace demo2 {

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
    ExWindow* filter_window = nullptr;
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
public:
    virtual ~WgtPageWidgets() noexcept {}
    explicit WgtPageWidgets() noexcept : ExWidget(), counter(40) {}
public:
    void init(ExWidget* const parent);
    void refreshStrings();
    void stopInputFilter();
    int32 getCounter() const { return counter; }
};

// WgtPageAnim - the wind-up robot and partial repair demo.
//
// The timer runs on the gui watch, so its callback may touch the widgets.
// Only the stage child is damaged on every tick, which keeps the repaired
// area small; use "dp fps 0" to see the clip box.
/** @brief 태엽 로봇을 움직이며 타이머와 부분 갱신을 시연하는 페이지다. */
class WgtPageAnim : public ExWidget {
private:
    WgtButton btn_run;
    WgtButton btn_slower;
    WgtButton btn_faster;
    ExWidget  stage;
    ExTimer   timer;
    int32     phase;        // 0..359 degree
    int32     step;         // degree per tick, 1..30
    bool      running;
    bool      paused;       // the Stop button preserves its state between pages

    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onTimer(ExTimer* timer, ExCbInfo* cbinfo);
public:
    virtual ~WgtPageAnim() noexcept {}
    explicit WgtPageAnim() noexcept : ExWidget()
        , phase(0), step(6), running(false), paused(false) {}
public:
    void init(ExWidget* const parent);
    void refreshStrings();
    void setRunning(const bool run);
    bool isRunning() const { return running; }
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

    ExRect imageBounds() const;
    void layoutImage();
    void moveImage(const ExPoint& pointer);
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onImagePointer(ExWidget* widget, ExCbInfo* cbinfo);
public:
    virtual ~WgtPageAbout() noexcept {}
    explicit WgtPageAbout() noexcept : ExWidget() {}
public:
    void init(ExWidget* const parent);
    void refreshStrings();
    void cancelImageDrag();
};

} // namespace demo2

#endif // _wgtpages_h_
