// SPDX-License-Identifier: GPL-2.0+

#include "../osal/osal.h"
#include "wgtuserlistpopup.h"
#include <algorithm>
#include <cstdio>
#include "../message.h"
#include "drawing.h"
#include "wgtuseredit.h"

namespace demo2 {

static constexpr int32 margin = 16;
static constexpr int32 gap = 8;
static constexpr int32 footer_height = 36;

/**
 * @brief 사용자 목록 팝업의 반투명 배경과 제목을 그린다.
 *
 * 드래그 패널의 위치에 제목을 맞추고 현재 언어의 문구를 사용한다.
 * @param canvas 그리기 대상 캔버스.
 * @param widget 오버레이의 창 기준 위치를 제공하는 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtUserListPopup::onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const ExRect bounds(widget->calcRect());

    ExRect dialog(drag.rect());
    dialog.move(bounds.x, bounds.y);
    drawModalPane(cr, ExCairo::Rect(bounds), ExCairo::Rect(dialog));
    drawText(cr, res.s.user_profiles_title, ExCairo::Rect(dialog.x + margin, dialog.y + 12, 190, 32),
             20., res.c.fg, ExCairo::Left | ExCairo::VCenter, true);
}

/**
 * @brief 목록 프레임의 포커스 상태를 테두리로 표시한다.
 *
 * 프레임 내부를 투명하게 두고 포커스 여부에 따라 강조색 또는 일반 테두리 색을 사용한다.
 * @param canvas 그리기 대상 캔버스.
 * @param widget 그릴 목록 프레임 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtUserListPopup::onDrawFrame(ExCanvas* canvas, const ExWgtRes* widget,
                                  const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const bool focused = widget->getFlags(Ex_Focused) != 0U;
    drawPane(cr, ExCairo::Rect(widget->calcRect()), 6., res.c.transparent,
             focused ? res.c.accent : res.c.line);
}

/**
 * @brief 선택 역할과 사용자 수를 요약해 표시한다.
 *
 * 선택된 사용자가 있으면 현재 언어의 역할명을 포함하고, 현재 인원과 등록 상한을 오른쪽에 맞춰 표시한다.
 * @param canvas 그리기 대상 캔버스.
 * @param widget 요약을 그릴 영역을 제공하는 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtUserListPopup::onDrawSummary(ExCanvas* canvas, const ExWgtRes* widget,
                                    const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    char text[64];
    const int32 selected = list.getSelect();
    if (selected >= 0) {
        const auto role = draft[static_cast<std::size_t>(selected)].role;
        const char* const role_name = role == UserProfile::Role::Operator ? res.s.role_operator : res.s.role_observer;
        (void)std::snprintf(text, sizeof(text), "%s   %zu / %zu", role_name,
                            draft.size(), max_user_profiles);
    } else {
        (void)std::snprintf(text, sizeof(text), "%zu / %zu", draft.size(), max_user_profiles);
    }
    drawText(cr, text, ExCairo::Rect(widget->calcRect()), 14., res.c.fg_dim,
             ExCairo::Right | ExCairo::VCenter);
}

/**
 * @brief 패널 안에 목록과 요약, 하단 버튼을 배치한다.
 *
 * 드래그 위치와 창 크기에 맞는 패널에 프레임을 놓고, 목록 자체는 프레임 내부 좌표로 배치한다.
 * @param widget 배치 콜백을 호출한 팝업 위젯.
 * @param info 완료 시 Ex_LayoutDone을 기록할 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtUserListPopup::onLayout(ExWidget* /*widget*/, ExCbInfo* info)
{
    const ExRect dialog(drag.layout(area.u.sz, 600, 400, 12));
    const int32 left = dialog.x + margin;
    const int32 width = dialog.w - 2 * margin;
    const int32 list_top = dialog.y + 52;
    const int32 footer_top = dialog.bottom() - margin - footer_height;
    const int32 list_height = footer_top - gap - list_top;
    ExRect rect;
    (void)summary.layout(rect.set(left + width / 2, dialog.y + 12, width / 2, 32));
    (void)list_frame.layout(rect.set(left, list_top, width, list_height));
    (void)list.layout(rect.set(2, 2, width - 4, list_height - 4));

    WgtButton* const buttons[] = { &add_button, &edit_button, &delete_button, &save_button, &cancel_button };
    const int32 button_width = (width - 4 * gap) / 5;
    int32 x = left;
    for (WgtButton* const button : buttons) {
        (void)button->layout(rect.set(x, footer_top, button_width, footer_height));
        x += button_width + gap;
    }
    info->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 편집본의 이름으로 목록의 행을 다시 연결한다.
 *
 * 편집본이 바뀐 뒤 문자열 포인터를 갱신한다. 목록이 비어 있으면 선택에 의존하는 버튼의 상태를 바로 반영한다.
 * @param selected 갱신 후 선택할 항목의 인덱스.
 * @param offset 복원할 스크롤 오프셋.
 */
void WgtUserListPopup::refreshRows(const int32 selected, const int32 offset)
{
    for (std::size_t i = 0; i < draft.size(); ++i) {
        row_names[i] = draft[i].name;
    }
    list.setItems(row_names.data(), static_cast<int32>(draft.size()));
    if (!draft.empty()) {
        list.setOffset(offset);
        list.setSelect(selected);
    } else {
        updateActions();
    }
}

/**
 * @brief 목록과 버튼의 활성 상태를 편집본에 맞춘다.
 *
 * 등록 상한과 선택 여부로 사용할 수 있는 동작을 정하고 요약 영역을 갱신한다. 현재 포커스를 사용할 수 없으면 목록이나 추가 버튼으로 옮긴다.
 */
void WgtUserListPopup::updateActions()
{
    const bool can_add = draft.size() < max_user_profiles;
    const bool has_selection = list.getSelect() >= 0;
    if (add_button.isEnabled() != can_add) {
        add_button.setEnabled(can_add);
    }
    if (edit_button.isEnabled() != has_selection) {
        edit_button.setEnabled(has_selection);
        delete_button.setEnabled(has_selection);
    }
    (void)list_frame.setFlags(Ex_Ghost, has_selection ? Ex_BitFalse : Ex_BitTrue);
    (void)summary.damage();

    ExWindow* const window = getWindow();
    ExWidget* const focused = window->getFocused();
    if (focused == &add_button && !can_add) {
        (void)window->giveFocus(&list_frame);
    } else if (!has_selection && (focused == &list_frame || focused == &edit_button ||
                                  focused == &delete_button)) {
        (void)window->giveFocus(&add_button);
    }
}

/**
 * @brief 목록 선택 변경을 버튼과 포커스에 반영한다.
 *
 * 동작 가능 여부를 갱신한다. 팝업이 표시 중이고 선택이 있으면 목록 프레임에 포커스를 준다.
 * @param widget 선택 알림을 보낸 목록 위젯.
 * @param info 선택 알림의 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtUserListPopup::onSelect(ExWidget* widget, ExCbInfo* info)
{
    LogViewCallback("WgtUserListPopup::onSelect", widget, *info);
    updateActions();
    if (isVisible() && (list.getSelect() >= 0)) {
        (void)getWindow()->giveFocus(&list_frame);
    }
    return Ex_Continue;
}

/**
 * @brief 중첩 편집 모달에서 새 항목 또는 선택한 항목을 편집한다.
 *
 * 등록 상한이나 선택 여부를 검사하고, 편집기가 저장한 값만 목록 편집본에 반영한다. 반영 후 선택과 스크롤 위치를 복원한다.
 * @param append 새 항목을 추가할 때 true, 선택된 항목을 수정할 때 false.
 */
void WgtUserListPopup::editProfile(const bool append)
{
    const int32 selected = list.getSelect();
    const int32 offset = list.getOffset();
    UserProfile profile;
    if (append) {
        if (draft.size() >= max_user_profiles) {
            return;
        }
        profile.name[0] = '\0';
    } else {
        if (selected < 0) {
            return;
        }
        profile = draft[static_cast<std::size_t>(selected)];
    }
    if (!editor->askModal(profile)) {
        return;
    }
    if (append) {
        draft.push_back(profile);
        refreshRows(static_cast<int32>(draft.size() - 1), offset);
    } else {
        draft[static_cast<std::size_t>(selected)] = profile;
        refreshRows(selected, offset);
    }
}

/**
 * @brief 선택한 프로필을 목록 편집본에서 삭제한다.
 *
 * 삭제 전에 목록 오프셋을 보관하고 같은 위치의 선택 인덱스와 함께 목록에 다시 전달한다.
 */
void WgtUserListPopup::deleteProfile()
{
    const int32 selected = list.getSelect();
    if (selected >= 0) {
        const int32 offset = list.getOffset();
        draft.erase(draft.begin() + selected);
        refreshRows(selected, offset);
    }
}

/**
 * @brief 선택된 컨트롤을 목록 편집 동작으로 연결한다.
 *
 * 사용 가능한 컨트롤에서 추가, 편집, 삭제를 수행한다. 저장 및 취소는 서로 다른 결과로 목록의 모달 루프를 해제한다.
 * @param widget 동작을 실행할 위젯. nullptr이면 동작을 생략한다.
 */
void WgtUserListPopup::activate(ExWidget* widget)
{
    if ((widget == nullptr) || (widget->getFlags(Ex_Ghost) != 0U) || ExIsHalt(ctrl.flags)) {
        return;
    }
    if (widget == &add_button) {
        editProfile(true);
    } else if ((widget == &edit_button) || (widget == &list_frame)) {
        editProfile(false);
    } else if (widget == &delete_button) {
        deleteProfile();
    } else if (widget == &save_button) {
        ExModalUnblock(&ctrl, this);
    } else if (widget == &cancel_button) {
        ExModalUnblock(&ctrl, nullptr);
    }
}

/**
 * @brief 입력으로 활성화된 컨트롤에 포커스를 주고 실행한다.
 *
 * 최종 활성화 콜백에서 사용할 수 있는 위젯의 동작을 실행한다.
 * @param widget 활성화된 버튼.
 * @param info 입력 단계를 담은 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtUserListPopup::onActivate(ExWidget* widget, ExCbInfo* info)
{
    LogViewCallback("WgtUserListPopup::onActivate", widget, *info);
    if ((info->type == Ex_CbActivate) && (widget->getFlags(Ex_Ghost) == 0U)) {
        (void)getWindow()->giveFocus(widget);
        activate(widget);
    }
    return Ex_Continue;
}

/**
 * @brief 목록과 하단 버튼을 순환하며 포커스를 이동한다.
 *
 * Ex_Ghost 상태인 컨트롤을 건너뛰고 같은 방향으로 다음 후보를 찾는다.
 * @param direction 순방향은 1, 역방향은 -1.
 */
void WgtUserListPopup::moveFocus(const int32 direction)
{
    ExWindow* const window = getWindow();
    ExWidget* const fields[] = { &list_frame, &add_button, &edit_button,
                                &delete_button, &save_button, &cancel_button };
    constexpr int32 count = sizeof(fields) / sizeof(fields[0]);
    int32 current = 0;
    for (int32 i = 0; i < count; ++i) {
        if (fields[i] == window->getFocused()) {
            current = i;
            break;
        }
    }
    do {
        current = (current + direction + count) % count;
    } while (fields[current]->getFlags(Ex_Ghost) != 0U);
    (void)window->giveFocus(fields[current]);
}

/**
 * @brief 목록 탐색, 포커스 이동, 선택 동작을 키보드로 처리한다.
 *
 * 목록 탐색 키를 먼저 넘긴다. 나머지 키로 현재 컨트롤을 실행하거나 포커스를 옮기고 Esc로 목록 편집을 취소한다.
 * @param key 창 필터에서 전달한 가상 키 코드.
 * @param modifiers Shift+Tab 방향을 판별할 키 수정자 플래그.
 * @return Ex_Break를 반환해 키를 모달 내부에서 소비한다.
 */
uint32 WgtUserListPopup::onKeyDown(const uint32 key, const int64 modifiers)
{
    LogViewEvent("WgtUserListPopup::onKeyDown", this, WM_KEYDOWN, key, modifiers);
    if (ExIsHalt(ctrl.flags)) {
        return Ex_Break;
    }
    if (list.onKeyDown(key) == Ex_Break) {
        if (!draft.empty()) {
            (void)getWindow()->giveFocus(&list_frame);
        }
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
        case VK_LEFT:
            moveFocus(-1);
            break;
        case VK_RIGHT:
            moveFocus(1);
            break;
        default:
            break;
    }
    return Ex_Break;
}

/**
 * @brief 활성 목록 팝업에서 휠 입력을 받는다.
 *
 * 목록 위에서 스크롤 요청을 항목 수 범위로 제한한 뒤 적용한다. 열린 팝업에서는 목록 바깥의 휠도 소비한다.
 * @param message 창 기준 포인터 좌표와 휠 움직임을 담은 메시지.
 * @return 팝업이 표시되고 종료 중이 아니면 true, 그 외에는 false.
 */
bool WgtUserListPopup::onWheel(const ExMsg& message)
{
    LogViewEvent("WgtUserListPopup::onWheel", this, message.message, message.wParam, message.lParam);
    if (!isFlagVisible() || ExIsHalt(ctrl.flags)) {
        return false;
    }
    (void)list.scrollWheel(message);
    return true;
}

/**
 * @brief 숨겨진 사용자 목록 팝업과 자식 위젯을 초기화한다.
 *
 * 포커스를 그리는 목록 프레임, 선택 알림을 보내는 목록, 요약 영역, 하단 버튼과 제목 드래그를 연결한다.
 * @param parent 팝업을 소유할 부모 위젯.
 */
void WgtUserListPopup::init(ExWidget* parent)
{
    (void)ExWidget::init(parent, "WgtUserListPopup", nullptr);
    (void)setFlags(Ex_Selectable);
    (void)setFlags(Ex_Visible, Ex_BitFalse);
    drawFunc = ExDrawFunc(this, &WgtUserListPopup::onDraw);
    addListener(this, &WgtUserListPopup::onLayout, Ex_CbLayout);
    drag.init(*this);

    (void)list_frame.init(this, "user_profiles_list", nullptr);
    (void)list_frame.setFlags(Ex_FocusRender);
    list_frame.drawFunc = ExDrawFunc(this, &WgtUserListPopup::onDrawFrame);
    list.init(&list_frame);
    list.addListener(this, &WgtUserListPopup::onSelect, WgtList::CbSelect);
    (void)summary.init(this, "user_profiles_summary", nullptr);
    summary.drawFunc = ExDrawFunc(this, &WgtUserListPopup::onDrawSummary);

    (void)add_button.init(this, "user_profiles_add", "", 0);
    (void)edit_button.init(this, "user_profiles_edit", "", 0);
    (void)delete_button.init(this, "user_profiles_delete", "", 0);
    (void)save_button.init(this, "user_profiles_save", "", 0);
    (void)cancel_button.init(this, "user_profiles_cancel", "", 0);
    for (WgtButton* const button : { &add_button, &edit_button, &delete_button,
                                    &save_button, &cancel_button }) {
        button->addListener(this, &WgtUserListPopup::onActivate, Ex_CbActivate);
    }
}

/**
 * @brief 사용자 목록의 편집본을 표시하고 저장 여부를 기다린다.
 *
 * 저장할 때만 호출자의 목록과 편집본을 교환한다. 팝업을 닫을 때 목록의 이름 참조를 비운 뒤 편집본을 해제하고 이전 포커스가 유효하면 복원한다.
 * @param[in,out] profiles 초기 사용자 목록이며 저장을 선택하면 편집본으로 갱신된다.
 * @param profile_editor 사용자를 추가하거나 수정할 때 여는 편집 모달.
 * @return 저장을 선택하면 true, 취소했거나 팝업을 열 수 없으면 false.
 */
bool WgtUserListPopup::askModal(UserProfiles& profiles, WgtUserEdit& profile_editor)
{
    ExWindow* const window = getWindow();
    if ((window == nullptr) || isFlagVisible() || (profiles.size() > max_user_profiles)) {
        return false;
    }
    ExWidget* const previous = window->getFocused();
    draft = profiles;
    editor = &profile_editor;
    add_button.setText(res.s.action_add);
    edit_button.setText(res.s.action_edit);
    delete_button.setText(res.s.action_delete);
    save_button.setText(res.s.action_save);
    cancel_button.setText(res.s.action_cancel);
    refreshRows(previous_selection, 0);

    drag.reset(*window);
    toFront();
    setVisible(true);
    ExRect rect(area);
    (void)layout(rect);
    (void)window->giveFocus(draft.empty() ? static_cast<ExWidget*>(&add_button) : &list_frame);
    (void)damage();
    (void)exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST);

    ctrl = ExModalCtrl();
    const bool accepted = (ExModalBlock(&ctrl) == this);
    if (accepted) {
        previous_selection = std::max<int32>(0, list.getSelect());
        profiles.swap(draft);
    }

    drag.reset(*window);
    setVisible(false);
    list.setItems(nullptr, 0);
    draft.clear();
    editor = nullptr;
    const bool restore = ((previous != nullptr) && previous->isVisible() &&
                          (previous->getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) == 0U));
    (void)window->giveFocus(restore ? previous : nullptr);
    return accepted;
}

} // namespace demo2
