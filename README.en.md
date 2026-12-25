# extk - execunix toolkit

[한국어](README.md) | **English**

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk is a lightweight C++ GUI toolkit that runs the same code on embedded Linux boards and on Windows. The screen is a tree of rectangular widgets, and behavior is expressed as callbacks. It provides the core library **libex2** and two examples, **appdemo** and **appdemo2**.

![appdemo main window](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png)

## Features

- **Lightweight widget tree**: an intrusive circular list with the link pointers stored inside each widget. Attaching, detaching, and changing Z-order take O(1) time and allocate no memory.
- **Callback-centric design**: modeled on QNX Photon callback chains and Qt Signal/Slot member-function connections. A callback's return value (`Ex_Continue`, `Ex_Break`, `Ex_Remove`, `Ex_Halt`) controls the event flow. No code generator such as moc is needed.
- **Region-based rendering**: only changed regions are redrawn, and areas hidden behind opaque widgets are skipped (occlusion culling). Drawing uses cairo.
- **Per-thread event loops (`ExWatch`)**: each thread runs its own timers, fd/HANDLE watches, and message processing, with the same API on Windows and Linux.
- **Multiple output targets**: X11 windows, the Linux framebuffer (`/dev/fb0`), and Win32 windows.
- **Cross compilation**: toolchain settings for i.MX6/8/9 (Yocto), Zynq (PetaLinux), and Raspberry Pi 4/5 are included.

## Screenshots

These screenshots show appdemo running with the default build settings (x86-64 Linux, X11).

| | |
|---|---|
| ![Menu and right pane](extk-1.2/docs/extk.api/intro/img/appdemo-02-menu.png) | ![Modal setup dialog](extk-1.2/docs/extk.api/intro/img/appdemo-03-setup.png) |
| **Menu and panes**: the menu bar with a popup menu, and the right pane shown with a button | **Modal dialog**: a translucent setup dialog opened with `ExModalBlock()` |
| ![Redrawn regions](extk-1.2/docs/extk.api/intro/img/appdemo-04-drawtrap.png) | ![Main window](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png) |
| **Redrawn regions**: `exDrawFuncTrap` outlines the regions redrawn in this frame. Only the animated parts are redrawn. | **Main window**: image background, translucent panes and buttons, text animation, and a composited back-buffer widget |

## Repository layout

```
extk-1.2/
├── libex2/          # GUI library (widgets, windows, callbacks, renderer, event loop, images, cairo wrapper)
│   ├── target-ar/   #   static library build
│   └── target-so/   #   shared library build
├── appdemo/         # original example and shared fonts and images (res/)
├── appdemo2/        # example application with build and run instructions
├── mkcore/          # shared build settings (config.mk, depend.mk)
├── refdoc/          # Korean and English API and app manuals for libex2 and libextk
├── extk.api/        # articles published on api.execunix.net
│   └── intro/       #   Embedded GUI toolkit articles 01–20 (Markdown)
├── build-vs2022/    # Visual Studio 2022 projects for Windows
├── build-vs2026/    # Visual Studio 2026 projects for Windows
└── Makefile         # builds libex2 and the examples
```

## Build (Linux)

Example development packages (Debian/Ubuntu package names):

```sh
sudo apt install build-essential libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev libgtk-3-dev
```

