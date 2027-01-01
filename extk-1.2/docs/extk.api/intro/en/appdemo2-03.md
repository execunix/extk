# [appdemo2-03] Program startup and input messages

[한국어](../appdemo2-03.md)

[All articles](README.md) · Article 20 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=20) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-12-app-examples.html)

## Overview

Press **F4** to open the list view demo. The clock in the title bar keeps ticking while the popup is open.
Press **Esc** once to close the list view popup, then again to exit the app.
These steps show how a command read on the main thread and a keystroke received on the GUI thread can open the same popup.

**Key points**

- The `key f4` command read by the Main Watch and a physical F4 keystroke reach the same window filter on the GUI thread. Both open the list view demo.
- A nested loop runs on the GUI thread while the modal popup is open, so the clock keeps updating.
- X11 events, evdev touch input, and synthetic input all pass through the libex2 message queue to the same window filter.

## 1. Trace input on the opening screen

### Run on X11 under Linux

From the Linux x86-64 terminal that can connect to the X server, go to `extk-1.2/appdemo2/` and launch it.
If you specify `CONF_X11=y`, `libexux` and `libex2` will also build with the same output method.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

| Step | Controls | Expected result | Function to verify |
| --- | --- | --- | --- |
| 1 | Start the app. | The Widgets page appears and the first menu item receives focus. | [WndMain::start](../../../../appdemo2/src/view/wndmain.cpp) |
| 2 | Press F4. | The list view popup opens and the confirmation button receives focus. | [WndMain::onFilter](../../../../appdemo2/src/view/wndmain.cpp) |
| 3 | Wait for 2 seconds. | The clock keeps updating while the popup is open. | [WndMain::onClock](../../../../appdemo2/src/view/wndmain.cpp) |
| 4 | Press Esc once. | The popup closes and focus returns to the previous widget. | [WgtListPopup::askModal](../../../../appdemo2/src/view/wgtlistpopup.cpp) |
| 5 | On the main screen, press Esc. | The app closes and returns to the terminal. | [End request](../../../../appdemo2/src/view/wndmain.cpp) |

### Run the same test on other platforms

The Linux fb0 build accepts touch input and commands. On devices without a keyboard,
you can send `key f4` and `key esc` as described in [Commands and input automation](appdemo2-09.md).

## 2. Set up command input on the main thread and create the window on the GUI thread

![The main thread loads settings and resources. The GUI thread displays the window. On shutdown, the main thread joins the GUI thread and releases resources.](img/appdemo2-03-01-lifecycle.svg)

Both [`WatchApp` and `WatchGui`](../../../../appdemo2/src/watch.h) inherit from `ExWatch`.
[`main()` on Linux and `WinMain()` on Windows](../../../../appdemo2/src/appdemo2.cpp) pass `&gWatchApp` to `ExApp::init()`.
[ExModule::init()](../../../../libex2/excu/exmodule.cpp) associates the Main Watch with the main thread.
While [ExApp::runGui()](../../../../libex2/extk/exapp.cpp) is running, `exWatchMain` points to `gWatchApp` and `exWatchDisp` and `exWatchLast` to `gWatchGui`.
The main thread reads standard input and the command FIFO or pipe. The GUI thread handles commands and screen input in `ExMainLoop()`.

[App entry point](../../../../appdemo2/src/appdemo2.cpp) · [Device initialization](../../../../appdemo2/src/watch.cpp)

### Which resources does each stage prepare?

