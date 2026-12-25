# ExCanvas API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCanvas.md)

Manages a drawing buffer and Cairo context for a window or an offscreen image.

[libex2/excanvas.h](../../../../libex2/excanvas.h) · [libex2/excanvas.cpp](../../../../libex2/excanvas.cpp) · [libex2/exwidget.cpp](../../../../libex2/exwidget.cpp)

[`init`](#init) · [`resize`](#resize)

## init

**Synopsis**

```cpp
#include <ex.h>

bool init(ExWidget* widget);
bool init(int32 w, int32 h);
```

**Arguments**

- `widget` — Widget providing `area.u.sz`. Passing `nullptr` selects `ExApp::smSize`.
- `w`, `h` — Positive width and height in pixels.

**Library**

`libex2` · Cairo

**Description**

Releases the old buffer, creates a 32-bit ARGB image `gc`, a surface `gc.crs`, and a drawing context `cr`, then adds the full box to `update`. Paint the entire background because initial pixels are unspecified. Linux screen dimensions may be zero, so pass explicit dimensions or a laid-out widget.

The widget destructor deletes `canvas`. Allocate the canvas dynamically and transfer ownership to the window only after initialization succeeds.

**Returns**

Returns `true` when the buffer and context are ready, or `false` on allocation or Cairo setup failure. Check dimensions first because an empty size can still report success.

**Classification**

Window canvases on Linux and Windows. Use the GUI thread or serialize access with the `exWatchDisp` lock.

**See also**

[`resize`](#resize) · [`ExImage::init`](ExImage.md#init) · [`ExCairo::ExCairo`](ExCairo.md#excairo) · [Examples](#examples)

## resize

**Synopsis**

```cpp
#include <ex.h>

bool resize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — Positive width and height in pixels.

**Library**

`libex2` · Cairo

**Description**

Releases the old context and pixels first, then creates replacements. Discard borrowed pointers. The new full box is combined with the existing `update`, so previous bounds can remain after shrinking. Update the window layout separately and repaint the background.

**Returns**

Returns `true` on success. On failure it returns `false` and the old buffer is gone.

**Classification**

Window canvases on Linux and Windows. Use the GUI thread or serialize access with the `exWatchDisp` lock.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [Examples](#examples)

## Examples

Grow an offscreen canvas from 32 × 16 to 64 × 32 and repaint its entire background.

```cpp
#include <ex.h>
#include <cstdio>

int main() {
    ExCanvas canvas;
    if (!canvas.init(32, 16) || !canvas.resize(64, 32)) return 1;
    cr_set_source_rgb(canvas.cr, 0.1, 0.2, 0.3);
    cr_paint(canvas.cr);
    if (cr_status(canvas.cr) != CR_STATUS_SUCCESS) return 2;
    std::printf("%d x %d\n", canvas.gc.width, canvas.gc.height);
    return canvas.update.contain(ExBox(0, 0, 64, 32)) == Ex_OverlapIn ? 0 : 3;
}
```

Prints `64 x 32` and returns 0 if the update region covers the new buffer.

Set `example=ExCanvas` in [Run standalone examples](README.md#run-standalone-examples).

Attach a canvas once to a window that has none. After resizing, use `layout()` to reposition the children.

```cpp
#include <ex.h>
#include <memory>

bool attachCanvas(ExWindow& window) {
    if (window.canvas || window.area.empty()) return false;
    auto canvas = std::make_unique<ExCanvas>();
    if (!canvas->init(&window)) return false;
    window.canvas = canvas.release();
    return true;
}

bool resizeWindow(ExWindow& window, int32 w, int32 h) {
    if (!window.canvas || w <= 0 || h <= 0) return false;
    if (!window.canvas->resize(w, h)) return false;
    ExRect area(0, 0, w, h);
    window.layout(area);
    return true;
}
```

[Back to top](#excanvas-api) · [API index](README.md)
