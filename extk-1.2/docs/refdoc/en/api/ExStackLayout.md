# ExStackLayout class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExStackLayout.md)

Arrange multiple pages in the same area. To show just one page, select it with `setCurrentIndex()`.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

Inherits from [ExLayout](ExLayout.md).

[`apply`](#apply) · [`setCurrentIndex`](#setcurrentindex)

## apply

Lay out all pages in the same area.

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

Calls `layout()` on every widget, including hidden widgets, and passes the same rectangle inside the margins to each one. Preserves each page’s visibility flags. Call `setCurrentIndex()` separately to show a single page.

On resize, `apply()` alone updates hidden page sizes and keeps the current page visible. To switch pages, check the result of [setCurrentIndex()](#setcurrentindex) before updating the app’s selected index.

**Returns**

No return value.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExStackLayout::setCurrentIndex`](ExStackLayout.md#setcurrentindex) · [`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExLayout::addWidget`](ExLayout.md#addwidget) · [Examples](#examples)

## setCurrentIndex

Show the selected page and hide all other pages.

**Synopsis**

```cpp
#include <exux2.h>

bool setCurrentIndex(int32 index) const;
```

**Arguments**

- `index` — The zero-based index in `addWidget()` registration order.

**Library**

`libextk` → `libex2`

**Description**

Checks the range before calling `setVisible()` on each widget. Only widgets whose pointer matches the selected pointer receive a request to become visible. The stack does not store the layout area or selection index.

**Returns**

`true` if the index is valid and the display change was requested. A negative index or one at least as large as the item count returns `false` without changing anything.

**Classification**

Layout. Call from the GUI thread when positioning or showing widgets.

**See also**

[`ExStackLayout::apply`](ExStackLayout.md#apply) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## Examples

![Index 1 shows details in place of the list. Invalid index 2 preserves the selection.](img/ExStackLayout.svg)

Switch between list and detail pages attached to the same parent. Both occupy the same rectangle. When the window changes size, pass the new `bounds` with the current index.

```cpp
#include <exux2.h>

bool switchPage(ExWidget& list, ExWidget& detail, ExRect bounds, int32 index) {
    ExStackLayout stack;
    stack.addWidget(&list);
    stack.addWidget(&detail);
    stack.apply(bounds);
    return stack.setCurrentIndex(index);  // 0 for the list, 1 for details
}
```

Passing index `1` shows only the detail page. A subsequent call with `2` returns `false` and leaves the detail page visible. Because `apply()` runs first, both rectangles already match the new `bounds`.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exstacklayout-class) · [API index](README.md)
