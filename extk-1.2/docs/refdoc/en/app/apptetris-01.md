# apptetris 01 · Reproduce the opening screen with a seed

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-01.md)

## Overview

The same opening piece can earn different scores depending on when you press `Space`. Capture the screen before the first automatic drop. Compare the piece, its landing outline, and `NEXT` to distinguish the effects of the random sequence and input timing.

**Key points**

- Set the random seed with `--seed` and specify an output file to reproduce the first frame as a PNG without an X server.
- The file output path does not process timer expiry, so the first piece always appears at the same height.
- `TetrisGame` seeds `std::mt19937`, and restarting with `R` continues with the next values from the same generator.

## Compare two opening frames

Run these commands in Bash on Linux x86-64 from `extk-1.2/`. Install a C++17 compiler and the [build dependencies](../../../../apptetris/Makefile). The example builds the X11 executable and runs it without an X server.

```sh
make -j4 CONF_X11=y apptetris
bin=./out/dbg/apptetris_x11_x64_a.bin
work=$(mktemp -d)
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/first.png"
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/again.png"
cmp "$work/first.png" "$work/again.png" && printf 'OK\n'
```

With the same executable and fonts, the commands print `OK` if the two PNG files match. In the Linux example below, the horizontal bar occupies columns 3 through 6 in the top row. Its outline spans the same four columns at the bottom. Coordinates start at zero. The preview shows a yellow square.

![The 720 × 720 opening frame for seed 7 with a cyan I, its landing outline, and a yellow O in NEXT](img/apptetris-seed7.png)

## Follow the command-line options

[main.cpp](../../../../apptetris/src/main.cpp) reads arguments from left to right. For `--seed`, `std::from_chars` must consume the entire unsigned 32-bit decimal number. Zero is valid. Omitting the option selects a seed from `std::random_device`. The Visual Studio build in the distribution first converts UTF-16 arguments to UTF-8 in `wmain()`.

| Stage | Interactive run | With `--snapshot` |
| --- | --- | --- |
| `runGame()` | Runs on the GUI thread started by [`ExHost::runGui()`](../api/ExHost.md#rungui). | Runs directly on the main thread. |
| `ExHost::open()` | `Resizable` opens a canvas and a window. | `Headless` creates a memory canvas. |
| `GameView::create()` | Prepares fonts, the model, widgets, input, and the timer. | Uses the same screen setup. |
| Output | `run()` enters the event loop. | `renderPng()` draws once and `finish()` exits. |

[ExHost::renderPng()](../../../../libex2/exux/exhost.cpp) creates an `ExImage` view of the current viewport in the canvas pixel buffer and saves it as a PNG. This path registers the timer but never enters the loop that dispatches expirations. The first piece stays at its initial height.

## Explain the sequence after a restart

The [TetrisGame constructor](../../../../apptetris/src/tetris.cpp) seeds `std::mt19937` and calls `restart()`. This function clears the board and counters and draws a piece number from a uniform distribution over 0 through 6. `spawnPiece()` promotes that number to the current piece and draws the next number. Consecutive pieces can have the same shape.

Pressing `R` draws the next two piece numbers from the existing generator. Relaunch the program with the same seed to reproduce the opening. The conversion to a uniform distribution can vary between standard libraries. In the [model tests](../../../../apptetris/tests/tetris_test.cpp), `testDropAndPreview()` compares the first two model values with a distribution running in the same environment.

## Diagnose output failures

The app prints usage information and exits with status 1 for an invalid value such as `--seed 7x`, a duplicate option that expects a value, or a missing value. The same applies if the output argument starts with `-`. Choose an existing output directory. Saving overwrites a file with the same name. For font errors, check `EX_FONT` and the bundled font search in [GameView::create()](../../../../apptetris/src/gameview.cpp). A font change alone can break byte equality even if both pieces occupy identical cells.

## Wrapping up

Compare two PNG files generated with the same executable, fonts, and seed to check the first frame without an X server. Pressing `R` continues the current random sequence. To reproduce the original piece sequence, relaunch the app with the same seed.

The next article covers the keyboard and button input paths. Thank you for reading.

[App index](README.md) · [App contents](apptetris.md) · [Next · 02](apptetris-02.md)
