/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wgtlist_h__
#define __wgtlist_h__

#include <extk2.h>
#include <exlistview.h>
#include "wgtbutton.h"

namespace demo2 {

// Keep palette, fonts and translations in the application.
class WgtList : public ExListView {
    ExTextRowCache<AppTextLayout> captions;
    void clearRowCache() noexcept override;
    void onDrawSelf(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawRow(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawTrack(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void drawScrollButton(ExCanvas* canvas, const ExWgtRes* button, const ExRegion* damage);
    uint32 traceInput(const ExWidget* widget, const ExCbInfo* info);

public:
    [[nodiscard]] bool init(ExWidget* parent);
    bool onWheel(const ExMsg& message);
};

} // namespace demo2
#endif//__wgtlist_h__
