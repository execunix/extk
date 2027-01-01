# ExRender struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExRender.md)

The renderer excludes occluded areas and draws the changed regions of a widget tree into a canvas. Check [`frameFailed()`](ExCanvas.md#framefailed) before copying pixels to the display.

[libex2/extk/exrender.h](../../../../libex2/extk/exrender.h) · [libex2/extk/exrender.cpp](../../../../libex2/extk/exrender.cpp)

[`render`](#render)

## render

Determine the final update region for the widget tree and draw it to the canvas.

**Synopsis**

```cpp
#include <extk2.h>

static void render(ExCanvas* canvas, ExWidget* widget);

static void render(ExCanvas* canvas, ExWidget* widget, ExRegion* painted);
```

**Arguments**

- `canvas` — Valid destination canvas.
- `widget` — Valid root widget at which drawing begins.
- `painted` — Separate object to receive the final update region. It must be distinct from `canvas->update`. Pass `nullptr` to skip the copy.

**Library**

`libex2`

**Description**

When layout or stacking changes set `Ex_Rebuild` on the root, the renderer recomputes occlusion from front to back. Moving a widget updates the exposed part of its old position and its new position. The renderer clips updates to the root bounds.

Before drawing, the renderer [checks the target and coverage](ExCanvas.md#isready-covers) of the canvas attached to the root widget. A larger buffer can cover a smaller visible root. If the buffer is unavailable or too small, the renderer discards the frame and clears `painted`.

Drawing starts at the back. Each [Draw callback](ExCallback.md#exdrawfunc) receives only the intersection of the widget’s visible region and the update region. Read widget state and draw within that region. Change widgets and call `damage()` in input handlers or timers.

For a widget with `Ex_HasOwnGC`, the renderer first clears the changed pixels on its private canvas, then draws the background and children. Clearing prevents translucent pixels from blending over the previous frame. The copy to the parent canvas includes pixels drawn by opaque children. A change in position alone can reuse existing pixels when there is no new exposure or pending change.

The response to a shortage of [fixed storage](ExRegion.md#exregion) depends on the region’s role.

| Storage that runs out | Renderer behavior |
| --- | --- |
| Storage bound to `canvas->update` | Redraw the entire root extent. |
| Storage bound to the output `painted` | Keep the drawing clip and expand only the area to copy to the display to the full root extent. |
| An exact clip such as `copyRgn` on a private canvas | Discard the frame to avoid overwriting an occluding widget. |
| Shared pool blocks needed by the current render | Discard the frame. A temporary shortage on another thread or in a previous call does not by itself cause a failure. |

Failure to resize a private canvas also discards the frame. On discard, the renderer empties `painted` and the cached regions and marks the subtree with `Ex_Rebuild` and `Ex_Exposed`. The next call recomputes occlusion and redraws the private canvases without a separate `damage()` request. Pixels already written remain changed.

The compatibility entry point `render4MT()` uses the same GUI thread path. Use [ExSurface](ExSurface.md) to receive frames from a worker. In Cairo builds, call `canvas->prepare<AppGl>()` and, on success, borrow the [Cairo context](AppGl.md#appgl) with `canvas->gc<AppGl>()` inside the callback.

**Returns**

The function returns no value. Skip presentation and saving if [`canvas->frameFailed()`](ExCanvas.md#framefailed) returns `true`. Read the final update region from `painted` only after success. A successful frame with no changes also leaves `painted` empty.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::render`](ExWindow.md#render) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWidget::damage`](ExWidget.md#damage) · [Examples](#examples)

## Examples

![Moving an 8 × 6 widget updates its old and new positions. The following frame has no changes.](img/ExRender.svg)

Render the first frame to an in-memory canvas, then move an 8 × 6 widget. Print the rectangles updated in the second frame and render again without changing the tree.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    ExWindow window;
    window.init("preview", 800, 480);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(800, 480)) return 1;

    ExWidget marker;
    const ExRect start(10, 20, 8, 6);
    marker.init(&window, "marker", &start);
    ExRegion painted;
    ExRender::render(window.canvas, &window, &painted);
    if (window.canvas->frameFailed()) return 1;

    marker.setPos(ExPoint(300, 400));
    ExRender::render(window.canvas, &window, &painted);
    if (window.canvas->frameFailed()) return 1;
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& box = painted.boxes[i];
        std::printf("[%d, %d) x [%d, %d)\n", box.l, box.r, box.t, box.b);
    }

    ExRender::render(window.canvas, &window, &painted);
    if (window.canvas->frameFailed()) return 1;
    std::printf("next=%d\n", painted.n_boxes);
    window.destroy();
}
```

The output includes both the old position `[10, 18) x [20, 26)` and the new position `[300, 308) x [400, 406)`. Each interval excludes its upper bound. The next frame has no changes and prints `next=0`.

The renderer clears `canvas->update` as it draws. Read the region to copy to the display from the separate `painted` object.

The following example covers the two middle columns of a private canvas with an opaque widget. Copying both visible sides requires two boxes, but `copyRgn` holds only one.

```cpp
#include <extk2.h>

void draw(void*, ExCanvas* target, const ExWgtRes* w, const ExRegion* clip) {
    ExglCtx& gl = target->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(clip);
    if (w->canvas && w->canvas != target) {
        gl.set_source_surface(&w->canvas->fbo, 0, 0);
    } else {
        gl.set_source_rgb(0, 1, 0);
    }
    gl.paint();
    gl.restoreDraw();
}

int main() {
    ExRegion::Storage<1> storage;
    ExWindow window;
    ExWidget layer, strip;
    ExRegion painted;
    const ExRect full(0, 0, 8, 4), middle(3, 0, 2, 4);
    if (window.init("retry", 8, 4)) return 1;
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 2;
    if (layer.init(&window, "layer", &full) ||
        strip.init(&window, "strip", &middle)) return 3;
    layer.canvas = new ExCanvas;
    if (!layer.canvas->init(&layer) ||
        !layer.canvas->copyRgn.bindStorage(storage)) return 4;
    layer.setFlags(Ex_HasOwnGC);
    layer.drawFunc = ExDrawFunc(draw, static_cast<void*>(nullptr));
    strip.drawFunc = ExDrawFunc(draw, static_cast<void*>(nullptr));
    strip.setOpaque(true);
    const bool discarded = window.render(painted) != 0 &&
        window.canvas->frameFailed() && painted.empty();

    strip.setVisible(false);
    const bool recovered = window.render(painted) == 0 &&
        !window.canvas->frameFailed() && painted.equal(ExRegion(ExBox(full)));
    window.destroy();
    return discarded && recovered ? 0 : 5;
}
```

The first call discards the frame, empties `painted`, and sets `frameFailed()` to `true`. After the covering widget is hidden, one box can describe the whole copy. The program exits with code `0` when the second call recovers the entire 8 × 4 area.

[Build and run this example](README.md#run-standalone-examples) · [render.cpp](../../../../libex2/exux/tests/render.cpp) · [Back to top](#exrender-struct) · [API index](README.md)
