# EtSurface API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtSurface.md)

`EtSurface` is an `ExWidget` that displays the latest completed Cairo frame. A worker paints the image and the GUI thread chooses when to display it.

[libextk/etsurface.h](../../../../libextk/etsurface.h) · [libextk/etsurface.cpp](../../../../libextk/etsurface.cpp)

[`init`](#init) · [`producer`](#producer) · [`Producer::publish`](#producerpublish) · [`present`](#present) · [`~EtSurface`](#etsurface)

## init

Initialize the widget and prepare to receive frames.

**Synopsis**

```cpp
#include <extk.h>

uint32 init(ExWidget* parent, const char* name = "EtSurface", const ExRect* area = nullptr);
```

**Arguments**

- `parent` — Parent widget. Pass `nullptr` to leave the widget unattached.
- `name` — Widget name. The default is `"EtSurface"`.
- `area` — Position and size relative to the parent. The widget copies the rectangle. Pass `nullptr` to keep the current geometry.

**Library**

`libextk` → `libex2`

**Description**

Each initialization retires previous handles and discards pending frames. The widget allocates images on demand and reuses images of the requested size. Up to three images serve as the writing, pending, and displayed frames.

The XML tag `<Surface>` creates an `EtXmlSurface`. Pass the handle from `producer()` to the worker thread and call `present()` on the GUI thread.

**Returns**

Returns `0`, the result of [ExWidget::init](ExWidget.md#init) in the current implementation.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`producer`](#producer) · [`present`](#present) · [EtXmlSurface](../../../../libextk/etxmlsurface.h) · [extkbldr guide](../app/extkbldr.md#description) · [Examples](#examples)

## producer

Get a handle to pass to a worker.

**Synopsis**

```cpp
#include <extk.h>

EtSurface::Producer producer() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

After `init()`, copy the handle by value from the GUI thread to the worker. A handle does not extend the lifetime of the widget. Keep the worker independent of the widget and its parent window.

**Returns**

Returns a copyable `EtSurface::Producer`. A handle obtained before initialization or after `destroy()` returns `false` from `publish()`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`init`](#init) · [`Producer::publish`](#producerpublish) · [`~EtSurface`](#etsurface) · [Examples](#examples)

## Producer::publish

Paint one image and make it the latest pending frame on success.

**Synopsis**

```cpp
#include <extk.h>

using Paint = std::function<bool(cr_surface_t*)>;
bool publish(int32 width, int32 height, const Paint& paint) const;
```

**Arguments**

- `width`, `height` — Source dimensions in pixels. Both values must be positive.
- `paint` — Function executed synchronously on the calling thread. Return `true` only after painting the entire image.

**Library**

`libextk` → `libex2`

**Description**

The callback borrows a reusable `CR_FORMAT_ARGB32` image. Its previous contents are unspecified. Release any context created with `cr_create()` using `cr_destroy()` before returning. Do not destroy the image or retain its pointer after the callback.

For direct pixel writes, use `cr_image_surface_get_data()` and `cr_image_surface_get_stride()`. On little-endian targets, the byte order is BGRA with premultiplied color channels. `publish()` calls `cairo_surface_flush()` before the callback and `cairo_surface_mark_dirty()` afterward.

A newer completed frame replaces any frame still waiting for the GUI. A failed attempt leaves the pending and displayed frames intact. Publishing neither posts an event to the GUI nor requests a redraw.

**Returns**

Returns `true` when the frame is queued. Returns `false` for an expired handle, invalid dimensions, an empty callback, another publication in progress, an image error, or a callback returning `false`. Exceptions from the callback propagate to the caller.

**Classification**

Frame production. May run on a worker. Only one call may publish at a time across handles for the same widget.

**See also**

[`producer`](#producer) · [`present`](#present) · [Examples](#examples)

## present

Select the latest completed frame and request a widget redraw.

**Synopsis**

```cpp
#include <extk.h>

bool present();
```

**Library**

`libextk` → `libex2`

**Description**

Poll from a GUI timer or another periodic GUI callback. When a new frame is available, the widget selects it and calls [damage()](ExWidget.md#damage). The next draw stretches it to the widget width and height, clipping the result to the damaged area.

By default, the image alpha reveals the widgets behind it. With `setOpaque(true)`, the widget paints a black background first, even before the first frame arrives.

**Returns**

Returns `true` if a new frame was selected. Display output happens later. Returns `false` when there is no pending frame.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`Producer::publish`](#producerpublish) · [ExTimer::start](ExTimer.md#start) · [ExWindow::render](ExWindow.md#render) · [Examples](#examples)

## ~EtSurface

Destroy the widget and invalidate its handles.

**Synopsis**

```cpp
#include <extk.h>

~EtSurface() noexcept override;
```

**Library**

`libextk` → `libex2`

**Description**

Calling [destroy()](ExWidget.md#destroy) on the widget or its parent also retires the handles. An in-flight callback may finish using the image but cannot publish to the retired widget. The widget does not wait for workers to exit. Stop timers and join threads owned by the application.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`producer`](#producer) · [ExWidget::destroy](ExWidget.md#destroy) · [Examples](#examples)

## Examples

![The worker publishes levels 64 and 192 before a GUI tick. The GUI selects 192.](img/EtSurface.svg)

Use an existing worker and GUI timer to display a reading as a bar. Keep a `LevelMeter` in the GUI and pass a copy of the handle returned by `setup(parent)` to the worker.

```cpp
#include <extk.h>

struct LevelMeter {
    EtSurface view;

    EtSurface::Producer setup(ExWidget& parent) {
        const ExRect area(12, 12, 256, 24);
        view.init(&parent, "level", &area);
        return view.producer();
    }

    bool onGuiTimer() { return view.present(); }
    void close() { view.destroy(); }
};

bool publishLevel(EtSurface::Producer out, uint8 level)
{
    return out.publish(256, 24, [level](cr_surface_t* image) {
        cr_t* cr = cr_create(image);
        cr_set_source_rgb(cr, 0.90, 0.93, 0.96);
        cr_paint(cr);
        cr_set_source_rgb(cr, 0.06, 0.55, 0.47);
        cr_rectangle(cr, 0., 0., 256. * level / 255., 24.);
        cr_fill(cr);
        const bool ok = cr_status(cr) == CR_STATUS_SUCCESS;
        cr_destroy(cr);
        return ok;
    });
}
```

Call `publishLevel(out, level)` on the worker for each new reading. If it publishes `64` and then `192` before the GUI timer calls `onGuiTimer()`, the bar fills to about 75%. Without a new reading, the next call returns `false`. On shutdown, stop the timer and call `close()` on the GUI thread.

[surface.cpp](../../../../libextk/tests/surface.cpp) · [Back to top](#etsurface-api) · [API index](README.md)
