# ExDialog class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExDialog.md)

Show a dialog inside an `ExWindow` and report whether the user accepted or rejected it.

[libex2/exux/exdialog.h](../../../../libex2/exux/exdialog.h) · [libex2/exux/exdialog.cpp](../../../../libex2/exux/exdialog.cpp)

Inherits from [ExWidget](ExWidget.md).

[`Completion`](#completion) · [`initDialog`](#initdialog) · [`createBackdrop`](#createbackdrop) · [`setVisible`](#setvisible) · [`open`](#open) · [`openInline`](#open) · [`exec`](#exec) · [`accept`](#accept) · [`reject`](#reject) · [`isActive`](#isactive) · [`active`](#active) · [`setDefaultButton`](#setdefaultbutton) · [`setCancelButton`](#setcancelbutton) · [`onKeyDown`](#onkeydown) · [`onChar`](#onchar) · [`onWheel`](#onwheel) · [`ExXmlDialog`](#exxmldialog)

## Completion

The function type for receiving the result of an asynchronous dialog.

**Synopsis**

```cpp
#include <exux2.h>

using Completion = std::function<void(bool)>;
```

**Arguments**

- `bool` — `true` on acceptance, or `false` on rejection, hiding, or destruction.

**Library**

`libextk` → `libex2`

**Description**

If `open()` succeeds, the dialog tries to restore focus at the end of the session and then calls this function. Pass an empty function object if no callback is needed. Keep objects captured by reference alive or check their lifetimes before using them.

**Returns**

The callback returns no value.

**Classification**

Callback. Runs on the GUI thread.

**See also**

[`ExDialog::open`](ExDialog.md#open) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [Examples](#examples)

## initDialog

Attach the dialog to its parent and initialize it in the hidden state.

**Synopsis**

```cpp
#include <exux2.h>

uint32 initDialog(ExWidget* parent, const char* name);
```

**Arguments**

- `parent` — The window or child widget that will contain the dialog. When you open the dialog, the parent must belong to a visible window.
- `name` — A null-terminated string to copy as the widget name. Pass `nullptr` to use the object's address as its name.

**Library**

`libextk` → `libex2`

**Description**

Attaches the dialog to its parent with `ExWidget::init()`, sets `Ex_Selectable`, and clears `Ex_Visible`. The dialog is a widget drawn in the same window. Size it to cover the entire parent so that pointer input cannot reach the background. In the window filter, forward key and character input to the dialog returned by `active()`.

The XML tag `<Dialog>` creates an [`ExXmlDialog`](#exxmldialog) that contains the child widgets. Calling `ExXmlDialog::open()` starts a modal session with `ExDialog`.

**Returns**

Returns `0` on success. If `ExWidget::init()` cannot store the name, returns `1` and leaves the selection and visibility flags unchanged.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::createBackdrop`](#createbackdrop) · [`ExDialog::open`](ExDialog.md#open) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::active`](ExDialog.md#active) · [ExXmlDialog](../../../../libex2/exux/exxmldialog.h) · [extkbldr guide](../app/extkbldr.md#description) · [Examples](#examples)

## createBackdrop

Create a hidden modal dialog that draws a backdrop over its parent in the specified color.

**Synopsis**

```cpp
#include <exux2.h>

static ExDialog* createBackdrop(ExWidget* parent, uint32 argb = 0x99000000U);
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

A pointer to the new dialog, or `nullptr` if initialization fails. Do not use the pointer after destruction.

**Classification**

Static member function. Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::initDialog`](#initdialog) · [`ExDialog::open`](#open) · [`ExDialog::exec`](#exec) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setVisible

Change dialog visibility and cancel an open dialog when hiding it.

**Synopsis**

```cpp
#include <exux2.h>

void setVisible(bool show) override;
```

**Arguments**

- `show` — `true` shows the dialog and `false` hides it.

**Library**

`libextk` → `libex2`

**Description**

Passing `true` alone displays the widget without starting a modal session. Hiding a dialog opened with `open()` or `openInline()` may invoke its completion callback with `false` before this call returns. Hiding a dialog during `exec()` requests cancellation. Nested loops exit from the innermost outward. Hiding only the parent does not cancel a child dialog. Close child dialogs first. In the same window, close dialogs in reverse order of opening. Hiding an underlying dialog first can release the top dialog's pointer capture and prevent restoration of the original focus.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::open`](ExDialog.md#open) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## open

Open the dialog and return control to the caller without waiting for a response.

**Synopsis**

```cpp
#include <exux2.h>

static constexpr size_t AsyncCapacity = 8U;
bool open(ExWidget* initialFocus = nullptr, Completion completed = {});
template <typename F>
[[nodiscard]] bool openInline(ExWidget* initialFocus, F&& completed);
```

**Arguments**

- `initialFocus` — The descendant that should receive initial focus. The caller retains ownership. If the pointer is `nullptr` or the target is invalid, the dialog tries the first selectable descendant and takes focus itself if none is available.
- `completed` — `open()` accepts an optional `std::function<void(bool)>`. `openInline()` takes a callable accepting `bool`. Check the lifetimes of captured references and pointers.

**Library**

`libextk` → `libex2`

**Description**

Call from the GUI thread on a hidden dialog. The dialog saves the previous focus, clears pointer state for its window, moves to the front, and runs layout. The requested focus target must have `Ex_Selectable` or `Ex_FocusRender` set. If opening succeeds, the dialog attempts to restore focus at the end of the session, then invokes the registered completion callback once. The callback receives `true` for acceptance and `false` for rejection, hiding, or destruction. If a focus callback responds immediately, the completion callback can run before `open()` returns.

On Windows, the window procedure can run again while [`filter()`](ExMsgFifo.md#filter) removes pending mouse messages. After filtering, the dialog rechecks its own lifetime and that of the `ExWindow`, its visibility, its window association, and the native handle. If the same dialog has already opened, the original call skips session registration.

`open()` and `openInline()` share `AsyncCapacity` preallocated slots per thread. Both return `false` when all slots are busy. The slot is released before focus restoration and completion, so the callback can reopen the dialog. Constructing a `std::function` for `open()` may allocate. `openInline()` stores a callable in the slot. It must fit in `sizeof(Completion)`, meet the alignment requirement, and support nonthrowing moves. Keep referenced objects alive until the callback returns.

**Returns**

Returns `true` if the dialog opens. Returns `false` if no slot is free or the dialog is already visible or open. The call also returns `false` if the dialog, `ExWindow`, or parent is unavailable or if a check fails after layout or message filtering. A failed request never invokes its completion callback.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::initDialog`](ExDialog.md#initdialog) · [`ExDialog::createBackdrop`](#createbackdrop) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [Examples](#examples)

## exec

Run a nested event loop on the GUI thread and report whether the dialog was accepted.

**Synopsis**

```cpp
#include <exux2.h>

bool exec(ExWatch& watch, ExWidget* initialFocus = nullptr);
```

**Arguments**

- `watch` — The GUI thread must hold the lock on `*exWatchDisp`. Passing a different watch returns `false` before displaying the dialog.
- `initialFocus` — The descendant that should receive initial focus. The caller retains ownership. If the pointer is `nullptr` or the target is invalid, the dialog tries the first selectable descendant and takes focus itself if none is available.

**Library**

`libextk` → `libex2`

**Description**

Call on the GUI thread with `exWatchDisp` locked. `exec()` stores the `ExModalCtrl` object and session on the stack and calls [watch.beginModal()](ExWatch.md#beginmodal) before showing the dialog. If the depth limit has been reached or the checks described under [`open()`](#open) fail, the function returns `false` without entering the nested loop. It sets focus and processes messages and timers in `watch.runModal()`. An immediate focus callback can answer before the wait starts.

Only the most recent active dialog in each `ExWindow` accepts a response. If a nested loop in another `ExWindow` is running, the outer response is retained until the inner loop returns. The dialog restores the previous focus if still valid. Check widget lifetimes before reusing them after the call.

Only the watch responsible for the GUI can enter this modal loop. In an app that separates threads with [ExHost::runGui()](ExHost.md#rungui), passing the Main Watch that handles common I/O returns `false` before the dialog appears.

**Returns**

`true` if the dialog was accepted and remains alive. Returns `false` on rejection, cancellation, destruction, interruption of the event loop, a missing or mismatched `exWatchDisp`, or failure to open.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::open`](ExDialog.md#open) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExDialog::isActive`](ExDialog.md#isactive) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [Examples](#examples)

## accept

Send an acceptance response to the active dialog.

**Synopsis**

```cpp
#include <exux2.h>

void accept();
```

**Library**

`libextk` → `libex2`

**Description**

For `open()` and `openInline()`, the dialog hides, attempts to restore focus, and passes `true` to the completion callback. For `exec()`, the first response is recorded and inner loops return first. Inactive dialogs in the same `ExWindow` ignore the request.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::reject`](ExDialog.md#reject) · [`ExDialog::open`](ExDialog.md#open) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::isActive`](ExDialog.md#isactive) · [Examples](#examples)

## reject

Send a rejection response to the active dialog.

**Synopsis**

```cpp
#include <exux2.h>

void reject();
```

**Library**

`libextk` → `libex2`

**Description**

For `open()` and `openInline()`, the dialog hides, attempts to restore focus, and passes `false` to the completion callback. For `exec()`, the first response is recorded and inner loops return first. Inactive dialogs in the same `ExWindow` ignore the request.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::setVisible`](ExDialog.md#setvisible) · [`ExDialog::isActive`](ExDialog.md#isactive) · [Examples](#examples)

## isActive

Check whether this dialog can receive a response in the current window.

**Synopsis**

```cpp
#include <exux2.h>

bool isActive() const;
```

**Library**

`libextk` → `libex2`

**Description**

Checks whether this is the most recently opened dialog for this `ExWindow` on the current thread and whether it has already recorded a response. The check ignores parent visibility and the nesting depth of modal loops in other windows.

**Returns**

Returns `true` if the dialog is the topmost modal dialog in its `ExWindow` and no exit request is pending. Returns `false` if the dialog has detached from the `ExWindow`, has been canceled, or has another dialog above it.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::active`](ExDialog.md#active) · [`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExDialog::exec`](ExDialog.md#exec) · [Examples](#examples)

## active

Find the topmost modal dialog that should receive input in the specified window.

**Synopsis**

```cpp
#include <exux2.h>

static ExDialog* active(const ExWindow& window);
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

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::isActive`](ExDialog.md#isactive) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [Examples](#examples)

## setDefaultButton

Set the widget responsible for the default Enter action.

**Synopsis**

```cpp
#include <exux2.h>

void setDefaultButton(ExWidget* widget);
```

**Arguments**

- `widget` — A non-owning pointer to the descendant to activate. Pass `nullptr` to clear the assignment.

**Library**

`libextk` → `libex2`

**Description**

Enter first attempts to activate the focused widget. Only if delivery fails does the dialog send `Ex_CbActivate` to the default button. The dialog skips a destroyed or unselectable default widget. To accept the dialog, call `accept()` from the button's activation listener.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExDialog::setCancelButton`](ExDialog.md#setcancelbutton) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExFocusScope::activate`](ExFocusScope.md#activate) · [Examples](#examples)

## setCancelButton

Set the widget responsible for the Esc cancellation action.

**Synopsis**

```cpp
#include <exux2.h>

void setCancelButton(ExWidget* widget);
```

**Arguments**

- `widget` — A non-owning pointer to the descendant to activate. Pass `nullptr` to clear the assignment.

**Library**

`libextk` → `libex2`

**Description**

Esc checks the lifetime and selectability of the assigned widget. If delivery is possible, the dialog only sends `Ex_CbActivate`. The listener decides whether to close the dialog. If no widget is assigned or delivery fails, the dialog calls `reject()`.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExDialog::setDefaultButton`](ExDialog.md#setdefaultbutton) · [`ExDialog::reject`](ExDialog.md#reject) · [Examples](#examples)

## onKeyDown

Handle focus navigation and button activation keys in the active dialog.

**Synopsis**

```cpp
#include <exux2.h>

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

Widgets and display. Use on the GUI thread.

**See also**

[`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExFocusScope::move`](ExFocusScope.md#move) · [`ExDialog::setDefaultButton`](ExDialog.md#setdefaultbutton) · [`ExDialog::setCancelButton`](ExDialog.md#setcancelbutton) · [Examples](#examples)

## onChar

Handle character input sent to the dialog.

**Synopsis**

```cpp
#include <exux2.h>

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

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::active`](ExDialog.md#active) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [Examples](#examples)

## onWheel

Handle pointer wheel input sent to the dialog.

**Synopsis**

```cpp
#include <exux2.h>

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

Widgets and display. Use on the GUI thread.

**See also**

[`ExDialog::active`](ExDialog.md#active) · [`ExDialog::isActive`](ExDialog.md#isactive) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [Examples](#examples)

## ExXmlDialog

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlDialog* create(ExWidget* parent);
const std::string& getTitle() const noexcept;
void setTitle(const std::string& text);
bool open(ExWidget* initialFocus = nullptr);
bool isActive() const;
void accept();
void reject();
void setVisible(bool show) override;
```

**Arguments**

`parent` contains the dialog and `text` supplies the title. `initialFocus` requests an initial focus target. `show` controls visibility.

**Library**

`libextk` → `libex2`

**Description**

Inside a screen, XML `<Dialog>` creates an [ExXmlDialog](../../../../libex2/exux/exxmldialog.h). It derives from `ExContainer` and holds children in the same document. `setVisible(true)` alone displays the contents for editing. A [dialog module](ExProject.md) in project XML references a separate screen file.

`open()` creates a [modal backdrop](#createbackdrop) under the original parent, moves the dialog with its children, and calls [openInline()](#open) to start an asynchronous session without a nested loop. [findById()](ExBasic.md#findbyid) can still reach the inner widgets.

If the dialog and parent survive, completion hides the dialog, restores it as the last child of its original parent, and emits [ExEvent::Change](ExBasic.md#exevent). The value is 1 for `accept()` and 0 for `reject()` or cancellation with `setVisible(false)`. The [implementation](../../../../libex2/exux/exxmldialog.cpp) skips completion events for a destroyed dialog.

**Returns**

`create()` returns a new widget and `getTitle()` returns a const reference to its title. `open()` returns `true` when the session starts. A missing parent or window, an existing session, blocked input, or failure to create or open the backdrop returns `false`. `isActive()` identifies the active modal session. The other functions return no value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`ExXmlDialog`](ExXmlDialog.md) · [`ExDialog::open`](#open) · [`ExDialog::exec`](#exec) · [`ExDoc`](ExDoc.md) · [Examples](#examples)

## Examples

```cpp
#include <exux2.h>

bool showChoice(ExDialog& dialog, bool& result) {
    return dialog.openInline(nullptr, [&result](bool accepted) {
        result = accepted;
    });
}
```

`showChoice()` returns whether the dialog opened. The completion callback writes the user’s response to `result`. Keep `result` alive until the callback returns.

![After open() succeeds, Enter leads to done(true) and Esc to done(false). Handle an open failure separately.](img/ExDialog.svg)

Ask whether to save with synchronous `ask(watch)` or asynchronous `askLater()`. Call one of them once the window is visible. `reportChoice()` distinguishes an unsuccessful open from a canceled request.

```cpp
#include <exux2.h>
#include <cstdio>

// Store this as a window member and call setup() once after initializing the window.
struct SaveDialog final : ExDialog {
    ExButton save, cancel;

    bool setup(ExWindow& window) {
        if (initDialog(&window, "save_dialog") != 0U) return false;
        if (save.init(this, "save", "Save") || cancel.init(this, "cancel", "Cancel")) {
            destroy();
            return false;
        }
        save.setArea(ExRect(16, 16, 100, 40));
        cancel.setArea(ExRect(124, 16, 100, 40));
        save.link(this, &SaveDialog::answer, Ex_CbActivate);
        cancel.link(this, &SaveDialog::answer, Ex_CbActivate);
        setDefaultButton(&save);
        setCancelButton(&cancel);
        return true;
    }

    uint32 answer(ExWidget* button, ExCbInfo* info) {
        if (info->type != Ex_CbActivate) return Ex_Continue;
        if (button == &save && save.isEnabled()) accept();
        if (button == &cancel && cancel.isEnabled()) reject();
        return Ex_Break;
    }

    // Call during GUI event handling. The window filter forwards keys to the active dialog.
    bool ask(ExWatch& watch) { return exec(watch, &save); }
};

// The return value indicates whether the dialog opened. The response goes to done.
bool askLater(SaveDialog& dialog, ExDialog::Completion done) {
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
ExDialog* createNotice(ExWindow& window) {
    auto* notice = ExDialog::createBackdrop(&window);
    if (!notice) return nullptr;
    auto* ok = ExXmlButton::create(notice);
    ok->setGeometry(16, 16, 100, 40);
    ok->setText("OK");
    ok->on(ExEvent::Click, [notice](ExBasic&, int32) { notice->accept(); });
    notice->setDefaultButton(ok);
    return notice;
}
```

Calling `reportChoice(dialog)` gives focus to the save button. Enter prints `Save` and Esc prints `Canceled`. If you request the same dialog again while it is open, the second call prints `Cannot open` and leaves the original callback pending.

[dialog.cpp](../../../../libex2/exux/tests/dialog.cpp) · [focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [Back to top](#exdialog-class) · [API index](README.md)
