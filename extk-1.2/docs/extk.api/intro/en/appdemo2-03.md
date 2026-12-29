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
If you specify `CONF_X11=y`, `libextk` and `libex2` will also build with the same output method.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

| Step | Controls | Expected result | Function to verify |
| --- | --- | --- | --- |
| 1 | First run. | The widget page appears and the first menu receives a focus. | [WndMain::start](../../../../appdemo2/src/view/wndmain.cpp) |
| 2 | Press F4. | The list view popup opens and focuses on the confirmation button. | [WndMain::onFilter](../../../../appdemo2/src/view/wndmain.cpp) |
| 3 | Wait for 2 seconds. | The clock is updated when popup is open. | [WndMain::onClock](../../../../appdemo2/src/view/wndmain.cpp) |
| 4 | Press ESC once. | Popup closes and the previous focus is restored. | [WgtListPopup::askModal](../../../../appdemo2/src/view/wgtlistpopup.cpp) |
| 5 | On the main screen, press Esc. | The app closes and returns to the terminal. | [End request](../../../../appdemo2/src/view/wndmain.cpp) |

### Run the same test on other platforms

Linux fb0 build uses touch and command input. On devices without keyboards
You can send `key f4` and `key esc` using [Commands and input automation](appdemo2-09.md).

## 2. Set up command input on the main thread and create the window on the GUI thread

![The main thread loads settings and resources. The GUI thread displays the window. On shutdown, the main thread joins the GUI thread and releases resources.](img/appdemo2-03-01-lifecycle.svg)

All [`WatchApp` and `WatchGui`](../../../../appdemo2/src/watch.h) inherit `ExWatch`.
[Linux `main()` and Windows `WinMain()`](../../../../appdemo2/src/appdemo2.cpp) passes `ExApp::init()` to `&gWatchApp`.
[ExInitProcess()](../../../../libex2/excu/exthread.cpp) associates the Main Watch with the main thread.
While [ExApp::runGui()](../../../../libex2/extk/exapp.cpp) is running, `exWatchMain` points to `gWatchApp` and `exWatchDisp` and `exWatchLast` to `gWatchGui`.
The main thread reads the FIFO or pipe for standard input and command, and the GUI thread handles command and screen input in `ExMainLoop()`.

[App Entry Point](../../../../appdemo2/src/appdemo2.cpp) · [Reset Device](../../../../appdemo2/src/watch.cpp)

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
| Linux X11 | Connect to the X server and adjust the minimum window size to 640×360. | Create a [Cairo surface sharing pixel with XImage](../../../../appdemo2/src/lcdout.cpp) and transfer it to `XPutImage()`. |
| Windows | Sets the screen size and input range for the saved window size. | [WM_PAINT Processor](../../../../appdemo2/src/lcdout.cpp) sends canvas according to the update region of the window. |
| Linux fb0 | Mapping [Framebuffer](../../../../appdemo2/src/watch.cpp) to memory. If the touch device cannot be opened, proceed to the command input. | Use [Number of rows of devices](../../../../appdemo2/src/lcdout.cpp) to create a Cairo surface over mapped memory. |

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
This function calls `on_x11(this, nullptr)` once, just after registering the X11 connection with `ioAdd()`, while creating a window.
Dealing with events stacked in Xlib.

If Xlib pre-reads the input while the screen is output, `epoll` may not notify you of the new input.
So [blit_x11()](../../../../appdemo2/src/lcdout.cpp) calls [drainBufferedX11Events()](../../../../appdemo2/src/watch.cpp) immediately after `XFlush()` to handle the remaining events in the Xlib buffer.

## 3. Trace one iteration of the GUI event loop

