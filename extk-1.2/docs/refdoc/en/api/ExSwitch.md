# ExSwitch class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSwitch.md)

Click the switch to move the thumb between the left and right ends. `ExSwitch`, derived from [ExBasic](ExBasic.md), displays an on/off state.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setChecked`](#setchecked)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExSwitch() noexcept;
static ExSwitch* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new control’s parent.

**Library**

`libexux` → `libex2`

**Description**

The XML tag is `<Switch>`. The `checked` property defaults to `false`. The switch has no built-in text. Place an [ExLabel](ExLabel.md) beside it for a caption.

Use [setGeometry()](ExBasic.md#setgeometry) to position and size the widget returned by `create()`. Destroy it with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the newly allocated `ExSwitch`. `uiClass()` returns `&ExSwitch::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setChecked`](#setchecked) · [`ExBasic::setProp`](ExBasic.md#setprop) · [Examples](#examples)

## setChecked

**Synopsis**

```cpp
#include <exux2.h>

void setChecked(bool v);
bool getChecked() const noexcept;
```

**Arguments**

Pass `true` to turn the switch on or `false` to turn it off.

**Library**

`libexux` → `libex2`

**Description**

The thumb sits on the right when on and on the left when off. `setChecked()` stores the state and requests a redraw without emitting an event.

Activating the switch toggles the state and sends `1` for on or `0` for off with `ExEvent::Change`. In XML, set `onChange` to the handler name.

**Returns**

`setChecked()` returns no value. `getChecked()` returns `true` when the switch is on.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExBasic::on`](ExBasic.md#on) · [ExCheckBox](ExCheckBox.md) · [Examples](#examples)

## Examples

Initialize a switch on the GUI thread using the saved night mode setting.

```cpp
#include <exux2.h>

ExSwitch* addNightMode(ExWidget& parent, bool nightMode) {
    auto* toggle = ExSwitch::create(&parent);
    toggle->setGeometry(16, 16, 56, 28);
    toggle->setChecked(nightMode);
    return toggle;
}
```

With `addNightMode(parent, true)`, the thumb starts on the right. Click once to move it to the left and make `getChecked()` return `false`.
