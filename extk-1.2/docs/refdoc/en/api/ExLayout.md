# ExLayout class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExLayout.md)

All layouts use the `ExLayout` API to register widgets, set outer margins, and adjust the spacing between widgets.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

[`setMargin`](#setmargin) · [`setSpacing`](#setspacing) · [`addWidget`](#addwidget)

## setMargin

Set the inner margin on all four sides of the layout area.

**Synopsis**

```cpp
#include <exux2.h>

void setMargin(int32 value) noexcept;
```

**Arguments**

- `value` — The number of pixels to subtract on each side. Negative values are stored as zero.

**Library**

`libexux` → `libex2`

**Description**

The default is zero. On each axis, `apply()` limits the margin to half the length of that axis. It first treats negative widths or heights as zero.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExHBoxLayout::apply`](ExHBoxLayout.md#apply) · [`ExStackLayout::apply`](ExStackLayout.md#apply) · [Examples](#examples)

## setSpacing

Set the spacing between adjacent items.

**Synopsis**

```cpp
#include <exux2.h>

void setSpacing(int32 value) noexcept;
```

**Arguments**

- `value` — The gap in pixels. Negative values are stored as zero.

**Library**

`libexux` → `libex2`

**Description**

The default is zero. Horizontal and vertical layouts apply spacing only along their main axis. Grids use the same gap between columns and rows until you set a separate row gap with `setRowSpacing()`. The layout reduces spacing when space is insufficient. Stacks ignore spacing.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExGridLayout::setRowSpacing`](ExGridLayout.md#setrowspacing) · [Examples](#examples)

## addWidget

Append a widget to the list for the next layout pass.

**Synopsis**

```cpp
#include <exux2.h>

void addWidget(ExWidget* widget, int32 stretch = 1, int32 minimum = 0);
```

**Arguments**

- `widget` — The widget to position. Passing `nullptr` adds nothing.
- `stretch` — A weight for distributing extra space. A weight of zero gives the widget no extra space.
- `minimum` — The length in pixels to reserve first along the main axis.

**Library**

`libexux` → `libex2`

**Description**

The layout stores only widget pointers. Keep the widgets alive while using the layout. Adding a widget neither attaches it to a parent nor positions it immediately. The layout treats negative weights and minimum lengths as zero. Grids and stacks ignore both values.

Hidden widgets remain part of the arrangement when `apply()` runs. Use horizontal or vertical layouts to divide a row or column by weight. To preserve particular edge margins during a parent resize, use [ExContainer and anchors](ExBasic.md#setanchor).

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExWidget::init`](ExWidget.md#init) · [`ExHBoxLayout::apply`](ExHBoxLayout.md#apply) · [`ExVBoxLayout::apply`](ExVBoxLayout.md#apply) · [`ExGridLayout::apply`](ExGridLayout.md#apply) · [`ExStackLayout::apply`](ExStackLayout.md#apply) · [Examples](#examples)

## Examples

![Reducing the width from 200 to 100 shrinks the fields from 64 and 114 to 48 and 30.](img/ExLayout.svg)

Keep the settings label at 64 pixels and allocate all extra width to its value. If the two minimum widths no longer fit, both fields shrink proportionally.

```cpp
#include <exux2.h>

// Call from the parent's Ex_CbLayout. Allow 8 pixels on each side and a 6-pixel gap.
void arrangeRow(ExWidget& label, ExWidget& value, int32 width) {
    ExHBoxLayout row;
    row.setMargin(8);
    row.setSpacing(6);
    row.addWidget(&label, 0, 64);
    row.addWidget(&value, 1, 40);
    row.apply(ExRect(0, 0, width, 48));
}
```

Subtract 16 pixels for the side margins and 6 for the gap. Both fields are 32 pixels high in either case.

| Input width | Available width | Label width | Value width |
| --- | --- | --- | --- |
| 200 | 178 | 64 | 114 |
| 100 | 78 | 48 | 30 |

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exlayout-class) · [API index](README.md)
