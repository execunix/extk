# Using and troubleshooting dedicated canvases (OwnGC)

[한국어](../05_ExRender_Advanced_Guide.md)

[Development notes](README.md) · [Performance examples](03_ExRender_Performance_Guide.md) · [Potential optimizations and how to test them](06_ExRender_Performance_Code_Recommendations.md)

Drag a panel. Its old position should show the background again, and the panel and its children should appear together at the new position. Hide the panel, change a child's color, and show the panel again. The child should display the new color. These are the first two behaviors to check when adding a dedicated canvas (OwnGC).

Using [`panes[0]` in `appdemo`](../../../appdemo/src/view/wndmain.cpp) and [`Panel` in the rendering regression test](../../../libex2/exux/tests/render.cpp) as examples, we'll give a regular panel its own canvas and diagnose rendering errors. Both [`ExRender`](../../refdoc/en/api/ExRender.md) and [`ExWidget`](../../refdoc/en/api/ExWidget.md) belong to `libex2`.

---
## 1. Choosing a panel

| Observed behavior | What to check first |
| --- | --- |
| The background and several children move together without changing shape. | Treat the panel as a unit and compare how many content draws you can skip during motion. |
| One button switches between solid colors. | Use direct drawing on the window canvas as a baseline. Redrawing a dedicated image on every color change adds compositing work. |
| Scrolling or resizing exposes new content. | Measure this separately from a simple move. Newly exposed regions and changes in image dimensions may require redrawing the cache. |
| A worker thread produces video frames or computation results. | Consider [ExSurface](../../refdoc/en/api/ExSurface.md) to pass only completed images to the GUI. |

First save a reference image drawn with ordinary widgets. Then change one candidate panel and replay the same input. Neither child count nor widget depth alone reliably predicts performance. The [benchmark](03_ExRender_Performance_Guide.md) draws the same panel both ways.

---
## 2. Canvas ownership and draw callbacks

[The `ExWindow` constructor](../../../libex2/extk/exwindow.cpp) sets `Ex_HasOwnGC`. For in-memory rendering, initialize the window canvas before calling `window.render()`. To give a child panel its own layer, provide **a private canvas, `Ex_HasOwnGC`, and a `drawFunc` that composites the layer**.

In [`appdemo`](../../../appdemo/src/view/wndmain.cpp), just drag and hold the button in the bottom panel of the screen. Five buttons move with the panel. `WndMain::onLayout()` lays canvas on `panes[0]` and places buttons. `onActMain()` moves the panel to `setPos()` as the pointer moves. The `onDrawPane()` draws panels according to the target or composites the finished image to the parent.

The following auxiliary functions are used for panels that can be preset in size. Reset to a positive size and only call the child panel that specified the drawing callback once before the first rendering.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <memory>

