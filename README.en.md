# extk - execunix toolkit

[한국어](README.md) | **English**

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk is a lightweight C++ GUI toolkit for embedded Linux and Windows. Screens are trees of rectangular widgets, and callbacks define behavior. **libex2** provides windows, rendering and the event loop. **libextk** adds standard widgets and XML UI documents, and **extkbldr** edits those documents and generates C++.

![appdemo main window](extk-1.2/doc/images/appdemo-01-main.jpg)

## Features

- **Lightweight widget tree**: an intrusive circular list with the link pointers stored inside each widget. Attaching, detaching and changing Z-order are O(1) and allocate no memory.
- **Callback-centric design**: modeled on QNX Photon callback chains and Qt Signal/Slot member-function connections. A callback's return value (`Ex_Continue`, `Ex_Break`, `Ex_Remove`, `Ex_Halt`) controls the event flow. No moc and no heap allocation are needed.
- **Region-based rendering**: only changed regions are redrawn, and areas hidden behind opaque widgets are skipped (occlusion culling). Drawing uses cairo.
- **Per-thread event loops (`ExWatch`)**: each thread runs its own timers, fd/HANDLE watches and message processing, with the same API on Windows and Linux.
- **Multiple output targets**: X11 windows, the Linux framebuffer (`/dev/fb0`), and Win32 windows.
- **Cross compilation**: toolchain settings for i.MX6/8/9 (Yocto), Zynq (PetaLinux) and Raspberry Pi 4/5 are included.
- **XML UI and builder**: Load a screen at runtime or generate C++ from it. Project XML links a startup screen to in-window modal dialogs. On Linux X11, the builder can compile the generated app and launch it separately.

## Screenshots

These were taken by running appdemo with the default build settings (x86-64 Linux, X11).

| | |
|---|---|
| ![Menu and right pane](extk-1.2/doc/images/appdemo-02-menu.jpg) | ![Modal setup dialog](extk-1.2/doc/images/appdemo-03-setup.jpg) |
| **Menu and panes**: menu bar with a popup menu, and the right pane turned on with a button | **Modal dialog**: a translucent setup window opened with `ExModalBlock()` |
| ![Redrawn regions](extk-1.2/doc/images/appdemo-04-drawtrap.jpg) | ![Main window](extk-1.2/doc/images/appdemo-01-main.jpg) |
| **Redrawn regions**: `exDrawFuncTrap` outlines the regions redrawn in this frame. Only the animated parts are redrawn. | **Main window**: image background, translucent panes and buttons, text animation, and an off-screen window composited in |

## Repository layout

```
extk-1.2/
├── libex2/          # GUI library (widgets, windows, callbacks, renderer, event loop, images, cairo wrapper)
│   ├── target-ar/   #   static library build
│   └── target-so/   #   shared library build
├── libextk/         # standard widgets, XML screens and projects, desktop host
├── extkbldr/        # UI builder, command-line tools, examples and regression tests
├── appdemo/         # example program (src/, res/ fonts and images)
├── appkodi/         # media center example
├── mkcore/          # shared build settings (config.mk, depend.mk)
├── doc/             # documents (HTML, Korean)
├── build-vs2026/    # Visual Studio projects for Windows
└── Makefile         # build dependencies for the libraries and applications
```

## Build (Linux)

Example development packages (Debian/Ubuntu package names):

```sh
sudo apt install build-essential libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev libgtk-3-dev
```

