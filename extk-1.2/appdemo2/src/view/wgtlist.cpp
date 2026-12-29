/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../../appcommon/appgl.h"
#include "../watch.h"
#include "wgtlist.h"
#include "drawing.h"
#include "../env.h"
#include "../message.h"
#include <algorithm>
#include <cinttypes>

namespace demo2 {

/**
 * @brief 목록 바깥선과 빈 목록 안내를 그린다.
 *
 * 배경을 투명하게 그려 바깥의 모달 패널이 보이도록 한다. 항목 수가 0 이하이면 현재 언어의 안내를
 * 가운데 배치한다.
 *
 * @param canvas 목록이 그려질 캔버스.
 * @param wgtres 목록의 바깥 사각형을 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtList::onDrawSelf(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    AppGl cr(canvas, damage);
    const AppGl::Rect rc(wgtres->calcRect());

    // Use the enclosing popup panel as the list background.
    drawPane(cr, rc, 6., res.c.transparent, res.c.line);

    if (getCount() == 0) {
        drawText(cr, res.s.list_empty, rc, 15., res.c.fg_dim,
                 AppGl::Center | AppGl::VCenter);
    }
}

/**
 * @brief 목록의 가시 행에 해당하는 항목을 그린다.
 *
 * 가시 행 ID를 현재 오프셋에 더해 데이터 인덱스를 계산한다. 선택 인덱스와 같은 행에는 공용 선택
 * 모양을 적용한다.
 *
 * @param canvas 행이 그려질 캔버스.
 * @param wgtres 행 슬롯의 위치와 ID, 상태를 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtList::onDrawRow(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    AppGl cr(canvas, damage);
    const int32 index = getOffset() + wgtres->id;

    drawListRow(cr, wgtres, getItemText(index), (index == getSelect()));
}

/**
 * @brief 현재 오프셋을 나타내는 스크롤 트랙을 그린다.
 *
 * 목록 크기와 표시 행 수를 기준으로 손잡이를 계산한 뒤 공용 그리기 함수에 전달한다. 드래그 판정도
 * 같은 손잡이 계산을 사용한다.
 *
 * @param canvas 트랙이 그려질 캔버스.
 * @param wgtres 트랙의 위치와 크기를 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtList::onDrawTrack(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    AppGl cr(canvas, damage);
    const ExRect rc(wgtres->calcRect());
    const ExRect thumb(thumbRect());

    drawScrollBar(cr, AppGl::Rect(rc), AppGl::Rect(thumb));
}

void WgtList::drawScrollButton(ExCanvas* canvas, const ExWgtRes* button, const ExRegion* damage)
{
    AppGl cr(canvas, damage);
    drawButton(cr, button, button == &btn_up ? res.s.scroll_up : res.s.scroll_down, 15.);
}

// Observe input before ExListView handles it, without changing its result.
uint32 WgtList::traceInput(const ExWidget* widget, const ExCbInfo* info)
{
    LogViewCallback("WgtList::traceInput", widget, *info);
    return Ex_Continue;
}

bool WgtList::onWheel(const ExMsg& message)
{
    if (!calcRect().contain(message.pt)) {
        return false;
    }
    const int64 limit = getCount();
    const int64 delta = std::clamp(message.lParam, -limit, limit);
#ifdef DPRINT
    const int32 previous = getOffset();
#endif
    scrollBy(static_cast<int32>(delta));
    dprint(env.dp_evt, "setOffset: off=%" PRId64 " clamped=%d cur=%d max=%d\n",
           previous + delta, getOffset(), previous, maxOffset());
    return true;
}

bool WgtList::init(ExWidget* parent)
{
    if (ExListView::init(parent, "WgtList", 7) != 0U) return false;
    drawFunc = ExDrawFunc(this, &WgtList::onDrawSelf);
    const ExCallback trace(this, &WgtList::traceInput);
    for (int32 i = 0; i < visible_rows; ++i) {
        rows[i].drawFunc = ExDrawFunc(this, &WgtList::onDrawRow);
        if (!rows[i].tryAddListenerCopy(gWatchGui.cbpool, trace, Ex_CbActivate, 1U)) return false;
    }
    if (!track.tryAddListenerCopy(gWatchGui.cbpool, trace, Ex_CbActivate, 1U)) return false;
    if (!btn_up.tryAddListenerCopy(gWatchGui.cbpool, trace, Ex_CbActivate, 1U)) return false;
    if (!btn_down.tryAddListenerCopy(gWatchGui.cbpool, trace, Ex_CbActivate, 1U)) return false;
    track.drawFunc = ExDrawFunc(this, &WgtList::onDrawTrack);
    btn_up.drawFunc = ExDrawFunc(this, &WgtList::drawScrollButton);
    btn_down.drawFunc = ExDrawFunc(this, &WgtList::drawScrollButton);
    return true;
}

} // namespace demo2
