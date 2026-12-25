# apptetris 02 · Keyboard and button input paths

[apptetris](apptetris.md) · [App index](README.md) · [한국어](../../ko/app/apptetris-02.md)

## Overview

Give the `Pause` button focus and press `Space`. The piece drops immediately. Press `Enter` with focus on the same button and the game pauses. Follow the input order to see how the app and the button avoid acting on the same key.

**Key points**

- `EtHost::dispatchKey()` calls the application's `onKey` first and stops when `handleKey()` returns true.
- `Tab` and `Enter` return false and fall through to the default `ExFocusScope` handling, where the focused button receives them.
- Mouse clicks and the keyboard call the same `togglePause()` and `restart()` functions through `EtEvent::Click`.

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

[EtHost::dispatchKey()](../../../../libextk/ethost.cpp) checks the window and calls the application's `onKey` first. The lambda that [GameView::create()](../../../../apptetris/src/gameview.cpp) links to the `onKey` gate is bound to the screen's lifetime, so it never runs after the screen is destroyed. It calls `quit()` on `Esc` and passes other keys to `handleKey()`.

```text
EtHost::dispatchKey
  ├─ onKey → GameView::handleKey
  │    ├─ Space → descend(true)
  │    └─ P / R → togglePause() / restart()
  └─ dispatchKeyTo → ExFocusScope
       ├─ Tab → move(+1 or -1)
       └─ Enter → activate() → Ex_CbActivate
```

A true result from `handleKey()` means the app consumed the key. During a pause, `descend(true)` returns immediately, yet dispatch of `Space` still ends here. An arrow key blocked by a wall behaves the same way. `Tab` and `Enter` return false and reach the default path. [ExFocusScope](../../../../libex2/exfocus.cpp) first delivers the key to the focused widget and its ancestors. The host requests focus movement or activation if the key remains unhandled.

## Find the common path for clicks and keys

[EtXmlButton::onInput()](../../../../libextk/etwidget.cpp) separates `Press` and `Release` and emits `EtEvent::Click` on `Ex_CbActivate`. In `GameView::build()` the buttons with IDs `pause` and `restart` connect to `togglePause()` and `restart()`, respectively. Clicking `Resume` runs the same function as keyboard activation. At `GAME OVER` the pause button becomes disabled. Use `R` or `Restart` to play again.

## Check which inputs are ignored

The game rejects `Ctrl+P` and `Alt+R` as commands. In the distribution's Windows build, if `WM_CHAR` leaves `ch` empty, the game reads `text` only when it contains a single byte. Both `P` and `p` work. The multi-character string `pause` is ignored.

The [view test](../../../../apptetris/tests/view_test.cpp) checks the result of `dispatchKey()` alongside the model state. Its `click()` helper renders first, then sends button-down and button-up messages to the center of the button's `calcRect()`. This checks that clicking still reaches the intended button after a resize.

## Wrapping up

The return value divides keys between the application and the buttons, so no key is handled twice. Because clicks and keys call the same functions, game behavior lives in one place.

The next article covers piece coordinates, collision, and rotation. Thank you for reading.

[Previous · 01](apptetris-01.md) · [App contents](apptetris.md) · [Next · 03](apptetris-03.md)
