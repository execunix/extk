//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier: GPL-2.0+
//

#ifndef _wgtuseredit_h_
#define _wgtuseredit_h_

#include <string>
#include "../env.h"
#include "hangulinput.h"
#include "popupdrag.h"
#include "wgtbutton.h"

namespace demo2 {

/** @brief 사용자 이름과 역할을 수정하는 모달 편집기다. */
class WgtUserEdit : public ExWidget {
private:
    enum class InputMode { English, Dubeolsik, Cheonjiin };

    ExWidget          name_field;
    WgtButton         role_button;
    WgtButton         save_button;
    WgtButton         cancel_button;
    WgtButton         shift_button;
    WgtButton         space_button;
    WgtButton         backspace_button;
    WgtButton         mode_buttons[3];
    WgtButton         keys[36];
    ExModalCtrl       ctrl;
    PopupDrag         drag;
    std::u32string    draft_name;
    HangulInput       hangul;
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

    void moveFocus(bool reverse);
    void focusNameAt(int32 x);
    void updateName();
    bool commitComposition();
    bool applyComposition(HangulInput& next, const std::u32string& committed);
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
    void init(ExWidget* parent);
    bool askModal(UserProfile& profile);
    uint32 onKeyDown(uint32 key, int64 modifiers);
    uint32 onChar(uint32 ch);
};

} // namespace demo2

#endif // _wgtuseredit_h_
