/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exfocus.h"
#include "exwindow.h"

bool ExFocusScope::available(const ExWidget& root, const ExWidget* widget, uint32 required)
{
    if (widget == nullptr || widget == &root ||
        (required != 0U && widget->getFlags(required) == 0U)) {
        return false;
    }
    bool inside = false;
    for (auto* w = widget; w != nullptr; w = w->getParent()) {
        if (!w->isFlagVisible() || w->getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) != 0U) {
            return false;
        }
        if (w == &root) {
            inside = true;
        }
        if (w->isClassDisjoint()) {
            return inside;
        }
    }
    return false;
}

ExWidget* ExFocusScope::move(int32 steps, std::initializer_list<ExWidget*> order) const
{
    ExWindow* const window = root.getWindow();
    if (window == nullptr) {
        return nullptr;
    }
    // Count and select in separate passes. Walking the tree invokes no
    // callbacks, and an explicit order may contain duplicate widgets.
    const auto visit = [&](auto accept) {
        if (order.size()) {
            for (auto* widget : order) {
                if (available(root, widget, Ex_Selectable | Ex_FocusRender) && accept(widget)) break;
            }
        } else {
            const auto* end = root.last()->next();
            for (auto* widget = root.next(); widget != end; widget = widget->next()) {
                if (available(root, widget) && accept(widget)) break;
            }
        }
    };
    const auto* focused = window->getFocused();
    int64 count = 0, current = -1;
    visit([&](ExWidget* widget) {
        if (current < 0 && widget == focused) current = count;
        ++count;
        return false;
    });
    if (count == 0) return nullptr;
    int64 index = current < 0 ? (steps < 0 ? count - 1 : 0) : (current + steps) % count;
    if (index < 0) index += count;
    ExWidget* target = nullptr;
    visit([&](ExWidget* widget) {
        if (index-- != 0) return false;
        target = widget;
        return true;
    });
    return window->giveFocus(target);
}

bool ExFocusScope::dispatchKey(ExMsg& message) const
{
    if (message.message != WM_KEYDOWN && message.message != WM_KEYUP) {
        return false;
    }
    ExWindow* const window = root.getWindow();
    auto* widget = window ? window->getFocused() : nullptr;
    if (!available(root, widget, 0U)) {
        return false;
    }
    const uint32 type = message.message == WM_KEYUP ? Ex_CbKeyRelease :
        ((message.lParam & 0x40000000LL) ? Ex_CbKeyRepeat : Ex_CbKeyPress);
    ExWidget* const original = widget;
    const auto focusedLifetime = original->lifetime();
    const auto scope = root.lifetime();
    while (widget) {
        const auto alive = widget->lifetime();
        ExCbInfo info(type, 0U, &message);
        const uint32 result = widget->invokeListener(type, &info);
        if ((result & Ex_Break) || ExIsHalt(result) || alive.expired() || scope.expired() ||
            focusedLifetime.expired() || window->getFocused() != original || !available(root, original, 0U)) {
            return true;
        }
        if (widget == &root) {
            break;
        }
        widget = widget->getParent();
    }
    return false;
}

bool ExFocusScope::activate(ExMsg& message) const
{
    ExWindow* const window = root.getWindow();
    ExWidget* const focused = window ? window->getFocused() : nullptr;
    if (!available(root, focused)) {
        return false;
    }
    ExCbInfo info(Ex_CbActivate, 0U, &message);
    (void)focused->invokeListener(Ex_CbActivate, &info);
    return true;
}
