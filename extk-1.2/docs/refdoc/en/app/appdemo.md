# appdemo

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [Implementation walkthrough](#implementation-walkthrough) · [한국어](../../ko/app/appdemo.md)

`appdemo` demonstrates how `libex2` handles user experience (UX). Interact with widgets to move focus, open modal dialogs, and see the screen update.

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

![The appdemo window with both side panels visible and btns0-1 focused in the bottom row](img/appdemo-panels.png)

Select the second button on the bottom row, `btns0-1`, to show the right panel (`pan2`) as pictured. It contains six buttons, `btns2-0` through `btns2-5`. Select `btns0-1` again to hide the entire panel.

Run the Linux examples from `extk-1.2/appdemo/`. The application reads and writes `ex2demo.ini` in the working directory.
In the default EXGL build, the [resource loader](../../../../appdemo/src/res.cpp) looks for the `.fonts` and `.images` packs beside the executable.
If the application fails to start because a pack could not be opened, check the pack files and the `EXGL_FONTS` and `EXGL_IMAGES` settings.
Linux builds that load the original images check `../../res`, `../res`, and `res` in that order relative to the [working directory](../../../../appdemo/src/env.cpp). The terminal shows the first directory found as `res.path`.

The X11 window supports sizes from 640 × 360 through 1280 × 720. The application suspends image uploads while hidden and refreshes the window on remap.
On the GUI thread, [`gWatchGui`](../../../../appdemo/src/watch.cpp) uses [onXeventSample()](../api/Global.md#onxeventsample) to distinguish keys, committed characters, pointer buttons, and wheels. Losing focus cancels a pending button action. The [design document (Korean)](../../../../appdemo/SDD.md) describes the input and display order.

### RTTI and exceptions

On Linux, run `make appdemo CONF_RTTI=n CONF_EXCEPTIONS=n` from `extk-1.2/` to disable both features. Both default to `n` for EXGL and `y` for Cairo. Build the app and libraries that share a class hierarchy with matching settings. The Visual Studio 2022 and 2026 projects use the Unicode character set and `/utf-8`. Pass `/p:CONF_RTTI=n /p:CONF_EXCEPTIONS=n` to MSBuild for the same profile. Strings use UTF-8 internally and UTF-16 at the Win32 boundary.

### EXGL

Linux `make appdemo` and the Visual Studio appdemo project default to [EXGL](../../../../libex2/exgl.cpp). Linux EXGL filenames include `_exgl`. EXGL draws pixels on the CPU and supports the subset of [ExCairo](../api/ExCairo.md) and `cr_*` used by the demo. Line joins and text positions may differ from Cairo.

On the build host, [exgl_bake](../../../../appdemo/tools/exgl_bake.cpp) uses FreeType to generate glyph bitmaps. When cross-compiling, point `HOSTCXX` and `HOST_PKG_CONFIG` to the host C++ compiler and `pkg-config`. The default pack includes 95 printable ASCII characters and the seven Hangul syllables in “세계로한글콜백”. Missing glyphs appear as `?`.

The application loads the font pack and background images and prepares the canvases and output buffers before entering the main loop. EXGL draws pixels, including alpha-blended images, without dynamic allocation. Widget creation, popups, and external libraries may still allocate memory. The [EXGL guide (Korean)](../../../../appdemo/EXGL.md) describes how to add glyphs and lists the fixed storage limits.

On 64-bit targets where automatic vectorization has little effect, set `EXGL_SIMD=packed` to test [image blending](../../../../libex2/exglblend.h). This path uses portable C++17 to process two ARGB32 pixels in a single 64-bit integer without CPU-specific SIMD intrinsics. The default `auto` mode never selects this path. On 32-bit targets, `packed` falls back to `scalar`.

## Controls

| Input | Action |
| --- | --- |
| Arrow keys, `Tab`, `Shift+Tab` | Move focus between buttons and panels in the main window. |
| `Home`, `Backspace` | Move focus to the first button on the left panel. |
| `Space`, `Enter` | Activate the focused widget. |
| Bottom panel, `btns0-0` | Traverse the widget tree in both directions and print the results to the terminal. |
| Bottom panel, `btns0-1` | Show or hide the right panel. |
| Bottom panel, `btns0-2`, `btns0-3` | Move the right panel 10 pixels to the left or right. Press and hold to repeat. |
| Left panel, `btns1-0` | Start or stop automatic movement of the left panel. |
| Left panel, `btns1-1` | Open the [Setup](../../../../appdemo/src/view/wgtsetup.cpp) dialog. Drag the title bar to move it. Use [`close` or `Esc`](appdemo-04.md) to close it. |
| Left panel, `btns1-5` | Toggle colored outlines around the rectangles being repainted. |
| [File → Exit](../../../../appdemo/src/view/wgtmenu.cpp), `btns0-4` on the bottom panel, or `Esc` in the main window | Exit the application. |

While the application is running, send commands one line at a time on standard input or `/tmp/appdemo.fifo`. The Main Watch reads the input and calls `gWatchGui.post()` to run the [command callbacks](appdemo-06.md) on the GUI thread.
Use `enum` to print the list and count of widgets, `dp` to print the debug output level, and `halt` to request shutdown.
Use `cov` to run the [callback checks](appdemo-06.md#follow-the-input-buffer-into-the-callbacks).
An empty line repeats the previous command.

## Environment

| Variable | Description |
| --- | --- |
| `DISPLAY` | Selects the X server for [X11 initialization](../../../../libex2/exapp.cpp). If unset, the application tries `:0.0`. The default screen must use 24-bit or 32-bit `TrueColor`. |
| `CONF_X11` | Pass `CONF_X11=y` to `make` when [building](../../../../appdemo/Makefile) for X11. The default backend is fb0. |
| `RENDERER` | Defaults to `exgl`. On Linux, `both` builds both configurations. Select Cairo with `RENDERER=cairo` or pass `/p:RENDERER=cairo` to MSBuild. |
| `CONF_IMAGE_PACK` | Defaults to `y` for EXGL. Set it to `n` to use the original BMP and PNG files and both decoders. |
| `CONF_IMAGE_BMP`, `CONF_IMAGE_PNG`, `CONF_IMAGE_JPEG` | The default EXGL build enables only BMP. Cairo enables all three. The PNG option also controls saving. |
| `EXGL_IMAGES` | Set the path to an alternative `.images` file at runtime. |
| `EXGL_SIMD` | Select the shared bitmap and EXGL image blending implementations at build time. `auto` (default) selects ARM NEON, x86 SSE2, or portable C++ based on the compiler target. `scalar` disables explicit SIMD code. `packed` processes pixel pairs on 64-bit targets and uses `scalar` on 32-bit targets. `neon` requires an ARM NEON target and a device that supports NEON. |
| `APPDEMO_BG_ALPHA` | Set the Linux background widget opacity at startup as a decimal integer from 0 to 255. The default is 75%. An invalid value keeps the default. |
| `APPDEMO_CORE` | Set the numeric IP address and port of the [appcore](appcore.md) TCP server, for example `127.0.0.1:5000`. An empty value disables communication. An invalid address or port causes initialization to fail. See the [connection example](#appcore). |
| `EXGL_FONTS` | Set the path to an alternative `.fonts` file at runtime. |

## Files

| Path | Purpose |
| --- | --- |
| `./ex2demo.ini` | The [configuration loader](../../../../appdemo/src/env.cpp) reads the window size, locale, screen rotation, touch orientation, and other settings. If the file is missing, the application uses defaults. It writes the settings to the working directory on normal exit. |
| [`appdemo/res/font/`](../../../../appdemo/res/font/), [`appdemo/res/img/`](../../../../appdemo/res/img/) | The default EXGL build reads fonts and images on the build host. Cairo loads them at runtime. |
| `.fonts`, `.images` | Keep the font pack and [image pack](../../../../appdemo/tools/exgl_images.cpp) beside the executable. Replace `_a.bin` or `.bin` on Linux or `.exe` on Windows with each extension. |
| `/tmp/appdemo.fifo` | The [input handler](../../../../appdemo/src/watch.cpp) creates an owner-only FIFO and removes it on exit. If a file or FIFO already exists, the application leaves it in place and reads commands only from standard input. |
| `/dev/watchdog` | Both builds try to open the [watchdog](../../../../appdemo/src/wdmgr.cpp) device. The application continues if the open fails. If it succeeds, the application sets a timeout and requests deactivation on exit. |
| `/dev/fb0`, `/dev/input/event2` | The fb0 build uses these devices for display output and touch input, respectively. The [display code](../../../../appdemo/src/lcdout.cpp) uses 32-bit ARGB pixels and the driver's row stride. Startup fails if the display cannot be mapped or the touch axis ranges are unavailable. |

## Exit status

After successful cleanup, the [entry point](../../../../appdemo/src/appdemo.cpp) returns the result of [ExMainLoop()](../api/Global.md#exmainloop). If any callback registrations remain, the application returns `EXIT_FAILURE`.
A normal exit request returns `0`. If the Main Watch, X11 connection, output surface, or main window fails to initialize, or the application catches a runtime exception, it returns `EXIT_FAILURE`.
With either renderer, failure to load required fonts or background images or to start the GUI thread returns `EXIT_FAILURE` before the main loop. The entry point omits `catch` when exceptions are disabled. Settings save failures do not affect the exit status.

## Examples

Start each example in `extk-1.2/`.

### Observe panel movement on X11

The `appdemo` target in the [top-level Makefile](../../../../Makefile) first builds `libex2` with the same configuration.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

Select `btns0-1` to show the right panel. Select `btns1-5`, then press and hold `btns0-2` to see which areas the application updates as the panel moves. Press `Esc` to exit.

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

Start the X11 demo and wait for its window to open. While this instance owns `/tmp/appdemo.fifo`, run the following command in a second terminal. Select `btns0-1` and repeat the command.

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
make CONF_X11=y appdemo RENDERER=exgl
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

To test the shared library, add `LINK_LIBEX2_AR=n` to `make`, include `out/dbg` in the library search path, and run `appdemo_x11_x64_exgl.bin`.

Cairo and EXGL can share an output directory. All `EXGL_SIMD` modes use the same `_exgl` suffix. To compare builds for an ARM device with NEON, use separate output directories such as `EXGL_SIMD=scalar OUTDIR="$PWD/out/scalar"` and `EXGL_SIMD=neon OUTDIR="$PWD/out/neon"`.

### Compare EXGL blending performance

On x86-64 Linux, use GCC to compare blending times for `scalar` and `packed`. The following commands disable GCC automatic vectorization for those two builds and keep the usual optimizations for Cairo and the default EXGL build. Run the commands from `extk-1.2/`.

```sh
out=$(mktemp -d)
for renderer in cairo exgl; do
    make appdemo CONF_X11=n RELEASE_BUILD=y RENDERER="$renderer" OUTDIR="$out/base"
done
for mode in scalar packed; do
    make appdemo CONF_X11=n RELEASE_BUILD=y RENDERER=exgl EXGL_SIMD="$mode" \
        CXX='g++ -fno-tree-vectorize' OUTDIR="$out/$mode"
done
APPDEMO_BG_ALPHA=173 PROFILE=1 SCALAR_BUILD="$out/scalar" PACKED_BUILD="$out/packed" \
    bash appdemo/tests/render_bench.sh "$out/base" "$out/results"
```

The [benchmark script](../../../../appdemo/tests/render_bench.sh) draws to an 800×480 offscreen buffer. Compare the `over173` times in microseconds in `$out/results/summary.csv`. This test blends an opaque image at an opacity of 173/255. Check `$out/results/alloc.csv` for allocation counts during drawing. The benchmark restores the background before timing each isolated blend. The file `alpha_pixels.csv` contains output hashes for both opaque and varying source alpha at 173/255.

## Classification

Interactive GUI example for Linux and Windows built with C++17 and `libex2`. The default build links `libex2` statically.

## See also

[Building and using appdemo (Korean)](../../../extk.api/intro/appdemo-01.md) · [Startup and shutdown of the two threads (Korean)](../../../extk.api/intro/appdemo-02.md) · [Example patterns (Korean)](../../../extk.api/intro/appdemo-03.md) · [Callbacks (Korean)](../../../extk.api/intro/libex2-02.md) · [Event loops and threads (Korean)](../../../extk.api/intro/libex2-03.md) · [Rendering and damage (Korean)](../../../extk.api/intro/libex2-04.md)

[appdemo2](appdemo2.md) · [apptetris](apptetris.md) · [ExWindow::giveFocus()](../api/ExWindow.md#givefocus) · [gWatchGui.runModal()](../api/ExWatch.md#beginmodal) · [ExWidget::damage()](../api/ExWidget.md#damage)
