# apptetris 06 · Resizing and partial redraws

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-06.md)

## Overview

Press `P` to pause and widen the window. The side margins grow while the board cells stay square. Click `Resume` and move the piece. The piece and its landing outline should leave no traces at their old positions. Check both behaviors by calculating coordinates and comparing pixels.

**Key points**

- `GameView::setGeometry()` scales a 720 × 720 logical screen to the window's shorter side.
- `paint()` draws the areas that overlap the clip. If the clip spans the boundary between the board and the dashboard, the method draws both.
- Moving a piece updates the old and new positions with a margin, and `checkRedraw()` compares the pixels of a partial update with a full redraw.

## Calculate positions in an 806 × 503 window

Use the executable from the [first exercise](apptetris-01.md) on a Linux x86-64 X11 desktop. Work from `extk-1.2/`. If it is hard to set the client area to exactly 806 × 503, use the memory-canvas test in the last section.

[GameView::setGeometry()](../../../../apptetris/src/gameview.cpp) scales the logical 720 × 720 screen to the shorter window dimension. The board, dashboard, and buttons all fit inside this square.

| Item | Calculation | Result |
| --- | --- | --- |
| Side and scale | `min(806, 503)`, `503 / 720` | 503 px, about 0.699× |
| Left and top margins | Integer division of `(806 − 503) / 2` and `(503 − 503) / 2` | 151 px, 0 px |
| Board cell | 32 × scale | About 22.36 px |
| Score label origin | Scale `(422, 133)`, round, and add the margins | `(446, 93)` |

The three numeric labels and progress bar are child widgets. An `ExHBoxLayout` places the two buttons. Widget dimensions and font sizes use `lround` with a one-pixel minimum. The board uses EXGL’s `exgl_translate()` for translation and `exgl_scale()` with equal horizontal and vertical scale factors.

## Trace board and dashboard painting

After painting the background, `paint()` reads the clip bounds in logical coordinates. It calls `paintBoard()` when the left edge is below 404 and `paintDashboard()` when the right edge exceeds 404. A clip spanning the boundary triggers both.

```text
Board     → frame → interior clip and grid → locked cells → outline → piece
State     → dark overlay and instructions when paused or over
Dashboard → fixed titles and background → NEXT shape → controls
```

Each locked cell uses `board[y][x] − 1` as its color index. Drawing the outline first lets the active piece cover it where they overlap. The game omits both shapes at game over. For `NEXT`, the minimum and maximum cell coordinates center the occupied shape in the preview. `updateState()` displays at least six digits for the score and two each for lines and level. The progress bar shows `lines % 10`.

## Invalidate the old position too

| Event | Areas requested for repaint |
| --- | --- |
| One row down | Old and new piece cells. The landing position in the same columns stays fixed. |
| Successful lateral move or rotation | Old and new piece cells and both landing outlines. |
| Lock | The entire board because rows can shift, plus the `NEXT` area. Changed labels update separately. |
| Pause, resume, or restart | Pause and resume update the board and button appearance. Restart invalidates the entire screen. |

`damageShape()` skips cells with negative y. `invalidate()` rounds the left and top edges down and the right and bottom edges up to cover fractional pixels. In this window the first cell spans `[44, 76) × [40, 72)` in logical coordinates and `[181, 205) × [27, 51)` in window coordinates. The [renderer](../../../../libex2/extk/exrender.cpp) intersects the update with the visible region before drawing.

## Compare with a full redraw

Run these commands in Bash on Linux x86-64. The [view test](../../../../apptetris/tests/view_test.cpp) runs both configurations without a display.

```sh
make -C apptetris CONF_X11=y test-ui
make -C apptetris CONF_X11=n test-ui
```

`checkRedraw()` saves the pixels after a partial update, then calls `view.damage()` and renders the whole screen for comparison. If you see `partial and full redraw differ`, check the area the piece occupied before the last move and how the scaled coordinates were rounded. `partial drop damage` indicates that a one-row step produced an empty update or a bounding height of at least 360 pixels.

## Wrapping up

Scaling both axes equally keeps the board cells square as the window changes size. Compare the pixels after a partial update with those after a full redraw. If the update area was too small, traces of the previous piece may remain.

This concludes the apptetris code walkthrough. The [extkbldr walkthrough](extkbldr-01.md) explores the screen editor example. Thank you for reading to the end.

[Previous · 05](apptetris-05.md) · [App contents](apptetris.md) · [App index](README.md)
