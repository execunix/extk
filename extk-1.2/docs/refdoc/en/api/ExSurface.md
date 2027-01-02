# ExSurface class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSurface.md)

`ExSurface` is an `ExWidget` that displays the latest completed ARGB32 frame. A worker paints the image and the GUI thread chooses when to display it.

[libex2/exux/exsurface.h](../../../../libex2/exux/exsurface.h) · [libex2/exux/exsurface.cpp](../../../../libex2/exux/exsurface.cpp)

[`init`](#init) · [`producer`](#producer) · [`Producer::publish`](#producerpublish) · [`present`](#present) · [`~ExSurface`](#exsurface) · [`ExXmlSurface`](#exxmlsurface)

## init

Initialize the widget and prepare to receive frames.

**Synopsis**

```cpp
#include <exux2.h>

uint32 init(ExWidget* parent, const char* name = "ExSurface", const ExRect* area = nullptr);
```

**Arguments**

- `parent` — Parent widget. Pass `nullptr` to leave the widget unattached.
- `name` — Widget name. The default is `"ExSurface"`.
- `area` — Position and size relative to the parent. The widget copies the rectangle. Pass `nullptr` to keep the current geometry.

**Library**

`libexux` → `libex2`

**Description**

Each initialization retires previous handles and discards pending frames. The widget allocates images on demand and reuses images of the requested size. Up to three images serve as the writing, pending, and displayed frames.

The XML tag `<Surface>` creates an [`ExXmlSurface`](#exxmlsurface). Pass the handle from `producer()` to the worker thread and call `present()` on the GUI thread.

**Returns**

Returns `0` if [`ExWidget::init()`](ExWidget.md#init) succeeds or `1` if it cannot store the widget name. Failure leaves the widget without a new frame queue. Both `publish()` and `present()` return `false` until initialization succeeds.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`producer`](#producer) · [`present`](#present) · [ExXmlSurface](../../../../libex2/exux/exxmlsurface.h) · [extkbldr guide](../app/extkbldr.md#description) · [Examples](#examples)

## producer

Get a handle to pass to a worker.

**Synopsis**

```cpp
#include <exux2.h>

ExSurface::Producer producer() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

After `init()`, copy the handle by value from the GUI thread to the worker. A handle does not extend the lifetime of the widget. Keep the worker independent of the widget and its parent window.

**Returns**

Returns a copyable `ExSurface::Producer`. A handle obtained before initialization or after `destroy()` returns `false` from `publish()`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`init`](#init) · [`Producer::publish`](#producerpublish) · [`~ExSurface`](#exsurface) · [Examples](#examples)

## Producer::publish

Paint one image and make it the latest pending frame on success.

**Synopsis**

```cpp
#include <exux2.h>

using Paint = std::function<bool(ExImage*)>;
bool publish(int32 width, int32 height, const Paint& paint) const;
```

**Arguments**

- `width`, `height` — Source dimensions in pixels. Both values must be positive.
- `paint` — Function executed synchronously on the calling thread. Return `true` only after painting the entire image.

**Library**

`libexux` → `libex2`

**Description**

The callback borrows a reusable `ExglFormat::Argb32` image. Its previous contents are unspecified. Release any context created with `ExglCtx::create()` using `ExglCtx::destroy()` before returning. Do not destroy the image or retain its pointer after the callback.

Row y starts at `image->bits + y * image->bpl`. Little-endian systems store premultiplied ARGB32 pixels in BGRA byte order. Convert straight colors once with [`ExImage::premultiplyArgb()`](ExImage.md#premultiplyargb) before writing them. After the callback, `publish()` calls [`ExglSurface::markDirty()`](ExglSurface.md#markdirty).

A newer completed frame replaces any frame still waiting for the GUI. A failed attempt leaves the pending and displayed frames intact. Publishing neither posts an event to the GUI nor requests a redraw.

`paint` runs outside the frame exchange lock. If the GUI destroys or reinitializes the widget during painting, the callback can finish, but the producer skips publication to the retired queue and `publish()` returns `false`.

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
#include <exux2.h>

bool present();
```

**Library**

`libexux` → `libex2`

**Description**

Poll from a GUI timer or another periodic GUI callback. When a new frame is available, the widget selects it and calls [damage()](ExWidget.md#damage). The next draw stretches it to the widget width and height, clipping the result to the damaged area.

By default, the image alpha reveals the widgets behind it. With `setOpaque(true)`, the widget paints a black background first, even before the first frame arrives.

**Returns**

Returns `true` if a new frame was selected. Display output happens later. Returns `false` when there is no pending frame.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`Producer::publish`](#producerpublish) · [ExTimer::start](ExTimer.md#start) · [ExWindow::render](ExWindow.md#render) · [Examples](#examples)

## ~ExSurface

Destroy the widget and invalidate its handles.

**Synopsis**

```cpp
#include <exux2.h>

~ExSurface() noexcept override;
```

**Library**

`libexux` → `libex2`

**Description**

Calling [destroy()](ExWidget.md#destroy) on the widget or its parent also retires the handles. An in-flight callback may finish using the image but cannot publish to the retired widget. The widget does not wait for workers to exit. Stop timers and join threads owned by the application.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`producer`](#producer) · [ExWidget::destroy](ExWidget.md#destroy) · [Examples](#examples)

## ExXmlSurface

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlSurface* create(ExWidget* parent);
void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
const std::string& getPlaceholder() const noexcept;
void setPlaceholder(const std::string& text);
ExSurface::Producer producer() const noexcept;
bool present();
```

**Arguments**

`parent` is the parent widget. `x`, `y`, `w`, and `h` give its child’s position and size. `text` is the message to display while waiting for the first frame.

**Library**

`libexux` → `libex2`

**Description**

XML `<Surface>` creates an [ExXmlSurface](../../../../libex2/exux/exxmlsurface.h). Resizing with `setGeometry()` also resizes its inner `ExSurface`. Pass only a copy of the handle from [producer()](#producer) to a worker. Call `present()` on the GUI thread.

[Presenting the first frame](../../../../libex2/exux/exxmlsurface.cpp) also redraws the outer widget. The placeholder disappears even under a translucent frame. Later calls to `setPlaceholder()` update the stored text without replacing the frame.

**Returns**

`create()` returns the new widget, or `nullptr` if initialization fails. `getPlaceholder()` returns a const reference to the text, and `producer()` returns a frame producer handle. `present()` returns `true` only when it takes a new frame. Setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExXmlSurface`](ExXmlSurface.md) · [`ExSurface::Producer::publish`](#producerpublish) · [`ExSurface::present`](#present) · [`ExBasic`](ExBasic.md) · [Examples](#examples)

## Examples

The `paint` callback receives an `ExImage*`. Start at `bits` and advance by `bpl` bytes per row.

![The worker publishes levels 64 and 192 before a GUI tick. The GUI selects 192.](img/ExSurface.svg)

Use an existing worker and GUI timer to display a reading as a bar. Keep a `LevelMeter` in the GUI and pass a copy of the handle returned by `setup(parent)` to the worker.

```cpp
#include <exux2.h>

struct LevelMeter {
    ExSurface view;

    ExSurface::Producer setup(ExWidget& parent) {
        const ExRect area(12, 12, 256, 24);
        if (view.init(&parent, "level", &area) != 0U) return {};
        return view.producer();
    }

    bool onGuiTimer() { return view.present(); }
    void close() { view.destroy(); }
};

bool publishLevel(ExSurface::Producer out, uint8 level)
{
    return out.publish(256, 24, [level](ExImage* image) {
        ExglCtx* const gc = ExglCtx::create(image);
        if (!gc) return false;
        gc->setSourceRgb(0.90, 0.93, 0.96);
        gc->paint();
        gc->setSourceRgb(0.06, 0.55, 0.47);
        gc->rectangle(0., 0., 256. * level / 255., 24.);
        gc->fill();
        const bool ok = ExglCtx::statusOf(gc) == ExglStatus::Ok;
        ExglCtx::destroy(gc);
        return ok;
    });
}
```

Call `publishLevel(out, level)` on the worker for each new reading. If it publishes `64` and then `192` before the GUI timer calls `onGuiTimer()`, the bar fills to about 75%. Without a new reading, the next call returns `false`. On shutdown, stop the timer and call `close()` on the GUI thread.

[surface.cpp](../../../../libex2/exux/tests/surface.cpp) · [Back to top](#exsurface-class) · [API index](README.md)
