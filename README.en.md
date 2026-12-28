# extk - execunix toolkit

[한국어](README.md) | **English**

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk is a C++17 toolkit for console and graphical applications on embedded Linux and Windows.

| Purpose | Library and public header | What to try |
| --- | --- | --- |
| Console | **libec2** · [`<ec2.h>`](extk-1.2/libex2/ec2.h) | Run communication tests with [appcore](extk-1.2/docs/refdoc/en/app/appcore.md) and check send and receive counts and round-trip times. |
| User experience (UX) | **libex2** · [`<ex2.h>`](extk-1.2/libex2/ex2.h) | Hold a button in [appdemo](extk-1.2/docs/refdoc/en/app/appdemo.md) to move a panel. [appdemo2](extk-1.2/docs/refdoc/en/app/appdemo2.md) also uses libextk for list views and Korean text input. |

The two libraries share the same APIs for callbacks, event loops, timers, and communication.
Link each executable with either `libec2` or `libex2`.
`appcore` links with `libec2`, and the other apps link with `libex2`.
Apps that use shared widgets, such as `appdemo2` and `appcai`, also link with `libextk`.

![appdemo main window](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png)

## Features

- **Lightweight widget trees** link siblings in a circular, doubly linked list using pointers
  stored in each widget.
  Updating the links to attach, detach, or reorder a widget takes O(1) time and allocates no memory.
- **Callbacks** follow QNX Photon callback chains and Qt Signal/Slot member function connections.
  A callback controls event flow by returning `Ex_Continue`, `Ex_Break`, `Ex_Remove`, or `Ex_Halt`.
  The toolkit needs no separate code generator such as moc.
- **Region-based rendering** redraws only changed regions and skips areas hidden by opaque widgets.
  By default, appdemo uses EXGL and apps built with libextk use Cairo.
- **Per-thread event loops (`ExWatch`)** process timers and messages and monitor file descriptors
  or handles.
  On Windows and Linux, `post()` and `postBatch()` send work to another watch's 64-slot queue.
  When `runGui()` starts a separate GUI thread, the main thread handles common I/O.
  The GUI thread manages windows, widgets, modal loops, and rendering.
  In `appdemo` and `appdemo2`, `WndMain` registers its animation timers with `WatchApp`.
  `WatchGui` applies the latest values to widgets on the GUI thread.
- **[libec2](extk-1.2/libex2/CORE.en.md)** is a console library that runs without a display.
  Run `make libec2` and `make test-core` from `extk-1.2/`.
  [appcore](extk-1.2/docs/refdoc/en/app/appcore.md) also tests communication between
  processes and between devices.
- **Output targets** include X11 windows, the Linux framebuffer (`/dev/fb0`), and Win32 windows.
- **Cross-compilation** settings cover i.MX6/8/9 (Yocto), Zynq (PetaLinux), and Raspberry Pi 4/5.

## Screenshots

These screenshots show appdemo running on x86-64 Linux with X11.

