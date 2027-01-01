# ExListBox class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExListBox.md)

Tap a row to select it. Drag up or down to scroll the list view. `ExListBox` derives from [ExBasic](ExBasic.md) and corresponds to the XML tag `<ListBox>`. Scroll positions use pixels.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setGeometry`](#setgeometry) · [`setItems`](#setitems) · [`setSelected`](#setselected) · [`setItemHeight`](#setitemheight) · [`scrollTo`](#scrollto)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExListBox() noexcept;
static ExListBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new widget’s parent.

**Library**

`libexux` → `libex2`

**Description**

A new list has no rows, a selection of `-1`, and a scroll offset of `0`. One widget draws the visible rows directly. Use [ExListView](ExListView.md) for a separate data model and reusable row widgets.

**Returns**

`create()` returns a pointer to the new `ExListBox`. Object allocation failure throws `std::bad_alloc`. `uiClass()` returns `&ExListBox::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setGeometry`](#setgeometry) · [`setItems`](#setitems) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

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

When the previous height was zero or negative, as before the first layout, the list scrolls to show the selected row in the new area. Subsequent resizes clamp the offset to the new range. Call [ensureVisible()](#scrollto) to bring the selection back into view.

**Returns**

Returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`scrollTo`](#scrollto) · [Examples](#examples)

## setItems

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const std::string& v);
const std::string& getItems() const noexcept;
int32 getItemCount() const noexcept;
std::string getItem(int32 index) const;
std::string getSelectedText() const;
```

**Arguments**

`v` contains row labels separated by `|`. `index` is a zero-based item index.

**Library**

`libexux` → `libex2`

**Description**

An empty string clears the items. Consecutive and trailing separators preserve empty items, so `A||C|` creates four items. Replacing the rows clamps the selection to the range from `-1` to the last index and scrolls the selected row into view.

The widget saves text layouts for visible rows, including partially visible rows at the top and bottom during scrolling. `setItems()` clears the saved layouts. Like [ExListView](ExListView.md#clearrowcache), the widget lays out strings longer than 4,096 UTF-8 bytes in full on every draw. It reuses a saved layout for the same item when the text, font face, size, and registered fonts are unchanged. Scrolling or changing the selection color updates the drawing position or color.

**Returns**

`setItems()` returns no value. `getItems()` returns a const reference to the stored string, and `getItemCount()` returns the item count. `getItem()` returns a copy of the item or an empty string for an invalid index. `getSelectedText()` returns the selected text or an empty string if nothing is selected.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setSelected`](#setselected) · [`scrollTo`](#scrollto) · [Examples](#examples)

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

When no rows exist, the list remembers the requested index until [setItems()](#setitems). With rows present, the list clamps the index between `-1` and the last index. `setSelected()` brings the row into view without emitting an event.

Tapping a different row sends the row index with `ExEvent::Change`. If the handler leaves the widget alive, `ExEvent::Click` follows with the same index. Tapping the same row again sends only `Click`. Use Up and Down to move the selection and Enter or Space to activate the selected row.

**Returns**

`setSelected()` returns no value. `getSelected()` returns the selected index or `-1` when the list is empty or nothing is selected.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setItems`](#setitems) · [`ExBasic::on`](ExBasic.md#on) · [Examples](#examples)

## setItemHeight

**Synopsis**

```cpp
#include <exux2.h>

void setItemHeight(int32 v);
int32 getItemHeight() const noexcept;
```

**Arguments**

`v` is the row height in pixels. The default, `0`, enables automatic sizing.

**Library**

`libexux` → `libex2`

**Description**

The setter stores negative values as `0`. Automatic sizing rounds twice the font size in pixels to the nearest integer, with a minimum of eight pixels. Changing the height scrolls the selected row into view.

**Returns**

`getItemHeight()` returns the stored setting, which is `0` for automatic sizing. `setItemHeight()` returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`scrollTo`](#scrollto) · [`ExBasic::setFont`](ExBasic.md#setfont) · [Examples](#examples)

## scrollTo

**Synopsis**

```cpp
#include <exux2.h>

void scrollTo(int32 y);
int32 getScroll() const noexcept;
void ensureVisible(int32 index);
```

**Arguments**

`y` is a pixel offset from the top of the content. `index` is a zero-based row index.

**Library**

`libexux` → `libex2`

**Description**

`scrollTo()` clamps the offset between zero and the maximum scroll distance. The viewport excludes the borders. `ensureVisible()` scrolls just far enough to show the requested row. It ignores invalid indices and nonpositive widget heights. Both operations preserve the selection.

**Returns**

`getScroll()` returns the pixel offset within the current range. The other two functions return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setGeometry`](#setgeometry) · [`setItemHeight`](#setitemheight) · [`setSelected`](#setselected) · [Examples](#examples)

## Examples

On the GUI thread, select the last row before sizing the widget to show two rows.

```cpp
#include <exux2.h>

ExListBox* addPorts(ExWidget& parent) {
    auto* ports = ExListBox::create(&parent);
    ports->setBorderWidth(0);
    ports->setItemHeight(24);
    ports->setItems("Port A|Port B|Port C|Port D");
    ports->setSelected(3);
    ports->setGeometry(12, 12, 180, 48);
    return ports;
}
```

The offset is 48 pixels and the visible rows are `Port C` and `Port D`. After `scrollTo(0)` displays the first two rows, `getSelectedText()` still returns `Port D`.