| Step | Call | Ready Status |
| --- | --- | --- |
| 1 | [`InputRecording::prepare()`](../../../../appdemo2/src/inputrecording.cpp) → `gWatchApp.runApp()` | The main thread copies the recording path to `gWatchGui.recording` or reads and checks the playback file. If the preparation fails, `runApp()` is not called. |
| 2 | `init(16U, 0U)` → `initEnv()` → `initRes()` → [`WatchApp::startup()`](../../../../appdemo2/src/watch.cpp) | In the main thread, initialize Main Watch, load the settings and resources, and register callback and timer to monitor command input. |
| 3 | `ExApp::runGui()` → `gWatchGui.runGui()` | Prepare the device from GUI thread to [`WatchGui::startup()`](../../../../appdemo2/src/watch.cpp) and register the command callback with `cmdline_callback_list.add()`. |
| 4 | `gLcdOut.init()` → `beginEnvSession()` | Prepare the output path and update the configuration comparison criteria recorded in `initEnv()` to reflect the readings from the device. |
| 5 | `run_window()` → `window.start(gWatchApp)` | Connect the output callback with the filter and create the main window, widget canvas, and widget tree. Register the display timer for `WndMain` to Main Watch. |
| 6 | `ExApp::mainWnd = &window` | The main window becomes the target of subsequent messages. On X11 the app starts monitoring the connection. On all platforms the app starts recording or replaying input if requested. |
| 7 | `window.flush()` → `ExMainLoop()` | Draw the first frame and then process the message and timer. |

`init(16U, 0U)`'s second argument `0U`, which is called from `WatchApp::runApp()`, means it is currently running on thread. Call `ExApp::runGui()` with Main Watch's lock unlocked.
`ExApp::runGui()` initializes `gWatchGui` and runs the entry lambda on the GUI thread with its watch lock held. The lambda calls `gWatchGui.runGui()`. Each watch releases its own lock while waiting for I/O and reacquires it when the wait ends.

[Reset app](../../../../appdemo2/src/appdemo2.cpp) · [ExWatch::init](../../../../libex2/excu/exwatch.cpp) · [Lock and Wake](../../../../libex2/excu/exwatch.h)

### The widget canvas and the output device

Regardless of the environment, [WndMain::start()](../../../../appdemo2/src/view/wndmain.cpp) creates a widget to draw `ExCanvas`.
The way that canvas pixels are exported to the screen varies from environment to environment.

| Environment | `WatchGui::startup()`'s Work | Display with `LcdOut` |
| --- | --- | --- |
| Linux X11 | Connect to the X server and set the minimum window size to 640×360. | Bind a Cairo surface or `ExglPresenter` to the [`XImage` pixel buffer](../../../../appdemo2/src/lcdout.cpp) and transfer the pixels with `XPutImage()`. |
| Windows | Sets the screen size and input range for the saved window size. | [WM_PAINT Processor](../../../../appdemo2/src/lcdout.cpp) sends canvas according to the update region of the window. |
| Linux fb0 | Map the [framebuffer](../../../../appdemo2/src/watch.cpp) into memory. If the touch device cannot open, continue with command input. | Bind a Cairo surface or `ExglPresenter` to the mapped memory using the [device’s row stride](../../../../appdemo2/src/lcdout.cpp). |

### Why the app registers the X11 connection later

Set `flushFunc` before calling [run_window()](../../../../appdemo2/src/appdemo2.cpp) to `window.start(gWatchApp)`
X11 Register window configuration filters and resizing filters. The following is the code immediately after the window creation.

```cpp
if (window.start(gWatchApp) != 0) {
    return EXIT_FAILURE;
}
ExApp::mainWnd = &window;
#ifdef CONF_X11
if (!gWatchGui.startX11Events()) {
    return EXIT_FAILURE;
}
#endif // CONF_X11
```

[WatchGui::on_x11()](../../../../appdemo2/src/watch.cpp) finds the target window with `ExApp::mainWnd->getHwnd()` as soon as it starts.
Therefore, when calling [startX11Events()](../../../../appdemo2/src/watch.cpp), both the window handle and `mainWnd` must be ready.
Immediately after registering the X11 connection with `ioAdd()`, the function calls `on_x11(this, nullptr)` once
to handle events that Xlib buffered during window creation.

If Xlib reads input ahead of time during screen output, `epoll` may not report any new input.
To process these buffered events, [blit_x11()](../../../../appdemo2/src/lcdout.cpp) calls [drainBufferedX11Events()](../../../../appdemo2/src/watch.cpp) immediately after `XFlush()`.

## 3. Trace one iteration of the GUI event loop

