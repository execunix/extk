/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "../watch.h"
#include "wgtpopup.h"
#include "../message.h"
#include <algorithm>
#include <cmath>

namespace demo2 {

static constexpr int32 dialog_w = 380;
static constexpr int32 dialog_h = 190;
static constexpr int32 message_top = 56;
static constexpr int32 message_bottom = 72;
static constexpr int32 message_padding = 16;
static constexpr double message_size = 15.;

/**
 * @brief 모달 패널의 배경과 제목, 안내 문구를 그린다.
 *
 * 드래그가 정한 패널 좌표를 윈도우 기준으로 옮기고 갱신 영역 안에서 합성한다.
 * @param canvas 그리기 대상 캔버스.
 * @param wgtres 오버레이의 위치와 크기를 제공하는 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtPopup::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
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
        const ExglRect all(wgtres->calcRect());

        ExRect dlg(drag.rect());
        dlg.move(static_cast<int32>(all.x), static_cast<int32>(all.y));
        const ExglRect box(dlg);

        drawModalPane(gl, all, dlg, damage);

        ExglRect rc(box);
        rc.x += message_padding;
        rc.w -= 2 * message_padding;
        if (rc.w <= 0.) return gl.restoreDraw();
        rc.y += 12.;
        rc.h = 30.;
#if CONF_CAIRO
        cairo_save(gl);
        cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
        cairo_clip(gl);
#else
        gl.save();
        gl.rectangle(rc.x, rc.y, rc.w, rc.h);
        gl.clip();
#endif
        try {
            drawText(gl, title.c_str(), rc, 19., res.c.fg, ExglText::Left | ExglText::VCenter, true);
        } catch (...) {
#if CONF_CAIRO
            cairo_restore(gl);
#else
            gl.restore();
#endif
            throw;
        }
#if CONF_CAIRO
        cairo_restore(gl);
#else
        gl.restore();
#endif

        rc.y = box.y + message_top;
        rc.h = box.h - message_top - message_bottom;
        if (rc.h <= 0. || message.empty()) return gl.restoreDraw();
        const auto& dim = res.c.fg_dim;
#if CONF_CAIRO
        cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
        cairo_clip(gl);
        cairo_set_font_face(gl, res.f.gothic.crf);
        cairo_set_font_size(gl, message_size);
        cairo_set_source_rgba(gl, dim.r, dim.g, dim.b, dim.a);
#else
        gl.rectangle(rc.x, rc.y, rc.w, rc.h);
        gl.clip();
        gl.set_font(res.f.gothic.crf, message_size);
        gl.setSourceRgba(dim.r, dim.g, dim.b, dim.a);
#endif
        body.draw(gl.gc(), rc.x, rc.y - scroll);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 패널 크기와 표시 중인 응답 버튼에 맞춰 배치한다.
 *
 * 취소 버튼이 표시되면 두 버튼을 나란히 놓고, 확인 버튼만 표시되면 오른쪽에 맞춘다.
 * @param widget 배치 콜백을 호출한 위젯.
 * @param cbinfo 완료 시 Ex_LayoutDone을 기록할 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtPopup::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        const int32 width = std::min(area.w, dialog_w) - 2 * message_padding;
        const int32 room = std::max(0, area.h - message_top - message_bottom);
        auto* const window = getWindow();
        double content = 0.;
        if (!message.empty() && width > 0 && room > 0 && window && window->canvas &&
            window->canvas->prepare<DemoGl>()) {
            auto& gl = window->canvas->gc<DemoGl>();
            if (gl.saveDraw()) {
#if CONF_CAIRO
                cairo_identity_matrix(gl);
#else
                gl.identityMatrix();
#endif
                gl.clip(nullptr);
                try {
#if CONF_CAIRO
                    cairo_set_font_face(gl, res.f.gothic.crf);
                    cairo_set_font_size(gl, message_size);
#else
                    gl.set_font(res.f.gothic.crf, message_size);
#endif
                    ExTextLayout::Block::Options options;
                    options.lineGap = 2.;
                    if (body.layout(gl.gc(), message, {0, 0, width, room}, options)) content = body.height();
                } catch (...) {
                    gl.restoreDraw();
                    throw;
                }
                gl.restoreDraw();
            }
        }
        const int32 height = static_cast<int32>(std::ceil(std::min(content, static_cast<double>(room))));
        const ExRect dlg(drag.layout(area.u.sz, dialog_w, std::max(dialog_h, height + message_top + message_bottom)));
        scrollLimit = std::max(0., content - std::max(0, dlg.h - message_top - message_bottom));
        scroll = std::min(scroll, scrollLimit);
        const int32 bw = 110;
        const int32 bh = 40;
        const int32 by = (dlg.y + dlg.h) - (bh + 16);
        ExRect rc;
        if (btn_cancel.isFlagVisible()) {
            (void)btn_ok.layout(rc.set((dlg.x + dlg.w) - ((bw * 2) + 16 + 12), by, bw, bh));
            (void)btn_cancel.layout(rc.set((dlg.x + dlg.w) - (bw + 16), by, bw, bh));
        } else {
            (void)btn_ok.layout(rc.set((dlg.x + dlg.w) - (bw + 16), by, bw, bh));
        }
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 활성화된 응답 버튼에 따라 모달 루프를 해제한다.
 *
 * 최종 클릭만 응답으로 처리한다. 패널 바깥을 눌렀을 때는 팝업을 유지한다.
 * @param widget 활성화된 위젯.
 * @param cbinfo 입력 단계를 담은 콜백 정보.
 * @return 종료 중인 모달의 활성화 이벤트에는 Ex_Break, 그 외에는 Ex_Continue.
 */
uint32 WgtPopup::onActivate(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtPopup::onActivate", widget, *cbinfo);
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue; // press, move, release and repeat are not a click
    }
    if (!isActive()) {
        return Ex_Break; // already answered, the modal loop is leaving
    }
    if (widget == &btn_ok) {
        accept();
    } else if (widget == &btn_cancel) {
        reject();
    } else {
        // a click on the dim area, swallow it
    }
    return Ex_Continue;
}

