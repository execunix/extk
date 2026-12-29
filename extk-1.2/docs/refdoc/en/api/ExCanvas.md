# ExCanvas class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCanvas.md)

Manage the buffer and EXGL context for drawing in a window or on an offscreen image.

[libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h) · [libex2/extk/excanvas.cpp](../../../../libex2/extk/excanvas.cpp) · [libex2/extk/exwidget.cpp](../../../../libex2/extk/exwidget.cpp)

[`dc`](#dc) · [`init`](#init) · [`createMemGC`](#creatememgc) · [`resize`](#resize) · [`frameFailed`](#framefailed)

## dc

**Synopsis**

```cpp
#include <extk2.h>

struct ExAppGl;
ExAppGl* dc = nullptr; // ExCanvas public member
```

**Library**

`libex2`

**Description**

The application defines `ExAppGl` and owns the object.
`libex2` forward-declares the type and stores the pointer.
The application checks `dc` in its `drawFunc` to choose a drawing method.
Default widgets continue to draw with EXGL.

`init()`, `resize()`, `ensureSize()`, and `deleteMemGC()` preserve the binding.
Use the current pixel pointer and stride of `gc` on each draw.
For Cairo, create [`AppGl`](AppGl.md#appgl) inside the callback and finish drawing before resizing.
Bind each canvas separately. Set `dc` to `nullptr` on every attached canvas before destroying the backend if the canvases remain alive.

**Value**

Pointer to the object attached by the application. Defaults to `nullptr`.

**Classification**

Public member for use on the GUI thread on Linux and Windows.

**See also**

[`init`](#init) · [`AppGl`](AppGl.md#appgl) · [Examples](#examples)

## init

**Synopsis**

```cpp
#include <extk2.h>

bool init(ExWidget* widget);
bool init(int32 w, int32 h);
bool init(int32 w, int32 h, ExImage::Buffer buffer);
```

**Arguments**

- `widget` — Widget providing `area.u.sz`. Passing `nullptr` selects `ExApp::smSize`.
- `w`, `h` — Positive width and height in pixels.
- `buffer` — Optional [caller-owned pixels](ExImage.md#init) with a fixed row stride.
  In this overload `w` and `h` specify the maximum drawing area.

**Library**

`libex2` · EXGL

**Description**

Without `buffer`, releases any old buffer and sets up a 32-bit ARGB image `gc`,
a surface `gc.crs` and a drawing context `cr`. Adds the full box to `update`.
All pixels in the internal buffer start at zero (transparent black). On Linux, screen dimensions may be zero.
Pass explicit dimensions or a widget whose layout is complete.

The `buffer` overload requires an empty canvas. It retains the caller's pixels, including
row padding, and sets `update` to the full image. Keep the pixels at a fixed address
until `deleteMemGC()` or destruction. Prepare the maximum size before entering the event loop.
EXGL keeps the drawing context in the canvas and uses fixed storage for drawing operations.
`cr` points to the canvas’s [`ExglCtx`](../../../../libex2/exgl/exglctx.h). `exgl_t` is an alias for `ExglCtx`. The application uses `AppGl` to manage the Cairo context.

The widget destructor deletes `canvas`. Allocate a canvas dynamically before transferring
it to a window, and keep borrowed pixels alive until the window releases the canvas.

**Returns**

Returns `true` when ready. Returns `false` if either dimension is nonpositive,
the supplied buffer is invalid, the canvas is already in use when binding a buffer,
or setup fails.

**Classification**

Window canvases on Linux and Windows. Use the GUI thread or serialize access with the `exWatchDisp` lock.

**See also**

[`resize`](#resize) · [`ExImage::init`](ExImage.md#init) · [`AppGl::AppGl`](AppGl.md#appgl) · [Examples](#examples)

## createMemGC

**Synopsis**

```cpp
#include <extk2.h>

virtual bool createMemGC(int32 width, int32 height);
virtual void deleteMemGC();
```

**Arguments**

- `width`, `height` — Positive width and height in pixels.

**Library**

`libex2`

**Description**

The default `createMemGC()` releases the existing context and image **before** validating the dimensions and preparing a new ARGB32 buffer. Both [`init(w, h)`](#init) and `init(widget)` call this function. Use [`resize()`](#resize) to stay within the existing buffer.

`deleteMemGC()` clears `cr` and the pixel binding in `gc` and resets the reserved width and height to zero. It frees owned pixels and leaves borrowed arrays and the app’s [`dc`](#dc) under their owners’ control. Release application drawing objects that reference the pixels before calling it.

**Returns**

`createMemGC()` returns `true` after preparing the buffer and context. Invalid dimensions or allocation failure return `false` and leave the previous buffer unavailable. `deleteMemGC()` returns no value.

**Classification**

Use on the GUI thread.

**See also**

[`init`](#init) · [`resize`](#resize) · [`ExImage::clear`](ExImage.md#clear) · [Examples](#examples)

## resize

**Synopsis**

```cpp
#include <extk2.h>

bool resize(int32 w, int32 h);
bool ensureSize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — Positive width and height in pixels.

**Library**

`libex2` · EXGL

**Description**

Finish using the app’s [`AppGl`](AppGl.md#appgl) and surfaces that reference the existing pixels before calling either function. On success, `update` covers the new extent starting at `origin`.

`resize()` works within the reserved width and height and preserves the pixels and stride. Row padding does not count toward the reserved width.

`ensureSize()` first tries `resize()`. It leaves borrowed arrays in place. If the internal buffer is absent or too small, `ensureSize()` checks the requested dimensions and bounds. Once these checks pass, it releases any existing internal buffer and calls [`createMemGC()`](#creatememgc) to prepare a new one. It does not copy the previous image.

**Returns**

Returns `true` on success. Both functions return `false` for nonpositive dimensions or if adding the dimensions to `origin` would exceed `INT32_MAX`. With no context or insufficient reserved space, `resize()` also returns `false` and preserves the size. After releasing the old buffer, `ensureSize()` returns `false` if the additional width check or allocation in `createMemGC()` fails. The old buffer is lost and `cr` remains unavailable until a successful retry.

**Classification**

Window canvases on Linux and Windows. Use the GUI thread or serialize access with the `exWatchDisp` lock.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [Examples](#examples)

## frameFailed

**Synopsis**

```cpp
#include <extk2.h>

bool frameFailed() const noexcept;
```

**Library**

`libex2`

**Description**

Check this canvas after calling [`ExRender::render()`](ExRender.md#render) directly.
A failed frame may contain partial pixel updates. Skip presentation and saving until rendering succeeds.
The next successful full repaint clears the flag.

**Returns**

Returns `true` if the last render discarded a frame because of a shared region storage error, a clip region overflow, or a private canvas resize failure. Initially `false`.

**Classification**

Query on the GUI thread on Linux and Windows.

**See also**

[`ExWindow::render`](ExWindow.md#render) · [`ExRegion::poolFailed`](ExRegion.md#exregion) · [`ExHost::renderPng`](ExHost.md#renderpng)

## Examples

Reserve a 64 × 32 offscreen canvas on either renderer.
Shrink to 32 × 16, grow to the maximum and repaint the background.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    uint32 pixels[64 * 32]{};
    ExCanvas canvas;
    if (!canvas.init(64, 32, {pixels, sizeof(pixels)}) ||
        !canvas.resize(32, 16) || !canvas.resize(64, 32)) return 1;
    Exgl gl(&canvas, nullptr);
    exgl_set_source_rgb(gl, 0.1, 0.2, 0.3);
    exgl_paint(gl);
    if (exgl_status(gl) != EXGL_STATUS_SUCCESS) return 2;
    std::printf("%d x %d\n", canvas.gc.width, canvas.gc.height);
    return canvas.update.contain(ExBox(0, 0, 64, 32)) == Ex_OverlapIn ? 0 : 3;
}
```

Prints `64 x 32` and returns 0 if the update region covers the new buffer.

Set `example=ExCanvas` in [Run standalone examples](README.md#run-standalone-examples).

Attach a canvas once to a window that has none. After resizing, use `layout()` to reposition the children.

```cpp
#include <extk2.h>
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

The same callback draws with EXGL first and with `AppGl` after the application attaches its backend.
Compile the example with `-DCONF_CAIRO=1` and link the [app’s Cairo implementation](AppGl.md#appgl) to draw with Cairo into the same `gc` on the second call.

```cpp
#include <extk2.h>
#include <appgl.h>

struct ExAppGl {
    void draw(ExCanvas* canvas, const ExRegion* damage) {
        AppGl app(canvas, damage);
        app.fill_rect_rgba(0, 0, 8, 8, AppGl::Color(0., 1., 0.));
    }
};

void drawTile(ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage) {
    if (canvas->dc) return canvas->dc->draw(canvas, damage);
    Exgl gl(canvas, damage);
    gl.fill_rect_rgba(0, 0, 8, 8, Exgl::Color(1., 0., 0.));
}

int main() {
    ExAppGl backend;
    ExCanvas canvas;
    if (!canvas.init(8, 8)) return 1;
    drawTile(&canvas, nullptr, nullptr);
    canvas.dc = &backend;
    drawTile(&canvas, nullptr, nullptr);
    canvas.dc = nullptr;
    uint32 pixel = 0;
    return canvas.gc.getPixel(0, 0, pixel) && pixel == 0xff00ff00U ? 0 : 2;
}
```

[Back to top](#excanvas-class) · [API index](README.md)
