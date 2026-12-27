/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtsettings_h__
#define __wgtsettings_h__

#include "../env.h"
#include <etdialog.h>
#include <etbuttongroup.h>
#include "popupdrag.h"
#include "wgtbutton.h"

namespace demo2 {

/** @brief 스킨과 표시 언어를 선택하는 설정 모달이다. */
class WgtSettings : public EtDialog {
private:
    enum Button { Day, Night, English, Korean, Save, Cancel, Count };

    WgtButton buttons[Count];
    EtButtonGroup themes, languages;
    PopupDrag drag;

    void onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* info);
    uint32 onActivate(ExWidget* widget, ExCbInfo* info);

public:
    [[nodiscard]] bool init(ExWidget* parent);
    bool askModal(UiSettings& settings);
    uint32 onKeyDown(ExMsg& message, bool shift) override;
};

} // namespace demo2

#endif//__wgtsettings_h__
