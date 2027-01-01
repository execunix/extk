# A visual guide to damage regions in ExRender

[한국어](../04_ExRender_Visual_Analysis.md)

[Development notes](README.md) · [Dedicated canvases](02_ExRender_OwnGC_Analysis.md) · [Visibility and occlusion](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) · [ExRender API](../../refdoc/en/api/ExRender.md) · [Note 22 · Integrated design](22_Integrated_Design.md)

Moving the green panel down and to the right updates **219 pixels in `ExWindow`. Only 186 of them change color.**
Drawing directly onto `ExWindow` and using a dedicated canvas produce the same update region. The number of panel background draws differs.
Direct drawing repaints the background once more. Reusing the image saved in the dedicated canvas skips that step.
Follow [Scene in the regression test](../../../libex2/exux/tests/render.cpp) to see why.

---
## 1. Four colors in the initial frame

![Enlarged top-left corner of a 64 × 40 `ExWindow`. Both approaches produce the same black background, green panel, blue child, and red overlay.](img/04-01-render-canvas-path.svg)

[View original](img/04-01-render-canvas-path.svg)

The `ExWindow` measures 64 × 40 pixels. The diagram enlarges the area containing the widgets and adjusts brightness to make the colors easier to distinguish.
[ExRect](../../../libex2/extk/exgeomet.h) specifies `(x, y, width, height)` relative to the parent.
Window coordinates in the table use `ExBox(left, top, right, bottom)`, excluding the right and bottom edges.

| Screen element | Parent-relative `ExRect` | Window-relative `ExBox` | Result |
| --- | --- | --- | --- |
| Black `ExWindow` object `window` | `(0, 0, 64, 40)` | `(0, 0, 64, 40)` | The background is visible wherever no other widget covers it. |
| Green panel `pane` | `(1, 1, 20, 15)` | `(1, 1, 21, 16)` | First child attached to `ExWindow`. |
| Blue child `child` | `(2, 2, 6, 6)` | `(3, 3, 9, 9)` | Add the panel's origin `(1, 1)`. |
| Red overlay `cover` | `(11, 6, 20, 15)` | `(11, 6, 31, 21)` | Attached later to the same parent, it covers the lower-right part of the panel. |

[Occlusion calculations](../../../libex2/extk/exrender.cpp) start at `getChildTail()` and follow previous siblings.
The renderer encounters the overlay first and uses its opaque region to compute the visible portion of the panel behind it.
Drawing starts with the parent background, then visits children from `getChildHead()` in sibling order.
The renderer thus computes the area hidden by the overlay first and draws the overlay last.

---
## 2. Comparing the three clips

![In a 20 × 15 panel, direct drawing fills 164 background pixels. A dedicated canvas fills 264 background pixels and composites 200 pixels onto the parent.](img/04-02-render-clip-areas.svg)

[View original](img/04-02-render-clip-areas.svg)

The first frame updates the entire `ExWindow`, so you can compare the clip areas passed to the callbacks directly.
Of the panel’s 300 pixels, the opaque child covers 36 and the overlay covers another 100. The two areas do not overlap.

| [Scene configuration](../../../libex2/exux/tests/render.cpp) | What determines the clip | Panel callback on the first frame |
| --- | --- | --- |
| `Scene(false)` | `visualRgn` computed in `ExWindow` | Draws the green background on the 164 pixels left after excluding the child and the overlay. |
| Drawing inside `Scene(true)` | `visualRgn` computed on the panel’s dedicated canvas | Draws the green background on the 264 pixels outside the child. The child then fills the remaining 36 pixels. |
| Compositing onto the parent in `Scene(true)` | [ExCanvas::copyRgn](../../../libex2/extk/excanvas.h) | Excluding only the external overlay leaves 200 pixels, including all 36 pixels of the blue child. |

Previous implementations used `visualRgn` both when drawing inside the panel and when composing in `ExWindow`.
`8eb306e` to [`Culling4ST::layer()`](../../../libex2/extk/exrender.cpp) first store the outer cover minus the area to `copyRgn`,
The screen inside the panel has been changed to calculate separately. Compare the two window coordinates.

