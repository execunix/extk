# ExXmlDialog class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExXmlDialog.md)

The XML tag `<Dialog>` creates an [ExContainer](ExContainer.md) for child widgets. Display it in place for editing or use [open()](#open) to start an asynchronous modal session for user input.

[libex2/exux/exxmldialog.h](../../../../libex2/exux/exxmldialog.h) · [libex2/exux/exxmldialog.cpp](../../../../libex2/exux/exxmldialog.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [`<Dialog>`](../../../../extkbldr/WIDGETS.md#dialog-exxmldialog)

[`create`](#create) · [`setTitle`](#settitle) · [`open`](#open) · [`isActive`](#isactive) · [`accept`](#accept) · [`setVisible`](#setvisible)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlDialog* create(ExWidget* parent);
static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the parent widget for the dialog.

**Library**

`libextk` → `libex2`

**Description**

Attaches the dialog to its parent. Set the bounds with [setGeometry()](ExContainer.md#setgeometry) and place buttons or text fields inside. Call [setVisible(false)](#setvisible) initially to show the dialog only when opened as a modal.

**Returns**

`create()` returns a pointer to the new dialog. `uiClass()` returns `&ExXmlDialog::klass`.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setTitle`](#settitle) · [`open`](#open) · [`ExXmlButton`](ExXmlButton.md) · [Examples](#examples)

## setTitle

**Synopsis**

```cpp
#include <exux2.h>

void setTitle(const std::string& text);
const std::string& getTitle() const noexcept;
```

**Arguments**

`text` is the title to display in the dialog.

**Library**

`libextk` → `libex2`

**Description**

Stores the title corresponding to the XML `title` attribute and requests a redraw. The title occupies up to 32 pixels at the top of the dialog, so place child widgets below it.

**Returns**

`setTitle()` has no return value. `getTitle()` returns a const reference to the title string.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`create`](#create) · [`ExContainer::setGeometry`](ExContainer.md#setgeometry) · [Examples](#examples)

## open

**Synopsis**

```cpp
#include <exux2.h>

bool open(ExWidget* initialFocus = nullptr);
```

**Arguments**

`initialFocus` is the preferred widget for initial focus. If it is `nullptr` or cannot take focus, the focus scope searches for the next target.

**Library**

`libextk` → `libex2`

**Description**

Creates a [modal backdrop](ExDialog.md#createbackdrop) under the original parent, moves the dialog and its children to it, and starts a session with [openInline()](ExDialog.md#open). The dialog reports the response in [ExEvent::Change](ExBasic.md#exevent).

If the parent and dialog survive until the session ends, the dialog hides, returns to the end of the original parent’s child list, and sends the completion event.

**Returns**

Returns `true` when the session starts. Returns `false` if the dialog lacks a parent or window, is already open or disabled, or cannot create the backdrop or start the session.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`isActive`](#isactive) · [`accept`](#accept) · [`setVisible`](#setvisible) · [Examples](#examples)

## isActive

**Synopsis**

```cpp
#include <exux2.h>

bool isActive() const;
```

**Arguments**

No arguments.

**Library**

`libextk` → `libex2`

**Description**

Checks the backdrop’s lifetime and [ExDialog::isActive()](ExDialog.md#isactive). Opening another dialog above this one in the same window keeps the underlying session open but suspends its input.

**Returns**

Returns `true` if this dialog’s modal backdrop is active and `false` otherwise.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`open`](#open) · [`accept`](#accept) · [Examples](#examples)

## accept

**Synopsis**

```cpp
#include <exux2.h>

void accept();
void reject();
```

**Arguments**

No arguments.

**Library**

`libextk` → `libex2`

**Description**

In an active session, `accept()` confirms the choice and `reject()` cancels it. The `onChange` handler receives `1` for confirmation and `0` for cancellation. Both calls have no effect when [isActive()](#isactive) is `false`.

**Returns**

Neither function returns a value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`open`](#open) · [`isActive`](#isactive) · [`ExBasic::on`](ExBasic.md#on) · [Examples](#examples)

## setVisible

**Synopsis**

```cpp
#include <exux2.h>

void setVisible(bool show) override;
```

**Arguments**

Set `show` to `true` to show the dialog or `false` to hide it.

**Library**

`libextk` → `libex2`

**Description**

`setVisible(true)` shows the dialog without starting a modal session. While the modal backdrop is alive, `setVisible(false)` [hides the backdrop](ExDialog.md#setvisible) to cancel the session.

**Returns**

No return value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`open`](#open) · [`accept`](#accept) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## Examples

Create a dialog under a parent widget in a visible window and connect two buttons.

```cpp
#include <exux2.h>

ExXmlDialog* addQuestion(ExWidget& parent) {
    auto* dialog = ExXmlDialog::create(&parent);
    dialog->setGeometry(16, 16, 224, 96);
    dialog->setVisible(false);
    dialog->setTitle("Save changes?");
    auto* save = ExXmlButton::create(dialog);
    save->setGeometry(8, 40, 100, 40);
    save->setText("Save");
    save->on(ExEvent::Click, [dialog](ExBasic&, int32) { dialog->accept(); });
    auto* cancel = ExXmlButton::create(dialog);
    cancel->setGeometry(116, 40, 100, 40);
    cancel->setText("Cancel");
    cancel->on(ExEvent::Click, [dialog](ExBasic&, int32) { dialog->reject(); });
    dialog->on(ExEvent::Change, [dialog](ExBasic&, int32 result) {
        dialog->setTitle(result ? "Confirmed" : "Canceled");
    });
    return dialog;
}
```

Call `open()` on the returned dialog and click `Save` or `Cancel`. The next call to `open()` displays `Confirmed` or `Canceled` in the title according to the previous response.