| | |
|---|---|
| ![Menu and right pane](extk-1.2/docs/extk.api/intro/img/appdemo-02-menu.png) | ![Modal setup dialog](extk-1.2/docs/extk.api/intro/img/appdemo-03-setup.png) |
| The **popup menu** opens from the menu bar, and `Right Panel` (`btns0-1`) shows the **right pane**. | Pressing `Setup` (`btns1-1`) opens the translucent **setup dialog** in modal mode. |
| ![Redrawn regions](extk-1.2/docs/extk.api/intro/img/appdemo-04-drawtrap.png) | ![The appdemo title widget shows TCP statistics for the appcore connection](extk-1.2/docs/extk.api/intro/img/appdemo-05-appcore.png) |
| `exDrawFuncTrap` outlines the **redrawn regions**. In this frame, only the animated areas need redrawing. | [Connect to the appcore server](extk-1.2/docs/refdoc/en/app/appdemo.md#appcore) to see send and receive counts, round-trip time, and errors in the title widget. This test used Xvfb and TCP loopback on Linux under WSL. |

## Repository layout

```
./
├── README.md        # Korean introduction (English: README.en.md)
├── LICENSE
├── .vscode/         # build and debug settings for VS Code opened at the repository root
└── extk-1.2/
    ├── libex2/          # shared sources for libec2 and libex2, plus UX-specific sources
    │   ├── Makefile     #   builds the two libraries together or separately
    │   ├── core.mk      #   static libec2 library for console apps
    │   ├── target-ar/   #   static libex2 library for UX
    │   └── target-so/   #   shared libex2 library for UX
    ├── libextk/         # toolkit library (buttons, common and extended widgets, layouts, list views, dialogs, resources, and the builder runtime)
    ├── extkbldr/        # screen editor and command-line tool (host tool, built separately with make extkbldr)
    ├── appcore/         # console app for testing event handling and communication in libec2
    ├── appdemo/         # libex2 UX example and shared fonts and images (res/)
    ├── appdemo2/        # example with a counter, animation, list views, and dialogs
    ├── appcai/          # multichannel video monitor (built separately with make appcai)
    ├── apptetris/       # game example
    ├── appkodi/         # media center example (built separately with make appkodi)
    ├── docs/
    │   ├── extk.api/    #   articles for api.execunix.net (intro/ 01–30)
    │   ├── refdoc/      #   Korean and English API references and app manuals for libec2, libex2, and libextk, and the web page generator (web/)
    │   └── devnote/     #   development notes on design reviews, performance measurements, and test results
    ├── mkcore/          # shared build settings (config.mk, depend.mk) and the deploy script (deploy.sh)
    ├── build-vs2022/    # Visual Studio 2022 solution for Windows
    ├── build-vs2026/    # Visual Studio 2026 solution for Windows
    ├── cairo-*/ pixman-*/ freetype-*/ libpng-*/ zlib-*/ jpeg-7/ tiff-3.8.2/ ffmpeg-110526/
    │                    # third-party library sources (the Visual Studio builds use the newest version of each, jpeg-7, and tiff-3.8.2)
    ├── pkg/             # make install output (bin_x11_x64/ and others)
    ├── make_app.sh      # i.MX8 cross-build and install script
    ├── envldlib         # sets LD_LIBRARY_PATH to run shared-library builds (. envldlib)
    └── Makefile         # builds the libraries and the examples
```

## Build (Linux)

On Debian and Ubuntu, install the following development packages.

```sh
sudo apt install build-essential pkg-config libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev \
    libgtk-3-dev libharfbuzz-dev libicu-dev
```

Run these commands from the repository root to build the X11 apps with the host compiler.

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)                  # debug build
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 build
```

Debug builds write to `extk-1.2/out/dbg/` and release builds to `extk-1.2/out/rel/`.
Both builds use the same filenames.
To clean the X11 debug build, run `make CONF_X11=y clean` from `extk-1.2/`.

On Linux, run these commands from `extk-1.2/` to build the libraries without the apps.

| Build | Command | Equivalent command |
| --- | --- | --- |
| Console and UX | `make -C libex2` | `make libec2 libex2` |
| Console | `make libec2` | `make -C libex2 libec2` |
| UX | `make libex2` | `make -C libex2 libex2` |

With `make -C libex2`, the `all`, `release`, `install`, and `clean` targets apply to both libraries.
Add `CONF_X11=y` to build the UX library for X11.
Display settings do not affect the console library.

| File | Contents |
|---|---|
| `out/dbg/libec2_linux_x64.a` | Static libec2 library for console apps |
| `out/dbg/libex2_x11_x64.a` | Static libex2 library for Cairo |
| `out/dbg/libex2_x11_x64.so` | Shared libex2 library for Cairo |
| `out/dbg/appcore_linux_x64_a.bin` | Optional appcore executable (statically linked with libec2) |
| `out/dbg/appdemo_x11_x64_a.bin` | Optional Cairo appdemo executable (static link) |
| `out/dbg/libex2_x11_x64_exgl.a`, `out/dbg/libex2_x11_x64_exgl.so` | EXGL static and shared libraries |
| `out/dbg/appdemo_x11_x64_exgl_a.bin`, `out/dbg/appdemo_x11_x64_exgl.fonts`, `out/dbg/appdemo_x11_x64_exgl.images` | Default EXGL executable, font pack, and image pack |
| `out/dbg/libextk_x11_x64_exgl.a`, `out/dbg/libextk_x11_x64_exgl.so` | Optional EXGL button, layout, and list view libraries |
| `out/dbg/appdemo2_x11_x64_a.bin` | appdemo2 executable (statically linked) |
| `out/dbg/appcai_x11_x64_a.bin` | Optional appcai executable (statically linked with libextk and libex2) |

- Omitting `CONF_X11` from the default build selects the framebuffer (`_fb0`).
- Use `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5` to cross compile.
- In an MSYS2 shell on Windows, `make CONF_SDK=MSYS64` selects 64-bit MinGW-w64 GCC
  and builds `libec2` and `out/dbg/appcore_win32_x64_a.exe`.
  In the same `extk-1.2/` directory, `make -C libex2 CONF_SDK=MSYS64` builds
  `out/dbg/libec2_win32_x64.a` and `out/dbg/libex2_win32_x64_exgl.a`.
  MSYS64 builds only static libraries.
  Use `RENDERER=cairo` to select Cairo.
- On Linux and Visual Studio, appdemo defaults to EXGL.
  On Linux, use `make appdemo RENDERER=cairo` for Cairo or `RENDERER=both` for both builds.
  With Visual Studio, pass `/p:RENDERER=cairo` to MSBuild to select Cairo.
- libextk and its existing apps use Cairo by default.
  The [EXGL build](extk-1.2/libextk/README.en.md) includes buttons, button groups,
  layouts, and list views.
  On Linux, run `make -C libextk RENDERER=exgl CONF_X11=y all test`.
  Use `RENDERER=both` to build both variants.
  In Visual Studio, use `libextk_exgl` with `libex2_exgl`.
- EXGL disables RTTI and exceptions by default.
  Cairo enables both.
  Use matching `CONF_RTTI` and `CONF_EXCEPTIONS` settings for the app and core.
  The Linux build host needs a C++17 compiler, pkg-config, FreeType, and libpng.
  The default EXGL app loads `.fonts` and `.images` next to the executable at startup.
  With `CONF_IMAGE_PACK=n`, deploy the original BMP and PNG files separately.
  See [EXGL build and tests](extk-1.2/appdemo/EXGL.en.md) for portable C++ and ARM NEON
  options, font pack deployment, and benchmarks.

The memory layouts of callbacks, widgets, watches, and streams have changed.
Rebuild apps and libraries with matching headers even if the shared library names are unchanged.

To build on Windows, open `extk-1.2/build-vs2026/extk-1.2-vs2026.sln` (Visual Studio 2026) or
`extk-1.2/build-vs2022/extk-1.2-x64.sln` (Visual Studio 2022).
Both solutions include the `appcore`, `appdemo`, `appdemo2`, and `appcai` projects.
Building `appcore` produces the static `libec2` library and the Windows console application.

## Running

On Linux, run these commands from the repository root to start appdemo in `extk-1.2/appdemo/`.
The app reads `ex2demo.ini` there, and the Cairo build also looks for `res/` there.

```sh
cd extk-1.2/appdemo
../out/dbg/appdemo_x11_x64_exgl_a.bin
```

| Input | Action |
|---|---|
| Arrow keys, Tab, Enter | Move focus, activate a button |
| Esc | Close the dialog or test results, or quit if neither is open. |
| `Right Panel` | Show/hide the right pane |
| `Run appcore` | Run 12 self-tests in the external appcore executable and display each result and the totals |
| `Connect 4` / `Disconnect` | Open or close four TCP connections to one local `appcore` server |
| `Setup` → `TCP` | Choose the target rate per channel and the payload size |
| `Setup` → [Stress Test](extk-1.2/docs/refdoc/en/app/appdemo.md#stress-test) | Set the request window, target FPS, and number of translucent layers |
| `Draw Trace` | Turn redrawn-region outlines on/off |
| Terminal input or `echo halt > /tmp/appdemo.fifo` | Runtime commands (`halt`, `enum`, `dp <n>`) |

Build `appcore` separately, then click `Right Panel` at the bottom.
The first button on the right is `Run appcore` and the second is
[`Connect 4`](extk-1.2/docs/refdoc/en/app/appdemo.md#connect-4).
If the executable is elsewhere, set
[`APPDEMO_APPCORE`](extk-1.2/docs/refdoc/en/app/appdemo.md#connecting-to-appcore) to its path.

Each button starts `appcore` without arguments and sends
[standard input commands](extk-1.2/docs/refdoc/en/app/appcore.md#controls) over a private pipe.
`Run appcore` sends `selftest`. `Connect 4` sends `tcp listen 0` and `set`.
Once the server confirms the settings, the four channels connect to the same server port.
In `appcore`, `WatchNet` registers up to 16 connected sockets with its `IoMux`.
The [architecture diagram](extk-1.2/docs/refdoc/en/app/appdemo.md#four-channel-architecture)
shows the communication paths.
The [sequence diagram](extk-1.2/docs/refdoc/en/app/appcore.md#four-channel-sequence)
shows how the four channels switch to the new settings together.

In `Setup`, press `F2` and then `End` to enable stress testing.
The top bar shows CPU usage for `appdemo`, FPS, receive rates, mean round-trip time, and errors.
Press `F1` to select unlimited transmission and payloads up to 64 KiB.
Press `F2` and then `Home` to restore the previous TCP settings.

### appcore

`appcore` runs independently without a display or renderer.

In Visual Studio, set `appcore` as the startup project and run the x64 build.
Start the program without arguments to enter commands at the `appcore>` prompt.
Run this command from `extk-1.2/` in Windows PowerShell to test the VS2026 Release build.
For VS2022, replace `build-vs2026` with `build-vs2022` in the path.

```powershell
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

