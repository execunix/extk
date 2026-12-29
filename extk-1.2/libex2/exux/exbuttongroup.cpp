/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exbuttongroup.h"

bool ExButtonGroup::addButton(ExButton* button, int32 id)
{
    if (!button || id < 0 || button->getFlags(Ex_Destroyed)) {
        return false;
    }
    buttons.erase(std::remove_if(buttons.begin(), buttons.end(),
        [](const Entry& b) { return !b.active(); }), buttons.end());
    for (const auto& b : buttons) {
        if (id == b.id) {
            return false;
        }
    }
    const bool clearSelection = exclusive && checkedId() >= 0 && button->getFlags(Ex_Set);
    buttons.push_back({button, id, button->lifetime(), {}});
    Entry& entry = buttons.back();
    entry.link = button->linkGroup(owner.weak(), this, &ExButtonGroup::onActivate);
    if (!entry.link.linked()) {
        buttons.pop_back();
        return false;
    }
    if (clearSelection) {
        button->setFlags(Ex_Set, 0U);
        button->damage();
    }
    return true;
}

int32 ExButtonGroup::checkedId() const noexcept
{
    for (const auto& b : buttons) {
        if (b.active() && b.button->getFlags(Ex_Set)) {
            return b.id;
        }
    }
    return -1;
}

bool ExButtonGroup::isChecked(int32 id) const noexcept
{
    for (const auto& b : buttons) {
        if (b.id == id && b.active()) {
            return b.button->getFlags(Ex_Set) != 0U;
        }
    }
    return false;
}

void ExButtonGroup::setExclusive(bool enabled)
{
    exclusive = enabled;
    if (enabled && checkedId() >= 0) {
        setCheckedId(checkedId());
    }
}

bool ExButtonGroup::setCheckedId(int32 id, bool checked)
{
    const auto match = std::find_if(buttons.begin(), buttons.end(),
        [id](const Entry& b) { return b.id == id && b.active(); });
    if (match == buttons.end()) {
        return false;
    }
    bool update = false;
    for (const auto& b : buttons) {
        if (!b.active() || (b.id != id && !(exclusive && checked))) {
            continue;
        }
        const bool next = b.id == id && checked;
        if (next != (b.button->getFlags(Ex_Set) != 0U)) {
            b.button->setFlags(Ex_Set, next ? Ex_BitTrue : Ex_BitFalse);
            b.button->damage();
            update = true;
        }
    }
    if (update && changed) {
        changed(id, checked);
    }
    return true;
}

uint32 ExButtonGroup::onActivate(ExWidget* source, ExCbInfo* event)
{
    if (event->type == Ex_CbActivate) {
        for (const auto& b : buttons) {
            if (b.button == source && b.active() && b.button->isEnabled()) {
                setCheckedId(b.id, exclusive || !isChecked(b.id));
                break;
            }
        }
    }
    return Ex_Continue;
}
