# ExProgressBar class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExProgressBar.md)

The bar fills from the left in proportion to the work completed. `ExProgressBar` derives from [ExBasic](ExBasic.md). Use [ExSlider](ExSlider.md) for a value the user can adjust.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setMin`](#setmin) · [`setValue`](#setvalue)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExProgressBar() noexcept;
static ExProgressBar* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new control’s parent.

**Library**

`libexux` → `libex2`

**Description**

The XML tag is `<ProgressBar>`. The control is read-only and exposes no XML events. When enabled, it fills the completed portion with the specified foreground color. A foreground color of `0` selects the theme accent.

Use [setGeometry()](ExBasic.md#setgeometry) to position and size the widget returned by `create()`. Destroy it with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the newly allocated `ExProgressBar`. `uiClass()` returns `&ExProgressBar::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setMin`](#setmin) · [`ExBasic::setProp`](ExBasic.md#setprop) · [Examples](#examples)

## setMin

**Synopsis**

```cpp
#include <exux2.h>

void setMin(int32 v);
int32 getMin() const noexcept;
void setMax(int32 v);
int32 getMax() const noexcept;
```

**Arguments**

Pass the lower limit to `setMin()` and the upper limit to `setMax()`. The default range is 0 to 100.

**Library**

`libexux` → `libex2`

**Description**

The setters store the limits independently and preserve the current value. The bar stays empty when the maximum is less than or equal to the minimum. The XML properties `min`, `max`, and `value` accept integers from −1,000,000 to 1,000,000.

**Returns**

`getMin()` and `getMax()` return the lower and upper limits, respectively. The setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`ExBasic::setBg`](ExBasic.md#setbg) · [Examples](#examples)

## setValue

**Synopsis**

```cpp
#include <exux2.h>

void setValue(int32 v);
int32 getValue() const noexcept;
```

**Arguments**

`v` is the integer to store. The initial value is `0`.

**Library**

`libexux` → `libex2`

**Description**

`setValue()` stores the supplied value even if it falls outside the range and requests a redraw without emitting `ExEvent::Change`.

When the maximum exceeds the minimum, the fill fraction is `(value - min) / (max - min)`. Drawing limits the fraction to the interval from 0 to 1. Setting 120 in a range of 0 to 100 fills the bar and makes `getValue()` return 120.

**Returns**

`setValue()` returns no value. `getValue()` returns the stored value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setMin`](#setmin) · [ExSlider](ExSlider.md) · [Examples](#examples)

## Examples

On the GUI thread, show that three of eight files have been copied.

```cpp
#include <exux2.h>

ExProgressBar* addCopyProgress(ExWidget& parent) {
    auto* bar = ExProgressBar::create(&parent);
    bar->setGeometry(16, 16, 240, 12);
    bar->setMax(8);
    bar->setValue(3);
    return bar;
}
```

The bar starts at 37.5%. After the next file finishes copying, call `bar->setValue(4)` on the GUI thread to fill half the bar.
