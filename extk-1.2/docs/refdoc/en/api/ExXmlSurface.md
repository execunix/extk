# ExXmlSurface class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExXmlSurface.md)

The XML tag `<Surface>` displays a prompt until the first frame is presented. `ExXmlSurface` derives from [ExBasic](ExBasic.md) and receives frames through an internal [ExSurface](ExSurface.md).

[libex2/exux/exxmlsurface.h](../../../../libex2/exux/exxmlsurface.h) · [libex2/exux/exxmlsurface.cpp](../../../../libex2/exux/exxmlsurface.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setGeometry`](#setgeometry) · [`setPlaceholder`](#setplaceholder) · [`producer`](#producer) · [`present`](#present)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlSurface* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new widget’s parent.

**Library**

`libexux` → `libex2`

**Description**

The factory attaches the outer widget to the parent and initializes an `ExSurface` child to display frames. The prompt defaults to an empty string. After successful initialization, call [producer()](#producer) to obtain a publishing handle.

**Returns**

`create()` returns a pointer to the new `ExXmlSurface`. Returns `nullptr` if widget initialization fails. Object allocation failure throws `std::bad_alloc`. `uiClass()` returns `&ExXmlSurface::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setPlaceholder`](#setplaceholder) · [`producer`](#producer) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setGeometry

**Synopsis**

```cpp
#include <exux2.h>

void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`x` and `y` give the top-left position relative to the parent. `w` and `h` give the width and height. All four values are in pixels.

**Library**

`libexux` → `libex2`

**Description**

The frame display child starts at `(0, 0)` relative to its parent and matches the outer widget’s dimensions. Drawing scales the frame horizontally and vertically to fill the area when the source dimensions differ.

**Returns**

Returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`present`](#present) · [Examples](#examples)

## setPlaceholder

**Synopsis**

```cpp
#include <exux2.h>

void setPlaceholder(const std::string& text);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`text` is the UTF-8 prompt to display while waiting for the first frame.

**Library**

`libexux` → `libex2`

**Description**

The setter copies the prompt and requests a redraw. The prompt appears in the center until the first successful [present()](#present). Later changes to the prompt leave the frame unobstructed.

**Returns**

`setPlaceholder()` returns no value. `getPlaceholder()` returns a const reference to the stored prompt.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`present`](#present) · [Examples](#examples)

## producer

**Synopsis**

```cpp
#include <exux2.h>

ExSurface::Producer producer() const noexcept;
```

**Arguments**

None.

**Library**

`libexux` → `libex2`

**Description**

Obtain the handle on the GUI thread and pass only a copy of the handle to the worker. In the [publish()](ExSurface.md#producerpublish) callback, fill the entire borrowed image. Do not retain or reuse the image pointer after the callback returns.

**Returns**

Returns the inner `ExSurface` publishing handle by value. After widget destruction, `publish()` on an existing handle returns `false`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`present`](#present) · [`ExSurface::producer`](ExSurface.md#producer) · [Examples](#examples)

## present

**Synopsis**

```cpp
#include <exux2.h>

bool present();
```

**Arguments**

None.

**Library**

`libexux` → `libex2`

**Description**

Call this method from a GUI timer to select the latest newly published frame and request a redraw. The first successful swap also redraws the outer widget to remove the prompt behind translucent pixels. The display stays unchanged if no new frame is ready.

**Returns**

Returns `true` when the widget accepts a new frame and `false` when no new frame is available.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`producer`](#producer) · [`ExSurface::present`](ExSurface.md#present) · [Examples](#examples)

## Examples

Call `addPreview(parent)` on the GUI thread. If the returned `preview` is valid, copy the handle from `preview->producer()` to the worker and pass it to `publishBlue()`.

```cpp
#include <exux2.h>

ExXmlSurface* addPreview(ExWidget& parent) {
    auto* preview = ExXmlSurface::create(&parent);
    if (!preview) return nullptr;
    preview->setGeometry(8, 8, 320, 180);
    preview->setPlaceholder("Waiting for video");
    return preview;
}

bool publishBlue(ExSurface::Producer out) {
    return out.publish(160, 90, [](ExglCtx::Surface* image) {
        return image->fill(0xff2050c0U);
    });
}
```

After publication succeeds, call `preview->present()` from a GUI timer. The prompt disappears and the 320 × 180 pixel area turns blue. Further calls return `false` until another frame is published.
