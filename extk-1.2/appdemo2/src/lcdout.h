/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __lcdout_h__
#define __lcdout_h__

#if CONF_CAIRO
#include "../../appcommon/appgl.h"
#endif
#include <extk2.h>
#if defined(__linux__) && !CONF_CAIRO
#include <exgl.h>
#endif

namespace demo2 {

// LcdOut - the window flush target.
//
// The window renders into its own canvas; onFlush() copies the damaged part
// of that canvas to the display surface. It is installed as
//   window->flushFunc = ExFlushFunc(&gLcdOut, &LcdOut::onFlush);
// and the gui loop calls it whenever the window has something to show.
/** @brief 윈도우 캔버스의 변경 영역을 화면에 전송하고 PNG 캡처를 제공하는 출력 객체. */
class LcdOut {
private:
#ifdef __linux__
#if CONF_CAIRO
    cairo_surface_t* crs = nullptr;  // the display surface, wraps env.fb0_bits
    cairo_t*         cr = nullptr;
#else
    ExglPresenter presenter;
#endif
#endif
    ExRegion painted;   // reuse the damage rectangle buffer across frames
#ifdef CONF_X11
    bool initX11(const ExSize& size);
#endif
#if defined(CONF_X11) || defined(WIN32)
    bool frame_ready = false;
    bool resizeCanvas(ExWindow* window, const ExSize& size);
#endif
public:
    void onFlush(ExWindow* window, const ExRegion* updateRgn);
    bool capturePng(ExWindow& window, const char* filename);
#if defined(CONF_X11) || defined(WIN32)
    void onPaint(ExWindow* window, const ExRegion* updateRgn);
    uint32 onSize(ExWindow* window, ExCbInfo* cbinfo);
#endif
    bool init();
    bool fini();
};

extern LcdOut gLcdOut;

} // namespace demo2

#endif//__lcdout_h__
