# extk - execunix toolkit

[한국어](README.md) | **English**

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk is a C++17 toolkit for console and graphical applications on embedded Linux and Windows.

| Purpose | Library and public header | What to try |
| --- | --- | --- |
| Console | **libec2** · [`<excore.h>`](extk-1.2/libex2/excore.h) | Run communication tests with [appcore](extk-1.2/docs/refdoc/en/app/appcore.md) and check send and receive counts and round-trip times. |
| User experience (UX) | **libex2** · [`<ex.h>`](extk-1.2/libex2/ex.h) | Hold a button in [appdemo](extk-1.2/docs/refdoc/en/app/appdemo.md) to move a panel. [appdemo2](extk-1.2/docs/refdoc/en/app/appdemo2.md) also uses libextk for list views and Korean text input. |

Both libraries share the callback, event loop, timer, and communication APIs.
Link each executable with either `libec2` or `libex2`.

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
  In GUI apps, the main thread handles common I/O.
  A separate GUI thread owns windows, widgets, modal loops, and rendering.
  In `appdemo` and `appdemo2`, `WndMain` registers its animation timers with `WatchApp`.
  `WatchGui` applies the latest values to widgets on the GUI thread.
- **[libec2 (Korean)](extk-1.2/libex2/CORE.md)** is a console library that runs without a display.
  Run `make libec2` and `make test-core` from `extk-1.2/`.
  [appcore](extk-1.2/docs/refdoc/en/app/appcore.md) also tests communication across devices
  and processes.
- **Output targets** include X11 windows, the Linux framebuffer (`/dev/fb0`), and Win32 windows.
- **Cross-compilation** settings cover i.MX6/8/9 (Yocto), Zynq (PetaLinux), and Raspberry Pi 4/5.

## Screenshots

These screenshots show appdemo running on x86-64 Linux with X11.

| | |
|---|---|
| ![Menu and right pane](extk-1.2/docs/extk.api/intro/img/appdemo-02-menu.png) | ![Modal setup dialog](extk-1.2/docs/extk.api/intro/img/appdemo-03-setup.png) |
| The **popup menu** opens from the menu bar, and `btns0-1` shows the **right pane**. | Pressing `btns1-1` opens the translucent **setup dialog** in modal mode. |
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
    │   ├── core.mk      #   static libec2 library for console apps
    │   ├── target-ar/   #   static libex2 library for UX
    │   └── target-so/   #   shared libex2 library for UX
    ├── libextk/         # toolkit library (buttons, common and extended widgets, layouts, list views, dialogs, resources, and the builder runtime)
    ├── extkbldr/        # screen editor and command-line tool (host tool, built separately with make extkbldr)
    ├── appcore/         # console app for testing event handling and communication in libec2
    ├── appdemo/         # libex2 UX example and shared fonts and images (res/)
    ├── appdemo2/        # example with a counter, animation, list views, and dialogs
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
    ├── libex/ appcai/   # previous-generation library and application sources (not built)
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

| File | Contents |
|---|---|
| `out/dbg/libex2_x11_x64.a` | Static libex2 library for Cairo |
| `out/dbg/libex2_x11_x64.so` | Shared libex2 library for Cairo |
| `out/dbg/appcore_linux_x64_a.bin` | Optional appcore executable (statically linked with libec2) |
| `out/dbg/appdemo_x11_x64_a.bin` | Optional Cairo appdemo executable (static link) |
| `out/dbg/libex2_x11_x64_exgl.a`, `out/dbg/libex2_x11_x64_exgl.so` | EXGL static and shared libraries |
| `out/dbg/appdemo_x11_x64_exgl_a.bin`, `out/dbg/appdemo_x11_x64_exgl.fonts`, `out/dbg/appdemo_x11_x64_exgl.images` | Default EXGL executable, font pack, and image pack |
| `out/dbg/libextk_x11_x64_exgl.a`, `out/dbg/libextk_x11_x64_exgl.so` | Optional EXGL button, layout, and list view libraries |
| `out/dbg/appdemo2_x11_x64_a.bin` | appdemo2 executable (statically linked) |

- Omitting `CONF_X11` produces a framebuffer (`_fb0`) build.
- Use `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5` to cross compile.
- In an MSYS2 shell on Windows, `make CONF_SDK=MSYS64` selects 64-bit MinGW-w64 GCC
  and builds `libec2` and `out/dbg/appcore_win32_x64_a.exe`.
- On Linux and Visual Studio, appdemo defaults to EXGL.
  On Linux, use `make appdemo RENDERER=cairo` for Cairo or `RENDERER=both` for both builds.
  With Visual Studio, pass `/p:RENDERER=cairo` to MSBuild to select Cairo.
