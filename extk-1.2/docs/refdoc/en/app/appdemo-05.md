# appdemo 05 · Timers and screen updates

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-05.md)

## Overview

Click `btns1-5` at the bottom left to display colored outlines. They show where widgets redraw. To determine which pixels reach the display in one transfer, also inspect the region collected during rendering.

**Key points**

- The `btns1-5` outlines show the repainted areas, and the `painted` region shows what is actually transferred.
- The text animation changes opacity and scale by timer counter range and pauses from 41 to 60 because it skips `damage()`.
- The main window's viewer composites the 360 × 240 back-buffer widget (`ExWindow`) at 75% opacity.

## Compare three moving elements

On Linux with X11, follow the [launch instructions](appdemo-01.md) from `extk-1.2/` and turn on the outlines.

1. Hold the pointer still and watch the center text and translucent viewer. The button in the viewer continues moving while the text pauses.
2. Drag the viewer to the right. The background at the old position becomes visible again and the animation continues at the new position.
3. Click `btns1-0` at the upper left to move the left panel. Press `Home` to focus the same button and `Space` to stop the panel without chasing the moving button.

The [timers and widgets in WndMain](../../../../appdemo/src/view/wndmain.h) maintain separate state. The table shows timer settings from [start() and onActBtns()](../../../../appdemo/src/view/wndmain.cpp). The actual display update rate depends on system load.

| Timer | First delay / repeat interval | State changed by the callback |
| --- | --- | --- |
| `timerToy` | 1 ms / 50 ms | Glyph positions, spacing, and opacity |
| `backBufUpdater` | 1 ms / 25 ms | Button position and background offset on a separate canvas |
| `timer` | 100 ms / 25 ms | Left panel position, two pixels horizontally and one vertically per step |

## Locate the pause in the text animation

`onTimerToy()` increments `timerToy.u32[0]`. During counts 1–40, opacity increases from 0.2 to 1 as the vertical displacement of the glyphs decreases. At counts 41–60, the function returns before `toy.damage()`. Even if an overlapping widget causes a redraw, the text animation state stays unchanged throughout this interval.

For counts 61–100, let `n = count - 60`. Opacity is `1 - n/40` and the horizontal scale is `1 + n/20`. `onDrawToy()` multiplies the x coordinates of the Cairo glyphs by this scale, spreading the characters apart. After 100, the counter resets to zero and `toy.userdata.u32[0]` advances to alternate between two strings.

## Follow the back buffer into the viewer

```text
onBackBufUpdater() → wgtBackBtn.setArea()
  → wndBackBuf.damage() → wndBackBuf.flush()
  → onFlushBackBuf() → wndBackBuf.render()
  → wgtBackViewer.damage() → onDrawBackBuf()
```

`wndBackBuf` uses a separate 360 × 240 `ExWindow` and `ExCanvas`. The update callback moves the button and renders the back buffer. The viewer in the main window composites the result at 75% opacity with `cr_paint_with_alpha(cr, .75)`. During a drag, `onBackViewMove()` captures the pointer and moves the viewer by the difference between the previous and current pointer coordinates.

## Compare the outlines with the transfer area

`onDrawTrap()` iterates over `damage->boxes` and subtracts the canvas origin to draw each outline. [ExRender::render()](../../../../libex2/exrender.cpp) recalculates visibility when needed and copies the final region into `painted` before drawing consumes `canvas->update`.

[LcdOut::onFlush()](../../../../appdemo/src/lcdout.cpp) skips copying when `painted` is empty. With no rotation and `painted.extent` inside the image, a single `XPutImage()` transfers the bounding rectangle of all boxes. If two boxes are far apart, the transfer includes the intervening pixels. Rotation or an out-of-bounds rectangle causes a full-image transfer. Click `btns1-5` again to remove the tracing function and request `damage()` on the window to clear the outlines.

## Wrapping up

Separating what is drawn from what is transferred shows exactly where update costs come from. Drawing into a back buffer and compositing it keeps a complex scene independent of main-screen updates.

The next article covers console commands and shutdown. Thank you for reading.

[Previous · 04](appdemo-04.md) · [App contents](appdemo.md) · [Next · 06](appdemo-06.md)
