/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __excodegen_p_h__
#define __excodegen_p_h__

#include <string_view>

// Xlib macros affect even names inside a generated class or namespace.
// Keep the event names available on hosts built without X11 headers.
inline bool exX11MacroName(std::string_view name) noexcept {
    static constexpr std::string_view macros[] = {
        "Bool", "False", "None", "Status", "Success", "True",
        "KeyPress", "KeyRelease", "ButtonPress", "ButtonRelease", "MotionNotify",
        "EnterNotify", "LeaveNotify", "FocusIn", "FocusOut", "KeymapNotify", "Expose",
        "GraphicsExpose", "NoExpose", "VisibilityNotify", "CreateNotify", "DestroyNotify",
        "UnmapNotify", "MapNotify", "MapRequest", "ReparentNotify", "ConfigureNotify",
        "ConfigureRequest", "GravityNotify", "ResizeRequest", "CirculateNotify",
        "CirculateRequest", "PropertyNotify", "SelectionClear", "SelectionRequest",
        "SelectionNotify", "ColormapNotify", "ClientMessage", "MappingNotify", "GenericEvent"
    };
    for (const auto macro : macros) {
        if (name == macro) return true;
    }
    return false;
}

#endif//__excodegen_p_h__
