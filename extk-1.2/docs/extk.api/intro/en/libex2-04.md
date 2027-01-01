# [libex2-04] Region culling and opaque and transparent drawing in ExRender

[한국어](../libex2-04.md)

[All articles](README.md) · Article 12 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=12) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-03.html) · [Previous article](libex2-03.md) · [Next article](libex2-05.md)

## Overview

Change a button behind a transparent panel and the renderer redraws the window background, the button, and the panel in that order. If the panel completely covers the button and marks that area as opaque, the same update request invokes no drawing callbacks.

In libex2, [ExRender](../../../../libex2/extk/exrender.cpp) starts with the region that changed (**damage**), removes portions hidden by opaque widgets in front (**occlusion culling**), and paints the rest from back to front (**painter's algorithm**). We'll vary the opaque region of overlapping widgets without moving them and compare the area redrawn and the number of drawing calls.

**Key points**

- The renderer skips the area behind an opaque region. The widget's drawing function must paint every pixel in that region with an alpha of 1.
- `ExRegion` calculates regions using code derived from the X Window System. The app calls `render(painted)` to get the updated region and sends it to the output device.
- Start by calling `damage()` only on the smallest widget whose contents changed. Leave `drawFunc` unset on containers that draw nothing.

**Contents**

1. [How ExRender works](#1-how-exrender-works)
2. [Rendering data](#2-rendering-data)
3. [From a change to a screen update](#3-from-a-change-to-a-screen-update)
4. [Computing the exposed region](#4-computing-the-exposed-region)
5. [Computing the opaque region](#5-computing-the-opaque-region)
6. [Drawing the visible regions](#6-drawing-the-visible-regions)
7. [Which areas does the renderer redraw?](#7-which-areas-does-the-renderer-redraw)
8. [Optimizing opaque and transparent drawing](#8-optimizing-opaque-and-transparent-drawing)
9. [OwnGC layers and multithreaded rendering](#9-owngc-layers-and-multithreaded-rendering)
10. [Pitfalls](#10-pitfalls)

## 1. How ExRender works

[`ExRender`](../../../../libex2/extk/exrender.h) traverses the widget tree to determine which regions to repaint on the canvas. When `Ex_Rebuild` is set, `Culling4ST` computes the exposed and opaque regions in a single traversal. When only the contents change, it can reuse the previous visible region.

The examples use [`<extk2.h>`](../../../../libex2/extk/extk2.h) and `libex2`. Its [`ExglCtx`](../../../../libex2/exgl/exgl.cpp) drawing context takes a canvas and a damage region. Both `libex2` and `libexux` use EXGL. An app that uses Cairo also compiles [appgl.cpp](../../../../appcommon/appgl.cpp) and links Cairo.

The output function passes **a separate region object** to [`render(painted)`](../../../../libex2/extk/exwindow.cpp) to receive the updated region for this frame. In the following example, the app's `send` function transfers one rectangle from the canvas to the display device.

```cpp
#include <extk2.h>

void present(ExWindow& window, void (*send)(ExCanvas*, const ExBox&)) {
    ExRegion painted;
    window.render(painted);
    for (int i = 0; i < painted.n_boxes; ++i)
        send(window.canvas, painted.boxes[i]);
}
```

The initial region passed to [`flushFunc`](../../../../libex2/extk/exwindow.cpp) points to `canvas->update`. Always run the renderer, even when that region starts out empty, because culling can add more rectangles. The renderer clips the final region to the root's `extent`, copies it to `painted`, and draws it. It then clears `update`.

[`ExRegion`](../../../../libex2/extk/exregion.cpp) implements region operations based on the X Window System code from The Open Group and DEC. It represents a region as bands of nonoverlapping rectangles to compute unions, intersections, and differences efficiently.

## 2. Rendering data

### Per-widget data

| Members | Coordinated system | Meaning |
| --- | --- | --- |
| `area` | Parent coordinates | Position and size set by the app |
| `origin` | Window coordinates | Top-left corner of the widget |
| `extent` | Window coordinates | Widget rectangle **intersected with the parent’s extent** to clip any part outside the parent |
| `visualRgn` | Window coordinates | **Visible region** = extent − opaque regions in front |
| `opaqueRgn` | Widget coordinates | Opaque part of the widget (`setOpaqueRegion`) |
| `drawFunc` | - | Drawing function. Without one, the widget acts as a transparent container. |

### Flags

| Flag | Meaning |
| --- | --- |
| `Ex_Rebuild` | Recompute regions after a layout or visibility change to the widget or any of its descendants. |
| `Ex_Exposed` | Change the position, size, and display status. Redraw all old and new areas |
| `Ex_Damaged` | `damage()` marked a content change. Drawing uses the intersection of the visible and updated regions. |
| `Ex_Opaque` | The whole thing is opaque |
| `Ex_HasOwnGC` | Layer with a dedicated canvas (section 9) |

### Per-canvas data

| Members | Meaning |
| --- | --- |
| `origin` | Position of the canvas's top left corner in window coordinates. |
| `fbo` | The [`ExImage`](../../../../libex2/extk/eximage.h) that holds the pixels. Read `fbo.bits` and the row stride `fbo.bpl` on each draw because resizing can replace the buffer. |
| `dc` | Optional pointer to an app-owned drawing object (`ExAppGl*`). |
| `update` | The renderer copies the region to `painted` before drawing and clears `update` afterward. |
| `opaque` | Opaque region accumulated during the last culling pass |
| `copyRgn` | Region that can be copied from a layer's dedicated canvas to the parent canvas |

Use [ExRegion::Storage](../../../../libex2/extk/exregion.h) to fix the capacity of an update region. If a window or a layer with its own canvas exceeds the capacity of `update`, [ExRender](../../../../libex2/extk/exrender.cpp) redraws the full bounds as one rectangle. For other regions, the caller checks `overflowed()`.

## 3. From a change to a screen update

[The widget API](../../../../libex2/extk/exwidget.cpp) displays the flags and changes in the `update` area. The actual calculations and drawing are done at once in the next `render()`.

| API | Displaying | Result |
| --- | --- | --- |
| `damage()` | `Ex_Damaged`, update += visualRgn | A content change reuses the existing visible region. The renderer skips the request if an update is already pending or the visible region is empty. |
| `damage(clip)` | Adds a valid rectangle in window coordinates to the widget’s canvas and its ancestors’ canvases | Applies to visible widgets. The renderer does not automatically clip this request to the widget’s bounds. |
| `setPos()`, `setArea()`, `setSize()` | `Ex_Exposed` on the widget, `Ex_Rebuild` on the ancestor with a canvas | Repaints the old and new regions. |
| `setVisible()` | `Ex_Exposed`, `Ex_Rebuild` | Hiding a widget clears its input state. The next culling pass restores the old position. |
| `layout()` | `Ex_Exposed`, `Ex_Rebuild` | Recalculate the area after the layout callback |
| `setOpaque()`, `setOpaqueRegion()` | `Ex_Exposed`, `Ex_Rebuild` | opaque area recalculation |
| `toFront()`, `toBack()` | Request an update on the parent and set `Ex_Rebuild` | When [the sibling order changes](libex2-05.md), redraw regions that overlap the siblings the widget moved past. |

![The order in which the visible area registered as content changes and the exposed area as location changes are output together](img/libex2-04-01-update-flow.svg)

[`ExWindow::flush()`](../../../../libex2/extk/exwindow.cpp) calls the registered `flushFunc`. After `render(painted)` returns 0, the output function checks `painted` to include newly exposed areas. If rendering fails, skip presentation. The next render redraws the full frame.

In `ExApp::runGui()`, `exWatchDisp` runs the [GUI loop](../../../../libex2/extk/exmodal.cpp). Each pass handles up to 64 messages and invokes up to 64 expired timers. If the loop is still running and the main window exists, it calls `mainWnd->flush()` once to draw the accumulated changes.

## 4. Computing the exposed region

[`Culling4ST::visit()`](../../../../libex2/extk/exrender.cpp) saves the widget’s previous `extent`. If the widget inherits a change from an ancestor or has `Ex_Exposed` set, `calcExtent()` recomputes its bounds and clips them to the parent.

- At the widget where the change began, combine the old and new bounds, subtract `opaqueAcc` for widgets in front, and add the remainder to `exposeAcc`.
- Descendants inherit the change and recalculate their positions. The renderer skips regions the ancestor has already accounted for.
- If a widget is hidden or has no visible bounds, `hide()` clears `extent`, `visualRgn`, and the update flags throughout its subtree. The renderer skips hidden branches it has already processed.

## 5. Computing the opaque region

During the same traversal, [`contents()`](../../../../libex2/extk/exrender.cpp) visits children from front to back and calls the parent's [`calcOpaque()`](../../../../libex2/extk/exwidget.cpp) on the way back up. Moving a widget in front can change the visible area of an unchanged widget behind it.

1. Subtract the accumulated opaque region `opaqueAcc` of the widgets in front from `extent` to obtain `visualRgn`.
2. A widget without a `drawFunc` adds nothing to the occluded region. A widget with a drawing function and `Ex_Opaque` set adds its entire `extent`.
3. For a partially opaque widget, translate `opaqueRgn` by `origin` into window coordinates and add only the part that intersects `extent`.

After traversal, the renderer copies `opaqueAcc` to `canvas->opaque` and adds `exposeAcc` to `canvas->update`. Section 9 covers dedicated canvases.

## 6. Drawing the visible regions

[`Drawing4ST::drawRecurs()`](../../../../libex2/extk/exrender.cpp) draws the parent first, then its children from head to tail. `drawWidget()` intersects the supplied visible region with `canvas->update`. It skips the callback when the intersection is empty or `drawFunc` is unset.

The [`ExDrawFunc`](../../../../libex2/extk/excbfunc.h) callback receives that intersection as `damage`, even when `Ex_Exposed` or `Ex_Damaged` is set. The visible region is `visualRgn` for a regular widget and `copyRgn` when copying a layer to its parent.

For [standard widgets](libex2-05.md#1-tree-structure), [`ExBasic::onDraw()`](../../../../libex2/exux/exbasic.cpp) borrows the context with `canvas->gc()` and calls the widget's virtual `paint()` method. [`ExButton::paint()`](../../../../libex2/exux/exbutton.cpp) draws the background for the current button state and calls `ExLabel::paintContent()` to draw the image and text.

**Draw callbacks and `paint()` must never modify any widget.** Read widget state and draw only inside `damage`. Create or delete widgets, change geometry, visibility, or focus, and call `damage()` in an input handler or timer callback.

## 7. Which areas does the renderer redraw?

The following is an experiment with three widgets on a 300×200 `ExWindow`. Currently, libex2 also checks the order and scope of eight calls with memory canvas and drawing callback. Call `wnd.render(painted)` once after each step change.

You can connect the example below to libex2. Writes only names and squares that are passed to drawing callbacks without opening the window on the screen.

```cpp
#include <extk2.h>
#include <cstdio>

void initLayers(ExWindow& wnd, ExWidget& back, ExWidget& front, ExWidget& glass) {
    ExRect rect;
    back.init(&wnd, "back", &rect.set(50, 50, 100, 80));
    front.init(&wnd, "front", &rect.set(40, 40, 200, 120));
    glass.init(&wnd, "glass", &rect.set(200, 20, 60, 60));
}

void setUpperHalfOpaque(ExWidget& front) {
    front.setOpaque(false);
    front.setOpaqueRegion(ExRegion(ExBox(0, 0, 200, 60)));
}

static void traceDraw(void*, ExCanvas*, const ExWgtRes* w, const ExRegion* damage) {
    std::printf(" %s", w->getName());
    for (int i = 0; i < damage->n_boxes; ++i) {
        const auto& b = damage->boxes[i];
        std::printf(" (%d,%d)-(%d,%d)", b.l, b.t, b.r, b.b);
    }
}

int main() {
    ExWindow wnd;
    ExWidget back, front, glass;
    wnd.init("wnd", 300, 200);
    wnd.canvas = new ExCanvas;
    if (!wnd.canvas->init(&wnd)) {
        wnd.destroy();
        return 1;
    }
    initLayers(wnd, back, front, glass);
    ExWidget* const layers[] = { &wnd, &back, &front, &glass };
    for (ExWidget* layer : layers)
        layer->drawFunc = ExDrawFunc(traceDraw, static_cast<void*>(nullptr));
    ExRegion painted;
    auto frame = [&] (int step) {
        std::printf("%d", step);
        wnd.render(painted);
        std::printf(" painted=%d\n", painted.n_boxes);
    };
    frame(1);
    back.damage();                    frame(2);
    front.setOpaque(true);            frame(3);
    back.damage();                    frame(4);
    glass.damage();                   frame(5);
    glass.setPos(ExPoint(250, 150));  frame(6);
    setUpperHalfOpaque(front);        frame(7);
    back.damage();                    frame(8);
    wnd.destroy();
}
```

The `painted` value at the end of the output is the number of squares updated throughout the frame. `ExRect` contains the top left coordinates and width and height. The table below shows the **Border Coordinates** in the upper left and lower right panes. The local squares specified by `setUpperHalfOpaque(front)` in step 7 are window coordinates (40,40)-(240,100).

![Why in steps 2, 4 and 8 the visible parts of the back are 8000 pixels, 0 pixels, and 3000 pixels, respectively](img/libex2-04-02-visible-area.svg)

| Step | Drawn widget and area | Description |
| --- | --- | --- |
| 1. First rendering (both transparent) | Wnd all, back, front, glass | All painted at first. |
| 2. `back.damage()`, front transparent | wnd, back, front: all (50,50)-(150,130) | back Only the area, re-combined from the back to the front |
| 3. `front.setOpaque(true)` | front all, glass (200,40)-(240,80) | Not the front, not the back, |
| 4. `back.damage()`, front opaque | **Draw Nothing** | back is completely hidden, visualRgn is empty |
| 5. `glass.damage()` | 2 wnd boxes (outside the front), front (200,40)-(240,80), glass Full | The part covered on the front under the glass does not draw wnd |
| 6. `glass.setPos(ExPoint(250, 150))` | 3 wnd boxes, front (200,40)-(240,80), glass (250,150)-(300,200) | Left and new place. The new position is truncated out of the `ExWindow` |
| 7. Top half opaque front (`setOpaqueRegion`) | wnd (40,100)-(240,160), back (50,100) -(150,130), front All | Only half of the bottom transparent back painting |
| 8. `back.damage()` | wnd, back, front: all (50,100)-(150,130) | Do not cover the back half of the opaque top |

In step 2, draw 100×80 pixels in `back`, and again in step 8 only 100×30 pixels under opaque. Both stages draw the same area three widgets in turn. In step 4, `back.damage()` returns 1 and `painted` is empty.

In step 6, `painted` contains two rectangles. The old position covers (200,20)–(260,80) and the new position, clipped to the window, covers (250,150)–(300,200). After subtracting the area covered by `front`, the window background callback receives three rectangles. Distinguish the **update region for the entire frame** from the **drawing region for each widget**.

## 8. Optimizing opaque and transparent drawing

### 8.1 Use Ex_Opaque for fully opaque widgets

A widget that opaques all pixels in an extent, such as a background, solid color button, or image, should be marked with `setOpaque(true)`. The widget after that does not draw overlapping parts.

> Areas marked with **Rules:** opaque must be painted with **All Pixels to Alpha 1** by the drawing function. If you leave some blank or paint it translucent, the pixel from the previous frame is left because you don't draw the back again.

### 8.2 Use opaqueRgn for irregular shapes

For a panel with rounded or cut corners, call `setOpaqueRegion()` with **only the opaque interior**. Recalculate the region from the new widget size after a layout change. See [Opaque region of the octagonal panel](appdemo-03.md#opaque-regions-and-dedicated-canvases) for an example.

specify only the opaque part inside. `isOpaque()` is only a partial opaque region. `setOpaque(false)` will only turn off the full flag, so also call `setOpaqueRegion(ExRegion())` to clear the previously specified part.

### 8.3 Take the fast path for opaque drawing

[`exglBitmapBlit()`](../../../../libex2/exgl/exgl.h) in the default `ExglBlitMode::Copy` mode copies 32-bit pixels including the alpha byte. Use it for an opaque background at its original size. The source and destination buffers must be disjoint. The example places the top left corner of the image at `origin` in window coordinates and assumes that the image covers all of `damage`.

```cpp
#include <extk2.h>

void copyBackground(ExCanvas& canvas, const ExRegion& damage,
                    const ExImage& image, ExPoint origin) {
    for (int i = 0; i < damage.n_boxes; ++i) {
        const ExBox& b = damage.boxes[i];
        const ExRect area(b.l - canvas.origin.x, b.t - canvas.origin.y,
                          b.width(), b.height());
        exglBitmapBlit(canvas.fbo, area, image, {b.l - origin.x, b.t - origin.y});
    }
}
```

[EXGL](../../../../libex2/exgl/exglsurface.cpp) writes synchronously, and `exglBitmapBlit()` invalidates the destination's cached alpha information. After writing directly to `fbo.bits`, call `ExglSurface::markDirty(&fbo)` to invalidate that information. In apps using Cairo, end the [`AppGl`](../../../../appcommon/appgl.h) scope before accessing the pixels directly.

### 8.4 Draw one damage box at a time

`damage->boxes` contains `damage->n_boxes` rectangles in window coordinates. Copy each rectangle separately to skip pixels in the gaps. For the destination, subtract `canvas.origin` from the rectangle's top left corner. For the source, subtract the image origin.

To draw an image with a solid margin, start with `ExRegion margin(*damage)` and use `subtract()` to remove the `ExBox` covered by the image. Fill only the remaining rectangles in `margin.boxes`. Copy only the intersection of the image and the original `damage` as in the example above. Use `exglBitmapFill(canvas.fbo, box, color)` with an alpha of `0xff` for an opaque margin. Convert each box to canvas coordinates first. Passing an outside color would also overwrite pixels outside the damage region.

For expensive drawing operations such as charts or maps, first limit the area to `damage->extent`.

### 8.5 Keep the damage region small

- change the **The smallest widget** to `damage()` When you call a parent or `ExWindow`, the entire visible area of that widget is subject to update.
- If the widget is changed, convert the changed part to the window coordinates and cut it to the required range and pass it to `damage(clip)`.
- If you change position, use `setPos()`. Only the left and the new are drawn again (Experience Step 6).

### 8.6 Account for the cost of transparent widgets

Redraw the transparent widget, and the widget that appears overlapping below will also redraw the area (Experimental Step 2). The often-changing transparent widget will reduce costs as follows.

- Keep the widget size small to fit the actual drawing range
- Make the background immediately below an opaque widget to reduce the redrawn layer to one
- Cache to the 9th OwnGC layer if below is complex

### 8.7 Omit drawFunc on containers that draw nothing

For a container that only groups children, clear the [default test drawing function](../../../../libex2/extk/exwidget.cpp) with `container.drawFunc = ExDrawFunc();` before the first draw. The renderer skips the container's draw callback and adds no occlusion for it during culling. It also skips drawing hidden widgets (`setVisible(false)`) and widgets entirely outside their parents. Hiding or moving a widget can still require culling and restoring its old position.

### 8.8 Place opaque widgets in front

Culling accumulates opaque regions from front to back. A large opaque widget in front can therefore eliminate more drawing work. If the stacking order is flexible, use `toFront()` or `toBack()` to place opaque widgets in front.

### 8.9 Visualize the regions being redrawn

In debug build(`_DEBUG` → `DEBUG`), if you specify a drawing function for the global `exDrawFuncTrap`, draw the widget and call it once more to the same `damage` area. If you mark the border like [Example of drawing border in update region](appdemo-03.md#inspecting-the-updated-region), you'll see which part you've redrawn.

## 9. OwnGC layers and multithreaded rendering

### Caching a widget's layer with Ex_HasOwnGC

![A layer's dedicated canvas excludes the background hidden by a child. Copying the layer to its parent excludes the area covered by the sibling in front.](img/libex2-04-03-layer-copy.svg)

If you set `Ex_HasOwnGC` on a widget and attach a separate `ExCanvas`, the renderer prepares a buffer the size of that widget. `Culling4ST::layer()` subtracts opaque regions outside the layer from `extent` to compute `copyRgn`. Culling inside the layer runs separately, so the renderer can copy the entire composite to the parent, including areas covered by child widgets.

If a layer has a region to update, the renderer clears it with `ExglOperator::Clear` and redraws the layer and its descendants. It then invokes the layer's draw function on the parent canvas. The following function returns true once the copy is complete. If it returns false, the caller draws the layer contents.

```cpp
#include <extk2.h>

bool copyLayer(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
    if (!w->canvas || w->canvas == target) return false;
    ExglCtx& gl = target->gc();
    if (!gl.saveDraw()) return false;
    gl.identityMatrix();
    gl.clip(damage);
    const ExglCtx::Rect rc(w->calcRect());
    gl.set_source_surface(&w->canvas->fbo, rc.x, rc.y);
    gl.paint();
    gl.restoreDraw();
    return true;
}
```

If only the position changes and the previous display range you moved includes a new range, you can reuse the existing pixel. If there is a newly revealed section, or if there is a `Ex_Rebuild` or update request left on the layer, draw it again. If the content changes with the move, call `damage()` outside the Draw callback.

### render4MT

The compatibility function [`render4MT()`](../../../../libex2/extk/exrender.cpp) calls `render()`. It does not create a separate drawing thread.

## 10. Pitfalls

| Item | Description |
| --- | --- |
| Incorrect opaque region | Pixels left unpainted or painted with partial opacity within an opaque region can retain content from the previous frame. When in doubt, leave the region unmarked. |
| Drawing bounds | `gl.clip(damage)` clips drawing to `damage`. When writing directly to `canvas->fbo`, limit writes to the rectangles in `damage->boxes`. |
| Return value of `damage()` | Returns `uint32(-1)` for a hidden widget, 1 for an update already pending or an empty `visualRgn`, and 0 for a new update. A moving widget with its own canvas can request recalculation even when it returns 1. |
| Coordinate systems | `area` is relative to the parent. `extent`, `visualRgn`, and `damage` use window coordinates. `opaqueRgn` uses widget coordinates. Subtract `canvas->origin` when accessing canvas memory. |
| Transfer area | Sending the individual rectangles in `painted.boxes` reduces the pixel count. Sending `painted.extent` in a single call includes the gaps between rectangles but requires fewer calls. |

## Wrapping up

When the front widget in the example is fully opaque, requesting an update on the hidden widget behind it never invokes the hidden widget's drawing callback. Marking only the top half as opaque causes the renderer to redraw the 3,000 exposed pixels below. If the updated region differs from what you expect, compare the declared opaque region with the pixels the widget actually paints opaquely.

The next article compares the widget tree that the renderer traverses with trees built from STL containers. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/libex2/extk/exrender.cpp`,`exwidget.cpp`,`exregion.cpp`)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [Screen output in appdemo](appdemo-03.md#8-display-output-with-lcdout) · [Partial updates in appdemo2](appdemo2-06.md)
- License: MPL-2.0
