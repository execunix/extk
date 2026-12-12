// SPDX-License-Identifier: GPL-2.0+

#include "../osal/osal.h"
#include "wgtsettings.h"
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
 * 드래그 패널의 창 기준 좌표에 맞춰 스킨과 언어 행의 문구를 그리고 변경된 영역에 클립한다.
 * @param canvas 그리기 대상 캔버스.
 * @param widget 설정 오버레이의 그리기 좌표를 제공하는 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtSettings::onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const ExRect bounds(widget->calcRect());
    ExRect dialog(drag.rect());
    dialog.move(bounds.x, bounds.y);
    drawModalPane(cr, ExCairo::Rect(bounds), ExCairo::Rect(dialog));

    const int32 x = dialog.x + margin;
    drawText(cr, res.s.settings_title, ExCairo::Rect(x, dialog.y + 12, dialog.w - 2 * margin, 32),
             20., res.c.fg, ExCairo::Left | ExCairo::VCenter, true);
    drawText(cr, res.s.settings_theme, ExCairo::Rect(x, dialog.y + theme_y, label_width, option_height),
             16., res.c.fg, ExCairo::Left | ExCairo::VCenter);
    drawText(cr, res.s.settings_language, ExCairo::Rect(x, dialog.y + language_y, label_width, option_height),
             16., res.c.fg, ExCairo::Left | ExCairo::VCenter);
}

