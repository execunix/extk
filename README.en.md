# extk - execunix toolkit

[한국어](README.md) | **English**

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk is a C++17 toolkit for console and graphical applications on embedded Linux and Windows.

| Purpose | Library and public header | What to try |
| --- | --- | --- |
| Console | **libec2** · [`<excu2.h>`](extk-1.2/libex2/excu/excu2.h) | Run communication tests with [appcore](extk-1.2/docs/refdoc/en/app/appcore.md) and check send and receive counts and round-trip times. |
| GUI foundation | **libex2** · [`<extk2.h>`](extk-1.2/libex2/extk/extk2.h) | Hold a button in [appdemo](extk-1.2/docs/refdoc/en/app/appdemo.md) to move a panel. |
| Common widgets | **libexux** · [`<exux2.h>`](extk-1.2/libex2/exux/exux2.h) | Scroll a list view and enter Korean text in [appdemo2](extk-1.2/docs/refdoc/en/app/appdemo2.md). |
| XML screens and code generation | **libexux** · [`<exbuilder.h>`](extk-1.2/libex2/exux/exbuilder.h) | Place widgets and generate C++ code in [extkbldr](extk-1.2/extkbldr/README.en.md). |

`libec2` and `libex2` each compile the callback, event loop, timer, and communication code.
Link each executable with only one of the two libraries.
For static builds of apps that use common widgets or XML screens, link `libexux`, `libex2`, and
the system libraries in that order.

[Design and migration guide](extk-1.2/docs/devnote/en/22_Integrated_Design.md) ·
[Widget hierarchy](extk-1.2/docs/devnote/en/img/22-01-widget-hierarchy.svg)

![appdemo main window](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png)

## Features

- **Lightweight widget trees** use pointers in each widget to link siblings in a circular,
  doubly linked list.
  Link updates for attachment, detachment, and Z-order changes take O(1) time and no extra memory.
- **Callbacks** follow QNX Photon callback chains and Qt Signal/Slot member function connections.
  A callback controls event flow by returning `Ex_Continue`, `Ex_Break`, `Ex_Remove`, or `Ex_Halt`.
  Callbacks require no separate code generator such as moc.
