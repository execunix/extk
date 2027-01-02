# appdemo 05 · Timers and screen updates

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-05.md)

## Overview

Press `Draw Trace` at the bottom left to outline the redrawn widget regions in color. Compare the rectangle enclosing all those regions with the area the app sends to the display.

**Key points**

- The outlines enabled by `Draw Trace` mark the repainted areas. On X11, transferring the bounding rectangle of `painted` can also send pixels between those areas.
- Glyph positions and opacity depend on elapsed time. Even if drawing falls behind, the main thread computes the current step and sends it to the GUI thread.
- The main window's viewer composites the 360 × 240 back-buffer widget (`ExWindow`) at 75% opacity.

## Compare three moving elements

On Linux with X11, follow the [launch instructions](appdemo-01.md) from `extk-1.2/` and turn on the outlines.

1. Hold the pointer still and watch the center text and translucent viewer. The button in the viewer continues moving while the text pauses.
2. Drag the viewer to the right. The background at the old position becomes visible again and the animation continues at the new position.
3. Click the `Animate` button at the upper left to move the panel. Press `Home` to focus the same button, then `Space` to stop the panel without moving the pointer.

[WndMain](../../../../appdemo/src/view/wndmain.h) owns the animation timers and stores the latest values. It passes `gWatchApp`, an instance of [WatchApp](../../../../appdemo/src/watch.h), to each timer’s `init()` so that the main thread computes those values. The GUI thread moves and draws the widgets. The table shows the settings in [startFrames() and setPanelMotion()](../../../../appdemo/src/view/wndmain.cpp). The actual display update rate depends on system load.

| Object | First delay / repeat interval | State changed by the callback |
| --- | --- | --- |
| `toyTimer` | 1 ms / 50 ms | Glyph positions, spacing, opacity, and the displayed string |
| `backBufUpdater` | 1 ms / 25 ms | Button position and background offset on a separate canvas |
| `panelTimer` | 100 ms / 25 ms | Left panel position, two pixels horizontally and one vertically per step |

## Locate the pause in the text animation

`gWndMain->start(gWatchApp)` shows the window. Its final call, `startFrames(app)`, starts the text and back buffer timers. [WndMain::updateFrame()](../../../../appdemo/src/view/wndmain.cpp) passes elapsed time to [sampleToy()](../../../../appdemo/src/view/wndmain.h) and stores the latest `ToyFrame`. The main thread sends the session number with `gWatchGui.post()` on Linux or `PostMessageW()` on Windows. It keeps at most one notification pending and retries after 1 ms if posting fails.

On the GUI thread, `presentFrame()` calls `toy.damage()` only when the text state changes. The animation starts at step 0, reaches step 1 after 1 ms, and advances one step every 50 ms. At steps 1–40, opacity rises from 0.2 to 1 as the vertical displacement of the glyphs decreases. Steps 41–60 hold the pose from step 40. Even if the GUI thread skips step 40, the first frame it receives during the pause contains everything it needs to draw that pose.

At steps 61–100, let `n = step - 60`. Opacity is `1 - n/40` and the horizontal scale is `1 + n/20`. `onDrawToy()` spreads the characters apart by applying this scale to the advance returned by `exglAdvance16()` in the default EXGL build or to each glyph’s x coordinate in Cairo. After step 100, the animation returns to step 0 and displays the other string.

## Follow the back buffer into the viewer

```text
updateFrame() → postFrame() → presentFrame() → wgtBackBtn.setArea()
  → wndBackBuf.damage() → wndBackBuf.flush()
  → onFlushBackBuf() → wndBackBuf.render()
  → wgtBackViewer.damage() → onDrawBackBuf()
```

`wndBackBuf` uses a separate `ExWindow` and a 360 × 240 `ExCanvas`. The main thread calculates the button position and background offset. The GUI thread moves the button and draws into the back buffer. If rendering succeeds, the viewer in the main window calls `gl.paintWithAlpha(.75)` for EXGL or `cairo_paint_with_alpha(gl, .75)` for Cairo to composite the result at 75% opacity. It skips a failed frame. During a drag, `onBackViewMove()` captures the pointer and moves the viewer by the difference between the previous and current coordinates.

## Compare the outlines with the transfer area

[`onDrawTrap()`](../../../../appdemo/src/view/wndmain.cpp) subtracts the canvas origin from each rectangle in `damage->boxes` and draws the outline with alpha 255. [ExRender::render()](../../../../libex2/extk/exrender.cpp) recalculates occlusion as needed and copies the final update region to `painted` before clearing `canvas->update`.

[LcdOut::onFlush()](../../../../appdemo/src/lcdout.cpp) skips copying when `painted` is empty. In the default EXGL build, [ExglPresenter::present()](../../../../libex2/exgl/exglpresent.cpp) clips `painted.extent` to the canvas and output bounds and applies the rotation. On X11, `XPutImage()` transfers the resulting rectangle if it is nonempty. In the Cairo build, if rotation is off and the bounding rectangle fits inside the image, the app transfers just that rectangle. Otherwise, it transfers the entire image. Click `Draw Trace` again to remove the tracing function and request `damage()` on the window to clear the outlines.

## Wrapping up

When the app redraws two separate areas, the rectangle sent to X11 can include the gap between them. Compare the colored outlines with `painted.extent` to see how much of the display the app updates.

The next article covers console commands and shutdown. Thank you for reading.

[Previous · 04](appdemo-04.md) · [App contents](appdemo.md) · [Next · 06](appdemo-06.md)
