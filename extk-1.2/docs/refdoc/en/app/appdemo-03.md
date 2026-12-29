# appdemo 03 · Button input and focus navigation

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-03.md)

## Overview

Compare how far the panel moves when you click a button briefly and when you hold it down. Each step moves the panel ten pixels. The number in each log entry counts repeats since you pressed the button.

**Key points**

- Press, repeat, release, and keyboard activation all reach `onActBtns()` registered for `Ex_CbActivate`, and `ExCbInfo::type` tells them apart.
- The first repeat occurs 250 ms after the press. Further repeats occur every 100 ms. The widget receives a final activation only if you release over the same widget and the cancel flag is clear.
- Arrow-key and `Tab` focus movement uses `focusmap` and the last focused button recorded for each panel.

## Check the step size and repeat count

On Linux with X11, follow the [launch instructions](appdemo-01.md) from `extk-1.2/` and show the right panel with `Right Panel`. In the source, `btns0[0]` is the leftmost button on the bottom row.

| Action | Expected result |
| --- | --- |
| Click `Move Left` briefly. | The log shows `repeat left 0` and the panel moves ten pixels left. |
| Hold the button down and keep the pointer over it. | The log shows `repeat left 1`, then `repeat left 2`. Each repeat moves the panel ten pixels left. |
| Release just after 3 appears and before the next repeat. | This press has moved the panel 30 pixels. Release adds no extra step. |
| Click `Move Right` briefly. | The log shows `repeat right 0` and the panel moves ten pixels in the opposite direction. |

## Trace four input stages through one listener

[WndMain::initBtn()](../../../../appdemo/src/view/wndmain.cpp) sets `Ex_Selectable`, `Ex_AutoHighlight`, and `Ex_FocusRender` and registers `onActBtns()` under `Ex_CbActivate`. The lookup key stays the same while the `ExCbInfo::type` received by the callback changes at each stage.

```text
WM_LBUTTONDOWN → Ex_CbButPress → giveFocus()
                 └─ ExWindow::onRepeatBut() → Ex_CbButRepeat × N
WM_LBUTTONUP   → Ex_CbButRelease
                 └─ Ex_CbActivate (subtype = N)
```

[DefWndProc()](../../../../libex2/extk/exwproc.cpp) records the pressed widget in `wgtPressed` and sets `Ex_ButPressed`. If the target survives the press callback unchanged, it copies the message into `repeatMsg` and starts a timer. The [defaults](../../../../libex2/extk/exapp.cpp) are 250 ms before the first repeat and 100 ms between subsequent repeats.

[ExWindow::onRepeatBut()](../../../../libex2/extk/exwindow.cpp) increments the counter when the pressed widget matches `wgtEntered` under the pointer. It invokes the callback with a copy of the message. Release stops the timer and clears the pressed state. A final activation requires release over the original widget with no cancellation flag. The movement buttons call `setPos()` on each repeat or on a final activation with `subtype` zero.

## Reproduce the movement from the keyboard

Immediately after revealing the panel with `Right Panel`, press Right once and then `Space`. Focus moves to `Move Left` and the panel moves one step left. On `WM_KEYDOWN`, `onFilter()` sends `Ex_CbActivate` with `subtype = 0` directly to the focused widget.

`moveFocus()` locates the current button’s row and the direction’s column in `focusmap`. `Home` and `Backspace` jump to the first left button. Pressing Up there wraps to the last button. When `Tab` or `Shift+Tab` switches panels, `onFocused()` restores the last focused button in the destination panel. If the panel has no focus history, `onFocused()` selects the first button.

## Diagnose a missed activation

Move the pointer off the button and release before the first repeat. The release callback runs, but the panel stays in place. If the X11 window loses focus or becomes hidden during a press, a release message marked `Ex_PtrCancelled` cancels the gesture. Movements from earlier repeats remain in effect.

## Wrapping up

Hold a movement button down and the panel moves ten pixels per repeat. On the final activation, `onActBtns()` checks the repeat count in `subtype`. If the button has already repeated, releasing it adds no extra step.

The next article covers popup menus and modal dialogs. Thank you for reading.

[Previous · 02](appdemo-02.md) · [App contents](appdemo.md) · [Next · 04](appdemo-04.md)
