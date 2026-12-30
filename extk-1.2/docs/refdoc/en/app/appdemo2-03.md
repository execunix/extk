# appdemo2 03 · List views and modal focus

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-03.md)

## Overview

**The confirmation button accepts the selected item even after it scrolls out of sight.** In the same popup, check which rows are visible, which item is selected, and which button has keyboard focus.

**Key points**

- The list view shows 36 items with seven row widgets and reads each string from `offset + id` when drawing.
- Keyboard navigation changes the selection and sends `CbSelect`, while wheel scrolling changes only the offset and sends no selection notice.
- `askModal()` starts a nested event loop with `exec()`. On close it verifies that the previous focus target is still valid before restoring it.

## Confirm the last item while it is off screen

In a Linux x86-64 X11 session, follow the [launch instructions](appdemo2.md#examples) in `extk-1.2/`. Press F4 with no dialog open, then follow the table. Both `offset` and `select` are zero-based. The item numbers on screen start at one.

| After this action | `offset` | `select` | Visible item numbers | Focus |
| --- | ---: | ---: | --- | --- |
| Open with F4 | 0 | -1 | 01–07 | OK |
| Press End | 29 | 35 | 30–36 | OK |
| Scroll up one notch over a row | 26 | 35 | 27–33 | OK |
| Press Tab | 26 | 35 | 27–33 | Cancel |
| Press Shift+Tab | 26 | 35 | 27–33 | OK |

At the third step the selected row scrolls out of view. The hint still reads `36 / 36`. Press Enter after the last step. The popup closes and the status bar shows the name of item 36. If you repeat the sequence but skip Shift+Tab, Enter activates Cancel instead.

![Rows 27 to 33 are visible and the hint still shows 36 / 36 and Developer options](img/appdemo2-scrolled.png)

The gray row under the pointer is item 31. The hint and the OK button still refer to item 36.

## Display 36 items with seven widgets

[`WndMain::showListDemo()`](../../../../appdemo2/src/view/wndmain.cpp) passes the current language's string array and item count to [`WgtListPopup::askModal()`](../../../../appdemo2/src/view/wgtlistpopup.cpp). The list view refers to that array, so the caller must keep it alive until the popup closes.

[`WgtList::init()`](../../../../appdemo2/src/view/wgtlist.cpp) creates seven row widgets, `row_0` through `row_6`. On each draw, `onDrawRow()` reads the string at `offset + id` and compares that index with `select`. Just after End, the last row displays index `29 + 6 = 35`. Scrolling up maps the same widget to `26 + 6 = 32`. Saving only a row widget's address and reading it at confirmation time would return a different item.

## Separate selection from scrolling

[`ExListView::onKeyDown()`](../../../../libex2/exux/exlistview.cpp) computes the next index using the [navigation rules](../../../../libex2/exux/exlist_p.h). First, `setSelect()` adjusts the offset to reveal the item. When the selection changes, `notifySelect()` sends `CbSelect` and the popup's `onSelect()` refreshes the hint.

The window's `onFilter()` routes wheel input to the active dialog's `onWheel()`. When the pointer is inside the list view, `scrollBy()` clamps the offset to 0–29. This emits no selection notification. If the wheel appears to do nothing, check whether the pointer is over the title or the list has reached a limit.

Press a row, drag at least one row height, return to the starting point, and release. `onRow()` divides the displacement from the press point by the row height. Once this produces a nonzero step, `drag_moved` stays set so the click on release cannot change the selection.

Drag the popup title to move the list view and buttons with the panel. [`PopupDrag::movePane()`](../../../../appdemo2/src/view/popupdrag.cpp) moves the child widgets with [`setPos()`](../api/ExWidget.md#setpos) and calls [`damage()`](../api/ExWidget.md#damage) to mark the area to redraw. The old and new panel areas include the border. If they overlap, the app redraws their bounding box. Otherwise, it redraws each area separately. Several moves in one frame can split the update region into bands. When those bands cover the entire panel, [`drawModalPane()`](../../../../appdemo2/src/view/drawing.cpp) uses the panel rectangle as a single clip for its title and labels. Opening or closing the popup redraws the whole window to dim or restore the background.

## Close the modal and restore focus

`askModal()` calls `exec(gWatchGui, &btn_ok)` to start a nested event loop. The popup's `onKeyDown()` passes navigation keys to the list view first. Tab and the left and right arrows move between the response buttons. [`ExDialog::onKeyDown()`](../../../../libex2/exux/exdialog.cpp) uses Enter to activate the focused button and tries the default button if activation fails.

Canceling with Esc makes `askModal()` return `-1`. Pressing F4 and confirming without selecting an item makes `getSelect()` return `-1`. The status bar shows the same cancellation message in both cases. On dismissal the dialog checks that the previous focus target is still alive and available in the enclosing scope before restoring focus to it.

## Wrapping up

Scrolling changes the visible rows but preserves the selected index. Select item 36 and use the wheel to scroll it out of sight. If the confirmation button has focus, pressing Enter confirms item 36.

The next article covers the robot animation and frame swapping. Thank you for reading.

[Previous · 02](appdemo2-02.md) · [App contents](appdemo2.md) · [Next · 04](appdemo2-04.md)
