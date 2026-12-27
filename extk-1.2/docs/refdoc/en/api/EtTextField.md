# EtTextField API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtTextField.md)

Compose Hangul or replace selected graphemes in a single-line text field. `EtTextField` derives from [EtWidget](../../../../libextk/etwidget.h) and implements [EtTextInputTarget](EtTextInput.md#ettextinputtarget).

[libextk/ettextfield.h](../../../../libextk/ettextfield.h) · [libextk/ettextfield.cpp](../../../../libextk/ettextfield.cpp)

[`create`](#create) · [`setValue`](#setvalue) · [`moveCaret`](#movecaret) · [`textInput`](#textinput) · [`commit`](#commit)

## create

**Synopsis**

```cpp
#include <extk.h>

EtTextField() noexcept;
static EtTextField* create(ExWidget* parent);
bool isFocused() const noexcept;
void setFocused(bool on);
```

**Arguments**

`parent` is the parent widget. `on` selects the field’s focus state.

**Library**

`libextk` → `libex2`

**Description**

`create()` attaches the field and installs paint and focus handlers. Position it with `setGeometry()` and request keyboard focus with [giveFocus()](ExWindow.md#givefocus). `setFocused()` updates the field’s internal state only. Gaining focus places the caret at the end. The focus-loss handler clears the composition and validates edits.

**Returns**

`create()` returns a field managed by the widget tree. `isFocused()` returns the focus state. `setFocused()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`commit`](#commit) · [Examples](#examples)

## setValue

**Synopsis**

```cpp
#include <extk.h>

void setValue(const std::string& v);
void setText(const std::string& v);
const std::string& getText() const noexcept;
void setPlaceholder(const std::string& v);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`v` is a single line of UTF-8 text.

**Library**

`libextk` → `libex2`

**Description**

`setValue()` and `setText()` set both the current text and the value to restore on cancellation. Invalid UTF-8 leaves the value unchanged. The placeholder appears when both text and composition are empty.

**Returns**

Getters return references to strings owned by the field. `getText()` includes edits and excludes the pending composition. Setters return no value.

**Classification**

Call on the GUI thread.

**See also**

[`textInput`](#textinput) · [`commit`](#commit) · [Examples](#examples)

## moveCaret

**Synopsis**

```cpp
#include <extk.h>

void moveCaret(int dir, bool extend = false);
void home(bool extend = false);
void end(bool extend = false);
void selectAll();
void insert(const std::string& s);
void backspace();
void erase();
uint32 onKeyDown(uint32 key, bool extend = false);
```

**Arguments**

Use −1 for left and +1 for right in `dir`. Set `extend` to extend the selection. `s` is UTF-8 text to insert. `key` is a virtual key such as `VK_LEFT`.

**Library**

`libextk` → `libex2`

**Description**

Arrow keys and deletion use grapheme boundaries. Extend a selection with Shift and arrows, Home or End, or drag with the pointer. In `EtHost`, use Ctrl+A to select all. With `extend` off, moving left or right collapses an existing selection to the corresponding edge.

`insert()` replaces the selection with valid text up to the first line break or NUL. `backspace()` and `erase()` delete a selection or the previous or next grapheme, respectively. During composition, the input method handles deletion first.

**Returns**

`onKeyDown()` returns `Ex_Break` for a handled key and `Ex_Continue` to allow further handling. The other functions return no value.

**Classification**

Call on the GUI thread.

**See also**

[`EtTextLayout`](EtTextLayout.md) · [`EtHost::dispatchKey`](EtHost.md#dispatchkey) · [Examples](#examples)

## textInput

**Synopsis**

```cpp
#include <extk.h>

bool acceptsHostInput() const override;
bool textInput(const EtTextInput& input) override;
ExRect textCursorRect() const override;
```

**Arguments**

`input` requests composition display, commit, or cancellation.

**Library**

`libextk` → `libex2`

**Description**

`Preedit` draws an underlined composition in place of the selection. `Cancel` or Escape during composition removes it. `Commit` replaces the selection once. [commit()](#commit) validates the field and sends `Change` later.

**Returns**

`acceptsHostInput()` defaults to `true`. `textInput()` returns `true` when handled and `false` on rejected input such as invalid UTF-8. `textCursorRect()` returns a client rectangle accounting for the composition caret and horizontal scrolling.

**Classification**

Call on the GUI thread.

**See also**

[`EtTextInput`](EtTextInput.md) · [`EtHangulInput`](EtHangulInput.md) · [Examples](#examples)

## commit

**Synopsis**

```cpp
#include <extk.h>

bool commit();
void revert();
std::function<bool(const std::string&)> onCommit;
```

**Arguments**

Assign a validation callback to `onCommit`. Return `true` to accept the edited text.

**Library**

`libextk` → `libex2`

**Description**

Enter or loss of focus validates changed text. Acceptance updates the saved value and sends `EtEvent::Change` once. Rejection or `revert()` restores the previous value. With no pending composition and no changes, Escape passes through to the dialog.

Calling `setFocused(false)` alone clears the preedit and collapses the selection. To validate the value, move keyboard focus to another widget or call `commit()`. Moving focus inside `onCommit` does not trigger a second validation. If the callback destroys the field, the method returns without emitting `Change`.

**Returns**

`commit()` returns `false` on rejection and `true` on acceptance or no change. `revert()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`EtDialog`](EtDialog.md) · [Examples](#examples)

## Examples

![The original selection survives preedit. Committing 한 replaces it. Cancellation restores the selection.](img/EtTextInput.svg)

Call after initializing the parent. Delete “홍길동” and press Enter with an empty field to restore the previous value.

```cpp
#include <extk.h>

EtTextField* addName(ExWidget& parent) {
    auto* field = EtTextField::create(&parent);
    field->setGeometry(12, 12, 200, 36);
    field->setValue("홍길동");
    field->setPlaceholder("이름");
    field->onCommit = [](const std::string& name) { return !name.empty(); };
    return field;
}
```

[libextk/tests/layout.cpp](../../../../libextk/tests/layout.cpp) · [Back to top](#ettextfield-api) · [API index](README.md)
