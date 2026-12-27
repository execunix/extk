# EtLayout API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtLayout.md)

Set margins and spacing and register the widgets to arrange. These operations are common to all layouts.

[libextk/etlayout.h](../../../../libextk/etlayout.h) · [libextk/etlayout.cpp](../../../../libextk/etlayout.cpp)

[`setMargin`](#setmargin) · [`setSpacing`](#setspacing) · [`addWidget`](#addwidget)

## setMargin

Set the inner margin on all four sides of the layout area.

**Synopsis**

```cpp
#include <extk.h>

void setMargin(int32 value) noexcept;
```

**Arguments**

- `value` — The number of pixels to subtract on each side. Negative values are stored as zero.

**Library**

`libextk` → `libex2`

**Description**

The default is zero. On each axis, `apply()` limits the margin to half the length of that axis. It first treats negative widths or heights as zero.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`EtLayout::setSpacing`](EtLayout.md#setspacing) · [`EtHBoxLayout::apply`](EtHBoxLayout.md#apply) · [`EtStackLayout::apply`](EtStackLayout.md#apply) · [Examples](#examples)

## setSpacing

Set the spacing between adjacent items.

**Synopsis**

```cpp
#include <extk.h>

void setSpacing(int32 value) noexcept;
```

**Arguments**

- `value` — The gap in pixels. Negative values are stored as zero.

**Library**

`libextk` → `libex2`

**Description**

The default is zero. Horizontal and vertical layouts apply spacing only along their main axis. Grids use the same gap between columns and rows until you set a separate row gap with `setRowSpacing()`. The layout reduces spacing when space is insufficient. Stacks ignore spacing.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`EtLayout::setMargin`](EtLayout.md#setmargin) · [`EtGridLayout::setRowSpacing`](EtGridLayout.md#setrowspacing) · [Examples](#examples)

## addWidget

Append a widget to the list for the next layout pass.

**Synopsis**

```cpp
#include <extk.h>

void addWidget(ExWidget* widget, int32 stretch = 1, int32 minimum = 0);
```

**Arguments**

- `widget` — The widget to position. Passing `nullptr` adds nothing.
- `stretch` — A weight for distributing extra space. A weight of zero gives the widget no extra space.
- `minimum` — The length in pixels to reserve first along the main axis.

**Library**

`libextk` → `libex2`

**Description**

The layout stores only widget pointers. Keep the widgets alive while using the layout. Adding a widget neither attaches it to a parent nor positions it immediately. The layout treats negative weights and minimum lengths as zero. Grids and stacks ignore both values.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExWidget::init`](ExWidget.md#init) · [`EtHBoxLayout::apply`](EtHBoxLayout.md#apply) · [`EtVBoxLayout::apply`](EtVBoxLayout.md#apply) · [`EtGridLayout::apply`](EtGridLayout.md#apply) · [`EtStackLayout::apply`](EtStackLayout.md#apply) · [Examples](#examples)

## Examples

![Reducing the width from 200 to 100 shrinks the fields from 64 and 114 to 48 and 30.](img/EtLayout.svg)

Keep the settings label at 64 pixels and allocate all extra width to its value. If the two minimum widths no longer fit, both fields shrink proportionally.

```cpp
#include <extk.h>

// Call from the parent's Ex_CbLayout. Allow 8 pixels on each side and a 6-pixel gap.
void arrangeRow(ExWidget& label, ExWidget& value, int32 width) {
    EtHBoxLayout row;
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

[test.cpp](../../../../libextk/tests/test.cpp) · [Back to top](#etlayout-api) · [API index](README.md)