The commands below use the host compiler and X11 output.

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)                  # debug build
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 build
make CONF_X11=y clean
```

Build outputs go to `extk-1.2/out/dbg/`. With `RELEASE_BUILD=y`, the same files go to `extk-1.2/out/rel/`.

| File | Contents |
|---|---|
| `out/dbg/libex2_x11_x64.a` | libex2 static library |
| `out/dbg/libex2_x11_x64.so` | libex2 shared library |
| `out/dbg/appdemo_x11_x64_a.bin` | appdemo executable (statically linked) |
| `out/dbg/appdemo2_x11_x64_a.bin` | appdemo2 executable (statically linked) |

- Omitting `CONF_X11` produces a framebuffer (`_fb0`) build.
- Use `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5` to cross compile.

To build on Windows, open `extk-1.2/build-vs2026/extk-1.2-vs2026.sln` (Visual Studio 2026) or
`extk-1.2/build-vs2022/extk-1.2-x64.sln` (Visual Studio 2022). Both solutions contain the `appdemo`
and `appdemo2` projects.

## Running

appdemo looks for its resources (`res/`) and settings file (`ex2demo.ini`) relative to the current directory, so run it from the `appdemo` directory.

```sh
cd extk-1.2/appdemo
../out/dbg/appdemo_x11_x64_a.bin
```

| Input | Action |
|---|---|
| Arrow keys, Tab, Enter | Move focus, activate a button |
| Esc | Quit (or close the dialog if one is open) |
| `btns0-1` | Show/hide the right pane |
| `btns1-1` | Open the modal setup dialog |
| `btns1-5` | Turn redrawn-region outlines on/off |
| Terminal input or `echo halt > /tmp/appdemo.fifo` | Runtime commands (`halt`, `enum`, `dp <n>`) |

### appdemo2

appdemo2 includes a toy animation, a profile editor with Korean input, theme and language settings, and PNG capture. On Linux, it accepts commands over a FIFO and supports input recording and playback. On Windows, it receives commands over the named pipe `\\.\pipe\appdemo2`. Both platforms support redirected standard input. [appdemo2 guide (Korean)](extk-1.2/appdemo2/README.md) · [libex2 API patterns (Korean)](extk-1.2/docs/extk.api/intro/appdemo2-02.md)

On Windows, build the `appdemo2` project in the Visual Studio 2022 or 2026 solution. To see logs and command responses in a console, launch `appdemo2.exe` from `extk-1.2/build-vs2022/appdemo2` or `extk-1.2/build-vs2026/appdemo2`, depending on which solution you built. [Windows console examples (Korean)](extk-1.2/appdemo2/README.md#windows-콘솔에서-로그-보기)

On Linux, build and run the example from `extk-1.2/appdemo2`.

```sh
cd extk-1.2/appdemo2
../out/dbg/appdemo2_x11_x64_a.bin
```

From `extk-1.2`, the commands below install appdemo2, its two fonts, and its About image in `pkg/bin_x11_x64/`, then run it there. Use `make install CONF_X11=y` to install the complete package.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

## Test results

On 2026-12-08, appdemo was built from scratch and run with the default build settings.

| Item | Result |
|---|---|
| Environment | x86-64 Linux (X11), GCC, `make CONF_X11=y -j16` |
| Build | Succeeded. libex2: 28 files × 2 (`.a`, `.so`); appdemo: 12 files. About 10 seconds |
| Warnings | 20 (unused variables, `this` compared to NULL) |
| Run | 800×480 X11 window. The menu, panes, modal dialog, animation, and redrawn-region outlines all worked |
| Exit | Clean exit with the `halt` command (`WatchApp::cleanup` → `fini(0)`) |

## Documents

The [bilingual reference](extk-1.2/docs/refdoc/README.md) includes the [API index](extk-1.2/docs/refdoc/en/api/README.md) and [app manuals](extk-1.2/docs/refdoc/en/app/README.md).

The [Embedded GUI toolkit series](extk-1.2/docs/extk.api/intro/README.md) lists all 20 articles in Korean with links to the board and blog. [Post 19](extk-1.2/docs/extk.api/intro/ref-api.md) lists the API reference pages, and [post 20](extk-1.2/docs/extk.api/intro/ref-app.md) lists the app guides and chapters. Both link to the Korean and English editions.

The table below links to the blog versions of posts 1–7.

| Document | Contents |
|---|---|
| [libex2 API reference](https://www.execunix.net/2026/12/libex2-api-extk-12.html) | App skeleton, widgets, windows, callbacks, timers, event loop, drawing API |
| [appdemo guide](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) | Build, run, screen layout, source layout, example patterns |
| [ExCallback design](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) | Comparison with Photon callbacks and Qt Signal/Slot, and usage |
| [ExWatch](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) | Thread event loop and synchronization shared by Windows and Linux |
| [ExRender](https://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) | Region-based culling and opaque/transparent drawing optimization |
| [ExWidget tree](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) | Intrusive circular list vs. STL containers, with benchmarks |
| [Build system](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) | mkcore analysis and the default build process |

## License

Source files are GPL-2.0-or-later (`SPDX-License-Identifier: GPL-2.0+`). The repository's [LICENSE](LICENSE) contains the full text of the GNU GPL v3.
