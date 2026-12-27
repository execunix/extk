/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtpopup_h__
#define __wgtpopup_h__

#include <ex2.h>
#include <etdialog.h>
#include "popupdrag.h"
#include "wgtbutton.h"

namespace demo2 {

// WgtPopup - a modal message box.
//
// The overlay swallows outside clicks. EtDialog::exec() registers a local
// control before focus changes and runs the Main Watch until accept/reject.
/** @brief 메시지와 확인 응답을 처리하는 모달 팝업이다. */
class WgtPopup : public EtDialog {
private:
    WgtButton   btn_ok;
    WgtButton   btn_cancel;
    char        title[64]{};
    char        message[256]{};
    PopupDrag   drag;

    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
public:
    ~WgtPopup() noexcept override = default;
    explicit WgtPopup() = default;

    [[nodiscard]] bool init(ExWidget* const parent);

    // Returns true when the user accepts. with_cancel selects the buttons shown.
    bool askModal(const char* const title, const char* const message,
                  const bool with_cancel);

    // Called by the window filter while the dialog is up. Returns Ex_Break
    // when the key was consumed.
    uint32 onKeyDown(ExMsg& message, bool shift) override;
};

} // namespace demo2

#endif//__wgtpopup_h__