In an MSYS2 shell on Windows, run `make CONF_SDK=MSYS64 test-appcore` from `extk-1.2/`.
On x86-64 Linux, run these commands from the same directory to build the app and run the self-tests
and the TCP reconnect test.

```sh
make test-appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 1000 --reconnect 2
```

See the [appcore manual](extk-1.2/docs/refdoc/en/app/appcore.md) for instructions on connecting
appdemo to the TCP server on Linux.

### appcai

[appcai](extk-1.2/appcai/README.en.md) displays up to 25 videos in a grid and plays audio
from the selected channel.
If the current directory has no `caminfo.ini`, the app opens with an empty 5×5 grid.

On x86-64 Linux, build and run the X11 version from `extk-1.2/`.

```sh
make -j8 appcai
out/dbg/appcai_x11_x64_a.bin
```

On Windows, run `make CONF_SDK=MSYS64 -j8 appcai` in the same directory in MSYS2 MINGW64,
then run `out/dbg/appcai_win32_x64_a.exe`.
GNU Make builds on Linux and MSYS2 use FFmpeg 5.1 or later and SDL2 2.0.16 or later for playback.

In the Visual Studio 2022 and 2026 solutions, build the `appcai` project for x64.
MSVC uses `ffmpeg-d` (Debug) and `ffmpeg` (Release) in `external/` next to the repository.
Release builds use `ffmpeg-r` if `ffmpeg` is missing.
MSVC builds use WinMM for audio output.
The VS2026 Debug executable is `extk-1.2/build-vs2026/appcai/x64/Debug/appcai.exe`.