- **Region-based rendering** redraws only changed regions and skips areas hidden by opaque widgets.
  libex2 and the extended widgets draw with EXGL.
  Applications can use Cairo in their own callbacks.
  Draw callbacks read widget state and draw only in the supplied region.
  Change widgets and call `damage()` in input handlers or timers.
  [Caller-owned GUI storage](DESIGN.en.md#35-caller-owned-gui-storage) lets you plan memory for
  region operations, widget reclamation, and screen updates before entering the main loop.
- **[Text layout](extk-1.2/docs/refdoc/en/api/ExTextLayout.md#shape)** uses HanShape in `libexux`
  to position modern Hangul, Latin letters, and digits from left to right.
  [Multiline layout](extk-1.2/docs/refdoc/en/api/ExTextLayout.md#block) uses ICU for line breaks
  and paragraph direction and displays Hebrew and Arabic with suitable fonts.
  ICU identifies grapheme boundaries in the original text so you can select and delete
  decomposed Hangul one syllable at a time.
- **[The text editor](extk-1.2/docs/refdoc/en/api/ExTextEditor.md)** reuses paragraph layouts.
  Multiple views can share a [document](extk-1.2/docs/refdoc/en/api/ExTextDocument.md).
  Open multiple text tabs in `extkbldr` and search or replace unsaved text.
  [Deployment checks](extk-1.2/docs/TEXT-DEPLOY.en.md) detect indirect HarfBuzz dependencies.
- **Per-thread event loops (`ExWatch`)** process timers and messages and monitor file descriptors
  or handles.
  On Windows and Linux, `post()` and `postBatch()` send work to another watch.
  The default queue has 64 slots.
  With [caller storage](extk-1.2/docs/refdoc/en/api/ExWatch.md#init), choose any power of two
  from 1 to 64.
  [Timers](extk-1.2/docs/refdoc/en/api/ExTimer.md) support microsecond delays and absolute
  deadlines alongside the existing millisecond API.
  When `runGui()` starts a separate GUI thread, the main thread handles common I/O.
  The GUI thread manages windows, widgets, and rendering.
  Only the watch responsible for the GUI can enter a modal loop.
  In `appdemo` and `appdemo2`, `WndMain` registers its animation timers with `WatchApp`.
  `WatchGui` applies the latest values to widgets on the GUI thread.
- **[libec2](extk-1.2/libex2/CORE.en.md)** is a console library that runs without a display.
  Run `make libec2` and `make test-core` from `extk-1.2/`.
  Run `make sdk-core` to create the [source SDK](extk-1.2/libex2/SDK.en.md) in `pkg/sdk/libec2.zip`.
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
├── LICENSE          # MPL-2.0
├── LICENSE-MIT      # MIT
├── NOTICE           # Previous ExRegion implementation
├── .vscode/         # build and debug settings for VS Code opened at the repository root
└── extk-1.2/
    ├── libex2/          # library sources
    │   ├── excu/        #   console and shared core, excu2.h
    │   ├── exgl/        #   built-in EXGL renderer
    │   ├── extk/        #   base toolkit, extk2.h
    │   ├── exux/        #   extended widgets and builder runtime, exux2.h and exbuilder.h
    │   │   ├── Makefile #     libexux build rules
    │   │   ├── tests/   #     widget and integration tests
    │   │   └── *.md     #     libexux guides and change log
    │   ├── Makefile     #   builds the two libraries together or separately
    │   ├── core.mk      #   static libec2 library for console apps
    │   ├── target-ar/   #   static libex2 library for UX
    │   └── target-so/   #   shared libex2 library for UX
    ├── appcommon/       # Cairo implementation linked by GUI applications
    ├── extkbldr/        # screen editor and command-line tool (host tool, built separately with make extkbldr)
    ├── appcore/         # console app for testing event handling and communication in libec2
    ├── appdemo/         # libex2 UX example and shared fonts and images (res/)
    ├── appdemo2/        # example with a counter, animation, list views, and dialogs
    ├── appcai/          # multichannel video monitor (built separately with make appcai)
    ├── apptetris/       # game example
    ├── appkodi/         # media center example (built separately with make appkodi)
    ├── docs/
    │   ├── extk.api/    #   articles for api.execunix.net (intro/ 01–30)
    │   ├── refdoc/      #   Korean and English API references and app manuals for libec2, libex2, and libexux, and the web page generator (web/)
    │   ├── devnote/     #   design reviews, performance measurements, and test results
    │   └── TEXT-DEPLOY.en.md  # HarfBuzz checks and deployment (Korean in TEXT-DEPLOY.md)
    ├── mkcore/          # shared build settings (config.mk, depend.mk) and the deploy script (deploy.sh)
    │   └── msvc/        #   shared MSBuild settings for Visual Studio 2022 and 2026
    ├── tools/           # private FreeType and FFmpeg builds and HarfBuzz dependency checks
    ├── dependent.md     # external dependencies by app and build configuration files (Korean)
    ├── build-vs2022/    # Visual Studio 2022 solution for Windows
    ├── build-vs2026/    # Visual Studio 2026 solution for Windows
    ├── cairo-1.16.0/ pixman-0.40.0/ freetype-2.10.1/
    ├── libpng-1.6.37/ zlib-1.3.1/ jpeg-7/
    │                    # third-party library sources for Visual Studio builds
    ├── pkg/
    │   ├── bin_x11_x64/ #   make install output (X11 on x86-64 Linux)
    │   └── sdk/         #   libec2.zip produced by make sdk-core
    ├── make_app.sh      # i.MX8 cross-build and install script
    ├── envldlib         # sets LD_LIBRARY_PATH to run shared-library builds (. envldlib)
    └── Makefile         # builds the libraries and the examples
```

## Build (Linux)

On Debian and Ubuntu, install the following development packages for both configurations.
Apps built only with `CONF_CAIRO=n` have no direct dependency on `libcairo2-dev`.
Apps that use `libexux` require FreeType and ICU in both configurations.
See [External dependencies (Korean)](extk-1.2/dependent.md) for each app’s build requirements
and deployment files.

```sh
sudo apt install build-essential pkg-config libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev libicu-dev
```

Run these commands from the repository root to build the X11 apps with the host compiler.

```sh
cd extk-1.2
make CONF_X11=y CONF_CAIRO=y -j$(nproc)     # enable Cairo
make CONF_X11=y -j$(nproc)                  # debug build
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 build
```

Debug builds write to `extk-1.2/out/dbg/` and release builds to `extk-1.2/out/rel/`.
Both builds use the same filenames.
In `extk-1.2/`, `make CONF_X11=y clean` removes X11 debug outputs from both the default and
`CONF_CAIRO=y` builds, including both versions of appdemo.

On Linux, run these commands from `extk-1.2/` to build the libraries without the apps.

| Build | Command | Equivalent command |
| --- | --- | --- |
| Console and GUI cores (`libec2`, `libex2`) | `make -C libex2` | `make libec2 libex2` |
| Console core (`libec2`) | `make libec2` | `make -C libex2 libec2` |
| GUI core (`libex2`) | `make libex2` | `make -C libex2 libex2` |
| GUI core and common widgets (`libex2`, `libexux`) | `make libexux` | `make -C libex2/exux` |

The `all`, `release`, `install`, and `clean` targets of `make -C libex2` apply to both `libec2` and
`libex2`.
For common widgets and XML screens, run `make libexux` to build both `libex2` and `libexux`.
Add `CONF_X11=y` to build the GUI libraries for X11.
Display settings do not affect the console library.

The table lists debug outputs for X11 and console builds on x86-64 Linux.

| File | Contents |
|---|---|
| `out/dbg/libec2_linux_x64.a` | Static libec2 library for console apps |
| `out/dbg/libex2_x11_x64.a` | Static EXGL library for libex2 |
| `out/dbg/libex2_x11_x64.so` | Shared EXGL library for libex2 |
| `out/dbg/appcore_linux_x64_a.bin` | Optional appcore executable (statically linked with libec2) |
| `out/dbg/appdemo_x11_x64_a.bin` | Optional Cairo appdemo executable (static link) |
| `out/dbg/appdemo_x11_x64_exgl_a.bin`, `out/dbg/appdemo_x11_x64_exgl.fonts`, `out/dbg/appdemo_x11_x64_exgl.images` | Default EXGL executable, font pack, and image pack |
| `out/dbg/libexux_x11_x64.a`, `out/dbg/libexux_x11_x64.so` | EXGL widget libraries |
| `out/dbg/appdemo2_x11_x64_a.bin` | appdemo2 executable (statically linked) |
| `out/dbg/appcai_x11_x64_a.bin` | Optional appcai executable (statically linked with libexux and libex2) |

Include `<exgl.h>` to use [EXGL](extk-1.2/libex2/exgl/exgl.h).
Drawing callbacks borrow the embedded `ExglCtx` with `canvas->gc()`.
With `CONF_CAIRO=y`, apps use [AppGl](extk-1.2/appcommon/appgl.h) to attach a Cairo
context to the same pixel buffer and call `cairo_*` functions directly.
Set `-DCONF_CAIRO=1` when compiling this configuration outside the project Makefiles.

For Cairo builds, the executable compiles [appcommon/appgl.cpp](extk-1.2/appcommon/appgl.cpp)
and links Cairo and FreeType with either static or shared toolkit libraries.
Applications can reuse the same libex2 and libexux binaries whether or not they use Cairo.
Console apps and EXGL-only apps omit the adapter.

### Cairo settings by app

`CONF_CAIRO=n` selects EXGL.
`CONF_CAIRO=y` uses Cairo for the features listed below.
The defaults apply when you name a target and omit `CONF_CAIRO`.

| Target | Default | `n` | `y` |
| --- | --- | --- | --- |
| appdemo | `n` | EXGL font and image packs | Cairo drawing and original resources |
| appdemo2 | `y` | EXGL drawing and PNG output | Cairo drawing and PNG output |
| apptetris | `n` | EXGL board background and grid | Cairo board background and grid |
| appcai | `y` | EXGL video compositing | Cairo video compositing |
| appkodi | `y` | Snapshots with `ExHost::renderPng()` | Snapshots with Cairo |
| extkbldr | `y` | EXGL logo and icons | Cairo logo and icons |

On Linux, name the targets in `extk-1.2/` to apply one setting to several apps.

```sh
make CONF_CAIRO=n CONF_X11=y appdemo2 apptetris appcai appkodi extkbldr
make CONF_CAIRO=y CONF_X11=y appdemo2 apptetris appcai appkodi extkbldr
```

These five targets use the same executable names for both settings.
Successive builds keep only the last configuration.
Use separate `OUTDIR` values to keep both versions.
Common widgets draw with EXGL and use FreeType, HanShape, and ICU in `libexux` in both builds.
Projects generated by the builder use EXGL regardless of the editor setting.

In Visual Studio 2022 and 2026, pass `/p:CONF_CAIRO=n` or `/p:CONF_CAIRO=y` to MSBuild.
Windows projects cover all five apps other than appkodi.
In MSYS2, use the same Make setting with `win32.mk` in appdemo2, appcai, and extkbldr.

### Build options and default targets

- Omitting `CONF_X11` from the default build selects the framebuffer (`_fb0`).
- With `CONF_IMM_GIF=y` (the default), [ExImage](extk-1.2/docs/refdoc/en/api/ExImage.md#load)
  reads the first frame of a GIF87a or GIF89a file as a still image.
  EXGL and Cairo share the built-in decoder, which does not play animations or write GIF files.
  To omit the runtime decoder, use `CONF_IMM_GIF=n` with GNU Make or `/p:CONF_IMM_GIF=n`
  with MSBuild.
- With `CONF_IMM_TIFF=y` (the default), the decoder reads the first page of a Classic TIFF
  file (`.tif` or `.tiff`).
  EXGL and Cairo share the built-in TIFF decoder, which requires no extra libraries.
  To omit the runtime decoder, use `CONF_IMM_TIFF=n` with GNU Make or `/p:CONF_IMM_TIFF=n`
  with MSBuild.
  The host tool `exgl_bake` can pack TIFF images regardless of this setting.
- Use `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5` to cross compile.
- In an MSYS2 shell on Windows, `make CONF_SDK=MSYS64` selects 64-bit MinGW-w64 GCC
  and builds `libec2` and `out/dbg/appcore_win32_x64_a.exe`.
  In the same `extk-1.2/` directory, `make -C libex2 CONF_SDK=MSYS64` builds
  `out/dbg/libec2_win32_x64.a` and `out/dbg/libex2_win32_x64.a`.
  MSYS64 builds only static libraries.
- On Linux and Visual Studio, appdemo defaults to EXGL.
  On Linux, run `make appdemo CONF_CAIRO=n` for EXGL or `make appdemo CONF_CAIRO=y` for Cairo
  from `extk-1.2/`.
  Run `make -C appdemo both` to build both configurations in sequence.
  With Visual Studio, pass `/p:CONF_CAIRO=y` to MSBuild to select Cairo.
- The default Linux build includes libex2, libexux, and appdemo with built-in EXGL.
  [Extended widgets](extk-1.2/libex2/exux/README.en.md) use EXGL and ICU for grapheme boundaries.
  With no explicit target, `make CONF_CAIRO=y` enables Cairo in appdemo and builds appdemo2.
  Adding `CONF_X11=y` also builds apptetris.
  Visual Studio uses the same `libexux` and `libex2` projects for all apps.
- On Linux, `CPPFLAGS=-DIOMUX_PPOLL` selects PPOLL for both apps and libraries.
  Only console builds use `EX_CORE_ONLY`.
  GNU Make recompiles objects when compiler settings change.
  Removing a source file alone updates the library without recompiling the remaining sources.
  When copying the Linux static archives for `libex2` and `libexux`, include the settings files
  with `.abi` appended to the archive names.
  The [generated Makefile](extk-1.2/extkbldr/README.en.md) checks the settings of both libraries.
  Run `bash mkcore/test-build.sh` from `extk-1.2/` on Linux to test flag changes and file removal.
- RTTI and exceptions are enabled by default.
  Use matching `CONF_RTTI` settings for the app and core.
  `CONF_EXCEPTIONS=n` disables exception handling in the libraries and appdemo.
  appdemo2 and extkbldr keep exception handling enabled in their code because they catch exceptions.
  The Linux build host needs a C++17 compiler, pkg-config, FreeType, and libpng.
  The default EXGL app loads `.fonts` and `.images` next to the executable at startup.
  With `CONF_IMM_PACK=n`, deploy the original BMP and PNG files separately.
  See [EXGL build and tests](extk-1.2/appdemo/EXGL.en.md) for portable C++ and ARM NEON
  options, font pack deployment, and benchmarks.

The memory layouts of callbacks, widgets, watches, and streams have changed.
Rebuild apps and libraries with matching headers even if the shared library names are unchanged.

On Windows, open the solution for your version of Visual Studio.

| Visual Studio | Solution |
| --- | --- |
| 2022 | [`extk-1.2/build-vs2022/extk-1.2-vs2022.sln`](extk-1.2/build-vs2022/extk-1.2-vs2022.sln) |
| 2026 | [`extk-1.2/build-vs2026/extk-1.2-vs2026.sln`](extk-1.2/build-vs2026/extk-1.2-vs2026.sln) |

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
| Esc | Close the dialog or test results. Quit the app if neither is open. |
| `Right Panel` | Show or hide the right panel |
| `Run appcore` | Run 12 self-tests in the external appcore executable and display each result and the totals |
| `Connect 4` / `Disconnect` | Open or close four TCP connections to one local `appcore` server |
| `Setup` → `TCP` | Choose the target rate per channel and the payload size |
| `Setup` → [Stress Test](extk-1.2/docs/refdoc/en/app/appdemo.md#stress-test) | Set the request window, target FPS, and number of translucent layers |
| `Draw Trace` | Show or hide outlines of the regions being redrawn |
| Terminal input or `echo halt > /tmp/appdemo.fifo` | Runtime commands (`halt`, `enum`, `dp <n>`) |

On Linux, pressing F5 in VS Code to debug `appdemo` also builds `appcore`.
For a Linux terminal build, also run `make appcore` in `extk-1.2/`.
On Windows, build `appcore` in the same Visual Studio configuration as `appdemo`.

Click `Right Panel` at the bottom of the screen.
The panel opens on the right with `Run appcore` as the first button and
[`Connect 4`](extk-1.2/docs/refdoc/en/app/appdemo.md#connect-4) as the second.
If the `appcore` executable is elsewhere, set
[`APPDEMO_APPCORE`](extk-1.2/docs/refdoc/en/app/appdemo.md#connecting-to-appcore) to its path.

Each button starts `appcore` without arguments and sends
[standard input commands](extk-1.2/docs/refdoc/en/app/appcore.md#controls) over a private pipe.
`Run appcore` sends `selftest`.
`Connect 4` sends `tcp listen 0` and `set`.
Once the server confirms the settings, the four channels connect to the same server port.
Each channel matches replies by session and sequence number.
All four channels verify outstanding replies before changing settings.
After a reconnect, the client rejects late replies from the previous session.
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
The [MSBuild settings](extk-1.2/mkcore/msvc/appcai-media.props) select the FFmpeg package for the
build configuration in `external/` next to the repository.
Relative to `extk-1.2/`, Debug uses `../../external/ffmpeg-110526/bin/ffmpeg-d/`
and Release uses `../../external/ffmpeg-110526/bin/ffmpeg/`.
Use `/p:AppcaiMediaDir=C:\sdk\ffmpeg` to select a package or `/p:AppcaiMedia=false` to
disable playback.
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
In a console, change to `extk-1.2/build-vs2022/appdemo2/` or `extk-1.2/build-vs2026/appdemo2/`
for the solution you built.
Run `.\x64\Debug\appdemo2.exe` or `.\x64\Release\appdemo2.exe` for your build configuration
to see logs and command responses.
[Windows console examples](extk-1.2/appdemo2/README.en.md#view-logs-in-the-windows-console)

On Linux, run the X11 build of appdemo2 from the repository root with these commands.

```sh
cd extk-1.2/appdemo2
../out/dbg/appdemo2_x11_x64_a.bin
```

Run the following commands from `extk-1.2/` to install appdemo2, its two fonts, and its About image
in `pkg/bin_x11_x64/` and start the app from that directory.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

To install the X11 apps and libraries, run `make install CONF_X11=y CONF_CAIRO=y` from `extk-1.2/`.
Run `make sdk-core` separately if you need the source SDK.
The Cairo build of appdemo installs four fonts in `pkg/bin_x11_x64/res/font/` and two images
in `pkg/bin_x11_x64/res/img/`.
appdemo2 also uses two of these fonts and the About image.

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
articles.
The English and Korean indexes track board and blog publication separately.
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

| ExTk code | License |
| --- | --- |
| `libex2` (including `libec2` and EXGL), `libexux`, `extkbldr`, `appcommon`, and shared build rules | [MPL-2.0](LICENSE) |
| `appcore`, `appdemo`, `appdemo2`, `apptetris`, `appcai`, `appkodi`, and documentation examples | [MIT](LICENSE-MIT) |
| ExTk templates in C++ files and makefiles generated by `extkbldr` | [MIT](LICENSE-MIT) |

The template license does not cover user code, input data, or linked libraries.
Third-party code, fonts, images, and other resources retain their original terms.
The [NOTICE](NOTICE) file retains the third-party notices for the previous ExRegion implementation.