- **`(4, 4)`** lies inside the blue child. Exclude this pixel when painting the panel background and include it when compositing onto `ExWindow` so the child stays blue.
- **`(12, 7)`** lies under the red cover. With the green pixel already drawn on the dedicated canvas, the renderer can reuse it as soon as `pane.toFront()` brings the panel forward.

[`Drawing4ST::drawWidget()`](../../../libex2/extk/exrender.cpp) always intersects that clip with the **destination canvas’s current `update` region**.
The table shows the clip area for the first frame. If the next frame has no pixels to update, the renderer skips the draw callback.
To inspect the clip in [Panel::draw()](../../../libex2/exux/tests/render.cpp), check whether `target == canvas` holds and
examine `damage->boxes`. The widget tracks its visible region in `visualRgn`.

---
## 3. Changing one thing at a time

![100 pixels when changing the sibling order, 200 pixels when hiding panel, 219 pixels when moving panel is updated.](img/04-03-render-frame-damage.svg)

[View original](img/04-03-render-frame-damage.svg)

Each operation starts on the first screen where the red cover is above. [`render(painted)`](../../../libex2/extk/exwindow.cpp) Yellow
The update range recorded in output argument `painted`. It also includes pixel repainted in the same color.

1. **Bring to front.** Calling `pane.toFront()` changes the stacking order only in `ExBox(11, 6, 21, 16)`,
   where the two siblings overlap. The region measures 10 × 10 pixels, a total of 100.
2. **Hide.** After `pane.setVisible(false)`, the overlay still covers 100 of the panel's 300 pixels.
   The child disappears too, so the renderer restores 200 pixels, including the blue area.
3. **Move.** After `pane.setPos(ExPoint(8, 5))`, the renderer considers the union of the old and new positions.
   Their intersection covers `13 × 11 = 143` pixels. The union covers 457 pixels, of which `17 × 14 = 238` lie under the overlay.
   The update therefore covers `457 − 238 = 219` pixels.

`painted.extent` is the bounding box around the disjoint rectangles. In the movement example, it covers
`27 × 19 = 513` pixels. To obtain the actual updated area, sum the rectangles in [ExRegion](../../../libex2/extk/exregion.h) as follows.

| Row range | Column range | Pixels |
| --- | --- | ---: |
| `1 ≤ y < 5` | `1 ≤ x < 21` | 80 |
| `5 ≤ y < 6` | `1 ≤ x < 28` | 27 |
| `6 ≤ y < 16` | `1 ≤ x < 11` | 100 |
| `16 ≤ y < 20` | `8 ≤ x < 11` | 12 |
| Total | | **219** |

### 3.1. Why do 186 pixels change color after the move?

Of the 143 pixels where the old and new positions overlap, 43 lie outside the overlay.
Four of those pixels on the old right edge of the blue child turn green.
The child's new window coordinates are `ExBox(10, 7, 16, 13)`. The six pixels in the one column visible to the left of the overlay turn blue.
The remaining `43 − 4 − 6 = 33` pixels stay green, so `219 − 33 = 186` pixels change color.

### 3.2. Changes to update region calculations and output

The table below shows the difference between `0c60d2c` and `8eb306e` when drawing widgets of the same size and layout directly to `ExWindow`.
Each row is a different processing step. For example, when moving, 457 pixels is the area the renderer will update before the change,
The 513 pixels is the area of the outer box that the app used as the power range at the time.

| Processing steps | Before | After |
| --- | --- | --- |
| [Reordering siblings](../../../libex2/extk/exwidget.cpp) | Detaching and reattaching the panel added all 300 pixels of its old position to the update list. | Within the same parent, `unlinkParent()` collects only the intersections with siblings the widget passes. This scene updates 100 pixels. |
| [Restore as Moved](../../../libex2/extk/exrender.cpp) | After `stackExpose()` assembled the combined 457 pixels of the two locations, `stackOpaque()` calculated the drawing region. | `visit()` loops from the front and turns on the opaque area that has already been identified. There are 219 pixels under the cover, with the exception of 238 pixels. |
| [Linux output of the app](../../../appdemo2/src/lcdout.cpp) | `LcdOut::onFlush()` specified a copy range for the remaining `update.extent` after rendering. In the move example, it is 513 pixels. | Use the squares received by `render(painted)` as clips. In this example, the total is 219 pixels. |

