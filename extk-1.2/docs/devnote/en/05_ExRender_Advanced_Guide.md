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

[The `ExWindow` constructor](../../../libex2/extk/exwindow.cpp) sets `Ex_HasOwnGC`. When calling `window.render()` directly from memory, initialize windows canvas as well. To treat child panels as separate layers, **Exclusive canvas, `Ex_HasOwnGC`, `drawFunc` to process synthesis** is required.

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

`preparePanel()` is an explanation function. If `ExCanvas::init(&panel)` fails, the temporary object is cleaned up. After passing the canvas to the panel, [`ExWgtRes::~ExWgtRes()`](../../../libex2/extk/exwidget.cpp) deletes `canvas`. You should not put the same pointer in multiple widgets or pass the address of the stack object. distinguish between when you called `destroy()` and when the C++ object disappeared.

In the drawing callback, make the following three distinctions: [Executable `Scene::draw()`](03_ExRender_Performance_Guide.md#4-benchmark-code) shows the code in each case.

| Callback 's | Tasks to Handle |
| --- | --- |
| There are no dedicated canvases in the panel. | Draws the panel contents to the object received by the argument. |
| Target is `panel.canvas`. | Draws the panel itself in a dedicated image. Child circuitry is handled by renderer. |
| The target differs from the panel’s dedicated canvas. | Get the position with `const ExRect r = panel.calcRect()`. Composite the image, including its children, with `cr.set_source_surface(&panel.canvas->gc, r.x, r.y)` and `cr.paint()`. |

In all three cases, start with `AppCr cr(target, damage)`. [`AppCr`](../../../appcommon/appcr.cpp) reflects the canvas origin and restricts the drawing to the received area. Subtract the panel origin from the window coordinates of `calcRect()` again, and the composite position is incompatible.

**Your child’s pixel must also be copied to the parent.** [`Culling4ST::layer()`](../../../libex2/extk/exrender.cpp) distinguishes between `visualRgn` to draw the panel background and `canvas->copyRgn` to synthesize on the parent. Opaque button seats are left in the composite area even if they are left out of the panel background. The other opaque widget in front of the panel is missing from the composite area. In the synthetic branch, use the `damage` received by callback. If you cut back to `visualRgn`, the button will be empty.

---
## 3. Checking when the cache can be reused

[`ExWidget::setPos()`](../../../libex2/extk/exwidget.cpp) requests the parent to recalculate the screen when moving the dedicated panel. [`Culling4ST::layer()`](../../../libex2/extk/exrender.cpp) moves the old `extent` by the origin difference to make sure it contains the new `extent`. Both ranges are window coordinates truncated to the parent boundary. If the existing image covers the new range, there is no `Ex_Rebuild` in the panel itself, and the `update` of the dedicated canvas is empty, the contents are not redrawn. Parents may still need previous spot recovery and new spot synthesis.

As in [`exercise()`](../../../libex2/exux/tests/render.cpp), render the first frame and call `window.render(painted)` after each change. `Scene::paneDraws` counts only calls that paint the panel’s contents. Compositing onto the parent leaves the count unchanged.

| Controls | Confirm Results |
| --- | --- |
| Move the panel from (1, 1) to (8, 5). | With a dedicated canvas, `paneDraws` stays the same and the child appears at its new position. |
| Move some of the panels out of the window to the left and back inside. | If you see any new parts that were missing from the previous range, draw the entire current `extent` back to the dedicated image. |
| Change the child color, request `damage()`, and move the panel to the same frame. | Redraws the panel contents from the new location because of the update request left on the previous window coordinates. Immediately after you move the panel itself, even if you call `damage()` on that panel, you will be asked to recalculate. |
| Hide the parent, change the child color, and display the parent again before rendering. | A child's update request may not be forwarded to the ancestor during a hideout. A dedicated child who inherits the ancestral change should be shown a new color, as the previous range is cleared to prevent reuse. |
| Resize the panel with `setSize()` or `setArea()`. | [`ExCanvas::ensureSize()`](../../../libex2/extk/excanvas.cpp) first tries `resize()` within the reserved dimensions. If the canvas needs more space, it can reallocate a buffer it owns. The call fails if the new size exceeds the capacity of an external buffer. |

Hide and separate. `setVisible(false)` preserves the previous range until the calculation of the screen. If the opaque widget is completely hidden, then `painted` is normal because there is no pixel to recover. If you split into `detachParent()` immediately after hiding, you won't be able to meet that widget on the next circuit, so [`vanish()`](../../../libex2/extk/exwidget.cpp) passes the previous range directly to the parent.

### 3.1. Troubleshooting by symptom

| Symptom | Location and action to confirm |
| --- | --- |
| I don't see a panel or a child. | Compare the target pointer to `panel.canvas` in callback. Make sure that `canvas->cr` is valid and that the parent synthesis branch is running. |
| The panel stays blank after its dedicated canvas is resized. | When reallocation fails, the renderer clears `copyRgn`, `update`, and `opaque` on the dedicated canvas and skips compositing. After fixing the cause, call `damage()` again on the visible panel. [`testResizeRetry()`](../../../libex2/exux/tests/render.cpp) checks `cr` and the new image width on the next render. |
| Translucent edges darken or the background disappears. | [`Drawing4ST::drawRecurs()`](../../../libex2/extk/exrender.cpp) clears the region to redraw in the dedicated image with `EXGL_OPERATOR_CLEAR`. Set `setOpaque(false)` on the panel and pass only the fully opaque interior to `setOpaqueRegion()` in panel coordinates. [`testTranslucent()`](../../../libex2/exux/tests/render.cpp) checks that edge and interior colors remain stable across three updates. |
| The window canvas looks correct but stale pixels remain on screen. | Use a separate `ExRegion painted` and verify that the output covers every updated rectangle after `render(painted)`. Drawing clears `canvas->update`. Compare [how the two apps handle output](06_ExRender_Performance_Code_Recommendations.md#32-batching-changes-in-one-frame). |
| Memory is more than expected. | Add `ExWindow` and `gc.getBitsSize()` of each dedicated canvas separately. Record the number of widgets, number of images byte, and process memory after opening and closing different screens. |

---
## 4. Producing images on a worker thread

[`ExRender::render4MT()`](../../../libex2/extk/exrender.cpp) executes `render()` on the calling thread. Widget callbacks run serially. Keep widget state, `damage()`, and rendering on the GUI thread.

Use [`ExSurface`](../../../libex2/exux/exsurface.h) for images that a worker can generate independently. The [`libextk` implementation](../../../libex2/exux/exsurface.cpp) keeps three slots. The worker writes to `back`, `middle` holds a frame awaiting delivery, and the GUI displays `front`. These slots are separate from the OwnGC panel's canvas.

1. Initialize the widget in the GUI and pass a copy of the handle obtained with `producer()` to the worker thread.
2. fill out the full ARGB32 image borrowed from the `publish(width, height, paint)` callback in the worker thread. do not keep the image address after the callback is over.
3. Call `present()` from the GUI timer. If you have a new frame, get the latest image and request `damage()`. You can skip the middle frame, so count the number of submissions and the number of screen updates separately.

[`testSurface()`](../../../libex2/exux/tests/surface.cpp) checks that `publish()` alone leaves the update region empty and that the GUI can display the previous completed image while the worker produces the next frame. `publish()` returns `false` if another writer is active or if `destroy()` or reinitialization has invalidated the handle. After reinitialization, pass the worker a fresh `producer()` handle.

---
## 5. Regression tests before and after the change

On Linux x86-64 host, run `extk-1.2/` with the default debug configuration. This is the case where SDK and `OUTDIR` are not specified.

```sh
make -C libex2/exux -j4 CONF_X11=n test
make -C libex2/exux -j4 CONF_X11=y test
```

[`extk-1.2/libex2/exux/Makefile`](../../../libex2/exux/Makefile) builds and runs `out/dbg/libextk_fb0_x64/tests.bin` and `out/dbg/libextk_x11_x64/tests.bin`, respectively. Check that both print `libex2 + libextk tests passed`. The [test entry point](../../../libex2/exux/tests/test.cpp) runs `testRender()` and `testSurface()`.

In [`testRender()`](../../../libex2/exux/tests/render.cpp), `Scene::check()` compares expected colors, actual canvas pixels, and a simulated screen updated by copying only the pixels in `painted` for a 64 × 40 pixel `ExWindow`. It applies the same operations to ordinary panels, dedicated canvases, and nested dedicated canvases. It also runs 300 frames with three changes per frame using seed 42. This catches missed updates that a full-screen copy can hide.

These checks verify the in-memory image and update region. Repeat the same operations on the target board to check display output and input response. Base release decisions on both the [measurements](03_ExRender_Performance_Guide.md#5-interpreting-the-results) and the [regression criteria for each proposed change](06_ExRender_Performance_Code_Recommendations.md).
