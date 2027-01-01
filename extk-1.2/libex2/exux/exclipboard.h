/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exclipboard_h__
#define __exclipboard_h__

#include <extk2.h>
#include <functional>
#include <string>

struct ExClipboard {
    // The GUI thread owns transfers. A read can complete asynchronously on X11.
    static bool writeText(ExWindow& owner, const std::string& text);
    static bool readText(ExWindow& owner, std::function<void(const std::string&)> receive);
};

#endif//__exclipboard_h__
