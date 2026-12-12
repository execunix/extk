//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include "osal/osal.h"
#include <algorithm>
#include <exwatch.h>
#include <exwindow.h>
#include "message.h"
#include "env.h"
#include "widgetcommand.h"

namespace demo2 {

static const char* message_name(const int32 message, const char* fallback)
{
    switch (message) {
    case WM_CREATE:             return "WM_CREATE";
    case WM_MOVE:               return "WM_MOVE";
    case WM_SIZE:               return "WM_SIZE";
    case WM_PAINT:              return "WM_PAINT";
    case WM_CLOSE:              return "WM_CLOSE";
    case WM_COMMAND:            return "WM_COMMAND";
    case WM_KEYDOWN:            return "WM_KEYDOWN";
    case WM_KEYUP:              return "WM_KEYUP";
    case WM_CHAR:               return "WM_CHAR";
    case WM_MOUSEMOVE:          return "WM_MOUSEMOVE";
    case WM_LBUTTONDOWN:        return "WM_LBUTTONDOWN";
    case WM_LBUTTONUP:          return "WM_LBUTTONUP";
    case WM_LBUTTONDBLCLK:      return "WM_LBUTTONDBLCLK";
#ifdef WIN32
    case WM_MOUSEWHEEL:         return "WM_MOUSEWHEEL";
#endif
    case WM_APP_SHOW:           return "WM_APP_SHOW";
    case WM_APP_LIST_WHEEL:     return "WM_APP_LIST_WHEEL";
    case WM_APP_WIDGET_COMMAND: return "WM_APP_WIDGET_COMMAND";
    case WM_APP_CAPTURE:        return "WM_APP_CAPTURE";
    case WM_APP_KEYDOWN:        return "WM_APP_KEYDOWN";
    default:                    return fallback;
    }
}

static bool trace_enabled(const int32 level)
{
    const int64 verbosity = dprint_verbose;
    return (level >= -verbosity) && (level <= verbosity);
}

void LogUserMessage(const ExMsg& message)
{
    constexpr int32 first_user_message = 0x0400; // WM_USER on Windows
    if ((message.message != WM_COMMAND) &&
        ((message.message < first_user_message) || (message.message >= WM_CbRemove))) {
        return;
    }
    if (!trace_enabled(env.dp_msg)) {
        return;
    }

    dprint1(env.dp_msg, "message: %s (0x%04" PRIx32 ") wParam=0x%" PRIx32
            " lParam=0x%" PRIx64 "\n", message_name(message.message, "WM_USER/WM_APP"),
            static_cast<uint32>(message.message), message.wParam, static_cast<uint64>(message.lParam));
}

static const char* callback_type_name(const uint32 type)
{
    switch (type) {
    case Ex_CbUnknown:    return "Ex_CbUnknown";
    case Ex_CbFilter:     return "Ex_CbFilter";
    case Ex_CbHandler:    return "Ex_CbHandler";
    case Ex_CbPtrMove:    return "Ex_CbPtrMove";
    case Ex_CbPtrEnter:   return "Ex_CbPtrEnter";
    case Ex_CbPtrLeave:   return "Ex_CbPtrLeave";
    case Ex_CbButPress:   return "Ex_CbButPress";
    case Ex_CbButRepeat:  return "Ex_CbButRepeat";
    case Ex_CbButRelease: return "Ex_CbButRelease";
    case Ex_CbActivate:   return "Ex_CbActivate";
    default:              return "listener";
    }
}

void LogViewCallback(const char* const name, const ExWidget* const widget, const ExCbInfo& info)
{
    if (!trace_enabled(env.dp_cbtrk)) {
        return;
    }
    const char* const target = (widget != nullptr) ? widget->getName() : "-";
    const char* const type = callback_type_name(info.type);
    if (const ExMsg* const event = info.exmsg) {
        dprint1(env.dp_cbtrk, "cbtrk: %s widget=%s type=%s(%" PRIu32 ") subtype=%" PRIu32
                " message=%s(0x%04" PRIx32 ") wParam=0x%" PRIx32 " lParam=0x%" PRIx64 "\n",
                name, target, type, info.type, info.subtype, message_name(event->message, "unknown"),
                static_cast<uint32>(event->message), event->wParam, static_cast<uint64>(event->lParam));
    } else {
        dprint1(env.dp_cbtrk, "cbtrk: %s widget=%s type=%s(%" PRIu32 ") subtype=%" PRIu32 "\n",
                name, target, type, info.type, info.subtype);
    }
}

void LogViewEvent(const char* const name, const ExWidget* const widget, const int32 message,
                  const uint32 wParam, const int64 lParam)
{
    ExMsg event(None, message, wParam, lParam);
    LogViewCallback(name, widget, ExCbInfo(Ex_CbUnknown, 0U, &event));
}

/**
 * @brief 터치 패널 축의 샘플 하나를 화면 픽셀 좌표로 바꾼다.
 *
 * 샘플을 패널 범위로 제한한 뒤 64비트 정수 연산으로 화면 범위에 맞춘다.
 * 호출자는 `maximum > minimum`을 만족하는 축 범위와 양수인 화면 크기를 넘긴다.
 * @param sample 장치에서 읽은 축의 원시 좌표.
 * @param minimum 장치 축의 최솟값.
 * @param maximum 장치 축의 최댓값.
 * @param size 대응하는 화면 축의 픽셀 수.
 * @param flipped 화면 좌표의 방향을 반전할 때 참.
 * @return 0부터 @p size 에서 1을 뺀 값까지의 픽셀 좌표.
 */
static int32 scale_axis(int32 sample, int32 minimum, int32 maximum, int32 size, bool flipped)
{
    const int64 offset = static_cast<int64>(std::clamp(sample, minimum, maximum)) - minimum;
    const int64 range = static_cast<int64>(maximum) - minimum;
    const int32 last_pixel = size - 1;
    const int32 pixel = static_cast<int32>((offset * last_pixel) / range);
    return flipped ? (last_pixel - pixel) : pixel;
}

/**
 * @brief 포인터 메시지의 원시 터치 좌표를 화면 좌표로 보정한다.
 *
 * 장치 축별 좌표 범위를 적용하고 필요한 경우 축 방향을 반전한다.
 * 회전 설정이 켜져 있으면 화면 가로·세로에 대응하는 축을 바꾼다.
 * @param[in,out] em 원시 좌표가 들어 있으며 보정 결과를 `pt`에 받을 메시지.
 * @return 화면 좌표를 적용하면 참, 축 범위나 화면 크기가 유효하지 않으면 거짓.
 */
bool TouchCalib(ExMsg& em)
{
    const int32 x_min = env.abs_x_min;
    const int32 x_max = env.abs_x_max;
    const int32 y_min = env.abs_y_min;
    const int32 y_max = env.abs_y_max;

    if ((x_max <= x_min) || (y_max <= y_min) ||
        (env.sm_w <= 0) || (env.sm_h <= 0)) {
        dprint("%s: no valid touch range, pass through.\n", _func_);
        return false;
    }

    // The flip settings refer to the panel axes. A portrait panel's x-axis
    // ends up on the screen's y-axis and needs to be scaled to its height.
    const bool rotate = (env.tch_rotate != 0);
    const int32 x = scale_axis(em.pt.x, x_min, x_max, rotate ? env.sm_h : env.sm_w,
                               env.tch_flip_h != 0);
    const int32 y = scale_axis(em.pt.y, y_min, y_max, rotate ? env.sm_w : env.sm_h,
                               env.tch_flip_v != 0);
    em.pt.set(rotate ? y : x, rotate ? x : y);
    return true;
}

/**
 * @brief 포인터 좌표와 시각을 채우고 GUI 메시지 큐로 보낸다.
 *
 * 이동 제한이 켜져 있고 큐에 메시지가 2개보다 많으면 이동 메시지의 발행을 생략한다.
 * 발행할 때 좌표를 `lParam`에 넣고 현재 GUI watch의 밀리초 단위 시각을 기록한다.
 * @param[in,out] em 종류와 좌표가 설정된 포인터 메시지.
 * @param throttle 대기 중인 메시지 수에 따라 이동 발행을 제한할지 여부.
 * @return 메시지를 큐에 넣었으면 참, 이동이 생략됐거나 큐가 가득 찼으면 거짓.
 */
static bool queue_pointer_event(ExMsg& em, const bool throttle)
{
    // Drop a move that the gui thread did not consume yet, a touch panel
    // reports much faster than the screen can be redrawn.
    if (throttle && (exMsgList.size() > 2UL) && (em.message == WM_MOUSEMOVE)) {
        dprint0("%s: skip frequent move\n", _func_);
        return false;
    }
    em.lParam = MAKELPARAM(em.pt.x, em.pt.y);
    em.time = exWatchDisp->getTickMs();
    // Fill the message first and copy it in one locked step, the gui thread
    // may pull the slot as soon as ExEmitMessage returns it.
    return (ExEmitMessage(&em) != nullptr);
}

/**
 * @brief evdev의 원시 터치 샘플로 GUI 포인터 메시지를 만든다.
 *
 * 좌표를 보정할 수 있으면 보정한 값을 보내고, 장치 범위가 유효하지 않으면 원시 값을
 * 사용한다. 큐에 대기 중인 입력이 쌓이면 이동 발행을 제한한다.
 * @param message 누름, 이동 또는 뗌을 나타내는 메시지 코드.
 * @param point 장치 축 기준의 원시 좌표.
 * @return 포인터 메시지 발행에 성공하면 참.
 */
bool EmitTouchEvent(int32 message, const ExPoint& point)
{
    ExMsg em(None, message, 0U, 0LL);
    em.pt = point;
    (void)TouchCalib(em);
    return queue_pointer_event(em, true);
}

/**
 * @brief 화면 픽셀 좌표를 담은 포인터 메시지를 발행한다.
 *
 * 명령으로 드래그를 재현할 때는 이동 제한을 해제해 한꺼번에 생성한 경로 표본을
 * 순서대로 전송할 수 있다.
 * @param message 누름, 이동 또는 뗌을 나타내는 메시지 코드.
 * @param pt_x 화면 기준 가로 좌표.
 * @param pt_y 화면 기준 세로 좌표.
 * @param throttle 대기 메시지 수에 따라 이동 발행을 제한할지 여부.
 * @return 포인터 메시지 발행에 성공하면 참.
 */
bool EmitPtrEvent(int32 message, int32 pt_x, int32 pt_y, const bool throttle)
{
    ExMsg em(None, message, 0U, 0LL);
    em.pt.set(pt_x, pt_y);
    return queue_pointer_event(em, throttle);
}

/**
 * @brief 진행 중인 포인터 조작을 취소하는 뗌 메시지를 발행한다.
 *
 * 화면 밖 좌표와 @c PTR_CANCELLED 플래그를 사용해 기존 누름과 캡처를 정리하고
 * 위젯이 일반 클릭으로 처리하는 일을 막는다.
 * @return 취소 메시지 발행에 성공하면 참.
 */
bool CancelPtrEvent()
{
    ExMsg em(None, WM_LBUTTONUP);
    em.pt.set(-1, -1);
    em.flag = PTR_CANCELLED;
    return queue_pointer_event(em, false);
}

} // namespace demo2
