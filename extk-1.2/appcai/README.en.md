# appcai

[한국어](README.md)

`appcai` is a multichannel video monitor built with [libex2](../libex2/extk/extk2.h) and
[libexux](../libex2/exux/exux2.h).
The monitor shows up to 25 video streams in a grid and plays audio only from the selected channel.
You can save the entire grid as a PNG without opening a window.

Each channel has a [CameraTile](src/view/wndmain.cpp) that derives from `ExXmlButton`.
The `ExEvent::Click` handler selects the channel.
When the frame or state changes, `update()` calls `damage()`.
`paint()` draws the border and channel name with EXGL.
The default build (`CONF_CAIRO=y`) composites video with Cairo.
With `CONF_CAIRO=n`, EXGL composites the video.
Both builds preserve the aspect ratio and center the frame in the tile.

[Manual (Korean)](../docs/refdoc/ko/app/appcai.md) ·
[Manual (English)](../docs/refdoc/en/app/appcai.md) ·
[Code walkthrough, part 01](../docs/refdoc/en/app/appcai-01.md)

## Build and run for the first time

Run the build commands in this guide from `extk-1.2/`.
On x86-64 Linux, set up the [build environment](../../README.en.md#build-linux), then build and run
the X11 version.

```sh
make -j8 appcai
out/dbg/appcai_x11_x64_a.bin
```

On Windows, open an MSYS2 MINGW64 shell.
Use a C++17 compiler with POSIX thread support and install the development packages from the
same environment.
The [shared build settings](../mkcore/extk-win32.mk) list the required packages.

```sh
make CONF_SDK=MSYS64 -j8 appcai
out/dbg/appcai_win32_x64_a.exe
```

On Windows, you can also build the app with `make -C appcai -f win32.mk`.
If the working directory has no `caminfo.ini`, the app displays an empty 5×5 grid.
Channel 0 is selected by default.
Click another cell or switch channels with the arrow keys, Tab, Shift+Tab, Home, or End.
Press Esc or close the window to exit.

On Linux, run `make CONF_CAIRO=n appcai` to select EXGL.
In MSYS2, run `make -C appcai -f win32.mk CONF_CAIRO=n`.
In Visual Studio, pass `/p:CONF_CAIRO=n` to MSBuild.
Video compositing and playback have independent settings.
The EXGL build may still load Cairo indirectly via external libraries such as FFmpeg.

## Media playback

### Build with GNU Make on Linux and MSYS2

To enable playback in a GNU Make build, install the development packages for FFmpeg 5.1 or later and
SDL2 2.0.16 or later.
The [Makefile](Makefile) uses `pkg-config` to find `libavformat`, `libavcodec`, `libavutil`,
`libswscale`, `libswresample`, and `sdl2`.

On Ubuntu 24.04, add the playback packages to the base build environment.

```sh
sudo apt install libavformat-dev libavcodec-dev libavutil-dev libswscale-dev \
    libswresample-dev libsdl2-dev
```

On Windows, install the graphics and playback packages in the MSYS2 MINGW64 shell.
In this configuration, `sdl2-compat` provides the SDL2 API.

```sh
pacman -S --needed mingw-w64-x86_64-{cairo,freetype,libjpeg-turbo,libpng,icu} \
    mingw-w64-x86_64-{ffmpeg,sdl2-compat}
```

| Build option | Behavior |
| --- | --- |
| `APPCAI_MEDIA=auto` | Enable playback by default if all required packages are available. |
| `APPCAI_MEDIA=y` | Stop the build if any required playback package is missing. |
| `APPCAI_MEDIA=n` | Disable playback. |

With playback enabled, FFmpeg can load HarfBuzz via librsvg and Pango even with EXGL.
Check the [deployment dependencies](../docs/TEXT-DEPLOY.en.md) for the target package.

With playback disabled, the app can still display an empty grid and save it as a PNG.
In that configuration, the app exits with an error if a visible channel has a nonempty `URL`.

### Build in Visual Studio

In the [Visual Studio 2022 solution](../build-vs2022/extk-1.2-vs2022.sln) or
[Visual Studio 2026 solution](../build-vs2026/extk-1.2-vs2026.sln), set `appcai` as the startup
project and build for x64.
Visual Studio builds the required libraries with the app.
The MSVC build uses FFmpeg to decode video and WinMM to play audio on Windows.
SDL2 is not required.

Place `external/` alongside the repository in the same parent directory.
[MSBuild](../mkcore/msvc/appcai-media.props) enables playback if either directory below exists.
The build uses only the package for the selected configuration.
The paths below are relative to `extk-1.2/`.

| Configuration | Automatically detected x64 MSVC package |
| --- | --- |
| Debug | `../../external/ffmpeg-110526/bin/ffmpeg-d/` |
| Release | `../../external/ffmpeg-110526/bin/ffmpeg/` |

Each package contains FFmpeg headers in `include/` and import libraries (`.lib`) and DLLs in `bin/`.
For example, a Debug build uses `ffmpeg-d/include/libavformat/avformat.h` and
`ffmpeg-d/bin/avformat.lib`.
Provide exactly one versioned DLL each for `avformat`, `avcodec`, `avutil`, `swscale`, and
`swresample`.
The build copies the required DLLs to the directory containing `appcai.exe`.

In the Visual Studio 2026 Developer Command Prompt, run these commands from `extk-1.2/` to build the
app and save the grid as a PNG.

```bat
msbuild build-vs2026\extk-1.2-vs2026.sln /t:appcai /p:Configuration=Debug /p:Platform=x64
build-vs2026\appcai\x64\Debug\appcai.exe --snapshot grid.png
```

In VS2022, build `build-vs2022\extk-1.2-vs2022.sln` and run
`build-vs2022\appcai\x64\Debug\appcai.exe`.
For a release build, replace `Debug` with `Release` in both the build command and the executable
path.

To select another package, specify the directory containing `include/` and `bin/` on the build
command line, for example `/p:AppcaiMediaDir=C:\sdk\ffmpeg`.
If MSBuild finds no package and you supply no path, the app supports only the empty grid and
PNG capture.
When playback is enabled, a missing package or required file for the selected configuration
stops the build.
Add `/p:AppcaiMedia=false` to explicitly turn off playback.

## Set up two channels

Save the following example as `extk-1.2/caminfo.ini` and prepare `left.mp4` and `right.mp4` in the
same directory.
Use a trusted local configuration file.
Keep real connection details out of the repository.

```ini
[VIEW]
COL=2
ROW=1
FPS=30

[CAM-0]
URL=left.mp4

[CAM-1]
URL=right.mp4
```

Enable playback and restart the app to see the two videos side by side.
If the videos contain audio, click the right cell to switch playback to channel 1.
When a video cannot be opened, its cell displays an error.
The app does not rewrite the configuration file.

## Capture the grid without a display

On x86-64 Linux, save the two video frames in a single PNG.
This command does not use `DISPLAY` and does not play audio.

```sh
make -j8 APPCAI_MEDIA=y appcai
out/dbg/appcai_x11_x64_a.bin --config caminfo.ini --snapshot out/dbg/cameras.png
```

The app waits up to five seconds for every configured cell to receive its first frame.
If any frame is missing, capture fails.
If you omit the configuration argument and no default file exists, the app saves an empty grid.
Running `make CONF_X11=n appcai` builds the capture-only executable `out/dbg/appcai_fb0_x64_a.bin`.

## Tests

On x86-64 Linux, run `make -C appcai test`.
On Windows, run `make -C appcai CONF_SDK=MSYS64 test` in the MSYS2 MINGW64 shell.
The tests cover configuration loading and grid controls.
Builds with playback enabled also run media tests.