What function will run for 2 seconds before pressing [On the first screen](#1-trace-input-on-the-opening-screen) F4 and Esc?
The clock in the title bar keeps ticking while the popup is open. When it closes, the status bar shows that the selection was canceled.

![A nested modal loop on the GUI thread displays the time read by the Main Watch while the F4 handler is still active. Esc restores the previous focus and returns to the outer key handler.](img/appdemo2-03-02-event-loop.svg)

When the outer loop starting with [ExMainLoop()](../../../../libex2/extk/exapp.cpp) passes F4, [WndMain::onFilter()](../../../../appdemo2/src/view/wndmain.cpp) calls `openPopup(POPUP_LIST)`.
[ExDialog::exec(gWatchGui, &btn_ok)](../../../../libex2/exux/exdialog.cpp) called by [WgtListPopup::askModal()](../../../../appdemo2/src/view/wgtlistpopup.cpp) registers a separate `ExModalCtrl` with `beginModal()`.
Next, focus on the confirmation button and call **The same GUI thread** to [runModal()](../../../../libex2/extk/exmodal.cpp) again.
You can check the processing order of a period and the processing limit of message and timer in [Basic and GUI loops in libex2](libex2-03.md#1-the-default-loop-and-the-gui-loop).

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
| [Composite Input](../../../../appdemo2/src/appdemo2.cpp) | `click` sends push and push, and `drag` adds 8 moves in between. | Pass window coordinates directly to [EmitPtrEvent()](../../../../appdemo2/src/message.cpp). Synthetic drag turns off the movement limit. |

### Adding messages to the queue and taking them out

The [X11 pointer handler](../../../../appdemo2/src/watch.cpp) combines consecutive `MotionNotify` events for the same window while reading X11 input. It posts the last position with `ExPostMessage(em)`, so the GUI queue preserves that sample.
The [touch and synthetic pointer handler](../../../../appdemo2/src/message.cpp) calls `ExPostMessage(em, throttle)`.
Touch events and synthetic drags pass `false` to preserve consecutive moves. A `click` uses the [default](../../../../appdemo2/src/message.h) of `true` but sends only a press and a release, so there are no moves to merge.

The [message queue](../../../../libex2/extk/exmessage.cpp) copies the message and wakes `gWatchGui`, the watch that `exWatchDisp` points to. Subsequent messages share that wakeup until the queue empties.
[ExPostMessage()](../../../refdoc/en/api/Global.md#expostmessage)'s return value is whether the post was successful. The result of the window callback will be determined later.

If the queue is full, [`WatchGui::postX11()`](../../../../appdemo2/src/watch.cpp) saves unsent messages from the current X11 event in `x11_pending`. The next call processes these messages first. [`LcdOut::onFlush()`](../../../../appdemo2/src/lcdout.cpp) checks for pending messages and buffered Xlib input even when there is nothing to draw.

The way [ExWatch::dispatch()](../../../../libex2/extk/exmodal.cpp) pulls messages varies from platform to platform.

- On Linux, [ExPeekMessage(msg)](../../../refdoc/en/api/Global.md#expeekmessage) takes the following message from the internal queue and copies it to `msg`.
- On Windows, `exMsgList.getMessage(msg)` preserves the `pt` and cancel flags of internal messages. On every eighth turn, `PeekMessageW()` checks the operating system queue first, and processes the internal message if it is empty. If the internal queue is empty on another turn, the operating system queue is checked. Native messages other than `WM_QUIT` call `TranslateMessage()` and `DispatchMessageW()`.

General internal messages are handled by [DefWndProc()](../../../../libex2/extk/exwproc.cpp). If `hwnd` is `None`, use the registered main window.

After finding the window, proceed in [Window filter → Basic processing → Window handler](../../../../libex2/extk/exwproc.cpp) order.
If the filter returns `Ex_Break`, the next processing of that message is omitted.
For example, F4 is handled directly by `WndMain::onFilter()`. The `list` command issues the `WM_APP_SHOW`
[WndMain::onHandler()](../../../../appdemo2/src/view/wndmain.cpp) arrives at the same `openPopup()`.

## 5. Request shutdown and release resources

| Behavior | Factory Tour | End Range |
| --- | --- | --- |
| Esc in list view demo | [ExDialog](../../../../libex2/exux/exdialog.cpp) terminates the current modal loop and restores the previous focus. | Current List View Popup |
| Esc or `quit` on the normal screen | [ExQuitMainLoop()](../../../../libex2/extk/exapp.cpp) calls `gWatchGui.setHalt()`. | Full GUI loop |
| `halt` | Call [setHalt()](../../../../libex2/excu/exwatch.cpp) directly to `gWatchGui`. | Full GUI loop |

[Clean code in your app](../../../../appdemo2/src/appdemo2.cpp) ensures the next order.

1. On leaving `run_window()`, [`WndMain::stopDisplay()`](../../../../appdemo2/src/view/wndmain.cpp) acquires the Main Watch lock and releases the display timer. [InputRecording::finish()](../../../../appdemo2/src/inputrecording.cpp) closes the recording stream and stops the replay timer.
2. Call `window->destroy()` and `ExApp::collect()` while the output device and `gWatchGui` are valid and release the window object. [Robot Page](../../../../appdemo2/src/view/wgtpages.cpp)'s worker thread will also be terminated.
3. If there is any registration left in the fixed pool and command list, set the exit code to `EXIT_FAILURE`. In GUI thread, call `gLcdOut.fini()` and [`WatchGui::cleanup()`](../../../../appdemo2/src/watch.cpp). In fb0, you first release the Cairo surface and then the framebuffer mapping.
4. When `WatchGui::runGui()` returns, the Main Watch stops. The main thread joins the GUI thread in `ExApp::runGui()`. [`WatchApp::cleanup()`](../../../../appdemo2/src/watch.cpp) and [`finiRes()`](../../../../appdemo2/src/res.cpp) release command input and resources. Only on normal exit does `saveEnv()` merge changed settings into the latest INI file. Finally, `gWatchApp.fini()` cleans up the Main Watch and [ExApp::fini()](../../../../libex2/extk/exapp.cpp) completes process cleanup.

## 6. Exercise · Compare message paths

Send the following command to the X11 executable you built earlier. The command is processed quickly, so popup can be seen for a moment.
Make sure the list view popup is displayed in each step with the terminal's `enum` output.

```sh
printf '%s\n' 'key f4' 'enum' 'key esc' 'enum' 'list' 'enum' 'key esc' 'quit' |
    ../out/dbg/appdemo2_x11_x64_a.bin
```

The indication of the `WgtListPopup` row is `[*]` in the first `enum`, `[ ]` in the second, and `[*]` again in the third.
You can see that the key input and command enter different paths and open the same list view popup.
[enum output code](../../../../appdemo2/src/appdemo2.cpp) prints the display flag of each widget itself, so only look at your children and not judge the status of the top popup.

| Symptom | Where to check first |
| --- | --- |
| The X11 window does not open. | Check if your [X11 Connection](../../../../libex2/extk/exapp.cpp) supports `DISPLAY`, 24 or 32 screen depth, or TrueColor. |
| Only fb0 shows. | Make sure the [Device Paths](../../../../appdemo2/src/watch.cpp) fits the real touch device and the [Axiom Lookup](../../../../appdemo2/src/watch.cpp) succeeds. |
| Changing the size of the X11 window or drawing again is different than expected. | Follow [ConfigureNotify/Expose Conversion](../../../../appdemo2/src/watch.cpp) and [Drawing and partial updates](appdemo2-06.md). |
| I wonder about the wheel direction or the touch cancel operation. | Check the wheel coordinate determination and [Touch Cancel message](../../../../appdemo2/src/message.cpp) in [Special event handlers](appdemo2-10.md). |

## Wrapping up

While the Main Watch reads commands, the GUI thread handles input, runs timer callbacks, and draws the results. The GUI loop keeps that order even while waiting for a popup response.
If the app appears to ignore input, check the message queue, the window filter, and the target widget in turn to find where delivery stopped.
The next article examines the widget tree that receives input and the layout that positions its widgets.
Thank you for reading.

[Previous · Working with the libex2 API](appdemo2-02.md) · [Contents](appdemo2-02.md#contents) · [Next · Widget tree and layout](appdemo2-04.md)
