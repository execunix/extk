//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _message_h_
#define _message_h_

#include <exmessage.h>

namespace demo2 {

/*
 * ExEmitMessage(WM_COMMAND, CMD_XXXX);
 */
// CMD_WPARAM : int32
constexpr uint32 CMD_UNDEF          = 0U;
constexpr uint32 CMD_QUIT           = 1U;
constexpr uint32 CMD_PAGE_SHOW      = 2U;  // lParam: page index
constexpr uint32 CMD_POPUP_OK       = 3U;
constexpr uint32 CMD_POPUP_CANCEL   = 4U;
constexpr uint32 CMD_COUNTER_RESET  = 5U;

/*
 * ExEmitMessage(WM_APP_SHOW, POPUP_XXXX);
 */
constexpr int32 WM_APP_SHOW         = (WM_APP + 0x0001);
constexpr int32 WM_APP_LIST_WHEEL   = (WM_APP + 0x0002);  // lParam: signed rows, pt: pointer position
constexpr int32 WM_APP_CAPTURE      = (WM_APP + 0x0004);
constexpr int32 WM_APP_KEYDOWN      = (WM_APP + 0x0005);  // wParam: key, lParam: modifiers
// APP_WPARAM : int32
constexpr uint32 POPUP_NONE         = 0U;
constexpr uint32 POPUP_ABOUT        = 1U;
constexpr uint32 POPUP_QUIT_ASK     = 2U;
constexpr uint32 POPUP_LIST         = 3U;  // the scrollable list demo
constexpr uint32 POPUP_MODAL_DEMO   = 4U;
constexpr uint32 POPUP_USER_EDIT    = 5U;
constexpr uint32 POPUP_SETTINGS     = 6U;

// Application defined widget callback types. Keep each one unique, the
// library only reserves the values below Ex_CbUser.
constexpr uint32 Ex_CbPopupClose    = (Ex_CbUser + 1U);
constexpr uint32 Ex_CbValueChange   = (Ex_CbUser + 2U);

// ExMsg::flag on a release that cancels an interrupted pointer gesture.
constexpr uint32 PTR_CANCELLED      = 1U;
constexpr int64 KEY_MOD_SHIFT       = 1LL; // WM_KEYDOWN lParam
constexpr int32 command_drag_steps = 8;
constexpr size_t max_command_messages = command_drag_steps + 2;

// Translate a raw touch sample in place: scale the panel range to the screen,
// apply the rotate and the flip of the panel, then clamp to the screen.
bool TouchCalib(ExMsg& em);

// Scale a raw evdev sample and enqueue the corresponding GUI pointer event.
bool EmitTouchEvent(int32 message, const ExPoint& point);

// Put a pointer event in screen coordinates into the message fifo and wake the gui thread.
// Called from a watch thread, so it must not touch a widget.
//
// throttle true, the default, drops a move while the gui thread still has
// unread messages: a touch panel reports far faster than the screen can be
// redrawn, and a stale move is worth nothing. Pass false only for synthetic
// input that is emitted in one burst, the scripted drag of the command fifo
// for example, where every sample has to arrive.
bool EmitPtrEvent(int32 message, int32 pt_x, int32 pt_y, const bool throttle = true);
bool CancelPtrEvent();

void LogUserMessage(const ExMsg& message);
void LogViewCallback(const char* name, const ExWidget* widget, const ExCbInfo& info);
void LogViewEvent(const char* name, const ExWidget* widget, int32 message,
                  uint32 wParam, int64 lParam = 0LL);

} // namespace demo2

#endif // _message_h_
