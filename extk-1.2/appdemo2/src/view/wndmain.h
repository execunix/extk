/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wndmain_h__
#define __wndmain_h__

#include <ex.h>
#include <map>
#include <string>
#include "../widgetcommand.h"
#include "wgtbutton.h"
#include "wgtmenu.h"
#include "wgtpages.h"
#include "wgtpopup.h"
#include "wgtlistpopup.h"
#include "wgtuserlistpopup.h"
#include "wgtuseredit.h"
#include "wgtsettings.h"
#include "cursorfeedback.h"

namespace demo2 {

// WndMain - the one top level window.
//
// Widget tree:
//   WndMain
//     wgtTitle          the top bar, the application title and the clock
//     menu              the left bar, a menu two levels deep
//       items[]
//     pageWidgets   |   the content pages, one of them visible
//     pageAnim      |
//     pageAbout     |
//     wgtStatus         the bottom bar, the state line
//     popup             the modal message box, hidden until it is asked for
//     listPopup         the modal list dialog, hidden until it is asked for
//     userList          the modal user profile list
//     userEdit          the profile editor opened from the list
//     settings          the skin and language chooser
//     cursorFeedback    the passive pointer marker
//
// Everything is a member of the window, so the whole tree lives as long as
// the window does and no widget is ever allocated or freed while the
// application runs. A widget that must outlive its parent callback would be
// allocated with new and marked Ex_FreeMemory instead; the library then
// frees it in ExApp::collect() after the callbacks have returned.
/** @brief 메인 윈도우의 위젯 트리, 화면 배치, 입력과 모달 메시지를 관리한다. */
class WndMain : public ExWindow {
public:
    static constexpr int32 page_count = 3;
private:
    ExWidget        wgtTitle;
    ExWidget        wgtStatus;
    WgtMenu         menu;
    WgtPageWidgets  pageWidgets;
    WgtPageAnim     pageAnim;
    WgtPageAbout    pageAbout;
    ExWidget*       pages[page_count]{};
    WgtPopup        popup;
    WgtListPopup    listPopup;
    WgtUserListPopup userList;
    WgtUserEdit     userEdit;
    WgtSettings     settings;
    CursorFeedback  cursorFeedback;
    ExTimer         clockTimer;
    ExWidget*       spaceOwner = nullptr;
    std::map<uint32, std::string> widgetPaths;
    uint32          nextWidgetCommand = 0;
    std::map<uint32, std::string> capturePaths;
    uint32          nextCapture = 0;
#ifdef WIN32
    int32           wheelRemainder = 0;
    EtDialog*       wheelTarget = nullptr;
    uint32 normalizeInput(ExWindow* window, ExCbInfo* cbinfo);
#endif
    int32           cur_page = 0;
    char            clock_text[32]{};
    char            status_text[UserProfile::name_capacity + 32]{};

    void onDrawBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onDestroyed(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onFilter(ExWindow* window, ExCbInfo* cbinfo);
    uint32 onHandler(ExWindow* window, ExCbInfo* cbinfo);
    uint32 onClock(ExTimer* timer, ExCbInfo* cbinfo);
    ExWidget* moveFocus(const int32 dir);
    uint32 handleWidgetCommand(ExMsg& message, const ExWidget* activeModal);
    uint32 openPopup(uint32 popupId);
    void showUserList();
    void showSettings();
public:
    ~WndMain() noexcept override = default;
    explicit WndMain() = default;

    // Create the window and its whole widget tree. Returns 0 on success.
    int32 start();

    void showPage(const int32 index);
    int32 getPage() const noexcept { return cur_page; }
    void setStatus(const char* const text);
    bool queueWidgetCommand(const char* path, WidgetCommand action);
    void queueCapture(const char* filename);

    // Open the scrollable list demo and report what was picked in the status
    // bar. Called from the menu through WM_APP_SHOW and from the fifo.
    void showListDemo();
};

} // namespace demo2

#endif//__wndmain_h__
