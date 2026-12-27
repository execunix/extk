/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtuserlistpopup_h__
#define __wgtuserlistpopup_h__

#include "../env.h"
#include <etdialog.h>
#include "popupdrag.h"
#include "wgtlist.h"

namespace demo2 {

class WgtUserEdit;

/** @brief 사용자 목록의 편집본을 관리하는 모달 팝업이다. */
class WgtUserListPopup : public EtDialog {
private:
    // Keep the callback receiver single-inheritance on MSVC. The list borrows
    // this model, so construct the draft and its model before the view.
    struct DraftModel final : EtListModel {
        explicit DraftModel(const UserProfiles& rows) noexcept : rows(rows) {}
        int32 rowCount() const noexcept override { return static_cast<int32>(rows.size()); }
        const char* text(int32 row) const noexcept override {
            return row >= 0 && row < rowCount() ? rows[row].name : nullptr;
        }
        const UserProfiles& rows;
    };
    UserProfiles draft;
    DraftModel model{draft};
    ExWidget list_frame;
    ExWidget summary;
    WgtList list;
    WgtButton add_button;
    WgtButton edit_button;
    WgtButton delete_button;
    WgtButton save_button;
    WgtButton cancel_button;
    PopupDrag drag;
    WgtUserEdit* editor = nullptr;
    int32 previous_selection = 0;

    void onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    void onDrawFrame(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    void onDrawSummary(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* info);
    uint32 onActivate(ExWidget* widget, ExCbInfo* info);
    uint32 onSelect(ExWidget* widget, ExCbInfo* info);

    void refreshRows(int32 selected, int32 offset);
    void updateActions();
    void moveFocus(int32 direction);
    void activate(ExWidget* widget);
    void editProfile(bool append);
    void deleteProfile();

public:
    [[nodiscard]] bool init(ExWidget* parent);
    bool askModal(UserProfiles& profiles, WgtUserEdit& profile_editor);
    uint32 onKeyDown(ExMsg& message, bool shift) override;
    bool containsList(const ExPoint& point) const noexcept { return list.calcRect().contain(point); }
    bool onWheel(const ExMsg& message) override;
};

} // namespace demo2

#endif//__wgtuserlistpopup_h__
