/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "../osal/osal.h"
#include "cursorfeedback.h"
#include "drawing.h"
#include "../message.h"

namespace demo2 {

static constexpr int32 marker_size = 32;
static constexpr uint64 micros_per_milli = 1000;
static constexpr uint64 hold_time = 650 * micros_per_milli;
static constexpr uint64 fade_time = 350 * micros_per_milli;
static constexpr uint32 fade_interval = 33;

/**
 * @brief 윈도우에 반응 표시 위젯과 입력 필터를 등록한다.
 *
 * 표시 위젯을 숨긴 상태로 생성하고 GUI 감시 객체에 타이머를 연결한다. 우선순위 2의 필터는 입력이
 * 위젯에 전달되기 전에 위치를 관찰한다.
 *
 * @param window 포인터 입력을 관찰하고 표시를 그릴 윈도우.
 */
void CursorFeedback::init(ExWindow& window)
{
    const ExRect rect(0, 0, marker_size, marker_size);
    (void)marker.init(&window, "cursor_feedback", &rect);
    (void)marker.setFlags(Ex_Visible, Ex_BitFalse);
    marker.drawFunc = ExDrawFunc(this, &CursorFeedback::onDraw);
    timer.initBound(exWatchDisp, window.lifetime(), this, &CursorFeedback::onTimer);
    window.addFilter(this, &CursorFeedback::onPointer, 2U);
}

/**
 * @brief 포인터 표시 기능을 해제한다.
 *
 * 등록했던 입력 필터를 제거하고 타이머를 정리한 뒤 마커를 숨긴다. 윈도우가 파괴될 때 남아 있는 콜백이
 * 위젯을 참조하지 않도록 한다.
 *
 * @param window init()에서 필터를 등록했던 윈도우.
 */
void CursorFeedback::fini(ExWindow& window)
{
    window.removeFilter(ExCallback(this, &CursorFeedback::onPointer));
    timer.fini();
    marker.setVisible(false);
}

/**
 * @brief 포인터 표시를 두 겹의 원형 테두리로 그린다.
 *
 * 위젯의 중앙을 기준으로 전경색과 강조색을 겹쳐 그린다. 두 색의 알파에 현재 페이드 값을 적용하고
 * 손상 영역으로 그리기를 제한한다.
 *
 * @param canvas 표시가 그려질 캔버스.
 * @param widget 표시 위젯의 위치와 크기를 제공하는 리소스.
 * @param damage 다시 그릴 영역.
 */
void CursorFeedback::onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    cr_t* const crp = cr.cr();
    const ExRect bounds = widget->calcRect();
    const float64 cx = bounds.x + bounds.w / 2.;
    const float64 cy = bounds.y + bounds.h / 2.;
    ExCairo::Color outline = res.c.fg;
    ExCairo::Color accent = res.c.accent;
    outline.a *= .85 * opacity;
    accent.a *= opacity;

    cr_arc(crp, cx, cy, 11., 0., 2. * pi);
    setSourceColor(crp, outline);
    cr_set_line_width(crp, 3.5);
    cr_stroke_preserve(crp);
    setSourceColor(crp, accent);
    cr_set_line_width(crp, 1.75);
    cr_stroke(crp);
}

/**
 * @brief 포인터 메시지를 관찰해 표시 위치와 유지 시간을 갱신한다.
 *
 * 윈도우 내부에서 받은 이동, 누름, 놓기 좌표를 저장하고 단발 타이머를 예약한다. 취소 메시지를 받으면
 * 타이머를 중지하고 마커를 숨긴다.
 *
 * @param window 좌표가 유효한지 판단할 윈도우.
 * @param info 포인터 좌표와 취소 플래그를 포함한 필터 호출 정보.
 * @return 기존 입력 처리로 이어지도록 Ex_Continue.
 */
uint32 CursorFeedback::onPointer(ExWindow* window, ExCbInfo* info)
{
    LogViewCallback("CursorFeedback::onPointer", window, *info);
    const ExMsg* const message = info->exmsg;
    if (message == nullptr ||
        (message->message != WM_MOUSEMOVE && message->message != WM_LBUTTONDOWN &&
         message->message != WM_LBUTTONUP)) {
        return Ex_Continue;
    }
    if ((message->flag & PTR_CANCELLED) != 0U) {
        timer.stop();
        marker.setVisible(false);
    } else if (ExBox(0, 0, window->area.w, window->area.h).contain(message->pt)) {
        pointer = message->pt;
        hold_until = ExGetTickCount() + hold_time;
        // Place the marker after this input is handled. A click can bring a
        // dialog to the front, and several queued moves need only one update.
        timer.start(1U);
    }
    return Ex_Continue;
}

/**
 * @brief 표시 위젯의 위치, 앞뒤 순서, 투명도를 갱신한다.
 *
 * 마커를 최근 입력 위치로 이동해 가장 앞에 표시하고, 유지 시간이 끝나면 약 33ms 간격으로 흐리게
 * 그린다. 표시 시간이 끝나면 마커를 숨기고 다음 콜백 예약을 멈춘다.
 *
 * @param source 다음 갱신에 사용할 단발 타이머.
 * @param info 표시 타이머의 호출 정보.
 * @return 타이머 콜백을 정상적으로 마쳤다는 Ex_Continue.
 */
uint32 CursorFeedback::onTimer(ExTimer* source, ExCbInfo* /*info*/)
{
    ExWindow* const window = marker.getWindow();
    const uint64 now = ExGetTickCount();
    if (window == nullptr || now >= hold_until + fade_time) {
        marker.setVisible(false);
        return Ex_Continue;
    }

    const ExPoint position(pointer.x - marker_size / 2, pointer.y - marker_size / 2);
    const bool raise = window->getChildTail() != &marker;
    if (raise) {
        marker.toFront();
    }
    if (raise || position != marker.area.u.pt) {
        marker.setPos(position);
    }
    marker.setVisible(true);

    const bool holding = now < hold_until;
    const float64 next_opacity = holding ? 1. : static_cast<float64>(hold_until + fade_time - now) / fade_time;
    if (opacity != next_opacity) {
        opacity = next_opacity;
        (void)marker.damage();
    }
    const uint32 next = holding
        ? static_cast<uint32>((hold_until - now + micros_per_milli - 1) / micros_per_milli)
        : fade_interval;
    source->start(next);
    return Ex_Continue;
}

} // namespace demo2
