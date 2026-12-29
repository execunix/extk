# [appdemo2-05] Widget events and focus

[한국어](../appdemo2-05.md)

[All articles](README.md) · Article 22 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=22) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-05.html)

## Overview

Briefly press `+` on the Widgets page. The counter changes from 40 to 41.
Hold down the button and the value keeps rising.
The counter also changes when you activate the button from the keyboard or run `widget PageWidgets/btn_inc`.
All three paths reach **the listener registered on the button**.

We’ll trace when the listener runs, which widget receives input, and how that widget keeps receiving events during a drag.
Then compare the results of addressing a widget by coordinates and by name.

**Key points**

- The increment and decrement buttons register the same function as their `Ex_CbActivate` listener. Hold a button down and repeat callbacks start after 250 ms, then recur every 100 ms.
- A button’s hit area can extend beyond its visible outline. Pointer input, Tab navigation, and commands each use different rules to choose the target.
- During a drag, the widget that captured the pointer keeps receiving movement events. A modal popup limits focus to its own widgets.

## 1. When listeners register and when they run

In [Reset widget page](../../../../appdemo2/src/view/wgtpages.cpp), the Decline and Increase buttons share one function.

```cpp
const ExCallback activate(this, &WgtPageWidgets::onActivate);
for (WgtButton* button : { &btn_dec, &btn_inc, &btn_reset, &btn_toggle, &hit_target, &filter_button }) {
    if (!button->tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
}
```

Each button copies the target of `activate` into a separate slot in the [fixed pool](../../../../appdemo2/src/watch.h). Both registrations survive the return from the initialization function.
If the registration fails, `init()` returns `false`.
The last argument, `Ex_CbActivate`, tells libex2 which listener list to use.
In the callback, `widget` identifies **the button** and `cbinfo->type` identifies **the event stage**.
The `Ex_CbActivate` value in `type` marks final activation.

![The default first repeat fires 250 ms after the press. Further repeats occur every 100 ms. The release activates the button only if the activation conditions hold.](img/appdemo2-05-01-button.svg)

Pressing for 480 ms, as shown, repeats three times over 250 ms, 350 ms, 450 ms in the default cycle.
Place it on the same button and the final activation will follow.

Pointer messages that pass through the window filter are handled by [ProcWndEvent()](../../../../libex2/extk/exwproc.cpp).
Even a short click can result in entry, push, release, and final activation.
specify at which stage you want to run the code before entering a value change.

| Callback `type` | Trigger | What the listener should do |
| --- | --- | --- |
| `Ex_CbPtrEnter`, `Ex_CbPtrLeave` | The pointer moves from one widget to another. | Update the appearance on pointer entry and exit. |
| `Ex_CbButPress` | The app identifies the target at the press coordinates. | Save the drag origin or capture the pointer. |
| `Ex_CbPtrMove` | The pointer moves and the app identifies a target. | Check pointer capture and calculate the displacement. |
| `Ex_CbButRepeat` | The timer expires while the pointer is over the pressed widget. | Check the repeat count in `subtype` and the widget state. |
| `Ex_CbButRelease` | The user releases the button while the pressed target still exists. | Finish the move and release pointer capture. |
| `Ex_CbActivate` | The pointer is released over the original widget and the press was not canceled. Keyboard input and activation by name also reach this stage. | Run the click action. |

### How many times does a long press change the value?

The [press handler](../../../../libex2/extk/exwproc.cpp) starts the repeat timer if the target remains active after the press callback.
The [default delay](../../../../libex2/extk/exapp.cpp) is 250 ms for the first repeat and 100 ms for each subsequent repeat.
The actual callback time depends on how long the app spends processing other messages and drawing.

The [repeat callback](../../../../libex2/extk/exwindow.cpp) receives the repeat count in `subtype`, starting at 1.
The [release handler](../../../../libex2/extk/exwproc.cpp) stops the timer, notifies the pressed widget of the release, and checks the target at the release coordinates again.
If the widget activates, `subtype` contains the total repeat count.

| Example | Each repeat callback | Final activation on release over the same button | Result after 3 repeats and release |
| --- | --- | --- | --- |
| Counter `+` | Add 1 | Add 1 | 40 → 44 |
| List view scroll-down button | Scroll one row | Scroll one row only if `subtype == 0` | Scroll three rows |
| Toggle button | Ignore | Switch once | Switch once |

These results assume the counter and scroll offset stay below their upper limits and the user does not drag the down button.
Compare the [counter handler](../../../../appdemo2/src/view/wgtpages.cpp) with the [list view scroll button handler](../../../../libex2/exux/exlistview.cpp).
The list view checks the following condition to avoid scrolling an extra row after auto-repeat.

