# ExVBoxLayout class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExVBoxLayout.md)

Arrange widgets in a column. Each widget’s minimum height and weight determine its share of the available height.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

Inherits from [ExLayout](ExLayout.md).

[`apply`](#apply)

## apply

Place items from top to bottom in registration order.

**Synopsis**

```cpp
#include <exux2.h>

void apply(ExRect bounds) const;
```

**Arguments**

- `bounds` — The layout area in the parent widget's coordinate system. The layout copies the input value.

**Library**

`libexux` → `libex2`

**Description**

After subtracting margins and spacing, the layout reserves the minimum height of each item. It divides the remaining space in proportion to the weights, leaving it unused if all weights are zero. If the minimum heights exceed the available height, the layout reduces them proportionally. Each item fills the inner width. Do not change the item list in a widget’s `layout()` callback.

If two items request minimum heights of 80 and 40 pixels but only 90 pixels remain, the top item receives 60 pixels and the bottom item 30, regardless of their stretch weights.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [Examples](#examples)

## Examples

![Title and body use 32 and 84 pixels at height 120, then 24 and 36 at height 64.](img/ExVBoxLayout.svg)

Reserve 32 pixels for the title and give the remaining height to the body. In the layout callback, pass `content` in the coordinate system of the widgets’ parent.

```cpp
#include <exux2.h>

void arrangePage(ExWidget& title, ExWidget& body, ExRect content) {
    ExVBoxLayout page;
    page.setSpacing(4);
    page.addWidget(&title, 0, 32);
    page.addWidget(&body, 1, 48);
    page.apply(content);
}
```

Calling `arrangePage(title, body, ExRect(8, 12, 240, 120))` places the title at `y = 12` and the body at `y = 48`. Reducing the height to 64 leaves 60 pixels after the gap. The layout divides those pixels in proportion to the two minimum heights.

| Input height | Title height | Gap | Body height |
| --- | --- | --- | --- |
| 120 | 32 | 4 | 84 |
| 64 | 24 | 4 | 36 |

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exvboxlayout-class) · [API index](README.md)
