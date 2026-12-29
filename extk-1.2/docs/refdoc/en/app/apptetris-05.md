# apptetris 05 · Gravity timer and screen lifetime

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-05.md)

## Overview

Press `↓` just before an automatic drop and the piece can move down two rows in quick succession. When you resume after a pause, a full interval elapses before the next drop. Compare when the game reschedules the timer in each case.

**Key points**

- The game reschedules a one-shot `ExTimer` after each automatic drop.
- The drop interval is `max(90, 500 − (level − 1) × 35)` ms. When the level changes, the game uses the new interval to schedule the next piece’s first drop.
- `initBound()` ties the timer to the view lifetime, so closing the view cleans up the timer and later input is ignored.

## Observe the drop interval

Use the debug build from the [first exercise](apptetris-01.md) on a Linux x86-64 X11 desktop. Run the command in Bash from `extk-1.2/`.

```sh
./out/dbg/apptetris_x11_x64_a.bin --seed 7
```

1. Watch the piece descend two or three rows. The nominal interval at level 1 is 500 ms.
2. Tap `↓` just before an automatic step. The manual move leaves the next automatic step due at the original time.
3. Press `P` and wait at least two seconds. The piece under `PAUSED` and the score stay fixed. Press `P` again. A new interval starts without replaying missed steps.
4. Press `Space` to lock the piece. The next piece gets a full interval from its appearance. Pressing `↓` when already on the floor produces the same timing.

## Repeat with a one-shot timer

[GameView](../../../../apptetris/src/gameview.h) owns an `ExTimer gravity` member. In [build()](../../../../apptetris/src/gameview.cpp), `initBound(exWatchDisp, this, &GameView::tick)` binds the timer to the screen's lifetime. Then `updateState()` calls `gravity.start(model.gravityMs())`. Omitting the second argument sets the repeat interval to zero.

```text
Expiry → TimerSet::invoke() → GameView::tick()
                               └─ descend(false)
                                    ├─ Move one row → start() if needed
                                    └─ Lock → updateState() → start() or stop()
```

[ExWatch::TimerSet::invoke()](../../../../libex2/excu/extimer.cpp) removes the timer from the deadline tree and marks it inactive before invoking the callback. Even though `tick()` returns `Ex_Continue`, the screen must explicitly schedule the next expiration.

| Event | Decision in `descend()` or `updateState()` |
| --- | --- |
| Automatic one-row step | `gravity.isActive()` returns `false`, so the game schedules the next drop. |
| One row with `↓` | Keep the existing deadline if the timer is active. |
| Lock, restart, or resume | Synchronize the display and schedule a fresh interval for the current level. |
| Pause or game over | Cancel the pending expiration with `gravity.stop()`. |

## Change speed at a level boundary

[TetrisGame::gravityMs()](../../../../apptetris/src/tetris.cpp) returns `max(90, 500 − (level − 1) × 35)`. Level 2 gives 465 ms, level 12 gives 115 ms, and level 13 onward gives 90 ms. After a clear raises the level, the first deadline for the new piece already uses the shorter interval. `ExTimer::start()` rounds the current monotonic time down to milliseconds and adds the interval. Other event-loop work can delay callback execution.

## Check input after closing the screen

Pressing `Esc` calls `ExHost::quit()` to stop the GUI loop. [ExHost::close()](../../../../libex2/exux/exhost.cpp) prevents reentry while destroying the window and its children. When the view’s lifetime ends, the bound timer stops and the connection to `GameView::onKey()` closes. After the GUI thread exits, the [main thread](../../../../apptetris/src/main.cpp) passes the result of `ExHost::runGui()` to `app.finish(rc)`.

The [view test](../../../../apptetris/tests/view_test.cpp) checks that the lifetime token expires after `close()` and that `dispatchKey(Down)` then returns `false`. Use the earlier window exercise to observe actual gravity intervals.

## Wrapping up

Moving the piece down one row with `↓` leaves the next scheduled drop unchanged. When play resumes or a new piece appears, the game reschedules the one-shot timer, so the next automatic drop comes a full interval later.

The next article covers resizing and partial redraw. Thank you for reading.

[Previous · 04](apptetris-04.md) · [App contents](apptetris.md) · [Next · 06](apptetris-06.md)