```cpp
const bool step = (((cbinfo->type == Ex_CbActivate) && (cbinfo->subtype == 0U)) ||
                   (cbinfo->type == Ex_CbButRepeat));
```

### Message lifetime in repeat callbacks

The [press handler](../../../../libex2/extk/exwproc.cpp) stores a copy of the message in the window for the repeat timer.
[onRepeatBut()](../../../../libex2/extk/exwindow.cpp) copies the stored message into a local variable and passes its address in `cbinfo->exmsg` for `Ex_CbButRepeat`.
Read the press coordinates inside the callback. Copy the `ExPoint` value if you need the coordinates later.

## 2. Extend the hit area beyond the visible button

[WgtButton::init()](../../../../appdemo2/src/view/wgtbutton.cpp) initializes the button with [ExButton::init()](../../../../libex2/exux/exbutton.cpp) and registers the app's drawing function.
Pointer hit testing, Tab navigation, and focus commands each use different criteria.

| Flag | Pointer hit testing | Tab navigation on the main screen |
| --- | --- | --- |
| `Ex_Selectable` | The widget can receive input if the coordinates fall within its hit area. | A focus candidate must have this flag. |
| `Ex_AutoHighlight` | This flag alone enables hit testing and requests a redraw on pointer entry and exit. | This flag alone does not make the widget a focus candidate. |
| `Ex_FocusRender` | Does not affect hit testing. | Requests a redraw when focus changes. |
| `Ex_Ghost` | Input can still reach the listener. Check that the widget is enabled before acting. | Excludes the widget from the candidates. |
| `Ex_Blocked` | If the widget under the pointer or an ancestor is blocked, the search returns no target. | Skips the entire branch. |

[getSelectable()](../../../../libex2/extk/exwidget.cpp) searches children from front to back, skipping hidden branches.
If the parent-clipped `extent` is nonempty, the default [isSelectable()](../../../../libex2/extk/exwidget.h) checks the [rectangle extended by the four margins](../../../../libex2/extk/exwidget.h).
For an example of handling disabled buttons, see the [isEnabled() check on the Reset button](../../../../appdemo2/src/view/wgtpages.cpp).

![The 28×22 button has margins of 22 pixels on either side and 10 pixels above and below. The dotted outline encloses a 72×42 hit area.](img/appdemo2-05-02-hit-area.svg)

The widget page **Touch Area** separates [Arrangement of small buttons](../../../../appdemo2/src/view/wgtpages.cpp) from [Input Margin Settings](../../../../appdemo2/src/view/wgtpages.cpp).
In the example below, the four `ExBox` values specify how far to extend the region to the left, top, right, and bottom, respectively.

```cpp
(void)hit_target.init(this, "hit_target", "", 0);
hit_target.setSelect(ExBox(hit_margin_x, hit_margin_y, hit_margin_x, hit_margin_y));
```

Since [Margin constant](../../../../appdemo2/src/view/wgtpages.cpp) is 22, 10 by 10, the total width is 28 + 22×2 = 72, and the height is 22 + 10×2 = 42.
The same value is used for [Dotted drawing](../../../../appdemo2/src/view/wgtpages.cpp).
Applying the [04 Coordinate calculation](appdemo2-04.md) in the default 800×480 window looks like this:

| Rectangle | Upper left | Included x values | Included y values |
| --- | --- | --- | --- |
| Drawn small buttons | (413, 260) | 413~440 | 260~281 |
| Extended input area | (391, 250) | 391~462 | 250~291 |

[ExBox::contain()](../../../../libex2/extk/exgeomet.h) includes the left and top boundaries and excludes the right and bottom boundaries.
Therefore, `(400, 270)` is outside the button picture and inside the input area.
If you press at this point, `hit_count` increases by 1.

## 3. Keep the same input target during a drag

![The widget captures the pointer on press, applies the movement delta, and releases capture on release or cancellation.](img/appdemo2-05-03-drag.svg)

The window stores the widget (`getEntered()`) that the pointer has entered, the widget(`getPressed()`) that has started pressing, and the widget( `getCapture()`) that will continue to receive movement.
The [move handler](../../../../libex2/extk/exwproc.cpp) skips hit testing at the new coordinates when the widget with pointer capture is visible and is both the pressed widget and the one under the pointer.
If this condition breaks, release the capture and return to default navigation.

The [list view’s press handler](../../../../libex2/exux/exlistview.cpp) captures the pointer for the row and records the starting position.

