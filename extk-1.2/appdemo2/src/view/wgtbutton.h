/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wgtbutton_h__
#define __wgtbutton_h__

#include <exbutton.h>
#include "drawing.h"

namespace demo2 {

// WgtButton - a push button widget.
//
// ExButton owns the label and handles selection. WgtButton supplies the
// application skin through its draw function. Add an Ex_CbActivate
// listener to handle user input.
//
//   WgtButton btn;
//   btn.init(parent, "btn_ok", "OK", CMD_OK);
//   ExCallback activate{this, &Owner::onActivate}; // owner member
//   if (!btn.addListener(activate, Ex_CbActivate)) return false;
//
// The Ex_CbActivate listener is called for every step of the selection, so
// check cbinfo->type:
//   Ex_CbButPress   - the button went down
//   Ex_CbButRepeat  - held down; subtype counts the repeats. The library
//                     starts the repeat by itself, see ex_but_timer_default_*
//   Ex_CbPtrMove    - the pointer moved while the button is down
//   Ex_CbButRelease - the button went up
//   Ex_CbActivate   - released inside the widget, this is the click
// Event pointers are only valid for the duration of the callback.
class WgtButton : public ExButton {
    std::unique_ptr<AppTextCache> caption;
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
public:
    uint32 init(ExWidget* parent, const char* name, const char* text, int32 id);
};

} // namespace demo2

#endif//__wgtbutton_h__
