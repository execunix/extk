# appdemo

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [Implementation walkthrough](#implementation-walkthrough) · [한국어](../../ko/app/appdemo.md)

`appdemo` demonstrates the user experience (UX) features of `libex2`. Move focus between widgets or open a modal dialog to see how the screen changes.

## Implementation walkthrough

| Chapter | Key functions |
| --- | --- |
| [01 · Startup and the first frame](appdemo-01.md) | `WatchApp::runApp()` · `ExApp::runGui()` · `WatchGui::runGui()` · `WndMain::start()` |
| [02 · The widget tree and panel layout](appdemo-02.md) | `initBtn()` · `WndMain::onLayout()` |
| [03 · Button input and focus navigation](appdemo-03.md) | `onActBtns()` · `moveFocus()` |
| [04 · Popup menus and modal dialogs](appdemo-04.md) | `showPopup()` · `gWatchGui.runModal()` |
| [05 · Timers and screen updates](appdemo-05.md) | `sampleToy()` · `onDrawToy()` |
| [06 · Console commands and shutdown](appdemo-06.md) | `WatchApp::on_cmdline()` · `cmdline_coverage()` · `setHalt()` |

## Synopsis

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

Run from `extk-1.2/` on x86-64 Linux. In the default GUI mode, the main thread handles common I/O, and the GUI thread manages windows and widgets. Pass `--watch-pilot` to [test the watches](#watch-pilot) without a display.

## watch-pilot

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin --watch-pilot)
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin --watch-pilot-batch)
```

Run the [watch pilot](../../../../appdemo/src/watchpilot.h) without a display in Linux X11 or framebuffer builds. [ExWatchGroup](../api/ExWatch.md#exwatchgroup) assigns eight inputs to two workers. A 1 ms timer on the Main Watch starts each round after all previous replies have arrived. With `--watch-pilot`, each worker submits its replies with [post()](../api/ExWatch.md#post).

After 64 successful rounds, the application prints `watch-pilot PASS replies=512 loads=14/14` and returns `0`. The application returns `EXIT_FAILURE` if setup, I/O, posting, or validation fails or the test times out. The two `loads` values give the total weight assigned to each worker.

With `--watch-pilot-batch`, each worker groups its four replies from the same round in a single `postBatch()` call. The 512 replies take 128 submissions. Success prints `watch-pilot-batch PASS replies=512 loads=14/14`. Use individual posts when the first reply needs immediate handling.

## Description

The default window is 800 × 480 pixels and contains a menu and button panels. The right panel starts hidden.
The [main window](../../../../appdemo/src/view/wndmain.cpp) registers [timers](../api/ExTimer.md#start) for the text, menus, back buffer, and left panel with `gWatchApp`. The main thread computes values from elapsed time, and the GUI thread applies them to the widgets and updates the display.
Use the buttons to move a panel or outline the repainted rectangles to see which areas the application [redraws](../api/ExWindow.md#render).

![The appdemo window with both side panels visible after selecting Right Panel on the bottom row](img/appdemo-panels.png)

Click `Right Panel`, the second button in the bottom row. The right panel (`pan2`) appears as shown. The first two of the six buttons on the right are `Run appcore` and `Connect 4`. Select `Right Panel` again to hide the entire panel.

The `enum` command prints widget names such as `btns0-1` (`Right Panel`), `btns2-0` (`Run appcore`), and `btns2-1` (`Connect 4` or `Disconnect`). Some earlier screenshots in the code walkthrough also show these names.

Run the Linux examples from `extk-1.2/appdemo/`. The application reads and writes `ex2demo.ini` in the working directory.
In the default EXGL build, the [resource loader](../../../../appdemo/src/res.cpp) looks for the `.fonts` and `.images` packs beside the executable.
If the application fails to start because a pack could not be opened, check the pack files and the `EXGL_FONTS` and `EXGL_IMAGES` settings.
Linux builds that load the original images check `../../res`, `../res`, and `res` in that order relative to the [working directory](../../../../appdemo/src/env.cpp). The terminal shows the first directory found as `res.path`.

The X11 window supports sizes from 640 × 360 through 1280 × 720. The application suspends image uploads while hidden and refreshes the window on remap.
On the GUI thread, [`gWatchGui`](../../../../appdemo/src/watch.cpp) uses [onXeventSample()](../api/Global.md#onxeventsample) to distinguish keys, committed characters, pointer buttons, and wheels. Losing focus cancels a pending button action. The [design document](../../../../appdemo/SDD.en.md) describes the input and display order.

### RTTI and exceptions

On Linux, run `make appdemo CONF_RTTI=n CONF_EXCEPTIONS=n` from `extk-1.2/` to disable both features. Both options default to `y`. Build the app and libraries that share a class hierarchy with matching settings. The Visual Studio 2022 and 2026 projects use the Unicode character set and `/utf-8`. Pass `/p:CONF_RTTI=n /p:CONF_EXCEPTIONS=n` to MSBuild for the same profile. Strings use UTF-8 internally and UTF-16 at the Win32 boundary.

### EXGL

Linux `make appdemo` and the Visual Studio appdemo project default to [EXGL](../../../../libex2/exgl/exglctx.cpp). On Linux, the EXGL executable uses the `_exgl` suffix. The EXGL and Cairo builds of `appdemo` use the same `libex2`. On Linux, `make -C appdemo both` builds the two versions in sequence. In MSBuild, pass `/p:CONF_CAIRO=y` to select Cairo. EXGL draws pixels on the CPU and uses [ExglCtx](../api/AppGl.md#exglctx). Line joins and text positions may differ from Cairo.

On the build host, [exgl_bake](../../../../appdemo/tools/exgl_bake.cpp) uses FreeType to generate glyph bitmaps. When you cross-compile with an SDK that sets `PKG_CONFIG_SYSROOT_DIR`, the build uses the host's `/usr/bin/pkg-config` without the SDK search paths. To select the host tools explicitly, set `HOSTCXX` and `HOST_PKG_CONFIG`. The default pack includes 95 printable ASCII characters and the seven Hangul syllables in “세계로한글콜백”. Missing glyphs appear as `?`.

The application loads the font pack and background images and prepares the canvases and output buffers before entering the main loop. EXGL draws pixels, including alpha-blended images, without dynamic allocation. Widget creation, popups, and external libraries may still allocate memory. The [EXGL guide](../../../../appdemo/EXGL.en.md) describes how to add glyphs and lists the fixed storage limits.

To supply a pack from memory, call [exglLoadFonts(data, bytes)](../../../../libex2/exgl/exglfont.h). Before starting the drawing threads, check each label with `exglHasGlyphs(text)`. Keep the bytes at a fixed address and leave them unchanged until `exglFreeFonts()`. Call that function after stopping the drawing threads and detaching the font faces. To supply the pixel memory as well, initialize [ExCanvas](../api/ExCanvas.md#init) with [ExImage::Buffer](../api/ExImage.md#init).

On 64-bit targets where automatic vectorization has little effect, set `EXGL_SIMD=packed` to test [image blending](../../../../libex2/exgl/exglblend.h). This path uses portable C++17 to process two ARGB32 pixels in a single 64-bit integer without CPU-specific SIMD intrinsics. The default `auto` mode never selects this path. On 32-bit targets, `packed` falls back to `scalar`.

## Controls

On Windows and X11, use the 36-pixel-high [title widget](../../../../appdemo/src/view/wndtitle.cpp) directly above the menu to control the main window. If the window is maximized, restore it first. The fb0 build does not support moving the window or toggling its border with the title widget.

| Input | Action |
| --- | --- |
| Drag the title widget with the left mouse button | Move the main window. |
| Double-click the title widget with the left mouse button | Show or hide the system title bar and window border. The title widget stays visible. |
| Arrow keys, `Tab`, `Shift+Tab` | Move focus between buttons and panels in the main window. |
| `Home`, `Backspace` | Move focus to the first button on the left panel. |
| `Space`, `Enter` | Activate the focused widget. |
| Bottom panel, `List Widgets` | Traverse the widget tree in both directions and print the results to the terminal. |
| Bottom panel, `Right Panel` | Show or hide the right panel. |
| Bottom panel, `Move Left`, `Move Right` | Move the right panel 10 pixels to the left or right. Press and hold to repeat. While the four channels are active, the panel stays to the left of the terminals. |
| Left panel, `Animate` | Start or stop automatic movement of the left panel. |
| Left panel, `Setup` | Open the [Setup](../../../../appdemo/src/view/wgtsetup.cpp) dialog. Use `TCP` to configure the [four channels](#connect-4) and [Stress Test](#stress-test) to adjust network and rendering load. Drag the title bar to move it. To close it, [click `×` at the top right or press `Esc`](appdemo-04.md). |
| Left panel, `Cursor` | On Windows, start or stop the timer that moves the pointer back and forth once a second. |
| Left panel, `Test Window` | Initialize [WndTest](../../../../appdemo/src/view/wndtest.cpp). On Windows, a second window opens. Select `Close` at the bottom to close it. |
| Left panel, `Hold to Log` | Press and hold to log the repeat count. |
| Left panel, `Draw Trace` | Toggle colored outlines around the rectangles being repainted. |
| Right panel, `Run appcore` | Run the [appcore self-tests](#run-appcore) and display the results in the center of the main window. |
| Right panel, `Connect 4` / `Disconnect` | Open or close [four TCP connections to one local server](#connect-4). |
| `Stop` or `Esc` during a run | Stop the tests and close the results widget. |
| `Close` or `Esc` after a run | Close the results widget. |
| [File → Exit](../../../../appdemo/src/view/wgtmenu.cpp), `Exit` on the bottom panel, or `Esc` in the main window | Exit the application. |

On Windows, the application hides the system title bar and border when it starts at normal size. When it restarts maximized, it shows them so you can use the Restore button. On X11, the window manager sets their initial visibility and may ignore requests to change it. The application does not save border visibility on exit.

While the application is running, send commands one line at a time on standard input or `/tmp/appdemo.fifo`. The Main Watch reads the input and calls `gWatchGui.post()` to run the [command callbacks](appdemo-06.md) on the GUI thread.
Use `enum` to print the list and count of widgets, `dp` to print the debug output level, and `halt` to request shutdown.
Use `cov` to run the [callback checks](appdemo-06.md#follow-the-input-buffer-into-the-callbacks).
An empty line repeats the previous command.

## Environment

| Variable | Description |
| --- | --- |
| `DISPLAY` | Selects the X server for [X11 initialization](../../../../libex2/extk/exapp.cpp). If unset, the application tries `:0.0`. The default screen must use 24-bit or 32-bit `TrueColor`. |
| `CONF_X11` | Pass `CONF_X11=y` to `make` when [building](../../../../appdemo/Makefile) for X11. The default backend is fb0. |
| `CONF_CAIRO` | In GNU Make and MSBuild, `n` (default) selects EXGL. With `y`, `appdemo` compiles [appgl.cpp](../../../../appcommon/appgl.cpp) and links Cairo. |
| `CONF_IMM_PACK` | Defaults to `y` for EXGL. EXGL with `n` and all Cairo builds need the original BMP and PNG files and both decoders. GNU Make stops these builds if either decoder is disabled. |
| `CONF_IMM_BMP`, `CONF_IMM_PNG`, `CONF_IMM_JPEG` | Each option defaults to `y`. The PNG option also controls saving. |
| `CONF_IMM_GIF` | Defaults to `y`. Set it to `n` to disable GIF decoding in the app. With either setting, the host tool `exgl_bake` can pack the [first frame of a GIF](../api/ExImage.md#load). |
| `CONF_IMM_TIFF` | Defaults to `y`. Set it to `n` to disable TIFF decoding in the app. With either setting, the host tool `exgl_bake` can pack the [first page of a Classic TIFF file](../api/ExImage.md#load). |
| `EXGL_IMAGES` | Set the path to an alternative `.images` file at runtime. |
| `EXGL_SIMD` | Select the shared bitmap and EXGL image blending implementations at build time. `auto` (default) selects ARM NEON, x86 SSE2, or portable C++ based on the compiler target. `scalar` disables explicit SIMD code. `packed` processes pixel pairs on 64-bit targets and uses `scalar` on 32-bit targets. `neon` requires an ARM NEON target and a device that supports NEON. |
| `APPDEMO_BG_ALPHA` | Set the Linux background widget opacity at startup as a decimal integer from 0 to 255. The default is 75%. An invalid value keeps the default. |
| `APPDEMO_APPCORE` | Path to the executable for `Run appcore` and `Connect 4`. If unset, the application searches the [default locations](#connecting-to-appcore). |
| `APPDEMO_CORE` | Set the numeric IP address and port of the [appcore](appcore.md) TCP server, for example `127.0.0.1:5000`. An empty value disables only the connection shown in the title widget. An invalid address or port causes initialization to fail. See the [connection example](#appcore). |
| `EXGL_FONTS` | Set the path to an alternative `.fonts` file at runtime. |

## Files

| Path | Purpose |
| --- | --- |
| `./ex2demo.ini` | The [configuration loader](../../../../appdemo/src/env.cpp) reads the window size, locale, screen rotation, touch orientation, and other settings. If the file is missing, the application uses defaults. It writes the settings to the working directory on normal exit. On Linux, a read error leaves the existing file intact and the application exits with `EXIT_FAILURE`. |
| [`appdemo/res/font/`](../../../../appdemo/res/font/), [`appdemo/res/img/`](../../../../appdemo/res/img/) | The default EXGL build reads fonts and images on the build host. Cairo loads them at runtime. |
| `.fonts`, `.images` | Keep the font pack and [image pack](../../../../appdemo/tools/exgl_images.cpp) beside the executable. Replace `_a.bin` or `.bin` on Linux or `.exe` on Windows with each extension. |
| `/tmp/appdemo.fifo` | The [input handler](../../../../appdemo/src/watch.cpp) creates an owner-only FIFO and removes it on exit. If a file or FIFO already exists, the application leaves it in place and reads commands only from standard input. |
| `/dev/watchdog` | Both builds try to open the [watchdog](../../../../appdemo/src/wdmgr.cpp) device. The application continues if the open fails. If it succeeds, the application sets a timeout and requests deactivation on exit. |
| `/dev/fb0`, `/dev/input/event2` | The fb0 build uses these devices for display output and touch input, respectively. The [display code](../../../../appdemo/src/lcdout.cpp) uses 32-bit ARGB pixels and the driver's row stride. Startup fails if the display cannot be mapped or the touch axis ranges are unavailable. If the queue fills, the [touch handler](../../../../appdemo/src/watch.cpp) resumes reading when space becomes available. Lost input or a device disconnect [cancels](../api/Global.md#ex_ptrcancelled) the current press and stops button repeat. |

## Exit status

After successful cleanup, the [entry point](../../../../appdemo/src/appdemo.cpp) returns the result of [ExMainLoop()](../api/Global.md#exmainloop). If any callback registrations remain, the application returns `EXIT_FAILURE`.
The app returns `0` on normal exit and `EXIT_FAILURE` if it cannot initialize the Main Watch, X11 connection, output surface, or main window, or if it catches a runtime exception.
With either renderer, the app returns `EXIT_FAILURE` before entering the main loop if it cannot load the required fonts or background images or start the GUI thread. Builds with exceptions disabled omit `catch` from the entry point. A failure to save settings does not affect the exit status.

## Examples

Start each example in `extk-1.2/`.

### Observe panel movement on X11

Both the `appdemo` target in the [top-level Makefile](../../../../Makefile) and `make -C appdemo` use the [app's build rules](../../../../appdemo/Makefile) to prepare the selected `libex2` library. The default is static linking. Set `LINK_LIBEX2_AR=n` to use the shared library.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

Select `Right Panel` to show the right panel. Select `Draw Trace`, then press and hold `Move Left` to see which areas the application updates as the panel moves. Press `Esc` to exit.

### Connecting to appcore

| What to check | How to start | Where to look |
| --- | --- | --- |
| All 12 self-tests | `Right Panel` → [Run appcore](#run-appcore) | Verdicts and totals in the center of the main window |
| Four channels to one local server | `Right Panel` → [Connect 4](#connect-4) | Four translucent terminals on the right |
| One server already running | [Set `APPDEMO_CORE` to the address and port](#appcore) and start `appdemo` | `TX`, `RX`, `RTT`, and `ERR` in the title widget |

Both buttons start `appcore` automatically. If the executable is outside the default locations, set `APPDEMO_APPCORE` to its path. You can use the title widget and the four terminals at the same time.

On x86-64 Linux with X11, build both applications separately and start `appdemo` from `extk-1.2/`.

```sh
make appcore
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

