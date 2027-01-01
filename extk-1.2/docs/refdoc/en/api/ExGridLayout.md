# ExGridLayout class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExGridLayout.md)

Specify the column count. The grid places widgets in order and calculates how many rows it needs.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

Inherits from [ExLayout](ExLayout.md).

[`ExGridLayout`](#exgridlayout) · [`setRowSpacing`](#setrowspacing) · [`apply`](#apply)

## ExGridLayout

Create a grid with a fixed column count.

**Synopsis**

```cpp
#include <exux2.h>

explicit ExGridLayout(int32 columns) noexcept;
```

**Arguments**

- `columns` — The maximum number of items in a row. Values below 1 produce a single column.

**Library**

`libexux` → `libex2`

**Description**

The layout computes the row count from the item and column counts at layout time. A partially filled final row uses the same column widths as the other rows.

**Returns**

Constructors have no return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExGridLayout::apply`](ExGridLayout.md#apply) · [Examples](#examples)

## setRowSpacing

Set the vertical spacing between rows independently.

**Synopsis**

```cpp
#include <exux2.h>

void setRowSpacing(int32 value) noexcept;
```

**Arguments**

- `value` — The number of pixels between rows. Negative values are clamped to zero.

**Library**

`libexux` → `libex2`

**Description**

Initially, `setSpacing()` applies to both axes. Once you specify row spacing, `setSpacing()` changes only the spacing between columns. There is no vertical gap in a single-row grid.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExGridLayout::apply`](ExGridLayout.md#apply) · [Examples](#examples)

## apply

Lay out widgets in evenly sized cells, row by row from the upper left.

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

Divides the space left after margins and gaps by the column and row counts. The layout computes each boundary from its cumulative position using integer arithmetic, so cell dimensions differ by at most one pixel. Calls `layout()` for each item. Does nothing if there are no items.

With 100 pixels left after margins and gaps, three columns receive 33, 33, and 34 pixels from left to right. A single item in the last row still occupies the 33-pixel first column.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExGridLayout::ExGridLayout`](ExGridLayout.md#exgridlayout) · [`ExGridLayout::setRowSpacing`](ExGridLayout.md#setrowspacing) · [`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExWidget::layout`](ExWidget.md#layout) · [Examples](#examples)

## Examples

![Keys fill 80 × 40 cells in row order. Only the first cell of the last row is occupied.](img/ExGridLayout.svg)

Arrange ten initialized keys with the same parent in three columns. The last row leaves two cells empty so its only key aligns with the first column above it.

```cpp
#include <exux2.h>

void arrangeKeypad(ExButton (&keys)[10], ExRect bounds) {
    ExGridLayout grid(3);
    grid.setMargin(4);
    grid.setSpacing(6);
    grid.setRowSpacing(8);
    for (auto& key : keys) grid.addWidget(&key);
    grid.apply(bounds);  // The last key occupies the first cell in the fourth row.
}
```

With `arrangeKeypad(keys, ExRect(0, 0, 260, 192))`, the column width is `(260 − 8 − 12) / 3 = 80` and the row height is `(192 − 8 − 24) / 4 = 40`. The top-left corners of `keys[0]` and `keys[9]` are `(4, 4)` and `(4, 148)`, respectively.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exgridlayout-class) · [API index](README.md)
