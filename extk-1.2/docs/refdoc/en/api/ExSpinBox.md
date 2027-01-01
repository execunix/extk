# ExSpinBox class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSpinBox.md)

Press `−` or `+` beside the number to decrease or increase it by one step. Hold the button to keep changing the value in the same direction. `ExSpinBox` derives from [ExBasic](ExBasic.md) and can display a unit after the number.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setMin`](#setmin) · [`setStep`](#setstep) · [`setValue`](#setvalue) · [`setSuffix`](#setsuffix) · [`stepBy`](#stepby)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExSpinBox() noexcept;
static ExSpinBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new control’s parent.

**Library**

`libexux` → `libex2`

**Description**

The XML tag is `<SpinBox>`. The value and unit appear between the decrement button on the left and the increment button on the right. Pressing the center leaves the number unchanged.

Use [setGeometry()](ExBasic.md#setgeometry) to position and size the widget returned by `create()`. Destroy it with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the newly allocated `ExSpinBox`. `uiClass()` returns `&ExSpinBox::klass`.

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

The setters store the limits independently and preserve the current value. When the maximum is lower than the minimum, `stepBy()` leaves the value unchanged. The XML properties `min`, `max`, and `value` accept integers from −1,000,000 to 1,000,000.

**Returns**

`getMin()` and `getMax()` return the lower and upper limits, respectively. The setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`stepBy`](#stepby) · [Examples](#examples)

## setStep

**Synopsis**

```cpp
#include <exux2.h>

void setStep(int32 v) noexcept;
int32 getStep() const noexcept;
```

**Arguments**

`v` is the step size. The default is `1`.

**Library**

`libexux` → `libex2`

**Description**

The XML property `step` accepts values from 1 to 1,000,000. In C++, `setStep()` stores the supplied integer. If the stored step is below 1, the buttons, arrow keys, and `stepBy()` use a step size of 1.

**Returns**

`setStep()` returns no value. `getStep()` returns the stored step size.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`stepBy`](#stepby) · [`setValue`](#setvalue) · [Examples](#examples)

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

When the spin box has focus, Left and Down decrease the value by one step, and Right and Up increase it by one step. `Home` selects the minimum and `End` selects the maximum. If keyboard input changes the value, `Change` carries the new value.

**Returns**

`setValue()` returns no value. `getValue()` returns the stored value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setMin`](#setmin) · [`stepBy`](#stepby) · [Examples](#examples)

## setSuffix

**Synopsis**

```cpp
#include <exux2.h>

void setSuffix(const std::string& v);
const std::string& getSuffix() const noexcept;
```

**Arguments**

`v` is the UTF-8 string to append to the number. The default is an empty string.

**Library**

`libexux` → `libex2`

**Description**

The control appends the suffix directly to the number. Include a leading space, as in `" rpm"`, to separate the unit from the value. Changing the suffix preserves the stored value and step size.

**Returns**

`setSuffix()` returns no value. `getSuffix()` returns a const reference to the stored string.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`ExBasic::setFont`](ExBasic.md#setfont) · [Examples](#examples)

## stepBy

**Synopsis**

```cpp
#include <exux2.h>

bool stepBy(int32 dir);
```

**Arguments**

Pass `-1` for `dir` to decrease the value by one step or `1` to increase it by one step.

**Library**

`libexux` → `libex2`

**Description**

The function adds `dir × max(1, step)` to the current value and clamps the result to the range. If the value changes, it requests a redraw and sends the new value with `ExEvent::Change`. A button press and each subsequent repeat call this function.

**Returns**

Returns `true` if the value changes. If `dir` is zero, the maximum is below the minimum, or the result equals the current value, the function returns `false` without emitting an event.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setStep`](#setstep) · [`ExBasic::on`](ExBasic.md#on) · [Examples](#examples)

## Examples

On the GUI thread, create a spin box that adjusts rotational speed in steps of 50.

```cpp
#include <exux2.h>

ExSpinBox* addSpeed(ExWidget& parent) {
    auto* speed = ExSpinBox::create(&parent);
    speed->setGeometry(16, 16, 208, 44);
    speed->setMax(1000);
    speed->setStep(50);
    speed->setValue(975);
    speed->setSuffix(" rpm");
    return speed;
}
```

The display starts at `975 rpm`. Calling `speed->stepBy(1)` displays the maximum, `1000 rpm`, and returns `true`. Repeating the call returns `false`.
