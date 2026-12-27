# A visual guide to damage regions in ExRender

[한국어](../04_ExRender_Visual_Analysis.md)

[Development notes](README.md) · [Dedicated canvases](02_ExRender_OwnGC_Analysis.md) · [Visibility and occlusion](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) · [ExRender API](../../refdoc/en/api/ExRender.md)

Moving the green panel down and to the right updates **219 pixels in `ExWindow`. Only 186 of them change color.**
Drawing directly onto `ExWindow` and using a dedicated canvas produce the same update region. The number of panel background draws differs.
Direct drawing repaints the background once more. Reusing the image saved in the dedicated canvas skips that step.
Follow [Scene in the regression test](../../../libextk/tests/render.cpp) to see why.

---
## 1. Four colors in the initial frame

![Enlarged top-left corner of a 64 × 40 `ExWindow`. Both approaches produce the same black background, green panel, blue child, and red overlay.](img/04-01-render-canvas-path.svg)

[View original](img/04-01-render-canvas-path.svg)

The `ExWindow` measures 64 × 40 pixels. The diagram enlarges the area containing the widgets and adjusts brightness to make the colors easier to distinguish.
[ExRect](../../../libex2/exgeomet.h) specifies `(x, y, width, height)` relative to the parent.
Window coordinates in the table use `ExBox(left, top, right, bottom)`, excluding the right and bottom edges.

| Screen element | Parent-relative `ExRect` | Window-relative `ExBox` | Result |
| --- | --- | --- | --- |
| Black `ExWindow` object `window` | `(0, 0, 64, 40)` | `(0, 0, 64, 40)` | The background is visible wherever no other widget covers it. |
| Green panel `pane` | `(1, 1, 20, 15)` | `(1, 1, 21, 16)` | First child attached to `ExWindow`. |
| Blue child `child` | `(2, 2, 6, 6)` | `(3, 3, 9, 9)` | Add the panel's origin `(1, 1)`. |
| Red overlay `cover` | `(11, 6, 20, 15)` | `(11, 6, 31, 21)` | Attached later to the same parent, it covers the lower-right part of the panel. |

[Occlusion calculations](../../../libex2/exrender.cpp) start at `getChildTail()` and follow previous siblings.
The renderer encounters the overlay first and uses its opaque region to compute the visible portion of the panel behind it.
Drawing starts with the parent background, then visits children from `getChildHead()` in sibling order.
The renderer thus computes the area hidden by the overlay first and draws the overlay last.

---
## 2. Comparing the three clips

![Compares 164 pixels background, dedicated canvas, 264 pixels background, 200 pixels to synthesize with parents, painted directly in a 20×15 panel.](img/04-02-render-clip-areas.svg)

[View original](img/04-02-render-clip-areas.svg)

The first frame is updated throughout `ExWindow`, so you can immediately compare the area of the clip you receive from each callback.
The panel is 300 pixels, and the opaque child 36 pixels and the cover 100 pixels do not overlap with each other.

| [Scene Configuration](../../../libextk/tests/render.cpp) | The value that determines the clip | First frame panel callback |
| --- | --- | --- |
| `Scene(false)` | `ExWindow` to `visualRgn` | Draws a green background on 164 pixels minus both the child and the cover. |
| Internal drawing of `Scene(true)` | `visualRgn` computed from a panel-only canvas | Draws a green background on the 264 pixels minus the inner child. The child then fills in 36 pixels. |
| Parental synthesis of `Scene(true)` | [ExCanvas::copyRgn](../../../libex2/excanvas.h) | Get 200 pixels minus the outer cover only. This includes the blue child 36 pixels. |

Previous implementations used `visualRgn` both when drawing inside the panel and when composing in `ExWindow`.
`8eb306e` to [`Culling4ST::layer()`](../../../libex2/exrender.cpp) first store the outer cover minus the area to `copyRgn`,
The screen inside the panel has been changed to calculate separately. Compare the two window coordinates.

