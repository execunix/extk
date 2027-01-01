# apptetris

[한국어](README.md)

[Application manual](../docs/refdoc/en/app/apptetris.md) ·
[API index](../docs/refdoc/en/api/README.md)

apptetris uses `libexux` to create the window and widgets and to handle keyboard input.
With partial updates, `libex2` redraws only the regions that changed.
[TetrisGame](src/tetris.h) implements the game rules.
[GameView](src/gameview.cpp) draws the current piece and the landing position the model predicts.
In [interactive mode](src/main.cpp), the GUI thread started by
[ExHost::runGui()](../docs/refdoc/en/api/ExHost.md#rungui) handles keyboard input and the gravity
timer.
With `--snapshot`, the main thread draws the opening screen and saves it as a PNG.

`GameView::build()` creates an `ExLabel` for the score and two `ExXmlButton` widgets for pause and
restart.
Both `ExEvent::Click` callbacks receive the sending widget as an `ExBasic&`.
Input handlers and timers change the state and request an update.
`GameView::paint()` draws with EXGL by default (`CONF_CAIRO=n`).
With `CONF_CAIRO=y`, Cairo draws the board background and grid.
EXGL draws the blocks, scoreboard, and text in both builds.

## Build and run

Use ← and → to move the piece and ↑ to rotate it.
Press ↓ to move down one row or Space to drop it.
Press P to pause the game and P again to resume.
Press R to start a new game or Esc to exit.
Click a button in the lower right corner, or move focus to it with Tab and press Enter.

### Windows

Open the [Visual Studio 2022](../build-vs2022/extk-1.2-vs2022.sln) or
[Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) solution and set `apptetris` as the
startup project.
Select `Debug | x64` or `Release | x64` and press `F5` to open the game window.
The debugger uses `extk-1.2/` as its working directory.

The debug executable for Visual Studio 2026 is `build-vs2026/apptetris/x64/Debug/apptetris.exe`.
For Visual Studio 2022, replace `build-vs2026` with `build-vs2022` in the path.
For a release build, replace `Debug` with `Release`.

On Windows 10 version 1903 and later, the game uses the built-in ICU library by default.
Pass `/p:CONF_CAIRO=y` to MSBuild to use Cairo for the board.
See [Build and run on Windows](../docs/refdoc/en/app/apptetris.md#build-and-run-on-windows) for
instructions on saving a PNG without opening a window.

### Linux

From `extk-1.2/`, run `make CONF_CAIRO=y CONF_X11=y apptetris` for the Cairo build.
Both configurations use the same executable name.

On x86-64 Linux, run the following commands from `extk-1.2/`.

```sh
make -j4 CONF_X11=y apptetris
./out/dbg/apptetris_x11_x64_a.bin
```

Build an X11 release with `make -C apptetris CONF_X11=y release` or
`make CONF_X11=y RELEASE_BUILD=y apptetris`.
Both commands produce
`out/rel/apptetris_x11_x64_a.bin`.
Debug and release builds use the same filename.
If you set `OUTDIR`, choose a separate directory for
each configuration.

## Test without opening a window

On x86-64 Linux, run the following commands from `extk-1.2/`.

```sh
make -C apptetris test
make -C apptetris CONF_X11=y all test-ui
./out/dbg/apptetris_x11_x64_a.bin --seed 7 --snapshot out/apptetris.png
```

The `test` target builds only the game model.
The `all` target builds the executable that saves the snapshot.
The `test-ui` target uses a headless `ExWindow` to check input, resizing, partial redraws, and
object lifetimes.
With `CONF_X11=n`, the app still supports
[PNG capture and testing](../docs/refdoc/en/app/apptetris.md#examples).
