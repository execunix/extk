/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exclipboard_p_h__
#define __exclipboard_p_h__

#if defined(CONF_X11) && !defined(WIN32)
#include <X11/Xlib.h>

bool exClipboardEvent(const XEvent& event);
void exClipboardClose(Window window);
#endif

#endif//__exclipboard_p_h__