Omit `CONF_SDK` to use the host compiler. Set `CONF_X11=y` for X11 output.

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)                  # debug build
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 build
make CONF_X11=y clean
```

The outputs are placed in `extk-1.2/out/`.

| File | Contents |
|---|---|
| `out/libex2_x11_x64.a` | libex2 static library |
| `out/libex2_x11_x64.so` | libex2 shared library |
| `out/libextk_x11_x64.a` | libextk static library |
| `out/extkbldr_x11_x64.bin` | GUI builder and command-line tools |
| `out/appdemo_x11_x64.bin` | appdemo executable |

- Without `CONF_X11`, you get a framebuffer (`_fb0`) build. The lower-level `libex2` path can draw directly to the framebuffer, but `libextk`'s `EtHost` only supports headless mode in this configuration. extkbldr can still validate documents, render PNGs and generate code without a window.
- Use `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5` to cross compile.

On Windows, open `extk-1.2/build-vs2026/extk-1.2-vs2026.sln` in Visual Studio.

## Running

appdemo looks for its resources (`res/`) and settings file (`ex2demo.ini`) relative to the current directory, so run it from the `appdemo` directory.

```sh
cd extk-1.2/appdemo
../out/appdemo_x11_x64.bin
```

| Input | Action |
|---|---|
| Arrow keys, Tab, Enter | Move focus, activate a button |
| Esc | Quit (or close the dialog if one is open) |
| `btns0-1` | Show/hide the right pane |
| `btns1-1` | Open the modal setup dialog |
| `btns1-5` | Turn redrawn-region outlines on/off |
| Terminal input or `echo halt > /tmp/app.fifo` | Runtime commands (`halt`, `enum`, `dp <n>`) |

### Building and running an XML project

After building for Linux X11, run the following from the repository root. You can also open the project in the builder and choose **Build → Build and Run** (`빌드 → 빌드 및 실행`). `Ctrl+T` tests inside the builder without compiling the app.

```sh
cd extk-1.2
out/extkbldr_x11_x64.bin build-run extkbldr/ui/settings-project/settings-demo.xml -o out/settings-demo
```

Add `--build-only` to compile without a display. See the [extkbldr guide](extk-1.2/extkbldr/README.md#빌드-및-실행-linux-x11) for output paths, logs and how regeneration preserves user code.

## Test results

On 2026-12-09, both configurations built on x86-64 Linux and passed `make -C extkbldr CONF_X11=y test` (X11) and `make -C extkbldr CONF_X11=n test` (framebuffer). The X11 verification also covered `make -C extkbldr CONF_X11=y test-x11` and building and running the settings example on an X11 desktop. This verification did not cover direct framebuffer output or Windows execution.

The following table records the clean build and X11 run of appdemo on 2026-12-08.

| Item | Result |
|---|---|
| Environment | x86-64 Linux (X11), GCC, `make CONF_X11=y -j16` |
| Build | Succeeded. libex2: 28 files × 2 (`.a`, `.so`); appdemo: 12 files. About 10 seconds |
| Warnings | 20 (unused variables, `this` compared to NULL) |
| Run | 800×480 X11 window. Menu, panes, modal dialog, animation and redrawn-region outlines all worked |
| Exit | Clean exit with the `halt` command (`WatchApp::cleanup` → `fini(0)`) |

## Documents

The documents in `extk-1.2/doc/` are also published on the blog (in Korean).

| Document | Contents |
|---|---|
| [libextk guide](extk-1.2/libextk/README.md) | Standard widgets, runtime XML loading, project API and a first-screen example |
| [extkbldr guide](extk-1.2/extkbldr/README.md) · [widget reference](extk-1.2/extkbldr/WIDGETS.md) | Visual editing, code generation, build and run, and widget properties and events |
| [Embedded GUI toolkit comparison](EMBEDDED_GUI_TOOLKITS.md) | extk, LVGL, MiniGUI and Qt for MCUs compared by design and deployment workflow |
| [libex2 API reference](http://www.execunix.net/2026/12/libex2-api-extk-12.html) | App skeleton, widgets, windows, callbacks, timers, event loop, drawing API |
| [appdemo guide](http://www.execunix.net/2026/12/extk-appdemo-extk-12.html) | Build, run, screen layout, source layout, example patterns |
| [ExCallback design](http://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) | Comparison with Photon callbacks and Qt Signal/Slot, and usage |
| [ExWatch](http://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) | Thread event loop and synchronization shared by Windows and Linux |
| [ExRender](http://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) | Region-based culling and opaque/transparent drawing optimization |
| [ExWidget tree](http://www.execunix.net/2026/12/exwidget-stl-extk-12.html) | Intrusive circular list vs. STL containers, with benchmarks |
| [Build system](http://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) | mkcore analysis and the default build process |

## License

Source files are GPL-2.0-or-later (`SPDX-License-Identifier: GPL-2.0+`). The repository's [LICENSE](LICENSE) contains the full text of the GNU GPL v3.
