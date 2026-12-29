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

Each button copies the `activate`'s call target to different slots in [Fixed pool](../../../../appdemo2/src/watch.h), so the registration of each button remains even after the initialization function is over.
If the registration fails, `init()` returns `false`.
The last argument `Ex_CbActivate` determines which listener list libex2 will find.
In the function called, `widget` tells **Which button?**, `cbinfo->type` tells **What stage?**.
If the same name, `Ex_CbActivate`, enters `type`, then that is the final activation.

![The default first repeat fires 250 ms after the press. Further repeats occur every 100 ms. The release activates the button only if the activation conditions hold.](img/appdemo2-05-01-button.svg)

Pressing for 480 ms, as shown, repeats three times over 250 ms, 350 ms, 450 ms in the default cycle.
Place it on the same button and the final activation will follow.

Pointer messages that pass through the window filter are handled by [ProcWndEvent()](../../../../libex2/extk/exwproc.cpp).
Even a short click can result in entry, push, release, and final activation.
specify at which stage you want to run the code before entering a value change.

| Callback `type` | Trigger | What the listener should do |
| --- | --- | --- |
| `Ex_CbPtrEnter`, `Ex_CbPtrLeave` | The widget pointed to by the pointer is different. | Change the indications for entry and exit. |
| `Ex_CbButPress` | The target is selected at the click coordinates. | Save the drag start coordinates or start the capture. |
| `Ex_CbPtrMove` | The pointer moves and the target is set. | Checks the capture and calculates the amount of movement. |
| `Ex_CbButRepeat` | The timer expires and then the widget and the entry widget are the same. | Use the number of iterations and widget state of `subtype`. |
| `Ex_CbButRelease` | Press and release the button while the target remains. | Finish the move and release the capture. |
| `Ex_CbActivate` | The target of the set point is the same as the first clicked widget, and the push was not canceled. The keyboard and name commands also call this step. | Click to execute the action. |

### How many times does a long press change the value?

[Push Handler](../../../../libex2/extk/exwproc.cpp) starts the iteration timer when the target is kept in the push callback.
[Default delay time](../../../../libex2/extk/exapp.cpp) is 250 ms until the first iteration, then 100 ms after.
The actual time of the call depends on how long it takes to process and draw different messages.

[Repeated callback](../../../../libex2/extk/exwindow.cpp) adds the number of iterations starting with 1 to `subtype`.
[Set Handler](../../../../libex2/extk/exwproc.cpp) stops the timer, then passes the release to the widget, then finds the target again at the set coordinates.
If it continues until final activation, the number of iterations will enter `subtype`.

| Example | Repeat Callback | When the same button is activated, | 3 repetitions. |
| --- | --- | --- | --- |
| Counter `+` | 1 Increase | 1 Increase | 40 → 44 |
| Scroll Down button in list view | Move to Line 1 | Move 1 line only on `subtype == 0` | Move to Line 3 |
| Toggle button | Ignore | Switch once | Switch once |

The above example shows if the value or scroll does not reach the upper limit and does not drag the button below.
Compare [Counter Handling](../../../../appdemo2/src/view/wgtpages.cpp) and [list view Scroll button processing](../../../../libex2/exux/exlistview.cpp).
The list view prevents you from moving one row further after auto-repeat with the following conditions:

```cpp
const bool step = (((cbinfo->type == Ex_CbActivate) && (cbinfo->subtype == 0U)) ||
                   (cbinfo->type == Ex_CbButRepeat));
```

### Message lifetime in repeat callbacks

[Push Handler](../../../../libex2/extk/exwproc.cpp) copies the message to the window that iterative timer will use.
[onRepeatBut()](../../../../libex2/extk/exwindow.cpp) passes the local variable copied from this value to `cbinfo->exmsg` in `Ex_CbButRepeat`.
You can read the coordinates in the callback. If necessary, copy the `ExPoint` value separately.

## 2. Extend the hit area beyond the visible button

[WgtButton::init()](../../../../appdemo2/src/view/wgtbutton.cpp) initializes the button with [ExButton::init()](../../../../libex2/exux/exbutton.cpp) and registers the app's drawing function.
When you select pointers, when you search with Tab, when you focus with the command, each check is different.

| Status | When looking for a pointer | When you move to Tab on the normal screen |
| --- | --- | --- |
| `Ex_Selectable` | If the coordinates are correct, it can be the target. | Flag required for the candidate. |
| `Ex_AutoHighlight` | Only this flag participates in the coordinate determination. Ask for permission to enter and leave. | This flag does not apply. |
| `Ex_FocusRender` | Not used for coordinate judgment. | Redraw when focus changes. |
| `Ex_Ghost` | The input can be up to the listener, so check whether it is active before the action. | Except for the nomination. |
| `Ex_Blocked` | If the target widget or ancestor is blocked, it ends without a target. | Skip that branch. |

[getSelectable()](../../../../libex2/extk/exwidget.cpp) skips hidden branches by navigating from the front of the screen.
If the parent-clipped `extent` is nonempty, the default [isSelectable()](../../../../libex2/extk/exwidget.h) checks the [rectangle extended by the four margins](../../../../libex2/extk/exwidget.h).
You can see how to handle inactive buttons in [Check isEnabled() for initialization buttons](../../../../appdemo2/src/view/wgtpages.cpp).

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
[Mobile Handler](../../../../libex2/extk/exwproc.cpp) skips the process of finding another widget in the new coordinate if the capture target is shown and is the same as the push/entry target.
If this condition breaks, release the capture and return to default navigation.

