/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtsetup_h__
#define __wgtsetup_h__

#include <ex.h>

class WgtPage1 : public ExWidget {
    ExWidget label1;
    ExWidget button1;
public:
    ~WgtPage1() noexcept override { fini(); }
    WgtPage1() : ExWidget() {}
public:
    void fini();
    void init(ExWidget* parent, ExRect& rc);
};

class WgtPage2 : public ExWidget {
    ExWidget label1;
    ExWidget button1;
public:
    ~WgtPage2() noexcept override { fini(); }
    WgtPage2() : ExWidget() {}
public:
    void fini();
    void init(ExWidget* parent, ExRect& rc);
};

class WgtPage3 : public ExWidget {
    ExWidget label1;
    ExWidget button1;
public:
    ~WgtPage3() noexcept override { fini(); }
    WgtPage3() : ExWidget() {}
public:
    void fini();
    void init(ExWidget* parent, ExRect& rc);
};

class WgtSetup : public ExWidget {
    ExModalHandle modal;
    void onWidgetDestroyed() override;
    ExCallbackHandle filter;
    ExCallbackHandle handler;
    const uint32 WM_APP_SETUP = ExRegAppMessage();
public:
    ExWidget title;
    ExWidget close;
    ExWidget tab1;
    WgtPage1 page1;
    ExWidget tab2;
    WgtPage2 page2;
    ExWidget tab3;
    WgtPage3 page3;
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
    void showModal(ExWindow& window, int x, int y);
};

#endif//__wgtsetup_h__
