# apptetris

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [Implementation walkthrough](#implementation-walkthrough) · [한국어](../../ko/app/apptetris.md)

On X11 or Windows, move the falling pieces to fill rows. To inspect the first frame, save it as a PNG without opening a window.

## Implementation walkthrough

| Chapter | Key functions |
| --- | --- |
| [01 · Reproduce the opening screen with a seed](apptetris-01.md) | `restart()` · `spawnPiece()` |
| [02 · Keyboard and button input paths](apptetris-02.md) | `dispatchKey()` · `handleKey()` |
| [03 · Piece coordinates, collisions, and rotation](apptetris-03.md) | `rotate()` · `collides()` |
| [04 · Landing, locking, line clears, and scoring](apptetris-04.md) | `hardDrop()` · `lockPiece()` |
| [05 · Gravity timer and screen lifetime](apptetris-05.md) | `gravityMs()` · `GameView::tick()` |
| [06 · Resizing and partial redraws](apptetris-06.md) | `damageShape()` · `checkRedraw()` |

## Synopsis

```text
./out/dbg/apptetris_x11_x64_a.bin [--seed N] [--snapshot FILE.png]
./out/dbg/apptetris_fb0_x64_a.bin [--seed N] --snapshot FILE.png
./out/dbg/apptetris_x11_x64_a.bin --help
.\build-vs2026\apptetris\x64\Debug\apptetris.exe [--seed N] [--snapshot FILE.png]
.\build-vs2022\apptetris\x64\Debug\apptetris.exe [--seed N] [--snapshot FILE.png]
```

## Options

| Option | Action |
| --- | --- |
| `--seed N` | Initialize the random number generator with a decimal integer from 0 to 4294967295. Use the same seed to reproduce the piece sequence in the same build. If you omit this option, the application chooses a random seed at startup. |
| `--snapshot FILE.png` | Save the initial screen as a 720 × 720 PNG and exit without opening a game window. The output directory must already exist. The app overwrites any file with the same name. |
| `-h`, `--help` | Print usage information and exit. |

In the Visual Studio distribution builds, `wmain()` converts UTF-16 arguments to UTF-8. A conversion failure exits with status `1` before option parsing. Quote paths containing spaces, for example `--snapshot "첫 화면.png"`. See [PNG output requirements](../api/ExHost.md#renderpng).

## Description

Play starts immediately in the `libexux Tetris` window. Its initial size is 720 × 720 pixels. Resizing keeps the cells square and preserves the score and pause state. The board on the left has 10 columns and 20 rows. A translucent outline below the active piece shows where it would land if dropped from its current position. The panel on the right shows the score (`SCORE`), cleared lines (`LINES`), level (`LEVEL`), and next piece (`NEXT`).

![Seed 7 showing a horizontal cyan I piece, its landing outline on the bottom row, and a yellow square under NEXT](img/apptetris-seed7.png)

The screenshot shows a Linux build started with `--seed 7`. Press `Space` to lock the cyan bar into the outline on the bottom row. The yellow square shown under `NEXT` then enters the board. Different C++ standard libraries can produce different piece sequences for the same seed.

When a piece locks in place, the game clears all complete rows. Clearing one, two, three, or four lines at once earns 100, 300, 500, or 800 points, respectively, multiplied by the current level. The level increases every 10 lines. The automatic drop interval starts at 500 milliseconds at level 1 and decreases by 35 milliseconds per level to a minimum of 90 milliseconds. The bar below the score panel tracks lines cleared toward the next level. The drop timer stops when you pause or the game ends. After you resume or a new piece appears, the first automatic drop occurs one full interval later.

The game displays `GAME OVER` if a new piece cannot fit or a piece locks with part of it above the board. The window remains open. Press `R` to restart or `Esc` to exit.

## Controls

Give the game window keyboard focus before using these controls.

| Key or button | Action |
| --- | --- |
| `←`, `→` | Move the piece one cell left or right. |
| `↑` | Rotate the piece 90 degrees clockwise. Square pieces do not rotate. |
| `↓` | Move the piece down one cell. If it cannot move farther down, lock it in place. |
| `Space` | Drop the piece immediately to the outline and lock it in place. Each cell dropped earns 2 points. |
| `P` | Pause or resume play. In the `PAUSED` state, the game ignores movement, rotation, and drop commands. |
| `R` | Clear the board, reset the score and line count, and restart at level 1. The game restarts without asking for confirmation, even during play. |
| Left mouse button | Select **Pause**, **Resume**, or **Restart**. The pause button is disabled when the game ends. |
| `Tab`, `Shift+Tab`, `Enter` | Move between enabled buttons and activate the selected one. `Space` drops the piece even when a button has focus. |
| `Esc` | Exit the game. You can also close the window with the window manager. |

The distribution’s Windows build also handles single-character input from `WM_CHAR`. `P` and `R` accept either case. Holding `Ctrl` or `Alt` suppresses movement, rotation, drop, pause, and restart shortcuts.

## Environment

The game draws with EXGL by default (`CONF_CAIRO=n`). With `CONF_CAIRO=y`, Cairo draws the board background and grid, so this build also requires the Cairo development files. EXGL draws the blocks, scoreboard, and text in both builds. Linux builds require a C++17 compiler and development files for FreeType, ICU, zlib, libpng, and libjpeg. X11 builds also require the X11 development files. See `LIBS` and `ALIBS` in the [application Makefile](../../../../apptetris/Makefile) for the link dependencies. The [default Windows build](#build-and-run-on-windows) uses the ICU library included in Windows 10 version 1903 and later.

| Variable | Description |
| --- | --- |
| `DISPLAY` | Selects the X server for [`ExApp::initX11()`](../../../../libex2/extk/exapp.cpp). If unset, the application tries `:0.0`. The default screen must have a color depth of 24 or 32 bits and a `TrueColor` default visual. |
| `EX_FONT` | Set a font file path. With an empty or unset value, a standard build looks for [NanumSquare](../../../../appdemo/res/font/NanumSquareEB.ttf) first. If the requested or bundled font is unavailable, [ExRes](../../../../libex2/exux/excore.cpp) tries other candidates. |
| `CONF_X11` | On Linux, set to `y` for windowed and headless output, or `n` to generate PNG images without opening a window. Both configurations support the model and UI tests. |

## Files

| Path | Purpose |
| --- | --- |
| [`apptetris/README.md`](../../../../apptetris/README.en.md) | Describes the build and basic controls. |
| [`apptetris/src/main.cpp`](../../../../apptetris/src/main.cpp) | Parses command-line arguments. On X11 and Windows, [`ExHost::runGui()`](../api/ExHost.md#rungui) opens the window on the GUI thread. With `--snapshot`, the main thread writes the PNG. |
| [VS2022 project](../../../../build-vs2022/apptetris/apptetris.vcxproj) · [VS2026 project](../../../../build-vs2026/apptetris/apptetris.vcxproj) | Build `apptetris.exe` for x64. |
| [`apptetris/src/gameview.cpp`](../../../../apptetris/src/gameview.cpp) | Lays out the score, progress bar, and buttons as child widgets of [ExScreen](../../../../libex2/exux/exbasic.h). Calls [ExTimer::initBound()](../api/ExTimer.md#initbound) to bind the timer to the screen's lifetime and [damage()](../api/ExWidget.md#damage) to mark areas for repainting. |
| [`apptetris/src/tetris.h`](../../../../apptetris/src/tetris.h) · [`tetris.cpp`](../../../../apptetris/src/tetris.cpp) | Implement game state, piece movement, collision detection, line clearing, and scoring. |
| [`apptetris/tests/tetris_test.cpp`](../../../../apptetris/tests/tetris_test.cpp) | Tests the initial state, movement, rotation, hard drops, pausing, and restarting. |
| [`apptetris/tests/view_test.cpp`](../../../../apptetris/tests/view_test.cpp) | Tests keyboard and mouse input, window resizing, repaint regions, pixel equality with a full redraw, and callbacks after screen destruction. |
| `out/dbg/libexux_x11_x64.a`, `out/dbg/libex2_x11_x64.a` | The x86-64 X11 build links these static libraries in the order shown. |

## Exit status

| Value | Meaning |
| --- | --- |
| `0` | The application displayed help, saved the PNG, or exited normally. |
| `1` | The application received an invalid option or seed, failed to initialize the event loop, display, or font, or could not save the PNG. |

## Examples

Start each example in `extk-1.2/`.

### Build and run on Windows

Open the [Visual Studio 2022](../../../../build-vs2022/extk-1.2-vs2022.sln) or [Visual Studio 2026](../../../../build-vs2026/extk-1.2-vs2026.sln) solution and set `apptetris` as the startup project. Select `Debug | x64` or `Release | x64` and press `F5` to open the game window. The debugger uses `extk-1.2/` as its working directory.

In Developer PowerShell for Visual Studio 2026, build the application and save the initial screen.

```powershell
msbuild .\build-vs2026\extk-1.2-vs2026.sln /t:apptetris /p:Configuration=Debug /p:Platform=x64 /m
.\build-vs2026\apptetris\x64\Debug\apptetris.exe --seed 7 --snapshot .\build-vs2026\apptetris\x64\Debug\initial.png
```

The application saves `initial.png` beside the executable. In Visual Studio 2022, build `build-vs2022\extk-1.2-vs2022.sln` and use the executable under `build-vs2022`. For a release build, replace `Debug` with `Release` in both commands.

Set `ExtkUseExternalIcu=true` in the [shared settings](../../../../mkcore/msvc/extk-text.props) to link external ICU. Pass `/p:CONF_CAIRO=y` to MSBuild to use Cairo for the board with either ICU setting. PNG output uses EXGL.

### Run on X11

```sh
make -j4 CONF_X11=y apptetris
./out/dbg/apptetris_x11_x64_a.bin --seed 7
```

Press `P` and check that `PAUSED` appears. Resize the window, then select **Resume**. Press `Space` to lock the piece and `Esc` to exit.
The build tracks header dependencies in generated `.d` files. Run `make CONF_X11=y RELEASE_BUILD=y apptetris` to create `out/rel/apptetris_x11_x64_a.bin`.

### Save the initial screen without an X server

```sh
make -j4 CONF_X11=n apptetris
./out/dbg/apptetris_fb0_x64_a.bin --seed 7 --snapshot out/apptetris.png
```

This configuration does not write to `/dev/fb0`. The X11 executable accepts the same options to generate a PNG.

### Reproduce the initial screen with a fixed seed

With `DISPLAY` unset, save two snapshots with the same X11 executable and compare them. This also checks that the app can capture the screen without connecting to an X server.

```sh
bin=./out/dbg/apptetris_x11_x64_a.bin
work=$(mktemp -d)
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/first.png"
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/repeat.png"
cmp "$work/first.png" "$work/repeat.png" && printf 'OK\n'
```

The example prints `OK` when the two 720 × 720 PNG files match. Use the same build and fonts for a byte comparison. To compare visually with the [example screen](#description), check the first piece, the landing outline, and `NEXT`.

### Test the model and the UI

```sh
make -C apptetris test
make -C apptetris CONF_X11=y test-ui
make -C apptetris CONF_X11=n test-ui
```

The `test` target builds only the game model and requires no GUI libraries. The `test-ui` target runs in a [headless `ExWindow`](../../../../libex2/exux/README.en.md#saving-a-png-without-a-display).

## Classification

C++17 game example for Linux and Windows. Uses `libexux` and `libex2`.

## See also

[appdemo](appdemo.md) · [appdemo2](appdemo2.md) · [extkbldr](extkbldr.md)

[ExFocusScope](../api/ExFocusScope.md) · [ExTimer::start()](../api/ExTimer.md#start) · [ExWindow::render()](../api/ExWindow.md#render)
