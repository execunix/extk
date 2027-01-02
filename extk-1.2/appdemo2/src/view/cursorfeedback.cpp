/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "cursorfeedback.h"
#include "drawing.h"
#include "../message.h"
#include "wndmain.h"

namespace demo2 {

static constexpr int32 marker_size = 32;

/**
 * @brief 윈도우에 반응 표시 위젯과 입력 필터를 등록한다.
 *
 * 표시 위젯을 숨긴 상태로 만든다. 우선순위 2의 필터는 입력이
 * 위젯에 전달되기 전에 위치를 관찰한다.
 */
bool CursorFeedback::init()
{
    const ExRect rect(0, 0, marker_size, marker_size);
    (void)marker.init(&mainWindow, "cursor_feedback", &rect);
    (void)marker.setFlags(Ex_Visible, Ex_BitFalse);
    marker.drawFunc = ExDrawFunc(this, &CursorFeedback::onDraw);
    return mainWindow.addFilter(pointerFilter, 2U);
}

/**
 * @brief 포인터 표시 기능을 해제한다.
 *
 * 등록했던 입력 필터를 제거하고 페이드를 중단한 뒤 마커를 숨긴다. 윈도우가 파괴될 때 남아 있는 콜백이
 * 위젯을 참조하지 않도록 한다.
 *
 */
void CursorFeedback::fini()
{
    (void)pointerFilter.unbind();
    mainWindow.setPointer(false);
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
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    const ExRect bounds = widget->calcRect();
    const float64 cx = bounds.x + bounds.w / 2.;
    const float64 cy = bounds.y + bounds.h / 2.;
    ExglColor outline = res.c.fg;
    ExglColor accent = res.c.accent;
    outline.a *= .85 * opacity;
    accent.a *= opacity;

#if CONF_CAIRO
    cairo_arc(gl, cx, cy, 11., 0., 2. * pi);
    cairo_set_source_rgba(gl, outline.r, outline.g, outline.b, outline.a);
    cairo_set_line_width(gl, 3.5);
    cairo_stroke_preserve(gl);
    cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
    cairo_set_line_width(gl, 1.75);
    cairo_stroke(gl);
#else
    gl.arc(cx, cy, 11., 0., 2. * pi);
    gl.setSourceRgba(outline.r, outline.g, outline.b, outline.a);
    gl.setLineWidth(3.5);
    gl.strokePreserve();
    gl.setSourceRgba(accent.r, accent.g, accent.b, accent.a);
    gl.setLineWidth(1.75);
    gl.stroke();
#endif
    gl.restoreDraw();
}

/**
 * @brief 포인터 메시지를 관찰해 표시 위치와 유지 시간을 갱신한다.
 *
 * 윈도우 내부에서 받은 이동, 누름, 놓기 좌표를 저장하고 페이드 시작 시점을 갱신한다. 취소 메시지를 받으면
 * 페이드를 중지하고 마커를 숨긴다.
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
        mainWindow.setPointer(false);
        marker.setVisible(false);
    } else if (ExBox(0, 0, window->area.w, window->area.h).contain(message->pt)) {
        pointer = message->pt;
        mainWindow.setPointer(true);
    }
    return Ex_Continue;
}

void CursorFeedback::applyOpacity(float64 value)
{
    ExWindow* const window = marker.getWindow();
    if (window == nullptr || value <= 0.) {
        marker.setVisible(false);
        return;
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

    if (opacity != value) {
        opacity = value;
        (void)marker.damage();
    }
}

} // namespace demo2
