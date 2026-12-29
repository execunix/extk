# ExRadioButton class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExRadioButton.md)

Selecting a radio button clears the previous selection in its group. `ExRadioButton` derives from [ExBasic](ExBasic.md) and uses the parent widget and group name to determine which buttons share a selection.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setText`](#settext) · [`setGroup`](#setgroup) · [`setChecked`](#setchecked) · [`getCheckedInGroup`](#getcheckedingroup)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExRadioButton() noexcept;
static ExRadioButton* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new control’s parent.

**Library**

`libextk` → `libex2`

**Description**

The XML tag is `<RadioButton>`. Initially, the button is unchecked and both `text` and `group` are empty.

Use [setGeometry()](ExBasic.md#setgeometry) to position and size the widget returned by `create()`. Destroy it with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the newly allocated `ExRadioButton`. `uiClass()` returns `&ExRadioButton::klass`.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setText`](#settext) · [`ExBasic::setProp`](ExBasic.md#setprop) · [Examples](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(const std::string& v);
const std::string& getText() const noexcept;
```

**Arguments**

`v` is the UTF-8 label. An empty string clears the label.

**Library**

`libextk` → `libex2`

**Description**

The label appears to the right of the circle. `setText()` copies the string and requests a redraw. Changing the label preserves the selection.

**Returns**

`setText()` returns no value. `getText()` returns a const reference to the stored label.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setChecked`](#setchecked) · [`ExBasic::setFont`](ExBasic.md#setfont) · [Examples](#examples)

## setGroup

**Synopsis**

```cpp
#include <exux2.h>

void setGroup(const std::string& v);
const std::string& getGroup() const noexcept;
```

**Arguments**

`v` is the group name. An empty string is a valid group name.

**Library**

`libextk` → `libex2`

**Description**

Radio buttons with the same parent and group name share a selection. Moving a checked button to another group clears the previous selection in the new group.

In C++, call `setGroup()` before `setChecked(true)`. The [XML loader](../../../../libex2/exux/exdoc.cpp) applies `group` before `checked` regardless of attribute order.

**Returns**

`setGroup()` returns no value. `getGroup()` returns a const reference to the stored name.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`getCheckedInGroup`](#getcheckedingroup) · [ExButtonGroup](ExButtonGroup.md) · [Examples](#examples)

## setChecked

**Synopsis**

```cpp
#include <exux2.h>

void setChecked(bool v);
bool getChecked() const noexcept;
```

**Arguments**

Pass `true` to select this button or `false` to clear it.

**Library**

`libextk` → `libex2`

**Description**

`setChecked(true)` clears all other buttons in the group. Clearing the current selection with `setChecked(false)` can leave the group without a selection. The function emits no events.

When the user selects a new button, that button sends `1` with `ExEvent::Change`. The button cleared automatically emits no event. If the selected button survives, it then sends `0` with `ExEvent::Click`. Activating the selected button again keeps it selected and emits only `Click`.

**Returns**

`setChecked()` returns no value. `getChecked()` returns `true` when the control is checked.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setGroup`](#setgroup) · [`ExBasic::on`](ExBasic.md#on) · [Examples](#examples)

## getCheckedInGroup

**Synopsis**

```cpp
#include <exux2.h>

ExRadioButton* getCheckedInGroup();
const ExRadioButton* getCheckedInGroup() const;
```

**Arguments**

None.

**Library**

`libextk` → `libex2`

**Description**

The lookup checks this button first. If it is unchecked, the search starts at the first child of the parent and looks for a checked radio button in the same group.

**Returns**

Returns a pointer to the checked button or `nullptr` if the group has no selection. The const overload returns a pointer to a read-only button.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setChecked`](#setchecked) · [`setGroup`](#setgroup) · [Examples](#examples)

## Examples

On the GUI thread, add two buttons to the same parent and select an audio quality.

```cpp
#include <exux2.h>

ExRadioButton* addQuality(ExWidget& parent) {
    auto* low = ExRadioButton::create(&parent);
    auto* high = ExRadioButton::create(&parent);
    low->setGeometry(16, 16, 128, 32);
    high->setGeometry(16, 52, 128, 32);
    low->setText("Low");
    high->setText("High");
    low->setGroup("quality");
    high->setGroup("quality");
    high->setChecked(true);
    return low;
}
```

Calling `getCheckedInGroup()` on the returned button initially gives the `High` button. Click `Low` to clear `High`. The same call now returns the `Low` button.
