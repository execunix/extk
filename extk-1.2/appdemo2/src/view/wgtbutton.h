//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _wgtbutton_h_
#define _wgtbutton_h_

#include <ex.h>

namespace demo2 {

// WgtButton - a push button widget.
//
// It shows how a widget class of its own is built on ExWidget: the class
// owns its label and its draw function, the user only adds an Ex_CbActivate
// listener.
//
//   WgtButton btn;
//   btn.init(parent, "btn_ok", "OK", CMD_OK);
//   btn.addListener(this, &Owner::onActivate, Ex_CbActivate);
//
// The Ex_CbActivate listener is called for every step of the selection, so
// check cbinfo->type:
//   Ex_CbButPress   - the button went down
//   Ex_CbButRepeat  - held down; subtype counts the repeats. The library
//                     starts the repeat by itself, see ex_but_timer_default_*
//   Ex_CbPtrMove    - the pointer moved while the button is down
//   Ex_CbButRelease - the button went up
//   Ex_CbActivate   - released inside the widget, this is the click
// Note: cbinfo->exmsg is only valid while a real message is dispatched; on
// Ex_CbButRepeat it points at a message that is already gone, so read it
// only for the press, move and release types.
/** @brief 라벨과 포커스 표시를 갖춘 공용 버튼 위젯이다. */
class WgtButton : public ExWidget {
private:
    char text[64];
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
public:
    virtual ~WgtButton() noexcept {}
    explicit WgtButton() noexcept : ExWidget() { text[0] = '\0'; }
public:
    const char* getText() const { return &text[0]; }
    void setText(const char* const str);

    // A ghost button is drawn dimmed and does not take the focus; it still
    // gets the pointer events, so the listener must check isEnabled().
    void setEnabled(const bool enable);
    bool isEnabled() const { return (getFlags(Ex_Ghost) == 0U); }

    uint32 init(ExWidget* const parent, const char* const name,
                const char* const text, const int32 id);
};

} // namespace demo2

#endif // _wgtbutton_h_
