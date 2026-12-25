# appdemo 03 · Button input and focus navigation

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-03.md)

## Overview

Compare a quick click with a sustained press on the same button. The number in each movement log is the repeat count for the current press. Each movement covers ten pixels.

**Key points**

- Press, repeat, release, and keyboard activation all reach `onActBtns()` registered for `Ex_CbActivate`, and `ExCbInfo::type` tells them apart.
- The first repeat comes after 250 ms and later ones every 100 ms. The final activation is delivered only when the release happens over the same widget without a cancel flag.
- Arrow-key and `Tab` focus movement uses `focusmap` and the last focused button recorded for each panel.

## Check the step size and repeat count

On Linux with X11, follow the [launch instructions](appdemo-01.md) from `extk-1.2/` and show the right panel with `btns0-1`. The bottom buttons are numbered from zero on the left.

| Action | Expected result |
| --- | --- |
| Click `btns0-2` briefly. | The log shows `repeat left 0` and the panel moves ten pixels left. |
| Press the same button and keep the pointer over it. | The log advances through `repeat left 1`, `repeat left 2`, and so on. Each entry moves the panel ten pixels. |
| Release just after 3 appears and before the next repeat. | This press has moved the panel 30 pixels. Release adds no extra step. |
| Click `btns0-3` briefly. | The log shows `repeat right 0` and the panel moves ten pixels in the opposite direction. |

## Trace four input stages through one listener

[WndMain::initBtn()](../../../../appdemo/src/view/wndmain.cpp) sets `Ex_Selectable`, `Ex_AutoHighlight`, and `Ex_FocusRender` and registers `onActBtns()` under `Ex_CbActivate`. The lookup key stays the same while the `ExCbInfo::type` received by the callback changes at each stage.

```text
WM_LBUTTONDOWN → Ex_CbButPress → giveFocus()
                 └─ ExWindow::onRepeatBut() → Ex_CbButRepeat × N
WM_LBUTTONUP   → Ex_CbButRelease
                 └─ Ex_CbActivate (subtype = N)
```

[DefWndProc()](../../../../libex2/exwproc.cpp) records the pressed widget in `wgtPressed` and sets `Ex_ButPressed`. If the target survives the press callback unchanged, it copies the message into `repeatMsg` and starts a timer. The [defaults](../../../../libex2/exapp.cpp) are 250 ms before the first repeat and 100 ms between subsequent repeats.

[ExWindow::onRepeatBut()](../../../../libex2/exwindow.cpp) increments the counter when the pressed widget matches `wgtEntered` under the pointer. It invokes the callback with a copy of the message. Release stops the timer and clears the pressed state. A final activation requires release over the original widget with no cancellation flag. The movement buttons call `setPos()` on each repeat or on a final activation with `subtype` zero.

## Reproduce the movement from the keyboard

Immediately after revealing the panel with `btns0-1`, press Right once and then `Space`. Focus moves to `btns0-2` and the panel moves one step left. On `WM_KEYDOWN`, `onFilter()` sends `Ex_CbActivate` with `subtype = 0` directly to the focused widget.

`moveFocus()` locates the current button’s row and the direction’s column in `focusmap`. `Home` and `Backspace` jump to the first left button. Pressing Up there wraps to the last button. When `Tab` or `Shift+Tab` switches panels, `onFocused()` restores the last focused button in the destination panel. If it has no record, it selects the first button.

## Diagnose a missed activation

Move the pointer off the button and release before the first repeat. The release callback runs, but the panel stays in place. If the X11 window loses focus or becomes hidden during a press, a release message marked `Ex_PtrCancelled` cancels the gesture. Movements from earlier repeats remain in effect.

## Wrapping up

A single listener tells the stages apart, so button behavior lives in one place instead of in separate handlers for each input method. Knowing the repeat and cancel rules also helps when a button on a touch screen reacts unexpectedly.

The next article covers pop-up menus and modal dialogs. Thank you for reading.

[Previous · 02](appdemo-02.md) · [App contents](appdemo.md) · [Next · 04](appdemo-04.md)
