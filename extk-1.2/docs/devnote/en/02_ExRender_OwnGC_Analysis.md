# Dedicated canvases and pixel reuse in ExRender

[한국어](../02_ExRender_OwnGC_Analysis.md)

[Development notes](README.md) · [A visual guide to damage regions](04_ExRender_Visual_Analysis.md) · [Visibility and occlusion](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) · [ExRender API](../../refdoc/en/api/ExRender.md)

Draw a panel containing several buttons, then move it sideways. If the panel's contents have stayed the same,
the renderer can composite the saved image at the new position. It must also restore the background at the old position.
When using `Ex_HasOwnGC`, **count the draws inside the panel separately from the composites onto the parent**.

![Drawing directly onto ExWindow produces the same final image as drawing onto the panel's dedicated canvas and compositing the result.](img/04-01-render-canvas-path.svg)

[View original](img/04-01-render-canvas-path.svg)

---
## 1. Inspecting a panel in appdemo

In [appdemo's WndMain](../../../appdemo/src/view/wndmain.cpp), compare the initialization of `panes[0]` with `onLayout()`.
All three panels register the same `onDrawPane()` callback. Only the first panel sets `Ex_HasOwnGC`.
Both the EXGL and Cairo builds of `appdemo` reserve a buffer at startup based on the initial bottom panel size and the screen dimensions. During layout, EXGL calls `resize()` within the reserved dimensions. Cairo calls `ensureSize()` to reuse the buffer and allocates a new one only when the panel exceeds those dimensions.
The [standalone example](#3-standalone-example) below starts with `init(&pane)` because the size is known in advance.

1. Size the panel after attaching it to the parent, then initialize its dedicated `ExCanvas`. `init(&pane)` uses the current size of `area`.
2. Give the panel's `drawFunc` two paths, **drawing its own background and compositing onto the parent**.
   If `w->canvas` exists and differs from the callback target, paint the completed surface onto the parent.
   If the panel has no dedicated canvas or the target is its own canvas, draw the panel itself.
3. Set the clip with `gl.clip(damage)`. The [AppGl::clip()](../../../appcommon/appgl.cpp) translates by the negative
   of the target canvas's `origin`. Position the surface at the window coordinates returned by [calcRect()](../../../libex2/extk/exwidget.cpp).
   This also works for nested panels. Subtracting the parent's position again would apply the offset twice.

Setting `Ex_HasOwnGC` alone allocates no buffer. The [ExWgtRes destructor](../../../libex2/extk/exwidget.cpp)
deletes `canvas`. Never assign the parent's canvas to the child's `canvas` or store the address of a local object there.
A child’s dedicated canvas can hold a complete image, but the parent cannot display it unless the owning widget provides a compositing callback.
If part of the image is missing, follow the checks in the [application and troubleshooting guide](05_ExRender_Advanced_Guide.md) in order.

---
## 2. Which operations can a move skip?

[ExWindow::render()](../../../libex2/extk/exwindow.cpp) passes windows canvas and root to [ExRender::render()](../../../libex2/extk/exrender.cpp).
[The renderer declaration](../../../libex2/extk/exrender.h)'s `render4MT()` is a compatible entry point and calls the same `render()`.
The widget tree navigation and drawing callback runs on a GUI thread.

In `0c60d2c`, if the `update` of the dedicated canvas is empty, it skipped the internal drawing.
That version used the same `visualRgn` to draw the panel background and to composite the panel onto its parent.
Commit `8eb306e` introduced [ExCanvas::copyRgn](../../../libex2/extk/excanvas.h) to track **the region of the finished panel to composite onto its parent** separately.
After a move, [layer()](../../../libex2/extk/exrender.cpp) determines whether the existing pixels cover the new region.

| Step | Terms to check in code | Effects on dedicated canvas |
| --- | --- | --- |
| Move request | [setPos()](../../../libex2/extk/exwidget.cpp) returns immediately if there are parents and the relative position and the calculated origin are all equal. | If the mobile panel is showing and `Ex_Exposed` is off, request `Ex_Rebuild` from the parent canvas and set `Ex_Exposed` on the panel. The panel itself does not set the `Ex_Rebuild` by movement alone. |
| Occlusion in `ExWindow` | `Culling4ST::startCull()` runs when `Ex_Rebuild` is set on `ExWindow`. | `visit()` subtracts the areas hidden by opaque widgets in front from the old and new regions to identify the pixels to restore. |
| Dedicated canvas boundary | `visit()` calls `layer()` when the panel has `Ex_HasOwnGC` set and its canvas differs from the current target. | `copyRgn` excludes externally occluded areas from the panel’s `extent`. A separate `opaqueAcc` tracks occlusion within the panel, preserving child pixels behind external overlays. |
| Reuse Decisions | Move the old `extent` by the origin to compare it to the new `extent`. | If the previous area you moved contains a new area and does not have its own recalculation request and pending update, the panel surface will be left blank. |
| Drawing and compositing | When `ExWindow` has damage, `Drawing4ST::drawRecurs()` checks the child canvas’s `update`. | It clears only the damaged area with `ExglOperator::Clear` and redraws it. On the parent it composites the intersection of `copyRgn` and the parent’s `update`. |

### 2.1. Did the panel or the overlay move?

[Regression test scene (true)](../../../libex2/exux/tests/render.cpp) to `extent` of the panel is 300 pixels.
The opaque child 36 pixels falls out of the `visualRgn` in the panel background, and the 100 pixels under the outer cover falls out of `copyRgn`.
The 200 pixels composited onto the parent include the 36 pixels drawn by the child.
Compare the three areas in [Calculation of pixels per clip](04_ExRender_Visual_Analysis.md#2-comparing-the-three-clips).

| Change from the initial scene | Region computed inside the panel | Region composited onto the parent |
| --- | --- | --- |
| Move only the panel to `(8, 5)`. | `local.contents()` recalculates the child’s origin and occlusion. The renderer reuses the cached pixels without redrawing the layer. | The cover hides `17 × 14` pixels, leaving 62 pixels to composite. |
| Move only the overlay to `(48, 3)`. | If the panel’s `Ex_Rebuild` flag is clear and its surface is valid, the renderer skips the inner traversal and reuses `layerCanvas->opaque`. | `copyRgn` grows to 300 pixels. The renderer composites only the 100 pixels that overlap the parent’s `update`. |
| Only children are moved inside the panel. | Combine the `local.exposeAcc` with the internal `update` and cut it into the `extent` of the panel. | Only parts of the area that are created by child movement in `copyRgn` are added to the parent's restore area. |

The third case can be checked across two frames. Move the child to the panel standard `(10, 5)` once and
Move it one pixel to `(11, 5)`. The overlay covers both positions, so the window’s `painted` region is empty in the second frame.
Because [render()](../../../libex2/extk/exrender.cpp) skips drawing, the dedicated canvas’s `update` region still contains
a `7 × 6` pixel rectangle. When the overlay moves and `ExWindow` needs repainting, the renderer updates the panel first, then composites it onto the parent.

---
## 3. Standalone example

Open the shell on the Linux x86-64 host that has not enabled the SDK and use `extk-1.2/` as the working directory.
The command uses [Default debug output path](../../../mkcore/config.mk).
The build command below extracts the examples into the temporary directory. Runs from memory without window manager and screen device.
The example omits the cover and child to isolate the two call counts. The Draw callback reads widget state and draws only within `damage`. A separate `PanelPainter` object records the paint and composite counts.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <appgl.h>
#include <cassert>

struct PanelPainter {
    int paints = 0;
    int copies = 0;

    void draw(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
        if (!target->prepare<AppGl>()) return;
        AppGl& gl = target->gc<AppGl>();
        if (!gl.saveDraw()) return;
        cairo_identity_matrix(gl);
        gl.clip(damage);
        if (target == w->canvas) {
            ++paints;
            cairo_set_source_rgb(gl, 0., 1., 0.);
        } else {
            ++copies;
            const ExRect r = w->calcRect();
            cairo_set_source_surface(gl, AppGl::surface(w->canvas->fbo).get(), r.x, r.y);
        }
        cairo_paint(gl);
        gl.restoreDraw();
    }
};

void background(void*, ExCanvas* target, const ExWgtRes*, const ExRegion* damage) {
    if (!target->prepare<AppGl>()) return;
    AppGl& gl = target->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    cairo_set_source_rgb(gl, 0., 0., 0.);
    cairo_paint(gl);
    gl.restoreDraw();
}

int main() {
    ExWindow window;
    window.init("move", 64, 40);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 1;
    window.drawFunc = ExDrawFunc(background, static_cast<void*>(nullptr));

    PanelPainter painter;
    ExWidget pane;
    const ExRect box(1, 1, 20, 15);
    pane.init(&window, "pane", &box);
    pane.canvas = new ExCanvas;
    if (!pane.canvas->init(&pane)) return 1;
    pane.setFlags(Ex_HasOwnGC);
    pane.setOpaque(true);
    pane.drawFunc = ExDrawFunc(&painter, &PanelPainter::draw);

    ExRegion painted;
    window.render(painted);
    assert(painter.paints == 1 && painter.copies == 1);
    pane.setPos(ExPoint(8, 5));
    window.render(painted);
    assert(painter.paints == 1 && painter.copies == 2);
    assert(painted.contain(1, 1) && painted.contain(27, 19));
    window.render(painted);
    assert(painted.empty() && painter.paints == 1 && painter.copies == 2);
    window.destroy();
}
```

```sh
(
    set -eu
    make -j4 -C libex2/target-ar CONF_X11=n RELEASE_BUILD=n
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/en/02_ExRender_OwnGC_Analysis.md > "$work/own-gc.cpp"
    g++ -std=c++17 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp "$work/own-gc.cpp" out/dbg/libex2_fb0_x64.a \
        $(pkg-config --cflags --libs cairo libpng freetype2 libjpeg fontconfig pixman-1) \
        -lz -lpthread -lm -o "$work/own-gc"
    "$work/own-gc"
    rm "$work/own-gc.cpp" "$work/own-gc"
    rmdir "$work"
)
```

If you pass the test, it quits without an output. This test uses `assert`. Omit `-DNDEBUG`.

| Immediately after rendering | Cumulative `paints` | Cumulative `copies` | Results to observe |
| --- | ---: | ---: | --- |
| First frame | 1 | 1 | Draw a green panel and composite it onto `ExWindow`. |
| `(1, 1)` to `(8, 5)` | 1 | 2 | Both the previous top left and the new bottom right are included in `painted`. |
| Call once again without changing | 1 | 2 | `painted` is empty. |

This example has no cover. The old and new panel positions overlap by `13 × 11` pixels, so the `painted` region of `ExWindow`
covers `300 + 300 − 143 = 457` pixels. The renderer restores 157 background pixels at the old position and composites 300 pixels
at the new position. It redraws no pixels on the private canvas.
`render(painted)` copies the window `update` just before drawing, so you can separate these three values.

Call `pane.damage()` after moving the panel and before the second `render()`.
This requests a repaint of the contents. Change the last two `painter.paints == 1` checks to `painter.paints == 2`.
The visible panel already has `Ex_Exposed` set, so [damage()](../../../libex2/extk/exwidget.cpp)
calls `setRebuildFlag()` and returns 1.
Calling `damage()` before moving the panel also causes a repaint because `update` still uses the old window coordinates.

---
## 4. When cached pixels can no longer be reused

| Change | Expected Actions and Validation Location |
| --- | --- |
| Move a panel partly outside `ExWindow` and back. | In [exercise()](../../../libex2/exux/tests/render.cpp), moving to `(-6, 0)` clips the six leftmost columns. After moving to `(3, 2)`, the old area covers only 14 columns, so the renderer redraws the entire new `extent`. |
| The child's content changes and panel moves occur on the same frame. | Check `setPos()` after `child.change()` in `exercise()`. If the `update` of the previous coordinates remains, `layer()` replaces the entire new `extent`. |
| Change the contents under Hidden Ancestors and display them again immediately. | If you inherit the ancestral change, `visit()` passes empty `ExBox(0)` to the previous region. The processing order can be checked in [Hide and display the same frame](07_ExRender_ShowHide_OpaqueCaching_Analysis.md#4-changes-within-a-single-frame). |
| Allocation of a larger dedicated canvas fails. | If `resize()` cannot accommodate the new size, [ensureSize()](../../../libex2/extk/excanvas.cpp) releases the buffer owned by the canvas before allocating a replacement. If allocation fails, the renderer discards the frame. The canvas cannot expand an external buffer. |
| Repeat for the translucent panel. | Clear the internal update region first so that it does not continue to mix over existing colors. [testTranslucent()](../../../libex2/exux/tests/render.cpp) checks the color of the same boundary pixel across three frames. |

[testResizeRetry()](../../../libex2/exux/tests/render.cpp) forces allocation to fail when the width grows to 22 pixels.
The test checks the failure result of `render()` and the empty `painted` region. Repeated failures keep `Ex_Rebuild` set.
Once space is available, `layer()` retries on the next culling pass without a separate `damage()` request.
The test also covers the private canvas of a nested child.

---
## 5. When to use a dedicated canvas

- **A complex panel that only changes position** is a good candidate. Run the same input with direct drawing and with a dedicated canvas.
  Record the internal draw count, composited area, `window.render(painted)` time, and pixel buffer size.
  Compare movement alone with movement plus a color change in the [performance example](03_ExRender_Performance_Guide.md#51-measurements-for-the-current-implementation).
- **A panel that changes size and contents every frame** incurs the cost of clearing and redrawing its image as well as compositing it onto the parent.
  Check the [memory calculations and comparison conditions](04_ExRender_Visual_Analysis.md#5-buffer-size-and-measurement-scope) first.
- For **images produced on a separate thread**, consider [ExSurface](../../refdoc/en/api/ExSurface.md).
  The [implementation](../../../libex2/exux/exsurface.cpp) swaps three buffers. The worker writes to `back`, `middle` holds the latest completed frame or a spare buffer,
  and the GUI reads `front`. The worker fills an image by calling `publish()` on a handle obtained from `producer()`.
  The GUI adopts the latest frame with `present()`. See [RobotWorker in appdemo2](../../../appdemo2/src/view/wgtpages.cpp) and
  the [concurrency tests](../../../libex2/exux/tests/surface.cpp) for usage examples and a test that destroys the widget while the worker is active.

Drawing widgets on a worker thread with two alternating dedicated canvases requires a separate design.
First define the immutable drawing data to pass to the worker and decide who owns the buffers. If the widget changes size or is destroyed
while the worker is drawing, specify when to discard the completed frame. The [core](../../refdoc/en/api/ClassHierarchy.md#libex2) currently renders widgets,
and the [toolkit](../../refdoc/en/api/ClassHierarchy.md#libexux) delivers completed frames.