- libextk and its existing apps use Cairo by default.
  The [EXGL build (Korean)](extk-1.2/libextk/README.md) includes buttons, button groups,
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
  See [EXGL build and tests (Korean)](extk-1.2/appdemo/EXGL.md) for portable C++ and ARM NEON
  options, font pack deployment, and benchmarks.

The memory layouts of callbacks, widgets, watches, and streams have changed.
Rebuild apps and libraries with matching headers even if the shared library names are unchanged.

To build on Windows, open `extk-1.2/build-vs2026/extk-1.2-vs2026.sln` (Visual Studio 2026) or
`extk-1.2/build-vs2022/extk-1.2-x64.sln` (Visual Studio 2022).
Both solutions include the `appdemo` and `appdemo2` projects.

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
| Esc | Quit (or close the dialog if one is open) |
| `btns0-1` | Show/hide the right pane |
| `btns1-1` | Open the modal setup dialog |
| `btns1-5` | Turn redrawn-region outlines on/off |
| Terminal input or `echo halt > /tmp/appdemo.fifo` | Runtime commands (`halt`, `enum`, `dp <n>`) |

### appcore

On x86-64 Linux, run `make test-appcore` in `extk-1.2/` to build and run the self-tests.
In an MSYS2 shell on Windows, run `make CONF_SDK=MSYS64 test-appcore`.
`appcore` runs independently without a display or renderer.

```sh
make test-appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 1000 --reconnect 2
```

See the [appcore manual](extk-1.2/docs/refdoc/en/app/appcore.md) for instructions on connecting
appdemo to the TCP server on Linux.

### appdemo2

appdemo2 includes a toy animation, a profile editor with Korean input, theme and language settings,
and PNG capture.
On Linux, appdemo2 receives commands over a FIFO.
On Windows, it uses the named pipe `\\.\pipe\appdemo2`.
Both platforms support input recording, playback, and redirected standard input.
[appdemo2 guide (Korean)](extk-1.2/appdemo2/README.md) ·
[libex2 API patterns (Korean)](extk-1.2/docs/extk.api/intro/appdemo2-02.md)

On Windows, build the `appdemo2` project in the Visual Studio 2022 or 2026 solution.
To see logs and command responses in a console, launch `appdemo2.exe` from
`extk-1.2/build-vs2022/appdemo2/` or `extk-1.2/build-vs2026/appdemo2/`, depending on which solution
you built.
[Windows console examples (Korean)](extk-1.2/appdemo2/README.md#windows-콘솔에서-로그-보기)

On Linux, run the X11 build of appdemo2 from the repository root with these commands.

```sh
cd extk-1.2/appdemo2
../out/dbg/appdemo2_x11_x64_a.bin
```

From `extk-1.2/`, the commands below install appdemo2, its two fonts, and its About image in
`pkg/bin_x11_x64/`, then run it there.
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

The [bilingual reference (Korean)](extk-1.2/docs/refdoc/README.md) includes the
[API index](extk-1.2/docs/refdoc/en/api/README.md) and
[app manuals](extk-1.2/docs/refdoc/en/app/README.md).

The [Embedded GUI toolkit series (Korean)](extk-1.2/docs/extk.api/intro/README.md) lists all 30
articles with board and blog links for the published ones.
The series covers libec2 (01–04), appcore (05–08), libex2 (09–14), appdemo (15–17),
appdemo2 (18–28), and the bilingual reference indexes (29–30), in that order.
The index includes links to new board posts once they are published.
[Article 29 (Korean)](extk-1.2/docs/extk.api/intro/ref-api.md) lists the API reference pages, and
[article 30 (Korean)](extk-1.2/docs/extk.api/intro/ref-app.md) lists the app guides and code
walkthroughs.
Both link to the Korean and English editions.

The following links open articles 09–15 on the blog in Korean.

| Document | Contents |
|---|---|
| [libex2 API reference](https://www.execunix.net/2026/12/libex2-api-extk-12.html) | App skeleton, widgets, windows, callbacks, timers, event loop, drawing API |
| [ExCallback design](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) | Comparison with Photon callbacks and Qt Signal/Slot, and usage |
| [ExWatch](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) | Thread event loop and synchronization shared by Windows and Linux |
| [ExRender](https://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) | Region-based culling and opaque/transparent drawing optimization |
| [ExWidget tree](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) | Intrusive circular list vs. STL containers, with benchmarks |
| [Build system](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) | mkcore analysis and the default build process |
| [appdemo guide](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) | Build, run, screen layout, source layout, example patterns |

## License

Source files are GPL-2.0-or-later (`SPDX-License-Identifier: GPL-2.0+`).
The repository's [LICENSE](LICENSE) contains the full text of the GNU GPL v3.
