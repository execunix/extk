# ExRender API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExRender.md)

Compute the occluded and damaged regions of an `ExWindow` and repaint the affected areas on the canvas.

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

When geometry or stacking changes set `Ex_Rebuild`, the renderer recomputes occlusion from front to back. It draws from back to front, clipping each widget to the intersection of its visible region and the update region. It clips updates to the window bounds and copies the final region to `painted` before drawing consumes the update list. It skips drawing if the region is empty.

The renderer traverses the widget tree using the current update region and clears the region at the end of the pass. A [drawing callback](ExCallback.md#exdrawfunc) must never modify widgets or call `damage()` to request another frame.

If the [fixed storage](ExRegion.md#exregion) attached to `canvas->update` overflows,
the renderer repaints the full extent. If fixed storage bound to `painted` overflows, it returns the full extent.
If the shared pool runs out, an exact clip exceeds its storage, or a private canvas cannot resize, the renderer empties `painted` and rebuilds visibility and private canvases on the next call. Skip presentation and saving when [`canvas->frameFailed()`](ExCanvas.md#framefailed) returns `true`.
This storage applies only to the bound `ExRegion`. Other regions and the app’s [Cairo context](AppCr.md#appcr) manage their storage separately.

For a private canvas (`Ex_HasOwnGC`), the renderer draws the owner's background and children first. The copy to the parent includes the pixels drawn by opaque children. A move can reuse the existing image if the content is unchanged and no new pixels become visible. The compatibility entry point `render4MT()` uses the same GUI thread path. Use [ExSurface](ExSurface.md) to receive frames from a worker.

**Returns**

No return value.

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

[Build and run this example](README.md#run-standalone-examples) · [render.cpp](../../../../libex2/exux/tests/render.cpp) · [Back to top](#exrender-api) · [API index](README.md)
