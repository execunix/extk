# apptetris 02 · Keyboard and button input paths

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-02.md)

## Overview

With focus on the `Pause` button, press `Space`. The piece drops immediately. Leave focus there and press `Enter` to pause the game. Follow the input handling order to see how the app and the button avoid responding to the same key press.

**Key points**

- `ExHost::dispatchKey()` calls the application's `onKey` first and stops when `handleKey()` returns true.
- `handleKey()` returns false for `Tab` and `Enter`. The host uses `ExFocusScope` to move focus or activate the focused button.
- A mouse click or `Enter` triggers `ExEvent::Click`. Pressing `P` calls `togglePause()` directly, and pressing `R` calls `restart()` directly.

## Compare two keys without moving focus

Use the debug build from the [first exercise](apptetris-01.md) on a Linux x86-64 X11 desktop. Run this command in Bash from `extk-1.2/` with `DISPLAY` set.

```sh
./out/dbg/apptetris_x11_x64_a.bin --seed 7
```

Try this sequence before clicking a button. Open a fresh window if the first piece has already locked.

| Action | Expected result |
| --- | --- |
| `Tab`, `Enter` | Focus moves to the first button. `PAUSED` appears on the board and the button changes to `Resume`. |
| `Space`, `←`, `↑` | The game stays paused. Position, orientation, and score remain unchanged. |
| `Enter`, `Space` | The same button resumes play. The current piece locks and the piece from `NEXT` appears. |
| `Tab`, `Enter` | The `Restart` button clears the board and resets the score. |
| `Shift+Tab` | Focus moves backward to the pause button. |

## Trace key dispatch

[ExHost::dispatchKey()](../../../../libex2/exux/exhost.cpp) checks the window and invokes the `onKey` gate. [GameView::create()](../../../../apptetris/src/gameview.cpp) connects `GameView::onKey()` to this gate. The handler calls `quit()` for `Esc`. For other keys, it stores the result of `handleKey()` in `offer->consumed`.

```text
ExHost::dispatchKey
  ├─ onKey → GameView::handleKey
  │    ├─ Space → descend(true)
  │    └─ P / R → togglePause() / restart()
  └─ dispatchKeyTo → ExFocusScope
       ├─ Tab → move(+1 or -1)
       └─ Enter → activate() → Ex_CbActivate
```

When `handleKey()` returns true, the app has consumed the key. During a pause, `descend(true)` returns immediately, yet dispatch of `Space` still ends here. An arrow key blocked by a wall behaves the same way. For `Tab` and `Enter`, `handleKey()` returns false and the host continues with its default handling. [ExFocusScope](../../../../libex2/extk/exfocus.cpp) first delivers the key to the focused widget and its ancestors. If none of those widgets handles the key, the host requests a focus change or activation.

## Find the common path for clicks and keys

[ExXmlButton::onInput()](../../../../libex2/exux/exbasic.cpp) separates `Press` and `Release` and emits `ExEvent::Click` on `Ex_CbActivate`. In `GameView::build()` the buttons with IDs `pause` and `restart` connect to `togglePause()` and `restart()`, respectively. Clicking `Resume` runs the same function as keyboard activation. At `GAME OVER` the pause button becomes disabled. Use `R` or `Restart` to play again.

## Check which inputs are ignored

The game rejects `Ctrl+P` and `Alt+R` as commands. In the distribution's Windows build, if `WM_CHAR` leaves `ch` empty, the game reads `text` only when it contains a single byte. Both `P` and `p` work. The multi-character string `pause` is ignored.

The [view test](../../../../apptetris/tests/view_test.cpp) checks the result of `dispatchKey()` alongside the model state. Its `click()` helper renders first, then sends button-down and button-up messages to the center of the button's `calcRect()`. This checks that clicking still reaches the intended button after a resize.

## Wrapping up

The game handles `Space` first even when the `Pause` button has focus. Press `Enter` to activate the button. The return value of `handleKey()` tells you which keys reach the host’s button handling.

The next article covers piece coordinates, collision, and rotation. Thank you for reading.

[Previous · 01](apptetris-01.md) · [App contents](apptetris.md) · [Next · 03](apptetris-03.md)
