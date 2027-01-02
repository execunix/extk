/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "../watch.h"
#include "wgtlistpopup.h"
#include "drawing.h"
#include "../message.h"

namespace demo2 {

// The dialog is this big when the window has the room for it.
static constexpr int32 dialog_w = 520;
static constexpr int32 dialog_h = 404;
static constexpr int32 margin = 16;
static constexpr int32 title_h = 32;
static constexpr int32 hint_h = 24;
static constexpr int32 btn_w = 110;
static constexpr int32 btn_h = 40;
static constexpr int32 gap = 12;

/**
 * @brief 리스트 팝업의 배경, 제목과 선택 안내를 그린다.
 *
 * 드래그 패널의 위치에 제목과 선택 안내를 맞추고 갱신 영역에 해당하는 부분을 그린다.
 * @param canvas 그리기 대상 캔버스.
 * @param wgtres 윈도우를 덮는 팝업 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtListPopup::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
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
        rc.x += static_cast<float64>(margin);
        rc.w -= static_cast<float64>(margin * 2);
        rc.y += 10.;
        rc.h = static_cast<float64>(title_h);
        drawText(gl, &title[0], rc, 19., res.c.fg, ExglText::Left | ExglText::VCenter, true);

        // The hint line sits between the list and the buttons and reports what
        // the list has selected; the list notifies it with WgtList::CbSelect.
        rc.y = ((box.y + box.h) - static_cast<float64>(margin + btn_h + gap + hint_h));
        rc.h = static_cast<float64>(hint_h);
        drawText(gl, &hint[0], rc, 14., res.c.fg_dim, ExglText::Left | ExglText::VCenter);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 패널 안에 목록, 안내 영역, 응답 버튼을 배치한다.
 *
 * 현재 윈도우 크기와 드래그 위치에 맞춰 패널을 계산하고 제목과 버튼 사이에 목록을 배치한다.
 * @param widget 배치 콜백을 호출한 위젯.
 * @param cbinfo 완료 시 Ex_LayoutDone을 기록할 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtListPopup::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        const ExRect dlg(drag.layout(area.u.sz, dialog_w, dialog_h, margin));
        ExRect rc;

        const int32 list_y = (dlg.y + 10) + (title_h + gap);
        const int32 list_b = ((dlg.y + dlg.h) - (margin + btn_h + gap + hint_h)) - gap;
        (void)list.layout(rc.set(dlg.x + margin, list_y,
                                 dlg.w - (margin * 2), list_b - list_y));

        const int32 by = (dlg.y + dlg.h) - (btn_h + margin);
        (void)btn_ok.layout(rc.set((dlg.x + dlg.w) - (((btn_w * 2) + margin) + gap),
                                   by, btn_w, btn_h));
        (void)btn_cancel.layout(rc.set((dlg.x + dlg.w) - (btn_w + margin),
                                       by, btn_w, btn_h));
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 확인 또는 취소 버튼으로 선택 결과를 확정한다.
 *
 * 최종 클릭 단계에서 응답 버튼을 판별하고 대응하는 결과로 모달 루프를 해제한다.
 * @param widget 활성화된 위젯.
 * @param cbinfo 입력 단계를 담은 콜백 정보.
 * @return 종료 중인 모달의 활성화 이벤트에는 Ex_Break, 그 외에는 Ex_Continue.
 */
uint32 WgtListPopup::onActivate(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtListPopup::onActivate", widget, *cbinfo);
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
 * @brief 목록 선택 알림에 맞춰 안내 줄을 갱신한다.
 *
 * 현재 목록에서 선택된 항목을 다시 읽어 안내 문구와 갱신 범위를 계산한다.
 * @param widget 선택 알림을 보낸 목록 위젯.
 * @param cbinfo 선택 알림의 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtListPopup::onSelect(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtListPopup::onSelect", widget, *cbinfo);
    updateHint();
    return Ex_Continue;
}

/**
 * @brief 선택 위치와 항목을 안내 문구에 반영한다.
 *
 * 선택 항목이 있으면 번호, 전체 개수, 항목명을 표시한다. 선택 여부에 맞춰 문구를 만든 뒤 윈도우 좌표의 안내 줄만 갱신 요청한다.
 */
void WgtListPopup::updateHint()
{
    const int32 index = list.getSelect();
    const char* const text = list.getItemText(index);

    if (text != nullptr) {
        (void)snprintf(&hint[0], sizeof(hint), "%d / %d  %s",
                       index + 1, list.getCount(), text);
    } else {
        (void)snprintf(&hint[0], sizeof(hint), res.s.list_no_selection_fmt,
                       list.getCount());
    }
    // Only the hint line changed, so repair that strip and not the dialog.
    // damage(box) takes window coordinates, which is what calcRect() gives.
    const ExRect self(calcRect());
    ExRect dlg(drag.rect());
    dlg.move(self.x, self.y);
    const int32 hy = ((dlg.y + dlg.h) - (margin + btn_h + gap + hint_h));
    (void)damage(ExBox(dlg.x + margin, hy,
                       (dlg.x + dlg.w) - margin, hy + hint_h));
}

/**
 * @brief 목록 탐색과 팝업 응답을 키보드로 처리한다.
 *
 * 목록에 탐색 키를 먼저 전달한다. 남은 키는 포커스 이동이나 응답 선택에 사용한다.
 * @param message 윈도우 필터에서 전달한 키 메시지.
 * @param shift Shift 키를 누른 상태.
 * @return Ex_Break를 반환해 키를 모달 내부에서 소비한다.
 */
uint32 WgtListPopup::onKeyDown(ExMsg& message, const bool shift)
{
    LogViewEvent("WgtListPopup::onKeyDown", this, message.message, message.wParam, message.lParam);
    const uint32 key = message.wParam;
    if (!isActive() || list.onKeyDown(key) == Ex_Break) {
        return Ex_Break;
    }
    if (key == VK_LEFT || key == VK_RIGHT || key == VK_TAB) {
        const bool reverse = key == VK_LEFT || (key == VK_TAB && shift);
        ExFocusScope(*this).move(reverse ? -1 : 1, { &btn_ok, &btn_cancel });
        return Ex_Break;
    }
    return ExDialog::onKeyDown(message, shift);
}

/**
 * @brief 목록 위의 휠 입력을 행 단위로 적용한다.
 *
 * 메시지 좌표가 리스트의 윈도우 좌표 영역에 들어오면 lParam의 부호 있는 행 수로 스크롤한다.
 * @param message 포인터 좌표와 스크롤할 행 수를 담은 메시지.
 * @return 목록 영역에서 휠을 처리했으면 true, 다른 위치에서는 false.
 */
bool WgtListPopup::onWheel(const ExMsg& message)
{
    LogViewEvent("WgtListPopup::onWheel", this, message.message, message.wParam, message.lParam);
    return list.onWheel(message);
}

/**
 * @brief 리스트 팝업을 구성하고 콜백을 연결한다.
 *
 * 숨겨진 오버레이에 목록과 응답 버튼을 만들고 선택 알림, 활성화, 제목 드래그를 등록한다.
 * @param parent 팝업을 소유할 부모 위젯.
 */
bool WgtListPopup::init(ExWidget* const parent)
{
    if (initDialog(parent, "WgtListPopup") != 0U) return false;

    drawFunc = ExDrawFunc(this, &WgtListPopup::onDraw);
    const ExCallback activate(this, &WgtListPopup::onActivate);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtListPopup::onLayout), Ex_CbLayout)) return false;
    if (!tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    if (!drag.init(*this)) return false;

    if (!list.init(this)) return false;
    if (!list.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtListPopup::onSelect), WgtList::CbSelect)) return false;

    (void)btn_ok.init(this, "list_ok", "", static_cast<int32>(CMD_POPUP_OK));
    if (!btn_ok.tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;

    (void)btn_cancel.init(this, "list_cancel", "",
                          static_cast<int32>(CMD_POPUP_CANCEL));
    if (!btn_cancel.tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    setDefaultButton(&btn_ok);
    setCancelButton(&btn_cancel);
    return true;
}

/**
 * @brief 항목 선택을 기다린 뒤 확정한 인덱스를 반환한다.
 *
 * 항목 문자열을 참조한 상태로 중첩 모달 루프를 실행한다. 닫힌 뒤 패널과 드래그 상태를 정리하고 사용할 수 있는 이전 포커스를 복원한다.
 * @param title 팝업에 표시할 제목.
 * @param items 호출이 반환될 때까지 살아 있어야 하는 항목 문자열 포인터 배열.
 * @param count items에 들어 있는 항목 수.
 * @return 확인한 항목의 0부터 시작하는 인덱스 또는 결과가 없을 때 -1.
 */
int32 WgtListPopup::askModal(const char* const title, const char* const* const items,
                             const int32 count)
{
    ExWindow* const window = getWindow();
    if ((window == nullptr) || isFlagVisible()) {
        return -1;
    }

    (void)exstrncpy(&this->title[0], title, sizeof(this->title) - 1UL);
    this->title[sizeof(this->title) - 1UL] = '\0';

    btn_ok.setText(res.s.action_ok);
    btn_cancel.setText(res.s.action_cancel);
    list.setItems(items, count);
    updateHint();

    drag.reset();
    return exec(gWatchGui, &btn_ok) ? list.getSelect() : -1;
}

} // namespace demo2
