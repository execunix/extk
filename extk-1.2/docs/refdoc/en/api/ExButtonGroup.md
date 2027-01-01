# ExButtonGroup class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExButtonGroup.md)

Assign each button a unique ID within the group and choose whether users can select one button or several.

[libex2/exux/exbuttongroup.h](../../../../libex2/exux/exbuttongroup.h) · [libex2/exux/exbuttongroup.cpp](../../../../libex2/exux/exbuttongroup.cpp)

[`changed`](#changed) · [`addButton`](#addbutton) · [`setExclusive`](#setexclusive) · [`setCheckedId`](#setcheckedid) · [`checkedId`](#checkedid) · [`isChecked`](#ischecked)

## changed

Specify the callback to run when the group selection changes.

**Synopsis**

```cpp
#include <exux2.h>

std::function<void(int32 id, bool checked)> changed;
```

**Arguments**

- `id` — The group ID supplied when setting the selection.
- `checked` — The requested state for that ID. `true` selects the button and `false` deselects it.

**Library**

`libexux` → `libex2`

**Description**

If `setCheckedId()` changes one or more buttons, it calls the registered callback once after requesting redraws. In single-selection mode, the group does not send a separate notification for each deselected button. Registering or destroying a button alone does not trigger the callback. Keep objects captured by reference alive until the callback completes.

**Returns**

No return value.

**Classification**

Callback. Runs on the GUI thread.

**See also**

[`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [`ExButtonGroup::setExclusive`](ExButtonGroup.md#setexclusive) · [`ExButtonGroup::isChecked`](ExButtonGroup.md#ischecked) · [Examples](#examples)

## addButton

Register a button with the group and let activation control its selection.

**Synopsis**

```cpp
#include <exux2.h>

bool addButton(ExButton* button, int32 id);
```

**Arguments**

- `button` — The button to register. The group does not take ownership.
- `id` — An integer of `0` or greater, unique within the group, and independent of `button->id`.

**Library**

`libexux` → `libex2`

**Description**

A button can belong to only one group in either selection mode. If a single-selection group already has a selected button, the group clears `Ex_Set` on the new button. The group processes selection for enabled buttons only during the `Ex_CbActivate` phase of activation. Destroying a button frees its ID for reuse. Destroying the group allows the remaining buttons to join another group.

The group tracks each registration with a [lifetime token](ExWeakLife.md) and a [link handle](ExLink.md). Reinitializing a button at the same address leaves the previous registration expired. The next `addButton()` prunes expired entries before checking for duplicate IDs.

**Returns**

Returns `true` on successful registration. Returns `false` if the button is `nullptr`, has been destroyed, or already belongs to any group. A negative ID or an ID already in use in this group also causes the call to return `false`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButton::init`](ExButton.md#init) · [`ExButton::linkGroup`](ExButton.md#linkgroup) · [`ExButtonGroup::setExclusive`](ExButtonGroup.md#setexclusive) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [Examples](#examples)

## setExclusive

Switch between single and multiple selection.

**Synopsis**

```cpp
#include <exux2.h>

void setExclusive(bool enabled);
```

**Arguments**

- `enabled` — `true` enables single selection, the default. `false` enables multiple selection.

**Library**

`libexux` → `libex2`

**Description**

Enabling single selection keeps only the first selected button in registration order. If this deselects any buttons, the group calls `changed` once with the retained ID and `true`. If no button is selected, none becomes selected. Enabling multiple selection preserves all selections. Each activation then toggles only the activated button.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [`ExButtonGroup::checkedId`](ExButtonGroup.md#checkedid) · [`ExButtonGroup::changed`](ExButtonGroup.md#changed) · [Examples](#examples)

## setCheckedId

Select or deselect a button by group ID.

**Synopsis**

```cpp
#include <exux2.h>

bool setCheckedId(int32 id, bool checked = true);
```

**Arguments**

- `id` — The group ID passed to `addButton()`.
- `checked` — `true` selects the button and `false` deselects it. The default is `true`.

**Library**

`libexux` → `libex2`

**Description**

In single-selection mode, `true` also deselects the other buttons. Passing `false` deselects only the specified button, so the group can have no selection. A direct call can change the state of a disabled button. The group calls `damage()` on each button whose `Ex_Set` flag changes, then calls the registered `changed` callback once if anything changed.

**Returns**

`true` if the ID identifies a valid button, even if the requested state matches its current state. Returns `false` if the ID is unknown or the button has been destroyed or unlinked.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButtonGroup::changed`](ExButtonGroup.md#changed) · [`ExButtonGroup::isChecked`](ExButtonGroup.md#ischecked) · [`ExButtonGroup::setExclusive`](ExButtonGroup.md#setexclusive) · [Examples](#examples)

## checkedId

Find the group ID of the first selected button in registration order.

**Synopsis**

```cpp
#include <exux2.h>

int32 checkedId() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

Checks valid links in registration order for the first button with `Ex_Set` set. In multiple-selection mode, call `isChecked()` for each ID to retrieve all selections.

**Returns**

The selected button's group ID, or `-1` if no valid button is selected.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButtonGroup::isChecked`](ExButtonGroup.md#ischecked) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [Examples](#examples)

## isChecked

Check a button's selection state by group ID.

**Synopsis**

```cpp
#include <exux2.h>

bool isChecked(int32 id) const noexcept;
```

**Arguments**

- `id` — The group ID assigned at registration.

**Library**

`libexux` → `libex2`

**Description**

Checks `Ex_Set` if the button is alive and its link to the group remains valid. Works in both selection modes.

**Returns**

`true` if the button with `id` is selected, or `false` if it is unselected or has no valid registration.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButtonGroup::checkedId`](ExButtonGroup.md#checkedid) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [Examples](#examples)

## Examples

![Pressing Fahrenheit moves the exclusive selection from ID 0 to 1. A second press leaves it there.](img/ExButtonGroup.svg)

Create a temperature unit selector. Start with two unselected buttons that do not belong to any group.

```cpp
#include <exux2.h>
#include <cstdio>

// Pass two initialized buttons and an empty group. Keep the group alive while selection is needed.
bool setupTemperatureUnits(ExButtonGroup& units, ExButton& celsius,
                           ExButton& fahrenheit) {
    if (!units.addButton(&celsius, 0) || !units.addButton(&fahrenheit, 1)) {
        return false;
    }
    units.setExclusive(true);
    units.changed = [](int32 id, bool checked) {
        if (checked) {
            std::puts(id == 0 ? "Celsius" : "Fahrenheit");
        }
    };
    return units.setCheckedId(0);
}
```

Successful setup prints `Celsius`. Clicking the Fahrenheit button changes `checkedId()` to `1` and prints `Fahrenheit` once. Clicking it again leaves the selection unchanged and prints nothing.

[input.cpp](../../../../libex2/exux/tests/input.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exbuttongroup-class) · [API index](README.md)
