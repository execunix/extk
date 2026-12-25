/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exfocus.h"
#include "exwindow.h"
#include <algorithm>
#include <vector>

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
    std::vector<ExWidget*> stops;
    if (order.size() != 0) {
        stops.reserve(order.size());
        for (ExWidget* widget : order) {
            if (available(root, widget, Ex_Selectable | Ex_FocusRender)) {
                stops.push_back(widget);
            }
        }
    } else {
        ExWidget* const end = root.last()->next();
        for (ExWidget* widget = root.next(); widget != end; widget = widget->next()) {
            if (available(root, widget)) {
                stops.push_back(widget);
            }
        }
    }
    if (stops.empty()) {
        return nullptr;
    }

    const auto current = std::find(stops.begin(), stops.end(), window->getFocused());
    const auto count = static_cast<int64>(stops.size());
    int64 index = steps < 0 ? count - 1 : 0;
    if (current != stops.end()) {
        index = ((current - stops.begin()) + static_cast<int64>(steps)) % count;
        if (index < 0) {
            index += count;
        }
    }
    return window->giveFocus(stops[static_cast<std::size_t>(index)]);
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
