# apptetris 03 · Piece coordinates, collisions, and rotation

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-03.md)

## Overview

Rotate the horizontal bar upright and move it to the left wall. Rotate it again. The four cells now lie flat inside the board, and the model moves the origin two columns to the right. Calculate the cell coordinates to see how the visible piece relates to its origin.

**Key points**

- `TetrisGame` stores locked cells and the moving piece separately, and `shapeAt()` applies rotation and the origin to compute the four cells.
- `rotate()` tries horizontal kicks of 0, −1, +1, −2, and +2 in order, so pieces can rotate near walls.
- `collides()` checks the board boundaries and occupied cells. If every rotation candidate collides, the piece keeps its position and orientation.

## Rotate against the left wall

Open Bash on a Linux x86-64 X11 desktop and change to `extk-1.2/`. Run the executable built in [chapter 01](apptetris-01.md) with the command below.

```sh
./out/dbg/apptetris_x11_x64_a.bin --seed 7
```

Check that the first piece is a cyan I. Press `↑` once, then `←` five times to put it in the leftmost column. One more `←` has no effect. Press `↑` to lay the piece across columns 0 through 3. Gravity can advance the piece during this sequence. The y coordinates below come from [testWallsAndRotation()](../../../../apptetris/tests/tetris_test.cpp), which runs these operations without a timer.

## Separate board and piece coordinates

[TetrisGame](../../../../apptetris/src/tetris.h) stores locked cells separately from the moving piece. Reading `board()` shows only cells that have locked.

| Data | Coordinates and values |
| --- | --- |
| `Board cells` | A 20-row, 10-column array of `uint8_t`. In `cells[y][x]`, zero means empty and 1 through 7 identify locked pieces. |
| `Shape` | Four integer `Cell{x, y}` pairs. `Shapes` lists the initial I, O, T, S, Z, J, and L shapes in that order. |
| `currentX`, `currentY` | The origin used to place the 4 × 4 shape on the board. A new piece starts at `(3, -1)`. |
| `activeCells()`, `nextCells()` | The current piece uses transformed board coordinates. The next piece uses unrotated local 4 × 4 coordinates. |

[shapeAt()](../../../../apptetris/src/tetris.cpp) copies the original shape, applies `(x, y) → (3 − y, x)` to each cell once per rotation, then adds the origin. As y increases downward, this rotates the piece clockwise.

## Account for the two-column adjustment

```text
Rotations   Origin       Four board coordinates
0           ( 3,-1)      (3,0)  (4,0)  (5,0)  (6,0)
1           ( 3,-1)      (5,-1) (5,0)  (5,1)  (5,2)
1           (-2,-1)      (0,-1) (0,0)  (0,1)  (0,2)
2           ( 0,-1)      (3,1)  (2,1)  (1,1)  (0,1)
```

Every cell in the vertical I has local x = 2. With the origin at −2, all four cells occupy column 0. A second rotation in place would put the left edge at −2. `rotate()` computes `(currentRotation + 1) % 4` and tries horizontal offsets 0, −1, +1, −2, +2 in order. Only the final +2 fits here. The function never tries vertical offsets.

## Identify rejected candidates

`collides()` rejects a shape if any x falls outside 0 through 9 or any y reaches 20. It reads the board only for y ≥ 0, allowing cells to extend above the visible top. If all candidates fail, position and orientation stay unchanged. The O piece rejects rotation immediately.

`move(dx)` rejects zero and displacements at least as large as the board width in either direction. It then tests the destination shape. [GameView::handleKey()](../../../../apptetris/src/gameview.cpp) requests one column per arrow press. Only a successful move or rotation marks the old and new pieces and landing outlines for repainting.

## Wrapping up

When the upright I piece has an origin at x = −2, all four cells lie in column 0. Comparing the cell coordinates before and after rotation shows why the origin must move two columns to the right.

The next article covers landing, locking, line clears, and scoring. Thank you for reading.

[Previous · 02](apptetris-02.md) · [App contents](apptetris.md) · [Next · 04](apptetris-04.md)
