/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../watch.h"
#include "wgtlist.h"
#include "drawing.h"
#include "../env.h"
#include "../message.h"
#include <algorithm>
#include <cinttypes>

namespace demo2 {

void WgtList::clearRowCache() noexcept
{
    captions = {};
}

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
    try {
        const ExglRect rc(wgtres->calcRect());

        // Use the enclosing popup panel as the list background.
        drawPane(gl, rc, 6., res.c.transparent, res.c.line);

        if (getCount() == 0) {
            drawText(gl, res.s.list_empty, rc, 15., res.c.fg_dim,
                     ExglText::Center | ExglText::VCenter);
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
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
    if (wgtres->getFlags(Ex_Ghost)) return;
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
    try {
        const int32 index = getOffset() + wgtres->id;

        const auto* const text = getItemText(index);
        auto* const slot = text ? captions.slot(index, std::min(visible_rows, getCount()), text) : nullptr;
        const bool selected = index == getSelect();
        const ExglRect rc(wgtres->calcRect());

        if (selected || wgtres->getFlags(Ex_PtrEntered | Ex_ButPressed) != 0U) {
            pathRoundRect(gl, rc, 3.);
            const auto& row = selected ? res.c.row_selected : res.c.row_hover;
#if CONF_CAIRO
            cairo_set_source_rgba(gl, row.r, row.g, row.b, row.a);
            cairo_fill(gl);
#else
            gl.setSourceRgba(row.r, row.g, row.b, row.a);
            gl.fill();
#endif
        }

        if (selected) {
            // The accent bar makes the selection readable on a dim panel.
#if CONF_CAIRO
            cairo_set_source_rgba(gl, res.c.accent.r, res.c.accent.g, res.c.accent.b, res.c.accent.a);
            cairo_rectangle(gl, rc.x + 1., rc.y + 3., 3., rc.h - 6.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(rc.x + 1., rc.y + 3., 3., rc.h - 6., res.c.accent);
#endif
        }

        // The separator line, drawn under every row but the last visible one.
#if CONF_CAIRO
        cairo_set_line_width(gl, 1.);
        cairo_set_source_rgba(gl, res.c.row_line.r, res.c.row_line.g, res.c.row_line.b, res.c.row_line.a);
        cairo_move_to(gl, rc.x + 2., (rc.y + rc.h) - .5);
        cairo_line_to(gl, (rc.x + rc.w) - 2., (rc.y + rc.h) - .5);
        cairo_stroke(gl);
#else
        gl.setLineWidth(1.);
        gl.setSourceRgba(res.c.row_line.r, res.c.row_line.g, res.c.row_line.b, res.c.row_line.a);
        gl.moveTo(rc.x + 2., (rc.y + rc.h) - .5);
        gl.lineTo((rc.x + rc.w) - 2., (rc.y + rc.h) - .5);
        gl.stroke();
#endif

        ExglRect tr(rc);
        tr.x += 14.;
        tr.w -= 22.;
        drawText(gl, text, tr, 15.,
                 (selected ? res.c.fg : res.c.fg_dim),
                 ExglText::Left | ExglText::VCenter, selected, slot);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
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
    try {
        const ExglRect track(wgtres->calcRect());
        const ExglRect thumb(thumbRect());
        drawPane(gl, track, 4., res.c.btn_N[1], res.c.line);

        if ((thumb.w > 0.) && (thumb.h > 0.)) {
            pathRoundRect(gl, thumb, 4.);
            const auto& thumbColor = res.c.scroll_thumb;
#if CONF_CAIRO
            cairo_set_source_rgba(gl, thumbColor.r, thumbColor.g, thumbColor.b, thumbColor.a);
            cairo_fill(gl);
#else
            gl.setSourceRgba(thumbColor.r, thumbColor.g, thumbColor.b, thumbColor.a);
            gl.fill();
#endif
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

void WgtList::drawScrollButton(ExCanvas* canvas, const ExWgtRes* button, const ExRegion* damage)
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
    try {
        drawButton(gl, button, button == &btn_up ? res.s.scroll_up : res.s.scroll_down, 15.);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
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
