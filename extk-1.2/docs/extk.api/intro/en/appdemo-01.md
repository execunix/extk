# [appdemo-01] Using the appdemo example (extk 1.2)

[한국어](../appdemo-01.md)

[All articles](README.md) · Article 15 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=15) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-06.html) · [Previous article](libex2-06.md) · [Next article](appdemo-02.md)

## Overview

**appdemo** shows how to build a user experience (UX) with windows and widgets in `libex2`. Press `Right Panel` at the bottom of the screen to show the panel, then hold `Move Left` or `Move Right`. The panel moves 10 pixels on each repeat. See [Building your own app from the example patterns](appdemo-03.md#1-creating-member-widgets-and-buttons) for the callback that implements this behavior.

For `libextk` widgets such as `ExButton`, see [appdemo2](appdemo2-01.md). The two apps use different build targets and commands. The `appdemo` example in this article uses `ex2demo.ini` and `/tmp/appdemo.fifo`.

See the [libex2 API reference (extk 1.2)](libex2-01.md) for function signatures and arguments.

**Key points**

- `appdemo` uses EXGL by default. With `CONF_CAIRO=y`, `appdemo` links Cairo and uses the same `libex2` as the EXGL build.
- On Linux, send `enum`, `dp`, and `halt` to the running app from the terminal where you started it or via `/tmp/appdemo.fifo` to inspect the app and shut it down.
- Hold a movement button to move the right panel 10 pixels on each repeat.

**Contents**

1. [Building appdemo](#1-building-appdemo)
2. [Running appdemo](#2-running-appdemo)
3. [Screen layout and controls](#3-screen-layout-and-controls)
4. [Runtime commands using stdin and a FIFO](#4-runtime-commands-using-stdin-and-a-fifo)

## 1. Building appdemo

### Building for X11 on Linux

This example builds and runs `appdemo` with Cairo on X11 under x86-64 Linux. On Debian and Ubuntu, install the [development packages for libex2](libex2-06.md#2-default-build-settings) and `libcairo2-dev`. To build the [default EXGL configuration](../../../../appdemo/EXGL.en.md), run `make CONF_X11=y appdemo`. The executable is `out/dbg/appdemo_x11_x64_exgl_a.bin`.

Run the build commands in this article from the distribution’s `extk-1.2/` directory. You can request just the `appdemo` target in the [top-level Makefile](../../../../Makefile) or run `make -C appdemo` directly. Both commands build [libex2](../../../../libex2/Makefile) in the linking mode selected by the [app’s Makefile](../../../../appdemo/Makefile). Even with an empty output directory, `-j` compiles the app and library in parallel and links the executable once both builds finish. The app does not link against `libec2` or `libextk`.

```sh
make -j"$(nproc)" CONF_X11=y CONF_CAIRO=y appdemo
```

To compare the two versions, run `make -C appdemo CONF_X11=y both`. GNU Make builds each version in turn and places both executables in the same output directory.

| Options with `CONF_CAIRO=y` | Executable and linkage |
| --- | --- |
| `CONF_X11=y` | Link `out/dbg/appdemo_x11_x64_a.bin` to `libex2_x11_x64.a` statically. |
| `CONF_X11=y LINK_LIBEX2_AR=n` | Load `libex2_x11_x64.so` when `out/dbg/appdemo_x11_x64.bin` runs. |
| `CONF_X11=y RELEASE_BUILD=y` | Build `out/rel/appdemo_x11_x64_a.bin` with `-O2`. |
| `CONF_X11=n` | If you build on a host, you get `out/dbg/appdemo_fb0_x64_a.bin`. |

The default option for debug build is `-O0 -g`. With `CONF_CAIRO=y`, the application requires the Cairo and FreeType shared libraries at runtime even when linked statically to `libex2`. The following figure shows how the settings are reflected in the filename. The second example specified `LINK_LIBEX2_AR=n` in the release build for i.MX8 so that we could compare it to the link method.

![Compare the path of the X11 debug executable and the i.MX8 framebuffer release executable to build configuration, destination, output method, architecture and link.](img/appdemo-01-01-build-paths.svg)

The app's Makefile attaches `$(RENDER_SUFFIX)` to [Common Object Paths](libex2-06.md#33-output-names-and-paths). In the X11 debug build, objects and header dependencies are created in `out/dbg/appdemo_x11_x64/` by Cairo and EXGL by `out/dbg/appdemo_x11_x64_exgl/`.

To keep the output separate from the default build, set `OUTDIR` in the [common build settings](../../../../mkcore/config.mk). For example, `make CONF_X11=y OUTDIR=out/demo CONF_CAIRO=y appdemo` puts both the library and the executable in `out/demo/`. Use separate paths for debug and release builds.

### Static and shared linking

[appdemo/Makefile](../../../../appdemo/Makefile) compiles `appdemo/src/*.cpp` and `appdemo/src/view/*.cpp` as C++17. With `CONF_CAIRO=y`, [cairo.mk](../../../../mkcore/cairo.mk) adds [appcr.cpp](../../../../appcommon/appcr.cpp) to the build and sets `CAIRO_OBJ` to the resulting object file. Find the header with `-I../libex2/excu -I../libex2/exgl -I../libex2/extk -Isrc` and define `-DEX2DEMO -DLOG_BACKTRACE=1`. The location of `wndmain.o` is `out/dbg/appdemo_x11_x64/src/view/wndmain.o`, as it maintains the subdirectory structure of the source.

```makefile
$(TARGET): $(COBJS) $(CXXOBJS) $(CAIRO_OBJ) $(EX2_FILE) Makefile
	$(CXX) $(COBJS) $(CXXOBJS) $(CAIRO_OBJ) $(ALIBS) $(LDFLAGS) -o $@
```

- `LINK_LIBEX2_AR=y` specifies a static core with `ALIBS`, and the Cairo build links Cairo, Pixman, FreeType, and Fontconfig. `_a.bin` means to include `libex2` statically.
- With `LINK_LIBEX2_AR=n`, the `Makefile` sets `EX2_FILE` to the shared library path and links with `-L$(OUTDIR) -lex2_x11_x64`. It adds `$ORIGIN` to the executable’s library search path so the dynamic loader can find the `.so` in the same directory as the executable.

![Static linking includes the required object files in the executable. With shared linking, the loader locates libex2_x11_x64.so at runtime.](img/appdemo-01-02-linkage.svg)

In X11 build, both ways the app specifies `-lX11` directly. Two builds can write the same object and keep two executables in the same directory because the executable name is different.

### Building for the i.MX8 framebuffer

If `CONF_X11` is omitted, build it for framebuffer. The example below uses static linking, which is the default. If you installed the SDK for i.MX8, you can go from the separate shell of Linux to `extk-1.2/` and cross-compile it as follows:

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make -j"$(nproc)" CONF_SDK=MX8 CONF_X11=n CONF_CAIRO=y appdemo
file out/dbg/appdemo_fb0_a64_a.bin
```

Check the output of `file` to see if `appdemo_fb0_a64_a.bin` is an executable for AArch64.
With `CONF_X11=n`, the app’s link command omits `-lX11`. See [cross-compiling libex2](libex2-06.md#9-comparing-build-configurations) for the SDK header and library paths and architecture-specific compiler options.

### Building on Windows

On Windows, open the [Visual Studio 2022](../../../../build-vs2022/extk-1.2-x64.sln) or [Visual Studio 2026](../../../../build-vs2026/extk-1.2-vs2026.sln) solution and specify `appdemo` as your startup project. Visual Studio's default renderer is EXGL. To use Cairo, pass `/p:CONF_CAIRO=y` to MSBuild. The following terminal commands, FIFO, and device paths are for Linux.

## 2. Running appdemo

Open a terminal that can connect to the X server on Linux and run the following command on `extk-1.2/`. If you change the working directory inside brackets, the app will return to the original directory after it has finished.

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

Build the dynamically linked executable and compare the two executables with `readelf`. Only the shared build lists `libex2_x11_x64.so` under `NEEDED`. Its `RUNPATH` or `RPATH` shows `$ORIGIN`. When the executable and shared library are both in `out/dbg/` as in this example, you can run the app without setting `LD_LIBRARY_PATH`.

```sh
make -j"$(nproc)" CONF_X11=y LINK_LIBEX2_AR=n CONF_CAIRO=y appdemo
readelf -d out/dbg/appdemo_x11_x64_a.bin | grep NEEDED
readelf -d out/dbg/appdemo_x11_x64.bin | grep -E 'NEEDED|RUNPATH|RPATH'
(cd appdemo && ../out/dbg/appdemo_x11_x64.bin)
```

### Building and installing a release

To install only release executables, first build cores and apps at the top and call `install` in your app. If you specify only `RELEASE_BUILD=y`, build the optimized file into `out/rel/`. The second command below removes the debug information with `strip -d` and copies the executable to `pkg/bin_x11_x64/`.

```sh
make -j"$(nproc)" CONF_X11=y RELEASE_BUILD=y CONF_CAIRO=y appdemo
make -C appdemo CONF_X11=y RELEASE_BUILD=y CONF_CAIRO=y install
(cd appdemo && ../pkg/bin_x11_x64/appdemo_x11_x64_a.bin)
```

In the Cairo configuration, the app's `install` only copies executables. Copy [appdemo/res/](../../../../appdemo/res/) and `res/` to working directory where you want to run the app. In the entire installation, two fonts and one PNG that `appdemo2` copies are part of the resources that `appdemo` reads. In the default EXGL configuration, `install` copies `.fonts` and `.images` along with the executable.

For a shared build, place the `.so` built with the same settings in the executable’s directory. If the dynamic loader does not search the directory containing the `.so`, add its path to `LD_LIBRARY_PATH`. When installing or cleaning the shared build, specify `LINK_LIBEX2_AR=n` as you did when building it.

> On December 21, 2026, we built the distribution from source with separate `OUTDIR` and `PKGDIR` settings and retested all three ways to run the app under Xvfb. With the default settings, `enum` listed 31 widgets and `halt` shut the app down normally. For the i.MX8 framebuffer build, we verified that the build produced an AArch64 executable. We did not test the display or touch input on a physical board.

### Resources and ex2demo.ini

On Linux, the Cairo build searches `../../res`, `../res`, and `res` in that order, relative to the **working directory** that [initEnv()](../../../../appdemo/src/env.cpp) reads. If text or images are missing, check the `res.path` log to see whether the app found a different `res` directory higher up the tree. [appdemo/res](../../../../appdemo/res/) contains the NanumGothic and NanumSquare fonts, `img/S01090.bmp`, `img/S01051.PNG`, and other resources.

On Windows, the Cairo build's [initRes()](../../../../appdemo/src/res.cpp) first checks `../../../../appdemo/res` and `../../../appdemo/res` relative to the executable’s directory, then searches the three paths listed above. On both operating systems, the default EXGL build reads `.fonts` and `.images` next to the executable.

The main thread reads `./ex2demo.ini` at startup. After the GUI thread exits, the main thread saves the settings to the same file only if display and output initialization succeeded. If the file is missing, the X11 build uses the following defaults.

```ini
dp_bit=9
dp_gps=5
dp_isr=999
dp_pkt=3
fb0_rotate=0
tch_rotate=0
tch_flip_h=0
tch_flip_v=0
locale=en_US.UTF-8
wnd.show=1
wnd.x=5
wnd.y=5
wnd.w=800
wnd.h=480
```

The window sizes are `wnd.w` and `wnd.h`. In X11, [`gWndMain->start(gWatchApp)`](../../../../appdemo/src/view/wndmain.cpp) restricts the initial window to 640 to 1280 horizontally and 360 to 720 pixels vertically, and requests positions (0, 100). `wnd.x` and `wnd.y` do not change this position. Canvas and X11 output images are ready at 1280×720, even if the window is 800×480. If you change the window size, `WndMain::onFilter()` checks `WM_SIZE`, and the axis outside the allowed range is re-adjusted to `XResizeWindow()`.

`fb0_rotate` is the angle of rotation of the screen, and `tch_rotate`, `tch_flip_h` and `tch_flip_v` are used to convert touch coordinates. After main thread reads the settings, specify in GUI thread that [WatchGui::startup()](../../../../appdemo/src/watch.cpp) is `tch_rotate` is 0 in X11 and 1 in fb0. In fb0, reversal settings and correction ranges can also be changed depending on the axial range of the device.

### Devices and files

| Path | Purpose | Build |
| --- | --- | --- |
| `$DISPLAY` | X server connection. Use TrueColor on the main screen and depth 24 or 32. | X11 |
| `/dev/fb0` | `mmap` 32-bit framebuffer. A single line of byte uses the driver's `line_length`. | fb0 |
| `/dev/input/event2` | If you look up `ABS_X/Y` first and fail, check `ABS_MT_POSITION_X/Y`. Startup fails if the device cannot be opened or either axis is unavailable. The [touch handler](../../../../appdemo/src/watch.cpp) defers reads when the queue is full. A `SYN_DROPPED` event or a device disconnect cancels the current press. | fb0 |
| `/dev/watchdog` | Open the device and update your hardware watchdog every 1 second if the timeout is successful. | Common |
| `/tmp/appdemo.fifo` | FIFO receiving external commands. | Common |

### Remote debugging

[mkcore/deploy.sh](../../../../mkcore/deploy.sh) is a public script that copies executables from the debug settings in VS Code and starts `gdbserver`. Use `cp` locally and `scp` and `ssh` remotely. If you specify `EXTK.GDB_PORT` differently for each window, you can debug multiple VS Code windows at the same time, and the script will only exit `gdbserver` starting with the same port. Check the destination host and directory before running and prepare the resources separately.

## 3. Screen layout and controls

The main window (`WndMain`, default 800×480) consists of the following elements:

![The bottom pan0 of the 800×480 window has 5 buttons, the left pan1 and the right pan2 each have 6 buttons. The dotted line is initially hidden pan2.](img/appdemo-01-03-panels.svg)

[WndMain::onLayout()](../../../../appdemo/src/view/wndmain.cpp) subtracts the title and menu, and places a margin of 16 pixels on each side. In the remaining 768×382 area, the left panel starts at 16, 82, the right panel starts at 645, 82, and the bottom panel starts at 16, 418. Display the right panel and press the `Move Left` once briefly to change the x from 645 to 635.

| Element | Location | Function to show |
| --- | --- | --- |
| Title widget (`WgtTitle`) | Head, Height 36 | Text drawing, move the main window and switch the border on Windows and X11 |
| Menu (`WgtMenu`) | Below 30's height. | menu bar, multi-level popup, keyboard navigation, popup animation |
| Down panel `pan0` | Bottom | Five buttons horizontally arranged, drag moved, partial opaque area |
| Left panel `pan1` | Left | 6 buttons vertically |
| Right panel `pan2` | Right | initially concealed. Show and move with buttons |
| Text animation `toy` | Center | Recalculates the text, character positions, spacing, and opacity every 50 ms and draws the result with EXGL or Cairo. |
| Background image `res.i.bg1` | (300, 300) | Image by widget drag |
| back buffer viewer `wgtBackViewer` | (80, 40), 360×240 | Back buffer widget composited with translucent, drag move |

On Windows and X11, hold down the left mouse button and drag the title widget just above the menu to move the main window. Double-click the widget to show or hide the system title bar and border. The widget stays visible, so you can double-click it again to restore the original state. On X11, some window managers may ignore the request. The fb0 build supports neither action.

### Button actions

Each button shows its action. In the widget tree printed by `enum`, `Right Panel` appears as `btns0-1`, `Run appcore` as `btns2-0`, and `Connect 4` as `btns2-1`.

| Button | Behavior |
| --- | --- |
| `List Widgets` | Logs the widget tree twice, from back to front and then from front to back. |
| `Right Panel` | Shows or hides the right panel. |
| `Move Left` / `Move Right` | Moves the right panel 10 pixels left or right. Hold to repeat (`Ex_CbButRepeat`). |
| `Exit` | Returns `Ex_Halt` to exit the program. |
| `Animate` | Starts or stops the timer that moves the left panel. The first delay is 100 ms, followed by 25 ms intervals. |
| `Setup` | Opens the modal settings dialog (`WgtSetup`). Use the first tab, `TCP`, to configure the four channels. |
| `Cursor` | On Windows, a GUI thread timer moves the pointer back and forth once a second. |
| `Test Window` | Initializes `WndTest`. Only Windows calls `showWindow()` to display a separate window. Use `Close` at the bottom to dismiss it. |
| `Hold to Log` | Logs button repeat events. |
| `Draw Trace` | Toggles drawing traces (`exDrawFuncTrap`). |
| `Run appcore` | Launches the external `appcore` executable and displays self-test results in the center of the main window. |
| `Connect 4` / `Disconnect` | Opens or closes four TCP connections to one local server. |

### Connecting to appcore

On Linux, build the console app separately by running `make appcore` from `extk-1.2/`. In Visual Studio, build the `appcore` project with the same configuration as `appdemo`. Select `Right Panel`, then press `Run appcore` at the top to see the results and totals for the [12 self-tests](../../../refdoc/en/app/appcore.md#description). See [Connecting to appcore](../../../refdoc/en/app/appdemo.md#connecting-to-appcore) for executable locations and operating instructions.

![Run appcore displays self-test results in the center. Connect 4 shows responses from four channels on the right. The title widget shows the status of a separately configured server.](img/appdemo-01-04-appcore.svg)

[Figure 01-04 · View original](img/appdemo-01-04-appcore.svg)

Press [Connect 4](../../../refdoc/en/app/appdemo.md#connect-4), the second button on the right. Four translucent terminals appear in a 2 × 2 grid over the existing animations. `appdemo` starts one local `appcore` server and connects four sockets to the same port. All four terminals show the same server port. Each also shows its channel's response sequence number, payload size, and round-trip time.

Press `Setup` on the left and use the first tab, `TCP`, to change the target rate per channel and the packet payload size. The defaults are 10 packets per second per channel and 256 bytes per packet. Press `+` next to `Packet size` once. After the [server confirms the settings](appcore-04.md#62-connecting-four-channels-and-changing-their-settings), all four terminals show `512 B`.

Press `Disconnect` on the panel to the left of the terminals. The panel returns to its original position as the app requests shutdown. A GUI timer checks whether the server process has exited. If you configured a separate server with [`APPDEMO_CORE`](../../../refdoc/en/app/appdemo.md#appcore), the title widget continues to update its connection status.

### Keyboard controls

| Key | Behavior |
| --- | --- |
| Arrow keys, Tab, Shift+Tab | Move the focus along the navigation table in [moveFocus()](../../../../appdemo/src/view/wndmain.cpp). Shift+Tab moves in the opposite direction of Tab. |
| Home, Backspace | Go to the first button `Animate` on the left panel. |
| Enter, Space | Sends `Ex_CbActivate` to the focused widget. |
| Esc | Closes the settings dialog or the appcore results widget and stops any test in progress. On the main screen, Esc exits the app. |

Drag an empty area of the window to move its background image (`bg0`). Both panels initially appear in front of the back buffer viewer. Press the viewer to bring it to the front. On X11, if the viewer or the `res.i.bg1` image hides a button, right-click the viewer or image. [onRbtnDown()](../../../../appdemo/src/view/wndmain.cpp) calls `toBack()` to move the widget behind its siblings.

## 4. Runtime commands using stdin and a FIFO

You can type `enum`, `dp`, and `halt` one line at each terminal you run. If you enter an empty line, execute the previous command again.

| Command | Behavior |
| --- | --- |
| `enum` | Indent the widget tree from the main window. `*` stands for the display flag of that widget. |
| `dp` or `dprint` | Retrieves the current log level. If you specify a number, like `dp 3`, it changes the level. |
| `dp gps n`, `dp pkt n` | Specify the log level of the `gps` and `pkt` modules. If you omit the number, set it to 9. |
| `scrcap` | Send `CMD_SCREEN_CAPTURE` to `WM_COMMAND`. In this example, there is no handler to store the image. |
| `halt` | `gWatchGui.setHalt()` to terminate. |

`/tmp/appdemo.fifo` is the path that manipulates `appdemo` from the outside. The [Control command](../../../refdoc/en/app/appcore.md#controls) that the two buttons send to the `appcore` uses a dedicated pipe that is connected to the standard input of each child process.

In other terminals, you can check if this instance created `/tmp/appdemo.fifo` and then use the following command. FIFO reads up to 511 bytes at a time and processes them with a single command, so send a short command one at a time.

```sh
[ -p /tmp/appdemo.fifo ] && printf 'dp 3\n' > /tmp/appdemo.fifo
```

The app calls `mkfifo` to create a FIFO that only the owner can read and write. If the path already exists, the app leaves the file alone and continues to accept standard input. On exit, the app removes the FIFO only if the path still points to the FIFO it opened.

### Signals

| signal | Behavior |
| --- | --- |
| SIGTERM, SIGQUIT | `setHalt()` requests shutdown, and the app runs its normal cleanup procedure. |
| SIGINT (Ctrl+C), SIGABRT | Clean up watchdog and shut it down immediately with `_exit()`, skip saving settings and FIFO cleanup. |
| SIGSEGV | Print the backtrace and exit. |

`_DEBUG` condition `segvtest` is an internal test command that intentionally causes an error. `appdemo` for Linux also defines `_DEBUG` and `DPRINT` in the release configuration. Use `halt` to save settings and exit.

## Wrapping up

In the `CONF_CAIRO=y` build of appdemo, we moved the panel, inspected the widget tree with `enum`, and exited with `halt`. Running `enum` in the terminal as you move the panel lets you compare the reported widget visibility with what you see on screen.

The next article shows how the main and GUI threads share the work of handling input and commands. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/appdemo/`)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [[libex2-06] Configuring CONF_SDK and CONF_X11 in the mkcore build system](libex2-06.md)
- [[appdemo-02] Starting and stopping two threads](appdemo-02.md)
- [[appdemo-03] Building your own app from the example patterns](appdemo-03.md)
- License: MIT
