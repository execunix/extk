# ExGauge class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExGauge.md)

`ExGauge` derives from [ExBasic](ExBasic.md) and displays a reading as a 270-degree arc with a number in the center. Its XML tag is `<Gauge>`.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setValue`](#setvalue) · [`setThickness`](#setthickness) · [`setSuffix`](#setsuffix)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExGauge() noexcept;
static ExGauge* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new widget’s parent.

**Library**

`libextk` → `libex2`

**Description**

The initial range is 0 to 100 and the value starts at 0. The gauge is read-only for the user. Update it with [setValue()](#setvalue) in an input handler or timer. If either dimension is less than eight pixels, the gauge draws only its frame and background.

**Returns**

`create()` returns a pointer to the new `ExGauge`. Object allocation failure throws `std::bad_alloc`. `uiClass()` returns `&ExGauge::klass`.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`setValue`](#setvalue) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setValue

**Synopsis**

```cpp
#include <exux2.h>

void setMin(int32 v);
int32 getMin() const noexcept;
void setMax(int32 v);
int32 getMax() const noexcept;
void setValue(int32 v);
int32 getValue() const noexcept;
```

**Arguments**

`v` is the minimum, maximum, or current reading, depending on the setter.

**Library**

`libextk` → `libex2`

**Description**

The arc is empty at or below the minimum and full at or above the maximum. If the maximum is less than or equal to the minimum, the arc stays empty. Changing the range preserves the stored reading and the number displayed in the center.

**Returns**

The getters return the stored minimum, maximum, and current reading, respectively. The setters return no value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setThickness`](#setthickness) · [`setSuffix`](#setsuffix) · [Examples](#examples)

## setThickness

**Synopsis**

```cpp
#include <exux2.h>

void setThickness(int32 v);
int32 getThickness() const noexcept;
```

**Arguments**

`v` is the arc width in pixels. The default, `0`, enables automatic sizing.

**Library**

`libextk` → `libex2`

**Description**

A positive value sets the width directly. Automatic sizing rounds 9% of the shorter side to the nearest pixel, with a minimum of four pixels. For an enabled gauge, `setFg()` sets the filled arc color. A color value of zero selects the theme accent.

**Returns**

`getThickness()` returns the stored setting, so the automatic setting reads back as `0`. `setThickness()` returns no value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`ExBasic::setBg`](ExBasic.md#setbg) · [Examples](#examples)

## setSuffix

**Synopsis**

```cpp
#include <exux2.h>

void setSuffix(const std::string& v);
const std::string& getSuffix() const noexcept;
```

**Arguments**

`v` is the UTF-8 string to append to the number.

**Library**

`libextk` → `libex2`

**Description**

Include a leading space in the suffix, as in `" rpm"`, to separate the unit from the number. The default is an empty string.

**Returns**

`getSuffix()` returns a const reference to the stored suffix. `setSuffix()` returns no value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setValue`](#setvalue) · [Examples](#examples)

## Examples

With the default font available, create a load gauge on the GUI thread.

```cpp
#include <exux2.h>

ExGauge* addLoad(ExWidget& parent) {
    auto* gauge = ExGauge::create(&parent);
    gauge->setGeometry(12, 12, 140, 140);
    gauge->setMin(0);
    gauge->setMax(100);
    gauge->setThickness(10);
    gauge->setSuffix("%");
    gauge->setValue(75);
    return gauge;
}
```

The gauge fills three quarters of the arc and displays `75%`. Calling `setValue(120)` fills the entire arc and changes the reading to `120%`.
