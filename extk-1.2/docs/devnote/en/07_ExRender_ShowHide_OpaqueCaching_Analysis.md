# Showing and hiding widgets and reusing opaque regions

[한국어](../07_ExRender_ShowHide_OpaqueCaching_Analysis.md)

[Development notes](README.md) · [Dedicated canvases](02_ExRender_OwnGC_Analysis.md) · [A visual guide to damage regions](04_ExRender_Visual_Analysis.md) · [ExWidget API](../../refdoc/en/api/ExWidget.md)

Give the opaque overlay in front and the panel behind it the same position and size. Draw the initial frame, then hide only the panel.
`ExWindow` redraws zero pixels. Shift the overlay slightly to one side and repeat. The background replaces only the visible portion of the panel.
Even with the same number of calls to `setVisible(false)`, **the area redrawn depends on the front widget's position and opacity**.

![Update regions after reordering siblings, hiding the panel, and moving it. The middle example updates 200 pixels outside the overlay.](img/04-03-render-frame-damage.svg)

[View original](img/04-03-render-frame-damage.svg)

---
## 1. Hiding a widget and drawing the next frame

In `0c60d2c`, `setVisible(false)` called `vanish()` to add the visible widget's
old `extent` immediately to the update list. Revision `8eb306e` separated input cleanup from background restoration.
If the widget hidden by [setVisible(false)](../../../libex2/extk/exwidget.cpp) remains in the tree,
[Culling4ST::visit()](../../../libex2/extk/exrender.cpp) checks the opaque regions of siblings in front before deciding which pixels to restore.
**Record a widget's old position before detaching it. The next traversal cannot reach a detached widget.**

| When | Widget state | Information needed for the next step |
| --- | --- | --- |
| The app requests the current visibility state. | The call returns immediately if `isFlagVisible()` matches the requested value. | No new layout calculation is requested. |
| The app hides a visible widget. | It calls `releaseInput()` and `setRebuildFlag()`, clears `Ex_Visible` and `visualRgn`, and sets `Ex_Exposed`. | It retains the old `extent`. Once hidden, `isVisible()` returns false and the widget can no longer propagate requests to ancestor canvases. |
| The app shows a hidden widget. | It sets `Ex_Visible` before requesting recalculation. | If an ancestor is hidden, its subtree is recalculated when that ancestor becomes visible. |
| `ExWindow` computes occlusion. | `visit()` checks siblings from front to back. Changes already handled by an ancestor do not add a separate restoration region per child. | For a directly changed widget, combine the old and newly visible regions, then subtract the accumulated `opaqueAcc`. |
| Hiding completes. | `hide()` clears `extent`, `visualRgn`, `Ex_Rebuild`, `Ex_Exposed`, and `Ex_Damaged` throughout the subtree. | The next traversal skips this branch if it is unchanged, its own visibility flag is off, and the old region is empty. |

`hide()` leaves the child’s `Ex_Visible` bit unchanged. When only the parent is hidden, the child’s `isFlagVisible()` may still return true,
but [isVisible()](../../../libex2/extk/exwidget.cpp) checks the ancestors up to the independent `ExWindow` and returns false.
On the other hand, a regular widget that is completely hidden from the previous sibling can be both true and `extent` is valid.
The renderer skips the draw callback because `visualRgn` is empty.

### 1.1. Restoring the old position and requesting updates directly

The two passes in the former `stackExpose()` and `stackOpaque()` implementation have become a single front-to-back traversal by [visit() and contents()](../../../libex2/extk/exrender.cpp).
Check the regions on each canvas in this order.

1. Visit siblings from front to back, starting at `getChildTail()`, and accumulate occlusion in `opaqueAcc`. Unchanged siblings
   retain their previous `extent`. Check siblings outside the restoration region as well, since they can cover other requested updates.
2. Add a restoration region only for a widget with its own `Ex_Exposed` flag and no inherited change from an ancestor.
   Use the old `extent` when hiding, the new `extent` when showing, or their union when moving. Subtract `opaqueAcc`.
   If a widget hides and reappears without an intervening render, its old region from the last frame remains available.
3. `startCull()` merges the resulting `exposeAcc` into the existing `canvas->update`.
   Before drawing, [render(painted)](../../../libex2/extk/exwindow.cpp) clips the result to the window bounds and copies it to `painted`.

**Pending updates remain even when you hide a fully covered panel.** In the example below, immediately before hiding the panel for the first time,
add `pane.damage(ExBox(2, 2, 3, 3))` and change the first assertion to `painted.equal(ExRegion(ExBox(2, 2, 3, 3)))`.
The renderer redraws the red cover at the single pixel requested by [damage(const ExBox&)](../../../libex2/extk/exwidget.cpp).
`pane.damage()` without arguments does not add updates because `visualRgn` is empty in this scene.

---
## 2. Which areas qualify as opaque?

