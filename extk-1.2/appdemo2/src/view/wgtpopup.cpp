//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include "../osal/osal.h"
#include "wgtpopup.h"
#include "drawing.h"
#include "../message.h"

namespace demo2 {

// The two answers, returned through ExModalCtrl::result. A null result means
// that the modal loop ended without an answer, the halt flag for example.
static void* const popup_result_ok = reinterpret_cast<void*>(1);
static void* const popup_result_cancel = reinterpret_cast<void*>(2);

static constexpr int32 dialog_w = 380;
static constexpr int32 dialog_h = 190;

/**
 * @brief 모달 패널의 배경과 제목, 안내 문구를 그린다.
 *
 * 드래그가 정한 패널 좌표를 창 기준으로 옮기고 갱신 영역 안에서 합성한다.
 * @param canvas 그리기 대상 캔버스.
 * @param wgtres 오버레이의 위치와 크기를 제공하는 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtPopup::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const ExCairo::Rect all(wgtres->calcRect());

    ExRect dlg(drag.rect());
    dlg.move(static_cast<int32>(all.x), static_cast<int32>(all.y));
    const ExCairo::Rect box(dlg);

    drawModalPane(cr, all, box);

    ExCairo::Rect rc(box);
    rc.x += 16.;
    rc.w -= 32.;
    rc.y += 12.;
    rc.h = 30.;
    drawText(cr, &title[0], rc, 19., res.c.fg, ExCairo::Left | ExCairo::VCenter, true);

    rc.y += 44.;
    rc.h = 44.;
    drawText(cr, &message[0], rc, 15., res.c.fg_dim, ExCairo::Left | ExCairo::Top);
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
        const ExRect dlg(drag.layout(area.u.sz, dialog_w, dialog_h));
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
    if (ExIsHalt(ctrl.flags)) {
        return Ex_Break; // already answered, the modal loop is leaving
    }
    if (widget == &btn_ok) {
        ExModalUnblock(&ctrl, popup_result_ok);
    } else if (widget == &btn_cancel) {
        ExModalUnblock(&ctrl, popup_result_cancel);
    } else {
        // a click on the dim area, swallow it
    }
    return Ex_Continue;
}

/**
 * @brief 메시지 팝업의 키보드 입력을 처리한다.
 *
 * Enter와 Space는 포커스된 응답을 선택한다. Esc는 취소 버튼이 있으면 취소하고, 단일 버튼 메시지는 확인한다.
 * @param vkey 창 필터에서 전달한 가상 키 코드.
 * @return Ex_Break를 반환해 배경 위젯으로 키가 전달되는 것을 막는다.
 */
uint32 WgtPopup::onKeyDown(const uint32 vkey)
{
    LogViewEvent("WgtPopup::onKeyDown", this, WM_KEYDOWN, vkey);
    uint32 ret = Ex_Continue;

    if (ExIsHalt(ctrl.flags)) {
        return Ex_Break; // already answered, the modal loop is leaving
    }
    switch (vkey) {
        case VK_RETURN:
        case VK_SPACE: {
            ExWindow* const window = getWindow();
            const bool cancel = (btn_cancel.isFlagVisible() && (window != nullptr) &&
                                 (window->getFocused() == &btn_cancel));
            ExModalUnblock(&ctrl, cancel ? popup_result_cancel : popup_result_ok);
            ret = Ex_Break;
            break;
        }
        case VK_ESCAPE:
            ExModalUnblock(&ctrl, (btn_cancel.isFlagVisible() ?
                                   popup_result_cancel : popup_result_ok));
            ret = Ex_Break;
            break;
        case VK_LEFT:
        case VK_RIGHT:
        case VK_TAB: {
            ExWindow* const window = getWindow();
            if ((window != nullptr) && btn_cancel.isFlagVisible()) {
                ExWidget* const focused = window->getFocused();
                (void)window->giveFocus((focused == &btn_ok) ?
                                        static_cast<ExWidget*>(&btn_cancel) :
                                        static_cast<ExWidget*>(&btn_ok));
            }
            ret = Ex_Break;
            break;
        }
        default:
            ret = Ex_Break; // the dialog is modal, drop every other key
            break;
    }
    return ret;
}

/**
 * @brief 숨겨진 모달 오버레이와 응답 버튼을 초기화한다.
 *
 * 배경을 덮는 위젯에 그림, 배치, 활성화, 제목 드래그 콜백을 연결한다.
 * @param parent 팝업을 소유할 부모 위젯.
 */
void WgtPopup::init(ExWidget* const parent)
{
    (void)ExWidget::init(parent, "WgtPopup", nullptr);

    // The overlay covers the client area and consumes clicks outside the pane.
    (void)setFlags(Ex_Selectable);
    (void)setFlags(Ex_Visible, Ex_BitFalse);

    drawFunc = ExDrawFunc(this, &WgtPopup::onDraw);
    addListener(this, &WgtPopup::onLayout, Ex_CbLayout);
    addListener(this, &WgtPopup::onActivate, Ex_CbActivate);
    drag.init(*this);

    (void)btn_ok.init(this, "popup_ok", "", static_cast<int32>(CMD_POPUP_OK));
    btn_ok.addListener(this, &WgtPopup::onActivate, Ex_CbActivate);

    (void)btn_cancel.init(this, "popup_cancel", "",
                          static_cast<int32>(CMD_POPUP_CANCEL));
    btn_cancel.addListener(this, &WgtPopup::onActivate, Ex_CbActivate);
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
    ExWidget* const previous = window->getFocused();

    (void)exstrncpy(&this->title[0], title, sizeof(this->title) - 1UL);
    this->title[sizeof(this->title) - 1UL] = '\0';
    (void)exstrncpy(&this->message[0], message, sizeof(this->message) - 1UL);
    this->message[sizeof(this->message) - 1UL] = '\0';

    btn_ok.setText(res.s.action_ok);
    btn_cancel.setText(res.s.action_cancel);
    btn_cancel.setVisible(with_cancel);
    drag.reset(*window);
    toFront();
    setVisible(true);

    ExRect ar(area);
    (void)layout(ar); // place the buttons for the current answer set
    (void)window->giveFocus(&btn_ok);
    (void)damage();

    // Drop the pointer messages that are already queued, they belong to the
    // click that opened the dialog and would hit the new buttons.
    (void)exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST);

    ctrl.flags = Ex_Continue;
    ctrl.result = nullptr;
    void* const result = ExModalBlock(&ctrl);
    dprint("%s: result=%p\n", _func_, result);

    drag.reset(*window);
    setVisible(false);
    const bool restore = ((previous != nullptr) && previous->isVisible() &&
                          (previous->getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) == 0U));
    (void)window->giveFocus(restore ? previous : nullptr);
    return (result == popup_result_ok);
}

} // namespace demo2
