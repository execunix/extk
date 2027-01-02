# appdemo detailed software design

[한국어](SDD.md)

[Integrated design](../docs/devnote/en/22_Integrated_Design.md) ·
[appcore design](../appcore/SDD.en.md)

[User guide](../docs/refdoc/en/app/appdemo.md) ·
[appcore integration](#56-four-tcp-channels-with-appcore) ·
[Message API](../docs/refdoc/en/api/Global.md#onxeventsample) ·
[AppGl API](../docs/refdoc/en/api/AppGl.md) · [Verification](#11-verification-procedure)

## 1. Purpose and scope

appdemo shows how a `libex2` interface responds to user input.
Use the widgets and menus to see how focus moves, how modal dialogs work, and which regions redraw.
To show the right panel, select `Right Panel`, the second button at the bottom of the main window.
Hold `Move Left` or `Move Right` to move the panel.
Select `Draw Trace` on the left panel to highlight drawing regions.
Select `Run appcore` at the top right to see self-test results in the center of the main window.
Select `Connect 4` directly below it to see TCP replies scroll on four channels in the right half of
the window.

This document describes behavior and constraints verified in the [appdemo source](src/) and the
[libex2 core](../libex2/).
It covers Linux X11 and framebuffer (fb0) paths separately and identifies Windows-specific behavior.
Product-specific menu actions, settings persistence, and performance targets remain
[open items](#10-requirements-and-open-items).

## 2. Runtime environment and configuration

### 2.1 Host build

Run these commands from `extk-1.2/` on an x86-64 Linux host.
The app selects the drawing API.
Both builds include [extk2.h](../libex2/extk/extk2.h) and link `libex2` with built-in EXGL.
Omitting `CONF_CAIRO` or setting it to `n` builds [EXGL](EXGL.en.md) and adds `_exgl` to the
executable name.
Setting `CONF_CAIRO=y` selects Cairo and omits `_exgl` from the executable name.
Run [`make -C appdemo both`](Makefile) to build both configurations in sequence with the same
`libex2`.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

In the same directory, `make CONF_X11=y CONF_CAIRO=y appdemo` produces
`out/dbg/appdemo_x11_x64_a.bin`.
Visual Studio 2022 and 2026 also default to EXGL.
Use `/p:CONF_CAIRO=y` to select Cairo with MSBuild.

| Setting | Behavior |
| --- | --- |
| `CONF_X11=y` | Uses a 24-bit or 32-bit TrueColor display on the X server. The display XImage uses 32 bits per pixel. |
| `CONF_X11=n` | Default. Uses `/dev/fb0` for display and `/dev/input/event2` for touch input. |
| `LINK_LIBEX2_AR=y` | Default in the [application Makefile](Makefile). Static executable names include `_a`. Set to `n` to use the shared library. |
| Debug / Release | Both builds use C++17. The default uses `out/dbg` and `-O0 -g`. `RELEASE_BUILD=y` or a release variant selects `out/rel` and `-O2`. Both configurations define `_DEBUG` and `DPRINT`. |

### 2.2 Cross-compiling for i.MX8

In a separate Linux shell, change to `extk-1.2/` and set up the SDK.
The statically linked Cairo executable is `out/dbg/appdemo_fb0_a64_a.bin`.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n CONF_CAIRO=y appdemo
```

### 2.3 Initial settings

[initEnv()](src/env.cpp) sets defaults, reads `ex2demo.ini` from the working directory if present,
and applies the locale.
On Linux, a read error stops startup and leaves the existing configuration file intact.
[loadEnv()](src/env.cpp) reads whole lines, so settings after long comments still take effect.
It ignores numbers that do not parse completely as `int32` and nonpositive values of `wnd.w` and
`wnd.h`.
It accepts only valid UTF-8 strings that fit the `locale` buffer.
The default window size is 800×480.
The X11 display buffer is 1280×720.
For fb0, the application uses the resolution and bytes per row reported by the driver.
Independently of `wnd.x=5` and `wnd.y=5` in the configuration file, the X11
[window creation code](src/view/wndmain.cpp) requests an initial position of (0, 100).
The window manager can choose the actual position.
On Windows, the application reads the client area's position and size and the maximized state from
the profile.
At normal size, it starts with the native title bar and border hidden.
When restarting maximized, it shows the title bar so the Restore button is available.

## 3. Modules and threads

![The GUI thread handles X11 input and rechecks the Xlib queue after presenting or skipping a frame](img/x11-events.en.svg)

[View the original X11 input and display diagram](img/x11-events.en.svg)

| Object and source | Role |
| --- | --- |
| [WatchApp::runApp() and WatchGui::runGui()](src/appdemo.cpp) | Initialize and release the environment, resources, and shared I/O on the main thread, and the display device, windows, and widgets on the GUI thread. |
| [WatchGui gWatchGui](src/watch.cpp) | Handles window messages, widget timers, and command callbacks on the GUI thread. Applies animation values to widgets and monitors the X11 connection or fb0 touch device. |
| [WatchApp gWatchApp](src/watch.h) · [gWatchdog](src/wdmgr.cpp) | Run test timers and the animation timers registered by `WndMain` on the main thread. Handle standard input, the FIFO, and the watchdog on Linux, and events and directory change notifications on Windows. |
| [CoreClient](src/coreclient.h) | Communicates with the [appcore server](../appcore/SDD.en.md#5-integration-with-appdemo) specified by `APPDEMO_CORE` on the Main Watch. `Connect 4` uses a separate instance per channel on `WatchNet`. |
| [WatchNet gWatchNet](src/watchnet.h) | Starts one worker thread for `Connect 4`. Registers four TCP sockets with `IoMux` and handles sends, receives, and timeouts for each channel. |
| [gWatchDev, gWatchMap](src/watch.h) | Start two worker threads only for the Linux `--watch-pilot` and `--watch-pilot-batch` tests. |
| [CoreTest](src/coretest.cpp) | Starts `appcore` without arguments. Sends commands over a dedicated pipe for each child and reads test results, the server port, and configuration acknowledgments from standard output. |
| [WgtCoreTest](src/view/wgtcoretest.cpp) | Starts self-tests from the main window and shows individual verdicts and totals. |
| [WgtChannels](src/view/wgtchannels.cpp) | Manages one server process on the GUI thread and displays replies and status for four channels in translucent terminals. |
| [gWndMain](src/view/wndmain.cpp) | Registers as `ExApp::mainWnd`. Manages the widget tree, menus, keyboard navigation, backbuffer, and viewer. Keeps the animation timers and latest values. |
| [gLcdOut](src/lcdout.cpp) | Copies window canvas pixels to the output surface for display on X11 or fb0. |
| [env](src/env.h) · [res](src/res.cpp) | Manage the display device, touch calibration, log settings, fonts, images, and colors. |

## 4. Startup and shutdown

1. [main() or wWinMain()](src/appdemo.cpp) designates the Main Watch with
   `ExApp::init(&gWatchApp, …)`.
   In GUI mode, `gWatchApp.runApp()` initializes the Main Watch with `init(16U, 0U)`.
   It prepares the environment and resources with `initEnv()` and [initRes()](src/res.cpp), then
   registers shared I/O and timers in `startup()`.
2. The main thread calls [ExApp::runGui()](../libex2/extk/exapp.cpp) without
   holding the Main Watch lock.
   The new GUI thread locks `gWatchGui` and runs `gWatchGui.runGui()`.
3. On Linux, [WatchGui::startup()](src/watch.cpp) opens the display device.
   On X11, `ExApp::initX11()` opens the connection and registers the input callback.
   [LcdOut::init()](src/lcdout.cpp) attaches the EXGL output buffer or creates a Cairo surface.
   The GUI thread sets `gWatchGui.ready` after `startup()` and, on Linux, output initialization
   succeed.
4. The GUI thread prepares the main window.
   On Linux, it registers the command callback and binds `LcdOut::onFlush()` to `flushFunc`.
5. [`gWndMain->start(gWatchApp)`](src/view/wndmain.cpp) sets up widgets and canvases.
   It calls `startFrames(app)` last to start the text and backbuffer timers.
   After the first frame, [ExMainLoop()](../libex2/extk/exapp.cpp) repeatedly processes messages and
   timers, updates the display, and waits for I/O.
6. `gWndMain->stopFrames()` locks the Main Watch and releases the animation timers.
   After releasing the lock, the GUI thread cleans up remaining windows and objects pending deferred
   destruction.
   On Linux, it releases command callbacks, touch records, and the output surface.
   It cleans up the display device with `gWatchGui.cleanup()` and returns from `runGui()`.
7. The main thread waits for the GUI thread to exit, releases timers and shared I/O with
   `gWatchApp.cleanup()`, and releases fonts and images with `finiRes()`.
   Only when `gWatchGui.ready` is `true` does it call `saveEnv()` and, on Linux, `sync()`.
   It releases the Main Watch with `gWatchApp.fini()` and then calls `ExApp::fini()`.

A normal exit returns 0.
If `initEnv()` or `initRes()` fails, the application returns `EXIT_FAILURE` without starting the GUI
thread.
If `initRes()` fails while loading fonts or images, it releases any resources already acquired.
In builds with exceptions enabled, if GUI initialization or a callback throws, `WatchGui::runGui()`
cleans up the windows, registered callbacks, and devices on the GUI thread and returns
`EXIT_FAILURE`.
The result of `saveEnv()` does not affect the exit code.

## 5. Screen and widgets

### 5.1 Main screen

[WndMain::onLayout()](src/view/wndmain.cpp) first places the 36-pixel title area and 30-pixel menu
area.
The body contains the bottom, left, and right panels and a `toy` widget that animates text.
The right panel starts hidden.
You can drag the background, bottom panel, and backbuffer viewer.
The bottom panel has its own canvas.
Both builds reserve a buffer based on the initial [bottom panel](src/view/wndmain.cpp) size and
the screen dimensions.
On layout changes, EXGL calls `resize()` to adjust the logical size within the reserved dimensions.
Cairo calls `ensureSize()` to reuse the buffer and allocates a new one if the panel outgrows it.
Both paths stop the panel layout with `Ex_Break` if resizing fails.

On Windows and X11, drag the title widget with the left mouse button to move the main window.
Double-click to show or hide the native title bar and border.
[WndMain::onTitle()](src/view/wndtitle.cpp) distinguishes the two gestures.
On X11, the window manager may ignore requests to change the window decorations.
Neither gesture is available on fb0.

### 5.2 Buttons and actions

[WndMain::initBtn()](src/view/wndmain.cpp) sets `Ex_Selectable`, `Ex_AutoHighlight`, and
`Ex_FocusRender` on each button in the [ExWidget arrays](src/view/wndmain.h).
It copies the `Ex_CbActivate` listener into the GUI thread’s `cbpool`.
The [widget hierarchy](../docs/extk.api/intro/en/libex2-05.md#11-widget-inheritance) includes
`ExButton` from `libexux`.
This app implements its buttons with `libex2` alone.

[WndMain::onDrawBtns()](src/view/wndmain.cpp) labels each button according to its function.
The `enum` command and callback logs identify buttons by widget name.

| Panel | Button label | Widget name | Action |
| --- | --- | --- | --- |
| Bottom | `List Widgets` | `btns0-0` | Enumerates widgets in both directions and logs the results. |
| Bottom | `Right Panel` | `btns0-1` | Toggles the visibility of the right panel, `panes[2]`. |
| Bottom | `Move Left`, `Move Right` | `btns0-2`, `btns0-3` | Moves the right panel left or right in 10-pixel steps. Hold to repeat. |
| Bottom | `Exit` | `btns0-4` | Returns `Ex_Halt` to request shutdown. |
| Left | `Animate` | `btns1-0` | Toggles the 25 ms timer that moves the left panel. |
| Left | `Setup` | `btns1-1` | Opens the 450×300 [WgtSetup](src/view/wgtsetup.cpp) widget. |
| Left | `Cursor` | `btns1-2` | On Windows, moves the actual pointer back and forth at one-second intervals. The `setCursor` timer in `WndMain` runs on the GUI thread. |
| Left | `Test Window` | `btns1-3` | Creates a [WndTest](src/view/wndtest.cpp) object. Only Windows displays a secondary window. Select `Close` at the bottom to dismiss it. |
| Left | `Hold to Log` | `btns1-4` | Logs the repeat count while you hold the button. |
| Left | `Draw Trace` | `btns1-5` | Toggles outlines around redrawn regions. |
| Right | `Run appcore` | `btns2-0` | Runs the external `appcore` self-tests. |
| Right | `Connect 4` / `Disconnect` | `btns2-1` | Opens or closes four TCP connections to one local server. |
| Right | `btns2-2`–`btns2-5` | Same as the label | Demonstrates button drawing and focus. |

### 5.3 Keyboard and menus

The arrow keys and `Tab` move focus according to the focus table.
`Shift+Tab` moves backward.
`Home` and `Backspace` move to the first button on the left panel.
`Space`, `Enter`, and their keypad equivalents activate the selected widget.
On the main screen, `Esc` requests application shutdown.
If the appcore results widget is open, `Esc` stops any running test and closes the widget.

[WgtMenu](src/view/wgtmenu.cpp) manages File, Edit, View, Window, Help, and their submenus.
Use the pointer, arrow keys, `Home`, `End`, `Tab`, or `Shift+Tab` to navigate.
When a menu is open, `Esc` closes the popup.
`WndMain` assigns one timer each to the popup and submenu to calculate background opacity every 33
ms.
Each popup receives a new identifier when it opens so that the application can discard updates for
closed popups.
The GUI thread stops updating when opacity reaches 75% after 660 ms or when the popup closes.
If the animation cannot start, the application draws the popup at its final opacity immediately.
Each time a popup opens, the application creates a popup object and an array of items.
It registers three callbacks per item in the pool, with up to 16 items at a time.
If registration fails, the application discards the new popup and keeps focus at the last open
level.
`File → Exit` runs the exit command.
The other demonstration items have no product-specific actions.

### 5.4 Modal dialogs and secondary windows

[WgtSetup](src/view/wgtsetup.cpp) draws a teal border and two tabs over a translucent background.
The title bar shows a settings icon and a dotted grip for dragging.
The close button at the top right draws an `×` with two crossing lines and turns red on hover.
`TCP` and `Stress Test` share `WgtPage1`.
Depending on the selected tab, `selectTab()` displays four or seven of the 11 adjustment buttons.
The settings widget and its children total 17 widgets on either tab.
`F1` and `F2` select the first item on `TCP` and `Stress Test`, respectively.
`F2 → End` enables the stress test, and `F2 → Home` restores the previous `TCP` settings.
`Esc` closes the dialog and preserves the current tab and settings.

Initialization registers a filter, a handler, and a listener for the parent's layout.
The initial dialog position is (300, 200).
The application adjusts the position with an 8-pixel margin when the dialog opens, when you drag its
title, or when the main window changes size.
In this app, `exWatchDisp` points to `gWatchGui`.
Only `gWatchGui` can enter a [modal loop](../libex2/extk/exmodal.cpp).
To open a dialog from the Main Watch, post a request with `gWatchGui.post()`.
Each time the settings dialog opens, `gWatchGui.beginModal()` returns a new handle.
Selecting `×` or pressing `Esc` responds with `gWatchGui.endModal()`.
When `gWatchGui.runModal()` returns, the application hides the widget and detaches it from its
parent if the widget is still alive.
The next invocation reuses the same widget.
If the widget is destroyed during the wait, `gWatchGui.cancelModal()` cancels the dialog.

### 5.5 appcore self-tests

For X11 on x86-64 Linux, run `make appcore` in `extk-1.2/` before the [host build](#21-host-build).
In Visual Studio, build both projects with the same x64 configuration.
Select `Right Panel` at the bottom to access the first two test buttons on the right panel.

| Integration method | Who starts the server or test and where results appear |
| --- | --- |
| [Run appcore](../docs/refdoc/en/app/appdemo.md#run-appcore) | `appdemo` starts one child process and displays the verdicts and totals for 12 self-tests. |
| [Connect 4](#56-four-tcp-channels-with-appcore) | `appdemo` starts one local server and displays TCP replies for each channel. |
| [APPDEMO_CORE](../appcore/SDD.en.md#51-tcp-connection-in-the-title-widget) | Specify the address and port of a server you started separately to see statistics in the title widget. This connection runs independently of both buttons. |

[findAppcore()](src/coretest.cpp) uses the executable path in `APPDEMO_APPCORE` if set.
Otherwise, it looks for the platform-specific executable in the directory containing `appdemo`.
For Visual Studio builds, it also checks the `appcore` project output directory for the same
configuration.

Both `Run appcore` and `Connect 4` use [CoreTest](src/coretest.cpp) to start `appcore` without
arguments.
They use `posix_spawn()` on Linux and `CreateProcessW()` on Windows.
Separate anonymous pipes connect to the child's standard input and standard output.
On Linux, `pipe2(O_CLOEXEC)` creates the pipes, and the parent uses nonblocking writes for commands
and nonblocking reads for results.
Windows uses `CreatePipe()`.
On Linux, `/tmp/appdemo.fifo` is a separate FIFO for sending external commands to `appdemo`.

`Run appcore` writes a single `selftest` line to the child's standard input, then closes the write
end to signal EOF.
The [translucent results widget](src/view/wgtcoretest.cpp) attaches to the main window only when a
test starts.
A GUI thread timer reads standard output and checks whether the child has exited.
The application continues to handle input and redraws during the test.
Pressing the same button again leaves the running process in place.
If the test runs for more than 60 seconds, the application stops the process and reports a timeout.

[CoreReport](src/corereport.h) checks that each of the 12 [self-tests](../appcore/src/protocol.h)
appears exactly once.
Only `local` and `serial` on Windows may report `SKIP`.
The report must have one final `SUMMARY` with matching verdict counts and exit code.
The widget displays totals by verdict at the top and individual results in two columns below.
During a test, select `Stop` or press `Esc` to stop the test and close the widget.
After the test, select `Close` or press `Esc` to dismiss it.

### 5.6 Four TCP channels with appcore

Select [Connect 4](../docs/refdoc/en/app/appdemo.md#connect-4), the second button on the right.
The application saves the button panel's horizontal position and moves the panel to the left of the
terminals.
[WgtChannels](src/view/wgtchannels.cpp) arranges four translucent terminals in a two-by-two grid in
the right half of the main window.
The animation behind the terminals and the title widget's TCP connection specified by `APPDEMO_CORE`
continue running.

![The GUI thread controls the server over a pipe. WatchNet manages four TCP connections in each application.](../docs/refdoc/en/app/img/appdemo-appcore.svg)

[View the original diagram](../docs/refdoc/en/app/img/appdemo-appcore.svg)

Each terminal corresponds to one TCP socket connected to the same server port.
The GUI thread checks server startup and configuration over a dedicated pipe.
[WatchNet in appdemo](src/watchnet.h) and [WatchNet in appcore](../appcore/src/testcase.h) each
handle communication on one thread.
Each application initializes its own `IoMux` with 64 slots.
`appdemo` registers four client sockets and `appcore` registers the four accepted sockets.
The [server](../appcore/src/test/network.cpp) supports up to 16 simultaneous connections.

![Connection and configuration sequence for one server and four channels](../docs/refdoc/en/app/img/appdemo-appcore-sequence.svg)

[View the original sequence diagram](../docs/refdoc/en/app/img/appdemo-appcore-sequence.svg)

1. The GUI thread locates the executable in the same way as `Run appcore`.
   [CoreTest](src/coretest.cpp) starts one `appcore` process without arguments and sends
   `tcp listen 0` over the dedicated pipe.
   The server listens on `127.0.0.1`.
   The GUI thread reads the port assigned by the operating system from `READY tcp <port>` on
   standard output.
   If the server is not ready within ten seconds, the GUI thread stops it and displays an error in
   all four terminals.
2. In normal mode, the GUI thread sends `set <pps> <payload_bytes>` once and verifies both values in
   `SET tcp <pps> <payload_bytes>`.
   With the defaults, it sends `set 10 256` and checks for `SET tcp 10 256`.
   If the values differ, the server replies with `ERROR`, or no acknowledgment arrives within three
   seconds, all four channels stop.
3. Once the server confirms the initial settings, four [CoreClient](src/coreclient.h) instances on
   `WatchNet` each connect to the reported port.
   Each sends requests and checks the session, sequence number, timestamp, payload size, and
   contents of each reply.
   In normal mode, each channel waits for the previous reply before sending the next request.
   Each channel retains the sequence numbers, payload sizes, and round-trip times (µs) of the latest
   64 replies.
4. In normal mode, the GUI thread reads communication status every 33 ms and refreshes the terminals
   that changed.
   About once a second, each [terminal](src/view/wgtchannels.h) calculates replies per second from
   the number of replies and elapsed time.
   [WatchNet::syncChannels()](src/watchnet.h) passes the shared settings to all four channels and
   copies their latest status under one lock.
   `WatchNet::applyChannels()` creates clients and applies settings changes on the worker thread.
   The GUI thread releases the lock before child process I/O or drawing.
5. When you select `Disconnect`, `WatchNet` releases the four sockets and stops the worker thread.
   `CoreTest::requestStop()` sends `halt` to the server and closes the write end of the command
   pipe.
   The application detaches the terminals from the widget tree and restores the panel's saved
   position.
   A GUI timer checks for server exit, so the button callback returns without waiting for it.

[WatchNet storage](src/watchnet.h) contains 64 watch I/O slots and 64 post slots,
four pairs of I/O buffers and one scratch buffer.
[appdemo](src/watch.cpp) reserves this storage statically and reuses it across sessions.
Each channel reserves 65,536 input bytes and 131,120 output bytes.
The four channels run sequentially on the same worker and share one 65,560-byte frame.
Before returning, `write()` copies unsent bytes into that channel’s output ring.
The next channel can overwrite the scratch buffer without changing queued data.
The title widget connection on the Main Watch uses a separate [TitleStorage](src/coreclient.h)
with 8,192 bytes each for input and output and 4,120 bytes for a frame.
The demo reserves these buffers and the `Connect 4` storage in advance.
Initializing the Main Watch and the GUI thread's watch, starting a child process, and storing
result strings can still allocate memory.

### 5.7 Settings and channel status

Select the settings shared by all four channels on
[TCP, the first Setup tab](src/view/wgtsetup.cpp).
When the settings change, `WatchNet::pauseStatus()` pauses new requests on all four channels.
It returns `Pending` while waiting and `Verified` once all four channels validate their replies.
The existing `pauseChannels()` returns `true` only for `Verified`.
No requests precede the initial settings, so the first check returns `Verified` immediately.
A channel that failed to initialize or is retrying causes `Aborted`.
[CoreClient::retry()](src/coreclient.h) adds unanswered requests and any request that failed
during transmission to `unverified`.
Reconnection starts a new session at sequence number 1 and preserves the previous count.
A nonzero count causes `Aborted` on a settings change.
In that case the application stops all four channels without sending `set`.
It sends `set` once only for `Verified`.
All four resume transmission when the `SET tcp` acknowledgment matches the request.
`appdemo` uses the target rate to set the request interval.
[appcore](../docs/refdoc/en/app/appcore.md#controls) checks the request payload size and displays
both settings in `status` and `stats`.
The server's `pps` shows the target rate, and the terminal's `pps` shows the measured receive rate.

| Setting | Choices | Default |
| --- | --- | --- |
| `Target rate` | 10 steps from 1 to 1,000 packets per second per channel | 10 pps |
| `Packet size` | 10 steps from 1 to 4,096 bytes, excluding the [24-byte header](../appcore/src/protocol.h) | 256 bytes |

Use `−` and `+` to adjust a value.
On the keyboard, select a setting with `Tab`, `↑`, or `↓` and adjust it one step at a time with `←`
or `→`.
`Home` and `End` select the minimum and maximum, respectively.

To reproduce the values in the sequence diagram, connect with the defaults and open the `TCP` tab in
`Setup`.
Select `+` once for `Packet size`.
After `SET tcp 10 512` confirms the change, the existing connections send 512-byte payloads at a
target of 10 packets per second.
Check for `512 B` in each terminal and the measured `pps` at the bottom.
Narrow terminals show the payload size in the footer.

| Terminal display | Meaning and checks |
| --- | --- |
| `Connecting` | Waiting for server startup, initial configuration, or the TCP connection. |
| `TCP` and port number | Check that all four terminals display the same server port and that the reply sequence number `RX` increases on each channel. |
| `Retrying` | A connection or reply timeout, send or receive error, or validation failure increments `ERR`. The client reconnects after one second. |
| `Stopped` | Read the error in the terminal. If the executable is missing, check the `APPDEMO_APPCORE` path. If startup or configuration failed, check the [server response](../appcore/SDD.en.md#52-standard-input-and-four-tcp-channels). |

A communication error on one TCP connection causes only that channel to reconnect.
If the server exits or fails to confirm the shared settings, all four terminals show `Stopped`.
After resolving the issue, select `Disconnect` and then `Connect 4` to restart the server.

### 5.8 Communication and rendering stress tests

Enable [Stress Test](../docs/refdoc/en/app/appdemo.md#stress-test) in `Setup` to see the CPU usage
of `appdemo`, measured FPS, receive rates across all four channels, average round-trip time, and
error count in the title widget.
The rendering load test also runs without the four channel connections.
`Esc` closes the settings popup.
In the popup, `F2` → `Home` turns off the stress test.

| Where | Settings | Initial values |
| --- | --- | --- |
| Shared control pipe | `set <pps> <payload_bytes> <window>` | Previous rate and size, 8 outstanding requests per channel |
| `TCP` tab | Up to 10,000 packets per second or unlimited, payloads up to 65,536 bytes | Values in use before enabling the test |
| `Stress Test` tab | 1–64 outstanding requests per channel, target 30, 60, or 120 FPS, 0–32 translucent layers | 8 requests, 60 FPS, 4 layers |

[CoreTest](src/coretest.cpp) checks that all three values in `SET tcp` match the request.
A `pps` value of 0 removes the rate limit.
[CoreClient](src/coreclient.h) uses the same [RequestWindow](../appcore/src/protocol.h) as appcore
to keep send times and payload sizes for up to 64 requests.
It accepts replies in order after checking the session, sequence number, and payload.
The reply deadline is three seconds after the oldest outstanding request was sent.
`schedule()` passes the time remaining until the next send or the reply deadline, whichever
comes first, to [ExTimer::startUs()](../docs/refdoc/en/api/ExTimer.md#startus).
The deadline still applies while sending is paused.
`canSend()` checks for enough output space for the header and payload together.
`record()` registers a request only after all writes succeed, including split writes.
After validating the reply, the client calls `socket.refresh()` and updates the receive count and
latency.
Each channel sends at most 16 frames per timer callback and starts no further frame once
the bytes sent in that callback reach 64 KiB.
Even at an unlimited rate, the client respects the available socket output space and the
outstanding request limit.
For a 64 KiB payload, the client sends the 24-byte header and payload separately.
The receiver reads the header first to make room for the payload in the input buffer.
When settings change or normal mode resumes, the application verifies all outstanding replies before
sending the [new command](../appcore/SDD.en.md#53-validating-settings).

[WgtChannels](src/view/wgtchannels.cpp) reads the pipe, then locks `WatchNet` and copies the status
of all four channels together.
It releases the lock before drawing or communicating with the child process.
The [Main Watch](src/watch.h) continues to handle animation calculations and the connection
specified by `APPDEMO_CORE`.

During continuous traffic, `WatchNet` may return immediately from an I/O wait and acquire the lock
first.
If the GUI thread cannot acquire the lock immediately, [WatchNet::Guard](src/watchnet.h) acquires
`readerTurn` and asks `WatchNet` to run `yieldToReader()`.
`WatchNet` releases its own lock before waiting for `readerTurn`.
The GUI thread releases `readerTurn` as soon as it locks `WatchNet`.
`WatchNet` also releases `readerTurn` before reacquiring its own lock.

[StressMeter](src/view/stressmeter.cpp) composites moving translucent layers over the background.
On Windows, it registers a high-resolution timer with the GUI thread's I/O monitor.
If registration or scheduling fails, it uses a regular timer for updates.
`FPS` counts scheduled updates that actually draw the title widget.
`APP CPU` is the CPU time of the `appdemo` process divided by elapsed time and the number of logical
processors, expressed as a percentage.
`RX MiB/s` counts only payload bytes received per second, and `RTT ms` is the average round-trip
time for verified replies.
`ERR` sums communication errors and client initialization failures across the channels.
It increases by one if the shared server stops.

## 6. Input and event delivery

### 6.1 X11 callback

[WatchGui::startup()](src/watch.cpp) registers the X11 connection's file descriptor with
`gWatchGui`.
[onXeventSample()](../libex2/extk/exapp.cpp) converts Xlib events
to [ExMsg](../libex2/extk/exmessage.h) messages.
It preserves each event's window ID so input for a secondary window stays with that window.
`appdemo2` and `ExHost` each use a dedicated input method.
Register only one event-reading callback per X11 connection.

| X11 event | Message and handling rules |
| --- | --- |
| `KeyPress`, `KeyRelease` | Send letters, digits, navigation keys, function keys, symbols, and keypad input as `WM_KEYDOWN` and `WM_KEYUP`. `lParam` records the state of Shift, Ctrl, and Alt and indicates whether the key repeats or has been released. |
| XIM text commit | After `XFilterEvent()`, read the UTF-8 text committed by the input method. If the buffer is too small, enlarge it and read again. Post `WM_CHAR` for each printable Unicode character. [ExTextInput](../docs/refdoc/en/api/ExTextInput.md) displays text being composed in an editor. |
| `MappingNotify` | Reload the keyboard mapping. |
| `ButtonPress`, `ButtonRelease` | Buttons 1, 2, and 3 correspond to the left, middle, and right buttons. `pt` and `lParam` hold window-relative coordinates. |
| Wheel buttons 4–7 | Handle presses only. Use `WM_MOUSEWHEEL` for vertical motion and `WM_MOUSEHWHEEL` for horizontal motion. The upper 16 bits of `wParam` carry +120 per notch up or right and −120 per notch down or left. |
| `MotionNotify`, `EnterNotify`, `LeaveNotify` | Movement and entry produce `WM_MOUSEMOVE`. Exit produces `WM_MOUSELEAVE`. Coalesce consecutive moves only when the window, buttons, and modifier states match. |
| `FocusIn`, `FocusOut` | Deliver `WM_SETFOCUS` and `WM_KILLFOCUS`. When a window loses focus or becomes hidden, release pointer capture and send the pressed button a release event marked `Ex_PtrCancelled` to prevent activation. |
| `Expose`, `GraphicsExpose` | Post `WM_PAINT` once on the last notification. Redraw the window to restore the exposed area. |
| `ConfigureNotify` | The main window lets the server handle resize requests. It receives the position and size applied by the server in `pt` of `WM_MOVE` and `sz` of `WM_SIZE`. After the first notification, it receives only changed values. Consecutive configuration notifications for the same window collapse into the last one. |
| `MapNotify`, `UnmapNotify` | Update visibility with `WM_SHOWWINDOW`. Skip image transfers while the window is hidden. |
| `ClientMessage` | Check `WM_PROTOCOLS` and the 32-bit format. `WM_TAKE_FOCUS` requests focus for a viewable window. `WM_DELETE_WINDOW` sends `WM_CLOSE` to that window. |
| `DestroyNotify` | Detach the window that the server already removed from the GUI thread's tracking. Avoid sending a second destroy request for the same window. |

[ExMsgFifo](../libex2/extk/exmessage.cpp) holds 256 messages.
`ExPostMessage()` copies the `ExMsg` under a lock.
Posts share a wakeup until the queue empties.
[ExWatch::dispatch()](../libex2/extk/exmodal.cpp) handles up to 64 messages per call and wakes the
watch again when it reaches that limit.
The GUI loop then handles up to 64 expired timers.
The queue discards entries whose receiver lifetime tokens have expired.
When full, it reclaims expired entries and preserves the order of the remaining messages.
The sender manages the memory referenced by pointers in `ExMsg`.
The [watch post queue](../libex2/excu/exwatch.h) stores callback and data addresses separately.

When the queue fills, the application retains the remaining messages for the current event and sends
them first on the next call.
Input that moves into Xlib during a display transfer may generate no further socket notification.
After the transfer, [LcdOut::onFlush()](src/lcdout.cpp) checks the queue again with
`onXeventSample(exWatchDisp, nullptr)`.
It also checks the queue when the window is hidden or the painted region is empty.

[DefWndProc()](../libex2/extk/exwproc.cpp) checks the window handle and lifetime, then dispatches to
filters, default processing, and handlers in that order.
A filter can cancel the default close action by returning `Ex_Break`.
[ExWindow](../libex2/extk/exwindow.cpp) posts `WM_QUIT` when the main window is destroyed.
Even if the X11 server destroys the window first, widget reclamation waits for the destroy
filters and handlers to finish.
[ExApp::collect()](../libex2/extk/exapp.cpp) uses links embedded in widgets to process window
detachment and widget reclamation.
It deletes widgets created with `create()` and returns owner-managed widgets to the function
registered with `setReclaimer()`.

### 6.2 Touch input on fb0

[WatchGui::startup()](src/watch.cpp) checks the stride and memory size of the 32-bit display.
Initialization stops if the device query or memory mapping fails.
For the touch range, the application checks `ABS_X/Y` first and falls back to `ABS_MT_POSITION_X/Y`
if the first range is invalid.

[WatchGui::on_ev2dev()](src/watch.cpp) retains the two selected axes and `BTN_TOUCH` state
across reads and determines the press, move, or release at `SYN_REPORT`.
It reads one nonblocking event only when the queue has space and holds the queue lock until
[PostPtrEvent()](src/message.cpp) calibrates and posts the sample.
When the queue fills, reading resumes on `EPOLLIN` after the next message dispatch.

A `SYN_DROPPED` event or end of input cancels a press already sent to the GUI.
A release event marked `Ex_PtrCancelled` stops the repeat timer without activating the button.
After input loss, the reader discards events up to and including the next `SYN_REPORT`, then reads
both axes again.
If an axis query fails, the reader waits for a new value for that axis.
End of input or a permanent read error unregisters and closes the device.

[Touch logging](src/tools.cpp) and axis queries run after the queue lock is released.
With logging enabled, a cancellation records `touch up -1 -1` with `cancelled` after the timestamp.
`EmitPtrEvent(WM_LBUTTONUP, -1, -1)` preserves the offscreen coordinates and sends a cancellation.

On a Linux host, run `bash appdemo/tests/watch_test.sh` from `extk-1.2/` to check
[modal loop entry](tests/watch_gui.cpp) and [synthetic touch input](tests/touch_gui.cpp).
A nonblocking pipe and memory canvas test resumption after the queue fills, cancellation, repeat
timer shutdown, and axis recovery.
Check device-specific rotation, axis inversion, and raw coordinate ranges on the physical panel.

### 6.3 Commands and watchdog

On Linux, the application accepts commands on standard input and `/tmp/appdemo.fifo`.
The Main Watch reads up to 511 bytes at a time and forwards the input to the GUI thread with
`gWatchGui.post()`.
The GUI thread assembles standard input into lines and treats each FIFO read as one command.
When the command callback finishes, it notifies the main thread so the next input can use the same
buffer.
If either receiving queue fills, a timer on the sending side retries in order every millisecond.
Each input retains its buffer until monitoring resumes.
At EOF, the application processes the last command even without a trailing newline and leaves
standard input unregistered.
Run `bash appdemo/tests/command_gui.sh` from `extk-1.2/` on a Linux host to
[test with two pipes](tests/command_gui.cpp) how retries and shutdown work when both queues are
full.
A blank line repeats the previous command.
If a file or FIFO already exists at the path on startup, the application leaves it untouched and
uses only standard input.
On exit, the application removes the FIFO only if the one it created is still at the same path.

| Command | [Result](src/appdemo.cpp) |
| --- | --- |
| `enum` | Prints the widget tree and visibility flags. |
| `dp`, `dprint` | Queries or changes the output level. Also accepts `gps` and `pkt` arguments. |
| `scrcap` | Sends `CMD_SCREEN_CAPTURE` in `WM_COMMAND`. The application code does not appear to finish saving a file for this command. |
| `cov` | Uses a separate list to check callback order, function replacement, interruption, and removal, then prints the results. |
| `halt` | Calls `gWatchGui.setHalt()` to request that the GUI loop stop. |

After opening `/dev/watchdog` and setting the timeout successfully, the [watchdog](src/wdmgr.cpp)
calls `WDIOC_KEEPALIVE` on the main thread once per second.
It requests 5,000 seconds when `_DEBUG` is defined and 5 seconds otherwise.
The supported timeout depends on the device.
The demo continues running if it cannot open the device.

## 7. Rendering and AppGl

When you drag the background image in the [main window](src/view/wndmain.cpp), the app
fills the exposed area with an opaque color.
The [test window](src/view/wndtest.cpp) background and `Draw Trace` outlines also use alpha 255.
The [in-memory display test](tests/render_fb0.cpp) checks that pixels outside the damage
region remain unchanged.

`DemoGl` names `ExglCtx` in the default EXGL build and `AppGl` in the Cairo build.
Both contexts draw into `canvas->fbo`.
The app guards `<appgl.h>` and native `cairo_*` calls with `#if CONF_CAIRO`.
Draw callbacks read widget state and paint only within the supplied region.
Create or delete widgets, change layout, visibility, or focus, and call `damage()` outside these
callbacks.

1. A widget's `damage()` records the changed region.
   [ExRender](../libex2/extk/exrender.cpp) draws widgets on [ExCanvas](../libex2/extk/excanvas.cpp).
2. Drawing callbacks use `ExglCtx` or [AppGl](../appcommon/appgl.h) to manage clipping and drawing state.
   EXGL draws each character in `toy` from a prebuilt bitmap, and Cairo transforms and draws glyphs.
3. [LcdOut::onFlush()](src/lcdout.cpp) gets the painted region from `render(painted)`.
   An empty region skips the transfer.
   For a changed region, the function clips to the bounding rectangle, rotates as needed, and
   composites onto the output surface.
4. EXGL copies pixels with its [output code](../libex2/exgl/exglpresent.cpp).
   If the shared EXGL region pool runs out, the last frame stays on screen until the application
   restarts.
   The Cairo build applies changes with `cairo_surface_flush()` on X11.
   Both builds transfer updated regions with `XPutImage()` on X11.
   With screen rotation, Cairo transfers the entire image.
   EXGL transfers the region returned by its output code.
   `XFlush()` sends the X requests.
   On fb0, the output surface uses mapped device memory.

For [fb0 output](src/lcdout.cpp), `fb0_rotate` controls pixel rotation.
EXGL accepts multiples of 90 degrees.
For 90- and 270-degree rotations on fb0, Cairo swaps width and height to align the rotation center.
[Touch input](src/message.cpp) applies `tch_rotate`, `tch_flip_h`, and `tch_flip_v` separately.
Check that input coordinates match the rotated output on the actual panel.

X11 windows can resize from 640×360 to 1280×720.
If the window manager ignores the size hints, the window filter requests a size within the range
again.
[WndMain](src/view/wndmain.h) keeps timers for text, popups, the backbuffer, and panels.
Each [ExTimer](../libex2/excu/extimer.h) receives a [WatchApp](src/watch.h) instance in `init()`.
On the main thread, [sampleToy()](src/view/wndmain.h) uses elapsed time to calculate the display
string, each character's vertical displacement, horizontal spacing scale, and opacity.
The initial delay is 1 ms and the repeat interval is 50 ms.
The GUI thread copies the latest values, releases the Main Watch lock, and updates the widgets.
It calls `toy.damage()` only when the text state changes.
On Linux, `gWatchGui.post()` sends the session number, and the GUI loop updates the display.
`gWatchGui` holds the callback and ignores notifications with the previous window's session number.
On Windows, `PostMessageW()` sends `WM_APP_FRAME` and the session number.
When the window filter receives the notification, it calls `flush()` to display the changes.
Only one notification can be pending at a time.
If posting fails, the application retries after 1 ms.
The application calculates the backbuffer button position, background offset, and left panel
position in 25 ms steps.
The panel reverses direction when its y-coordinate exceeds 480 or falls below 0.
After a restart or layout change, motion resumes from the position and direction shown on screen.
The timer interval and the actual display interval can differ.

The following details apply only to Cairo builds.
See the [EXGL guide](EXGL.en.md) for supported functions and shape restrictions.

[AppGl](../appcommon/appgl.h) saves and restores the native drawing context.
The app uses `cairo_*` functions directly and links [appgl.cpp](../appcommon/appgl.cpp)
with Cairo and FreeType.

## 8. Files and resource lifetimes

| Resource | Use and cleanup |
| --- | --- |
| `ex2demo.ini` | The main thread reads the file in the working directory. It saves settings after the GUI thread exits only if the GUI device and display output were ready. |
| `.fonts` and `.images` | The default EXGL configuration reads both packs from the executable directory. See [Building and deploying](EXGL.en.md) for filenames. |
| [res/font](res/font/) | Cairo builds load NanumGothic, NanumGothicBold, NanumSquareB, and NanumSquareEB. |
| [res/img](res/img/) | Without an image pack, the application loads `S01090.bmp` and `S01051.PNG`. On Linux, it searches `../../res`, `../res`, and `res` in that order. |
| XImage | The display code allocates the pixel buffer. It detaches the output, releases the buffer, and clears `data` to prevent a double free when XImage is destroyed. |
| X11 input method | A focus change releases the previous input context. The application releases the input context and input method before closing the display connection. |

## 9. Constraints and operating considerations

- Window coordinates, the canvas, bits per pixel, and stride must be consistent.
  X11's 24-bit color depth can differ from the number of bits stored per pixel in XImage.
- On Linux, [initEnv()](src/env.cpp) stores the working directory path in a `std::string`.
  If fonts or images are missing, check the selected path in the `res.path` log.
- Both build configurations include debug output.
  Record the build configuration, log level, resolution, and display device when measuring
  performance.

## 10. Requirements and open items

| ID | Verified functionality in the current implementation | Related checks |
| --- | --- | --- |
| FR-01 | Environment and resource initialization and GUI loop startup | VT-01, VT-02, VT-09, VT-17 |
| FR-02 | Title, menus, panels, and demonstration content | VT-01, VT-03, VT-12 |
| FR-03 | Panel movement and animation controls | VT-05, VT-10, VT-13 |
| FR-04 | Pointer and keyboard input, focus, and modal dialogs | VT-03, VT-04, VT-06, VT-07, VT-11 |
| FR-05 | Touch device and FIFO commands | VT-02, VT-08 |
| FR-06 | Watchdog refresh | VT-10 |
| FR-07 | Window and device cleanup and saving settings on exit | VT-09, VT-11, VT-18 |
| FR-08 | Running external `appcore` self-tests and displaying results | VT-14 |
| FR-09 | Four TCP channels to one local server, per-channel replies, and configuration changes during operation | VT-15, VT-16 |
| FR-10 | Rotated output in both builds and damage recovery | VT-17, VT-18 |

For a product, decide which commands each menu runs, how widely settings apply, which devices and
screen rotations to support, how to manage the FIFO, and whether to support multiple instances.
Product requirements should define acceptable input latency, memory limits, device recovery, and
data retention.

## 11. Verification procedure

Run these commands from `extk-1.2/` on an x86-64 Linux host.
The X11 tests use Xvfb and xauth.

```sh
make -C libex2/exux CONF_X11=n test
make -C libex2/exux CONF_X11=y test
xvfb-run -a -s '-screen 0 1680x1050x24' make -C libex2/exux CONF_X11=y test-x11
make -C appdemo CONF_X11=n RELEASE_BUILD=y both
bash appdemo/tests/render_test.sh out/rel
make RELEASE_BUILD=y appcore
g++ -std=c++17 -fno-rtti -fno-exceptions -DCOUNT_ALLOC \
    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free \
    -Iappdemo/src -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    appdemo/tests/coretest.cpp appdemo/src/coretest.cpp \
    out/rel/libex2_fb0_x64.a -pthread -o out/rel/appdemo_coretest
out/rel/appdemo_coretest
```

The [rendering tests](tests/render_test.sh) exercise the fb0 output paths from both the EXGL
and Cairo builds above with a memory buffer.
The EXGL tests also check font and image packs, bitmap operations, region capacity, and widget
lifetimes.

The [appcore integration test](tests/coretest.cpp) uses the static fb0 EXGL library built above.
It first supplies timestamps to check expiration at the deadline, reordered and duplicate
replies, saturation at 64 slots, missing replies, and rejection of replies from a prior session.
It then checks that one external `appcore` server replies on four connections to the same port and
that the packet rate and payload size can change during communication.
On the same connections, it tests 10,000 packets per second, unlimited throughput with 64 KiB
payloads and 64 outstanding requests, and a return to normal mode, in that order.
Each stage checks sequence numbers and cumulative payload sizes.
Once the worker is ready, the test checks heap activity during channel creation, configuration
changes, and the first exchanges after restart.
It also checks that a broken connection while waiting for replies cancels a settings change.
The test then checks duplicate or missing self-tests, totals, invalid executable paths, and ports.
It also checks fragmented `READY` and `SET` responses, rejected settings, and mismatched
acknowledgments.
See VT-14 and VT-15 below for the on-screen checks.

| ID | Actions and expected results |
| --- | --- |
| VT-01 | Start with the defaults and check the title, menus, two panels, and background. |
| VT-02 | Change the window size and locale in a copy of the configuration file and restart. Check rotation and touch calibration on the board. |
| VT-03 | Drag the background, bottom panel, and backbuffer viewer. On Windows and X11, drag the title widget to move the window, double-click to toggle the border, and double-click again to restore the original state. |
| VT-04 | Check focus and activation with the arrow keys, Tab in both directions, Space, and Enter. |
| VT-05 | Show, hide, and move the right panel. Start and stop the left panel's timer. |
| VT-06 | Open a menu and check that the background gradually darkens. Check keyboard navigation, closing with Esc, and quitting with File → Exit. |
| VT-07 | Open Setup and return to the previous screen with the close button or Esc. |
| VT-08 | Send `enum`, `dp`, a blank line, and `halt` one line at a time from the terminal or FIFO. |
| VT-09 | Set `DISPLAY` to an unreachable display and check for a failure exit and FIFO cleanup. |
| VT-10 | Run on hardware for an extended period and measure CPU usage, memory, refresh rate, input latency, and watchdog behavior. |
| VT-11 | The [X11 tests](../libex2/exux/tests/x11/events.cpp) check input targeting across two windows, wheel direction, focus cancellation, queue saturation, close refusal, external destruction, and reentry into `collect()` during a destroy callback. |
| VT-12 | The [Cairo tests](../libex2/exux/tests/cairo.cpp) and [text and path tests](../libex2/exux/tests/utf8.cpp) check pixels, PNG stream errors, matrices, patterns, glyphs, and file paths containing Korean characters. |
| VT-13 | The [animation tests](tests/animation.cpp) check pauses in text movement, string replacement, final popup opacity, and backbuffer and panel movement boundaries. |
| VT-14 | Select `Right Panel` and then `Run appcore` to check the 12 verdicts and totals. Try pressing the button again during the test, stopping and restarting the test, and checking the message when the executable is missing. |
| VT-15 | Select `Connect 4` and check that all four terminals display the same server port and their own replies. Change the rate and size on the `TCP` tab of `Setup` and check the `pps` and `B` displays. Select `Disconnect` and verify that the server exits and the panel returns to its previous position. |
| VT-16 | In `Setup`, press `F2` → `End` to enable the stress test. Select 64 outstanding requests, a target of 120 FPS, and 32 layers. Return to `F1`, select unlimited transmission and 65,536 bytes, and check `RX MiB/s` and `ERR`. Turn the test off with `F2` → `Home` and verify that the port and reply sequences persist while the transmission settings revert. |
| VT-17 | The [fb0 rotation test](tests/render_fb0.cpp) reads `fb0_rotate` after a long comment and rotates an 80×48 memory display by 0°, 90°, 180°, 270°, and −90°. It checks the red pixel’s position and the remaining pixels in both builds. |
| VT-18 | The [GUI storage tests](tests/gui_storage.cpp) check that damage storage overflow repaints the entire 8×8 area and that widgets return to their owner only after all subtree destruction callbacks finish. |

### 11.1 Previous test runs

Tests on a Linux host with Xvfb covered resizing, hiding and restoring the window, and shutdown.
The EXGL tests used an 800×480 window with two settings per channel, 10 packets per second at 256
bytes and 1,000 packets per second at 4,096 bytes.
All four channels displayed `ERR 0` under both conditions.
The tests also covered restarting after disconnection and exiting the application.

On Windows, Visual Studio 2026 built the x64 Debug and Release EXGL configurations.
On native Windows, `Run appcore` in `appdemo` reported ten passes and two skips.
The skipped tests were `local` and `serial`.
Tests with four channels connected covered changing the rate and size, resizing the window, and
running self-tests.
When disconnecting or exiting, verify that the single server process and the `WatchNet` thread stop.

The i.MX8 X11 and fb0 executables were cross-compiled, and the Cairo and X11 event tests passed
under AArch64 QEMU.
Display, touch, and watchdog behavior still require checks on the physical board.
