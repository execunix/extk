/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exbutton_h__
#define __exbutton_h__

#include "exbasic.h"

// Selectable label with an optional image. Override drawFunc after init for a custom skin.
// Ex_Ghost dims the button. As with other ExWidgets a listener can still
// observe raw gestures, so check isEnabled() when handling a command.
class ExButton : public ExLabel {
    ExLink groupLink;
protected:
    void paint(Exgl& cr, const Exgl::Rect& rc) override;
public:
    using ExWidget::id; // numeric command id, independent of ExBasic::getId()
    using ExLabel::setText;

    ExButton() noexcept;
    uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
    const char* getText() const noexcept { return text.c_str(); }
    void setText(const char* text);
    void setEnabled(bool enable);
    bool isEnabled() const noexcept { return getEnabled(); }

    // One selection group may manage Ex_Set at a time. An unlinked or
    // expired registration frees the slot without retaining the group.
    template <typename A>
    ExLink linkGroup(const ExWeakLife& life, A* receiver,
                    uint32(A::*method)(ExWidget*, ExCbInfo*)) {
        if (groupLink.linked()) {
            return {};
        }
        groupLink = link(life, receiver, method, Ex_CbActivate, 3U);
        return groupLink;
    }
    EX_DECLARE_CLASS_BASE(ExButton, ExLabel);
};

#endif//__exbutton_h__
