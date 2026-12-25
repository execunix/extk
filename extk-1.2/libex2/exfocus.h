/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exfocus_h__
#define __exfocus_h__

#include <initializer_list>
#include "exwidget.h"

// Borrow a subtree for one navigation operation. The root is a boundary,
// never a tab stop. No child pointers are cached across GUI events.
class ExFocusScope {
    ExWidget& root;

public:
    explicit ExFocusScope(ExWidget& root) noexcept : root(root) {}

    // Check the whole path up to the window, including disabled ancestors.
    // A zero mask allows any live descendant (e.g. restoring saved focus).
    static bool available(const ExWidget& root, const ExWidget* widget,
                          uint32 required = Ex_Selectable);

    // Wrap around in tree order, or use the given order for composite controls.
    // Explicit entries may also be focus-only fields (Ex_FocusRender).
    ExWidget* move(int32 steps, std::initializer_list<ExWidget*> order = {}) const;

    // Give the focused widget the first chance to handle a key. Bubble
    // unhandled keys through its parents, stopping at this scope's root.
    bool dispatchKey(ExMsg& message) const;

    // Dispatch the usual Ex_CbActivate only to an eligible focused descendant.
    bool activate(ExMsg& message) const;
};

#endif//__exfocus_h__
