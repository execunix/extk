# ExXmlListView class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExXmlListView.md)

The XML tag `<ListView>` creates an `ExXmlListView` derived from [ExBasic](ExBasic.md). The widget owns the row strings, and its internal [ExListView](ExListView.md) handles selection and scrolling.

[libex2/exux/exxmllistview.h](../../../../libex2/exux/exxmllistview.h) · [libex2/exux/exxmllistview.cpp](../../../../libex2/exux/exxmllistview.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setGeometry`](#setgeometry) · [`setItems`](#setitems) · [`setSelected`](#setselected) · [`view`](#view)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlListView* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new widget’s parent.

**Library**

`libexux` → `libex2`

**Description**

The factory initializes a child list view with seven reusable rows. The entire list occupies one tab stop. Individual rows and scroll buttons accept pointer input.

**Returns**

`create()` returns a pointer to the new `ExXmlListView`. Returns `nullptr` if widget initialization fails. Object allocation failure throws `std::bad_alloc`. `uiClass()` returns `&ExXmlListView::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setItems`](#setitems) · [`view`](#view) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setGeometry

**Synopsis**

```cpp
#include <exux2.h>

void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`x` and `y` give the top-left position relative to the parent. `w` and `h` give the width and height. All four values are in pixels.

**Library**

`libexux` → `libex2`

**Description**

The setter positions and sizes the outer widget. If either dimension differs from the inner list view, it lays out the list at `(0, 0)` with the same size as the outer widget. The outer widget draws the border.

**Returns**

Returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`view`](#view) · [Examples](#examples)

## setItems

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const std::string& v);
const std::string& getItems() const noexcept;
```

**Arguments**

`v` contains UTF-8 row labels separated by `|`.

**Library**

`libexux` → `libex2`

**Description**

An empty string clears all rows. `A||C` produces three rows with a blank second row. The widget replaces the internal row data, resets the scroll offset to the start, and applies the stored selection within the new row range.

Use `view().getCount()` for the row count and [view().getItemText()](ExListView.md#getitemtext) for individual labels. Obtain fresh row pointers after replacing the items.

**Returns**

`setItems()` returns no value. `getItems()` returns a const reference to the original string with its separators.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setSelected`](#setselected) · [`view`](#view) · [Examples](#examples)

## setSelected

**Synopsis**

```cpp
#include <exux2.h>

void setSelected(int32 v);
int32 getSelected() const noexcept;
```

**Arguments**

`v` is a zero-based item index. Pass `-1` to clear the selection.

**Library**

`libexux` → `libex2`

**Description**

With no rows, the widget remembers the requested index. Otherwise it clamps the index between `-1` and the last index and scrolls the selection into view. Calling `setSelected(-1)` with a row selected rebinds the model, clears the selection, and returns the scroll offset to the start.

`setSelected()` does not emit `ExEvent::Change`. When the user or the inner list’s [setSelect()](ExListView.md#setselect) changes the selection, the widget sends the new index with `ExEvent::Change`. On a nonempty list, `view().setSelect(-1)` selects the first row. Use `setSelected(-1)` to clear the selection.

**Returns**

`setSelected()` returns no value. `getSelected()` returns the selected index or `-1` when the list is empty or nothing is selected.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`view`](#view) · [`ExBasic::on`](ExBasic.md#on) · [Examples](#examples)

## view

**Synopsis**

```cpp
#include <exux2.h>

ExListView& view() noexcept;
const ExListView& view() const noexcept;
```

**Arguments**

None.

**Library**

`libexux` → `libex2`

**Description**

Call `view().scrollBy()` to scroll by rows. `ExXmlListView` manages the inner list’s model. Use [setItems()](#setitems) to replace rows and keep the inner list alive for the lifetime of its owner.

**Returns**

Returns a reference to the inner list view. A const widget returns a const reference.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExListView::scrollBy`](ExListView.md#scrollby) · [`setSelected`](#setselected) · [Examples](#examples)

## Examples

On the GUI thread, supply the selected index before the row labels.

```cpp
#include <exux2.h>

ExXmlListView* addChannels(ExWidget& parent) {
    auto* channels = ExXmlListView::create(&parent);
    if (!channels) return nullptr;
    channels->setGeometry(8, 8, 220, 224);
    channels->setSelected(7);
    channels->setItems("A|B|C|D|E|F|G|H");
    return channels;
}
```

On success, the last row, `H`, is selected and `view().getOffset()` returns `1`. Calling `setSelected(-1)` makes the first row, `A`, visible again.