/**
 * @brief 메시지 팝업의 키보드 입력을 처리한다.
 *
 * Enter와 Space는 포커스된 응답을 선택한다. Esc는 취소 버튼이 있으면 취소하고, 단일 버튼 메시지는 확인한다.
 * @param message 윈도우 필터에서 전달한 키 메시지.
 * @param shift Shift 키를 누른 상태.
 * @return Ex_Break를 반환해 배경 위젯으로 키가 전달되는 것을 막는다.
 */
uint32 WgtPopup::onKeyDown(ExMsg& message, const bool shift)
{
    LogViewEvent("WgtPopup::onKeyDown", this, message.message, message.wParam, message.lParam);
    if (!isActive()) {
        return Ex_Break;
    }
    if (scrollLimit > 0. && (message.wParam == VK_UP || message.wParam == VK_DOWN ||
                              message.wParam == VK_HOME || message.wParam == VK_END)) {
        if (message.wParam == VK_HOME) scroll = 0.;
        else if (message.wParam == VK_END) scroll = scrollLimit;
        else scroll = std::clamp(scroll + (message.wParam == VK_UP ? -message_size : message_size), 0., scrollLimit);
        (void)damage();
    } else if (message.wParam == VK_LEFT || message.wParam == VK_RIGHT) {
        ExFocusScope(*this).move(message.wParam == VK_LEFT ? -1 : 1);
    } else {
        return ExDialog::onKeyDown(message, shift);
    }
    return Ex_Break;
}

/**
 * @brief 숨겨진 모달 오버레이와 응답 버튼을 초기화한다.
 *
 * 배경을 덮는 위젯에 그림, 배치, 활성화, 제목 드래그 콜백을 연결한다.
 * @param parent 팝업을 소유할 부모 위젯.
 */
bool WgtPopup::init(ExWidget* const parent)
{
    if (initDialog(parent, "WgtPopup") != 0U) return false;

    drawFunc = ExDrawFunc(this, &WgtPopup::onDraw);
    const ExCallback activate(this, &WgtPopup::onActivate);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPopup::onLayout), Ex_CbLayout)) return false;
    if (!tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    if (!drag.init(*this)) return false;

    (void)btn_ok.init(this, "popup_ok", "", static_cast<int32>(CMD_POPUP_OK));
    if (!btn_ok.tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;

    (void)btn_cancel.init(this, "popup_cancel", "",
                          static_cast<int32>(CMD_POPUP_CANCEL));
    if (!btn_cancel.tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    setDefaultButton(&btn_ok);
    return true;
}

/**
 * @brief 메시지를 표시하고 사용자 응답을 기다린다.
 *
 * 현재 언어의 버튼 레이블을 적용하고 대기 중인 포인터 입력을 정리한 뒤 중첩 모달 루프에 진입한다. 닫힌 뒤 사용 가능한 이전 포커스를 복원한다.
 * @param title 팝업에 표시할 제목.
 * @param message 팝업 본문에 표시할 문구.
 * @param with_cancel 취소 버튼을 표시할지 여부.
 * @return 확인을 선택했으면 true, 취소 또는 열기 실패나 중단 시 false.
 */
bool WgtPopup::askModal(const char* const title, const char* const message,
                        const bool with_cancel)
{
    ExWindow* const window = getWindow();
    if ((window == nullptr) || isFlagVisible()) {
        return false;
    }

    this->title = title ? title : "";
    this->message = message ? message : "";
    scroll = 0.;

    btn_ok.setText(res.s.action_ok);
    btn_cancel.setText(res.s.action_cancel);
    btn_cancel.setVisible(with_cancel);
    setCancelButton(with_cancel ? &btn_cancel : &btn_ok);
    drag.reset();
    return exec(gWatchGui, &btn_ok);
}

} // namespace demo2
