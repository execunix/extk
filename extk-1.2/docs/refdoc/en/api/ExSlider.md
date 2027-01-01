# ExSlider class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSlider.md)

Press the horizontal track or drag the thumb to choose a value. `ExSlider` derives from [ExBasic](ExBasic.md) and sends the new integer with `ExEvent::Change`.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setMin`](#setmin) · [`setValue`](#setvalue)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExSlider() noexcept;
static ExSlider* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new control’s parent.

**Library**

`libexux` → `libex2`

**Description**

The XML tag is `<Slider>`. The left end represents the minimum and the right end represents the maximum. Set `onChange` to the handler name in XML to receive changes from user input.

Use [setGeometry()](ExBasic.md#setgeometry) to position and size the widget returned by `create()`. Destroy it with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the newly allocated `ExSlider`. `uiClass()` returns `&ExSlider::klass`.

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

The setters store the limits independently and preserve the current value. When the maximum is less than or equal to the minimum, the thumb stays at the left end and pointer input leaves the value unchanged. The XML properties `min`, `max`, and `value` accept integers from −1,000,000 to 1,000,000.

**Returns**

`getMin()` and `getMax()` return the lower and upper limits, respectively. The setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setValue`](#setvalue) · [ExProgressBar](ExProgressBar.md) · [Examples](#examples)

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

The thumb shows an out-of-range value at the nearer end. A press or drag maps the horizontal position on the track to a value within the limits and rounds it to the nearest integer.

When the slider has focus, Left and Down subtract one, and Right and Up add one. `Home` selects the minimum and `End` selects the maximum. Pointer and keyboard input emit `Change` only when the value changes.

**Returns**

`setValue()` returns no value. `getValue()` returns the stored value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setMin`](#setmin) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [Examples](#examples)

## Examples

On the GUI thread, create a volume slider with a range of 0 to 10.

```cpp
#include <exux2.h>

ExSlider* addVolume(ExWidget& parent) {
    auto* slider = ExSlider::create(&parent);
    slider->setGeometry(16, 16, 208, 28);
    slider->setMax(10);
    slider->setValue(5);
    return slider;
}
```

The thumb starts in the center. Focus the slider and press Right once to select 6. Press `End` to select 10 and move the thumb to the right end.