```cpp
ExWindow* const window = getWindow();
if (window != nullptr) {
    window->setCapture(widget);
}
drag_y = cbinfo->exmsg->pt.y;
drag_offset = offset;
drag_moved = false;
```

| Target | How the app calculates the movement | On release or transition |
| --- | --- | --- |
| [Popup title](../../../../appdemo2/src/view/popupdrag.cpp) | Preserve the grab point within the title and keep the panel inside the window. | Release pointer capture. [ExDialog](../../../../libex2/exux/exdialog.cpp) also clears the pressed and entered states when the popup opens or closes. |
| [About page image](../../../../appdemo2/src/view/wgtpages.cpp) | Subtract the page origin and grab offset from the window coordinates, then call [setPos()](../../../../appdemo2/src/view/wgtpages.cpp). | End the drag on release or when [switching to another page](../../../../appdemo2/src/view/wndmain.cpp). |
| [List view row](../../../../libex2/exux/exlistview.cpp) | Subtract the current y from the initial y, divide by the row height, and add the result to the initial offset. | After a drag of at least one row, releasing over the same row leaves the selection unchanged. |
| [Scroll track](../../../../libex2/exux/exlistview.cpp) | Dragging preserves the point where you grabbed the thumb. Pressing the empty track centers the thumb on that point. | The widget releases pointer capture. Unless the drag was canceled, it applies any movement since the previous y coordinate. |
| [Down button](../../../../libex2/exux/exlistview.cpp) | Once the vertical movement reaches 4 pixels, stop the repeat timer and start dragging the thumb. | Keep the current scroll position when the drag ends. |

For example, if you receive `SYN_DROPPED` from the evdev input, [WatchGui::cancel_touch()](../../../../appdemo2/src/watch.cpp) initializes the touch state.
If the app has already delivered the press, it calls [CancelPtrEvent()](../../../../appdemo2/src/message.cpp) to send a release with coordinates `(-1, -1)` and the [`PTR_CANCELLED`](../../../../appdemo2/src/message.h) (`Ex_PtrCancelled`) flag.
Each drag handler releases pointer capture without moving the target to the cancellation coordinates.
On X11, changing focus alone cannot trigger this cancellation path. The [appdemo2 input handler](../../../../appdemo2/src/watch.cpp) leaves `FocusOut` and `UnmapNotify` untranslated. The [libex2 X11 example](../../../../libex2/extk/exapp.cpp) maps them to `WM_KILLFOCUS` and `WM_SHOWWINDOW`, respectively.
[ExWindow::setCapture()](../../../../libex2/extk/exwindow.h) sets the target for pointer input within the libex2 window.
There is no guarantee that the operating system will pass input outside the window to this window.

### Rows, selection, and focus in a list view

[WgtList](../../../../appdemo2/src/view/wgtlist.cpp) derives from [ExListView](../../../../libex2/exux/exlistview.cpp) and creates the seven visible rows.
If the first data index is 10, `row_0` displays the item at index 10 and `row_2` displays the item at index 12.
[setOffset()](../../../../libex2/exux/exlistview.cpp) clamps the first index to the valid range and requests a [row and track update](../../../../libex2/exux/exlistview.cpp).

[setSelect(int32)](../../../../libex2/exux/exlistview.cpp) selects the data index.
When the selection changes, `ExListView::CbSelect` reports the new index in `subtype`.
To distinguish this method from `ExWidget::setSelect(ExBox)` in the previous section, check the argument type and the receiving object.

When you turn the wheel, the [X11 event handler](../../../../appdemo2/src/watch.cpp) posts `WM_APP_LIST_WHEEL` with the window coordinates and the number of rows to scroll.
The [Windows input filter](../../../../appdemo2/src/view/wndmain.cpp) replaces `WM_MOUSEWHEEL` with this message only when the list view demo or user list view is open and the pointer is in that list view.
If the pointer is inside the list view, [onWheel() in the active modal dialog](../../../../appdemo2/src/view/wgtlistpopup.cpp) calls [ExListView::scrollBy()](../../../../libex2/exux/exlistview.cpp) to scroll three rows per wheel notch. The selection stays the same.
Coordinate transformation and event processing locations for both platforms are described in [Part 10](appdemo2-10.md).

## 4. Trace keyboard focus and modal input

![The window filter checks for an active modal dialog first. On the main screen it distinguishes moving focus from activating the focused widget.](img/appdemo2-05-04-focus.svg)