- **`(4, 4)`** is in the blue child. When you paint the panel background, you must include it in the `ExWindow` to see the blue color.
- **`(12, 7)`** is under the red cover. If you draw the green on a dedicated canvas, you can get that pixel right when you send the panel forward with `pane.toFront()`.

[`Drawing4ST::drawWidget()`](../../../libex2/exrender.cpp) and **Current `update` of destination canvas** each time
Crossing. The table above shows the clip area of the first frame. If the next frame does not have a pixel to update, the drawing callback is not called.
To check the actual clip, see whether [Panel::draw()](../../../libextk/tests/render.cpp) to `target == canvas`
Let's look at `damage->boxes`. `visualRgn` is a visible area managed by the widget.

---
## 3. Changing one thing at a time

![100 pixels when changing the sibling order, 200 pixels when hiding panel, 219 pixels when moving panel is updated.](img/04-03-render-frame-damage.svg)

[View original](img/04-03-render-frame-damage.svg)

Each operation starts on the first screen where the red cover is above. [`render(painted)`](../../../libex2/exwindow.cpp) Yellow
The update range recorded in output argument `painted`. It also includes pixel repainted in the same color.

1. **Bring to front.** Calling `pane.toFront()` changes the stacking order only in `ExBox(11, 6, 21, 16)`,
   where the two siblings overlap. The region measures 10 × 10 pixels, a total of 100.
2. **Hide.** After `pane.setVisible(false)`, the overlay still covers 100 of the panel's 300 pixels.
   The child disappears too, so the renderer restores 200 pixels, including the blue area.
3. **Move.** After `pane.setPos(ExPoint(8, 5))`, the renderer considers the union of the old and new positions.
   Their intersection covers `13 × 11 = 143` pixels. The union covers 457 pixels, of which `17 × 14 = 238` lie under the overlay.
   The update therefore covers `457 − 238 = 219` pixels.

`painted.extent` is the bounding box around the disjoint rectangles. In the movement example, it covers
`27 × 19 = 513` pixels. To obtain the actual updated area, sum the rectangles in [ExRegion](../../../libex2/exregion.h) as follows.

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
| [Reordering siblings](../../../libex2/exwidget.cpp) | Detaching and reattaching the panel added all 300 pixels of its old position to the update list. | Within the same parent, `unlinkParent()` collects only the intersections with siblings the widget passes. This scene updates 100 pixels. |
| [Restore as Moved](../../../libex2/exrender.cpp) | After `stackExpose()` assembled the combined 457 pixels of the two locations, `stackOpaque()` calculated the drawing region. | `visit()` loops from the front and turns on the opaque area that has already been identified. There are 219 pixels under the cover, with the exception of 238 pixels. |
| [Linux output of the app](../../../appdemo2/src/lcdout.cpp) | `LcdOut::onFlush()` specified a copy range for the remaining `update.extent` after rendering. In the move example, it is 513 pixels. | Use the squares received by `render(painted)` as clips. In this example, the total is 219 pixels. |

The memory canvas for Linux x86-64, GCC 14.2.0, and fb0 debug configurations have identified two paths.
In the temporary build of `0c60d2c`, we added each rectangular region of `update` before drawing immediately after the calculation of the screen.
If we change the sibling order, we restore it to 300 pixels, then move the panel to 457 pixels, and the outer box to 513 pixels.
In the current code, we have identified 100 pixels when we change the order, and 219 pixels when we move.
The app's output range was calculated based on the clip specified by `LcdOut::onFlush()`. The actual volume of the device must be measured separately.

[`ExRender::render()`](../../../libex2/exrender.cpp) combines the results of the screening calculation with the existing damage region and cuts it to the window boundary.
Copy to `painted` before drawing emptys `update`. Pass [Separate `ExRegion`](../../../libex2/exrender.h),
Make sure you have `painted.empty()` left to print. [`setEmpty()`](../../../libex2/exregion.h)
Only `n_boxes` can be changed to 0, leaving the previous `extent` value.

