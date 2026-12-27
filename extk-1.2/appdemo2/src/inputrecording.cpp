/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "osal/osal.h"
#include "inputrecording.h"
#include <algorithm>
#include <cinttypes>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <exapp.h>
#include <exwindow.h>
#include "appdemo2.h"
#include "message.h"

namespace demo2 {

static constexpr char recording_header[] = "appdemo2-input-v1";
static constexpr struct {
    int32 message;
    const char* name;
} recorded_messages[] = {
    { WM_MOUSEMOVE, "move" },
    { WM_LBUTTONDOWN, "down" },
    { WM_LBUTTONUP, "up" },
    { WM_APP_LIST_WHEEL, "wheel" },
    { WM_KEYDOWN, "key_down" },
    { WM_KEYUP, "key_up" },
    { WM_CHAR, "char" },
};

/**
 * @brief 녹화 경로를 보관하고 재생 입력을 메모리에 읽는다.
 *
 * 재생 파일의 버전 머리글과 이벤트별 필드, 시각 순서, 취소 플래그를 검사한다.
 * 재생 경로가 `nullptr`이면 파일을 열지 않고 준비를 마친다.
 * @param record 복사할 녹화 경로 또는 @c nullptr.
 * @param replay 읽을 재생 파일 경로 또는 @c nullptr.
 * @return 준비에 성공하면 참, 재생 파일이 유효하지 않거나 읽지 못하면 거짓.
 */
bool InputRecording::prepare(const char* record, const char* replay)
{
    record_path = record ? record : "";
    if (replay == nullptr) {
        return true;
    }
    const NativePath path = nativePath(replay);
    if (path.empty()) {
        std::fprintf(stderr, "%s: invalid replay path\n", APP_NAME);
        return false;
    }
    std::ifstream input(path.c_str());
    if (!input) {
        std::perror(replay);
        return false;
    }
    std::string line;
    if (!std::getline(input, line) || line != recording_header) {
        std::fprintf(stderr, "%s: invalid recording header in %s\n", APP_NAME, replay);
        return false;
    }
    int64 previous_millis = 0;
    size_t line_number = 1;
    std::vector<Event> loaded;
    while (std::getline(input, line)) {
        ++line_number;
        Event event{};
        std::istringstream fields(line);
        std::string name, extra;
        int64 detail, flags;
        const bool parsed = static_cast<bool>(fields >> event.millis >> name >> detail >>
                                             event.parameter >> event.point.x >> event.point.y >> flags);
        const auto entry = std::find_if(std::begin(recorded_messages), std::end(recorded_messages),
                                        [&name](const auto& item) { return name == item.name; });
        if (!parsed || (fields >> extra) || entry == std::end(recorded_messages) ||
            event.millis < previous_millis || detail < 0 ||
            detail > std::numeric_limits<uint32>::max() ||
            (flags != 0 && (entry->message != WM_LBUTTONUP || flags != PTR_CANCELLED))) {
            std::fprintf(stderr, "%s: invalid recording event in %s:%zu\n",
                         APP_NAME, replay, line_number);
            return false;
        }
        event.message = entry->message;
        event.detail = static_cast<uint32>(detail);
        event.flags = static_cast<uint32>(flags);
        loaded.push_back(event);
        previous_millis = event.millis;
    }
    if (!input.eof() || input.bad()) {
        std::fprintf(stderr, "%s: cannot read recording %s\n", APP_NAME, replay);
        return false;
    }
    events.swap(loaded);
    return true;
}

/**
 * @brief GUI가 동작하기 전에 녹화 필터나 재생 타이머를 설치한다.
 *
 * 녹화는 새 파일에 버전 머리글을 쓰고 페이지 및 대화상자보다 먼저 메시지를
 * 보는 필터를 등록한다. 재생할 이벤트가 있으면 현재를 기준 시각으로 삼아
 * 첫 이벤트의 타이머를 예약한다.
 * @param window 녹화 필터를 설치할 윈도우.
 * @return 준비한 모드를 시작할 수 있으면 참, 녹화 파일을 열거나 초기화하지 못하면 거짓.
 */
bool InputRecording::start(ExWindow& window)
{
    if (record_path.empty() && events.empty()) {
        return true;
    }
    target = &window;
    target_lifetime = window.lifetime();
    if (!record_path.empty()) {
        const NativePath path = nativePath(record_path.c_str());
        output = createNewFile(path);
        if (output == nullptr) {
            std::perror(record_path.c_str());
            return false;
        }
        if (std::fprintf(output, "%s\n", recording_header) < 0 || std::fflush(output) != 0) {
            std::perror(record_path.c_str());
            (void)closeOutput();
            removeFile(path);
            return false;
        }
        // Observe dispatched input before page and dialog filters consume it.
        if (!window.addFilter(recordFilter, 1U)) {
            (void)closeOutput();
            removeFile(path);
            return false;
        }
    }
    if (!events.empty()) {
        replay_timer.initBound(exWatchDisp, target_lifetime, this, &InputRecording::onReplay);
        replay_start = Clock::now();
        scheduleReplay();
    }
    return true;
}

/**
 * @brief 녹화 대상 GUI 메시지를 전달 순서대로 기록한다.
 *
 * 첫 녹화 대상 메시지를 기준으로 경과 시간을 밀리초 단위로 계산한다.
 * 메시지마다 출력 버퍼를 비우고, 기록 실패 시 세션에 오류를 저장한 뒤 파일을 닫는다.
 * @param[in] window 녹화 필터가 설치된 윈도우.
 * @param info 현재 메시지를 전달하는 윈도우 필터 콜백 정보.
 * @return 이후 필터도 같은 메시지를 받도록 @c Ex_Continue.
 */
uint32 InputRecording::onInput(ExWindow* /*window*/, ExCbInfo* info)
{
    if (output == nullptr || info->exmsg == nullptr) {
        return Ex_Continue;
    }
    const ExMsg& msg = *info->exmsg;
    const auto entry = std::find_if(std::begin(recorded_messages), std::end(recorded_messages),
                                    [&msg](const auto& item) { return msg.message == item.message; });
    if (entry == std::end(recorded_messages)) {
        return Ex_Continue;
    }
    const auto now = Clock::now();
    if (record_start == Clock::time_point()) {
        record_start = now;
    }
    const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now - record_start).count();
    if (std::fprintf(output, "%" PRId64 " %s %" PRIu32 " %" PRId64 " %" PRId32 " %" PRId32 " %" PRIu32 "\n",
                     static_cast<std::int64_t>(millis), entry->name, msg.wParam,
                     static_cast<std::int64_t>(msg.lParam),
                     msg.pt.x, msg.pt.y, msg.flag) < 0 ||
        std::fflush(output) != 0) {
        std::perror(record_path.c_str());
        failed = true;
        (void)closeOutput();
    }
    return Ex_Continue;
}

