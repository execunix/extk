/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etbutton_h__
#define __etbutton_h__

#include <exwindow.h>
#ifndef EX_RENDER_EXGL
#include "etlabel_p.h"
#endif
#include <string>

// Basic selectable text button. Override drawFunc after init for a custom skin.
// Ex_Ghost dims the button. As with other ExWidgets a listener can still
// observe raw gestures, so check isEnabled() when handling a command.
class EtButton : public ExWidget {
    ExLink groupLink;
    std::string label;
#ifndef EX_RENDER_EXGL
    EtLabelLayout labelLayout;
#endif
    void draw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
public:
    uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
    const char* getText() const noexcept { return label.c_str(); }
    void setText(const char* text);
    void setEnabled(bool enable);
    bool isEnabled() const noexcept { return getFlags(Ex_Ghost | Ex_Blocked) == 0U; }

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
    Ex_DECLARE_TYPEINFO(EtButton, ExWidget);
};

#endif//__etbutton_h__
