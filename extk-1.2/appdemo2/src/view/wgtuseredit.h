/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wgtuseredit_h__
#define __wgtuseredit_h__

#include <string>
#include "../env.h"
#include <exhangulinput.h>
#include <extextinput.h>
#include <exdialog.h>
#include "popupdrag.h"
#include "wgtbutton.h"

namespace demo2 {

/** @brief 사용자 이름과 역할을 수정하는 모달 편집기다. */
class WgtUserEdit : public ExDialog {
private:
    enum class InputMode { English, Dubeolsik, Cheonjiin };

    struct NameField final : ExWidget, ExTextInputTarget {
        explicit NameField(WgtUserEdit& edit) noexcept : editor(edit) {}
        bool textInput(const ExTextInput& input) override;
        ExRect textCursorRect() const override;
        WgtUserEdit& editor;
        std::unique_ptr<AppTextCache> line;
        std::string preview;
        size_t preview_cursor = 0;
    };
    struct NameLayout;
    NameField         name_field{*this};
    WgtButton         role_button;
    WgtButton         save_button;
    WgtButton         cancel_button;
    WgtButton         shift_button;
    WgtButton         space_button;
    WgtButton         backspace_button;
    WgtButton         mode_buttons[3];
    WgtButton         keys[36];
    PopupDrag         drag;
    std::string       draft_name;
    ExHangulInput     hangul;
    bool              local_input = false;
    UserProfile::Role draft_role = UserProfile::Role::Operator;
    std::size_t       cursor = 0;
    InputMode         mode = InputMode::English;
    bool              shifted = false;
    int               last_cheonjiin_key = -1;
    uint64            last_cheonjiin_tick = 0;

    void onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    void onDrawName(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* info);
    uint32 onActivate(ExWidget* widget, ExCbInfo* info);

    int32 layoutKeys(const ExRect& dialog);
    void moveFocus(bool reverse);
    void focusNameAt(int32 x);
    void updateName();
    bool commitComposition();
    bool applyComposition(ExHangulInput& next, const std::u32string& committed);
    void inputCharacter(char32_t ch);
    void inputCheonjiin(char32_t digit);
    void insertChar(char32_t ch);
    void backspace();
    void toggleRole();
    void updateRoleLabel();
    void setMode(InputMode inputMode);
    bool setModeFromButton(const ExWidget* button);
    void setShift(bool upper);
    void save();

public:
    [[nodiscard]] bool init(ExWidget* parent);
    bool askModal(UserProfile& profile);
    uint32 onKeyDown(ExMsg& message, bool shift) override;
    uint32 onChar(uint32 ch) override;
};

} // namespace demo2

#endif//__wgtuseredit_h__
