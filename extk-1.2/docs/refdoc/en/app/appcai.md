# appcai

[App index](README.md) · [API index](../api/README.md) · [Channels](#files) · [Examples](#examples) · [한국어](../../ko/app/appcai.md)

`appcai` displays videos in a grid. When you select another tile, the audio switches to that channel while all the videos keep playing. You can save the entire grid as a single PNG without opening a window.

## Implementation walkthrough

| Chapter | Key functions |
| --- | --- |
| [01 · Grid layout and audio channel selection](appcai-01.md) | `CameraView::setGeometry()` · `CameraView::select()` · `Monitor::select()` |

## Synopsis

```text
appcai [--config FILE] [--snapshot FILE.png]
appcai --help
```

## Description

The initial 1280×720 view selects channel 0. The default grid has five columns and five rows. Channel numbers start at the top left and increase across each row. Tiles without an input show `No source`. If a video fails to open or play, its tile shows `Unavailable`.

The diagram shows channel 1 selected in a 2×2 grid. The other videos keep playing.

![A 2×2 grid with audio from CAM-1 only](img/appcai.svg)

[View original](img/appcai.svg)

## Options

| Option | Behavior |
| --- | --- |
| `--config FILE` | Read the specified configuration file. A missing or unreadable file causes an error. Without this option, the app looks for `caminfo.ini` in the current directory and uses the defaults if the file is missing. |
| `--snapshot FILE.png` | Disable audio, save the entire grid as a PNG without opening a window, and exit. |
| `--help`, `-h` | Print usage information and exit. |

Before saving a snapshot, the app waits up to five seconds for every configured input to deliver its first frame. If any of those frames is missing, the snapshot fails. With no inputs, the app saves an empty grid.

## Controls

| Input | Action |
| --- | --- |
| Mouse click | Select the clicked tile. |
| Tab, Shift+Tab | Select the next or previous channel. |
| ←, → | Select the previous or next channel, wrapping at either end. |
| ↑, ↓ | Move one row in the same column, wrapping between the first and last rows. |
| Home, End | Select the first or last channel. |
| Esc, the `Close` button, or closing the window | Exit the app. |

## Environment

On Linux, the default `CONF_X11=y` build opens a window on the X server that `DISPLAY` specifies. The `--snapshot` option works without an X server. The `CONF_X11=n` build supports snapshots only. On Windows, use the [shared MSYS2 MINGW64 settings](../../../../mkcore/extk-win32.mk) or the `appcai` project in the Visual Studio solution.

The x64 projects for [Visual Studio 2022](../../../../build-vs2022/appcai/appcai.vcxproj) and [2026](../../../../build-vs2026/appcai/appcai.vcxproj) look for FFmpeg in `external/` next to the repository. Relative to `extk-1.2/`, Debug uses `../../external/ffmpeg-d/` and Release uses `../../external/ffmpeg/`. If `ffmpeg/` is missing, Release uses `ffmpeg-r/`. MSVC builds use WinMM for audio and do not require SDL2.

Place headers in the package's `include/` directory and import libraries and DLLs in `bin/`. The build copies the required DLLs next to the executable. To select another package, pass `/p:AppcaiMediaDir=C:\sdk\ffmpeg` to MSBuild. An incomplete package stops the build. The build disables playback if no external packages are present or if you specify `/p:AppcaiMedia=false`.

Set `EX_FONT` to the font file path for both the window and snapshots. If unset, [ExRes::ensureDefaultFont()](../../../../libex2/exux/excore.cpp) looks for `appdemo/res/font/NanumGothic.ttf` and then checks system fonts.

Playback in GNU Make builds on Linux and MSYS2 requires FFmpeg 5.1 or later and SDL2 2.0.16 or later. The [Makefile](../../../../appcai/Makefile) uses `pkg-config` to find `libavformat`, `libavcodec`, `libavutil`, `libswscale`, `libswresample`, and `sdl2`.

| GNU Make build option | Behavior |
| --- | --- |
| `APPCAI_MEDIA=auto` | The default. Enable playback if all required development packages are available. |
| `APPCAI_MEDIA=y` | Stop the build if a required package is missing. |
| `APPCAI_MEDIA=n` | Disable playback. |

A build with playback disabled can display or capture an empty grid and run tests. A nonempty `URL` for any visible channel causes the app to exit with an error.

## Files

Save `caminfo.ini` in UTF-8. Section names and keys are case-insensitive. Use a trusted local configuration file. The app leaves the file unchanged and omits input addresses from error messages.

| Section | Key | Range and default |
| --- | --- | --- |
| `[VIEW]` | `COL`, `ROW` | Number of columns and rows. Each ranges from 1 to 5 and defaults to 5. |
| `[VIEW]` | `FPS` | Display refreshes per second, from 1 to 60. Defaults to 50. |
| `[CAM-0]` to `[CAM-24]` | `URL` | Path to a video file or stream address. Defaults to an empty string. |

The following settings display `left.mp4` and `right.mp4` in the first row and leave the second row empty. Relative paths start in the directory where you launch the app.

```ini
[VIEW]
COL=2
ROW=2
FPS=30

[CAM-0]
URL=left.mp4

[CAM-1]
URL=right.mp4
```

## Exit status

The app returns 0 on success. Invalid options or settings, initialization failures, and snapshot failures result in a nonzero exit status.

## Examples

On x86-64 Linux, save the settings above as `caminfo.ini` in `extk-1.2/` and place both videos there. Run these commands in that directory to build with playback enabled and launch the app on X11.

```sh
make -j8 APPCAI_MEDIA=y appcai
out/dbg/appcai_x11_x64_a.bin --config caminfo.ini
```

From the same directory, capture the grid without a display and run the tests.

```sh
out/dbg/appcai_x11_x64_a.bin --config caminfo.ini --snapshot out/dbg/cameras.png
make -C appcai test
```

On Windows, run the following commands from `extk-1.2/` in an MSYS2 MINGW64 shell. You can also use `make -C appcai -f win32.mk` for the first command.

```sh
make CONF_SDK=MSYS64 -j8 appcai
out/dbg/appcai_win32_x64_a.exe --config caminfo.ini
make -C appcai CONF_SDK=MSYS64 test
```

On Windows, build the x64 Debug configuration from `extk-1.2/` in the Visual Studio 2026 Developer Command Prompt. Use the configuration and two videos above to save the grid as a PNG.

```bat
msbuild build-vs2026\extk-1.2-vs2026.sln /t:appcai /p:Configuration=Debug /p:Platform=x64
build-vs2026\appcai\x64\Debug\appcai.exe --config caminfo.ini --snapshot grid.png
```

## See also

[Build and run appcai](../../../../appcai/README.en.md) · [Configuration reader](../../../../appcai/src/env.cpp) · [ExHost](../api/ExHost.md) · [ExCanvas](../api/ExCanvas.md)
