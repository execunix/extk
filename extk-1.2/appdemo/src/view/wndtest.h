/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wndtest_h__
#define __wndtest_h__

#include <ex2.h>

class WndTest : public ExWindow {
public:
    ExWidget btns0[5];
    ExWidget edit;
    #ifdef WIN32
    HWND hwndEdit;
    #endif // WIN32
    ExTimer timer;
public:
    ~WndTest() noexcept override = default;
    WndTest() : ExWindow() {}
public:
    int start();
    void initEdit(int x, int y, int w, int h);
    bool initBtn(ExWidget* parent, ExWidget* btn, const char* name);
    uint32 onDestroyed(WndTest* w, ExCbInfo* cbinfo);
    uint32 onLayout(WndTest* widget, ExCbInfo* cbinfo);
    uint32 onActMain(WndTest* widget, ExCbInfo* cbinfo);
    uint32 onActBtns(ExWidget* widget, ExCbInfo* cbinfo);
    void onDrawBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawBtns(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onFilter(WndTest* w, ExCbInfo* cbinfo);
    uint32 onTimer(ExTimer* timer, ExCbInfo* cbinfo);
};

#endif//__wndtest_h__
