/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etbuttongroup_h__
#define __etbuttongroup_h__

#include "etbutton.h"
#include <functional>
#include <vector>

// Non-owning selection group. IDs are local to the group, independent of widget IDs.
class EtButtonGroup {
    struct Entry {
        EtButton* button;
        int32 id;
        ExWeakLife alive;
        ExLink link;
        bool active() const noexcept { return !alive.expired() && link.linked(); }
    };
    std::vector<Entry> buttons;
    bool exclusive = true;
    ExLife owner;
    uint32 onActivate(ExWidget* source, ExCbInfo* event);
public:
    std::function<void(int32 id, bool checked)> changed;
    // A button has one Ex_Set flag, so it can belong to only one live group.
    bool addButton(EtButton* button, int32 id);
    void setExclusive(bool enabled);
    bool setCheckedId(int32 id, bool checked = true);
    int32 checkedId() const noexcept; // -1 if nothing is selected
    bool isChecked(int32 id) const noexcept;
};

#endif//__etbuttongroup_h__
