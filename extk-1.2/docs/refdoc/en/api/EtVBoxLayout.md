# EtVBoxLayout API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtVBoxLayout.md)

Arrange widgets in a column. Each widget’s minimum height and weight determine its share of the available height.

[libextk/etlayout.h](../../../../libextk/etlayout.h) · [libextk/etlayout.cpp](../../../../libextk/etlayout.cpp)

Inherits from [EtLayout](EtLayout.md).

[`apply`](#apply)

## apply

Place items from top to bottom in registration order.

**Synopsis**

```cpp
#include <extk.h>

void apply(ExRect bounds) const;
```

**Arguments**

- `bounds` — The layout area in the parent widget's coordinate system. The layout copies the input value.

**Library**

`libextk` → `libex2`

**Description**

After subtracting margins and spacing, the layout reserves the minimum height of each item. It divides the remaining space in proportion to the weights, leaving it unused if all weights are zero. If the minimum heights exceed the available height, the layout reduces them proportionally. Each item fills the inner width. Do not change the item list in a widget’s `layout()` callback.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`EtLayout::addWidget`](EtLayout.md#addwidget) · [`EtLayout::setMargin`](EtLayout.md#setmargin) · [`EtLayout::setSpacing`](EtLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [Examples](#examples)

## Examples

![Title and body use 32 and 84 pixels at height 120, then 24 and 36 at height 64.](img/EtVBoxLayout.svg)

Reserve 32 pixels for the title and give the remaining height to the body. In the layout callback, pass `content` in the coordinate system of the widgets’ parent.

```cpp
#include <extk.h>

void arrangePage(ExWidget& title, ExWidget& body, ExRect content) {
    EtVBoxLayout page;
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

[test.cpp](../../../../libextk/tests/test.cpp) · [Back to top](#etvboxlayout-api) · [API index](README.md)
