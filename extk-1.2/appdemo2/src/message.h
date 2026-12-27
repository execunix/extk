/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __message_h__
#define __message_h__

#include <exmessage.h>

namespace demo2 {

/*
 * ExPostMessage(ExMsg(None, WM_COMMAND, CMD_XXXX));
 */
// CMD_WPARAM : int32
constexpr uint32 CMD_UNDEF          = 0U;
constexpr uint32 CMD_QUIT           = 1U;
constexpr uint32 CMD_PAGE_SHOW      = 2U;  // lParam: page index
constexpr uint32 CMD_POPUP_OK       = 3U;
constexpr uint32 CMD_POPUP_CANCEL   = 4U;
constexpr uint32 CMD_COUNTER_RESET  = 5U;

/*
 * ExPostMessage(ExMsg(None, WM_APP_SHOW, POPUP_XXXX));
 */
constexpr int32 WM_APP_SHOW         = (WM_APP + 0x0001);
constexpr int32 WM_APP_LIST_WHEEL   = (WM_APP + 0x0002);  // lParam: signed rows, pt: pointer position
#ifdef WIN32
constexpr int32 WM_APP_FRAME        = (WM_APP + 0x0007);  // wParam: display session
#endif
constexpr int32 WM_APP_CAPTURE      = (WM_APP + 0x0004);
#ifdef WIN32
constexpr int32 WM_APP_KEYDOWN      = (WM_APP + 0x0005);  // scripted key, lParam: modifiers
constexpr int32 WM_APP_KEYUP        = (WM_APP + 0x0006);
#endif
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
constexpr uint32 PTR_CANCELLED      = Ex_PtrCancelled;
constexpr int64 KEY_MOD_SHIFT       = 1LL; // WM_KEYDOWN lParam
constexpr int32 command_drag_steps = 8;
constexpr size_t max_command_messages = command_drag_steps + 2;

// Calibrate the raw axes in physical pixels, then undo the display rotation.
bool TouchCalib(ExMsg& em);

// Preserve each calibrated evdev sample, including changes of drag direction.
bool EmitTouchEvent(int32 message, const ExPoint& point);

// Put a pointer event in screen coordinates into the message fifo and wake the gui thread.
// Called from a watch thread, so it must not touch a widget.
//
// throttle=true allows consecutive moves to merge. Pass false for scripted
// drags and recorded input where every sample has to arrive.
bool EmitPtrEvent(int32 message, int32 pt_x, int32 pt_y, const bool throttle = true);
bool CancelPtrEvent();

void LogUserMessage(const ExMsg& message);
void LogViewCallback(const char* name, const ExWidget* widget, const ExCbInfo& info);
void LogViewEvent(const char* name, const ExWidget* widget, int32 message,
                  uint32 wParam, int64 lParam = 0LL);

} // namespace demo2

#endif//__message_h__
