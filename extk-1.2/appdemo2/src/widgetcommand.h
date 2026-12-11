// SPDX-License-Identifier: GPL-2.0+

#ifndef _widgetcommand_h_
#define _widgetcommand_h_

#include <exmessage.h>

namespace demo2 {

constexpr int32 WM_APP_WIDGET_COMMAND = WM_APP + 0x0003;

enum class WidgetCommand : uint32 { Activate, Focus };

bool QueueWidgetCommand(const char* path, WidgetCommand action);
uint32 HandleWidgetCommand(ExWindow* window, ExCbInfo* info, const ExWidget* active_modal);

// Page and popup messages from a named activation finish before the next
// queued command. Interactive activations retain the usual posted messages.
void SendWidgetAction(ExWidget* widget, const ExCbInfo* info, int32 message,
                      uint32 wParam, int64 lParam = 0LL);

} // namespace demo2

#endif // _widgetcommand_h_