[WndMain::onFilter()](../../../../appdemo2/src/view/wndmain.cpp) finds the current modal with [ExDialog::active()](../../../../libex2/exux/exdialog.cpp).
While a modal popup is open, the popup defines the focus scope.
[ExFocusScope::dispatchKey()](../../../../libex2/extk/exfocus.cpp) sends key presses and releases to the focused widget first. If the widget leaves the event unhandled, dispatch continues up the parent chain to the root of the focus scope.
Any unhandled key press (`WM_KEYDOWN`) then goes to `onKeyDown()` in the active modal dialog or to the main window’s key handler.

| Input | Normal Screen | When you open the list view demo |
| --- | --- | --- |
| Tab / Shift+Tab | Move focus to the next/previous candidate. | Move between confirmation and cancellation. |
| Left and right keys | Move to the previous/next candidate. | Move between confirmation and cancellation. |
| Up and down arrow keys | Move to the previous/next candidate. | Move the data selection. |
| Home | Moves to the menu row of the current page. | Select the first data. |
| Enter / Space | Call the activation listener for the focus target. | Confirm or cancel the selection based on the focused button. |
| Esc | Remove the temporary input filter. If no filter is active, exit the app. | Close the list view popup and cancel the selection. |

On the normal screen, press Tab or the arrow keys, and [moveFocus()](../../../../appdemo2/src/view/wndmain.cpp) calls [ExFocusScope::move()](../../../../libex2/extk/exfocus.cpp).
A selectable widget is ineligible for focus if the widget or any ancestor is hidden or has `Ex_Ghost`, `Ex_Blocked`, or `Ex_Destroyed` set.
If you move forward from the last candidate, you return to the first candidate.
Home does not tour candidates, instead gives `giveFocus(menu.getPageItem(cur_page))` a focus directly on the menu line of the current page.
[giveFocus()](../../../../libex2/extk/exwindow.cpp) updates the focus flag and callback by comparing the old and new paths.

In [List view Demo](../../../../appdemo2/src/view/wgtlistpopup.cpp), you can change the item with the arrow keys with focus on the confirmation button.
[Each row](../../../../libex2/exux/exlistview.cpp) can be selected as a pointer, but does not display individual keyboard focus.
When you close the list view demo and the settings popup, [ExDialog](../../../../libex2/exux/exdialog.cpp) validates and restores the previous focus target.

## 5. Exercise · Compare input paths

Run `extk-1.2/appdemo2/` from the X11 terminal on Linux x86-64.
Open the default 800×480 window in the hands-on directory to save the results as PNG.

```sh
make CONF_X11=y -j"$(nproc)"
lab=$(mktemp -d ../out/events.XXXXXX) && (
    cd "$lab" && ../dbg/appdemo2_x11_x64_a.bin <<'EOF'
click 400 270
capture hit-once.png
widget PageWidgets/hit_target
widget focus PageWidgets/btn_inc
key enter
capture hit-twice.png
quit
EOF
)
printf '%s\n' "$lab"
```

1. Check that the number of touch areas in `hit-once.png` is 1 and the counter is 40. If the window size is different from the example, check the location of `PageWidgets` and `hit_target` with `enum`, and then recalculate the touch coordinates.
2. In `hit-twice.png`, the touch count is 2 and the counter is 41. When the button is activated by name, it fills in the central coordinates and passes only the final activation. This command cannot test the coordinate determination of the dotted margins.
3. Remove `key enter` and run it again in the new practice directory. `widget focus` does not change the counter.

| Command | Select Destination | Actions you can check |
| --- | --- | --- |
| `click x y` | Pointer Coordinates and `getSelectable()` | Pressing/Putting, Expanding Area Decision |
| `widget 경로` | `Ex_Selectable` scan within the active range | Final activation of the target |
| `widget focus 경로` | `Ex_FocusRender` scan within the active range | Moving focus |
| `key enter` | Checks open modal or normal screen focus in window filter | Enter action on that screen |

[Synthetic input](../../../../appdemo2/src/appdemo2.cpp) · [When commands by name are available](../../../../appdemo2/src/widgetcommand.cpp) · [Activation and focus handling](../../../../appdemo2/src/widgetcommand.cpp) · [Commands and input automation](appdemo2-09.md)

## Wrapping up

Pointer input, keyboard input, and widget commands all call the same activation listener. The code that updates the counter lives in one place.
A larger hit area makes small buttons easier to tap. Pointer capture keeps the drag going even after the pointer leaves the widget.
The next article traces a value change from the listener to the screen and explains how partial updates work.
Thank you for reading.

[Previous · Widget tree and layout](appdemo2-04.md) · [Contents](appdemo2-02.md#contents) · [Next · Drawing and partial updates](appdemo2-06.md)