---
## 4. Reproducing the test scene

The code below shows [render.cpp](../../../libextk/tests/render.cpp) to use `Scene` in the test.
A separate diagnostic program that includes once. `Scene` is defined only inside the test file.
Use `<ex2.h>` as the [Independent examples of dedicated canvases](02_ExRender_OwnGC_Analysis.md#3-standalone-example).

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include "libextk/tests/render.cpp"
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
        const int before = s.pane.draws;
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
                    own, pixels(s.painted), changed, s.pane.draws - before);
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
    make -j4 -C libextk CONF_X11=n RELEASE_BUILD=n test
    make -j4 -C libextk CONF_X11=y RELEASE_BUILD=n test
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/04_ExRender_Visual_Analysis.md > "$work/frame.cpp"
    g++ -std=c++17 -I. -Ilibex2 "$work/frame.cpp" out/dbg/libex2_fb0_x64.a \
        $(pkg-config --cflags --libs cairo libpng freetype2 libjpeg fontconfig pixman-1) \
        -lz -lpthread -lm -o "$work/frame"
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
`paints` is **Panel background drawing count difference** right before and after the movement. Parental unity does not count.
`own=1` also restores the window background 157 pixels from the previous position and composites the panel 62 pixels from the new position.
`Scene::check()` calculates the expected color separately based on the widget geometry and order,
Checks whether the window canvas matches the mock screen that only copied the pixel in `painted`.

There are also two boundary cases in [`testRender()`](../../../libextk/tests/render.cpp).
If you move the cover to `(1, 1)`, completely cover the panel and hide the panel, `painted` must be empty.
On the other hand, if you hide the cover up and remove it to `detachParent()` on the same frame, you will not be able to visit the cover on the next circuit.
At this time [`vanish()`](../../../libex2/exwidget.cpp) informs parents of the previous area of the cover before separation and restores the black background.

---
## 5. Buffer size and measurement scope

[ExCanvas::createMemGC()](../../../libex2/excanvas.cpp) creates an ARGB32 image surface.
The pixel buffer occupies `gc.bpl × gc.height` bytes. In the test scene below, each row occupies four bytes per pixel.
The calculation excludes Cairo objects, region lists, allocator metadata, and the device's output buffer.

| Configuration | Pixel buffers | Total |
| --- | --- | ---: |
| `Scene(false)` | `ExWindow` at `64 × 40 × 4` | 10,240 bytes |
| `Scene(true)` | `ExWindow` plus the panel at `20 × 15 × 4` | 11,440 bytes |
| `Scene(true, true)` | `ExWindow`, the panel, and the child at `6 × 6 × 4` | 11,584 bytes |

The same calculation applies to larger windows. A 2,560 × 1,440 ARGB32 `ExWindow` with no row padding occupies `14,745,600` bytes,
or about 14.06 MiB. Adding a dedicated canvas leaves the `ExWindow` pixel buffer in place.

For performance comparisons in a real app, record the following conditions.

- On the same board with the same build settings and output resolution, test idle frames, moves, content changes, and resizes separately.
  In [exercise()](../../../libextk/tests/render.cpp), a random seed of 42 drives three operations per frame for 300 frames.
  Under the same build environment, both drawing paths receive the same inputs.
- Record the clip area and call count per callback, `painted.n_boxes`, and the sum of the rectangle areas.
  Time [ExWindow::render(painted)](../../refdoc/en/api/ExWindow.md#render) separately for initial allocation and steady-state operation after warm-up.
  Report the sample count, median, 95th percentile, and time unit. Measure `Scene::check()`, including pixel verification, separately.
- After `render(painted)`, [LcdOut::onFlush() in appdemo2](../../../appdemo2/src/lcdout.cpp) clips the output region
  and copies it to the device. On fb0, it rotates both the clip and the image. Report timings that include [display output](../../extk.api/intro/en/appdemo2-06.md)
  separately from in-memory rendering. These results alone cannot predict the frame rate on the target board.