See the [appcai manual](extk-1.2/docs/refdoc/en/app/appcai.md) for channel settings and
instructions for saving a PNG without a display.

### appdemo2

appdemo2 includes a toy animation, a profile editor with Korean input, theme and language settings,
and PNG capture.
On Linux, appdemo2 receives commands over a FIFO.
On Windows, it uses the named pipe `\\.\pipe\appdemo2`.
Both platforms support input recording, playback, and redirected standard input.
[appdemo2 guide](extk-1.2/appdemo2/README.en.md) ·
[libex2 API patterns](extk-1.2/docs/extk.api/intro/en/appdemo2-02.md)

On Windows, build the `appdemo2` project in the Visual Studio 2022 or 2026 solution.
To see logs and command responses in a console, launch `appdemo2.exe` from
`extk-1.2/build-vs2022/appdemo2/` or `extk-1.2/build-vs2026/appdemo2/`, depending on which solution
you built.
[Windows console examples](extk-1.2/appdemo2/README.en.md#view-logs-in-the-windows-console)

On Linux, run the X11 build of appdemo2 from the repository root with these commands.

```sh
cd extk-1.2/appdemo2
../out/dbg/appdemo2_x11_x64_a.bin
```

Run the following commands from `extk-1.2/` to install appdemo2, its two fonts, and its About image
in `pkg/bin_x11_x64/` and start the app from that directory.
Use `make install CONF_X11=y` to install the complete package.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

## Test results

These results are from a clean build and run of appdemo with the December 8, 2026 defaults.

| Item | Result |
|---|---|
| Environment | x86-64 Linux (X11), GCC, `make CONF_X11=y -j16` |
| Build | Building 28 libex2 files twice (for `.a` and `.so`) and 12 appdemo files took about 10 seconds. |
| Warnings | 20 (unused variables, `this` compared to NULL) |
| Run | 800×480 X11 window. The menu, panes, modal dialog, animation, and redrawn-region outlines all worked |
| Exit | Clean exit with the `halt` command (`WatchGui::cleanup` → `WatchApp::cleanup`) |

## Documents

The [development notes](extk-1.2/docs/devnote/en/README.md) and [design history](DESIGN.en.md)
explain design decisions and report measurements.
The [appcore design](extk-1.2/appcore/SDD.en.md) and [appdemo design](extk-1.2/appdemo/SDD.en.md)
describe each application's architecture and data flow.
Use the language link at the top of a document to switch editions.

The [bilingual reference](extk-1.2/docs/refdoc/README.en.md) includes the
[API index](extk-1.2/docs/refdoc/en/api/README.md) and
[app manuals](extk-1.2/docs/refdoc/en/app/README.md).

The [Embedded GUI toolkit series](extk-1.2/docs/extk.api/intro/en/README.md) lists all 30
articles. The English and Korean indexes track board and blog publication separately.
The series covers libec2 (01–04), appcore (05–08), libex2 (09–14), appdemo (15–17),
appdemo2 (18–28), and the bilingual reference indexes (29–30), in that order.
For all 54 Korean board and blog posts, see the
[introductory articles, 01–30 (Korean)](extk-1.2/docs/extk.api/intro/README.md) and
[development notes, 31–54 (Korean)](extk-1.2/docs/devnote/README.md#게시판과-블로그).
[Article 29](extk-1.2/docs/extk.api/intro/en/ref-api.md) lists the API reference pages, and
[article 30](extk-1.2/docs/extk.api/intro/en/ref-app.md) lists the app guides and code
walkthroughs.
Both link to the Korean and English editions.

The following links open articles 09–15 on the blog in Korean.

| Document | Contents |
|---|---|
| [libex2 API reference](https://www.execunix.net/2026/12/appdemo2-libex2-api.html) | App structure, widgets, windows, callbacks, messages, and the drawing API |
| [ExCallback design](https://www.execunix.net/2026/12/appdemo2-api-01.html) | How to use ExCallback and how it compares with Photon callbacks and Qt signals and slots |
| [ExWatch](https://www.execunix.net/2026/12/appdemo2-api-02.html) | GUI event loops and notifications between threads on Windows and Linux |
| [ExRender](https://www.execunix.net/2026/12/appdemo2-api-03.html) | Region-based culling and opaque/transparent drawing optimization |
| [ExWidget tree](https://www.execunix.net/2026/12/appdemo2-api-04.html) | Intrusive circular list vs. STL containers, with benchmarks |
| [Build system](https://www.execunix.net/2026/12/appdemo2-api-05.html) | mkcore analysis and the default build process |
| [appdemo guide](https://www.execunix.net/2026/12/appdemo2-api-06.html) | Building and running appdemo, screen layout, and console commands |

## License

Source files are GPL-2.0-or-later (`SPDX-License-Identifier: GPL-2.0+`).
The repository's [LICENSE](LICENSE) contains the full text of the GNU GPL v3.
