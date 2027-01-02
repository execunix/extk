/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __lcdout_h__
#define __lcdout_h__

#if CONF_CAIRO
#include "../../appcommon/appgl.h"
#endif
#include "view/wndmain.h"
#if !CONF_CAIRO
#include <exgl.h>
#endif

class LcdOut {
protected:
#if !CONF_CAIRO
    ExglPresenter presenter;
#else
    cairo_surface_t* crs;
    cairo_t*         cr;
#endif
public:
    void onFlush(WndMain* window, const ExRegion* updateRgn);
    bool fini();
    bool init();
};

extern LcdOut gLcdOut;

#endif//__lcdout_h__
