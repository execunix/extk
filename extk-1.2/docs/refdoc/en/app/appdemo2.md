# appdemo2

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [Implementation walkthrough](#implementation-walkthrough) · [한국어](../../ko/app/appdemo2.md)

The `appdemo2` UX example combines `libex2` with the common widgets in `libexux`. Record input as you interact with widgets and dialogs, then replay it later. You can also send a command to save the screen as a PNG.

## Implementation walkthrough

| Chapter | Key functions |
| --- | --- |
| [01 · From a command to the first frame](appdemo2-01.md) | `WatchApp::runApp()` · `WatchGui::runGui()` · `run_cmdline()` · `queueCapture()` |
| [02 · Pointer input and button repeats](appdemo2-02.md) | `onRepeatBut()` · `addCounter()` |
| [03 · List views and modal focus](appdemo2-03.md) | `askModal()` · `notifySelect()` |
| [04 · Robot animation and frame presentation](appdemo2-04.md) | `ExTimer` · `RobotWorker::request()` · `present()` |
| [05 · Editing Korean names and handling save conflicts](appdemo2-05.md) | `inputJamo()` · `editProfile()` |
| [06 · Recording and verifying input replay](appdemo2-06.md) | `scheduleReplay()` · `onReplay()` |

## Synopsis

```text
./out/dbg/appdemo2_x11_x64_a.bin [--record FILE | --replay FILE]
./out/dbg/appdemo2_x11_x64_a.bin --help
./out/dbg/appdemo2_win32_x64_a.exe [--record FILE | --replay FILE]
```

## Options

| Option | Action |
| --- | --- |
| `--help` | Print usage information and exit without opening a window. |
| `--record FILE` | Record key, character, pointer, and wheel events in a new file. Each entry includes the time elapsed since the first input. If the file already exists, the app fails to start. |
| `--replay FILE` | Replay events in their original order and at the recorded intervals. The window stays open after playback unless the recording includes a key that exits the application. |

With no options, the application starts in interactive mode. Specify either recording or playback in a single run.
For input that includes coordinates, start playback with the same window size and initial screen as the recording.
Use sample data because the recording includes typed text such as names.

## Description

Use the menu on the left to switch between the widgets, animation, and information pages. In **Demos → List demo**,
scroll the list view, select an item, and press the confirmation button. The result appears in the status bar.

![List demo with row 36 (Developer options) highlighted and the scrollbar at the bottom](img/appdemo2-list.png)

Press `F4` to open the list view and `End` to move to the last row. The `36 / 36` indicator below the list view shows that row 36 of 36 is selected. Press `Enter` to confirm the selection or `Esc` to cancel.

Under **Settings**, select a theme and display language, then press **Save** to save and apply the changes immediately.
The defaults are Night and English.

Use **Edit users** to manage up to 100 profiles. In the user editor, **Save** updates only the row you edited.
To write the changes to disk, press **Save** in the user list view as well. In that view, press **Cancel** or
`Esc` to discard changes made since you opened it. When you save a modified list, a [save conflict](appdemo2-05.md)
occurs if the list on disk differs from both the original list and your edited copy. Reopen the list view to see the latest profiles.

The [user list view](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) keeps a working copy in `draft`. [ExListView](../api/ExListView.md#setmodel) reads the names being edited from the model. When the list view closes, it detaches the model with `setModel(nullptr)` before clearing the draft. Try saving and canceling in the [modal dialog tutorial](../../../extk.api/intro/en/appdemo2-08.md).

Press `F2` to watch the robot, then pause it or change the speed. The [animation page](../../../../appdemo2/src/view/wgtpages.cpp) uses `ExTimer` to calculate the phase on the main thread from elapsed time in 50 ms ticks. A worker draws the robot into an [ExSurface](../api/ExSurface.md) using a copy of the next pose and colors. The GUI thread presents only frames that match the current phase. If no frame is ready, as at startup or after a resize, or if the GUI skips a tick, the stage draws the current pose directly.

In the name editor, select the [built-in Dubeolsik keyboard](../api/ExHangulInput.md). Type `gkrry` for 학교 or `gkRy` for 하꾜. Leave the editor in English mode to use the system Korean input method. [Text input](../api/ExTextInput.md) previews XIM and Windows IME composition and inserts committed characters into the name. Names allow up to 32 Unicode code points. Movement and deletion follow [grapheme boundaries](../api/ExTextLayout.md#exgraphemeboundaries).

## Controls

| Input | Action |
| --- | --- |
| `F1`, `F2`, `F3` | Open the widgets, animation, or information page, respectively. |
| `F4` | Open the list view dialog. Use `↑`, `↓`, `Page Up`, `Page Down`, `Home`, and `End` to move the selection. |
| `Tab`, `Shift+Tab` | Move focus to the next or previous widget. In the list view dialog, move between the confirm and cancel buttons. |
| `Enter`, `Space` | Activate the focused button. |
| `↑`, `↓`, `Home`, `End` | Scroll an overflowing popup message up or down, or jump to the beginning or end. |
| `F6` | Cycle through English, Dubeolsik, and Cheonjiin input modes in the name editor. |
| `Esc` | Cancel the open dialog or clear the temporary input filter on the widgets page. On a normal screen, exit without confirmation. |

Send one command per line to standard input or a FIFO on Linux. Windows accepts redirected standard input and a local named pipe. Interactive console input is disabled on Windows. The main thread reads the commands, and the GUI thread runs one line at a time.
When a dialog is open, only widgets in the frontmost dialog accept input.

| Command | Action |
| --- | --- |
| `page 0`, `page 1`, `page 2` | Display the pages assigned to F1, F2, and F3, respectively. |
| `list`, `user`, `settings`, `about` | Open the list, user editor, settings, or information dialog, respectively. |
| `enum` | Print the widget tree and coordinates relative to each parent. |
| `dp`, `dp LEVEL` | Show log settings or set the overall verbosity for this run. |
| `dp msg [LEVEL]`, `dp cbtrk [LEVEL]` | Trace app messages and callbacks. Omitting the level sets it to 0. |
| `dp evt [LEVEL]`, `dp fps [LEVEL]` | Trace input and output clips in debug builds. |
| `widget [activate] PATH`, `widget focus PATH` | Activate a widget or give it focus. Supply a path of 1 to 255 bytes, separating names with `/` as in `menu/menu_6`. |
| `key NAME`, `click X Y`, `drag X1 Y1 X2 Y2` | Send a keystroke, tap, or drag. Use a key name or a decimal or hexadecimal key code. `key down`, `key 40`, and `key 0x28` send the same key. Use window coordinates for taps and drags. The recorder includes these events. Save direct commands such as `page` and `widget` in a separate script. |
| `capture FILE` | Apply pending drawing operations and save the window canvas to a new PNG file. If the path contains spaces, type it unchanged after the command. |
| `quit`, `halt` | Request a normal exit. When supplying input from a file or pipe, put either command on the last line to exit automatically. |

In a debug build, `dp fps 0` makes the [output handler](../../../../appdemo2/src/lcdout.cpp) log the position and size of each `clip` rectangle. One frame can produce several lines. Windows invalidates the rectangles and paints them in `WM_PAINT`. Compare the regions in the tutorials on [partial updates](../../../extk.api/intro/en/appdemo2-06.md) and [performance checks](../../../extk.api/intro/en/appdemo2-11.md).

When you switch pages, the [left menu](../../../../appdemo2/src/view/wgtmenu.cpp) redraws only the rows whose selection changes. Expanding or collapsing **Demos** redraws the arrow and any rows that move, resize, appear, or disappear.

## Environment

The default build (`CONF_CAIRO=y`) draws with Cairo. With `CONF_CAIRO=n`, EXGL draws the screen, `ExglPresenter` copies updated regions on Linux, and `ExImage::savePngFd()` saves PNG captures. Both builds read the same two fonts and PNG image. To select EXGL, run `make CONF_CAIRO=n CONF_X11=y appdemo2` from `extk-1.2/` on Linux or `make -C appdemo2 -f win32.mk CONF_CAIRO=n` in MSYS2. In Visual Studio, pass `/p:CONF_CAIRO=n` to MSBuild.

- On Windows the initial client area is 800 × 480 pixels by default. Resizing replaces the canvas. On exposure, `WM_PAINT` restores the last frame. The list scrolls three rows per wheel detent and accumulates smaller deltas.
- The X11 build connects to the X server specified by `DISPLAY`. The default is `:0.0`. [X11 initialization](../../../../libex2/extk/exapp.cpp) requires a 24-bit or 32-bit `TrueColor` screen. The default window size is 800 × 480 pixels and the minimum is 640 × 360.
- The fb0 build requires read and write access to `/dev/fb0` with 32-bit pixels. If the application cannot read touch events from `/dev/input/event2`, use commands to control it.
- With fb0 rotation set to 90 or 270 degrees, the logical width and height swap. Captures save the canvas before rotation.

## Files

| Path | Purpose |
| --- | --- |
| `./appdemo2.ini`, `./appdemo2.ini.lock` | The first file stores settings and profiles. The application uses the second file to lock the first during saves. Both reside in the working directory. |
| `\\.\pipe\appdemo2` | The first instance to open the Windows named pipe receives UTF-8 commands. Clients can disconnect and reconnect. |
| `/tmp/appdemo2.fifo` | The instance that creates this FIFO reads commands from it and removes it on normal exit. If the path already exists, control the new instance with standard input. |
| [appdemo/res](../../../../appdemo/res/) | Supplies the NanumGothic fonts and About image. The [resource loader](../../../../appdemo2/src/res.cpp) uses the first directory it finds. |

### Resource search order

1. Start in the working directory and check `res`, `../res`, and `../../res` in order.
2. Check `appdemo/res` there and in each parent directory, up to three levels above on Linux or five on Windows.
3. If the search fails, the app calls [`ExModule::getPath()`](../api/ExModule.md#getpath) and resumes the search from the executable’s directory. Linux checks `res` and `../../appdemo/res` in that order. Windows repeats steps 1 and 2 and checks Unicode paths using the wide-character API.

See the [resource and timer tutorial](../../../extk.api/intro/en/appdemo2-07.md) for examples of how the launch directory affects font and image selection.

## Exit status

- `0` indicates a normal exit or successful display of help.
- A nonzero status indicates an invalid option, display initialization failure, recording or playback file error, or failure to save settings on normal exit.

A failed capture prints a message to standard error and the application continues running. For automated tests, check the exit status
and look for `capture: saved` or verify that the application created a new PNG file.

## Examples

Start each example in `extk-1.2/`.

### Build and run on X11

Build and run the X11 executable on x86-64 Linux. The following command examples also require an X server.

```sh
make -C appdemo2 CONF_X11=y
./out/dbg/appdemo2_x11_x64_a.bin
```

To use shared libraries, add `LINK_LIBEX2_AR=n` to the `make` command above and run `./out/dbg/appdemo2_x11_x64.bin`.
Run `make -C appdemo2 install CONF_X11=y` to install the executable and resources under `pkg/bin_x11_x64/`. Shared builds also install both shared libraries.
Use `make -C appdemo2 release CONF_X11=y` or set `RELEASE_BUILD=y` to build under `out/rel/` with the same filenames.
For i.MX8, see the [cross-compilation example](README.md#cross-compile-for-imx8).

### Capture the list view

Run the demo in a temporary directory with the default theme and language. Link `appdemo/res` there to load the fonts and images. The `key enter` command between the two `capture` commands confirms the selected row.

```sh
bin="$PWD/out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d)
ln -s "$PWD/appdemo/res" "$work/res"
(
    cd "$work" || exit 1
    "$bin" <<'COMMANDS'
list
key end
capture list.png
key enter
capture selected.png
quit
COMMANDS
)
test -s "$work/list.png" && test -s "$work/selected.png" && printf '%s\n' "$work"
```

The last command prints the output directory if both PNG files are nonempty. In `list.png`, the [list view](#description) highlights `36 Developer options`. In `selected.png`, the dialog has closed and the status bar at the lower left reads `List: 36 Developer options`.

![The Widgets page after confirmation with List: 36 Developer options in the status bar](img/appdemo2-selected.png)

### Record and replay keystrokes

Record and replay the keystrokes that open the list and confirm the last row. The recorder skips the `quit` command,
so press `Esc` to exit after checking the result.

```sh
work=$(mktemp -d)
printf 'key f4\nkey end\nkey enter\nquit\n' |
    ./out/dbg/appdemo2_x11_x64_a.bin --record "$work/demo.inputs"
./out/dbg/appdemo2_x11_x64_a.bin --replay "$work/demo.inputs"
```

### Build and run on Windows

Both Windows builds accept `--record FILE` and `--replay FILE`. See the [automation tutorial](../../../extk.api/intro/en/appdemo2-09.md) for named-pipe and standard-input examples.

#### Visual Studio 2022 and 2026

Set `appdemo2` as the startup project in the [Visual Studio 2022](../../../../build-vs2022/extk-1.2-vs2022.sln) or [Visual Studio 2026](../../../../build-vs2026/extk-1.2-vs2026.sln) solution. Select `Debug | x64` or `Release | x64` and press `F5`. The default build uses Cairo and the ICU library included in Windows 10 version 1903 and later.

`drawText()` uses [AppTextLayout](../../../../appdemo2/src/view/drawing.cpp) in the Cairo build and [ExTextLayout](../api/ExTextLayout.md#shape) in the EXGL build. Both use [HanShape](../../../../libex2/exux/exhanshape.cpp) in `libexux` for supported FreeType fonts. The Cairo build delegates layout to Cairo for other fonts. If the selected font lacks a grapheme, the app uses the default NanumGothic font when it covers the entire grapheme. See the [text layout example](../api/ExTextLayout.md#examples) to compare the original Hangul jamo boundaries with the NFC result.

Buttons reuse the glyph layout when the caption and font settings stay the same. The [list view demo](../../../../appdemo2/src/view/wgtlist.cpp) looks up row layouts by data index as the view scrolls. [Refreshing the list](../api/ExListView.md#clearrowcache) clears the saved layouts. The name field shares one layout for drawing, pointer input, and IME caret placement while the displayed text is unchanged.

Both builds call [`ExglText::align()`](../api/ExglText.md#align) to compute the baseline origin. Ordinary labels use the [line advance](../api/ExTextLayout.md#align) for alignment. The Cairo build uses ink bounds for lines with leading or trailing spaces, tabs, fixed-width cells, or multiple fonts. The user editor measures drawing positions, clicks, and the IME caret from the start of the line, including leading spaces.

The [message popup](../../../../appdemo2/src/view/wgtpopup.cpp) uses the same [paragraph layout rules](../api/ExTextLayout.md) in both builds. Its panel grows to fit the message within the window. Dragging the title redraws the existing lines at the new position.

The default `ExtkUseExternalIcu=false` configuration uses `icu.h` and `icu.lib` from the Windows SDK. To use external ICU, pass `/p:ExtkUseExternalIcu=true` to MSBuild or set the `ExtkUseExternalIcu` environment variable to `true` before starting Visual Studio. Set [EXTK_TEXT_ROOT](../../../../mkcore/msvc/extk-text.props) to the x64 ICU installation directory containing `icuuc.lib` and `icuin.lib`. If you omit the path, the build uses the solution’s `extk` directory when it finds `extk/include/unicode/unorm2.h` there. After changing the setting, rebuild the library and application with the same configuration.

#### MSYS2 MINGW64

Use GNU Make and a C++17 compiler with POSIX threads in an MSYS2 MINGW64 shell. Use the matching libraries and runtime DLLs. Close other instances of `appdemo2` before testing so the command pipe is available.

The commands below use the default configuration.
For EXGL, omit `cairo` from the `pkg-config` command and add `CONF_CAIRO=n` to the `make`
commands for both builds and tests.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C appdemo2 -f win32.mk
make -C appdemo2 -f win32.mk test
./out/dbg/appdemo2_win32_x64_a.exe
```

## Classification

GUI demo and input automation tool. Select X11 or fb0 in the Linux [Makefile](../../../../appdemo2/Makefile). On Windows, [win32.mk](../../../../appdemo2/win32.mk) statically links `libexux` and `libex2`.

## See also

[appdemo](appdemo.md) · [apptetris](apptetris.md) · [extkbldr](extkbldr.md)

[Options and commands](../../../../appdemo2/src/appdemo2.cpp) · [Input recording and playback](../../../../appdemo2/src/inputrecording.cpp) · [Screen capture](../../../../appdemo2/src/lcdout.cpp) · [Developer guide](../../../../appdemo2/README.en.md) · [Tutorials](../../../extk.api/intro/en/appdemo2-02.md)

[ExSurface](../api/ExSurface.md) · [ExFocusScope](../api/ExFocusScope.md) · [ExDialog](../api/ExDialog.md) · [ExListView](../api/ExListView.md) · [ExScreenTransform](../api/ExScreenTransform.md)
