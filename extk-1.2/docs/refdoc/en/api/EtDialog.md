# EtDialog API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtDialog.md)

Display a dialog in a window and report whether the user accepted it.

[libextk/etdialog.h](../../../../libextk/etdialog.h) · [libextk/etdialog.cpp](../../../../libextk/etdialog.cpp)

Inherits from [ExWidget](ExWidget.md).

[`Completion`](#completion) · [`initDialog`](#initdialog) · [`createBackdrop`](#createbackdrop) · [`setVisible`](#setvisible) · [`open`](#open) · [`exec`](#exec) · [`accept`](#accept) · [`reject`](#reject) · [`isActive`](#isactive) · [`active`](#active) · [`setDefaultButton`](#setdefaultbutton) · [`setCancelButton`](#setcancelbutton) · [`onKeyDown`](#onkeydown) · [`onChar`](#onchar) · [`onWheel`](#onwheel)

## Completion

The function type for receiving the result of an asynchronous dialog.

**Synopsis**

```cpp
#include <et.h>

using Completion = std::function<void(bool)>;
```

**Arguments**

- `bool` — `true` on acceptance, or `false` on rejection, hiding, or destruction.

**Library**

`libextk` → `libex2`

**Description**

If `open()` succeeds, the dialog calls this function when the session ends, after attempting to restore focus. Pass an empty function object if no callback is needed. Keep objects captured by reference alive or check their lifetimes before using them.

**Returns**

The callback returns no value.

**Classification**

Callback. Runs on the GUI thread.

**See also**

[`EtDialog::open`](EtDialog.md#open) · [`EtDialog::accept`](EtDialog.md#accept) · [`EtDialog::reject`](EtDialog.md#reject) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [Examples](#examples)

## initDialog

Attach the dialog to its parent and initialize it in the hidden state.

**Synopsis**

```cpp
#include <et.h>

void initDialog(ExWidget* parent, const char* name);
```

**Arguments**

- `parent` — The window or child widget that will contain the dialog. When you open the dialog, the parent must belong to a visible window.
- `name` — A null-terminated string to copy as the widget name. Pass `nullptr` to use the object's address as its name.

**Library**

`libextk` → `libex2`

**Description**

Attaches the dialog to its parent with `ExWidget::init()`, sets `Ex_Selectable`, and clears `Ex_Visible`. The dialog is a widget drawn in the same window. Size it to cover the entire parent so that pointer input cannot reach the background. In the window filter, forward key and character input to the dialog returned by `active()`.

The XML tag `<Dialog>` creates an `EtXmlDialog` that contains the child widgets. Calling `EtXmlDialog::open()` starts a modal session through `EtDialog`.

**Returns**

None.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::createBackdrop`](#createbackdrop) · [`EtDialog::open`](EtDialog.md#open) · [`EtDialog::exec`](EtDialog.md#exec) · [`EtDialog::active`](EtDialog.md#active) · [EtXmlDialog](../../../../libextk/etxmldialog.h) · [extkbldr guide](../app/extkbldr.md#description) · [Examples](#examples)

## createBackdrop

Create a hidden modal dialog that draws a backdrop over its parent in the specified color.

**Synopsis**

```cpp
#include <et.h>

static EtDialog* createBackdrop(ExWidget* parent, uint32 argb = 0x99000000U);
```

**Arguments**

- `parent` — The window or child widget that will own the dialog. It must belong to a visible window when the dialog opens.
- `argb` — The backdrop color in `0xAARRGGBB` format. The default, `0x99000000U`, is black at 60% opacity.

**Library**

`libextk` → `libex2`

**Description**

Use the returned dialog as the parent for its content and buttons. Then call `open()` or `exec()`.
If its area is empty when the dialog opens, the dialog covers the entire parent. Update the dialog area whenever the parent changes size.
While visible, the backdrop receives pointer input within the visible bounds of its parent and ancestors, even if the backdrop is transparent.

You can reopen a closed dialog. Destroying the parent also destroys the dialog.
To remove the dialog earlier, call `destroy()`. The dialog has `Ex_FreeMemory` set, so `ExApp::collect()` frees its memory. Do not call `delete` on it.

**Returns**

A pointer to the new dialog. Do not use this pointer after destruction.

**Classification**

Static member function. Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::initDialog`](#initdialog) · [`EtDialog::open`](#open) · [`EtDialog::exec`](#exec) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setVisible

Change dialog visibility and cancel an open dialog when hiding it.

**Synopsis**

```cpp
#include <et.h>

void setVisible(bool show) override;
```

**Arguments**

- `show` — `true` shows the dialog and `false` hides it.

**Library**

`libextk` → `libex2`

**Description**

Passing `true` alone displays the widget without starting a modal session. Hiding a dialog opened with `open()` may invoke its completion callback with `false` before this call returns. Hiding a dialog during `exec()` requests cancellation. Nested loops exit from the innermost outward. Hiding only the parent does not cancel a child dialog. Close child dialogs first. In the same window, close dialogs in reverse order of opening. Hiding an underlying dialog first can release the top dialog's pointer capture and prevent restoration of the original focus.

**Returns**

None.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::open`](EtDialog.md#open) · [`EtDialog::exec`](EtDialog.md#exec) · [`EtDialog::reject`](EtDialog.md#reject) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## open

Open the dialog and return control to the caller without waiting for a response.

**Synopsis**

```cpp
#include <et.h>

bool open(ExWidget* initialFocus = nullptr, Completion completed = {});
```

**Arguments**

- `initialFocus` — The descendant that should receive initial focus. The caller retains ownership. If the pointer is `nullptr` or the target is invalid, the dialog tries the first selectable descendant and takes focus itself if none is available.
- `completed` — An optional `std::function<void(bool)>` that receives the response. The dialog keeps the function object until it closes. Check the lifetimes of captured references and pointers.

**Library**

`libextk` → `libex2`

**Description**

Call from the GUI thread on a hidden dialog. The dialog saves the previous focus, clears pointer state for its window, moves to the front, and runs layout. The requested focus target must have `Ex_Selectable` or `Ex_FocusRender` set. If opening succeeds, the dialog attempts to restore focus at the end of the session, then invokes the registered completion callback once. The callback receives `true` for acceptance and `false` for rejection, hiding, or destruction. If a focus callback responds immediately, the completion callback can run before `open()` returns.

**Returns**

`true` if the dialog opens successfully. Returns `false` without invoking the requested completion callback if the dialog is already visible or open, if the window or parent is unavailable, or if the dialog is hidden or destroyed during layout.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::initDialog`](EtDialog.md#initdialog) · [`EtDialog::createBackdrop`](#createbackdrop) · [`EtDialog::exec`](EtDialog.md#exec) · [`EtDialog::accept`](EtDialog.md#accept) · [`EtDialog::reject`](EtDialog.md#reject) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [Examples](#examples)

## exec

Run a nested event loop on the GUI thread and report whether the dialog was accepted.

**Synopsis**

```cpp
#include <et.h>

bool exec(ExWidget* initialFocus = nullptr);
```

**Arguments**

- `initialFocus` — The descendant that should receive initial focus. The caller retains ownership. If the pointer is `nullptr` or the target is invalid, the dialog tries the first selectable descendant and takes focus itself if none is available.

**Library**

`libextk` → `libex2`

**Description**

The visibility and focus requirements are the same as for `open()`. Call from the GUI event loop. The nested loop processes messages and timers while waiting. Callbacks can destroy widgets, so check the lifetime of any object you use after the call returns. The dialog restores the previous focus on closing if the target is still valid. When several windows have nested `exec()` calls on the same thread, respond to the innermost call first. The outer windows discard responses they receive while waiting.

**Returns**

`true` if the dialog was accepted and remains alive. Returns `false` on rejection, cancellation, destruction, interruption of the event loop, an unset `exWatchDisp`, or failure to open.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::open`](EtDialog.md#open) · [`EtDialog::accept`](EtDialog.md#accept) · [`EtDialog::reject`](EtDialog.md#reject) · [`EtDialog::isActive`](EtDialog.md#isactive) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [Examples](#examples)

## accept

Send an acceptance response to the active dialog.

**Synopsis**

```cpp
#include <et.h>

void accept();
```

**Library**

`libextk` → `libex2`

**Description**

For `open()`, hides the dialog, attempts to restore focus, then passes `true` to the completion callback. For `exec()`, ends the innermost modal loop with an accepted result. The dialog ignores the request if it is inactive in its window or if it is synchronous and another `exec()` call is nested inside it.

**Returns**

None.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::reject`](EtDialog.md#reject) · [`EtDialog::open`](EtDialog.md#open) · [`EtDialog::exec`](EtDialog.md#exec) · [`EtDialog::isActive`](EtDialog.md#isactive) · [Examples](#examples)

## reject

Send a rejection response to the active dialog.

**Synopsis**

```cpp
#include <et.h>

void reject();
```

**Library**

`libextk` → `libex2`

**Description**

For `open()`, hides the dialog, attempts to restore focus, then passes `false` to the completion callback. For `exec()`, ends the innermost modal loop so it returns `false`. The dialog ignores the request if it is inactive in its window or if it is synchronous and another `exec()` call is nested inside it.

**Returns**

None.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::accept`](EtDialog.md#accept) · [`EtDialog::setVisible`](EtDialog.md#setvisible) · [`EtDialog::isActive`](EtDialog.md#isactive) · [Examples](#examples)

## isActive

Check whether this dialog can receive a response in the current window.

**Synopsis**

```cpp
#include <et.h>

bool isActive() const;
```

**Library**

`libextk` → `libex2`

**Description**

Finds the most recently opened dialog for this window on the current thread and checks the synchronous loop's exit flag. It does not check whether a parent is hidden or whether another window has a more deeply nested modal loop.

**Returns**

`true` if this is the window's topmost modal dialog and no exit request is pending. Returns `false` if it is detached from the window, has been canceled, or has another dialog above it.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::active`](EtDialog.md#active) · [`ExWidget::isVisible`](ExWidget.md#isvisible) · [`EtDialog::exec`](EtDialog.md#exec) · [Examples](#examples)

## active

Find the topmost modal dialog that should receive input in the specified window.

**Synopsis**

```cpp
#include <et.h>

static EtDialog* active(const ExWindow& window);
```

**Arguments**

- `window` — The window whose input scope to check. Call from the window's GUI thread.

**Library**

`libextk` → `libex2`

**Description**

Examines the current thread's dialogs in reverse order of opening. Skips canceled entries and those whose window or dialog has expired. After a response to `exec()`, this function may return a dialog whose `isActive()` is `false` until the loop returns.

**Returns**

A non-owning pointer to the dialog found for `window`, or `nullptr` if none is found. The target may change during event handling. Look it up again for each input event.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::isActive`](EtDialog.md#isactive) · [`EtDialog::onKeyDown`](EtDialog.md#onkeydown) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [Examples](#examples)

## setDefaultButton

Set the widget responsible for the default Enter action.

**Synopsis**

```cpp
#include <et.h>

void setDefaultButton(ExWidget* widget);
```

**Arguments**

- `widget` — A non-owning pointer to the descendant to activate. Pass `nullptr` to clear the assignment.

**Library**

`libextk` → `libex2`

**Description**

Enter first attempts to activate the focused widget. Only if delivery fails does the dialog send `Ex_CbActivate` to the default button. The dialog skips a destroyed or unselectable default widget. To accept the dialog, call `accept()` from the button's activation listener.

**Returns**

None.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::onKeyDown`](EtDialog.md#onkeydown) · [`EtDialog::setCancelButton`](EtDialog.md#setcancelbutton) · [`EtDialog::accept`](EtDialog.md#accept) · [`ExFocusScope::activate`](ExFocusScope.md#activate) · [Examples](#examples)

## setCancelButton

Set the widget responsible for the Esc cancellation action.

**Synopsis**

```cpp
#include <et.h>

void setCancelButton(ExWidget* widget);
```

**Arguments**

- `widget` — A non-owning pointer to the descendant to activate. Pass `nullptr` to clear the assignment.

**Library**

`libextk` → `libex2`

**Description**

Esc checks the lifetime and selectability of the assigned widget. If delivery is possible, the dialog only sends `Ex_CbActivate`. The listener decides whether to close the dialog. If no widget is assigned or delivery fails, the dialog calls `reject()`.

**Returns**

None.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::onKeyDown`](EtDialog.md#onkeydown) · [`EtDialog::setDefaultButton`](EtDialog.md#setdefaultbutton) · [`EtDialog::reject`](EtDialog.md#reject) · [Examples](#examples)

## onKeyDown

Handle focus navigation and button activation keys in the active dialog.

**Synopsis**

```cpp
#include <et.h>

virtual uint32 onKeyDown(ExMsg& message, bool shift);
```

**Arguments**

- `message` — The `WM_KEYDOWN` message from the window filter. The dialog reads the virtual key code from `wParam` and passes the same message to activation callbacks.
- `shift` — `true` if Shift was down when the key was pressed. Determines the direction of Tab navigation.

**Library**

`libextk` → `libex2`

**Description**

The default implementation cycles focus with Tab and Shift+Tab and activates the focused widget with Space. Enter tries the focused widget first and falls back to the default button when it finds no activation target. Esc activates the cancel button or calls `reject()`. A derived class can handle its own keys first and pass other keys to the base implementation.

**Returns**

The default implementation returns `Ex_Break` even when the dialog is inactive or the key has no assigned action.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExFocusScope::move`](ExFocusScope.md#move) · [`EtDialog::setDefaultButton`](EtDialog.md#setdefaultbutton) · [`EtDialog::setCancelButton`](EtDialog.md#setcancelbutton) · [Examples](#examples)

## onChar

Handle character input sent to the dialog.

**Synopsis**

```cpp
#include <et.h>

virtual uint32 onChar(uint32);
```

**Arguments**

- `ch` — A `uint32` value representing one input character. The header omits the parameter name.

**Library**

`libextk` → `libex2`

**Description**

Forward `wParam` from `WM_CHAR` in the window filter. The default implementation consumes the character without modifying the contents. A derived class that edits text can override this function to check focus and input eligibility before inserting the character.

**Returns**

The default implementation returns `Ex_Break`.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::active`](EtDialog.md#active) · [`EtDialog::onKeyDown`](EtDialog.md#onkeydown) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [Examples](#examples)

## onWheel

Handle pointer wheel input sent to the dialog.

**Synopsis**

```cpp
#include <et.h>

virtual bool onWheel(const ExMsg&);
```

**Arguments**

- `message` — A read-only wheel message. Use the reference only during the call. The header omits the parameter name.

**Library**

`libextk` → `libex2`

**Description**

The window filter forwards the message to the active dialog. The default implementation takes no action. A derived class that supports scrolling should check the pointer position and the units of movement defined by the window filter.

**Returns**

The default implementation returns `false`. A derived class can return `true` when it handles the input.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtDialog::active`](EtDialog.md#active) · [`EtDialog::isActive`](EtDialog.md#isactive) · [`EtDialog::onKeyDown`](EtDialog.md#onkeydown) · [Examples](#examples)

## Examples

![After open() succeeds, Enter leads to done(true) and Esc to done(false). Handle an open failure separately.](img/EtDialog.svg)

Ask whether to save with synchronous `ask()` or asynchronous `askLater()`. Call one of them once the window is visible. `reportChoice()` distinguishes an unsuccessful open from a canceled request.

```cpp
#include <et.h>
#include <cstdio>

// Store this as a window member and call setup() once after initializing the window.
struct SaveDialog final : EtDialog {
    EtButton save, cancel;

    void setup(ExWindow& window) {
        initDialog(&window, "save_dialog");
        save.init(this, "save", "Save");
        cancel.init(this, "cancel", "Cancel");
        save.setArea(ExRect(16, 16, 100, 40));
        cancel.setArea(ExRect(124, 16, 100, 40));
        save.link(this, &SaveDialog::answer, Ex_CbActivate);
        cancel.link(this, &SaveDialog::answer, Ex_CbActivate);
        setDefaultButton(&save);
        setCancelButton(&cancel);
    }

    uint32 answer(ExWidget* button, ExCbInfo* info) {
        if (info->type != Ex_CbActivate) return Ex_Continue;
        if (button == &save && save.isEnabled()) accept();
        if (button == &cancel && cancel.isEnabled()) reject();
        return Ex_Break;
    }

    // Call during GUI event handling. The window filter forwards keys to the active dialog.
    bool ask() { return exec(&save); }
};

// The return value indicates whether the dialog opened. The response goes to done.
bool askLater(SaveDialog& dialog, EtDialog::Completion done) {
    return dialog.open(&dialog.save, done);
}

void reportChoice(SaveDialog& dialog) {
    if (!askLater(dialog, [](bool accepted) {
        std::puts(accepted ? "Save" : "Canceled");
    })) {
        std::puts("Cannot open");
    }
}

// Create once during window initialization. Call notice->open() after showing the window.
EtDialog* createNotice(ExWindow& window) {
    auto* notice = EtDialog::createBackdrop(&window);
    auto* ok = EtXmlButton::create(notice);
    ok->setGeometry(16, 16, 100, 40);
    ok->setText("OK");
    ok->on(EtEvent::Click, [notice](EtWidget&, int32) { notice->accept(); });
    notice->setDefaultButton(ok);
    return notice;
}
```

Calling `reportChoice(dialog)` gives focus to the save button. Enter prints `Save` and Esc prints `Canceled`. If you request the same dialog again while it is open, the second call prints `Cannot open` and leaves the original callback pending.

[dialog.cpp](../../../../libextk/tests/dialog.cpp) · [focus.cpp](../../../../libextk/tests/focus.cpp) · [Back to top](#etdialog-api) · [API index](README.md)
