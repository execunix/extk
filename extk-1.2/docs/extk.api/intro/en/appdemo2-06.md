# [appdemo2-06] Drawing and partial updates

[한국어](../appdemo2-06.md)

[All articles](README.md) · Article 23 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=23) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-06.html)

## Overview

When the clock and the status display change together, the `dp fps 0` log gives the coordinates of two rectangles.
We’ll follow a redraw request from the canvas to the X11 server and calculate **how many pixels the app sends**.
Then we’ll use the source and the log to identify which widgets redraw when a translucent popup covers the wind-up robot.

**Key points**

- A button callback requests a redraw with `damage()`. The GUI loop draws a frame after it handles messages and runs timer callbacks.
- `damage()` adds only the currently visible region to the redraw request. Moving a widget with `setPos()` also redraws its former location.
- When only the clock and status display change, the app sends two rectangles to the X11 server. The `clip` entries in the `dp fps 0` log give their dimensions.

## 1. How the app draws a frame

When the button callback from [part 05](appdemo2-05.md) changes a value or the button’s appearance,
the widget calls `damage()` to request an update. After dispatching messages and timer callbacks, the GUI loop
calls `ExWindow::flush()`. A single `flush()` can handle several update requests.

![The damage region collects value changes. After a move or resize, culling includes the previous and new regions. The renderer draws the widgets and presents the result.](img/appdemo2-06-01-render.svg)

The two paths in the diagram meet at the `update` member of `ExCanvas`, the window’s back buffer.
The `ExRegion` can hold several noncontiguous rectangles.
When the layout needs recalculation, `ExRender::render()` first runs a culling pass.
It draws the widgets only if `update` is nonempty after including the results of that pass.

| Step | Code in charge | Checked Value |
| --- | --- | --- |
| Register output path | [`run_window()`](../../../../appdemo2/src/appdemo2.cpp) | `window.flushFunc` points to `LcdOut::onFlush`. |
| Request output | [GUI loop](../../../../libex2/extk/exmodal.cpp) and [`ExWindow::flush()`](../../../../libex2/extk/exwindow.cpp) | Pass the window and `&canvas->update` to the callback. |
| Drawing | [`ExWindow::render(painted)`](../../../../libex2/extk/exwindow.cpp) and [`ExRender::render()`](../../../../libex2/extk/exrender.cpp) | Check `Ex_Rebuild` and `canvas->update.empty()` in turn. |
| Device output | [LcdOut::onFlush()](../../../../appdemo2/src/lcdout.cpp) | X11 copies pixels to `XImage`. fb0 copies them to mapped memory. Windows registers rectangles for repainting. |

The first screen is drawn once with the [`window.flush()`](../../../../appdemo2/src/appdemo2.cpp) after the window is created.
Later normal updates are handled by GUI loops, so buttons or timer callbacks can focus on changing status and updating requests.

## 2. Changes in value and changes in position

### Which API should you call?

