/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __inputrecording_h__
#define __inputrecording_h__

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
#include <exmessage.h>
#include <extimer.h>

namespace demo2 {

/** @brief GUI 입력을 기록하고 타이머로 재생하는 세션. */
class InputRecording {
    using Clock = std::chrono::steady_clock;

    /** @brief 첫 입력부터의 경과 시간과 재생에 사용할 메시지 필드를 담은 이벤트. */
    struct Event {
        int64 millis;
        int32 message;
        uint32 detail;
        int64 parameter;
        ExPoint point;
        uint32 flags;
    };

    std::string record_path;
    std::FILE* output = nullptr;
    bool failed = false;
    Clock::time_point record_start{};
    ExCallback recordFilter{this, &InputRecording::onInput};
    ExWindow* target = nullptr;
    ExWeakLife target_lifetime;
    ExTimer replay_timer;
    Clock::time_point replay_start;
    std::vector<Event> events;
    size_t next_event = 0;
    bool pointer_down = false;

    uint32 onInput(ExWindow* window, ExCbInfo* info);
    uint32 onReplay(ExTimer* timer, ExCbInfo* info);
    void scheduleReplay();
    bool closeOutput();

public:
    bool prepare(const char* record, const char* replay);
    bool start(ExWindow& window);
    bool finish();
};

} // namespace demo2

#endif//__inputrecording_h__
