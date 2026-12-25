/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtlistpopup_h__
#define __wgtlistpopup_h__

#include <ex.h>
#include <etdialog.h>
#include "popupdrag.h"
#include "wgtbutton.h"
#include "wgtlist.h"

namespace demo2 {

// WgtListPopup - a modal dialog that shows a WgtList and returns the item the
// user picked.
//
// It is built like WgtPopup: the widget covers the window and dims it, and
// askModal() runs a nested gui loop with ExModalBlock() so that the call does
// not return until the dialog is answered. The dialog is bigger than the
// message box, so its rect is clamped to the window; the list lays its rows
// out for whatever height is left.
/** @brief 스크롤 목록과 선택 결과를 제공하는 모달 팝업이다. */
class WgtListPopup : public EtDialog {
private:
    WgtList     list;
    WgtButton   btn_ok;
    WgtButton   btn_cancel;
    char        title[64]{};
    char        hint[128]{};      // the line below the list, shows the selection
    PopupDrag   drag;

    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onSelect(ExWidget* widget, ExCbInfo* cbinfo);
    void updateHint();
public:
    ~WgtListPopup() noexcept override = default;
    explicit WgtListPopup() = default;

    void init(ExWidget* const parent);

    // Shows the dialog and returns the selected item index, or -1 when the
    // user cancelled it. The item table is not copied, it must stay alive
    // until the call returns.
    int32 askModal(const char* const title, const char* const* const items,
                   const int32 count);

    // Called by the window filter while the dialog is up. Returns Ex_Break
    // when the key was consumed.
    uint32 onKeyDown(ExMsg& message, bool shift) override;
    bool containsList(const ExPoint& point) const noexcept { return list.calcRect().contain(point); }
    bool onWheel(const ExMsg& message) override;
};

} // namespace demo2

#endif//__wgtlistpopup_h__