bool preparePanel(ExWidget& panel) {
    if (panel.canvas || !panel.drawFunc || panel.area.w <= 0 || panel.area.h <= 0) {
        return false;
    }
    auto buffer = std::make_unique<ExCanvas>();
    if (!buffer->init(&panel)) return false;
    panel.canvas = buffer.release();
    panel.setFlags(Ex_HasOwnGC);
    return true;
}
```

`preparePanel()` illustrates the ownership rules. If `ExCanvas::init(&panel)` fails, the temporary object is released. Once the panel owns the canvas, [`ExWgtRes::~ExWgtRes()`](../../../libex2/extk/exwidget.cpp) deletes `canvas`. Never assign the same pointer to multiple widgets or pass the address of a stack object. Calling `destroy()` and destroying the C++ object are separate events.

In the drawing callback, make the following three distinctions: [Executable `Scene::draw()`](03_ExRender_Performance_Guide.md#4-benchmark-code) shows the code in each case.

| Callback 's | Tasks to Handle |
| --- | --- |
| The panel has no dedicated canvas. | Draw the panel contents on the target passed to the callback. |
| The target is `panel.canvas`. | Draw the panel itself into the dedicated image. The renderer traverses the children. |
| The target differs from the panel’s dedicated canvas. | Get the position with `const ExRect r = panel.calcRect()`. Composite the image, including its children, with `cairo_set_source_surface(gl, AppGl::surface(panel.canvas->fbo).get(), r.x, r.y)` and `cairo_paint(gl)`. |

In all three cases, call `gl.clip(damage)` after `gl.saveDraw()` and `cairo_identity_matrix(gl)`. [`AppGl`](../../../appcommon/appgl.cpp) reflects the canvas origin and restricts the drawing to the received area. Subtract the panel origin from the window coordinates of `calcRect()` again, and the composite position is incompatible.

**Copy the child’s pixels to the parent as well.** [`Culling4ST::layer()`](../../../libex2/extk/exrender.cpp) uses `visualRgn` for the panel background and `canvas->copyRgn` for compositing onto the parent. An opaque button’s pixels remain in the compositing region even though the panel skips them when drawing its background. An opaque widget in front of the panel excludes the pixels it covers from the compositing region. When compositing, use the `damage` passed to the callback. Clipping it again to `visualRgn` leaves a gap where the button belongs.

---
## 3. Checking when the cache can be reused

[`ExWidget::setPos()`](../../../libex2/extk/exwidget.cpp) asks the parent to recalculate occlusion when a panel with its own canvas moves. [`Culling4ST::layer()`](../../../libex2/extk/exrender.cpp) translates the old `extent` by the change in origin and checks whether it contains the new `extent`. Both are in window coordinates, clipped to the parent. The renderer skips redrawing the panel if the cached image covers the new bounds, the panel’s `Ex_Rebuild` flag is clear, and the private canvas has an empty `update` region. The parent may still need to restore the old area and composite the panel at its new position.

As in [`exercise()`](../../../libex2/exux/tests/render.cpp), render the first frame and call `window.render(painted)` after each change. `Scene::paneDraws` counts only calls that paint the panel’s contents. Compositing onto the parent leaves the count unchanged.

| Controls | Confirm Results |
| --- | --- |
| Move the panel from (1, 1) to (8, 5). | With a dedicated canvas, `paneDraws` stays the same and the child appears at its new position. |
| Move the panel partly past the window’s left edge, then move it back inside. | If the new position exposes pixels outside the previous extent, redraw the entire current `extent` into the dedicated image. |
| Change the child’s color, call `damage()`, and move the panel in the same frame. | The pending update at the old window coordinates causes the renderer to redraw the panel contents at the new location. Calling `damage()` on the panel itself immediately after moving it also triggers recalculation. |
| Hide the parent, change the child color, and display the parent again before rendering. | A child's update request may not be forwarded to the ancestor during a hideout. A dedicated child who inherits the ancestral change should be shown a new color, as the previous range is cleared to prevent reuse. |
| Resize the panel with `setSize()` or `setArea()`. | [`ExCanvas::ensureSize()`](../../../libex2/extk/excanvas.cpp) first tries `resize()` within the reserved dimensions. If the canvas needs more space, it can reallocate a buffer it owns. The call fails if the new size exceeds the capacity of an external buffer. |

Hiding and detaching a widget report the area to restore in different ways. `setVisible(false)` preserves the old extent until the renderer computes occlusion. If an opaque widget completely covered it, no pixels need restoring and `painted` can be empty. If you call `detachParent()` immediately after hiding the widget, the next traversal cannot visit it, so [`vanish()`](../../../libex2/extk/exwidget.cpp) reports its old extent directly to the parent.

### 3.1. Troubleshooting by symptom

| Symptom | Location and action to confirm |
| --- | --- |
| The panel or a child is missing. | Compare the target pointer with `panel.canvas` in the callback. Check that `canvas->isReady()` is valid and that the branch for compositing onto the parent runs. |
| The panel stays blank after its dedicated canvas is resized. | When reallocation fails, the renderer clears `copyRgn`, `update`, and `opaque` on the dedicated canvas and skips compositing. After fixing the cause, call `damage()` again on the visible panel. [`testResizeRetry()`](../../../libex2/exux/tests/render.cpp) checks `isReady()` and the new image width on the next render. |
| Translucent edges darken or the background disappears. | [`Drawing4ST::drawRecurs()`](../../../libex2/extk/exrender.cpp) clears the region to redraw in the dedicated image with `ExglOperator::Clear`. Set `setOpaque(false)` on the panel and pass only the fully opaque interior to `setOpaqueRegion()` in panel coordinates. [`testTranslucent()`](../../../libex2/exux/tests/render.cpp) checks that edge and interior colors remain stable across three updates. |
| The window canvas looks correct but stale pixels remain on screen. | Use a separate `ExRegion painted` and verify that the output covers every updated rectangle after `render(painted)`. Drawing clears `canvas->update`. Compare [how the two apps handle output](06_ExRender_Performance_Code_Recommendations.md#32-batching-changes-in-one-frame). |
| Memory is more than expected. | Add `ExWindow` and `fbo.getBitsSize()` of each dedicated canvas separately. Record the number of widgets, number of images byte, and process memory after opening and closing different screens. |

---
## 4. Producing images on a worker thread

[`ExRender::render4MT()`](../../../libex2/extk/exrender.cpp) executes `render()` on the calling thread. Widget callbacks run serially. Keep widget state, `damage()`, and rendering on the GUI thread.

Use [`ExSurface`](../../../libex2/exux/exsurface.h) for images that a worker can generate independently. The [`libexux` implementation](../../../libex2/exux/exsurface.cpp) keeps three slots. The worker writes to `back`, `middle` holds a frame awaiting delivery, and the GUI displays `front`. These slots are separate from the OwnGC panel's canvas.

1. Initialize the widget in the GUI and pass a copy of the handle obtained with `producer()` to the worker thread.
2. On the worker thread, fill the entire borrowed ARGB32 image inside the `publish(width, height, paint)` callback. Do not retain its address after the callback returns.
3. Call `present()` from the GUI timer. If you have a new frame, get the latest image and request `damage()`. You can skip the middle frame, so count the number of submissions and the number of screen updates separately.

[`testSurface()`](../../../libex2/exux/tests/surface.cpp) checks that `publish()` alone leaves the update region empty and that the GUI can display the previous completed image while the worker produces the next frame. `publish()` returns `false` if another writer is active or if `destroy()` or reinitialization has invalidated the handle. After reinitialization, pass the worker a fresh `producer()` handle.

---
## 5. Regression tests before and after the change

Run the commands in `extk-1.2/` on a Linux x86-64 host. Use the default debug configuration and leave the SDK and `OUTDIR` unset.

```sh
make -C libex2/exux -j4 CONF_X11=n test
make -C libex2/exux -j4 CONF_X11=y test
```

[`extk-1.2/libex2/exux/Makefile`](../../../libex2/exux/Makefile) builds and runs `out/dbg/libexux_fb0_x64/tests.bin` and `out/dbg/libexux_x11_x64/tests.bin`, respectively. Check that both print `libex2 + libexux tests passed`. The [test entry point](../../../libex2/exux/tests/test.cpp) runs `testRender()` and `testSurface()`.

In [`testRender()`](../../../libex2/exux/tests/render.cpp), `Scene::check()` compares expected colors, actual canvas pixels, and a simulated screen updated by copying only the pixels in `painted` for a 64 × 40 pixel `ExWindow`. It applies the same operations to ordinary panels, dedicated canvases, and nested dedicated canvases. It also runs 300 frames with three changes per frame using seed 42. This catches missed updates that a full-screen copy can hide.

These tests check the image rendered in memory and the region updated. Repeat the same steps on the target board to check display output and input response. Review both the [measurements](03_ExRender_Performance_Guide.md#5-interpreting-the-results) and the [regression criteria for each proposed change](06_ExRender_Performance_Code_Recommendations.md) before deciding whether to ship.
