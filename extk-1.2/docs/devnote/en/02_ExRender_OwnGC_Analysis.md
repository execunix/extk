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
The Cairo build creates an `ExCanvas` when laying out the first panel and calls `resize()` if it needs more space. The EXGL build allocates the maximum size at initialization and adjusts the panel within that space during layout.
The [standalone example](#3-standalone-example) below starts with `init(&pane)` because the size is known in advance.

1. Size the panel after attaching it to the parent, then initialize its dedicated `ExCanvas`. `init(&pane)` uses the current size of `area`.
2. Give the panel's `drawFunc` two paths, **drawing its own background and compositing onto the parent**.
   If `w->canvas` exists and differs from the callback target, paint the completed surface onto the parent.
   If the panel has no dedicated canvas or the target is its own canvas, draw the panel itself.
3. Set the clip with `ExCairo cr(target, damage)`. The [ExCairo constructor](../../../libex2/excairo.cpp) translates by the negative
   of the target canvas's `origin`. Position the surface at the window coordinates returned by [calcRect()](../../../libex2/exwidget.cpp).
   This also works for nested panels. Subtracting the parent's position again would apply the offset twice.

Setting `Ex_HasOwnGC` alone allocates no buffer. The [ExWgtRes destructor](../../../libex2/exwidget.cpp)
deletes `canvas`. Never assign the parent's canvas to the child's `canvas` or store the address of a local object there.
If your child's dedicated canvas is finished with no synthetic callback in its own widget, it won't appear on the parent screen.
Look at the order you want to check when a picture falls out of [Application and Diagnosis Guide](05_ExRender_Advanced_Guide.md).

---
## 2. Which operations can a move skip?

[ExWindow::render()](../../../libex2/exwindow.cpp) passes windows canvas and root to [ExRender::render()](../../../libex2/exrender.cpp).
[The renderer declaration](../../../libex2/exrender.h)'s `render4MT()` is a compatible entry point and calls the same `render()`.
The widget tree navigation and drawing callback runs on a GUI thread.

In `0c60d2c`, if the `update` of the dedicated canvas is empty, it skipped the internal drawing.
Back then, we used the same `visualRgn` for panel background and parent synthesis.
`8eb306e` [ExCanvas::copyRgn](../../../libex2/excanvas.h) **The extent to which the completed panel will be synthesized to the parent**
Calculate separately, and check in [layer()](../../../libex2/exrender.cpp) to see if you can fill a new area with the old pixel after the move.

| Step | Terms to check in code | Effects on dedicated canvas |
| --- | --- | --- |
| Move request | [setPos()](../../../libex2/exwidget.cpp) returns immediately if there are parents and the relative position and the calculated origin are all equal. | If the mobile panel is showing and `Ex_Exposed` is off, request `Ex_Rebuild` from the parent canvas and set `Ex_Exposed` on the panel. The panel itself does not set the `Ex_Rebuild` by movement alone. |
| Calculation of Screening of `ExWindow` | If `ExWindow`'s `Ex_Rebuild` is on, `Culling4ST::startCull()` will run. | Find where `visit()` will restore the front opaque widget in the previous and new regions. |
| Dedicated canvases Bound | `visit()` calls `layer()` from a panel that has `Ex_HasOwnGC` and currently has a different canvas than the target. | `copyRgn` is the area of the panel minus the outer covering in `extent`. The inner screen is calculated as a separate `opaqueAcc`, which also stores the child pixel behind the outer cover. |
| Reuse Decisions | Move the old `extent` by the origin to compare it to the new `extent`. | If the previous area you moved contains a new area and does not have its own recalculation request and pending update, the panel surface will be left blank. |
| Drawing And Composite | If `ExWindow` has an area to renew, `Drawing4ST::drawRecurs()` checks the `update` of the child canvas. | If there is an update, just delete that part and draw it back to `CR_OPERATOR_CLEAR`. In parents, only the `copyRgn` and the `update` overlap. |

### 2.1. Did the panel or the overlay move?

[Regression test scene (true)](../../../libextk/tests/render.cpp) to `extent` of the panel is 300 pixels.
The opaque child 36 pixels falls out of the `visualRgn` in the panel background, and the 100 pixels under the outer cover falls out of `copyRgn`.
200 pixels synthesized by parents include 36 pixels drawn by children.
Compare the three areas in [Calculation of pixels per clip](04_ExRender_Visual_Analysis.md#2-comparing-the-three-clips).

| Change one thing from the first screen | Calculated area inside | Areas to be synthesized for parents |
| --- | --- | --- |
| Move the panel to `(8, 5)`. | `local.contents()` recalculates the child's origin and blur. You can use an existing pixel to omit internal drawing. | Remove the `17 × 14`pixel from the cover and synthesize 62 pixels. |
| Move the cover to `(48, 3)`. | If the `Ex_Rebuild` on the panel is off and the surface is valid, omit internal navigation and use the existing `gc->opaque`. | `copyRgn` is increased to 300 pixels. Of these, only 100 pixels overlapping the parent's `update` are newly synthesized. |
| Only children are moved inside the panel. | Combine the `local.exposeAcc` with the internal `update` and cut it into the `extent` of the panel. | Only parts of the area that are created by child movement in `copyRgn` are added to the parent's restore area. |

The third case can be checked across two frames. Move the child to the panel standard `(10, 5)` once and
Move to `(11, 5)` again. Both positions are behind the cover, so window `painted` on the second frame is empty.
[render()](../../../libex2/exrender.cpp) does not go into the drawing, but into the `update` of the canvas
The `7 × 6` Pixel remains. Later, when the cover is moved to draw `ExWindow`, it is processed from the internal update and synthesized to the parent.

---
## 3. Standalone example

Open the shell on the Linux x86-64 host that has not enabled the SDK and use `extk-1.2/` as the working directory.
The command uses [Default debug output path](../../../mkcore/config.mk).
The build command below extracts the examples into the temporary directory. Runs from memory without window manager and screen device.
We have omitted the outer cover and child to make it easier to count how many calls callbacks are made in both paths.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <ex2.h>
#include <cassert>

struct Panel : ExWidget {
    int paints = 0;
    int copies = 0;

    void draw(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
        ExCairo cr(target, damage);
        if (target == canvas) {
            ++paints;
            cr_set_source_rgb(cr, 0., 1., 0.);
        } else {
            ++copies;
            const ExRect r = w->calcRect();
            cr_set_source_surface(cr, canvas->gc.crs, r.x, r.y);
        }
        cr_paint(cr);
    }
};

void background(void*, ExCanvas* target, const ExWgtRes*, const ExRegion* damage) {
    ExCairo cr(target, damage);
    cr_set_source_rgb(cr, 0., 0., 0.);
    cr_paint(cr);
}

int main() {
    ExWindow window;
    window.init("move", 64, 40);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 1;
    window.drawFunc = ExDrawFunc(background, static_cast<void*>(nullptr));

    Panel pane;
    const ExRect box(1, 1, 20, 15);
    pane.init(&window, "pane", &box);
    pane.canvas = new ExCanvas;
    if (!pane.canvas->init(&pane)) return 1;
    pane.setFlags(Ex_HasOwnGC);
    pane.setOpaque(true);
    pane.drawFunc = ExDrawFunc(&pane, &Panel::draw);

    ExRegion painted;
    window.render(painted);
    assert(pane.paints == 1 && pane.copies == 1);
    pane.setPos(ExPoint(8, 5));
    window.render(painted);
    assert(pane.paints == 1 && pane.copies == 2);
    assert(painted.contain(1, 1) && painted.contain(27, 19));
    window.render(painted);
    assert(painted.empty() && pane.paints == 1 && pane.copies == 2);
    window.destroy();
}
```

```sh
(
    set -eu
    make -j4 -C libex2/target-ar CONF_X11=n RENDERER=cairo RELEASE_BUILD=n
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/02_ExRender_OwnGC_Analysis.md > "$work/own-gc.cpp"
    g++ -std=c++17 -Ilibex2 "$work/own-gc.cpp" out/dbg/libex2_fb0_x64.a \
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
| The first frame | 1 | 1 | Create a green panel and synthesize it in `ExWindow`. |
| `(1, 1)` to `(8, 5)` | 1 | 2 | Both the previous top left and the new bottom right are included in `painted`. |
| Call once again without changing | 1 | 2 | `painted` is empty. |

There is no cover in this example. Since the panels before and after the movement overlap by `13 × 11`pixel, `ExWindow`'s `painted`
It's `300 + 300 − 143 = 457`pixel. Of these, 157 pixels restores the background of the previous position and 300 pixels
Combine the panels. The re-drawn pixel in a dedicated canvas is 0.
`render(painted)` copies the window `update` just before drawing, so you can separate these three values.

Just call `pane.damage()` in front of the second `render()`.
The number of internal drawing is also equal to 2. The two `paints == 1` tests are
Switch to `paints == 2`. The [damage()](../../../libex2/exwidget.cpp) is on the display panel
`Ex_Exposed` is set to call `setRebuildFlag()` and return 1.
Conversely, if you first call `damage()` and move the panel, `update` remains in the previous window coordinates to redraw it.

---
## 4. When cached pixels can no longer be reused

| Change | Expected Actions and Validation Location |
| --- | --- |
| `ExWindow` is out and back. | In [exercise()](../../../libextk/tests/render.cpp)'s `(-6, 0)`, the left column is cut. If you move to `(3, 2)`, the previous area can only fill 14 columns, redrawing the entire new `extent`. |
| The child's content changes and panel moves occur on the same frame. | Check `setPos()` after `child.change()` in `exercise()`. If the `update` of the previous coordinates remains, `layer()` replaces the entire new `extent`. |
| Change the contents under Hidden Ancestors and display them again immediately. | If you inherit the ancestral change, `visit()` passes empty `ExBox(0)` to the previous region. The processing order can be checked in [Hide and display the same frame](07_ExRender_ShowHide_OpaqueCaching_Analysis.md#4-changes-within-a-single-frame). |
| The canvas size change in Cairo build fails. | [resize()](../../../libex2/excanvas.cpp) releases the existing surface first. `layer()` emptys `copyRgn`, `update`, and `opaque`, and skips panels without `cr` in drawing. |
| Repeat for the translucent panel. | Clear the internal update region first so that it does not continue to mix over existing colors. [testTranslucent()](../../../libextk/tests/render.cpp) checks the color of the same boundary pixel across three frames. |

In [testResizeRetry()](../../../libextk/tests/render.cpp), when you increase the width to 22 pixels, the allocation fails.
`pane.damage()` requests recovery. [addUpdateRegion()](../../../libex2/exwidget.cpp) without `cr`
If you meet a dedicated canvas and call `resetArea()`, then in the next dimming calculation, `layer()` will try the assignment again.
If you repeat only `render()` without any changes after failure, `ExWindow`'s `Ex_Rebuild` is turned off and will not enter this path.

---
## 5. When to use a dedicated canvas

- **A complex panel that only changes position** is a good candidate. Run the same input with direct drawing and with a dedicated canvas.
  Record the internal draw count, composited area, `window.render(painted)` time, and pixel buffer size.
  Compare movement alone with movement plus a color change in the [performance example](03_ExRender_Performance_Guide.md#51-measurements-for-the-current-implementation).
- **A panel that changes size and contents every frame** incurs the cost of clearing and redrawing its image as well as compositing it onto the parent.
  Check the [memory calculations and comparison conditions](04_ExRender_Visual_Analysis.md#5-buffer-size-and-measurement-scope) first.
- For **images produced on a separate thread**, consider [EtSurface](../../refdoc/en/api/EtSurface.md).
  The [implementation](../../../libextk/etsurface.cpp) swaps three buffers. The worker writes to `back`, `middle` holds the latest completed frame or a spare buffer,
  and the GUI reads `front`. The worker fills an image by calling `publish()` on a handle obtained from `producer()`.
  The GUI adopts the latest frame with `present()`. See [RobotWorker in appdemo2](../../../appdemo2/src/view/wgtpages.cpp) and
  the [concurrency tests](../../../libextk/tests/surface.cpp) for usage examples and a test that destroys the widget while the worker is active.

Drawing widgets on a worker thread with two alternating dedicated canvases requires a separate design.
First define the immutable drawing data passed to the worker, buffer ownership, and when to discard a completed frame
if the widget changes size or is destroyed while work is in progress. The [core](../../refdoc/en/api/ClassHierarchy.md#libex2) currently renders widgets,
and the [toolkit](../../refdoc/en/api/ClassHierarchy.md#libextk) delivers completed frames.
