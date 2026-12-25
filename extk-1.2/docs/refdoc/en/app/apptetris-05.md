# apptetris 05 · Gravity timer and screen lifetime

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-05.md)

## Overview

Pressing `↓` just before a gravity step can move the piece two rows in quick succession. Resuming after a pause gives you a full interval before the next automatic step. Trace when the game replaces the timer deadline.

**Key points**

- Gravity uses a one-shot `ExTimer` rescheduled each time instead of a repeating timer.
- The interval is `max(90, 500 − (level − 1) × 35)` ms, and a level change takes effect from the next piece's first schedule.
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

[ExWatch::TimerSet::invoke()](../../../../libex2/extimer.cpp) removes the timer from its set and clears the active flag before invoking the callback. Even though `tick()` returns `Ex_Continue`, the screen must explicitly schedule the next expiration.

| Event | Decision in `descend()` or `updateState()` |
| --- | --- |
| Automatic one-row step | `gravity.isActive()` is false, so schedule one more step. |
| One row with `↓` | Keep the existing deadline if the timer is active. |
| Lock, restart, or resume | Synchronize the display and schedule a fresh interval for the current level. |
| Pause or game over | Cancel the pending expiration with `gravity.stop()`. |

## Change speed at a level boundary

[TetrisGame::gravityMs()](../../../../apptetris/src/tetris.cpp) returns `max(90, 500 − (level − 1) × 35)`. Level 2 gives 465 ms, level 12 gives 115 ms, and level 13 onward gives 90 ms. After a clear raises the level, the first deadline for the new piece already uses the shorter interval. `ExTimer::start()` rounds the current monotonic time down to milliseconds and adds the interval. Other event-loop work can delay callback execution.

## Check input after closing the screen

`Esc` requests loop termination through `EtHost::quit()`. [EtHost::close()](../../../../libextk/ethost.cpp) guards against reentry while closing and destroys the window and its children. Expiring the screen's lifetime also cancels the bound timer. The key callback separately checks its captured `life.expired()` token before accessing the screen.

The [view test](../../../../apptetris/tests/view_test.cpp) verifies that `close()` expires the lifetime token and that dispatching `Down` then returns false. This tests input rejection after shutdown. Use the window exercise above to observe actual gravity intervals.

## Wrapping up

Rescheduling a one-shot timer explicitly gives precise control over when a new period starts, such as after a pause or when a new piece appears. Binding the timer to the view lifetime also prevents callbacks from touching the view after shutdown.

The next article covers resizing and partial redraw. Thank you for reading.

[Previous · 04](apptetris-04.md) · [App contents](apptetris.md) · [Next · 06](apptetris-06.md)
