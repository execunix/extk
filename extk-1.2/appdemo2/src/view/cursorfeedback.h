/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __cursorfeedback_h__
#define __cursorfeedback_h__

#include <ex.h>

namespace demo2 {

/** @brief 포인터 위치에 입력을 가로채지 않는 표시를 띄우고 흐리게 지운다. */
class CursorFeedback {
private:
    ExWidget marker;
    ExTimer timer;
    ExPoint pointer{0};
    uint64 hold_until = 0;
    float64 opacity = 0.;

    void onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    uint32 onPointer(ExWindow* window, ExCbInfo* info);
    uint32 onTimer(ExTimer* source, ExCbInfo* info);

public:
    void init(ExWindow& window);
    void fini(ExWindow& window);
};

} // namespace demo2

#endif//__cursorfeedback_h__
