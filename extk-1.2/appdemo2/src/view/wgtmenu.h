/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtmenu_h__
#define __wgtmenu_h__

#include "../res.h"

namespace demo2 {

// WgtMenu - the navigation bar on the left, a menu two levels deep.
//
// The menu is driven by a table instead of by code: one Entry per line, with
// the depth that says whether the line is a top level item or a child of the
// group above it. A group line has no action of its own, activating it shows
// or hides its children, and the items below it move up and down with it.
//
// Widget tree:
//   WgtMenu           the pane
//     items[]         one plain ExWidget per entry, drawn by onDrawItem()
//
// The items are plain widgets and not WgtButton, because the label lives in
// the entry table: an item only needs its index, which it keeps in the id
// field of the widget. That is the same shape the production application uses
// for the rows of its lists.
//
// An activated item does not call into the window. It emits the message the
// entry asks for, so the menu stays independent of what the pages do:
//   NavPage  -> WM_COMMAND, CMD_PAGE_SHOW with the page in lParam
//   NavPopup -> WM_APP_SHOW with the dialog id in wParam
/** @brief 항목 표를 바탕으로 페이지와 팝업을 여는 왼쪽 메뉴다. */
class WgtMenu : public ExWidget {
public:
    // What an entry does when it is activated.
    enum NavAct : int32 {
        NavPage = 0,    // show the content page given by param
        NavGroup = 1,   // show or hide the children below
        NavPopup = 2,   // open the dialog given by param
    };
    /** @brief 메뉴 행의 깊이와 동작, 대상 및 다국어 라벨을 정의한다. */
    struct Entry {
        int32       depth;  // 0: top level, 1: child of the group above it
        int32       act;
        int32       param;
        const char* Res::Strings::*label;
    };
    static constexpr int32 entry_count = 8;
private:
    static const Entry entries[entry_count];

    ExWidget items[entry_count];
    int32    cur_page;  // the page the Ex_Set mark is on
    bool     expanded;  // the children of the one group are shown

    void onDrawSelf(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawItem(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    void applyExpand();
public:
    ~WgtMenu() noexcept override = default;
    explicit WgtMenu() noexcept : ExWidget(), cur_page(0), expanded(false) {}

    [[nodiscard]] bool init(ExWidget* const parent);

    // Move the Ex_Set mark onto the item of this page. The window calls it
    // from showPage(), so a page switch from a key or from the command fifo
    // updates the menu as well.
    void setCurrentPage(const int32 page);

    // The item that shows this page, for the window to put the focus on.
    ExWidget* getPageItem(const int32 page) noexcept;

    void setExpanded(const bool open);
    bool isExpanded() const noexcept { return expanded; }
};

} // namespace demo2

#endif//__wgtmenu_h__
