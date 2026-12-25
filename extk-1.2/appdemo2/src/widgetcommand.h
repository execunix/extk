/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __widgetcommand_h__
#define __widgetcommand_h__

#include <exmessage.h>

namespace demo2 {

constexpr int32 WM_APP_WIDGET_COMMAND = WM_APP + 0x0003;

enum class WidgetCommand : uint32 { Activate, Focus };

// Page and popup messages from a named activation finish before the next
// queued command. Interactive activations retain the usual posted messages.
void SendWidgetAction(const ExWidget* widget, const ExCbInfo* info, int32 message,
                      uint32 wParam, int64 lParam = 0LL);

} // namespace demo2

#endif//__widgetcommand_h__