[list view Push processing of rows](../../../../libex2/exux/exlistview.cpp) captures the rows and records the starting position.

```cpp
ExWindow* const window = getWindow();
if (window != nullptr) {
    window->setCapture(widget);
}
drag_y = cbinfo->exmsg->pt.y;
drag_offset = offset;
drag_moved = false;
```

| Target | Move Calculation | Displace or Convert Processing |
| --- | --- | --- |
| [Popup Title](../../../../appdemo2/src/view/popupdrag.cpp) | Keeps the opponent position in the title and restricts the panel to the window. | When you release the button, release the capture. When you open and close popup, [ExDialog](../../../../libex2/exux/exdialog.cpp) also clears pressing and entering. |
| [Info Page Images](../../../../appdemo2/src/view/wgtpages.cpp) | Move to [setPos()](../../../../appdemo2/src/view/wgtpages.cpp), subtracting the page origin and position from the window coordinates. | Set it to [Switch to another page](../../../../appdemo2/src/view/wndmain.cpp). |
| [List of views](../../../../libex2/exux/exlistview.cpp) | Subtract the current y from the start y and add the value divided by the row height to the start offset. | If you drag more than one row, you don't make a new choice if you place it on the same row. |
| [Scroll track](../../../../libex2/exux/exlistview.cpp) | Dragging preserves the point where you grabbed the thumb. Pressing the empty track centers the thumb on that point. | The widget releases pointer capture. Unless the drag was canceled, it applies any movement since the previous y coordinate. |
| [Bottom Button](../../../../libex2/exux/exlistview.cpp) | When the vertical shift reaches 4 pixels, turn the iteration timer off and switch to the handle shift. | Do not move one more row when the drag ends. |

For example, if you receive `SYN_DROPPED` from the evdev input, [WatchGui::cancel_touch()](../../../../appdemo2/src/watch.cpp) initializes the touch state.
If the app has already delivered the press, it calls [CancelPtrEvent()](../../../../appdemo2/src/message.cpp) to send a release with coordinates `(-1, -1)` and the [`PTR_CANCELLED`](../../../../appdemo2/src/message.h) (`Ex_PtrCancelled`) flag.
Each drag handler skips the move to the cancel coordinates and cleans up the capture.
On X11, changing focus alone cannot trigger this cancellation path. The [appdemo2 input handler](../../../../appdemo2/src/watch.cpp) leaves `FocusOut` and `UnmapNotify` untranslated. The [libex2 X11 example](../../../../libex2/extk/exapp.cpp) maps them to `WM_KILLFOCUS` and `WM_SHOWWINDOW`, respectively.
[ExWindow::setCapture()](../../../../libex2/extk/exwindow.h) specifies the target pointer inside the libex2 window.
There is no guarantee that the operating system will pass input outside the window to this window.

### Rows, selection, and focus in a list view

[WgtList](../../../../appdemo2/src/view/wgtlist.cpp) inherits [ExListView](../../../../libex2/exux/exlistview.cpp) and creates the seven rows that you see on the screen.
If the first data index is 10, `row_0` will display 10 data and `row_2` will display 12 data.
[setOffset()](../../../../libex2/exux/exlistview.cpp) limits the first index to the range and then requests [Update Lines and Tracks](../../../../libex2/exux/exlistview.cpp).

[setSelect(int32)](../../../../libex2/exux/exlistview.cpp) selects the data index.
If the selection changes, a new index is added to `ExListView::CbSelect`'s `subtype`.
Since the name of the `ExWidget::setSelect(ExBox)` in the previous section is the same, check the type of argument and the receiving object together.

When the [X11 event handler](../../../../appdemo2/src/watch.cpp) rolls the wheel, it posts the `WM_APP_LIST_WHEEL` with the window coordinates and the number of rows to move.
[Windows Input Filters](../../../../appdemo2/src/view/wndmain.cpp) replaces `WM_MOUSEWHEEL` with this message only when the list view demo or user list view is open and the pointer is in that list view.
[Currently onWheel()](../../../../appdemo2/src/view/wgtlistpopup.cpp) moves the display range by three rows per scale to [ExListView::scrollBy()](../../../../libex2/exux/exlistview.cpp) when the pointer is in the list view. The choice remains.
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
| Esc | Turn off the temporary input filter. If there are no filters, exit. | Close the list view popup and uncheck it. |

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

[Composite Input](../../../../appdemo2/src/appdemo2.cpp) · [Terms of use for name commands](../../../../appdemo2/src/widgetcommand.cpp) · [Activation and focus branching](../../../../appdemo2/src/widgetcommand.cpp) · [Commands and input automation](appdemo2-09.md)

## Wrapping up

Pointer input, keyboard input, and widget commands all call the same activation listener. The code that updates the counter lives in one place.
A larger hit area makes small buttons easier to tap. Pointer capture keeps the drag going even after the pointer leaves the widget.
The next article traces a value change from the listener to the screen and explains how partial updates work.
Thank you for reading.

[Previous · Widget tree and layout](appdemo2-04.md) · [Contents](appdemo2-02.md#contents) · [Next · Drawing and partial updates](appdemo2-06.md)
