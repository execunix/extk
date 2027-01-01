# ExComboBox class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExComboBox.md)

Tap the combo box to open a popup listing the available items. When you confirm a selection, the combo box displays the selected item’s name. `ExComboBox` derives from [ExBasic](ExBasic.md) and corresponds to the XML tag `<ComboBox>`.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setItems`](#setitems) · [`setSelected`](#setselected) · [`setPlaceholder`](#setplaceholder) · [`setMaxVisible`](#setmaxvisible) · [`open`](#open)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExComboBox();
static ExComboBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new widget’s parent.

**Library**

`libexux` → `libex2`

**Description**

The popup starts closed and the selected index is `-1`. Supply the items and size the box with [setGeometry()](ExBasic.md#setgeometry). Destroying the widget also closes its popup.

**Returns**

`create()` returns a pointer to the new `ExComboBox`. Object allocation failure throws `std::bad_alloc`. `uiClass()` returns `&ExComboBox::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setItems`](#setitems) · [`open`](#open) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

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

`v` contains choices separated by `|`. `index` is a zero-based item index.

**Library**

`libexux` → `libex2`

**Description**

An empty string clears the items. Consecutive and trailing separators preserve empty items, so `A||C|` creates four items. The popup uses its own copy of the choices. `setItems()` closes an open popup, replaces the choices, and clamps the selected index between `-1` and the last index.

**Returns**

`setItems()` returns no value. `getItems()` returns a const reference to the stored string, and `getItemCount()` returns the item count. `getItem()` returns a copy of the item or an empty string for an invalid index. `getSelectedText()` returns the selected text or an empty string if nothing is selected.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setSelected`](#setselected) · [`open`](#open) · [Examples](#examples)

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

An index supplied before the choices takes effect in [setItems()](#setitems). With items present, the box clamps the index between `-1` and the last index. An open popup updates its list selection as well.

Programmatic selection does not emit `ExEvent::Change`. When the user confirms a different item, the box closes the popup and emits `ExEvent::Change` with the new index.

**Returns**

`setSelected()` returns no value. `getSelected()` returns the selected index or `-1` when the list is empty or nothing is selected.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`open`](#open) · [`ExBasic::on`](ExBasic.md#on) · [Examples](#examples)

## setPlaceholder

**Synopsis**

```cpp
#include <exux2.h>

void setPlaceholder(const std::string& v);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`v` is the UTF-8 prompt to show when nothing is selected.

**Library**

`libexux` → `libex2`

**Description**

The prompt defaults to an empty string. Selecting an empty item hides the prompt too. Use [getSelected()](#setselected) to check for a selection.

**Returns**

`getPlaceholder()` returns a const reference to the stored prompt. `setPlaceholder()` returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setSelected`](#setselected) · [`setItems`](#setitems) · [Examples](#examples)

## setMaxVisible

**Synopsis**

```cpp
#include <exux2.h>

void setMaxVisible(int32 v) noexcept;
int32 getMaxVisible() const noexcept;
```

**Arguments**

`v` is the maximum number of visible rows. The default is `6`.

**Library**

`libexux` → `libex2`

**Description**

The next time the popup opens, it uses at least one row and at most the item count. Each row is as tall as the box or 24 pixels, whichever is greater. The XML property `maxVisible` accepts values from 1 to 50.

**Returns**

`getMaxVisible()` returns the supplied value unchanged. `setMaxVisible()` returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`open`](#open) · [Examples](#examples)

## open

**Synopsis**

```cpp
#include <exux2.h>

void open();
void close();
bool isOpen() const noexcept;
```

**Arguments**

None.

**Library**

`libexux` → `libex2`

**Description**

`open()` does nothing if the popup is already open, there are no choices, the box has no `ExWindow`, or the widget has been destroyed. The popup places its [ExListBox](ExListBox.md) below the box. If there is too little space below and enough space above, it opens above the box.

The popup draws within the list bounds and uses [setSelect()](ExWidget.md#setselect) to extend its input area for outside taps. In an isolated document, the popup ignores input outside the screen or in areas clipped by an ancestor. When [setGeometry()](ExBasic.md#setgeometry) resizes the screen and applies child anchors, the popup checks again whether to place the list above or below the box. Resizing the screen directly with [ExWidget::setSize()](ExWidget.md#setsize) or [setArea()](ExWidget.md#setarea) leaves the list in place.

With the popup open, use `↑`, `↓`, `Page Up`, `Page Down`, `Home`, or `End` to preview an item. Press `Enter` or `Space` to confirm it. The `←` and `→` keys leave the preview unchanged. Pressing `Esc` or tapping outside the list closes the popup without committing the change. Pressing `Tab` also closes the popup without committing and lets focus navigation continue. `close()` does nothing if the popup is already closed.

**Returns**

`isOpen()` returns `true` while the popup is open. `open()` and `close()` return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setMaxVisible`](#setmaxvisible) · [`setSelected`](#setselected) · [Examples](#examples)

## Examples

On the GUI thread, pass an `ExScreen` as `parent` to add the combo box. Leave room below the box for two rows in the popup.

```cpp
#include <exux2.h>

ExComboBox* addSpeed(ExWidget& parent) {
    auto* speed = ExComboBox::create(&parent);
    speed->setGeometry(12, 12, 180, 32);
    speed->setPlaceholder("Choose speed");
    speed->setItems("Low|Medium|High");
    speed->setMaxVisible(2);
    return speed;
}
```

The box initially displays `Choose speed`. After you select `Medium` in the popup, `getSelected()` returns `1` and `isOpen()` returns `false`.
