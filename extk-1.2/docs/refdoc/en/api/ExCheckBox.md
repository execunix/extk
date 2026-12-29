# ExCheckBox class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCheckBox.md)

Click the box or its label to show or hide the check mark. Use `ExCheckBox`, derived from [ExBasic](ExBasic.md), for options that can be selected independently.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setText`](#settext) · [`setChecked`](#setchecked)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExCheckBox() noexcept;
static ExCheckBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the new control’s parent.

**Library**

`libextk` → `libex2`

**Description**

The XML tag is `<CheckBox>`. The control starts unchecked with an empty label. Set its initial appearance with the `text` and `checked` properties.

Use [setGeometry()](ExBasic.md#setgeometry) to position and size the widget returned by `create()`. Destroy it with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the newly allocated `ExCheckBox`. `uiClass()` returns `&ExCheckBox::klass`.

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

The label appears to the right of the box, vertically centered. `setText()` copies the string and requests a redraw. Changing the label preserves the selection.

**Returns**

`setText()` returns no value. `getText()` returns a const reference to the stored label.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setChecked`](#setchecked) · [`ExBasic::setFont`](ExBasic.md#setfont) · [Examples](#examples)

## setChecked

**Synopsis**

```cpp
#include <exux2.h>

void setChecked(bool v);
bool getChecked() const noexcept;
```

**Arguments**

Pass `true` to show the check mark or `false` to clear it.

**Library**

`libextk` → `libex2`

**Description**

`setChecked()` stores the state and requests a redraw without emitting an event.

Activating the check box toggles its state and sends the new value, `1` or `0`, with `ExEvent::Change`. If the widget survives the handler, `ExEvent::Click` follows with `0`. Read the selection from the `Change` value or `getChecked()`.

**Returns**

`setChecked()` returns no value. `getChecked()` returns `true` when the control is checked.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`ExBasic::on`](ExBasic.md#on) · [ExSwitch](ExSwitch.md) · [ExRadioButton](ExRadioButton.md) · [Examples](#examples)

## Examples

Create an auto-start option on the GUI thread and show its state in the label.

```cpp
#include <exux2.h>

ExCheckBox* addAutoStart(ExWidget& parent) {
    auto* box = ExCheckBox::create(&parent);
    box->setGeometry(16, 16, 208, 32);
    box->setChecked(true);
    box->setText("Auto start: on");
    box->on(ExEvent::Change, [](ExBasic& sender, int32 value) {
        static_cast<ExCheckBox&>(sender).setText(value ? "Auto start: on" : "Auto start: off");
    });
    return box;
}
```

The box initially shows a check mark and `Auto start: on`. Click once to clear the mark and change the label to `Auto start: off`.