[calcOpaque()](../../../libex2/extk/exwidget.cpp) first subtract the opaque area from `extent`
Find the widget's `visualRgn`. Then you decide how much to cover the back widget.

| Drawing condition | Area the renderer can skip behind the widget |
| --- | --- |
| The widget has no `drawFunc`. | The widget contributes no opaque region of its own. |
| The widget has a `drawFunc` and calls `setOpaque(true)`. | The entire current `extent` clipped to the parent is opaque. Use this setting only if every draw covers all pixels, including corners and borders. |
| `Ex_Opaque` is clear and `setOpaqueRegion()` specifies a region. | Translate `extent` to widget-local coordinates, intersect it with the specified region, and translate the result back to window coordinates before accumulating it. |
| Neither declaration is present. | The renderer preserves the pixels behind the widget so that translucent colors can blend with the background. |

**Call `setOpaque(false)` when switching from a fully opaque widget to a partial opaque region.**
[setOpaqueRegion()](../../../libex2/extk/exwidget.cpp) leaves the full-opacity flag unchanged. Likewise, `setOpaque(false)`
leaves any existing partial region intact. To clear it, call `setOpaqueRegion(ExRegion())`.
Each function sets `Ex_Exposed` and requests recalculation only when its value changes.
If only the drawing color changes and both values stay the same, call `damage()` separately.

- [appdemo2 setPaneOpaque()](../../../appdemo2/src/view/drawing.cpp) has a positive radius.
  Combine horizontal and vertical rectangles to exclude the four corners. Whether the color is translucent or the radius is width or height
  Over half of it, you register an empty area.
  [Handle theme changes](../../../appdemo2/src/view/wndmain.cpp) also recalculates the area based on the new color.
- [ExBasic::updateOpaque()](../../../libex2/exux/exbasic.cpp) treats a widget as fully opaque if its background alpha is `0xFF` and its radius is 0.
  The rule excludes `ExXmlButton`.
- The panels of [testTranslucent()](../../../libex2/exux/tests/render.cpp) are from `ExWindow` to `(1, 1)`.
  The local `ExBox(2, 2, 18, 13)` starts at `(3, 3)` in `ExWindow` coordinates.
  On a black background, `(2, 2)` is translucent red `0xff800000` and `(3, 3)` is opaque green `0xff00ff00`.
  Both values should stay the same after three redraws.

---
## 3. Standalone example

The example below compares a completely obscured case to a partially obscured case in `ExWindow`.
Since the two widgets are attached to the same parent in order, the `cover` attached later is placed above.
The build command extracts the examples to the temporary directory. The shell that has not enabled the SDK on the Linux x86-64 host and
[Default debug output path](../../../mkcore/config.mk) is used.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <appgl.h>
#include <cassert>

void fill(void*, ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    cairo_set_source_rgb(gl, w->value == 2, w->value == 1, 0.);
    cairo_paint(gl);
    gl.restoreDraw();
}

