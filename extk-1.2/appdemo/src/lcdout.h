/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __lcdout_h__
#define __lcdout_h__

#include "view/wndmain.h"
#ifdef EX_RENDER_EXGL
#include <exglpresent.h>
#endif

class LcdOut {
protected:
#ifdef EX_RENDER_EXGL
    ExGlPresenter presenter;
#else
    cr_surface_t* crs;
    cr_t*         cr;
#endif
public:
    void onFlush(WndMain* window, const ExRegion* updateRgn);
    bool fini();
    bool init();
};

extern LcdOut gLcdOut;

#endif//__lcdout_h__
