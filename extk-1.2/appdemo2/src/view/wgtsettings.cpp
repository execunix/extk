/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "../watch.h"
#include "wgtsettings.h"
#include <exlayout.h>
#include "../message.h"
#include "drawing.h"

namespace demo2 {

static constexpr int32 margin = 16;
static constexpr int32 gap = 8;
static constexpr int32 label_width = 120;
static constexpr int32 theme_y = 55;
static constexpr int32 language_y = 108;
static constexpr int32 option_height = 40;
static constexpr int32 action_height = 38;
static constexpr int32 action_width = 110;

/**
 * @brief 설정 패널과 현재 언어의 제목 및 항목명을 그린다.
 *
 * 드래그 패널의 윈도우 기준 좌표에 맞춰 스킨과 언어 행의 문구를 그리고 변경된 영역에 클립한다.
 * @param canvas 그리기 대상 캔버스.
 * @param widget 설정 오버레이의 그리기 좌표를 제공하는 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtSettings::onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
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
        const ExRect bounds(widget->calcRect());
        ExRect dialog(drag.rect());
        dialog.move(bounds.x, bounds.y);
        drawModalPane(gl, ExglRect(bounds), dialog, damage);

        const int32 x = dialog.x + margin;
        drawText(gl, res.s.settings_title, ExglRect(x, dialog.y + 12, dialog.w - 2 * margin, 32),
                 20., res.c.fg, ExglText::Left | ExglText::VCenter, true);
        drawText(gl, res.s.settings_theme, ExglRect(x, dialog.y + theme_y, label_width, option_height),
                 16., res.c.fg, ExglText::Left | ExglText::VCenter);
        drawText(gl, res.s.settings_language, ExglRect(x, dialog.y + language_y, label_width, option_height),
                 16., res.c.fg, ExglText::Left | ExglText::VCenter);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 스킨과 언어의 선택 버튼을 두 열로 배치한다.
 *
 * 윈도우 안으로 제한한 패널을 기준으로 선택 항목을 배치하고 하단 오른쪽에 저장과 취소 버튼을 놓는다.
 * @param widget 배치 콜백을 호출한 팝업 위젯.
 * @param info 완료 시 Ex_LayoutDone을 기록할 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtSettings::onLayout(ExWidget* /*widget*/, ExCbInfo* info)
{
    const ExRect dialog(drag.layout(area.u.sz, 480, 240, 12));
    const int32 right = dialog.right() - margin;
    const int32 left = dialog.x + margin + label_width;
    ExGridLayout options(2);
    options.setSpacing(gap);
    options.setRowSpacing(language_y - theme_y - option_height);
    for (int32 i = Day; i <= Korean; ++i) {
        options.addWidget(&buttons[i]);
    }
    options.apply({left, dialog.y + theme_y, right - left, language_y - theme_y + option_height});

    ExHBoxLayout actions;
    actions.setSpacing(gap);
    actions.addWidget(&buttons[Save]);
    actions.addWidget(&buttons[Cancel]);
    const int32 width = 2 * action_width + gap;
    actions.apply({right - width, dialog.bottom() - margin - action_height, width, action_height});
    info->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 버튼의 최종 클릭에 포커스와 설정 동작을 연결한다.
 *
 * 모달이 활성 상태일 때 클릭된 버튼에 포커스를 주고 해당 동작을 실행한다.
 * @param widget 활성화된 버튼.
 * @param info 입력 단계를 담은 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtSettings::onActivate(ExWidget* widget, ExCbInfo* info)
{
    LogViewCallback("WgtSettings::onActivate", widget, *info);
    if ((info->type == Ex_CbActivate) && isActive()) {
        (void)getWindow()->giveFocus(widget);
        if (widget == &buttons[Save]) {
            accept();
        } else if (widget == &buttons[Cancel]) {
            reject();
        }
    }
    return Ex_Continue;
}

/**
 * @brief 설정 선택, 포커스 이동과 취소를 키보드로 처리한다.
 *
 * Tab과 방향키로 포커스를 옮긴다. Enter와 Space는 현재 버튼을 실행하고 Esc는 편집을 취소한다.
 * @param message 윈도우 필터에서 전달한 키 메시지.
 * @param shift Shift 키를 누른 상태.
 * @return Ex_Break를 반환해 키를 모달 내부에서 소비한다.
 */
uint32 WgtSettings::onKeyDown(ExMsg& message, const bool shift)
{
    LogViewEvent("WgtSettings::onKeyDown", this, message.message, message.wParam, message.lParam);
    if (!isActive()) {
        return Ex_Break;
    }
    ExFocusScope scope(*this);
    switch (message.wParam) {
        case VK_LEFT:  scope.move(-1); break;
        case VK_RIGHT: scope.move(1); break;
        case VK_UP:    scope.move(-2); break;
        case VK_DOWN:  scope.move(2); break;
        default: return ExDialog::onKeyDown(message, shift);
    }
    return Ex_Break;
}

/**
 * @brief 숨겨진 설정 팝업과 이름이 지정된 버튼을 초기화한다.
 *
 * 오버레이에 그리기와 배치 콜백, 제목 드래그를 등록하고 각 버튼을 설정 동작에 연결한다.
 * @param parent 팝업을 소유할 부모 위젯.
 */
bool WgtSettings::init(ExWidget* parent)
{
    if (initDialog(parent, "WgtSettings") != 0U) return false;
    drawFunc = ExDrawFunc(this, &WgtSettings::onDraw);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtSettings::onLayout), Ex_CbLayout)) return false;
    if (!drag.init(*this)) return false;

    constexpr const char* names[] = { "settings_day", "settings_night", "settings_english",
                                     "settings_korean", "settings_save", "settings_cancel" };
    const ExCallback activate(this, &WgtSettings::onActivate);
    for (int32 i = 0; i < Count; ++i) {
        (void)buttons[i].init(this, names[i], "", i);
        if (!buttons[i].tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    }
    themes.addButton(&buttons[Day], Day);
    themes.addButton(&buttons[Night], Night);
    languages.addButton(&buttons[English], English);
    languages.addButton(&buttons[Korean], Korean);
    return true;
}

