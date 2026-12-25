# EtHBoxLayout API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtHBoxLayout.md)

Arrange widgets horizontally using minimum widths and weights.

[libextk/etlayout.h](../../../../libextk/etlayout.h) · [libextk/etlayout.cpp](../../../../libextk/etlayout.cpp)

Inherits from [EtLayout](EtLayout.md).

[`apply`](#apply)

## apply

Place items from left to right in registration order.

**Synopsis**

```cpp
#include <et.h>

void apply(ExRect bounds) const;
```

**Arguments**

- `bounds` — The layout area in the parent widget's coordinate system. The layout copies the input value.

**Library**

`libextk` → `libex2`

**Description**

After subtracting margins and spacing, the layout allocates the minimum widths first, then divides the remaining pixels in proportion to the weights. If all weights are zero, the extra space stays empty. If the minimum widths exceed the available width, the layout shrinks them proportionally. Each item fills the inner height. The layout calls `layout()` on each widget. Do not change the item list in that callback.

**Returns**

None.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`EtLayout::addWidget`](EtLayout.md#addwidget) · [`EtLayout::setMargin`](EtLayout.md#setmargin) · [`EtLayout::setSpacing`](EtLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [Examples](#examples)

## Examples

![Back takes 80 pixels, the gap takes 8, and Next takes 120 of the 208 pixels.](img/EtHBoxLayout.svg)

Reserve 40 pixels for each navigation button. Give the next button twice as much of the remaining width as the back button.

```cpp
#include <et.h>

void arrangeActions(EtButton& back, EtButton& next) {
    EtHBoxLayout row;
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    // Split the remaining 208 - 8 - 80 = 120 pixels in a 1-to-2 ratio for final widths of 80 and 120.
    row.apply(ExRect(0, 0, 208, 40));
}
```

The back button starts at `x = 0` and occupies 80 pixels. After an 8-pixel gap, the next button starts at `x = 88` and occupies 120 pixels. Both buttons are 40 pixels high.

[Render this layout at two window sizes](README.md#examples) · [test.cpp](../../../../libextk/tests/test.cpp) · [Back to top](#ethboxlayout-api) · [API index](README.md)
