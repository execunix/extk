// SPDX-License-Identifier: GPL-2.0+

#ifndef _wgtuserlistpopup_h_
#define _wgtuserlistpopup_h_

#include <array>
#include "../env.h"
#include "popupdrag.h"
#include "wgtlist.h"

namespace demo2 {

class WgtUserEdit;

/** @brief 사용자 목록의 편집본을 관리하는 모달 팝업이다. */
class WgtUserListPopup : public ExWidget {
private:
    ExWidget list_frame;
    ExWidget summary;
    WgtList list;
    WgtButton add_button;
    WgtButton edit_button;
    WgtButton delete_button;
    WgtButton save_button;
    WgtButton cancel_button;
    ExModalCtrl ctrl;
    PopupDrag drag;
    UserProfiles draft;
    std::array<const char*, max_user_profiles> row_names{};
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
    void init(ExWidget* parent);
    bool askModal(UserProfiles& profiles, WgtUserEdit& profile_editor);
    uint32 onKeyDown(uint32 key, int64 modifiers);
    bool onWheel(const ExMsg& message);
};

} // namespace demo2

#endif // _wgtuserlistpopup_h_
