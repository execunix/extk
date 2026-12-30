/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wgtsetup_h__
#define __wgtsetup_h__

#include <extk2.h>

class WgtPage1 : public ExWidget {
    ExWidget buttons[11];
    int selected = 0;
    // TCP rate and size, stress mode, requests in flight, FPS and blend layers.
    int steps[6] = {3, 5, 0, 3, 1, 3};
    int savedRate = 0, savedSize = 0;
    void onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    uint32 onAdjust(ExWidget* widget, ExCbInfo* cbinfo);
    void adjust(int field, int delta);
    int lastStep(int field) const noexcept;
public:
    ExTimer* stressTimer = nullptr;
    bool init(ExWidget* parent, const ExRect& rc);
    void onKey(unsigned key);
    void selectTab(bool stressPage);
    bool stressPage() const noexcept;
    unsigned rate() const noexcept;
    unsigned packetSize() const noexcept;
    bool stress() const noexcept;
    unsigned inFlight() const noexcept;
    unsigned fps() const noexcept;
    unsigned layers() const noexcept;
};

class WgtSetup : public ExWidget {
    ExModalHandle modal;
    void onWidgetDestroyed() override;
    ExCallbackHandle filter;
    ExCallbackHandle handler;
    ExCallbackHandle parentLayout;
    ExPoint dragOffset{0};
    void moveWithin(const ExWidget& parent, ExPoint pos);
    const uint32 WM_APP_SETUP = ExRegAppMessage();
public:
    ExWidget title;
    ExWidget close;
    ExWidget tab1;
    WgtPage1 page1;
    ExWidget tab2;
public:
    ~WgtSetup() noexcept override { fini(); }
    WgtSetup() : ExWidget() {}
public:
    void onDrawSetup(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onTitleMove(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onFocused(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onHandler(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onFilter(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    void fini();
    bool init(ExWindow& window);
    bool isSelectable(const ExPoint& pt) noexcept override;
    void showModal(ExWindow& window, int x, int y);
};

#endif//__wgtsetup_h__