int main() {
    ExWindow window;
    window.init("cover", 64, 40);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 1;
    window.drawFunc = ExDrawFunc(fill, static_cast<void*>(nullptr));
    window.setOpaque(true);

    ExWidget pane, cover;
    const ExRect box(1, 1, 20, 15);
    pane.init(&window, "pane", &box);
    cover.init(&window, "cover", &box);
    pane.value = 1;
    cover.value = 2;
    pane.drawFunc = ExDrawFunc(fill, static_cast<void*>(nullptr));
    cover.drawFunc = ExDrawFunc(fill, static_cast<void*>(nullptr));
    pane.setOpaque(true);
    cover.setOpaque(true);

    ExRegion painted;
    window.render(painted);
    pane.setVisible(false);
    window.render(painted);
    assert(painted.empty());

    pane.setVisible(true);
    cover.setPos(ExPoint(11, 6));
    window.render(painted);
    pane.setVisible(false);
    window.render(painted);
    ExRegion expected(ExBox(1, 1, 21, 16));
    expected.subtract(ExRegion(ExBox(11, 6, 21, 16)));
    assert(painted.equal(expected));
    assert(painted.contain(10, 6) && !painted.contain(11, 6));
    window.destroy();
}
```

Run the following command in `extk-1.2/`: You don't need a star screen device.

```sh
(
    set -eu
    make -j4 -C libex2/target-ar CONF_X11=n RELEASE_BUILD=n
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/en/07_ExRender_ShowHide_OpaqueCaching_Analysis.md > "$work/hide-pane.cpp"
    g++ -std=c++17 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp "$work/hide-pane.cpp" out/dbg/libex2_fb0_x64.a \
        $(pkg-config --cflags --libs cairo libpng freetype2 libjpeg fontconfig pixman-1) \
        -lz -lpthread -lm -o "$work/hide-pane"
    "$work/hide-pane"
    rm "$work/hide-pane.cpp" "$work/hide-pane"
    rmdir "$work"
)
```

With `assert` enabled, the program exits without output if all checks pass.
In the second cover, 100 of the panel 300 pixels are covered.
`ExBox` does not include the right and bottom boundaries. So the pixels to restore in the next two squares are all 200.

| Window Coordinates | Area | Check Boundaries |
| --- | ---: | --- |
| `ExBox(1, 1, 21, 6)` | 20×5 = 100 pixels | Up to `y = 5` restores the entire panel width. |
| `ExBox(1, 6, 11, 16)` | 10×10 = 100 pixels | `(10, 6)` is restored, and `(11, 6)` is covered, so leave it alone. |

`painted.extent` encloses both rectangles and the 100 pixels hidden behind the overlay, for a total area of 300 pixels.
Compare the actual restoration regions with [ExRegion::equal()](../../../libex2/extk/exregion.cpp) as shown in the example.

---
## 4. Changes within a single frame

If multiple actions overlap before calling `render()`, the last display bit alone does not know where to update.

| Controls | Caution | Validation Location |
| --- | --- | --- |
| Hide panel, change child color, display panel | Because of the hidden ancestry, your child's `damage()` may not reach `ExWindow`. A dedicated canvas, which inherits the parent change, allows `visit()` to redraw the entire area over the empty previous region. | [exercise()](../../../libex2/exux/tests/render.cpp)'s serial `setVisible()` call |
| Detach the cover immediately after hiding it | [vanish()](../../../libex2/extk/exwidget.cpp) adds the previous, still valid `extent` to the parent’s update list. The request starts at the parent because the cover’s visibility flag is already clear. | `covered.cover.detachParent()` in [testRender()](../../../libex2/exux/tests/render.cpp) |
| Reordering siblings under the same parent | [unlinkParent()](../../../libex2/extk/exwidget.cpp) collects only the overlap of the old `extent` with the siblings the widget passes. In the diagram above, this is `10 × 10` pixels. Input state, including focus and pointer capture, stays intact. | [Pixel tests](../../../libex2/exux/tests/render.cpp) and [focus tests](../../../libex2/exux/tests/focus.cpp) |
| Request back to the canvas dedicated to the same rectangle | The squares already included in the child's `update` may not be present in the parent. [addUpdateRegion()](../../../libex2/extk/exwidget.cpp) will continue to check for ancestors even if the current canvas omits the join. | Scan to repeat [testRender()](../../../libex2/exux/tests/render.cpp) to `ExWindow`, `update` only empty back `damage(a)` |

---
## 5. Evaluating additional caching

Distinguish the values that the [renderer](../../../libex2/extk/exrender.cpp) already reuses from those it recomputes.

| Condition | What the renderer reuses | What it recomputes |
| --- | --- | --- |
| `Ex_Rebuild` is off on `ExWindow`. | Keeps the previous `visualRgn` and the dedicated canvas's `copyRgn`. | Skips occlusion calculations. For pending updates, intersects the regions with each drawing target's `update` to determine the callback bounds. |
| Only siblings outside the layer change and `gc` on the dedicated canvas is valid. | Reuses `layerCanvas->opaque` if both `Ex_Exposed` and `Ex_Rebuild` are off on the panel and no change comes from an ancestor. | `layer()` updates `copyRgn` for external occlusion. It adds `layerCanvas->opaque` to the parent's `opaqueAcc` only if the panel has a compositing callback. |
| The panel itself moves. | Skips internal drawing when the [conditions for reusing the previous image](02_ExRender_OwnGC_Analysis.md#2-which-operations-can-a-move-skip) hold. | Recalculates internal occlusion and child positions because the origin has changed. |

The widget declares `opaqueRgn` in local coordinates. The renderer computes `layerCanvas->opaque` in window coordinates,
including the effect of the layer's children. Before adding a separate cache for scenes where only external siblings change,
count the actual calls to `local.contents()` inside `layer()`.

**Proposed experiment.** Cache the opaque region of a large subtree in local coordinates.
Compare these three cases with the same widget tree and input sequence. The current renderer
has no policy to enable or disable caching automatically based on display frequency.

1. Hold position and visibility constant and change only the contents. Check whether the existing path already skips occlusion calculations.
2. Move only a sibling in front. Even when reusing the inner opaque region, verify that the external clip and the visible regions behind it reflect the new position.
3. Vary visibility, size, parent, draw function, alpha, and opaque region. Compare batching changes in one frame with
   rendering after every change. Include children and ancestor clips that change while hidden, and objects that reuse the address of a destroyed widget.

Compare every output pixel from the reference and experimental implementations. Then compare their simulated screens after partial transfers.
If both comparisons match, compare occlusion call counts, cache reuse and invalidation counts, the number of rectangles per region, and the distribution of frame times.
See [how to verify each scene](04_ExRender_Visual_Analysis.md#5-buffer-size-and-measurement-scope) for the measurements to record.
