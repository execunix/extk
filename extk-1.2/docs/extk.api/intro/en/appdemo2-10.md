# [appdemo2-10] Special event handlers

[한국어](../appdemo2-10.md)

[All articles](README.md) · Article 27 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=27) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-10.html)

## Overview

In the list view demo, move the pointer over a row and scroll down one notch. The first visible row changes **from 01 to 04**.
X11 reports a button number, Windows reports a wheel delta, and the recording supplies a row count.
We’ll see how the app converts all three inputs to a single message type and decides **which widget handles the event**.

**Key points**

- Wheel input on X11 and Windows and scroll commands from a recording all produce a `WM_APP_LIST_WHEEL` message carrying the number of rows to scroll.
- The window filter forwards wheel messages only to the current modal dialog’s `onWheel()` handler. Widgets behind the dialog stay in place.
- Scrolling changes the first visible row (`offset`) and preserves the selected item (`select`).

## 1. Choose where to register an event handler

![X11 button events and recorded wheel events reach the same list view scrolling function.](img/appdemo2-10-01-wheel.svg)

| Compare | X11 | Recorded Input Playback |
| --- | --- | --- |
| Handler | [WatchGui::on_x11()](../../../../appdemo2/src/watch.cpp) | [InputRecording::onReplay()](../../../../appdemo2/src/inputrecording.cpp) |
| One notch up | Press `Button4` → −3 rows | `wheel` with `lParam` set to −3 |
| One notch down | Press `Button5` → +3 rows | `wheel` with `lParam` set to +3 |
| Coordinates | `XButtonEvent::x` and `y` | Recorded window coordinates |

On Windows, [WndMain::normalizeInput()](../../../../appdemo2/src/view/wndmain.cpp) calls `ScreenToClient()` to convert the screen coordinates in `WM_MOUSEWHEEL`
to window coordinates. The app accumulates wheel deltas only when the list view demo or the user list view is open as a modal popup and the pointer is inside it.
Inputs that do not reach a scale (`WHEEL_DELTA`) are treated as `Ex_Break`, so they do not reach the recording filter.
The recording filter receives +3 rows for each downward notch and −3 rows for each upward notch. A partial notch carries over to the next input for the same list view. Scrolling outside the list view or changing the modal dialog clears the previous remainder.

All three paths use `WM_APP_LIST_WHEEL`'s `pt` and `lParam`.

When connecting a new input, make sure that you can already separate it by a window message.
If the information disappears from the raw event, it is converted from the device callback registered with `ioAdd()`.
If the window message contains the required information, you can check it in the filter.

## 2. Create a separate wheel message on Linux with X11

### Register an application handler for the X11 connection

