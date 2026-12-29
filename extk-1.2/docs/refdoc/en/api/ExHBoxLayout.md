# ExHBoxLayout class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExHBoxLayout.md)

Arrange widgets in a row. Each widget’s minimum width and weight determine its share of the available width.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

Inherits from [ExLayout](ExLayout.md).

[`apply`](#apply)

## apply

Place items from left to right in registration order.

**Synopsis**

```cpp
#include <exux2.h>

void apply(ExRect bounds) const;
```

**Arguments**

- `bounds` — The layout area in the parent widget's coordinate system. The layout copies the input value.

**Library**

`libextk` → `libex2`

**Description**

After subtracting margins and spacing, the layout reserves the minimum width of each item. It divides the remaining space in proportion to the weights, leaving it unused if all weights are zero. If the minimum widths exceed the available width, the layout reduces them proportionally. Each item fills the inner height. Do not change the item list in a widget’s `layout()` callback.

For example, two equally weighted items with zero minimum width share 101 available pixels as 50 pixels on the left and 51 on the right. Each step subtracts the allocated integer width and the processed weight before calculating the next width.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [Examples](#examples)

## Examples

![Back takes 80 pixels, the gap takes 8, and Next takes 120 of the 208 pixels.](img/ExHBoxLayout.svg)

Reserve 40 pixels for each button. Divide the remaining width between the Back and Next buttons in a ratio of 1 to 2.

```cpp
#include <exux2.h>

void arrangeActions(ExButton& back, ExButton& next) {
    ExHBoxLayout row;
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    // Split the remaining 208 - 8 - 80 = 120 pixels in a 1-to-2 ratio for final widths of 80 and 120.
    row.apply(ExRect(0, 0, 208, 40));
}
```

The `back` button starts at `x = 0` and is 80 pixels wide. After an 8-pixel gap, the `next` button starts at `x = 88` and is 120 pixels wide. Both buttons are 40 pixels high.

[Render this layout at two window sizes](README.md#examples) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exhboxlayout-class) · [API index](README.md)