/**
 * @brief 재생 기준 시각에 맞춰 다음 단발 타이머를 예약한다.
 *
 * 대기 시간을 1에서 60000밀리초 사이로 제한한다. 같은 시각에 기록된 이벤트도
 * 서로 다른 메시지 처리 시점에 보낸다. 마지막 이벤트 다음에는 종료 처리용
 * 타이머를 한 번 더 예약한다.
 */
void InputRecording::scheduleReplay()
{
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        Clock::now() - replay_start).count();
    const int64 remaining = (next_event < events.size()) ? events[next_event].millis - elapsed : 0;
    // Even equal timestamps must take separate dispatch turns. Opening a
    // dialog discards pending motion/button events before entering its loop.
    replay_timer.start(static_cast<uint32>(std::clamp<int64>(remaining, 1, 60000)));
}

/**
 * @brief 예정 시각에 도달한 녹화 이벤트 하나를 GUI 입력으로 발행한다.
 *
 * 예정 시각 전이면 타이머를 다시 예약한다. 큐가 가득 찼으면 같은 이벤트를 재시도하고,
 * 성공하면 다음 이벤트로 넘어간다. 재생 종료 시 남은 포인터 누름을 취소한다.
 * @param timer 큐가 가득 찼을 때 재시도를 예약할 재생 타이머.
 * @param[in] info 타이머가 전달하는 콜백 메타데이터.
 * @return 타이머 콜백 처리를 마친 뒤 @c Ex_Continue.
 */
uint32 InputRecording::onReplay(ExTimer* timer, ExCbInfo* /*info*/)
{
    if (next_event == events.size()) {
        if (pointer_down && !CancelPtrEvent()) {
            timer->start(1U);
        } else {
            std::fprintf(stderr, "%s: replay finished\n", APP_NAME);
        }
        return Ex_Continue;
    }
    const Event& event = events[next_event];
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        Clock::now() - replay_start).count();
    if (elapsed < event.millis) {
        scheduleReplay();
        return Ex_Continue;
    }
    ExMsg msg(target->getHwnd(), event.message, event.detail, event.parameter);
#ifdef WIN32
    // The recording already carries the modifiers. Do not sample live keys.
    if (msg.message == WM_KEYDOWN) {
        msg.message = WM_APP_KEYDOWN;
    } else if (msg.message == WM_KEYUP) {
        msg.message = WM_APP_KEYUP;
    }
#endif
    msg.pt = event.point;
    msg.flag = event.flags;
    msg.time = exWatchDisp->getTickMs();
    if (!ExPostMessage(msg, target_lifetime)) {
        timer->start(1U);
        return Ex_Continue;
    }
    if (event.message == WM_LBUTTONDOWN || event.message == WM_LBUTTONUP) {
        pointer_down = event.message == WM_LBUTTONDOWN;
    }
    ++next_event;
    scheduleReplay();
    return Ex_Continue;
}

/**
 * @brief 열린 녹화 스트림을 닫고 세션 오류 상태를 반환한다.
 *
 * 닫기 실패도 녹화 오류로 기록하고 스트림 포인터를 초기화한다.
 * @return 이 세션에서 기록하거나 닫는 동안 감지한 오류가 없으면 참.
 */
bool InputRecording::closeOutput()
{
    if (output != nullptr) {
        if (std::fclose(output) != 0) {
            std::perror(record_path.c_str());
            failed = true;
        }
        output = nullptr;
    }
    return !failed;
}

/**
 * @brief 재생 타이머를 해제하고 녹화 출력을 마무리한다.
 *
 * GUI Watch가 정리되기 전에 호출해 남은 재생 예약을 취소하고 파일을 닫는다.
 * @return 녹화 중 감지하거나 파일을 닫을 때 발생한 오류가 없으면 참.
 */
bool InputRecording::finish()
{
    replay_timer.fini();
    (void)recordFilter.unbind();
    target = nullptr;
    target_lifetime = {};
    return closeOutput();
}

} // namespace demo2