/**
 * @brief 스킨과 표시 언어의 편집본을 모달에서 수정한다.
 *
 * 현재 설정을 복사하고 현재 언어의 버튼을 표시한다. 저장 응답에서만 편집본을 호출자 값에 대입하고 닫힐 때 이전 포커스와 드래그를 정리한다.
 * @param[in,out] settings 초기 설정이며 저장을 선택했을 때 편집본으로 갱신된다.
 * @return 저장을 선택하면 true, 취소했거나 팝업을 열 수 없으면 false.
 */
bool WgtSettings::askModal(UiSettings& settings)
{
    ExWindow* const window = getWindow();
    if ((window == nullptr) || isFlagVisible()) {
        return false;
    }

    buttons[Day].setText(res.s.theme_day);
    buttons[Night].setText(res.s.theme_night);
    buttons[English].setText(res.s.language_english);
    buttons[Korean].setText(res.s.language_korean);
    buttons[Save].setText(res.s.action_save);
    buttons[Cancel].setText(res.s.action_cancel);
    themes.setCheckedId(settings.theme == UiTheme::Day ? Day : Night);
    languages.setCheckedId(settings.language == UiLanguage::English ? English : Korean);

    drag.reset();
    const bool accepted = exec(gWatchGui, &buttons[themes.checkedId()]);
    if (accepted) {
        settings.theme = themes.checkedId() == Day ? UiTheme::Day : UiTheme::Night;
        settings.language = languages.checkedId() == English ? UiLanguage::English : UiLanguage::Korean;
    }
    return accepted;
}

} // namespace demo2