The memory canvas for Linux x86-64, GCC 14.2.0, and fb0 debug configurations have identified two paths.
In the temporary build of `0c60d2c`, we added each rectangular region of `update` before drawing immediately after the calculation of the screen.
If we change the sibling order, we restore it to 300 pixels, then move the panel to 457 pixels, and the outer box to 513 pixels.
In the current code, we have identified 100 pixels when we change the order, and 219 pixels when we move.
The app's output range was calculated based on the clip specified by `LcdOut::onFlush()`. The actual volume of the device must be measured separately.

[`ExRender::render()`](../../../libex2/extk/exrender.cpp) combines the result of occlusion culling with the existing damage region and clips it to the window bounds.
The renderer copies the result to `painted` before drawing clears `update`. Pass a [separate `ExRegion`](../../../libex2/extk/exrender.h).
After a successful frame, check `painted.empty()` to see whether any pixels remain to present.
[setEmpty()](../../../libex2/extk/exregion.h#L130-L132) calls `clear()` to reset the rectangle count, bounds, and overflow flag.

If the update region exceeds caller-supplied storage, [ExRender](../../../libex2/extk/exrender.cpp#L146-L238) replaces `update` with the full widget extent for a private canvas or the full window extent for a window canvas. Check [ExRegion::overflowed()](../../../libex2/extk/exregion.h#L74) for overflow in other regions.

---
## 4. Reproducing the test scene

The diagnostic program below includes [render.cpp](../../../libex2/exux/tests/render.cpp) once so it can use `Scene` outside the test file that defines it.

The test includes `<exux2.h>` from [drawing.h](../../../libex2/exux/tests/exgl/drawing.h) and uses `ExButton` and `ExHost`, so link `libexux` before `libex2`. For an application, use `<extk2.h>` as in the [standalone example](02_ExRender_OwnGC_Analysis.md#3-standalone-example).

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include "libex2/exux/tests/render.cpp"
#include <cstdio>

int pixels(const ExRegion& r) {
    int count = 0;
    for (int i = 0; i < r.n_boxes; ++i) {
        const ExBox& b = r.boxes[i];
        count += b.width() * b.height();
    }
    return count;
}

int main() {
    for (const bool own : {false, true}) {
        Scene s(own);
        s.check();
        if (own) {
            assert(pixels(s.pane.canvas->copyRgn) == 200);
        }
        s.check();
        assert(s.painted.empty());
        s.pane.toFront();
        s.check();
        assert(s.painted.equal(ExRegion(ExBox(11, 6, 21, 16))));
        s.cover.toFront();
        s.check();
        s.pane.setVisible(false);
        s.check();
        assert(pixels(s.painted) == 200);
        s.pane.setVisible(true);
        s.check();
        const auto previous = s.display;
        const int before = s.paneDraws;
        s.pane.setPos(ExPoint(8, 5));
        s.check();
        int changed = 0;
        for (std::size_t i = 0; i < previous.size(); ++i) {
            if (previous[i] != s.display[i]) ++changed;
        }
        const ExBox& bounds = s.painted.extent;
        assert(bounds.width() * bounds.height() == 513);
        assert(pixels(s.painted) == 219 && changed == 186);
        std::printf("own=%d pixels=%d changed=%d paints=%d\n",
                    own, pixels(s.painted), changed, s.paneDraws - before);
    }
}
```

Run on Linux x86-64 host `extk-1.2/`.
Use shell and [Default debug output path](../../../mkcore/config.mk) that have not enabled SDK.
Run a library test of two backends and extract the examples to the temporary directory.
The diagnostic program runs on memory canvas using the static library for fb0.

```sh
(
    set -eu
    make -j4 -C libex2/exux CONF_X11=n RELEASE_BUILD=n test
    make -j4 -C libex2/exux CONF_X11=y RELEASE_BUILD=n test
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/en/04_ExRender_Visual_Analysis.md > "$work/frame.cpp"
    g++ -std=c++17 -I. -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
        "$work/frame.cpp" out/dbg/libexux_fb0_x64.a out/dbg/libex2_fb0_x64.a \
        $(pkg-config --libs libpng libjpeg freetype2 icu-uc) -lpthread -lm -lz -o "$work/frame"
    "$work/frame"
    rm "$work/frame.cpp" "$work/frame"
    rmdir "$work"
)
```

Run the diagnostic program to confirm the next output.

```text
own=0 pixels=219 changed=186 paints=1
own=1 pixels=219 changed=186 paints=0
```

`pixels` is the area of the update range, and `changed` is the number of pixels on the mock screen before and after the move.
`paints` is the **change in the panel background draw count** from just before the move to just after it. It excludes compositing onto the parent.
`own=1` also restores the window background 157 pixels from the previous position and composites the panel 62 pixels from the new position.
`Scene::check()` calculates the expected color separately based on the widget geometry and order,
Checks whether the window canvas matches the mock screen that only copied the pixel in `painted`.

There are also two boundary cases in [`testRender()`](../../../libex2/exux/tests/render.cpp).
If you move the cover to `(1, 1)`, completely cover the panel and hide the panel, `painted` must be empty.
If you also hide the overlay and detach it with `detachParent()` in the same frame, the next traversal cannot visit it.
Before detachment, [`vanish()`](../../../libex2/extk/exwidget.cpp) reports the overlay’s old extent to its parent so the renderer can restore the black background.

---
## 5. Buffer size and measurement scope

[ExCanvas::createMemGC()](../../../libex2/extk/excanvas.cpp#L70-L94) attaches an EXGL drawing context to an `Ex_IMAGE_DIRECT_8888` image.
The pixel buffer occupies `fbo.bpl × fbo.height` bytes. In the test scene below, each row occupies four bytes per pixel.
The calculation excludes EXGL contexts, region lists, allocator metadata, and the device's output buffer.

| Configuration | Pixel buffers | Total |
| --- | --- | ---: |
| `Scene(false)` | `ExWindow` at `64 × 40 × 4` | 10,240 bytes |
| `Scene(true)` | `ExWindow` plus the panel at `20 × 15 × 4` | 11,440 bytes |
| `Scene(true, true)` | `ExWindow`, the panel, and the child at `6 × 6 × 4` | 11,584 bytes |

The same calculation applies to larger windows. A 2,560 × 1,440 ARGB32 `ExWindow` with no row padding occupies `14,745,600` bytes,
or about 14.06 MiB. Adding a dedicated canvas leaves the `ExWindow` pixel buffer in place.

For performance comparisons in a real app, record the following conditions.

- On the same board with the same build settings and output resolution, test idle frames, moves, content changes, and resizes separately.
  In [exercise()](../../../libex2/exux/tests/render.cpp), a random seed of 42 drives three operations per frame for 300 frames.
  Under the same build environment, both drawing paths receive the same inputs.
- Record the clip area and call count per callback, `painted.n_boxes`, and the sum of the rectangle areas.
  Time [ExWindow::render(painted)](../../refdoc/en/api/ExWindow.md#render) separately for initial allocation and steady-state operation after warm-up.
  Report the sample count, median, 95th percentile, and time unit. Measure `Scene::check()`, including pixel verification, separately.
- After `render(painted)`, [LcdOut::onFlush() in appdemo2](../../../appdemo2/src/lcdout.cpp) clips the output region
  and copies it to the device. On fb0, it rotates both the clip and the image. Report timings that include [display output](../../extk.api/intro/en/appdemo2-06.md)
  separately from in-memory rendering. These results alone cannot predict the frame rate on the target board.