| Change | Call | Range to be handled by renderer |
| --- | --- | --- |
| [The Robot's Position](../../../../appdemo2/src/view/wgtpages.cpp) | [ExSurface::present()](../../../../libex2/exux/exsurface.cpp) and `robot.layout()` when changing position | Combine the previous and new areas of the robot |
| A worker frame arrives late, or the first frame appears after drawing directly on the stage. | `stage.damage()` | The entire visible region of the stage |
| The clock digits change | `wgtTitle.damage(box)` | Intersection of the rectangle in window coordinates with each widget’s visible region |
| The pointer indicator moves. | `marker.setPos(position)` | The background exposed at the old position and the new position of the indicator |
| Open or close a popup | `setVisible()` | Areas that become visible or are no longer covered |
| The window changes size | `layout(rect)` | The previous region and the region calculated for the new layout |

Compare the [two implementations of `damage()`](../../../../libex2/extk/exwidget.cpp).

- `damage()` sets `Ex_Damaged` on the widget and merges `visualRgn` into the update region.
  The widget skips duplicate requests if a redraw is pending, it was just exposed, or its visible region is empty.
- `damage(const ExBox&)` [adds the specified rectangle](../../../../libex2/extk/exwidget.cpp) without setting `Ex_Damaged`.
  A drawing function for the entire title bar can therefore write pixels only within the clock area.
  On the shared canvas in appdemo2, `(0, 0)` is the upper left corner of the window.

### How moving a widget clears its old image

If you move the cursor widget to the right, the border of the circle in the previous position should also disappear.
[`setPos()` and other layout and visibility functions](../../../../libex2/extk/exwidget.cpp)
request recalculation by setting `Ex_Exposed` on the widget and `Ex_Rebuild` on the canvas owner.
Culling determines which parts of overlapping widgets need to be drawn.

1. [`Culling4ST::visit()`](../../../../libex2/extk/exrender.cpp) calculates the new boundary with [`calcExtent()`](../../../../libex2/extk/exwidget.cpp). Subtract the front opaque area from the previous boundary of the changed widget and the new boundary, and add it to `exposeAcc`. The range that the ancestor has already dealt with does not add up again.
2. `contents()` visits the front child and [`calcOpaque()`](../../../../libex2/extk/exwidget.cpp) finds the visible area of each widget. At this point, the accumulated opaque region `opaqueAcc` reduces the drawing of the back widget.
3. `startCull()` merges `exposeAcc` into the update region of canvas. `drawRecurs()` draws from the background to the front to restore the previous position and display the cursor in the new position.

The widgets in appdemo2 share the window canvas. If a child has its own canvas (`Ex_HasOwnGC`), the renderer distinguishes two regions in `layer()`.
Within a layer, a child can obscure part of its parent. For the copy to the parent canvas, `layerCanvas->copyRgn` covers the layer’s bounds minus opaque regions in front of the layer. This preserves the layer’s opaque children in the copy.

## 3. Drawing callbacks and translucent popups

### Where clipping takes effect when drawing a button

[ExButton::paint()](../../../../libex2/exux/exbutton.cpp) draws the background and calls [ExLabel::paintContent()](../../../../libex2/exux/exbasic.cpp).
The button inherits `src` and `fit` from [ExLabel](../../../../libex2/exux/exbasic.h). When `src` specifies an image resource ID, the button uses `fit` to position the image and draws the text over it.
In `appdemo2`, [`WgtButton::init()`](../../../../appdemo2/src/view/wgtbutton.cpp) replaces `drawFunc` with `ExDrawFunc(this, &WgtButton::onDraw)`.
The [app’s drawing function](../../../../appdemo2/src/view/wgtbutton.cpp) skips the image step. It calls `.c_str()` on the string returned by `getText()` and passes the caption and its layout cache to `drawButton()`.

The default [`ExBasic::onDraw()`](../../../../libex2/exux/exbasic.cpp) uses EXGL. The `appdemo2` button draws on the same canvas with Cairo by default (`CONF_CAIRO=y`) or with EXGL for `n`. In both paths, the Draw callback reads widget state and paints only within `damage`. Change widget state and call `damage()` before drawing.

```cpp
void WgtButton::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    try {
        drawButton(gl, wgtres, getText().c_str(), 15., caption.get());
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}
```

The EXGL build uses `ExglCtx` directly. Only the Cairo build includes [appgl.h](../../../../appcommon/appgl.h).
In the Cairo build, [`prepare<AppGl>()`](../../../../appcommon/appgl.cpp) prepares a context that shares the canvas pixels.
After `saveDraw()` preserves the state and path, reset the transform with `cairo_identity_matrix(gl)` or `gl.identityMatrix()`. Then `gl.clip(damage)` applies the origin and drawing region.
[`drawButton()`](../../../../appdemo2/src/view/drawing.cpp) uses `calcRect()` to position the background and label.
`restoreDraw()` restores the previous state and path and synchronizes the pixels.

| Condition in [`drawWidget()`](../../../../libex2/extk/exrender.cpp) | `damage` passed to the callback |
| --- | --- |
| Ordinary widget | Intersection of `visualRgn` and `canvas->update` |
| Copying a layer to the parent canvas | Intersection of `layerCanvas->copyRgn` and the parent’s `canvas->update` |
| No drawing function or empty intersection | The renderer skips the callback. |

### When the robot moves behind a popup

![An opaque foreground region excludes the covered area from background drawing. With a translucent panel, the renderer draws the stage first and blends the overlap again.](img/appdemo2-06-02-compositing.svg)

libex2 subtracts the area marked with [`Ex_Opaque` or `opaqueRgn`](../../../../libex2/extk/exwidget.cpp)
from the visible region of the widget behind it. Cairo and EXGL use the drawing color’s alpha value
when compositing pixels. Setting the panel color to fully opaque does not automatically
update the occlusion calculation in libex2.

[setPaneOpaque()](../../../../appdemo2/src/view/drawing.cpp) uses `setOpaqueRegion()` to register the area a panel fully covers, but only when the fill color is completely opaque.
The app applies this rule to the title and status bars, the menu, the three pages, the two cards on the Widgets page, and the robot stage. It excludes rounded corners.
If the panel is too small or translucent, the app registers an empty region to clear the opaque region from the previous layout.

The [popup colors](../../../../appdemo2/src/res.cpp) in appdemo2 give the panel 95% opacity and the black overlay around it 55% opacity.
[`drawModalPane()`](../../../../appdemo2/src/view/drawing.cpp) uses the even-odd fill rule to cut a rounded hole in the center of the overlay
and draws the panel in that hole. About 5% of the underlying robot image’s color remains visible through the panel.
When the stage changes, redraw it starting with the background. Then composite the popup again where it overlaps the stage.

When popup is first opened or closed, the entire membrane covering the window changes.
The [Window-sized overlays](../../../../appdemo2/src/view/wndmain.cpp)
With [Reposition](../../../../appdemo2/src/view/popupdrag.cpp), the entire window can be updated.

## 4. Calculate the area sent for one clock update

Once per second the main thread sends the time to the GUI thread, where [`WndMain::onClock()`](../../../../appdemo2/src/view/wndmain.cpp) updates the clock and status display together.

```cpp
(void)wgtTitle.damage(ExBox(area.w - 200, 0, area.w, title_h));
(void)wgtStatus.damage(ExBox(area.w - 280, area.h - status_h, area.w, area.h));
```

`ExBox`'s four arguments are the left, top, right, and bottom boundaries.
[44px for title bar and 30px for status bar](../../../../appdemo2/src/view/wndmain.cpp)s
When the window is 1142×622, we can calculate:

![At 1142×622 the clock and status display occupy 2.42% of the window. X11 sends two separate rectangles.](img/appdemo2-06-03-damage.svg)

The top clock starts at `(942, 0)` and the bottom statistics start at `(862, 592)`.
X11 sends the two rectangles separately, skipping the pixels between them.

| Category | Calculation | Pixel Number | Percentage of the entire window |
| --- | ---: | ---: | ---: |
| Full Window | 1142×622 | 710,324 | 100% |
| Clock | 200×44 | 8,800 | 1.24% |
| Show Status | 280×30 | 8,400 | 1.18% |
| X11 Transmission Total | 8,800 + 8,400 | 17,200 | 2.42% |

The area when there are no other changes in the same frame. Pixels overlapping multiple widgets can be drawn multiple times during the synthesis process, making it difficult to estimate CPU usage with only the update area.

When the app calls [`window->render(painted)`](../../../../appdemo2/src/lcdout.cpp), the [renderer](../../../../libex2/extk/exrender.cpp) copies the update region to `painted` after culling.
The renderer clears the canvas update region after drawing. If rendering fails, it also clears `painted` and the app skips presentation.
The output code clips `painted` to the screen bounds. On Linux, the Cairo build adds each rectangle to the path and calls `cairo_clip()` and `cairo_paint()` once each. The EXGL build calls `ExglPresenter::present()` for each rectangle.
On X11, the app calls `XPutImage()` once per rectangle, then sends the queued requests with `XFlush()`.
Once Xlib buffers input, the data is no longer in the socket, so `epoll` cannot report it.
Immediately after the transfer, [`drainBufferedX11Events()`](../../../../appdemo2/src/watch.cpp) processes any events still buffered in Xlib.

## 5. Compare the X11 and fb0 output paths

![Four paths from the shared canvas to X11 rectangle transfers, rotated fb0 copies, Windows WM_PAINT handling, and PNG capture.](img/appdemo2-06-04-output.svg)

All three environments draw widgets on the window’s canvas. The table compares the APIs that copy the canvas to the screen
and the regions that `dp fps 0` reports in the `clip` log.

| Environment | What `flush()` normally does | What `clip` reports |
| --- | --- | --- |
| Linux X11 | Copy to the [`XImage` pixel buffer](../../../../appdemo2/src/lcdout.cpp) and send each rectangle with [`XPutImage()`](../../../../appdemo2/src/lcdout.cpp). | The rectangle sent to the server. |
| Windows | Register each rectangle with [InvalidateRect()](../../../../appdemo2/src/lcdout.cpp). In `WM_PAINT`, use `BeginPaint()` and `SetDIBitsToDevice()` to transfer the clipped region. | The requested region passed to `InvalidateRect()`. The actual transfer region is determined during `WM_PAINT`. |
| Linux fb0 | The app uses [a buffer with the device’s row stride](../../../../appdemo2/src/lcdout.cpp) and [copies pixels directly to it](../../../../appdemo2/src/lcdout.cpp). | The copy region before rotation. |

> **fb0 Rotate caution**
>
> If [output initialization](../../../../appdemo2/src/watch.cpp) reports a physical resolution of 800×480, the logical canvas is 480×800 at rotations of 90° and 270°.
> The [ExScreenTransform](../../../../libex2/extk/exscreen.cpp) matrix transforms the clip and pixels together, so updates reach all four corners.
> Touch coordinates are inverted. PNG capture stores the logical canvas before rotation.

### What happens when a window is exposed or resized?

When a portion of the window reappears in X11, [Exposure Notification Handler](appdemo2-10.md#6-handle-window-resizing-and-exposure) sends `WM_PAINT`.
[LcdOut::onPaint()](../../../../appdemo2/src/lcdout.cpp) checks **Is the current frame size ready?** to `frame_ready`.

| Situation | What to send to the screen |
| --- | --- |
| X11, `frame_ready == true` | [blit_x11()](../../../../appdemo2/src/lcdout.cpp) resends the entire previous `XImage` as one rectangle without redrawing the widgets. |
| X11, on the first screen or immediately after [Buffer Replacement](appdemo2-04.md#resizing-on-each-platform) | If `frame_ready` is false, the new frame is drawn and sent to `onFlush()`. |
| Windows [`WM_PAINT`](../../../../appdemo2/src/lcdout.cpp) | The app sends the intersection of the canvas and `PAINTSTRUCT::rcPaint` filled in by `BeginPaint()`. Several requests can merge into one paint operation, so each `clip` entry need not correspond to one transfer. |

X11's `clip` log is output from `onFlush()`.
Retransmitting an already prepared frame directly from `onPaint()` restores the screen without the need for a new `clip` log.

## 6. Exercise · Find the updated regions in the log

### Step 1. Run the X11 debug build

Check [Build environment](../../../../appdemo2/README.en.md#build) and on Linux x86-64 terminal connected to X11 screen
Go to `extk-1.2/appdemo2/` and execute.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

### Step 2. Compare log entries for the clock and the stage

Enter `dp` in the [terminal that launched the app](../../../../appdemo2/src/watch.cpp) and note the original `dp_fps` value.
Then enter `dp fps 0`. The [Linux log](../../../../appdemo2/src/lcdout.cpp) reports each `clip` as `left,top-widthxheight`.
Leave the window at its original size and move the pointer outside it.
Enter one command at a time and watch the output for about two seconds after each command.

| Command | Actions to verify | Example of expected log in 800×480 window |
| --- | --- | --- |
| `page 0` | After the transition ends, the clock and status display update once per second. | `onFlush: clip 600,0-200x44` and `onFlush: clip 520,450-280x30` appear as a pair. |
| `page 1` | The robot moves about every 50 ms. | At the default speed, the coordinates change from one frame to the next, for example from `onFlush: clip 398,143-223x214` to `onFlush: clip 417,143-223x214`. |
| `settings` | The entire window changes as the popup opens. The robot keeps moving on the stage underneath. | After `onFlush: clip 0,0-800x480`, the updated region follows the robot. |
| `key esc` | The settings popup closes and the stage reappears. | A full-window update is followed by updates around the robot. |

The app draws the first [animation](appdemo2-07.md) image directly on the stage. When the first frame from the worker thread
appears, the app updates the entire stage (`186,140-586x224`) to erase the previous image.
From the next frame on, the update region depends on how far the robot moves. The table shows results from a run under Xvfb.

### Step 3. Check the effects of window size and multiple redraw requests

Resize the window. The stage dimensions change immediately after the full redraw.
When the clock and stage change together or the cursor moves, a single frame can produce multiple `clip` entries. Counting those entries can overstate the frame count.
The widget position of the `enum` command is based on the parent, so follow [04 Coordinate calculation](appdemo2-04.md)
To check the [stage position in window coordinates](../../../../appdemo2/src/view/wgtpages.cpp), add the position of `stage` to that of `PageAnim`.

Finally, if the original value was 9, type `dp fps 9` and exit with `quit`.
The app [saves the log level in the INI file](../../../../appdemo2/src/env.cpp). If no log appears, check that you are running a debug build
and that the terminal where you entered the command is connected to the app’s standard input.
[Part 09](appdemo2-09.md) explains how to send commands using files or pipes.

## Wrapping up

When the clock digits change, the X11 example redraws and sends just the clock and status regions. That saves a full-screen transfer on each clock update.
If updates slow down, compare the rectangles in the `dp fps` log to see which regions account for the extra pixels.
The next article examines the resources and timers that drive the display.
Thank you for reading.

[Previous · Widget events and focus](appdemo2-05.md) · [Contents](appdemo2-02.md#contents) · [Next · Resources and timers](appdemo2-07.md)
