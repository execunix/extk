# App Reference

[Reference home](../../README.en.md) · [API index](../api/README.md) · [Change log](../../libexux.en.md) · [한국어](../../ko/app/README.md)

## Applications

| Application | Environment | Features | Quick links |
| --- | --- | --- | --- |
| [appcore](appcore.md) | Linux, Windows, console | Test `libec2`, exchange frames between processes, delay replies, and close connections. | [Chapter 01](appcore-01.md) · [Tests](appcore.md#description) · [Concurrent TCP connections](appcore.md#concurrent-tcp-connections) · [Options](appcore.md#options) · [Standard input commands](appcore.md#controls) · [Reply deadlines](appcore.md#outstanding-requests-and-deadlines) · [Measurement results](appcore.md#results) · [Four-channel sequence](appcore.md#four-channel-sequence) · [Examples](appcore.md#examples) · [Connect appdemo](appdemo.md#connecting-to-appcore) |
| [appdemo](appdemo.md) | X11, fb0, Windows | Explore the `libex2` UX example with widget input, menus, popups, and the widget tree. | [Chapters](appdemo.md#implementation-walkthrough) · [Start here](appdemo-01.md) · [Thread startup](appdemo-01.md#trace-the-first-frame) · [Screen](appdemo.md#description) · [RTTI and exceptions](appdemo.md#rtti-and-exceptions) · [EXGL / Cairo](appdemo.md#exgl) · [Blending benchmark](appdemo.md#compare-exgl-blending-performance) · [Controls](appdemo.md#controls) · [Connecting to appcore](appdemo.md#connecting-to-appcore) · [Run appcore result checks](appdemo.md#run-appcore) · [Connect 4 settings and recovery](appdemo.md#connect-4) · [Stress Test](appdemo.md#stress-test) · [Four-channel architecture](appdemo.md#four-channel-architecture) · [Watch pilot](appdemo.md#watch-pilot) · [X11 input](../api/Global.md#onxeventsample) · [fb0 touch](appdemo.md#files) · [Menu and Setup input](appdemo-04.md#open-and-close-setup) · [Examples](appdemo.md#examples) |
| [appdemo2](appdemo2.md) | X11, fb0, Windows | Explore UX with `libex2` and `libexux`. Use common widgets and Korean keyboards, edit user profiles, automate input, trace messages and callbacks, and capture the screen. | [Chapters](appdemo2.md#implementation-walkthrough) · [Start here](appdemo2-01.md) · [Thread startup and shutdown](appdemo2-01.md#state-established-before-the-first-command) · [Screen](appdemo2.md#description) · [Menu and popup controls](appdemo2.md#controls) · [Options](appdemo2.md#options) · [Examples](appdemo2.md#examples) · [Windows build](appdemo2.md#build-and-run-on-windows) |
| [appcai](appcai.md) | X11, Windows, headless | Display up to 25 videos, play audio from the selected channel, and save a PNG. | [Chapter 01](appcai-01.md) · [Channels](appcai.md#files) · [Controls](appcai.md#controls) · [Examples](appcai.md#examples) |
| [apptetris](apptetris.md) | X11, Windows, headless | Play with the keyboard and buttons, set a random seed, and save a PNG image. | [Chapters](apptetris.md#implementation-walkthrough) · [Start here](apptetris-01.md) · [Screen](apptetris.md#description) · [Controls](apptetris.md#controls) · [Examples](apptetris.md#examples) · [Windows build](apptetris.md#build-and-run-on-windows) |
| [extkbldr](extkbldr.md) | X11, Windows, headless | Design XML screens, browse and search files, edit UTF-8 text, render PNG images, generate C++ code, and run projects. | [Chapters](extkbldr.md#implementation-walkthrough) · [Start here](extkbldr-01.md) · [Workspace](extkbldr.md#description) · [File editing](extkbldr.md#open-and-search-text-files) · [Menu, font size, and controls](extkbldr.md#controls) · [Options](extkbldr.md#options) · [Save conflicts and code generation](extkbldr.md#save-conflicts-and-code-generation) · [Generated files and build path conflicts](extkbldr.md#files) · [Examples](extkbldr.md#examples) · [Windows build](extkbldr.md#build-and-run-on-windows) |

### Text layout by build environment

Common widgets and the editor use [ExTextLayout](../api/ExTextLayout.md#shape) to lay out a line and EXGL to draw it. With `CONF_CAIRO=n`, `appdemo2` uses the same path. The default `y` build uses [AppTextLayout](../../../../appdemo2/src/view/drawing.cpp) for layout and Cairo for drawing. Both builds use [`ExglText::align()`](../api/ExglText.md#align) to find the baseline origin.

Both builds use ICU to find grapheme boundaries in the original text and normalize the display string to NFC. [HanShape](../../../../libex2/exux/exhanshape.cpp) in `libexux` positions glyphs for supported FreeType fonts. The table lists the build settings for `appdemo2`.

| Environment | ICU | Requirements |
| --- | --- | --- |
| Linux and i.MX8 | ICU for the target | FreeType and ICU development packages for the target, plus Cairo for `y` |
| [MSYS2 MINGW64](appdemo2.md#msys2-mingw64) | ICU for MINGW64 | Headers, libraries, and DLLs from the same environment |
| [Visual Studio 2022 and 2026](appdemo2.md#build-and-run-on-windows) | Built-in or external ICU | Windows 10 version 1903 or later and the Windows SDK for the default build. External ICU requires an x64 build. |

## Examples

From the repository root, change to `extk-1.2/`. The shell examples in each application manual start in this directory.

```sh
cd extk-1.2
```

Run all [appcore](appcore.md) self-tests without a display on x86-64 Linux.

```sh
make test-appcore
```

To build the X11 applications on x86-64 Linux, run the commands for the applications you need.

With explicit targets, `CONF_CAIRO=n` selects EXGL and `y` enables each app’s Cairo features. The default is `n` for `appdemo` and `apptetris` and `y` for `appdemo2`, `appcai`, `appkodi`, and `extkbldr`. All apps except `appdemo` use the same executable names for both settings. Use separate `OUTDIR` values to keep both builds.

`make CONF_X11=y` builds `libex2`, `libexux`, and the EXGL version of `appdemo`. Adding `CONF_CAIRO=y` includes `appdemo2` and `apptetris` and enables Cairo in all three apps. To build both versions of `appdemo`, run `make -C appdemo CONF_X11=y both`. For headless snapshots and tests in the fb0 configuration, run `make CONF_X11=n apptetris`. Build the host editor `extkbldr` separately.

```sh
make CONF_X11=y appdemo
make CONF_X11=y appdemo2
make CONF_X11=y appcai
make CONF_X11=y apptetris
make CONF_X11=y extkbldr
```

The examples use the default debug directory, `out/dbg/`. The `release` target writes to `out/rel/`.
To select a release build, you can also set `RELEASE_BUILD=y`, `BUILD_VARIANT=release`, or `VARIANT=release` in the environment or on the `make` command line.
Debug and release builds use the same filenames. Executables linked statically against `libex2` have `_a` before `.bin`. The default X11 build of `appdemo` uses EXGL and produces `appdemo_x11_x64_exgl_a.bin`.
For example, the default `appdemo2` build produces `appdemo2_x11_x64_a.bin`. Linking against shared libraries (`LINK_LIBEX2_AR=n`) produces `appdemo2_x11_x64.bin`.
`make OUTDIR=path` writes the build artifacts directly to the specified directory. Use a separate path for each configuration.
The applications use the paths supplied to `-o` and `--snapshot` as given.

Set `CONF_X11=y` at build time and use `DISPLAY` to select an X server at runtime.
Opening an X11 window requires an X server. Without a display, you can still [capture the video grid](appcai.md#examples), [test the game model and UI](apptetris.md#examples), and
[validate XML, save PNG images, and generate code](extkbldr.md#examples).
In the [ListBox selection example](extkbldr.md#description), compare the initial layout sequence when loading XML and when running the generated C++ code.
In the [camera selection example](extkbldr.md#check-the-camera-selection-and-placement-tool), compare the list view’s item names and selected row in the `render` output and the editor preview.

### Cross-compile for i.MX8

Set up the SDK in a separate shell from the host build and specify `CONF_SDK=MX8`.
This example builds `out/dbg/appdemo2_fb0_a64_a.bin` for the i.MX8 framebuffer.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n appdemo2
```

## See also

[Top-level Makefile](../../../../Makefile) · [Build settings](../../../../mkcore/config.mk) · [Public headers](../api/README.md#public-headers) · [Widget properties](../../../../extkbldr/WIDGETS.md) · [Implementation notes](../../../../libex2/exux/workmemo.en.md)
