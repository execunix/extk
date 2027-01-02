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
If the accumulated delta is less than one notch (`WHEEL_DELTA`) in magnitude, the handler returns `Ex_Break` before the recording filter runs.
The recording filter receives +3 rows for each downward notch and −3 rows for each upward notch. A partial notch carries over to the next input for the same list view. Scrolling outside the list view or changing the modal dialog clears the previous remainder.

All three paths use `WM_APP_LIST_WHEEL`'s `pt` and `lParam`.

When adding an input source, first check whether the window message already identifies the event.
If converting the raw event would discard information you need, handle the conversion in the device callback registered with `ioAdd()`.
If the window message retains the necessary information, inspect it in a filter.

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

| Pointer position or dialog state | Effect on the list | Modal `onWheel()` result |
| --- | --- | --- |
| One wheel notch down over a row in the list view demo | Scroll down by up to three rows. | `true` |
| Over the title or OK button in the list view demo | No scrolling | `false` |
| Over the title or Save button in the active user list view | No scrolling | `true` |
| The editor is open over the user list view. | The underlying list keeps its position. | Only the editor receives the call. |
| No active modal dialog | No scrolling | No call |

### Change the first visible row and keep the selection

The demo displays [seven rows](../../../../appdemo2/src/view/wgtlist.cpp) at a time from a list of [36 items](../../../../appdemo2/src/res.cpp).
`offset` is the index of the first visible item. `select` is the index of the selected item.
`maxOffset()` returns `max(0, item count − visible row count)`, so `offset` ranges from 0 to 29 in this example.

| Initial `offset` | Requested scroll | Actual change in rows | Final `offset` | Visible items |
| --- | --- | --- | --- | --- |
| 0 | 3 rows up | 0 | 0 | 01–07 |
| 0 | 3 rows down | +3 | 3 | 04–10 |
| 28 | 3 rows down | +1 | 29 | 30–36 |

[setOffset()](../../../../libex2/exux/exlistview.cpp) calls [updateRows()](../../../../libex2/exux/exlistview.cpp) only when the value changes.
The list reuses the same seven row widgets. The item index for each row is `offset + row number`, with row numbers starting at 0.
The list calls `damage()` on the rows and scroll track to update them on the next draw.
Scrolling leaves `select` unchanged and sends no [selection change notification](../../../../libex2/exux/exlistview.cpp).

## 5. Exercise · Verify wheel behavior

### Check the result on screen

In the X11 session on Linux x86-64, navigate to `extk-1.2/appdemo2/` and run the following command:

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

Press [F4](../../../../appdemo2/src/view/wndmain.cpp) in the app or send the `list` command. The screenshots show an 800×480 window
with the night skin and Korean labels. The item numbers and scroll distance are the same in English.

![The list view initially shows rows 01 System information through 07 Time zone selection with no item selected.](../img/appdemo2-10-02-list-before.png)

Initially, `offset=0` and `select=-1`. The scroll thumb is at the top of the track on the right.
Move the pointer over the text in a list view row and scroll down one notch.

![After one notch down, rows 04 Screen rotation through 10 Wired LAN address are visible. No item is selected.](../img/appdemo2-10-03-list-after.png)

The first row changes to **04 Screen rotation**, and the scroll thumb moves down. The status line still reads **36 items, none selected**.
Move the pointer over the title and turn the wheel. The first row stays at 04. Move the pointer back over the list view and scroll up one notch to return to 01.

### Replay input without a mouse on Linux with X11

This example starts the app at the default size of 800×480 in a fresh working directory.
The first event sends `VK_F4` ([decimal 115](../../../../libex2/extk/exmessage.h)). After 720 ms,
a `wheel` event at window coordinates `(360, 200)` scrolls down three rows.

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

After playback, check the first visible row and compare the log with the example below. The example omits timestamps and thread names.

```text
message: WM_APP_LIST_WHEEL (0x8002) wParam=0x0 lParam=0x3
setOffset: off=3 clamped=3 cur=0 max=29
```

`lParam=0x3` requests a scroll of three rows down. In a debug build with `dp evt 0`, `cur=0` shows the previous offset and `clamped=3` the new offset. Check that the first visible row is now 04.
Press Esc twice to close the list view popup and then the app.

During playback, the [playback timer](../../../../appdemo2/src/inputrecording.cpp) posts the converted `WM_APP_LIST_WHEEL` message directly.
Use a physical mouse as in the first exercise to test how X11 button numbers are converted.

### Locate each processing step in the log

| Point to check | Command | Expected result |
| --- | --- | --- |
| App-only message delivery on X11 | `dp msg 0` | `WM_APP_LIST_WHEEL` and `lParam=0x3` after one wheel notch down |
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

You can send Shift+Tab with `key shift+tab` even when the physical Shift key is up.
The [`key` command handler](../../../../appdemo2/src/appdemo2.cpp#L336-L345) stores the Shift state specified by the script in `lParam`.
It sends `WM_KEYDOWN` on Linux and `WM_APP_KEYDOWN` on Windows.
On Windows, the app [registers the `normalizeInput()` filter at priority 0](../../../../appdemo2/src/view/wndmain.cpp#L812-L814).
[The filter](../../../../appdemo2/src/view/wndmain.cpp#L401-L408) converts `WM_APP_KEYDOWN` to `WM_KEYDOWN` and preserves the Shift state in `lParam`.

| Input | Message |
| --- | --- |
| `key shift+tab` | The `lParam` field of `WM_KEYDOWN` contains `KEY_MOD_SHIFT`. |
| `key space` | A `WM_CHAR` message carrying a space follows `WM_KEYDOWN`. |
| Physical Shift+Tab | The app checks `ShiftMask` and `XK_ISO_Left_Tab` on X11 and `GetKeyState(VK_SHIFT)` on Windows. |

The name field must have focus to accept a space. If a button has focus, the [editor](../../../../appdemo2/src/view/wgtuseredit.cpp) passes the key to [ExDialog::onKeyDown()](../../../../libex2/exux/exdialog.cpp) to activate the button.
When the space character arrives, the [window filter](../../../../appdemo2/src/view/wndmain.cpp) compares the widget that had focus at keydown (`spaceOwner`) with the widget that now has focus. If the button moved focus, the filter keeps the space out of the new field.

When you add a handler, check **the input coordinate system**, **the values in the message**, and **the flags the handler returns**.
Even if the screen does not move, the return value and the log show whether the handler consumed the event.

## Wrapping up

Converting wheel movement to a row count at the input stage lets the list view use one scroll handler for X11, Windows, and replayed input.
Check the first visible row and the selected item separately to verify that scrolling preserves the selection.
The next article shows how to verify the behavior covered in this series and measure its performance.
Thank you for reading.

[Previous · Commands and input automation](appdemo2-09.md) · [Contents](appdemo2-02.md#contents) · [Next · Testing behavior and analyzing performance](appdemo2-11.md)
