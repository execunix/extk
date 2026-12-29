# appdemo2 02 · Pointer input and button repeats

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-02.md)

## Overview

**Two equally long presses of the + button can produce different counts.** Where you release the button can change the result by one. Count the timer notifications separately from the final click to see when the counter changes.

**Key points**

- Starting at 40, three repeats raise the counter to 43. Releasing inside the button raises it to 44. Releasing outside leaves it at 43. Both the last repeat and the click have `subtype` 3.
- The repeat timer first fires after 250 ms and then every 100 ms. The widget receives a final `Ex_CbActivate` only if you release the pointer over the same widget without canceling the press.
- A name command skips press and repeat and requests only the final activation, so the value increases once.

## Compare three gestures on the same button

Prepare a debug build in `extk-1.2/` using the [launch instructions](appdemo2.md#examples) in an X11 session on x86-64 Linux. Start in a fresh working directory with the default 800 × 480 window and select **Widgets**. Enter `dp cbtrk 0` in the terminal that launched the app. [`LogViewCallback()`](../../../../appdemo2/src/message.cpp) prints the widget name, `type`, and `subtype`. Follow lines containing `widget=btn_inc`.

1. Press **+** briefly and release it. `Ex_CbButPress` and `Ex_CbButRelease` are followed by `Ex_CbActivate`, taking the value from 40 to 41.
2. Hold the button until the value changes at least three times. Release inside the button and compare `subtype` on the last `Ex_CbButRepeat` and on `Ex_CbActivate`.
3. Hold it again, move into an empty area beside the button, and release within the window. The increments already applied remain, but there is no final click.

## Track the pressed and current targets

The [`WM_LBUTTONDOWN` handler](../../../../libex2/extk/exwproc.cpp) finds a widget by coordinates and processes pointer leave and enter events. If the enter callback leaves the target unchanged, the handler records it with `setPressed()` and sets `Ex_ButPressed`. It starts the repeat timer only if the same target remains after the press listener returns.

| Window state | Question during processing |
| --- | --- |
| `getPressed()` | Is the widget that received the original press still the target? |
| `getEntered()` | Is the pointer over that widget now? [`onRepeatBut()`](../../../../libex2/extk/exwindow.cpp) increments the repeat count only when the targets match. |
| `repeatMsg` | What input does the repeat callback receive after the press handler returns? The window passes the copy of the press message it saved. |

The [default timer](../../../../libex2/extk/exapp.cpp) fires after 250 ms and repeats at 100 ms intervals. Other work on the GUI thread can delay a callback, so elapsed time alone may give an inaccurate count. Read the actual repeat count from `subtype` in the trace.

## Determine whether the last click counts

The release handler stops the timer and sends `Ex_CbButRelease` to the pressed widget. It invokes `Ex_CbActivate` if the listener kept the original target, another hit test at the release point finds the same widget, and `Ex_PtrCancelled` is clear.

[`WgtPageWidgets::onActivate()`](../../../../appdemo2/src/view/wgtpages.cpp) handles both repeats and final clicks when increasing or decreasing the counter. Start at 40, hold the increment button for three repeats, and release it over the button. Both the last repeat and the final click have `subtype` 3, so the final value is `40 + 3 + 1 = 44`. Releasing outside the button gives 43. `addCounter()` clamps the value to 0–100 and disables Reset at zero. Callbacks can continue arriving at the upper limit even when the displayed value stays at 100.

## Compare activation by name

Compare the two input methods before the counter reaches 100. Enable the temporary filter with `widget PageWidgets/input_filter` and send `click 350 210`. The page’s `onInputFilter()` records the press coordinates and returns `Ex_Break`, preventing repetition. Send `widget PageWidgets/btn_inc` next. The [widget command handler](../../../../appdemo2/src/widgetcommand.cpp) requests final activation directly and the value increases once. Use `key esc` to remove the filter. If you started with the default settings, restore the trace level with `dp cbtrk 9`.

## Wrapping up

Check `subtype` in the log for the repeat count. Releasing outside the button cancels only the final click. The increments from earlier repeats remain in effect.

The next article covers the list view and modal focus. Thank you for reading.

[Previous · 01](appdemo2-01.md) · [App contents](appdemo2.md) · [Next · 03](appdemo2-03.md)
