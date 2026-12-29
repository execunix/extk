# apptetris 04 · Landing, locking, line clears, and scoring

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-04.md)

## Overview

Place five yellow squares side by side to clear the bottom two rows at once. `LINES` changes to 02, while `SCORE` can vary with how quickly you place the pieces. Calculate the drop points and line bonus separately to see why.

**Key points**

- The landing outline and the hard drop share the distance calculation in `dropDistance()`.
- `lockPiece()` scans from the bottom row and checks the same row again after clearing it.
- A hard drop scores 2 points per row, and line clears add 100, 300, 500, or 800 points multiplied by the level before the clear.

## Complete two rows with five squares

On a Linux x86-64 X11 desktop, use the build from [chapter 01](apptetris-01.md) and run the command in Bash from `extk-1.2/`. To reproduce these steps, seed 4023 must yield five O pieces, as in [testDoubleLine()](../../../../apptetris/tests/tetris_test.cpp). The piece sequence can vary with the standard library.

```sh
./out/dbg/apptetris_x11_x64_a.bin --seed 4023
```

Each square starts in columns 4 and 5. For **each new piece**, make the moves below and press `Space` once. Columns start at zero.

| Piece | Move | Target columns | Bottom two rows after locking |
| --- | --- | --- | --- |
| 1 | `←` four times | 0–1 | Two filled cells per row. |
| 2 | `←` twice | 2–3 | Four filled cells per row. |
| 3 | Stay in place | 4–5 | Six filled cells per row. |
| 4 | `→` twice | 6–7 | Eight filled cells per row. |
| 5 | `→` four times | 8–9 | Both rows clear and the next piece appears. |

## Trace the outline through locking

[dropDistance()](../../../../apptetris/src/tetris.cpp) copies the four active cells and moves them down together one row at a time. It counts successful moves up to the first collision. `landingCells()` uses this calculation for the outline and `hardDrop()` uses it to move the piece.

`stepDown()` advances one row if it can. Once the piece can move no farther down, the next downward request calls `lockPiece()`. Both paths return true. During play, `hardDrop()` locks immediately even when the remaining distance is zero. A return value of zero can also indicate an ignored request. Check `paused()` and `gameOver()` to distinguish these cases.

## Explain the repeated row check

After storing all four cells, `lockPiece()` scans upward from row 19. If all ten cells are occupied, it copies each higher row down one place and clears row 0. The row that just moved down may also be full, so the scan checks the same row again. It moves up only after finding a gap.

```text
Row 19 full → shift row 18 into row 19 → recheck row 19
Row 19 full → shift row 18 into row 19 → recheck row 19
Gap in row 19 → check row 18
```

## Check the score and end conditions

Only a hard drop earns two points per remaining row. Clearing 1, 2, 3, or 4 rows in one lock adds 100, 300, 500, or 800 points multiplied by the **level before the clear**. The game then adds the cleared rows and computes `level = total lines / 10 + 1` with integer division. Clearing two rows from nine lines earns 300 points and advances the game to level 2.

Without gravity, the model test drops each square 19 rows and verifies `5 × 19 × 2 + 300 = 490` points. Each row already descended during live play reduces that total by two. Run `make -C apptetris test` from `extk-1.2/` on Linux to reproduce the calculation without a window.

The game can end at the top in two ways. If any of the four cells has negative y at lock time, the game ends before writing any cells. After a valid lock, a blocked spawn position also ends the game. `testTopOut()` creates the first case with seed 2 and checks that the board and score survive unchanged. The [view](../../../../apptetris/src/gameview.cpp) displays `GAME OVER`. Press `R` to restart.

## Wrapping up

The landing outline predicts where the piece will lock because the outline and a hard drop use the same distance calculation. The two-line test shows why the game checks the same row again after each clear.

The next article covers the gravity timer and view lifetime. Thank you for reading.

[Previous · 03](apptetris-03.md) · [App contents](apptetris.md) · [Next · 05](apptetris-05.md)
