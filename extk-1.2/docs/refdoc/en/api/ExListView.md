# ExListView class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExListView.md)

`ExListView` handles row selection and scrolling. As the list scrolls, it reuses the widgets that display the visible rows.

[libex2/exux/exlistview.h](../../../../libex2/exux/exlistview.h) · [libex2/exux/exlistview.cpp](../../../../libex2/exux/exlistview.cpp)

Inherits from [ExWidget](ExWidget.md).

When drawing each row with EXGL, the list view gets the label from [`getItemText()`](#getitemtext). When you [render an XML screen to PNG](../app/extkbldr.md#check-the-camera-selection-and-placement-tool), the list view uses the document’s default font for the up and down button labels and the item names. A `font` setting in XML overrides the default for item names only.

A list view without document-specific resources looks up the default font with [`ExRes::get().font("")`](ExRes.md#font). If the requested font is missing, the list view tries the default font and then the EXGL font. Without a usable font, only the row background appears. Set the default font before drawing, as in the [PNG example](README.md#examples). When using a [bitmap pack](../app/appdemo.md#exgl), load it with `exglLoadFonts()` and check coverage with `exglHasGlyphs()` before starting any drawing threads.

[`CbSelect`](#cbselect) · [`init`](#init) · [`setModel`](#setmodel) · [`setItems`](#setitems) · [`refresh`](#refresh) · [`clearRowCache`](#clearrowcache) · [`getCount`](#getcount) · [`getItemText`](#getitemtext) · [`maxOffset`](#maxoffset) · [`getOffset`](#getoffset) · [`setOffset`](#setoffset) · [`scrollBy`](#scrollby) · [`getSelect`](#getselect) · [`setSelect`](#setselect) · [`moveSelect`](#moveselect) · [`onKeyDown`](#onkeydown) · [`ExXmlListView`](#exxmllistview)

## CbSelect

Define the callback type for selection changes in the list view.

**Synopsis**

```cpp
#include <exux2.h>

static constexpr uint32 CbSelect = Ex_CbUser + 0x21U;
```

**Library**

`libexux` → `libex2`

**Description**

Register a `CbSelect` listener on the list view. When `setSelect()` or `refresh()` changes the selection, the list adjusts the offset and then calls the listener synchronously. `ExCbInfo::subtype` holds the selection index converted to `uint32`. Check `getSelect() == -1` to detect a cleared selection. Resetting the selection with `setItems()` or `setModel()` sends no notification.

**Value**

A `uint32` callback type constant with the value `Ex_CbUser + 0x21U`.

**Classification**

Event constant.

**See also**

[`ExListView::getSelect`](ExListView.md#getselect) · [`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::refresh`](ExListView.md#refresh) · [Examples](#examples)

## init

Initialize the list view, reusable rows, and scrollbar.

**Synopsis**

```cpp
#include <exux2.h>

uint32 init(ExWidget* parent, const char* name = "ExListView", int32 visibleRows = 7);
```

**Arguments**

- `parent` — The parent widget. Pass `nullptr` to initialize the list view without a parent.
- `name` — The name to copy into the list view. The default is `"ExListView"`. Passing `nullptr` uses the object's address.
- `visibleRows` — The number of row widgets to reuse in the visible area. The default is `7`. Values below `1` are clamped to `1`.

**Library**

`libexux` → `libex2`

**Description**

Creates the requested number of row widgets, a track, and up and down buttons, then registers input and layout listeners. Set the list view size with `layout()` during the parent's layout pass. Reinitializing the same object after `destroy()` retains its model or array, selection, and offset. Detach the data with `setModel(nullptr)` before it expires and assign the data again after reinitializing the list.

The XML tag `<ListView>` creates an [`ExXmlListView`](#exxmllistview). It owns the items and provides access to the internal `ExListView` with `view()`.
Only explicit `font`, `fontSize`, and `fg` values affect row text. Clearing each setting restores the default font, 14 px size, or white text, respectively. The scroll buttons and track keep their appearance.

A list view created inside an [isolated screen](ExRes.md#makeisolated) retains the resource scope from initialization. Its rows and scroll buttons use that screen’s default font. The default row baseline sits five pixels below the vertical midpoint. An explicit positive font size centers the text using font metrics.

**Returns**

Returns `0` on success or `1` if the list is already initialized or if naming the widget, initializing children, or registering listeners fails. On failure it detaches newly created children. Call `destroy()` before reinitializing the same object.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [`ExListView::setItems`](ExListView.md#setitems) · [`ExListView::onKeyDown`](ExListView.md#onkeydown) · [ExXmlListView](../../../../libex2/exux/exxmllistview.h) · [extkbldr guide](../app/extkbldr.md#description) · [Examples](#examples)

## setModel

Attach a model that supplies the row count and text to the list view.

**Synopsis**

```cpp
#include <exux2.h>

void setModel(const ExListModel* model);
```

**Arguments**

- `model` — The caller-owned model. Keep it alive while attached. Passing `nullptr` clears the list view.

**Library**

`libexux` → `libex2`

**Description**

Replaces the current model or string array, resets the offset to `0` and the selection to `-1`, then calls `refresh()`. Even reassigning the same model clears the selection without sending `CbSelect`. To preserve the selection while changing the contents, modify the model and call `refresh()`.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListModel::rowCount`](ExListModel.md#rowcount) · [`ExListModel::text`](ExListModel.md#text) · [`ExListView::refresh`](ExListView.md#refresh) · [`ExListView::setItems`](ExListView.md#setitems) · [Examples](#examples)

## setItems

Use an array of string pointers as the data source for the list view.

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const char* const* items, int32 count);
```

**Arguments**

- `items` — An array of string pointers owned by the caller. Keep both the array and its strings valid while attached. Passing `nullptr` clears the list view.
- `count` — The number of readable entries in the array. The view treats negative counts as `0`.

**Library**

`libexux` → `libex2`

**Description**

Detaches the current model and stores the array pointer and count without copying the strings. Resets the offset to `0` and the selection to `-1`, then requests a redraw without sending `CbSelect`. If the array length changes, call this function again with the new length.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [`ExListView::refresh`](ExListView.md#refresh) · [Examples](#examples)

## refresh

Update the rows and scrollbar of the list view when the data changes.

**Synopsis**

```cpp
#include <exux2.h>

void refresh();
```

**Library**

`libexux` → `libex2`

**Description**

Reads `rowCount()` again when using a model, or retains the count passed to `setItems()` when using a string array. If the row count decreases, the view adjusts the selection and offset to keep them in range. An empty list view has a selection index of `-1`. The view requests a redraw. It sends `CbSelect` only if the index changed.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [`ExListView::setItems`](ExListView.md#setitems) · [`ExListView::CbSelect`](ExListView.md#cbselect) · [Examples](#examples)

## clearRowCache

**Synopsis**

```cpp
#include <exux2.h>

// protected
virtual void clearRowCache() noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

`init()`, [`setItems()`](#setitems), and [`refresh()`](#refresh) clear the saved row text layouts. [`setModel()`](#setmodel) calls `refresh()`. A derived class that draws rows and stores its own layouts can override this function to clear its cache.

The default implementation stores at most one layout per visible row or per item, whichever count is smaller. When scrolling, it uses the data index to find the cache slot. It reuses the layout if the text, font face, size, and registered fonts match. It lays out strings longer than 4,096 UTF-8 bytes in full on each draw. The size limit applies only to the cache.

**Returns**

No return value.

**Classification**

Protected virtual function. Use on the GUI thread.

**See also**

[`refresh`](#refresh) · [Row drawing in `appdemo2`](../../../../appdemo2/src/view/wgtlist.cpp) · [Examples](#examples)

## getCount

Get the total item count cached by the list view.

**Synopsis**

```cpp
#include <exux2.h>

int32 getCount() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

The count includes items outside the visible area. The list does not query the model on each call. Call `refresh()` first if the model's row count has changed.

**Returns**

The most recently recorded item count, or `0` for an empty list view.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListModel::rowCount`](ExListModel.md#rowcount) · [`ExListView::refresh`](ExListView.md#refresh) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [Examples](#examples)

## getItemText

Get the text at the specified index in the full list of items.

**Synopsis**

```cpp
#include <exux2.h>

const char* getItemText(int32 index) const;
```

**Arguments**

- `index` — The item index in the full data set, from `0` through `getCount() - 1`.

**Library**

`libexux` → `libex2`

**Description**

Calls `text(index)` if a model is attached, or reads `items[index]` for a string array. The data provider manages the lifetime of the returned string. Copy it before modifying the data if you need to keep it.

**Returns**

A pointer to the string for item `index`, or `nullptr` if the index is out of range or the data is `nullptr`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListModel::text`](ExListModel.md#text) · [`ExListView::getCount`](ExListView.md#getcount) · [`ExListView::getOffset`](ExListView.md#getoffset) · [Examples](#examples)

## maxOffset

Get the maximum scroll offset.

**Synopsis**

```cpp
#include <exux2.h>

int32 maxOffset() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

Uses the visible row count specified at initialization. If the entire list fits in the visible area, the scroll range is `0`.

**Returns**

The total item count minus the visible row count, in rows, with a lower bound of `0`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::getCount`](ExListView.md#getcount) · [`ExListView::getOffset`](ExListView.md#getoffset) · [`ExListView::setOffset`](ExListView.md#setoffset) · [Examples](#examples)

## getOffset

Get the index of the topmost visible item.

**Synopsis**

```cpp
#include <exux2.h>

int32 getOffset() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

The list view measures the scroll position in rows from the first item. Counting the top visible row as `0`, the data index for visible row `i` is `getOffset() + i`.

**Returns**

The current offset from `0` through `maxOffset()`, or `0` for an empty list view.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setOffset`](ExListView.md#setoffset) · [`ExListView::maxOffset`](ExListView.md#maxoffset) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [Examples](#examples)

## setOffset

Specify the item to display at the top of the list view.

**Synopsis**

```cpp
#include <exux2.h>

void setOffset(int32 off);
```

**Arguments**

- `off` — The index in the full data set of the item to show at the top, clamped to the range from `0` through `maxOffset()`.

**Library**

`libexux` → `libex2`

**Description**

If the offset changes, the list requests an update for every row and the scrollbar track. The selection index stays the same, so the selected item can scroll out of view. No `CbSelect` event is sent.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::getOffset`](ExListView.md#getoffset) · [`ExListView::maxOffset`](ExListView.md#maxoffset) · [`ExListView::scrollBy`](ExListView.md#scrollby) · [Examples](#examples)

## scrollBy

Scroll by the specified number of rows from the current position.

**Synopsis**

```cpp
#include <exux2.h>

void scrollBy(int32 delta);
```

**Arguments**

- `delta` — The number of rows to scroll. Positive values move to later items and negative values to earlier items.

**Library**

`libexux` → `libex2`

**Description**

Adds the displacement to the current offset, clamps the result to the range from `0` through `maxOffset()`, and calls `setOffset()`. Scrolling preserves the selection.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setOffset`](ExListView.md#setoffset) · [`ExListView::moveSelect`](ExListView.md#moveselect) · [Examples](#examples)

## getSelect

Get the index of the selected item.

**Synopsis**

```cpp
#include <exux2.h>

int32 getSelect() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

The list stores the selection as an index in the full data set. The index stays the same if the selected item scrolls out of view.

**Returns**

The selected item's index, starting at `0`, or `-1` if no item is selected.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::moveSelect`](ExListView.md#moveselect) · [`ExListView::CbSelect`](ExListView.md#cbselect) · [Examples](#examples)

## setSelect

Select an item and scroll its row into view.

**Synopsis**

```cpp
#include <exux2.h>

void setSelect(int32 index);
```

**Arguments**

- `index` — The index of the item to select in the full list. For a nonempty list, the view clamps it to the range from `0` through `getCount() - 1`.

**Library**

`libexux` → `libex2`

**Description**

Passing `-1` selects the first item in a nonempty list view. If the view is empty, the selection index stays at `-1`. Setting the same index again still scrolls the item into view if needed. If the selection changes, the list sends `CbSelect` after adjusting the offset.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::getSelect`](ExListView.md#getselect) · [`ExListView::moveSelect`](ExListView.md#moveselect) · [`ExListView::CbSelect`](ExListView.md#cbselect) · [Examples](#examples)

## moveSelect

Move the selection by the specified number of rows.

**Synopsis**

```cpp
#include <exux2.h>

void moveSelect(int32 delta);
```

**Arguments**

- `delta` — The number of rows to move. Positive values move toward the end and negative values toward the beginning.

**Library**

`libexux` → `libex2`

**Description**

Does nothing if the list view is empty. If there is no selection, selects the topmost visible item regardless of the requested displacement. Otherwise, limits movement to the ends of the list and applies the selection with `setSelect()`.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::getOffset`](ExListView.md#getoffset) · [`ExListView::scrollBy`](ExListView.md#scrollby) · [Examples](#examples)

## onKeyDown

Move the selection in the list view with a navigation key.

**Synopsis**

```cpp
#include <exux2.h>

uint32 onKeyDown(uint32 key);
```

**Arguments**

- `key` — The virtual key code from the key press message.

**Library**

`libexux` → `libex2`

**Description**

Call from the key handler of a window or popup. `VK_UP` and `VK_DOWN` call `moveSelect()` to move one row. `VK_PRIOR` and `VK_NEXT` move by the visible row count. If there is no selection, any of these four keys selects the topmost visible item. `VK_HOME` selects the first item and `VK_END` selects the last.

**Returns**

`Ex_Break` for a supported navigation key, even if the list view is empty. Returns `Ex_Continue` for other keys.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::moveSelect`](ExListView.md#moveselect) · [`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::getSelect`](ExListView.md#getselect) · [Examples](#examples)

## ExXmlListView

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlListView* create(ExWidget* parent);
const std::string& getItems() const noexcept;
void setItems(const std::string& v);
int32 getSelected() const noexcept;
void setSelected(int32 v);
ExListView& view() noexcept;
const ExListView& view() const noexcept;
void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`parent` is the parent widget. For `setItems()`, `v` contains items separated by vertical bars. For `setSelected()`, `v` is a zero-based index. `x`, `y`, `w`, and `h` specify position and size within the parent.

**Library**

`libexux` → `libex2`

**Description**

XML `<ListView>` uses [ExXmlListView](../../../../libex2/exux/exxmllistview.h). It owns both the source string and the rows, whereas [ExListView::setItems()](#setitems) borrows an array. `"A||C"` gives three rows with a blank middle row. An empty string gives zero rows. Resizing with `setGeometry()` also lays out the inner view at the new size.

`setSelected(-1)` clears the selection. Calling `view().setSelect(-1)` on a nonempty inner view selects the first row. A call to `setSelected(2)` before loading any rows records the request. `setItems()` then clamps it to the available range.

The [adapter](../../../../libex2/exux/exxmllistview.cpp) suppresses [ExEvent::Change](ExBasic.md#exevent) for property assignments. When the user selects another row, `onChange` receives the new index. The entire control, including its rows and buttons, occupies one tab stop.

**Returns**

`create()` returns the new widget, or `nullptr` if initialization fails. `getItems()` returns a const reference to the source string. `getSelected()` returns the current index or `-1`. `view()` returns a reference to the inner view, with type `const ExListView&` for a const object. Setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExXmlListView`](ExXmlListView.md) · [`ExListView::setSelect`](#setselect) · [`ExBasic::setFont`](ExBasic.md#setfont) · [`ExListModel`](ExListModel.md) · [Examples](#examples)

## Examples

![End selects Jeju at offset 2. Scrolling back up preserves selection 4 outside the visible rows.](img/ExListView.svg)

Display five cities with three reusable row widgets. `setup()` prints the initial selection. While the list view is active, forward navigation keys from the `ExWindow` key handler to `onKeyDown()`.

```cpp
#include <exux2.h>
#include <cassert>
#include <cstdio>
#include <iterator>

struct CityList : ExListView {
    bool setup(ExWidget& parent, ExRect bounds) {
        // Keep the array alive after the function returns. The list does not copy it.
        static const char* const cities[] = {"Seoul", "Busan", "Daegu", "Gwangju", "Jeju"};
        if (init(&parent, "cities", 3) != 0U) return false;
        layout(bounds);
        setItems(cities, static_cast<int32>(std::size(cities)));
        if (!link(this, &CityList::onSelection, CbSelect).linked()) {
            destroy();
            return false;
        }
        setSelect(0);
        return true;
    }

    uint32 onSelection(ExWidget*, ExCbInfo*) {
        if (const char* city = getItemText(getSelect())) {
            std::puts(city);
        }
        return Ex_Continue;
    }
};

void checkNavigation(CityList& list) {
    list.onKeyDown(VK_END);
    assert(list.getSelect() == 4 && list.getOffset() == 2);
    list.scrollBy(-2);
    assert(list.getSelect() == 4 && list.getOffset() == 0);
    list.onKeyDown(VK_END);
    assert(list.getOffset() == 2);
}
```

Run `checkNavigation()` only after `setup()` returns `true`. The initial `Seoul` is followed by a single `Jeju`. The call to `scrollBy()` scrolls back to the top while preserving the selection. The second End brings the same selection back into view without sending `CbSelect`.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exlistview-class) · [API index](README.md)