Both buttons use the same [executable lookup function](../../../../appdemo/src/coretest.cpp). If `APPDEMO_APPCORE` is set, the function uses that path. Otherwise, the function searches the following locations.

| Build environment | Default locations |
| --- | --- |
| x86-64 Linux | Look for `appcore_linux_x64_a.bin` and then `appcore` next to the `appdemo` executable. The example above uses `out/dbg/`. |
| Windows | Look for `appcore.exe` and then `appcore_win32_x64_a.exe` next to the `appdemo` executable. |
| Visual Studio 2022 or 2026 | If neither file is present, look for `appcore.exe` in `appcore/x64/Debug/` or `appcore/x64/Release/` in the same solution. Build both projects with the same x64 configuration. |

### Run appcore

Select `Right Panel` at the bottom, then `Run appcore` at the top right. The [launcher](../../../../appdemo/src/coretest.cpp) starts [appcore](appcore.md#controls) without arguments. It writes `selftest` and a newline to the child’s standard input through a private pipe, closes the write end to signal EOF, and reads the results from standard output. The [translucent results widget](../../../../appdemo/src/view/wgtcoretest.cpp) shows the `PASS`, `FAIL`, and `SKIP` totals at the top. Below the totals, two columns show the verdict for each of the 12 tests. Each test that ran also shows its duration.

Other widgets remain interactive. Selecting `Run appcore` during a run does not start another process. You can run the tests again after they finish or you stop them. If the tests take longer than 60 seconds, the application stops the run and reports a timeout.

When the child exits, [CoreReport](../../../../appdemo/src/corereport.h) checks that each of the 12 [self-tests](../../../../appcore/src/protocol.h) appears exactly once and compares verdict counts with one final `SUMMARY` and the exit code. Only `local` and `serial` on Windows may report `SKIP`. It expects 1 if any test failed and 0 otherwise. The widget shows `Incomplete report` for a mismatch and `No test results` if there are no verdicts.

![The results widget shows all 12 appcore self-tests passing in the X11 EXGL build](img/appdemo-selftest.png)

The screenshot shows a run on x86-64 Linux under WSL with Xvfb. Windows skips `local` and `serial`. The self-tests run without `APPDEMO_CORE` or a separate TCP server.

### Connect 4

Select `Right Panel` at the bottom, then `Connect 4`, the second button on the right. Four translucent terminals appear in a 2 × 2 grid on the right half of the main window. The animation continues behind them, and the right panel moves to the left of the terminals.

![Four translucent terminals over the animation in a 2 × 2 grid, with the Disconnect button to their left](img/appdemo-channels.png)

Each [terminal](../../../../appdemo/src/view/wgtchannels.cpp) shows the channel number and connection status at the top. Once connected, all four terminals show the same server port next to `TCP`. Rows scroll up with the reply sequence number (`RX`), payload size in bytes (`B`), and round-trip time. Times appear in microseconds (`us`) for replies under 10 milliseconds and in milliseconds (`ms`) for slower replies.

The footer shows replies received per second (`pps`) and errors (`ERR`). When the sequence number grows long or the terminal becomes narrow, the latest payload size moves to the footer. Each channel keeps up to 64 recent replies.

Select `Setup` on the left. In the first tab, `TCP`, use `−` or `+` to step through the presets. On the keyboard, use `Tab`, `↑`, or `↓` to select a setting and `←` or `→` to change it. `Home` and `End` select the minimum and maximum values, respectively.

| Normal mode TCP setting | Presets | Default |
| --- | --- | --- |
| `Target rate` in packets/s per channel | 1, 2, 5, 10, 20, 50, 100, 250, 500, 1000 | 10 |
| `Packet size` in payload bytes (excluding the [24-byte header](../../../../appcore/src/protocol.h)) | 1, 8, 32, 64, 128, 256, 512, 1024, 2048, 4096 | 256 |

With the defaults selected, press `+` next to `Packet size` once. Once all four channels verify their outstanding replies, `appdemo` sends the new settings once. After the server confirms the change, the port stays the same, `RX` keeps increasing, and the payload size changes from `256 B` to `512 B` in each terminal.

When you select `Disconnect`, `WatchNet` closes all four connections and its worker thread exits. The button panel returns to its original position. The GUI timer checks when the server process exits.

### Stress Test

Open `Setup` on the left and press `F2` and then `End` to enable stress testing. The title widget displays `STRESS` and live measurements. The test starts disabled. You can adjust its three presets while it is `Off`.

![Stress Test with four translucent layers, a 60 FPS target, and no TCP connections](img/appdemo-stress-setup.png)

| [Setting](../../../../appdemo/src/view/wgtsetup.cpp) | Choices | First use |
| --- | --- | --- |
| `In flight per channel` | 1, 2, 4, 8, 16, 32, or 64 outstanding requests per channel | 8 |
| `Target FPS` | 30, 60, or 120 screen updates per second | 60 |
| `Blend layers` | 0, 1, 2, 4, 8, 16, or 32 translucent layers over the background | 4 |
| `TCP` → `Target rate` | Adds 2,000, 5,000, 10,000 pps, and `Unlimited` to the normal presets | Previous value |
| `TCP` → `Packet size` | Adds 8,192, 16,384, 32,768, and 65,536 bytes to the normal presets | Previous value |

1. To test rendering alone, leave the four channels disconnected and adjust `Target FPS` and `Blend layers`. Select `0` to disable extra blending.
2. To add traffic, build both applications from the same version and select `Right Panel` → `Connect 4`. In `Setup`, press `F2` to set the request window and `F1` to set the rate and payload size. Press `↓` for the next field and `End` for the maximum. `Unlimited` still respects the request window and socket buffer limits.
3. `Esc` closes the dialog. `Disconnect` ends the traffic test while rendering continues. In `Setup`, press `F2` and then `Home` to disable stress testing and restore the previous TCP settings with one outstanding request per channel.

![Four terminals and live measurements at unlimited rate, 64 KiB payloads, 64 outstanding requests per channel, a 120 FPS target, and 32 layers](img/appdemo-stress.png)

Both screenshots use an 800 × 480 window with the EXGL Release build on x86-64 Linux under WSL and Xvfb. The [measurements](../../../../appdemo/src/view/stressmeter.cpp) update about once a second. If `APPDEMO_CORE` is set, its connection stays open and the title widget shows its status again when you disable the test.

| Display | Measurement |
| --- | --- |
| `APP CPU` | CPU time for `appdemo` as a percentage of elapsed time across all logical processors. Excludes the `appcore` process. |
| `FPS` | Scheduled updates that reached the title drawing callback per second, followed by the target. The monitor refresh rate can differ. |
| `RX pps`, `RX MiB/s` | Total validated replies and received payload bytes per second across the four channels. Excludes sent bytes and headers. |
| `RTT ms` | Mean round-trip time of all replies validated in the sampling interval. |
| `ERR` | Cumulative communication errors and client initialization failures across all four channels, plus one if the shared server has stopped. |

### Four-channel architecture

![The appdemo GUI thread controls one server over pipes. Each application has one WatchNet worker monitoring four sockets connected to the same server port.](img/appdemo-appcore.svg)

[View original](img/appdemo-appcore.svg) · [Connection and settings sequence](appcore.md#four-channel-sequence)

`Connect 4` locates the [executable](#connecting-to-appcore) and starts one `appcore` process without arguments. Each application has one `WatchNet` thread managing the sockets. `appdemo` connects four sockets to one port assigned by the operating system on `127.0.0.1`. The [TCP server](appcore.md#concurrent-tcp-connections) registers all four accepted sockets with the same `IoMux` and supports up to 16 simultaneous connections. The Main Watch handles the [TCP connection shown in the title widget](#appcore) independently when `APPDEMO_CORE` is set.

`appdemo` exchanges [control commands](appcore.md#controls) and responses over separate anonymous pipes connected to the child’s standard input and standard output. Test data travels over TCP. On Linux, `/tmp/appdemo.fifo` is a separate channel for commands addressed to `appdemo` itself.

| Action | Child’s standard input | Child’s standard output and effect |
| --- | --- | --- |
| Start the server | `tcp listen 0` | `appdemo` reads the server port from `READY tcp <port>`. |
| Set or change the rate and size | `set <pps> <payload_bytes>` | Transmission starts or resumes after `SET tcp <pps> <payload_bytes>` confirms both values. The default response is `SET tcp 10 256`. |
| [Stress Test](#stress-test) | `set <pps> <payload_bytes> <window>` | [All three values must match](appcore.md#four-channel-sequence) before transmission. `0` pps means unlimited. |
| `Disconnect` | `halt` | The shared server exits. |

The [GUI thread](../../../../appdemo/src/view/wgtchannels.cpp) checks channel state every 33 ms in normal mode and at the target frame rate during a stress test. [`WatchNet::syncChannels()`](../../../../appdemo/src/watchnet.h) passes the shared settings and copies the latest replies for all four channels under one lock. `WatchNet::applyChannels()` manages the sockets on the worker thread. The GUI thread releases the lock before drawing the terminals that changed.

[gWatchNet](../../../../appdemo/src/watch.cpp) uses a static `WatchNet::Storage`. Its [watch storage](../api/ExWatch.md#init) holds 64 I/O slots and 64 queue entries. Each of the [four channels](../../../../appdemo/src/watchnet.h) has its own input ring, output ring, and [outstanding request records](appcore.md#outstanding-requests-and-deadlines). The channels share one frame buffer because the same watch processes their callbacks one at a time.

In normal mode, [CoreClient](../../../../appdemo/src/coreclient.h) verifies each reply before sending the next request on that channel. The default combined target is 40 pps. The `pps` field in the server’s `status` output shows the target per channel. The terminal footer shows validated replies per second.

When you change settings, all four channels stop if any channel failed to initialize or is retrying. Requests left unverified on a broken connection remain unverified after reconnection. The application also withholds new settings in this case. Select `Disconnect` and then `Connect 4` to start a new session.

| Display | What to check |
| --- | --- |
| `Connecting` | Wait for server startup, settings confirmation, and the TCP connection. |
| `Retrying` | The TCP connection or reply check failed. The client retries after one second. |
| `Stopped` | If one channel stops, check for a socket initialization error. If all four stop, check the executable path, `WatchNet`, and the [server acknowledgment](appcore.md#four-channel-sequence). After resolving the problem, select `Disconnect` and then `Connect 4` to restart the server. |

### appcore

The title widget in the main window shows `appcore TCP`, requests sent (`TX`), replies validated (`RX`), the latest round-trip time (`RTT`, ms), and errors (`ERR`).
On x86-64 Linux with X11, start both terminals in `extk-1.2/`. Run [appcore](appcore.md#examples) as a TCP server in the first terminal.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --server --test tcp --port 5000
```

When the server prints `READY tcp 5000`, run these commands in the second terminal.

```sh
make CONF_X11=y appdemo
(cd appdemo && APPDEMO_CORE=127.0.0.1:5000 ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

The [CoreClient](../../../../appdemo/src/coreclient.h) on the Main Watch sends a request with a 256-byte payload and waits 100 ms after validating the reply before sending the next request.
Press `Ctrl+C` in the first terminal to stop the server and see `retry`. If a connection or reply takes longer than three seconds or an error occurs, the client retries after one second.
After the server restarts, the new session starts at sequence number 1 and keeps the cumulative counters. The [GUI thread](../../../../appdemo/src/view/wndmain.cpp) updates the title widget when the latest status changes.

### Inspect the visibility of the right panel

Start the X11 demo and wait for its window to open. While this instance owns `/tmp/appdemo.fifo`, run the following command in a second terminal. Select `Right Panel` and repeat the command.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

In the terminal running the demo, `[ ] pan2` changes to `[*] pan2`. Both listings end with `enum: total 31 widgets`. The child buttons stay in the tree when the panel is hidden, so check the visibility flag on their parent, `pan2`, too.

### Run on an x86-64 framebuffer device

Check that the display and touch devices are available at the paths listed above and that you have permission to access them.

```sh
make CONF_X11=n appdemo
(cd appdemo && ../out/dbg/appdemo_fb0_x64_exgl_a.bin)
```

### Run EXGL on X11

On x86-64 Linux, run these commands from `extk-1.2/` to build and run the demo linked with the static `libex2` library.

```sh
make CONF_X11=y appdemo CONF_CAIRO=n
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

To test the shared library, add `LINK_LIBEX2_AR=n` to `make`, include `out/dbg` in the library search path, and run `appdemo_x11_x64_exgl.bin`.

Cairo and EXGL can share an output directory. All `EXGL_SIMD` modes use the same `_exgl` suffix. To compare builds for an ARM device with NEON, use separate output directories such as `EXGL_SIMD=scalar OUTDIR="$PWD/out/scalar"` and `EXGL_SIMD=neon OUTDIR="$PWD/out/neon"`.

### Compare EXGL blending performance

On x86-64 Linux, use GCC to compare blending times for `scalar` and `packed`. The following commands disable GCC automatic vectorization for those two builds and keep the usual optimizations for Cairo and the default EXGL build. Run the commands from `extk-1.2/`.

```sh
out=$(mktemp -d)
out=$(realpath "$out")
make -C appdemo both CONF_X11=n RELEASE_BUILD=y OUTDIR="$out/base"
for mode in scalar packed; do
    make appdemo CONF_X11=n RELEASE_BUILD=y CONF_CAIRO=n EXGL_SIMD="$mode" \
        CXX='g++ -fno-tree-vectorize' OUTDIR="$out/$mode"
done
APPDEMO_BG_ALPHA=173 PROFILE=1 SCALAR_BUILD="$out/scalar" PACKED_BUILD="$out/packed" \
    bash appdemo/tests/render_bench.sh "$out/base" "$out/results"
```

The [benchmark script](../../../../appdemo/tests/render_bench.sh) draws to an 800×480 offscreen buffer. In `$out/results/summary.csv`, compare the `over173` times in microseconds. This test blends an opaque image at an opacity of 173/255. Check `$out/results/alloc.csv` for allocation counts during drawing. The benchmark restores the background before timing each isolated blend. The file `alpha_pixels.csv` records the output hashes for two blends at 173/255, one with an opaque source and one with per-pixel alpha.

## Classification

Interactive GUI example for Linux and Windows built with C++17 and `libex2`. The default build links `libex2` statically.

## See also

[Building and using appdemo](../../../extk.api/intro/en/appdemo-01.md) · [Startup and shutdown of the two threads](../../../extk.api/intro/en/appdemo-02.md) · [Example patterns](../../../extk.api/intro/en/appdemo-03.md) · [Callbacks](../../../extk.api/intro/en/libex2-02.md) · [Event loops and threads](../../../extk.api/intro/en/libex2-03.md) · [Rendering and damage](../../../extk.api/intro/en/libex2-04.md)

[appdemo2](appdemo2.md) · [apptetris](apptetris.md) · [ExWindow::giveFocus()](../api/ExWindow.md#givefocus) · [gWatchGui.runModal()](../api/ExWatch.md#beginmodal) · [ExWidget::damage()](../api/ExWidget.md#damage)
