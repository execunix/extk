//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _lcdout_h_
#define _lcdout_h_

#include <ex.h>

namespace demo2 {

// LcdOut - the window flush target.
//
// The window renders into its own canvas; onFlush() copies the damaged part
// of that canvas to the display surface. It is installed as
//   window->flushFunc = ExFlushFunc(&gLcdOut, &LcdOut::onFlush);
// and the gui loop calls it whenever the window has something to show.
/** @brief 창 캔버스의 변경 영역을 화면에 전송하고 PNG 캡처를 제공하는 출력 객체. */
class LcdOut {
private:
    cr_surface_t* crs;  // the display surface, wraps env.fb0_bits
    cr_t*         cr;
#ifdef CONF_X11
    bool frame_ready = false;
    bool initX11(const ExSize& size);
    bool resizeX11(ExWindow* window, const ExSize& size);
#endif // CONF_X11
public:
    LcdOut() noexcept : crs(nullptr), cr(nullptr) {}
public:
    void onFlush(ExWindow* window, const ExRegion* updateRgn);
#ifdef __linux__
    bool capturePng(ExWindow& window, const char* filename);
#endif
#ifdef CONF_X11
    void onPaint(ExWindow* window, const ExRegion* updateRgn);
    uint32 onSize(ExWindow* window, ExCbInfo* cbinfo);
#endif // CONF_X11
    bool init();
    bool fini();
};

extern LcdOut gLcdOut;

} // namespace demo2

#endif // _lcdout_h_
