//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _wgtpopup_h_
#define _wgtpopup_h_

#include <ex.h>
#include "popupdrag.h"
#include "wgtbutton.h"

namespace demo2 {

// WgtPopup - a modal message box.
//
// The widget covers the whole window and dims it, so a click beside the
// dialog is swallowed instead of reaching the widget below. askModal() shows
// the dialog and does not return until the user answers it: ExModalBlock()
// runs a nested gui loop which keeps the timers, the input and the flush
// alive, and the OK or the Cancel listener ends it with ExModalUnblock().
/** @brief 메시지와 확인 응답을 처리하는 모달 팝업이다. */
class WgtPopup : public ExWidget {
private:
    WgtButton   btn_ok;
    WgtButton   btn_cancel;
    char        title[64];
    char        message[256];
    ExModalCtrl ctrl;
    PopupDrag   drag;

    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
public:
    virtual ~WgtPopup() noexcept {}
    explicit WgtPopup() noexcept : ExWidget(), ctrl() {
        title[0] = '\0';
        message[0] = '\0';
    }
public:
    void init(ExWidget* const parent);

    // Returns true when the user accepts. with_cancel selects the buttons shown.
    bool askModal(const char* const title, const char* const message,
                  const bool with_cancel);

    // Called by the window filter while the dialog is up. Returns Ex_Break
    // when the key was consumed.
    uint32 onKeyDown(const uint32 vkey);
};

} // namespace demo2

#endif // _wgtpopup_h_
