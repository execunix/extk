# ExCanvas class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCanvas.md)

Manage the buffer and EXGL context for drawing in a window or on an offscreen image.

[libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h) · [libex2/extk/excanvas.cpp](../../../../libex2/extk/excanvas.cpp) · [libex2/extk/exwidget.cpp](../../../../libex2/extk/exwidget.cpp)

[`fbo`](#fbo) · [`gc()`](#gc) · [`prepare()`](#prepare) · [`dc`](#dc) · [`init`](#init) · [`createMemGC`](#creatememgc) · [`resize`](#resize) · [`isReady`](#isready-covers) · [`covers`](#isready-covers) · [`frameFailed`](#framefailed)

## fbo

**Synopsis**

```cpp
#include <extk2.h>

ExImage fbo; // ExCanvas public member
```

**Library**

`libex2`

**Description**

The EXGL context returned by `gc()` draws into `fbo`.
Read the pixel address from `fbo.bits` and the row stride in bytes from `fbo.bpl`.
Read both values on each draw because [`ensureSize()`](#resize) can replace the internal buffer.

**Value**

The [image](ExImage.md) manages a pixel buffer owned by the canvas or borrowed from the caller. Supply premultiplied ARGB32 pixels for external buffers too.

**Classification**

A public member for use on the GUI thread on Linux and Windows.

**See also**

[`init`](#init) · [`resize`](#resize) · [`dc`](#dc) · [Examples](#examples)

## gc

**Synopsis**

```cpp
#include <extk2.h>

ExglCtx& gc() noexcept;
template<class T> T& gc() noexcept;
```

**Arguments**

`T` is `ExglCtx` or `AppGl` from `<appgl.h>`.

**Library**

`libex2` · [AppGl](AppGl.md#appgl)

**Description**

`gc()` and `gc<ExglCtx>()` return the same embedded EXGL context. Apps that use Cairo borrow a separate Cairo context with `gc<AppGl>()` after [`prepare<AppGl>()`](#prepare) succeeds. Requesting an unprepared `AppGl` calls `std::terminate()`.

Accessors leave state and pixels unchanged. After `saveDraw()` succeeds, call `identityMatrix()` and `clip(damage)` for EXGL or `cairo_identity_matrix(gl)` and `gl.clip(damage)` for Cairo. Call `restoreDraw()` on every exit, including early returns and exceptions. When alternating between backends, finish each drawing segment before starting the next.

**Returns**

A borrowed reference owned by the canvas. Borrow it again after changing the buffer. Never destroy a borrowed context.

**Classification**

Linux, Windows. `exWatchDisp`.

**See also**

[prepare](#prepare) · [ExglCtx](AppGl.md#exglctx) · [Examples](#examples)

## prepare

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

template<class T> bool prepare() noexcept;
```

**Arguments**

Use `ExglCtx` or the application’s `AppGl` as `T`.

**Library**

`libex2` · [AppGl](AppGl.md#appgl)

**Description**

EXGL checks that the buffer is ready. In Cairo builds, `prepare<AppGl>()` attaches a context to the same `fbo` and reuses it on subsequent calls. Prepare it again after resizing or replacing the buffer. Keep the buffer stable during drawing. Follow the same sequence for offscreen images and font measurement.

**Returns**

Returns `true` when the context is ready. Skip drawing on failure.

**Classification**

Linux, Windows. `exWatchDisp`.

**See also**

[gc](#gc) · [Examples](#examples)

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
Use the current pixel pointer and stride of `fbo` on each draw.
After `canvas->prepare<AppGl>()` succeeds, borrow [AppGl](AppGl.md#appgl) with `canvas->gc<AppGl>()` inside the callback.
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

Without `buffer`, releases any old buffer and sets up a 32-bit ARGB image `fbo`. On success, replaces `update` with the full image bounds starting at `origin`.
All pixels in the internal buffer start at zero (transparent black). On Linux, screen dimensions may be zero.
Pass explicit dimensions or a widget whose layout is complete.

The `buffer` overload requires an empty canvas. It retains the caller's pixels, including
row padding, and sets `update` to the full image bounds starting at `origin`. Keep the pixels at a fixed address
until `deleteMemGC()` or destruction. Prepare the maximum size before entering the event loop.
The canvas owns the EXGL context. For Cairo, call `prepare<AppGl>()` after initializing the buffer.

The widget destructor deletes `canvas`. Allocate a canvas dynamically before transferring
it to a window, and keep borrowed pixels alive until the window releases the canvas.

**Returns**

Returns `true` when ready. Returns `false` if either dimension is nonpositive,
adding the dimensions to `origin` would exceed `INT32_MAX`, the supplied buffer is invalid,
the canvas is already in use when binding a buffer,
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

The default `createMemGC()` checks the dimensions, buffer size, and bounds relative to `origin`. If the checks pass, it allocates a new ARGB32 buffer before releasing the existing context and image. Both [`init(w, h)`](#init) and `init(widget)` call this function. Use [`resize()`](#resize) to stay within the existing buffer.

`deleteMemGC()` clears the pixel binding in `fbo` and resets the reserved width and height to zero. It frees owned pixels and leaves borrowed arrays and the app’s [`dc`](#dc) under their owners’ control. Release application drawing objects that reference the pixels before calling it.

**Returns**

`createMemGC()` returns `true` after preparing the buffer and context. Invalid dimensions, invalid bounds, or allocation failure return `false` and leave the existing buffer intact. [`ensureSize()`](#resize) releases the previous buffer before requesting a replacement. `deleteMemGC()` returns no value.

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

Returns `true` on success. Both functions return `false` for nonpositive dimensions or if adding the dimensions to `origin` would exceed `INT32_MAX`. With no buffer or insufficient reserved space, `resize()` also returns `false` and preserves the size. If a size or bounds check fails, `ensureSize()` returns `false` and preserves the existing buffer. If creating the replacement fails after releasing the old buffer, `ensureSize()` returns `false` and `isReady()` returns `false` until a successful retry.

**Classification**

Window canvases on Linux and Windows. Use the GUI thread or serialize access with the `exWatchDisp` lock.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [Examples](#examples)

## isReady, covers

**Synopsis**

```cpp
#include <extk2.h>

bool isReady() const noexcept;
bool covers(const ExBox& box) const noexcept;
```

**Arguments**

- `box` — Rectangle in window coordinates.

**Library**

`libex2`

**Description**

`isReady()` checks that the canvas has reserved storage and that the ARGB32 pixel buffer in `fbo` has valid dimensions and stride.
`covers()` uses `origin` and the current logical dimensions. Unused capacity and row padding do not count.
Neither function changes drawing state or damage. Use [`frameFailed()`](#framefailed) to check the last frame.

**Returns**

`isReady()` returns `true` when the drawing target is ready. `covers()` returns `true` only when the canvas is ready and contains the entire nonempty `box`.

**Classification**

Use on the GUI thread on Linux and Windows.

**See also**

[`init`](#init) · [`resize`](#resize) · [`ExWindow::render`](ExWindow.md#render)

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

Returns `true` if the last render discarded a frame because the root buffer was unavailable or too small, shared region storage failed, a clip region overflowed, or a private canvas resize failed. Initially `false`.

The renderer also discards a partial frame if a drawing state cannot be saved or restored.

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
    if (!canvas.isReady() || !canvas.covers(ExBox(0, 0, 64, 32))) return 1;
    auto& gl = canvas.gc();
    if (!gl.saveDraw()) return 2;
    gl.identityMatrix();
    gl.clip(nullptr);
    gl.setSourceRgb(0.1, 0.2, 0.3);
    gl.paint();
    const bool ok = gl.status() == ExglStatus::Ok;
    gl.restoreDraw();
    if (!ok) return 2;
    std::printf("%d x %d\n", canvas.fbo.width, canvas.fbo.height);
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
Compile the example with `-DCONF_CAIRO=1` and link the [app’s Cairo implementation](AppGl.md#appgl) to draw with Cairo into the same `fbo` on the second call.

```cpp
#include <extk2.h>
#if CONF_CAIRO
#include <appgl.h>
#endif

struct ExAppGl {
    void draw(ExCanvas* canvas, const ExRegion* damage) {
#if CONF_CAIRO
        if (!canvas->prepare<AppGl>()) return;
        AppGl& gl = canvas->gc<AppGl>();
        if (!gl.saveDraw()) return;
        cairo_identity_matrix(gl);
        gl.clip(damage);
        cairo_set_source_rgb(gl, 0., 1., 0.);
        cairo_rectangle(gl, 0, 0, 8, 8);
        cairo_fill(gl);
#else
        ExglCtx& gl = canvas->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(0, 0, 8, 8, ExglColor(0., 1., 0.));
#endif
        gl.restoreDraw();
    }
};

void drawTile(ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage) {
    if (canvas->dc) return canvas->dc->draw(canvas, damage);
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.fill_rect_rgba(0, 0, 8, 8, ExglColor(1., 0., 0.));
    gl.restoreDraw();
}

int main() {
    ExAppGl backend;
    ExCanvas canvas;
    if (!canvas.init(8, 8)) return 1;
    ExDrawFunc draw;
    if (!draw.bind(drawTile)) return 2;
    const ExRegion damage(ExBox(0, 0, 8, 8));
    draw(&canvas, nullptr, &damage);
    canvas.dc = &backend;
    draw(&canvas, nullptr, &damage);
    canvas.dc = nullptr;
    uint32 pixel = 0;
    return canvas.fbo.getPixel(0, 0, pixel) && pixel == 0xff00ff00U ? 0 : 2;
}
```

[Back to top](#excanvas-class) · [API index](README.md)
