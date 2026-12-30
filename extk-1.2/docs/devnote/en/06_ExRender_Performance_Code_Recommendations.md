# Potential ExRender optimizations and how to test them

[한국어](../06_ExRender_Performance_Code_Recommendations.md)

[Development notes](README.md) · [Performance measurement guide](03_ExRender_Performance_Guide.md) · [Using and troubleshooting OwnGC](05_ExRender_Advanced_Guide.md)

If changing two widely separated indicators repaints a large area of the background, first find where the update region expanded. In the following example, the actual update region covers 24 pixels. Its bounding rectangle covers 364 pixels. Reducing the rectangle count to one tells you little about the total cost.

This note distinguishes [changes to try in the app](#3-changes-to-try-in-the-app-first) from [renderer changes that need more testing](#4-evaluating-renderer-changes), taking into account [existing optimizations](#2-existing-renderer-optimizations).

---
## 1. Inspecting the update region

The example marks two 4 × 3 pixel regions on a stationary panel. It requests the first region a second time, then processes all requests in one frame. Because [`ExWidget::damage(const ExBox&)`](../../../libex2/extk/exwidget.cpp) takes window coordinates, `markLocal()` converts panel-local coordinates. The last two arguments of `ExBox` are the exclusive right and bottom bounds.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <cstdio>

void markLocal(ExWidget& panel, ExBox clip) {
    const ExBox limits = panel.getBox();
    clip.move(limits.l, limits.t);
    if (clip.intersect(limits)) panel.damage(clip);
}

int main() {
    ExWindow window;
    window.init("damage", 64, 40);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 1;
    ExWidget panel;
    const ExRect rect(10, 6, 32, 20);
    panel.init(&window, "panel", &rect);
    window.render();

    markLocal(panel, ExBox(1, 1, 5, 4));
    markLocal(panel, ExBox(25, 11, 29, 14));
    markLocal(panel, ExBox(1, 1, 5, 4));
    ExRegion painted;
    window.render(painted);
    long long pixels = 0;
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& b = painted.boxes[i];
        pixels += static_cast<long long>(b.width()) * b.height();
    }
    const auto& bounds = painted.extent;
    const auto total = static_cast<long long>(bounds.width()) * bounds.height();
    std::printf("boxes=%d pixels=%lld bounds=%lld\n", painted.n_boxes, pixels, total);
    const bool ok = painted.n_boxes == 2 && pixels == 24 && total == 364 &&
                    painted.contain(11, 7) && painted.contain(35, 17) &&
                    !painted.contain(20, 10);
    window.render(painted);
    window.destroy();
    return ok && painted.empty() ? 0 : 2;
}
```

Run on Linux x86-64 host `extk-1.2/`. [Environments such as performance measurement examples](03_ExRender_Performance_Guide.md#3-building-and-running-the-example) is used.

```sh
(
    set -eu
    make -C libex2/target-ar -j4 CONF_X11=y RELEASE_BUILD=y all
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/06_ExRender_Performance_Code_Recommendations.md > "$work/damage.cpp"
    g++ -std=c++17 -O2 -Wall -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp \
        "$work/damage.cpp" out/rel/libex2_x11_x64.a \
        $(pkg-config --libs cairo x11 libjpeg libpng freetype2) -pthread \
        -o "$work/damage"
    DISPLAY= "$work/damage"
    rm "$work/damage.cpp" "$work/damage"
    rmdir "$work"
)
```

Expect `boxes=2 pixels=24 bounds=364`. The `boxes` value counts rectangles. The `pixels` value sums the areas of all rectangles in [`ExRegion::boxes`](../../../libex2/extk/exregion.h), and `bounds` gives the area of their bounding rectangle, `extent`. Both areas are in pixels. The example also verifies that the update excludes window coordinate (20, 10) and that the next frame has an empty update region.

This example checks **region accumulation** without changing the content or sending pixels to a device. `markLocal()` clips only to the panel bounds. Moving or resizing a panel also requires restoring its old position, so follow the [`setPos()` and `setSize()` paths](05_ExRender_Advanced_Guide.md#3-checking-when-the-cache-can-be-reused).

---
## 2. Existing renderer optimizations

**Implemented** · In `8eb306e`, [`ExRender`](../../../libex2/extk/exrender.cpp) combined the separate `stackExpose()` and `stackOpaque()` passes into `visit()`, which computes exposed and opaque regions in one front-to-back traversal. [`ExWidget`](../../../libex2/extk/exwidget.cpp) determines the area to restore based on the change. The current code and [rendering regression tests](../../../libex2/exux/tests/render.cpp) show the following behavior.

| Location | Current Action | Conditions to be observed when making changes |
| --- | --- | --- |
| `ExRender::render()` | Computes occlusion when the root has `Ex_Rebuild` set. Clips the final update region to the window bounds each frame and copies it to a separate `painted` region on request. | Moving or hiding a widget may expose an area to repaint even if `update` starts empty. Skip drawing only if the region is empty after occlusion and clipping. |
| `Culling4ST::visit()` and `contents()` | Combine the old and new extents of the changed widget, then subtract opaque areas in front. Skip any area already covered by a changed ancestor’s restoration region. | Even an unchanged widget in front can obscure other widgets. A widget without a `drawFunc` contributes no opaque area of its own. |
| `setVisible()` and `vanish()` | When hiding, it preserves the previous range to restore only what is actually revealed. If the hidden subtree has no changes and the previous range is empty, skip the tree. | If you hide the fully-covered panel, the `painted` will also be empty. If you separate as soon as you hide, you must pass the previous range directly to your parents. |
| `unlinkParent()` | Reordering siblings with `toFront()` or `toBack()` adds only the overlap with siblings the widget passes to the update request. | In `exercise()`, a frame that changes only the stacking order updates just the 10 × 10 pixel overlap between the panels. Preserve regions from any other changes in the same frame. |
| `setPos()` and `Culling4ST::layer()` | Skip move processing for a child if both its relative position and its computed origin are unchanged. A panel with a dedicated canvas can reuse its pixels after a move if the image covers the new extent and the panel has no pending recalculation or update. | Distinguish [the background inside the dedicated image from the region to composite onto the parent](05_ExRender_Advanced_Guide.md#2-canvas-ownership-and-draw-callbacks). The `copyRgn` copied to the parent includes pixels drawn by opaque children. |
| `Drawing4ST` | Clears the changed part of the dedicated image first. `drawWidget()` only finds the actual intersection when the outer boundary overlaps and executes callback without being empty. | Repeating the same translucent region as `testTranslucent()` should not accumulate the color of the previous frame. |
| `addUpdateRegion()` | If the canvas has at least two pending rectangles and their union fully contains the incoming rectangle, skip the merge. For a single pending rectangle, [`ExRegion::combine()`](../../../libex2/extk/exregion.cpp) checks containment. | The check continues on ancestor canvases. The final check in `testRender()` restores a missing rectangle on the parent while keeping both rectangles on the child. |

The third request in [Two indicator examples](#1-inspecting-the-update-region) above corresponds to the last row. `damage(clip)` passes a valid window coordinate area and does not set `Ex_Damaged`. Therefore, the second light can be added to the same frame, and the area does not increase if the first light is requested again.

---
## 3. Changes to try in the app first

### 3.1. Distinguishing content changes from layout changes

If you want to change the color or text, use [`damage()`](../../refdoc/en/api/ExWidget.md#damage). If you know the range of changes, specify `damage(clip)` for the previous image. You can see how to set the actual range in the following two apps.

- [`WndMain::onClock()` of `appdemo2`](../../../appdemo2/src/view/wndmain.cpp) requests the update of 200 pixels to the right of the title bar and 280 pixels to the left of the status bar. The text between the two areas is not included in this request.
- [`GameView::handleKey()` of `apptetris`](../../../apptetris/src/gameview.cpp) will update both the previous and new columns of the block and the land mark if it succeeds in moving or rotating left and right. `invalidate()` lowers the left and bottom scales and raises the right and bottom. [`checkRedraw()`](../../../apptetris/tests/view_test.cpp) compares the pixel after partial update with the result of redrawing the whole.

When changing the layout, use the API to represent those changes: `setPos()`, `setArea()`, `layout()`, etc. Simply turning on the `Ex_Rebuild` every time will not cause the masking calculation to run again and which position has changed.

### 3.2. Batching changes in one frame

Multiple changes that should be displayed at the same time should be processed together in the GUI thread and rendered at the time of the app's existing output. Calling `flush()` every time you change can handle the same area multiple times. On the other hand, do not apply any combination to animations that must show a middle state. Compare the delay from input to first screen with the callback number.

[`ExWindow::flush()`](../../../libex2/extk/exwindow.cpp) passes the address of `canvas->update` to callback. This area changes during rendering and is empty after drawing. `LcdOut::onFlush()` from both apps takes and uses the final area that reflects the movement to and from `window->render(painted)`.

| App | Update range on normal output |
| --- | --- |
| [`appdemo`](../../../appdemo/src/lcdout.cpp) | Both Linux builds use `painted.extent`. On X11, the EXGL build sends the area returned by `present()`. The Cairo build sends the bounding box if it is within the image and there is no rotation. Otherwise, it sends the entire image. |
| [`appdemo2`](../../../appdemo2/src/lcdout.cpp) | Create a clip from Linux to `painted.boxes` and draw it at once. X11 calls `XPutImage()` for every square in `blit_x11()`. Windows calls `InvalidateRect()` for each square. |

At 4 bytes per pixel, sending the two rectangles separately in this example takes 96 bytes. Sending their bounding rectangle takes 1,456 bytes. Measure actual transfer volume and call duration on each device.

#### 3.2.1. When to group updates on a complex screen

Moving the highlight down one command in an `extkbldr` menu changes the previous and new rows. Pressing `Ctrl++` on the Design tab changes the font size of buttons, labels, and fields in the toolbar and side panels together. Both operations fit in a single frame, but each calls for a different update region.

| What changes | How to request updates | Why |
| --- | --- | --- |
| [Menu highlight](../../../extkbldr/src/editwin.cpp) | `EditorMenuBar::setFocusRow()` requests the previous and new rows separately. | Jumping with `Home` or `End` leaves the intervening rows untouched. |
| [Text size in a panel](../../../extkbldr/src/workbench.cpp) | For each visible panel, `EditorView::changeFontSize()` calls `child->damage(child->getBox())` before `shiftFonts()` updates its children. | Each panel contains the smaller requests. The preview keeps the document's font sizes and stays outside the update. |
| [Popup position](../../../appdemo2/src/view/popupdrag.cpp) | `PopupDrag::movePane()` includes the border in the old and new panel areas. It requests one bounding box if the areas overlap and separate updates otherwise. When several update rectangles cover the entire panel, [`drawModalPane()`](../../../appdemo2/src/view/drawing.cpp) clips text to the panel rectangle. | The title stays intact even after several moves in one frame. Separate updates on long moves leave the background between the two areas untouched. |

**Request the panel first** because [`ExRegion`](../../refdoc/en/api/ExRegion.md#exregion) stores a union of nonoverlapping rectangles. Updating labels of different heights and spacing one by one can split a region into many horizontal bands. Each merge takes time and storage for intermediate results. Adding the whole panel at the end still incurs those earlier costs.

For a panel with fixed geometry, [`panel.damage(panel.getBox())`](../../refdoc/en/api/ExWidget.md#damage) registers the panel rectangle in window coordinates. Subsequent child rectangles fully contained in that region on the same canvas do not split it further. Keep the children's property updates and redraw requests in place. Apply this sequence outside [drawing callbacks](../../refdoc/en/api/ExCallback.md#exdrawfunc).

The largest block in the current shared pool holds 256 rectangles. Inputs and intermediate results need storage at the same time, so even a smaller final region can exhaust the pool. [`testFrameRecovery()`](../../../libex2/exux/tests/render.cpp) requests 257 disjoint single-pixel rectangles and verifies that the renderer discards the frame when the pool cannot supply a block and restores the whole screen on the next render. Overflow of separately bound fixed storage depends on [how the renderer uses the region](../../refdoc/en/api/ExRender.md#render).

To choose how much to group, run [`render(painted)`](../../refdoc/en/api/ExWindow.md#render) with the same input for each strategy. For frames that return zero, compare `painted.n_boxes`, the sum of the rectangle areas, and drawing time. When a large gap separates the updates, as with the [two indicators in Section 1](#1-inspecting-the-update-region), keeping them separate reduces the number of pixels to copy.

### 3.3. Preserving draw order and transparency

[The `AppGl` constructor](../../../appcommon/appgl.cpp) applies a clip based on the canvas origin and update region. Within one callback, group only nonoverlapping shapes that share a color and compositing operator. Sorting all shapes in a widget by color changes the stacking order. Where translucent shapes overlap, compositing the same color twice produces a different result from filling the area once.

### 3.4. Separating image generation from GUI compositing

If a frame takes too long to generate, use [`ExSurface::Producer`](../../../libex2/exux/exsurface.h) to generate images on a worker thread. Move only work that is independent of widgets. `render4MT()` currently follows the same path as `render()`. Keep [worker and GUI responsibilities](05_ExRender_Advanced_Guide.md#4-producing-images-on-a-worker-thread) separate and count frames submitted and frames displayed independently.

---
## 4. Evaluating renderer changes

**Remaining Improvement Candidates** · Experiment with high-cost items in the measurement results. Change one condition at a time and compare it to your current implementation.

| What's happening in measurement | Experiments to separate | Check before adopting the results |
| --- | --- | --- |
| Repeat visits the subtree of the regular widget that has not changed in the dimming calculation. | Compare `startCull()` time, `visit()` number of visits and extra memory when reusing an opaque area of a subtree without a dedicated canvas. | Make sure the saved values are valid if the parent move/clip, sibling order, child mark, and opaque area change. You must also update the visible area of the rear widget that is newly hidden. |
| There are many small squares, and the output calls increase. | Combine squares that are only close to the app's output stage and compare them with the original list, one external square. Write down the number of calls and the number of additional pixels. | Save `painted` for renderer. There must be a valid final image in the gaps in the combined area. Check the rotation and screen boundaries. |
| Frequent panel size changes cause repeated reallocations. | Compare reserving the maximum size and reusing the buffer with [`ExCanvas::resize()`](../../../libex2/extk/excanvas.cpp) against growing it on demand with `ensureSize()`. Record allocation counts, `bpl × height` bytes per image, and peak resident memory. | Verify dimensions, stride, transparent pixel initialization, release timing, and recovery after a failed allocation in `testResizeRetry()`. |

---
## 5. How to assess a proposed change

1. **Verify the image first.** In [`testRender()`](../../../libex2/exux/tests/render.cpp), updating the screen by copying only `painted` must reproduce every pixel of the full canvas. Include dedicated image reallocation failures and translucent regions in the checks.
2. **Change one condition at a time.** Measure occlusion at `startCull()` and drawing at `Drawing4ST::startDraw()`. A dedicated layer's `startDraw()` runs inside its parent's call, so avoid counting that time twice. Logging each frame includes the cost of I/O.
3. **Compare results for identical inputs.** Record per-call p50 and p95 from the [benchmark](03_ExRender_Performance_Guide.md#4-benchmark-code), the number of updated pixels, extra memory, and display latency in the app. Set performance targets according to the frame and memory budgets of the app and device.

[Verification commands and regression cases](05_ExRender_Advanced_Guide.md#5-regression-tests-before-and-after-the-change) · [ExRender API](../../refdoc/en/api/ExRender.md) · [Development notes](README.md)
