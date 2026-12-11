// SPDX-License-Identifier: GPL-2.0+

#ifndef _wgtsettings_h_
#define _wgtsettings_h_

#include "../env.h"
#include "popupdrag.h"
#include "wgtbutton.h"

namespace demo2 {

/** @brief 스킨과 표시 언어를 선택하는 설정 모달이다. */
class WgtSettings : public ExWidget {
private:
    enum Button { Day, Night, English, Korean, Save, Cancel, Count };

    WgtButton buttons[Count];
    ExModalCtrl ctrl;
    UiSettings draft;
    PopupDrag drag;

    void onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* info);
    uint32 onActivate(ExWidget* widget, ExCbInfo* info);
    void activate(ExWidget* widget);
    void moveFocus(int32 direction);
    void updateSelected();

public:
    void init(ExWidget* parent);
    bool askModal(UiSettings& settings);
    uint32 onKeyDown(uint32 key, int64 modifiers);
};

} // namespace demo2

#endif // _wgtsettings_h_