When [ExApp::initX11()](../../../../libex2/extk/exapp.cpp) prepares to connect to the X server, the app registers the event reader in one place.
[appdemo](../../../../appdemo/src/watch.cpp) uses the core’s [onXeventSample()](../../../refdoc/en/api/Global.md#onxeventsample).
After [registering the main window](../../../../appdemo2/src/appdemo2.cpp), appdemo2
connects its callback directly in [WatchGui::startX11Events()](../../../../appdemo2/src/watch.cpp).

```cpp
const int32 fd = ConnectionNumber(ExApp::x11.display);
if (!ioAdd(x11Handler, fd)) {
    dprint1("%s: cannot register X11 fd %d\n", _func_, fd);
    return false;
}
```

Call `on_x11(this, nullptr)` once after registration. Xlib may have buffered events during window creation without another read notification.
After [presenting the X11 display](../../../../appdemo2/src/lcdout.cpp), or when there is nothing to draw,
[drainBufferedX11Events()](../../../../appdemo2/src/watch.cpp) checks for pending messages and events buffered in Xlib.
If the queue fills up, `postX11()` retains the remaining messages from the current event. The handler retries them in order before reading another X11 event.

### Button numbers, presses, and releases

The [core handler](../../../../libex2/extk/exapp.cpp) distinguishes left, middle, and right mouse buttons and vertical and horizontal wheel events.
For the vertical wheel, each notch sends ±120 in the high 16 bits of `wParam` in `WM_MOUSEWHEEL`.
The list view demo converts each notch into three rows and sends the result to the modal dialog.
The [appdemo2 handler](../../../../appdemo2/src/watch.cpp) sends left-button messages only for `Button1`.
It runs the following code on a **press** of `Button4` or `Button5`.

```cpp
const int64 rows = event.xbutton.button == Button4 ? -3LL : 3LL;
ExMsg message(window, WM_APP_LIST_WHEEL, 0U, rows);
message.pt = ExPoint(event.xbutton.x, event.xbutton.y);
postX11(message);
```

The handler ignores wheel button releases so each notch counts only once.
[WM_APP_LIST_WHEEL](../../../../appdemo2/src/message.h) stores window-relative coordinates in `pt` and the signed row count in `lParam`.
When [WndMain::onFilter()](../../../../appdemo2/src/view/wndmain.cpp) receives this message, it passes it to the current modal and returns `Ex_Break`.

## 3. Receive wheel messages in the window filter

[WndMain::onFilter()](../../../../appdemo2/src/view/wndmain.cpp) finds the current modal with `ExDialog::active(*window)`.

```cpp
if (em->message == WM_APP_LIST_WHEEL) {
    if (modal != nullptr) {
        (void)modal->onWheel(*em);
    }
    return Ex_Break;
}
```

The filter calls `onWheel()` only when a modal dialog is active. The filter consumes the wheel message, so widgets behind the dialog never receive it.

## 4. Which widget scrolls and which handler consumes the event?

In the [list view demo](../../../../appdemo2/src/view/wgtlistpopup.cpp), [WgtList::onWheel()](../../../../appdemo2/src/view/wgtlist.cpp) checks the pointer position with `calcRect().contain(message.pt)`.
The [user list view](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) also checks that it is visible and enabled.
Both popups scroll the list with [ExListView::scrollBy()](../../../../libex2/exux/exlistview.cpp).

The table shows what happens when `WM_APP_LIST_WHEEL` reaches the window filter. On Windows, if you turn the wheel outside the list view, `normalizeInput()` skips the conversion and the modal dialog’s `onWheel()` does not run.

| Situation | Change Screen | Modal `onWheel()` Results |
| --- | --- | --- |
| list view A scale from top to bottom of the demo's row | Move up to 3 rows down within the range | `true` |
| list view Above the title of the demo popup or the confirmation button | No movement | `false` |
| Above the title or save button of the active user list view popup | No movement | `true` |
| The editor is open above the user list view | Keep scrolling position of the back list view | Only call the editor. |
| No modals displayed | No movement | No calls. |

### Change the first visible row and keep the selection

The list view demo has [36 items](../../../../appdemo2/src/res.cpp) and the screen shows [Seven rows](../../../../appdemo2/src/view/wgtlist.cpp).
The index of the first data to be displayed is `offset` and the index of the item selected by the user is `select`.
`maxOffset()` is calculated as `max(0, 항목 수 − 가시 행 수)`, so the range of this example is 0 to 29.

| Currently `offset` | Wheel Request | Number of reflected rows | Result | Visible Item Number |
| --- | --- | --- | --- | --- |
| 0 | Line 3 | 0 | 0 | 01~07 |
| 0 | 3 rows down | +3 | 3 | 04~10 |
| 28 | 3 rows down | +1 | 29 | 30~36 |

[setOffset()](../../../../libex2/exux/exlistview.cpp) calls [updateRows()](../../../../libex2/exux/exlistview.cpp) only when the value changes.
Reuse the seven rows widget, and set the data index of each row to `offset + 행 번호`. The line number starts at 0.
Request `damage()` for rows and scroll tracks and reflect it in the following drawing.
If you roll the wheel, the `select` does not change, and the [Select Change Notifications](../../../../libex2/exux/exlistview.cpp) does not.

## 5. Exercise · Verify wheel behavior

### Check the result on screen

In the X11 session on Linux x86-64, navigate to `extk-1.2/appdemo2/` and run the following command:

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

Press [F4](../../../../appdemo2/src/view/wndmain.cpp) in the app or send the `list` command. The screen below is 800×480 window
An example of applying night skins and Korean. In English settings, the item number and the amount of movement are the same.

![The list view initially shows rows 01 System information through 07 Time zone selection with no item selected.](../img/appdemo2-10-02-list-before.png)

On the first screen is `offset=0` and `select=-1`. The scroll handle on the right is at the top of the track.
In the list view, place the pointer on the line with the letter and roll the scale down.

![After one notch down, rows 04 Screen rotation through 10 Wired LAN address are visible. No item is selected.](../img/appdemo2-10-03-list-after.png)

The first row changes to **04 Rotate Screen** and the scroll handle moves down. The guideline is still **36 items, no selection**.
Now move the pointer over the title to roll the wheel. The first row stays at 04. If you scroll up in the list view again, you will return to 01.

### Replay input without a mouse on Linux with X11

The following example starts with the default size 800×480 in the new practice directory.
The first input is `VK_F4` [Decimal value 115](../../../../libex2/extk/exmessage.h), the second input is 720 ms
Window coordinates `(360, 200)` to `wheel` to move 3 rows down.

```sh
(
    run_dir=$(mktemp -d ./wheel-run.XXXXXX) || exit 1
    cd "$run_dir" || exit 1
    cat > wheel.inputs <<'EVENTS'
appdemo2-input-v1
0 key_down 115 0 0 0 0
720 wheel 0 3 360 200 0
EVENTS
    printf '%s\n' 'dp msg 0' 'dp cbtrk 0' 'dp evt 0' |
        ../../out/dbg/appdemo2_x11_x64_a.bin --replay wheel.inputs
)
```

When you finish playing, check the first row and the next log in the list view. Prefixes such as time and thread names have been omitted.

```text
message: WM_APP_LIST_WHEEL (0x8002) wParam=0x0 lParam=0x3
setOffset: off=3 clamped=3 cur=0 max=29
```

`lParam=0x3` is a request to move three rows down. `cur=0`, identified by the debug build as `dp evt 0`, is an offset before moving, and `clamped=3` is an offset after moving. Make sure that the first row on the screen has changed to 04.
Press Esc twice to close the list view popup and then the app.

During playback, the [playback timer](../../../../appdemo2/src/inputrecording.cpp) posts the converted `WM_APP_LIST_WHEEL` message directly.
To verify the button number conversion of the X11, proceed with the actual mouse exercises above.

### Locate each processing step in the log

| Point to check | Command | Expected result |
| --- | --- | --- |
| App-only message delivery on X11 | `dp msg 0` | `WM_APP_LIST_WHEEL` and `lParam=0x3` at one scale down |
| Wheel handler calls for window filters and list view demos | `dp cbtrk 0` | `WndMain::onFilter` and `WgtListPopup::onWheel` show `WM_APP_LIST_WHEEL`. |

refer to [How to send commands and set logs](appdemo2-09.md) to check the existing values with `dp` before using and restore them after practice.

## 6. Handle window resizing and exposure

If you drag the edge of the window from X11, several size notices can arrive in a short time.
[WatchGui::on_x11()](../../../../appdemo2/src/watch.cpp) judges the last notice in `ConfigureNotify` and `Expose` in different ways.

| Waiting X11 notification | Message to the Window |
| --- | --- |
| `ConfigureNotify` in the same window runs in 800×480, 840×500, and 900×540 order. | `XPeekEvent()` checks for the following notices, and pulls out only the size of the same window. Send the last size 900×540 to the `WM_SIZE`'s `sz`. |
| A different event type or a notification for another window arrives between 800×480 and 900×540. | End the group at the first size and send `WM_SIZE`. Process the second resize notification separately when its turn comes. |
| `Expose`'s `count` comes in 2, 1, 0. | Send `WM_PAINT` only in the last notice `count == 0`. |

[X11 Window Configuration Filter](../../../../appdemo2/src/watch.cpp) sets the size notification mask and minimum size hint 640×360 in `WM_CREATE`, then removes itself with `Ex_Remove`.
In the last notice, if the width or height is less than the minimum value, `WM_SIZE` will not be sent and will only increase the insufficient axis to `XResizeWindow()`.
For example, at 620×480 the app requests 640×480. It skips the request if the previous request specified the same size.
If you receive a notice that meets the minimum size, delete the previous request and pass the actual size.

Part 04 explains how the app [replaces buffers and lays out widgets again](appdemo2-04.md#resizing-on-each-platform) after receiving `WM_SIZE`. Part 06 explains how the app [resends the frame](appdemo2-06.md#what-happens-when-a-window-is-exposed-or-resized) after receiving `WM_PAINT`.

## 7. Recover from missing touch reports on Linux fb0

![SYN_REPORT applies the evdev axis values and contact state. After SYN_DROPPED, the app cancels the press and reads the axes again.](img/appdemo2-10-04-touch.svg)

Touch devices can report only changed axes. The moment you take your thumb off, the coordinates may not come.
[WatchGui::on_ev2dev()](../../../../appdemo2/src/watch.cpp) keeps coordinates and contact status across multiple readings.
Compare this to the last reported status in `SYN_REPORT`.

| the Event Received | The value to store or compare | Actions to pass to GUI |
| --- | --- | --- |
| `EV_ABS` | Update the `touch_pos.x` or `touch_pos.y` of the current axis. | Wait for the next watch. |
| `BTN_TOUCH` | Update `touch_down`. | Wait for the next watch. |
| `SYN_REPORT` Touch Switch | Compare `touch_down` and `reported_touch_down`. | `WM_LBUTTONDOWN` or `WM_LBUTTONUP` |
| Only the coordinates in `SYN_REPORT` | Compare with the last reported coordinates. | `WM_MOUSEMOVE` |
| `SYN_DROPPED` | Cancel the forwarded push and set `touch_sync_lost`. | If necessary, a cancellation flag is inserted |
| First `SYN_REPORT` during synchronization recovery | Reread the two axes and, if successful, update the reference coordinates. | Waiting for a new push |

During [device initialization](../../../../appdemo2/src/watch.cpp), the app checks `ABS_X` and `ABS_Y` first. If needed, it uses `ABS_MT_POSITION_X` and `ABS_MT_POSITION_Y`.
This example tracks one coordinate and one contact state.
[EmitTouchEvent()](../../../../appdemo2/src/message.cpp) calls `TouchCalib()` to convert physical coordinates to logical coordinates for the current rotation, then sends the event with motion coalescing disabled.

The [cancellation function](../../../../appdemo2/src/message.cpp) sends the following out-of-bounds coordinates and flags together.

```cpp
ExMsg em(None, WM_LBUTTONUP);
em.pt.set(-1, -1);
em.flag = PTR_CANCELLED;
return queue_pointer_event(em, false);
```

The [default button handler](../../../../libex2/extk/exwproc.cpp) clears the repeat timer and pressed state. If the `Ex_PtrCancelled` flag corresponding to `PTR_CANCELLED` is set, the handler skips final activation.
[Popup Drag](../../../../appdemo2/src/view/popupdrag.cpp) looks at `PTR_CANCELLED` and releases the capture without moving the panel to its coordinates.
If the device disconnects, the app [cancels the current touch](../../../../appdemo2/src/watch.cpp) and stops monitoring the device.

## 8. Why synthetic Tab and Space need different handling

When you send `key shift+tab` with a command, the actual Shift key may not be pressed.
[Issue a synthetic key](../../../../appdemo2/src/appdemo2.cpp) and [Window Key Filter](../../../../appdemo2/src/view/wndmain.cpp)
Distinguish between the physical key and the script's auxiliary key state.
On Linux, the synthetic key is sent to `WM_KEYDOWN`. Windows `WM_APP_KEYDOWN`
Change priority 0 from `normalizeInput()` to `WM_KEYDOWN`. This keeps the Shift state specified by the script.

| Input | Message |
| --- | --- |
| `key shift+tab` | Put `KEY_MOD_SHIFT` in `WM_KEYDOWN`'s `lParam`. |
| `key space` | Sends a space `WM_CHAR` one more time after `WM_KEYDOWN`. |
| Shift + Tab | X11 checks `ShiftMask` and `XK_ISO_Left_Tab`, and Windows checks `GetKeyState(VK_SHIFT)`. |

When editing a name, the name field must have a focus to enter a space. If the button has focus, [Editor](../../../../appdemo2/src/view/wgtuseredit.cpp) turns the key on [ExDialog::onKeyDown()](../../../../libex2/exux/exdialog.cpp) to activate the button.
When focus is changed with the button action, [Window Filters](../../../../appdemo2/src/view/wndmain.cpp) compares `spaceOwner` with the current focus when pressing the key, so that the following spaces do not enter the new field.

When you add a handler, check **the input coordinate system**, **the values in the message**, and **the flags the handler returns**.
Even if the screen does not move, the return value and the log show whether the handler consumed the event.

## Wrapping up

Converting wheel movement to a row count at the input stage lets the list view use one scroll handler for X11, Windows, and replayed input.
Check the first visible row and the selected item separately to verify that scrolling preserves the selection.
The next article shows how to verify the behavior covered in this series and measure its performance.
Thank you for reading.

[Previous · Commands and input automation](appdemo2-09.md) · [Contents](appdemo2-02.md#contents) · [Next · Testing behavior and analyzing performance](appdemo2-11.md)
