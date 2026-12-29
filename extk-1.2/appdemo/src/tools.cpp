/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <fstream>
#include <exdebug.h>
#include "tools.h"

TouchRecordStack touch_ic_overheat_dataset;

#ifdef __linux__
class tchrec_stream : public std::ofstream {
public:
    tchrec_stream() noexcept : std::ofstream() {}
};

static tchrec_stream tchrec_fp;
static uint32 up_tick = 0U;
static uint32 msg_tick = 0U;
static int32 prev_message = 0;

bool stopTouchRecord()
{
    if (tchrec_fp.is_open()) {
        tchrec_fp.close();
    }
    return true;
}

bool startTouchRecord(const char* path)
{
    bool ret = false;
    (void)stopTouchRecord();
    tchrec_fp.open(path);
    up_tick = static_cast<uint32>(ExGetTickCount() / 1000U);
    msg_tick = up_tick;
    prev_message = 0;
    if (tchrec_fp.is_open() && !tchrec_fp.fail()) {
        (void)(tchrec_fp << "# touch down|move|up x y" << std::endl);
        ret = true;
    }
    return ret;
}

bool recordTouchEvent(const ExMsg* const em)
{
    bool ret = false;
    if (tchrec_fp.is_open() && !tchrec_fp.fail()) {
        const char* msg_str;
        if (em->message == WM_LBUTTONDOWN) {
            msg_str = "down";
            const uint32 diff = em->time - up_tick;
            (void)(tchrec_fp << "#sleep " << (static_cast<float64>(diff) / 1000.) << std::endl);
        } else if (em->message == WM_LBUTTONUP) {
            msg_str = "up";
            up_tick = em->time;
        } else if (em->message == WM_MOUSEMOVE) {
            msg_str = "move";
            const uint32 diff = em->time - msg_tick;
            if ((prev_message == em->message) && (diff < 500U)) {
                msg_str = nullptr;
            }
        } else {
            msg_str = nullptr;
        }
        prev_message = em->message;
        if (msg_str != nullptr) {
            (void)(tchrec_fp << "touch " << msg_str << " ");
            (void)(tchrec_fp << em->pt.x << " " << em->pt.y);
            (void)(tchrec_fp << " #" << em->time);
            if (em->flag & Ex_PtrCancelled) (void)(tchrec_fp << " cancelled");
            (void)(tchrec_fp << std::endl);
            msg_tick = em->time;
            ret = !tchrec_fp.fail();
        }
    }
    return ret;
}

bool recordEventMark(const char* const msg, const int32 wparam)
{
    bool ret = false;
    if (tchrec_fp.is_open() && !tchrec_fp.fail()) {
        (void)(tchrec_fp << "# " << msg << ": " << wparam << std::endl);
        ret = true;
    }
    return ret;
}
#endif // __linux__