Which functions run in the 2 seconds between pressing F4 on the [initial screen](#1-trace-input-on-the-opening-screen) and pressing Esc?
The clock in the title bar keeps ticking while the popup is open. When it closes, the status bar shows that the selection was canceled.

![A nested modal loop on the GUI thread displays the time read by the Main Watch while the F4 handler is still active. Esc restores the previous focus and returns to the outer key handler.](img/appdemo2-03-02-event-loop.svg)

When the outer loop starting with [ExMainLoop()](../../../../libex2/extk/exapp.cpp) passes F4, [WndMain::onFilter()](../../../../appdemo2/src/view/wndmain.cpp) calls `openPopup(POPUP_LIST)`.
[WgtListPopup::askModal()](../../../../appdemo2/src/view/wgtlistpopup.cpp) calls [ExDialog::exec(gWatchGui, &btn_ok)](../../../../libex2/exux/exdialog.cpp), which registers a separate `ExModalCtrl` with `beginModal()`.
The dialog then gives focus to the confirmation button and calls [runModal()](../../../../libex2/extk/exmodal.cpp) again on **the same GUI thread**.
See [Basic and GUI loops in libex2](libex2-03.md#1-the-default-loop-and-the-gui-loop) for the order of operations in each iteration and the limits on messages and timers.

### Why the clock keeps ticking while the list view is open

[WndMain::onDisplay()](../../../../appdemo2/src/view/wndmain.cpp) in the main thread reads the time every 1 second.
On Linux, [WatchGui::postFrame()](../../../../appdemo2/src/watch.cpp), and on Windows, [`WM_APP_FRAME`](../../../../appdemo2/src/view/wndmain.cpp) informs GUI thread that there is a new display value.
The nested loop can receive this notification before the F4 handler returns. [presentFrame()](../../../../appdemo2/src/view/wndmain.cpp) passes the latest time to `onClock()`, which updates the clock and status display.

Pressing Esc calls [ExDialog::onKeyDown()](../../../../libex2/exux/exdialog.cpp) to [Cancel button callback](../../../../appdemo2/src/view/wgtlistpopup.cpp).
After `reject()` and `gWatchGui.endModal()` responds to the inner loop, `exec()` hides the popup and restores the old focus.
Now `askModal()` returns `-1`, and the [WndMain::showListDemo()](../../../../appdemo2/src/view/wndmain.cpp) outside shows the cancellation result in the status bar.
You can also check the behavior of opening the editor above the user list view in [Message filters and modal popups](appdemo2-08.md).

The way two threads wait for input depends on the operating system.
On Linux, the watches wait on [file descriptors](../../../../libex2/excu/exwatch.cpp). On [Windows](../../../../libex2/excu/exwatch_w32.cpp), the Main Watch waits on event handles with `WaitForMultipleObjects()`. The GUI thread waits for both handles and window messages with `MsgWaitForMultipleObjectsEx()`.
Moving or resizing a window on Windows can delay the GUI loop. The Main Watch keeps reading commands and calculating display values. When the GUI loop resumes, it runs the commands. Delivery of `WM_APP_FRAME` triggers an update of the clock, robot, and cursor.

## 4. How device input reaches the window

![X11 events, evdev touch input, and synthetic input pass through the libex2 message queue to the window procedure.](img/appdemo2-03-03-input-routing.svg)

You can press F4 on X11 or send the `key f4` command with standard input. In both cases, the window filter checks `WM_KEYDOWN` and `VK_F4`.

### Which messages does each input generate?

| Input | Convert | Value to check in the window |
| --- | --- | --- |
| [X11 keyboard](../../../../appdemo2/src/watch.cpp) | The supported key symbols are sent to `WM_KEYDOWN` and `WM_KEYUP`. The UTF-8 confirmation string returned by [XIM input method](../../../../libex2/exux/extextinput.cpp) is sent to `WM_CHAR` per Unicode character. | `wParam` contains a virtual key or letter code. The key message contains Shift or `lParam`. |
| [X11 pointer](../../../../appdemo2/src/watch.cpp) | Keep left-button press and release events. Coalesce consecutive moves at the latest position. | `pt` uses window coordinates. For wheel input, `WM_APP_LIST_WHEEL` carries −3 rows for up or +3 rows for down in `lParam`. |
| [Windows keyboard and wheels](../../../../appdemo2/src/view/wndmain.cpp) | Converts the Shift state and wheel coordinates before recording. The combination and confirmation string passed by IME is sent to [Name field](../../../../appdemo2/src/view/wgtuseredit.cpp). | The `lParam` of the key message contains the Shift state, and the `WM_APP_LIST_WHEEL` of the `lParam` contains the number of rows to move. |
| fb0 touch | At `SYN_REPORT`, compare the axis values and contact state to generate a press, move, or release. | [TouchCalib()](../../../../appdemo2/src/message.cpp) applies axis swapping and inversion, then reverses the screen rotation to convert physical coordinates to logical coordinates. |
| [Synthetic input](../../../../appdemo2/src/appdemo2.cpp) | `click` sends a press and release. `drag` adds 8 moves between them. | The app passes window coordinates directly to [EmitPtrEvent()](../../../../appdemo2/src/message.cpp) and disables the motion limit for synthetic drags. |

### Adding messages to the queue and taking them out

The [X11 pointer handler](../../../../appdemo2/src/watch.cpp) combines consecutive `MotionNotify` events for the same window while reading X11 input. It posts the last position with `ExPostMessage(em)`, so the GUI queue preserves that sample.
The [touch and synthetic pointer handler](../../../../appdemo2/src/message.cpp) calls `ExPostMessage(em, throttle)`.
Touch events and synthetic drags pass `false` to preserve consecutive moves. A `click` uses the [default](../../../../appdemo2/src/message.h) of `true` but sends only a press and a release, so there are no moves to merge.

The [message queue](../../../../libex2/extk/exmessage.cpp) copies the message and wakes `gWatchGui`, the watch that `exWatchDisp` points to. Subsequent messages share that wakeup until the queue empties.
[ExPostMessage()](../../../refdoc/en/api/Global.md#expostmessage)'s return value is whether the post was successful. The result of the window callback will be determined later.

If the queue is full, [`WatchGui::postX11()`](../../../../appdemo2/src/watch.cpp) saves unsent messages from the current X11 event in `x11_pending`. The next call processes these messages first. [`LcdOut::onFlush()`](../../../../appdemo2/src/lcdout.cpp) checks for pending messages and buffered Xlib input even when there is nothing to draw.

The way [ExWatch::dispatch()](../../../../libex2/extk/exmodal.cpp) pulls messages varies from platform to platform.

- On Linux, [ExPeekMessage(msg)](../../../refdoc/en/api/Global.md#expeekmessage) removes the next message from the internal queue and copies it to `msg`.
- On Windows, `exMsgList.getMessage(msg)` preserves the `pt` and cancellation flags of internal messages. Every eighth time, the dispatcher checks the operating system queue first with `PeekMessageW()`. If that queue is empty, it processes an internal message. On other turns it checks the operating system queue if the internal queue is empty. For native messages other than `WM_QUIT`, the dispatcher calls `TranslateMessage()` and `DispatchMessageW()`.

[DefWndProc()](../../../../libex2/extk/exwproc.cpp) handles ordinary internal messages. If `hwnd` is `None`, the dispatcher uses the registered main window.

Once the dispatcher finds the window, the message passes through the [window filter, default event handler, and window handler](../../../../libex2/extk/exwproc.cpp) in order.
If the filter returns `Ex_Break`, processing stops for that message.
For example, `WndMain::onFilter()` handles F4 directly. The `list` command posts `WM_APP_SHOW`,
which [WndMain::onHandler()](../../../../appdemo2/src/view/wndmain.cpp) receives before calling the same `openPopup()` function.

## 5. Request shutdown and release resources

| Action | How the app handles it | What closes |
| --- | --- | --- |
| Esc in list view demo | [ExDialog](../../../../libex2/exux/exdialog.cpp) terminates the current modal loop and restores the previous focus. | Current list view popup |
| Esc or `quit` on the normal screen | [ExQuitMainLoop()](../../../../libex2/extk/exapp.cpp) calls `gWatchGui.setHalt()`. | Full GUI loop |
| `halt` | Call [setHalt()](../../../../libex2/excu/exwatch.cpp) directly to `gWatchGui`. | Full GUI loop |

[Clean code in your app](../../../../appdemo2/src/appdemo2.cpp) ensures the next order.

1. On leaving `run_window()`, [`WndMain::stopDisplay()`](../../../../appdemo2/src/view/wndmain.cpp) acquires the Main Watch lock and releases the display timer. [InputRecording::finish()](../../../../appdemo2/src/inputrecording.cpp) closes the recording stream and stops the replay timer.
2. Call `window->destroy()` and `ExApp::collect()` while the output device and `gWatchGui` are valid and release the window object. [Robot Page](../../../../appdemo2/src/view/wgtpages.cpp)'s worker thread will also be terminated.
3. Any registrations left in the fixed pool or command list set the exit status to `EXIT_FAILURE`. The GUI thread calls `gLcdOut.fini()` and [`WatchGui::cleanup()`](../../../../appdemo2/src/watch.cpp). On fb0, it releases the Cairo surface or resets `ExglPresenter` before unmapping the framebuffer.
4. When `WatchGui::runGui()` returns, the Main Watch stops. The main thread joins the GUI thread in `ExApp::runGui()`. [`WatchApp::cleanup()`](../../../../appdemo2/src/watch.cpp) and [`finiRes()`](../../../../appdemo2/src/res.cpp) release command input and resources. Only on normal exit does `saveEnv()` merge changed settings into the latest INI file. Finally, `gWatchApp.fini()` cleans up the Main Watch and [ExApp::fini()](../../../../libex2/extk/exapp.cpp) completes process cleanup.

## 6. Exercise · Compare message paths

Send the following command to the X11 executable you built earlier. The command is processed quickly, so popup can be seen for a moment.
Make sure the list view popup is displayed in each step with the terminal's `enum` output.

```sh
printf '%s\n' 'key f4' 'enum' 'key esc' 'enum' 'list' 'enum' 'key esc' 'quit' |
    ../out/dbg/appdemo2_x11_x64_a.bin
```

In the `WgtListPopup` row, the first `enum` shows `[*]`, the second shows `[ ]`, and the third shows `[*]` again.
Keystrokes and commands take different paths to open the same list view popup.
The [`enum` command](../../../../appdemo2/src/appdemo2.cpp) prints each widget’s own visibility flag. Check the popup’s flag directly because its children’s flags alone cannot tell you whether the popup is visible.

| Symptom | Where to check first |
| --- | --- |
| The X11 window does not open. | Check `DISPLAY` and verify that the [X11 connection](../../../../libex2/extk/exapp.cpp) supports TrueColor at a depth of 24 or 32 bits. |
| The fb0 display works but touch input does not. | Check that the [device path](../../../../appdemo2/src/watch.cpp) matches the touch device and that the [axis query](../../../../appdemo2/src/watch.cpp) succeeds. |
| Resizing or redrawing the X11 window produces unexpected results. | Trace [ConfigureNotify and Expose conversion](../../../../appdemo2/src/watch.cpp) and [drawing and partial updates](appdemo2-06.md). |
| How does the app handle wheel direction or canceled touches? | Check wheel coordinates and the [touch cancellation message](../../../../appdemo2/src/message.cpp) in [Special event handlers](appdemo2-10.md). |

## Wrapping up

While the Main Watch reads commands, the GUI thread handles input, runs timer callbacks, and draws the results. The GUI loop keeps that order even while waiting for a popup response.
If the app appears to ignore input, check the message queue, the window filter, and the target widget in turn to find where delivery stopped.
The next article examines the widget tree that receives input and the layout that positions its widgets.
Thank you for reading.

[Previous · Working with the libex2 API](appdemo2-02.md) · [Contents](appdemo2-02.md#contents) · [Next · Widget tree and layout](appdemo2-04.md)
