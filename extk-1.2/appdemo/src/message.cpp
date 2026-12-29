/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exwindow.h>
#include <exmessage.h>
#include "message.h"
#include <cstring>
#include "watch.h"
#include "env.h"

bool TouchCalib(ExMsg& em)
{
    const int64 x_min = static_cast<int64>(env.abs_x_min) + env.rel_x_min;
    const int64 x_max = static_cast<int64>(env.abs_x_max) + env.rel_x_max;
    const int64 y_min = static_cast<int64>(env.abs_y_min) + env.rel_y_min;
    const int64 y_max = static_cast<int64>(env.abs_y_max) + env.rel_y_max;
    if (x_min >= x_max || y_min >= y_max || env.fb0_w <= 0 || env.fb0_h <= 0 ||
        env.sm_w <= 0 || env.sm_h <= 0) return false;

    const auto scale = [](int64 value, int64 low, int64 high, int32 pixels) {
        const int64 offset = value < low ? 0 : (value > high ? high - low : value - low);
        return static_cast<int32>((static_cast<uint64>(offset) * pixels) / (high - low));
    };
    const int32 x = scale(em.pt.x, x_min, x_max, env.fb0_w);
    const int32 y = scale(em.pt.y, y_min, y_max, env.fb0_h);
    const int32 raw_x = env.tch_flip_h ? env.fb0_w - 1 - x : x;
    const int32 raw_y = env.tch_flip_v ? env.fb0_h - 1 - y : y;
    const auto clamp = [](int32 value, int32 size) {
        return value < 0 ? 0 : (value >= size ? size - 1 : value);
    };
    em.pt.set(clamp(env.tch_rotate ? raw_y : raw_x, env.sm_w),
              clamp(env.tch_rotate ? raw_x : raw_y, env.sm_h));
    return true;
}

// A cancellation is already outside the screen. Calibration would clamp it
// onto the first pixel and turn the recorded release back into a normal one.
bool PostPtrEvent(ExMsg& sample)
{
    if (!(sample.flag & Ex_PtrCancelled)) (void)TouchCalib(sample);
    sample.lParam = MAKELPARAM(sample.pt.x, sample.pt.y);
    sample.time = static_cast<uint32>(ExGetTickCount() / 1000U);
    if (!ExPostMessage(sample, true)) return false;
    touch_ic_overheat_dataset.push(1U, sample.time);
    return true;
}

bool EmitPtrEvent(const ExMsg& em)
{
    ExMsg sample = em;
    if (!PostPtrEvent(sample)) return false;
#ifdef __linux__
    (void)recordTouchEvent(&sample);
#endif
    return true;
}

bool EmitPtrEvent(const int32 message, const int32 pt_x, const int32 pt_y)
{
    ExMsg em(None, message);
    em.pt.set(pt_x, pt_y);
    if (message == WM_LBUTTONUP && pt_x == -1 && pt_y == -1) em.flag = Ex_PtrCancelled;
    return EmitPtrEvent(em);
}

// ExEmit APIs - deprecated
//
#ifdef WIN32
bool EmitButPress(ExWidget* w, int32 x, int32 y) {
    bool r;
    ExWindow* const window = w->getWindow();
    const HWND hwnd = (window != nullptr) ? window->getHwnd() : None;
    if (hwnd != None) {
        const ExPoint pt(w->getRect().center());
        x += pt.x;
        y += pt.y;
        SetCursorPos(x, y);
        r = (EmitPtrEvent(WM_MOUSEMOVE, x, y) &&
             EmitPtrEvent(WM_LBUTTONDOWN, x, y));
    } else {
        r = false;
    }
    return r;
}

bool EmitButRelease(ExWidget* w, int32 x, int32 y) {
    bool r;
    ExWindow* const window = w->getWindow();
    const HWND hwnd = (window != nullptr) ? window->getHwnd() : None;
    if (hwnd != None) {
        const ExPoint pt(w->getRect().center());
        x += pt.x;
        y += pt.y;
        SetCursorPos(x, y);
        r = EmitPtrEvent(WM_LBUTTONUP, x, y);
    } else {
        r = false;
    }
    return r;
}
#endif
