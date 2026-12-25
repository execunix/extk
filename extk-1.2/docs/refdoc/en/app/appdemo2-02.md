# appdemo2 02 · Pointer input and button repeats

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-02.md)

## Overview

**Two presses of equal duration can differ by one increment depending on where you release the button.** Count the timer notifications separately from the last click to explain the value on screen.

**Key points**

- With three repeats, the last repeat and the click both carry `subtype` 3 and the value goes from 40 to 44; releasing outside the button stops at 43.
- The repeat timer fires first after 250 ms and then every 100 ms. The final `Ex_CbActivate` is added only when the release happens over the same widget without cancellation.
- A name command skips press and repeat and requests only the final activation, so the value increases once.

## Compare three gestures on the same button

Prepare a debug build in `extk-1.2` using the [launch instructions](appdemo2.md#examples) in an X11 session on x86-64 Linux. Start in a fresh working directory with the default 800 × 480 window and select **Widgets**. Enter `dp cbtrk 0` in the terminal that launched the app. [`LogViewCallback()`](../../../../appdemo2/src/message.cpp) prints the widget name, `type`, and `subtype`. Follow lines containing `widget=btn_inc`.

1. Press **+** briefly and release it. `Ex_CbButPress` and `Ex_CbButRelease` are followed by `Ex_CbActivate`, taking the value from 40 to 41.
2. Hold the button until the value changes at least three times. Release inside the button and compare `subtype` on the last `Ex_CbButRepeat` and on `Ex_CbActivate`.
3. Hold it again, move into an empty area beside the button, and release within the window. The increments already applied remain, but there is no final click.

## Track the pressed and current targets

The [`WM_LBUTTONDOWN` handler](../../../../libex2/exwproc.cpp) finds a widget by coordinates and processes pointer leave and enter events. If the enter callback leaves the target unchanged, the handler records it with `setPressed()` and sets `Ex_ButPressed`. It starts the repeat timer only if the same target remains after the press listener returns.

| Window state | Question during processing |
| --- | --- |
| `getPressed()` | Is the widget that received the original press still the target? |
| `getEntered()` | Is the pointer over that widget now? [`onRepeatBut()`](../../../../libex2/exwindow.cpp) increments the repeat count only when the targets match. |
| `repeatMsg` | What input can a repeat callback use once the original handler has returned? It uses a copy of the press message saved by the window. |

The [default timer](../../../../libex2/exapp.cpp) fires after 250 ms and repeats at 100 ms intervals. Other GUI work can delay a callback. Read the actual count from `subtype` in the trace.

## Determine whether the last click counts

The release handler stops the timer and sends `Ex_CbButRelease` to the pressed widget. It invokes `Ex_CbActivate` if the listener kept the original target, another hit test at the release point finds the same widget, and `Ex_PtrCancelled` is clear.

[`WgtPageWidgets::onActivate()`](../../../../appdemo2/src/view/wgtpages.cpp) handles repeats and final clicks for both increment and decrement. After three repeats, both the last repeat and the final click have `subtype` 3. Starting at 40, this gives `40 + 3 + 1 = 44`. Releasing outside gives 43. `addCounter()` clamps the value to 0–100 and disables Reset at zero. Callbacks can continue arriving at the upper limit even when the displayed value stays at 100.

## Compare activation by name

Enable the temporary filter with `widget PageWidgets/input_filter` and send `click 350 210`. The page’s `onInputFilter()` records the press coordinates and returns `Ex_Break`, preventing repetition. Send `widget PageWidgets/btn_inc` next. The [widget command handler](../../../../appdemo2/src/widgetcommand.cpp) requests final activation directly and the value increases once. Compare these paths before reaching 100. Use `key esc` to remove the filter and `dp cbtrk 9` to restore the trace level if you started with default settings.

## Wrapping up

Counting repeats by `subtype` instead of elapsed time explains the result regardless of GUI load. Moving off the button before releasing suppresses the final click, which cancels the final action of an accidental press.

The next article covers the list view and modal focus. Thank you for reading.

[Previous · 01](appdemo2-01.md) · [App contents](appdemo2.md) · [Next · 03](appdemo2-03.md)
