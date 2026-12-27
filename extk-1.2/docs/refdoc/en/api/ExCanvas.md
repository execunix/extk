# ExCanvas API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCanvas.md)

Manage the drawing buffer and the Cairo or EXGL context used to draw in a window or an offscreen image.

[libex2/excanvas.h](../../../../libex2/excanvas.h) · [libex2/excanvas.cpp](../../../../libex2/excanvas.cpp) · [libex2/exwidget.cpp](../../../../libex2/exwidget.cpp)

[`init`](#init) · [`resize`](#resize)

## init

**Synopsis**

```cpp
#include <ex2.h>

bool init(ExWidget* widget);
bool init(int32 w, int32 h);
```

**Arguments**

- `widget` — Widget providing `area.u.sz`. Passing `nullptr` selects `ExApp::smSize`.
- `w`, `h` — Positive width and height in pixels.

**Library**

`libex2` · Cairo / EXGL

**Description**

Releases the old buffer, creates a 32-bit ARGB image `gc`, a surface `gc.crs`, and a drawing context `cr`, then adds the full box to `update`. Initial pixel values are unspecified, so paint the entire background. On Linux, screen dimensions may be zero. Pass explicit dimensions or a widget whose layout is complete.

The widget destructor deletes `canvas`. Allocate the canvas dynamically and transfer ownership to the window only after initialization succeeds.

**Returns**

Returns `true` when the buffer and context are ready. Returns `false` if either dimension is zero or negative or if buffer or context setup fails.

**Classification**

Window canvases on Linux and Windows. Use the GUI thread or serialize access with the `exWatchDisp` lock.

**See also**

[`resize`](#resize) · [`ExImage::init`](ExImage.md#init) · [`ExCairo::ExCairo`](ExCairo.md#excairo) · [Examples](#examples)

## resize

**Synopsis**

```cpp
#include <ex2.h>

bool resize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — Positive width and height in pixels.

**Library**

`libex2` · Cairo / EXGL

**Description**

Cairo releases the old context and pixel buffer before creating replacements. Discard any pointers to the old resources. Cairo combines the new full box with the existing `update`, so previous bounds can remain after shrinking.

EXGL retains the buffer and row stride from `init()`. On resize, EXGL sets `update` to the entire new area starting at `origin`. With either renderer, update the `ExWindow` layout separately and repaint the background.

**Returns**

Returns `true` on success and `false` on failure. A failed Cairo resize discards the old buffer. EXGL leaves the canvas unchanged if it is uninitialized or if the requested dimensions are invalid or exceed the reserved capacity.

**Classification**

Window canvases on Linux and Windows. Use the GUI thread or serialize access with the `exWatchDisp` lock.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [Examples](#examples)

## Examples

In a Cairo build, grow an offscreen canvas from 32 × 16 to 64 × 32 and repaint its entire background. To test the same size change with EXGL, reserve space with `init(64, 32)`, shrink the canvas with `resize(32, 16)`, and then enlarge it again.

```cpp
#include <ex2.h>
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
#include <ex2.h>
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