/**
 * @brief 스킨과 언어의 선택 버튼을 두 열로 배치한다.
 *
 * 창 안으로 제한한 패널을 기준으로 선택 항목을 배치하고 하단 오른쪽에 저장과 취소 버튼을 놓는다.
 * @param widget 배치 콜백을 호출한 팝업 위젯.
 * @param info 완료 시 Ex_LayoutDone을 기록할 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtSettings::onLayout(ExWidget* /*widget*/, ExCbInfo* info)
{
    const ExRect dialog(drag.layout(area.u.sz, 480, 240, 12));
    const int32 right = dialog.right() - margin;
    const int32 left = dialog.x + margin + label_width;
    const int32 width = (right - left - gap) / 2;
    const int32 column_two = left + width + gap;
    const int32 footer_y = dialog.bottom() - margin - action_height;

    ExRect rect;
    (void)buttons[Day].layout(rect.set(left, dialog.y + theme_y, width, option_height));
    (void)buttons[Night].layout(rect.set(column_two, dialog.y + theme_y, width, option_height));
    (void)buttons[English].layout(rect.set(left, dialog.y + language_y, width, option_height));
    (void)buttons[Korean].layout(rect.set(column_two, dialog.y + language_y, width, option_height));
    (void)buttons[Save].layout(rect.set(right - 2 * action_width - gap, footer_y, action_width, action_height));
    (void)buttons[Cancel].layout(rect.set(right - action_width, footer_y, action_width, action_height));
    info->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 편집본의 스킨과 언어 선택을 버튼 상태에 반영한다.
 *
 * 두 항목에서 각각 하나의 버튼에 Ex_Set을 설정하고 선택 버튼들의 다시 그리기를 요청한다.
 */
void WgtSettings::updateSelected()
{
    const bool selected[] = { draft.theme == UiTheme::Day, draft.theme == UiTheme::Night,
                              draft.language == UiLanguage::English, draft.language == UiLanguage::Korean };
    for (int32 i = Day; i <= Korean; ++i) {
        (void)buttons[i].setFlags(Ex_Set, selected[i] ? Ex_BitTrue : Ex_BitFalse);
        (void)buttons[i].damage();
    }
}

/**
 * @brief 설정 선택 또는 모달 응답을 실행한다.
 *
 * 스킨과 언어 버튼은 편집본만 갱신한다. 저장 및 취소 버튼은 다른 결과 값으로 모달 루프를 해제한다.
 * @param widget 선택하거나 실행할 버튼 위젯.
 */
void WgtSettings::activate(ExWidget* widget)
{
    if (widget == &buttons[Day]) {
        draft.theme = UiTheme::Day;
    } else if (widget == &buttons[Night]) {
        draft.theme = UiTheme::Night;
    } else if (widget == &buttons[English]) {
        draft.language = UiLanguage::English;
    } else if (widget == &buttons[Korean]) {
        draft.language = UiLanguage::Korean;
    } else if (widget == &buttons[Save]) {
        ExModalUnblock(&ctrl, this);
        return;
    } else if (widget == &buttons[Cancel]) {
        ExModalUnblock(&ctrl, nullptr);
        return;
    } else {
        return;
    }
    updateSelected();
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
    if ((info->type == Ex_CbActivate) && !ExIsHalt(ctrl.flags)) {
        (void)getWindow()->giveFocus(widget);
        activate(widget);
    }
    return Ex_Continue;
}

/**
 * @brief 설정 버튼 배열을 따라 포커스를 순환한다.
 *
 * 현재 포커스를 찾으면 지정한 칸 수만큼 이동하고, 찾을 수 없으면 Day 버튼에 포커스를 준다.
 * @param direction 이동할 버튼 수. 음수는 역방향이다.
 */
void WgtSettings::moveFocus(const int32 direction)
{
    ExWindow* const window = getWindow();
    for (int32 i = 0; i < Count; ++i) {
        if (window->getFocused() == &buttons[i]) {
            (void)window->giveFocus(&buttons[(i + direction + Count) % Count]);
            return;
        }
    }
    (void)window->giveFocus(&buttons[Day]);
}

/**
 * @brief 설정 선택, 포커스 이동과 취소를 키보드로 처리한다.
 *
 * Tab과 방향키로 포커스를 옮긴다. Enter와 Space는 현재 버튼을 실행하고 Esc는 편집을 취소한다.
 * @param key 창 필터에서 전달한 가상 키 코드.
 * @param modifiers Shift+Tab의 이동 방향을 판별할 키 수정자 플래그.
 * @return Ex_Break를 반환해 키를 모달 내부에서 소비한다.
 */
uint32 WgtSettings::onKeyDown(const uint32 key, const int64 modifiers)
{
    LogViewEvent("WgtSettings::onKeyDown", this, WM_KEYDOWN, key, modifiers);
    if (ExIsHalt(ctrl.flags)) {
        return Ex_Break;
    }
    switch (key) {
        case VK_ESCAPE:
            ExModalUnblock(&ctrl, nullptr);
            break;
        case VK_RETURN:
        case VK_SPACE:
            activate(getWindow()->getFocused());
            break;
        case VK_TAB:
            moveFocus((modifiers & KEY_MOD_SHIFT) != 0LL ? -1 : 1);
            break;
        case VK_LEFT:  moveFocus(-1); break;
        case VK_RIGHT: moveFocus(1); break;
        case VK_UP:    moveFocus(-2); break;
        case VK_DOWN:  moveFocus(2); break;
        default:
            break;
    }
    return Ex_Break;
}

/**
 * @brief 숨겨진 설정 팝업과 이름이 지정된 버튼을 초기화한다.
 *
 * 오버레이에 그리기와 배치 콜백, 제목 드래그를 등록하고 각 버튼을 설정 동작에 연결한다.
 * @param parent 팝업을 소유할 부모 위젯.
 */
void WgtSettings::init(ExWidget* parent)
{
    (void)ExWidget::init(parent, "WgtSettings", nullptr);
    (void)setFlags(Ex_Selectable);
    (void)setFlags(Ex_Visible, Ex_BitFalse);
    drawFunc = ExDrawFunc(this, &WgtSettings::onDraw);
    addListener(this, &WgtSettings::onLayout, Ex_CbLayout);
    drag.init(*this);

    constexpr const char* names[] = { "settings_day", "settings_night", "settings_english",
                                     "settings_korean", "settings_save", "settings_cancel" };
    for (int32 i = 0; i < Count; ++i) {
        (void)buttons[i].init(this, names[i], "", i);
        buttons[i].addListener(this, &WgtSettings::onActivate, Ex_CbActivate);
    }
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
    ExWidget* const previous = window->getFocused();

    draft = settings;
    buttons[Day].setText(res.s.theme_day);
    buttons[Night].setText(res.s.theme_night);
    buttons[English].setText(res.s.language_english);
    buttons[Korean].setText(res.s.language_korean);
    buttons[Save].setText(res.s.action_save);
    buttons[Cancel].setText(res.s.action_cancel);
    updateSelected();

    drag.reset(*window);
    toFront();
    setVisible(true);
    ExRect rect(area);
    (void)layout(rect);
    (void)window->giveFocus(&buttons[draft.theme == UiTheme::Day ? Day : Night]);
    (void)damage();
    (void)exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST);

    ctrl = ExModalCtrl();
    const bool accepted = (ExModalBlock(&ctrl) == this);
    if (accepted) {
        settings = draft;
    }
    drag.reset(*window);
    setVisible(false);
    const bool restore = ((previous != nullptr) && previous->isVisible() &&
                          (previous->getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) == 0U));
    (void)window->giveFocus(restore ? previous : nullptr);
    return accepted;
}

} // namespace demo2
