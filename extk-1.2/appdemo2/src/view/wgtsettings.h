/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wgtsettings_h__
#define __wgtsettings_h__

#include "../env.h"
#include <exdialog.h>
#include <exbuttongroup.h>
#include "popupdrag.h"
#include "wgtbutton.h"

namespace demo2 {

/** @brief 스킨과 표시 언어를 선택하는 설정 모달이다. */
class WgtSettings : public ExDialog {
private:
    enum Button { Day, Night, English, Korean, Save, Cancel, Count };

    WgtButton buttons[Count];
    ExButtonGroup themes, languages;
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
