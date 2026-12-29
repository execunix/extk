# ExFocusScope class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExFocusScope.md)

Move focus and dispatch key input within the widget tree rooted at the specified widget.

[libex2/extk/exfocus.h](../../../../libex2/extk/exfocus.h) · [libex2/extk/exfocus.cpp](../../../../libex2/extk/exfocus.cpp)

[`ExFocusScope`](#exfocusscope) · [`available`](#available) · [`move`](#move) · [`dispatchKey`](#dispatchkey) · [`activate`](#activate)

## ExFocusScope

Use a widget's subtree as the scope for focus traversal and input dispatch.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExFocusScope(ExWidget& root) noexcept;
```

**Arguments**

- `root` — The window or container at the root of the scope. The scope stores a reference, so keep the object alive while using the scope.

**Library**

`libex2`

**Description**

Focus traversal excludes the root widget, but key events can reach it. The scope checks the current widget tree and visibility on each move because it does not cache descendants.

**Returns**

Constructors have no return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::move`](ExFocusScope.md#move) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [Examples](#examples)

## available

Check whether a widget belongs to the scope and meets the input requirements.

**Synopsis**

```cpp
#include <extk2.h>

static bool available(const ExWidget& root, const ExWidget* widget, uint32 required = Ex_Selectable);
```

**Arguments**

- `root` — The root widget of the scope. The root itself is ineligible.
- `widget` — A non-owning pointer to the widget to check. `nullptr` yields `false`.
- `required` — A mask of eligible target flags. The target needs at least one of the specified bits. Pass `0` to skip this flag check.

**Library**

`libex2`

**Description**

Walks from the target to the window and checks that the path passes through `root`. The target and every ancestor must have `Ex_Visible` set and `Ex_Ghost`, `Ex_Blocked`, and `Ex_Destroyed` clear. This function does not check the widget's size or how much other widgets obscure it.

**Returns**

`true` if the descendant belongs to a window and meets all requirements, or `false` otherwise.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExFocusScope::move`](ExFocusScope.md#move) · [`ExFocusScope::activate`](ExFocusScope.md#activate) · [`ExWidget::isVisible`](ExWidget.md#isvisible) · [Examples](#examples)

## move

Move focus by the specified number of positions, wrapping at each end.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* move(int32 steps, std::initializer_list<ExWidget*> order = {}) const;
```

**Arguments**

- `steps` — The number of positions to move in the candidate list. Positive values move forward, negative values move backward, and `0` keeps the current candidate.
- `order` — An explicit traversal order. The scope uses the widget pointers only during this call. An empty list selects widget tree order.

**Library**

`libex2`

**Description**

Automatic traversal selects descendants of the root with `Ex_Selectable` set. An explicit `order` also admits widgets with only `Ex_FocusRender` set. Both paths use [`available()`](#available) to skip unavailable targets.

The first pass counts candidates and finds the first occurrence of the current focus. The second pass selects a target before calling [`giveFocus()`](ExWindow.md#givefocus). A widget listed twice occupies two positions. Navigation wraps at both ends. When the current focus is absent, negative steps select the last candidate and zero or positive steps select the first.

**Returns**

A non-owning pointer to the current focus returned by the window's `giveFocus()`, or `nullptr` if there is no window or candidate.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [Examples](#examples)

## dispatchKey

Dispatch a key event from the current focus up to the root widget.

**Synopsis**

```cpp
#include <extk2.h>

bool dispatchKey(ExMsg& message) const;
```

**Arguments**

- `message` — The `WM_KEYDOWN` or `WM_KEYUP` message to dispatch. The callbacks receive the address of the same message, which must remain valid for the duration of the call.

**Library**

`libex2`

**Description**

Dispatches `WM_KEYUP` as `Ex_CbKeyRelease`. For `WM_KEYDOWN`, bit `0x40000000` of `lParam` selects `Ex_CbKeyRepeat` when set and `Ex_CbKeyPress` when clear. Dispatch starts at the focused widget and proceeds up the parent chain. A focused descendant receives keys even if `Ex_Selectable` is clear.

**Returns**

`true` if a listener returns `Ex_Break` or a termination signal, or if a change to focus, target lifetime, or scope validity stops propagation. Returns `false` for a missing target, an unrelated message, or propagation all the way through the scope.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::activate`](ExFocusScope.md#activate) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [Examples](#examples)

## activate

Send an activation event to the focused selectable descendant.

**Synopsis**

```cpp
#include <extk2.h>

bool activate(ExMsg& message) const;
```

**Arguments**

- `message` — The input message that triggered activation. Callbacks can access the same message with `ExCbInfo::exmsg` while running.

**Library**

`libex2`

**Description**

Checks the target against the default conditions of `available()`, then invokes the `Ex_CbActivate` listeners. It neither forwards the event to parents nor moves focus.

**Returns**

`true` if a target was found and activation was attempted, even if it has no registered listener. Returns `false` if there is no window or valid target.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExDialog::setDefaultButton`](ExDialog.md#setdefaultbutton) · [Examples](#examples)

## Examples

![When middle is hidden, Tab moves from first to last and Shift+Tab moves back.](img/ExFocusScope.svg)

In the window filter, offer each key to the focused widget first. If the widget consumes it, stop before applying the form shortcut.

```cpp
#include <extk2.h>

// Forward key messages for the current form from the window filter.
uint32 handleFormKey(ExWidget& form, ExMsg& message, bool shift) {
    ExFocusScope scope(form);
    if (scope.dispatchKey(message)) return Ex_Break;
    if (message.message != WM_KEYDOWN) return Ex_Continue;

    if (message.wParam == VK_TAB) {
        return scope.move(shift ? -1 : 1) ? Ex_Break : Ex_Continue;
    }
    if (message.wParam == VK_RETURN && scope.activate(message)) {
        return Ex_Break;
    }
    return Ex_Continue;
}

ExWidget* moveInOrder(ExWidget& form, bool shift,
                      ExWidget& first, ExWidget& middle, ExWidget& last) {
    return ExFocusScope(form).move(shift ? -1 : 1, {&first, &middle, &last});
}
```

To override the default traversal order, use `moveInOrder()` in the Tab branch. Both `first` and `last` must be focusable. With focus on `first` and `middle` hidden, Tab moves to `last`. Shift+Tab then returns to `first`.

[focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exfocusscope-class) · [API index](README.md)
