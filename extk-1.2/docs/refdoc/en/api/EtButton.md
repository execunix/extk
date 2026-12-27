# EtButton API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtButton.md)

Change a button’s text and enable or disable the button.

[libextk/etbutton.h](../../../../libextk/etbutton.h) · [libextk/etbutton.cpp](../../../../libextk/etbutton.cpp)

Inherits from [ExWidget](ExWidget.md).

The default Cairo skin retains one glyph layout per button. Changes to the UTF-8 text or scaled font trigger a new layout. Layouts for strings longer than 256 bytes are temporary. In the EXGL build, load the bitmap pack for fixed labels with `exglLoadFonts()` before entering the event loop.

[`init`](#init) · [`getText`](#gettext) · [`setText`](#settext) · [`setEnabled`](#setenabled) · [`isEnabled`](#isenabled) · [`linkGroup`](#linkgroup)

## init

Initialize a text button and register its default drawing function.

**Synopsis**

```cpp
#include <extk.h>

uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
```

**Arguments**

- `parent` — The parent widget. Pass `nullptr` to initialize the button without a parent.
- `name` — The widget name. The button copies the string. If you pass `nullptr`, it uses its address as the name.
- `text` — The text to display. The button copies the string and treats `nullptr` as an empty string.
- `id` — The widget's integer ID. It defaults to `0` and is independent of the ID assigned by a button group.

**Library**

`libextk` → `libex2`

**Description**

Calls `ExWidget::init()` and sets `Ex_Selectable`, `Ex_AutoHighlight`, and `Ex_FocusRender`. Set the position and size when laying out the parent's children. To use the application's skin, replace `drawFunc` after initialization. Reinitializing a destroyed button does not restore its group membership.

**Returns**

The result of `ExWidget::init()`, currently `0`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`EtButton::setText`](EtButton.md#settext) · [`EtButton::setEnabled`](EtButton.md#setenabled) · [`EtButtonGroup::addButton`](EtButtonGroup.md#addbutton) · [Examples](#examples)

## getText

Get the button label.

**Synopsis**

```cpp
#include <extk.h>

const char* getText() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

The pointer refers to the internal buffer of a `std::string` owned by the button. Do not free it. To keep the string, copy it before changing the label or reinitializing the button.

**Returns**

A read-only, null-terminated string, or an empty string if the button has no label.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`EtButton::setText`](EtButton.md#settext) · [`EtButton::init`](EtButton.md#init) · [Examples](#examples)

## setText

Change the button label.

**Synopsis**

```cpp
#include <extk.h>

void setText(const char* text);
```

**Arguments**

- `text` — The string to copy. `nullptr` specifies an empty string.

**Library**

`libextk` → `libex2`

**Description**

Replaces the internal string and requests a redraw with `damage()` only if the text changes. The button retains its size even if the length of the label changes.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`EtButton::getText`](EtButton.md#gettext) · [`EtButton::init`](EtButton.md#init) · [Examples](#examples)

## setEnabled

Enable or disable the button.

**Synopsis**

```cpp
#include <extk.h>

void setEnabled(bool enable);
```

**Arguments**

- `enable` — `true` clears `Ex_Ghost` and `false` sets it.

**Library**

`libextk` → `libex2`

**Description**

Calls `damage()` after setting the state. This function leaves `Ex_Blocked` unchanged, so a blocked button remains disabled even if you pass `true`. Listeners on disabled buttons may still receive pointer events. Check `isEnabled()` before executing a command.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`EtButton::isEnabled`](EtButton.md#isenabled) · [`EtButtonGroup::setCheckedId`](EtButtonGroup.md#setcheckedid) · [Examples](#examples)

## isEnabled

Determine whether the button is enabled from its own flags.

**Synopsis**

```cpp
#include <extk.h>

bool isEnabled() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

Checks only `Ex_Ghost` and `Ex_Blocked` on the button. To check ancestor state, visibility, and focus eligibility as well, specify a scope with `ExFocusScope::available()`.

**Returns**

`true` if both flags are clear, or `false` if either is set.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`EtButton::setEnabled`](EtButton.md#setenabled) · [`ExFocusScope::available`](ExFocusScope.md#available) · [Examples](#examples)

## linkGroup

Register the activation listener that manages this button’s group membership.

**Synopsis**

```cpp
#include <extk.h>

template <typename A>
ExLink linkGroup(const ExWeakLife& life, A* receiver,
                          uint32(A::*method)(ExWidget*, ExCbInfo*));
```

**Arguments**

- `life` — A token that expires no later than the receiver’s lifetime.
- `receiver` — The object that manages the group. The button does not own it.
- `method` — A member function of the receiver that accepts the button and callback information.

**Library**

`libextk` → `libex2`

**Description**

Use [EtButtonGroup::addButton()](EtButtonGroup.md#addbutton) in an application. Use `linkGroup()` when implementing custom group behavior. Each button can have one live group link. To link another group, unlink the existing registration or invalidate its lifetime token first.

The function calls [ExWidget::link()](ExWidget.md#link) with `Ex_CbActivate` and priority `3U`. Discarding the handle leaves the registration active. The same listener can run during several phases of a press and release. Check `info->type == Ex_CbActivate` and the button’s enabled state before committing a selection.

**Returns**

An `ExLink` handle for the registered listener on success. Returns an empty handle if a live group link already exists, the button has been destroyed, the token has expired, or either `receiver` or `method` is null. An existing link remains active.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExLink::linked`](ExLink.md#linked) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`EtButtonGroup::addButton`](EtButtonGroup.md#addbutton) · [Examples](#examples)

## Examples

![Activation changes Confirm to Confirmed and disables the button. reset() enables it again.](img/EtButton.svg)

Call `setup()` once after initializing the parent. Each confirmation changes only the label and enabled state, so the listener stays registered.

```cpp
#include <extk.h>

// Store this button as a member of its parent and allow a single confirmation.
struct ConfirmButton : EtButton {
    void setup(ExWidget& parent, ExRect bounds) {
        init(&parent, "confirm", "Confirm");
        layout(bounds);
        link(this, &ConfirmButton::onConfirm, Ex_CbActivate);
    }

    void reset() {
        setText("Confirm");
        setEnabled(true);
    }

    uint32 onConfirm(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && isEnabled()) {
            setText("Confirmed");
            setEnabled(false);
        }
        return Ex_Continue;
    }
};
```

The label stays `Confirm` while the button is pressed. Completing the click changes it to `Confirmed` and removes the button from focus traversal. Call `reset()` at the start of the next operation to enable confirmation again.

For a custom group, let the receiver manage the lifetime token. Call `observer.attach(button)` twice on a button with no group. Only the first handle is linked. Activating the button records its ID in `lastId`. Calling `observer.life.invalidate()` unlinks every group listener registered with that lifetime.

```cpp
#include <extk.h>

struct ButtonObserver {
    ExLife life;
    int32 lastId = -1;

    uint32 onActivate(ExWidget* sender, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && static_cast<EtButton*>(sender)->isEnabled()) {
            lastId = sender->id;
        }
        return Ex_Continue;
    }

    ExLink attach(EtButton& button) {
        return button.linkGroup(life.weak(), this, &ButtonObserver::onActivate);
    }
};
```

[focus.cpp](../../../../libextk/tests/focus.cpp) · [test.cpp](../../../../libextk/tests/test.cpp) · [Back to top](#etbutton-api) · [API index](README.md)
