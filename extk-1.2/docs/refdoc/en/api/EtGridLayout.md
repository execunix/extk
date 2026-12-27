# EtGridLayout API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtGridLayout.md)

Specify the column count. The grid places widgets in order and calculates how many rows it needs.

[libextk/etlayout.h](../../../../libextk/etlayout.h) · [libextk/etlayout.cpp](../../../../libextk/etlayout.cpp)

Inherits from [EtLayout](EtLayout.md).

[`EtGridLayout`](#etgridlayout) · [`setRowSpacing`](#setrowspacing) · [`apply`](#apply)

## EtGridLayout

Create a grid with a fixed column count.

**Synopsis**

```cpp
#include <extk.h>

explicit EtGridLayout(int32 columns) noexcept;
```

**Arguments**

- `columns` — The maximum number of items in a row. Values below 1 produce a single column.

**Library**

`libextk` → `libex2`

**Description**

The layout computes the row count from the item and column counts at layout time. A partially filled final row uses the same column widths as the other rows.

**Returns**

Constructors have no return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`EtLayout::addWidget`](EtLayout.md#addwidget) · [`EtGridLayout::apply`](EtGridLayout.md#apply) · [Examples](#examples)

## setRowSpacing

Set the vertical spacing between rows independently.

**Synopsis**

```cpp
#include <extk.h>

void setRowSpacing(int32 value) noexcept;
```

**Arguments**

- `value` — The number of pixels between rows. Negative values are clamped to zero.

**Library**

`libextk` → `libex2`

**Description**

Initially, `setSpacing()` applies to both axes. Once you specify row spacing, `setSpacing()` changes only the spacing between columns. There is no vertical gap in a single-row grid.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`EtLayout::setSpacing`](EtLayout.md#setspacing) · [`EtGridLayout::apply`](EtGridLayout.md#apply) · [Examples](#examples)

## apply

Lay out widgets in evenly sized cells, row by row from the upper left.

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

Divides the space left after margins and gaps by the column and row counts. The layout computes each boundary from its cumulative position using integer arithmetic, so cell dimensions differ by at most one pixel. Calls `layout()` for each item. Does nothing if there are no items.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`EtGridLayout::EtGridLayout`](EtGridLayout.md#etgridlayout) · [`EtGridLayout::setRowSpacing`](EtGridLayout.md#setrowspacing) · [`EtLayout::addWidget`](EtLayout.md#addwidget) · [`ExWidget::layout`](ExWidget.md#layout) · [Examples](#examples)

## Examples

![Keys fill 80 × 40 cells in row order. Only the first cell of the last row is occupied.](img/EtGridLayout.svg)

Arrange ten initialized keys with the same parent in three columns. The last row leaves two cells empty so its only key aligns with the first column above it.

```cpp
#include <extk.h>

void arrangeKeypad(EtButton (&keys)[10], ExRect bounds) {
    EtGridLayout grid(3);
    grid.setMargin(4);
    grid.setSpacing(6);
    grid.setRowSpacing(8);
    for (auto& key : keys) grid.addWidget(&key);
    grid.apply(bounds);  // The last key occupies the first cell in the fourth row.
}
```

With `arrangeKeypad(keys, ExRect(0, 0, 260, 192))`, the column width is `(260 − 8 − 12) / 3 = 80` and the row height is `(192 − 8 − 24) / 4 = 40`. The top-left corners of `keys[0]` and `keys[9]` are `(4, 4)` and `(4, 148)`, respectively.

[test.cpp](../../../../libextk/tests/test.cpp) · [Back to top](#etgridlayout-api) · [API index](README.md)
