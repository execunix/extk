# ExTabBar class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTabBar.md)

`ExTabBar` derives from [ExBasic](ExBasic.md) and displays one row of equal-width tabs. Its XML tag is `<TabBar>`. The application chooses which content to show for each tab.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setItems`](#setitems) · [`setSelected`](#setselected)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExTabBar() noexcept;
static ExTabBar* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new widget’s parent.

**Library**

`libextk` → `libex2`

**Description**

A new tab bar has no items and stores `0` as the selected index. Supplying a nonempty initial list with [setItems()](#setitems) highlights the first tab.

**Returns**

`create()` returns a pointer to the new `ExTabBar`. Object allocation failure throws `std::bad_alloc`. `uiClass()` returns `&ExTabBar::klass`.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setItems`](#setitems) · [`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setItems

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const std::string& v);
const std::string& getItems() const noexcept;
int32 getItemCount() const noexcept;
std::string getItem(int32 index) const;
```

**Arguments**

`v` contains tab captions separated by `|`. `index` is a zero-based item index.

**Library**

`libextk` → `libex2`

**Description**

An empty string clears the items. Consecutive and trailing separators preserve empty items, so `A||C|` creates four items. The tab bar clamps the stored selection to the range from `-1` to the last index. Clearing the list sets the selection to `-1`, which persists when you add captions again.

**Returns**

`setItems()` returns no value. `getItems()` returns a const reference to the stored string, and `getItemCount()` returns the item count. `getItem()` returns a copy of the item or an empty string for an invalid index.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setSelected`](#setselected) · [Examples](#examples)

## setSelected

**Synopsis**

```cpp
#include <exux2.h>

void setSelected(int32 v);
int32 getSelected() const noexcept;
```

**Arguments**

`v` is a zero-based tab index. Pass `-1` to clear the selection.

**Library**

`libextk` → `libex2`

**Description**

`setSelected()` stores the supplied value unchanged and requests a redraw. An invalid index leaves all tabs unhighlighted. Setting the index in code does not emit `ExEvent::Change`.

Selecting a different tab by pointer or keyboard emits `ExEvent::Change` with the new index. Left and Down decrease the index, and Right and Up increase it. `Home` selects the first tab and `End` selects the last.

**Returns**

`getSelected()` returns the stored index. `setSelected()` returns no value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setItems`](#setitems) · [`ExBasic::on`](ExBasic.md#on) · [Examples](#examples)

## Examples

On the GUI thread, lay out three tabs and register a selection handler.

```cpp
#include <exux2.h>

ExTabBar* addTabs(ExWidget& parent) {
    auto* tabs = ExTabBar::create(&parent);
    tabs->setGeometry(8, 8, 300, 36);
    tabs->setItems("Input|Output|Status");
    tabs->setSelected(1);
    tabs->on(ExEvent::Change, [tabs](ExBasic&, int32 index) {
        tabs->setFg(index == 2 ? 0xff008060U : 0U);
    });
    return tabs;
}
```

The tab bar initially highlights `Output`. Selecting `Status` passes index `2` to the handler, which changes the text color of the unselected tabs.
