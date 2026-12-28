# [libex2-04] Region culling and opaque and transparent drawing in ExRender

[한국어](../libex2-04.md)

[All articles](README.md) · Article 12 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=12) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-03.html) · [Previous article](libex2-03.md) · [Next article](libex2-05.md)

## Overview

Change a button behind a transparent panel and the renderer redraws the window background, the button, and the panel in that order. If the panel completely covers the button and marks that area as opaque, the same update request invokes no drawing callbacks.

In libex2, [ExRender](../../../../libex2/exrender.cpp) starts with the region that changed (**damage**), removes portions hidden by opaque widgets in front (**occlusion culling**), and paints the rest from back to front (**painter's algorithm**). We'll vary the opaque region of overlapping widgets without moving them and compare the area redrawn and the number of drawing calls.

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

[`ExRender`](../../../../libex2/exrender.h) traverses the widget tree to determine which regions to repaint on the canvas. When `Ex_Rebuild` is set, `Culling4ST` computes the exposed and opaque regions in a single traversal. When only the contents change, it can reuse the previous visible region.

The output function passes **a separate region object** to [`render(painted)`](../../../../libex2/exwindow.cpp) to receive the updated region for this frame. In the following example, the app's `send` function transfers one rectangle from the canvas to the display device.

```cpp
#include <ex2.h>

void present(ExWindow& window, void (*send)(ExCanvas*, const ExBox&)) {
    ExRegion painted;
    window.render(painted);
    for (int i = 0; i < painted.n_boxes; ++i)
        send(window.canvas, painted.boxes[i]);
}
```

The initial region passed to [`flushFunc`](../../../../libex2/exwindow.cpp) points to `canvas->update`. Always run the renderer, even when that region starts out empty, because culling can add more rectangles. The renderer clips the final region to the root's `extent`, copies it to `painted`, and draws it. It then clears `update`.

Zone calculations are handled by [`ExRegion`](../../../../libex2/exregion.cpp). It is based on the X Window System's Region Code (The Open Group / DEC). Quickly calculate aggregates, intersections, and differentials by representing a list of non-overlapping square bands.

## 2. Rendering data

### Per-widget data

| Members | Coordinated system | Meaning |
| --- | --- | --- |
| `area` | By Parents | Location and size of the app |
| `origin` | Window Standard | widget Coordinates in the upper left |
| `extent` | Window Standard | Squares on the screen. **Extents of parents.** Cut out the parents |
| `visualRgn` | Window Standard | **Really visible area** = extent    front opaque area |
| `opaqueRgn` | widget is | within the widget (`setOpaqueRegion`) |
| `drawFunc` | - | drawing function. If not treated as transparent container |

### Flags

| Flag | Meaning |
| --- | --- |
| `Ex_Rebuild` | Areas need to be recalculated (placement of themselves or their offspring, display status change) |
| `Ex_Exposed` | Change the position, size, and display status. Redraw all old and new areas |
| `Ex_Damaged` | `damage()` registered the content change. The actual grille is crossed with the final update |
| `Ex_Opaque` | The whole thing is opaque |
| `Ex_HasOwnGC` | Layer with a dedicated canvas (section 9) |

### Per-canvas data

| Members | Meaning |
| --- | --- |
| `update` | This time back to the area. Copy and draw to `painted` before drawing, then empty. |
| `opaque` | Opaque region accumulated during the last culling pass |
| `copyRgn` | Region that can be copied from a layer's dedicated canvas to the parent canvas |

## 3. From a change to a screen update

[The widget API](../../../../libex2/exwidget.cpp) displays the flags and changes in the `update` area. The actual calculations and drawing are done at once in the next `render()`.

| API | Displaying | Result |
| --- | --- | --- |
| `damage()` | `Ex_Damaged`, update += visualRgn | If the content is different, use the existing visible area. If you are already planning to renew or if the visibility area is empty, duplicate registration will be skipped. |
| `damage(clip)` | Add valid window coordinate squares to your own and ancestor's canvas | Applies when visible and does not auto-limit to widget boundaries |
| `setPos()`, `setArea()`, `setSize()` | `Ex_Exposed`, `Ex_Rebuild` to Ancestor with canvas | Repaint the old area + new area |
| `setVisible()` | `Ex_Exposed`, `Ex_Rebuild` | Hiding a widget clears its input state. The next culling pass restores the old position. |
| `layout()` | `Ex_Exposed`, `Ex_Rebuild` | Recalculate the area after the layout callback |
| `setOpaque()`, `setOpaqueRegion()` | `Ex_Exposed`, `Ex_Rebuild` | opaque area recalculation |
| `toFront()`, `toBack()` | Request an update on the parent and set `Ex_Rebuild` | When [the sibling order changes](libex2-05.md), redraw regions that overlap the siblings the widget moved past. |

![The order in which the visible area registered as content changes and the exposed area as location changes are output together](img/libex2-04-01-update-flow.svg)

[`ExWindow::flush()`](../../../../libex2/exwindow.cpp) calls the registered `flushFunc`. In the output function, you need to check `painted` after `render(painted)` is returned to output the newly revealed part.

[GUI Loop](../../../../libex2/exwatch.cpp) calls `mainWnd->flush()` once every lap (after processing the accumulated message and the expired timer). So if you change a few widgets in between, they're drawn tied together at once.

## 4. Computing the exposed region

[`Culling4ST::visit()`](../../../../libex2/exrender.cpp) stores the old `extent` when entering the widget. If you inherit a change from an ancestor, or if you have `Ex_Exposed`, re-calculate the range you want to display as `calcExtent()`. They cut off the part of their parents.

- In the widget where the change started, combine the old and new positions, then turn on the front `opaqueAcc`. Add the remaining area to `exposeAcc`.
- The child inherits the change and recalculates its position. Areas already processed by the ancestor are not duplicated and added.
- If you hide or have no valid display range, `hide()` clears the `extent`, `visualRgn` and update flags until offspring. Skip the hidden ones that have already been dealt with.

## 5. Computing the opaque region

During the same traversal, [`contents()`](../../../../libex2/exrender.cpp) visits children from front to back and calls the parent's [`calcOpaque()`](../../../../libex2/exwidget.cpp) on the way back up. Moving a widget in front can change the visible area of an unchanged widget behind it.

1. In `extent`, the result is `visualRgn` minus the cumulative opaque region `opaqueAcc`.
2. Without `drawFunc`, we don't add any hiding areas. If you have a drawing function and `Ex_Opaque` is on, add the entire `extent`.
3. If partial opaque, move `opaqueRgn` to the window coordinates by `origin`, adding only the overlapping parts of `extent`.

After traversal, the renderer copies `opaqueAcc` to `canvas->opaque` and adds `exposeAcc` to `canvas->update`. Section 9 covers dedicated canvases.

## 6. Drawing the visible regions

[`Drawing4ST::drawRecurs()`](../../../../libex2/exrender.cpp) draws the parent first, then its children from head to tail. `drawWidget()` intersects the supplied visible region with `canvas->update`. It skips the callback when the intersection is empty or `drawFunc` is unset.

The `damage` that the drawing function receives is this intersection. If you have `Ex_Exposed` or `Ex_Damaged`, you do the same calculation. For normal widgets, use `visualRgn` as a visible area and `copyRgn` as a layer copy to the parent.

## 7. Which areas does the renderer redraw?

The following is an experiment with three widgets on a 300×200 `ExWindow`. Currently, libex2 also checks the order and scope of eight calls with memory canvas and drawing callback. Call `wnd.render(painted)` once after each step change.

You can connect the example below to libex2. Writes only names and squares that are passed to drawing callbacks without opening the window on the screen.

```cpp
#include <ex2.h>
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

There are two squares that go into `painted` in step 6. The previous digit (200,20)-(260,80) and the new digit (250,150)-(300,200) cut from the window boundary. Among them, the area in which the window background callback is received is three squares minus the hidden parts of `front`. **Update region of the frame** and **Draw regions for each widget**.

## 8. Optimizing opaque and transparent drawing

### 8.1 Use Ex_Opaque for fully opaque widgets

A widget that opaques all pixels in an extent, such as a background, solid color button, or image, should be marked with `setOpaque(true)`. The widget after that does not draw overlapping parts.

> Areas marked with **Rules:** opaque must be painted with **All Pixels to Alpha 1** by the drawing function. If you leave some blank or paint it translucent, the pixel from the previous frame is left because you don't draw the back again.

### 8.2 Use opaqueRgn for irregular shapes

A clear widget with only the edges, like a rounded or trimmed panel, is designated as **the inner opaque part.** `setOpaqueRegion()`. When the layout changes, the area is recalculated by the widget's new size. Check out the calculation example in [Opaque area of the octagonal panel](appdemo-03.md#opaque-regions-and-dedicated-canvases).

specify only the opaque part inside. `isOpaque()` is only a partial opaque region. `setOpaque(false)` will only turn off the full flag, so also call `setOpaqueRegion(ExRegion())` to clear the previously specified part.

### 8.3 Take the fast path for opaque drawing

If the background image is completely opaque and the size and format match, you can copy the pixel. `blitRgb()` also copies alpha bytes, so first determine if alpha synthesis is required for partial opaque or translucent images. Below is the top left of the image in `origin`, and the entire damage region is within the image range.

```cpp
#include <ex2.h>

void copyBackground(ExCanvas& canvas, const ExRegion& damage,
                    const ExImage& image, ExPoint origin) {
    cr_surface_flush(image.crs);
    cr_surface_flush(canvas.gc.crs);
    for (int i = 0; i < damage.n_boxes; ++i) {
        const ExBox& b = damage.boxes[i];
        canvas.gc.blitRgb(b.l - canvas.origin.x, b.t - canvas.origin.y,
                          b.width(), b.height(), &image,
                          b.l - origin.x, b.t - origin.y);
    }
    cr_surface_mark_dirty(canvas.gc.crs);
}
```

When mixing the pixel approach directly with Cairo, we call `cr_surface_flush()` before reading or writing, and after writing, we call it `cr_surface_mark_dirty()`. The translucent background can take a reference argument like the example above, set the clip to `ExCairo cr(&canvas, &damage)`, and then synthesize it with `cr_set_source_surface()` and `cr_paint_with_alpha()`.

### 8.4 Draw one damage box at a time

The `damage` argument is multiple squares (`boxes`, `n_boxes`). If you don't leave the Cairo clippings to you, you can copy them directly to each box, eliminating the cost of calculating pixels outside the area.

For example, when you draw an image with a solid-color margin, subtract the image-covered `ExBox` from `ExRegion margin(*damage)` from `subtract()`. Only the remaining squares in `margin.boxes` are filled in solid color, and only the intersection of the original `damage` and the image is copied as shown in the example above. `fillBox()` ORs the existing alpha bit and input color, so the alpha in the opaque margin is specified as 0xff.

For heavy-calculated drawings (charts, maps, etc.), narrowing the grille first with `damage->extent` is also effective.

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

For a container that only groups children, clear the [default test drawing function](../../../../libex2/exwidget.cpp) with `container.drawFunc = ExDrawFunc();` before the first draw. The renderer skips the container's draw callback and adds no occlusion for it during culling. It also skips drawing hidden widgets (`setVisible(false)`) and widgets entirely outside their parents. Hiding or moving a widget can still require culling and restoring its old position.

### 8.8 Place opaque widgets in front

Culling accumulates opaque regions from front to back. A large opaque widget in front can therefore eliminate more drawing work. If the stacking order is flexible, use `toFront()` or `toBack()` to place opaque widgets in front.

### 8.9 Visualize the regions being redrawn

In debug build(`_DEBUG` → `DEBUG`), if you specify a drawing function for the global `exDrawFuncTrap`, draw the widget and call it once more to the same `damage` area. If you mark the border like [Example of drawing border in update region](appdemo-03.md#inspecting-the-updated-region), you'll see which part you've redrawn.

## 9. OwnGC layers and multithreaded rendering

### Caching a widget's layer with Ex_HasOwnGC

![A layer's dedicated canvas excludes the background hidden by a child. Copying the layer to its parent excludes the area covered by the sibling in front.](img/libex2-04-03-layer-copy.svg)

If you set `Ex_HasOwnGC` to widget and connect `ExCanvas` separately, renderer will prepare buffer according to widget size. `Culling4ST::layer()` subtracts the opaque area outside the layer from `extent` and obtains `copyRgn`. It curls separately inside the layer, so you can copy the child to the parent.

If a layer has a region to update, the renderer clears it with `CR_OPERATOR_CLEAR` and redraws the layer and its descendants. It then invokes the layer's draw function on the parent canvas. The following function returns true once the copy is complete. If it returns false, the caller draws the layer contents.

```cpp
#include <ex2.h>

bool copyLayer(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
    if (!w->canvas || w->canvas == target) return false;
    ExCairo cr(target, damage);
    ExCairo::Rect rc(w->calcRect());
    cr_set_source_surface(cr, w->canvas->gc.crs, rc.x, rc.y);
    cr_paint(cr);
    return true;
}
```

If only the position changes and the previous display range you moved includes a new range, you can reuse the existing pixel. If there is a newly revealed section, or if there is a `Ex_Rebuild` or update request left on the layer, draw it again. If the content changes with the move, call `damage()`.

### render4MT

[Compatible with `render4MT()`](../../../../libex2/exrender.cpp) calls `render()`. Use this function to create a separate drawing thread.

## 10. Pitfalls

| Item | Description |
| --- | --- |
| Error specifying opaque area | If you don't draw in the opaque area, or if you have a pixel drawn with translucent, the previous frame remains. If you're not sure, don't mark it. |
| Drawing bounds | Keep all painting inside `damage`. `ExCairo` clips automatically. When writing directly to `canvas->gc`, draw only inside `damage->boxes`. |
| Return value of `damage()` | Returns `uint32(-1)` for a hidden widget, 1 for an update already pending or an empty `visualRgn`, and 0 for a new update. A moving widget with its own canvas can request recalculation even when it returns 1. |
| Coordinate systems | `area` is relative to the parent. `extent`, `visualRgn`, and `damage` use window coordinates. `opaqueRgn` uses widget coordinates. Subtract `canvas->origin` when accessing canvas memory. |
| Power range | If you send each square in `painted.boxes`, the pixels to print will be reduced. Once you send `painted.extent`, it will send you to the empty part between the squares, but you can reduce the number of calls. |

## Wrapping up

When the front widget in the example is fully opaque, requesting an update on the hidden widget behind it never invokes the hidden widget's drawing callback. Marking only the top half as opaque causes the renderer to redraw the 3,000 exposed pixels below. If the updated region differs from what you expect, compare the declared opaque region with the pixels the widget actually paints opaquely.

The next article compares the widget tree that the renderer traverses with trees built from STL containers. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/libex2/exrender.cpp`,`exwidget.cpp`,`exregion.cpp`)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [Screen output in appdemo](appdemo-03.md#8-display-output-with-lcdout) · [Partial updates in appdemo2](appdemo2-06.md)
- License: GPL-2.0+
