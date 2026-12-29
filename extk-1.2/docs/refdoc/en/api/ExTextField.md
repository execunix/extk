# ExTextField class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTextField.md)

Compose Hangul or replace selected graphemes in a single-line text field. `ExTextField` derives from [ExBasic](ExBasic.md) and implements [ExTextInputTarget](ExTextInput.md#extextinputtarget).

[libex2/exux/extextfield.h](../../../../libex2/exux/extextfield.h) · [libex2/exux/extextfield.cpp](../../../../libex2/exux/extextfield.cpp)

[`create`](#create) · [`setValue`](#setvalue) · [`moveCaret`](#movecaret) · [`textInput`](#textinput) · [`commit`](#commit)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExTextField() noexcept;
static ExTextField* create(ExWidget* parent);
bool isFocused() const noexcept;
void setFocused(bool on);
```

**Arguments**

`parent` is the parent widget. `on` selects the field’s focus state.

**Library**

`libextk` → `libex2`

**Description**

`create()` attaches the field and installs paint and focus handlers. Position it with `setGeometry()` and request keyboard focus with [giveFocus()](ExWindow.md#givefocus). `setFocused()` updates the field’s internal state only. Gaining focus places the caret at the end. The focus-loss handler clears the composition and validates edits.

The constructor sets the background color (`bg`) to `ExTheme::get().surface`, the border width (`borderWidth`) to `1`, and the corner radius (`radius`) to `ExTheme::get().radius`. In XML, `<TextField>` uses these defaults for any of the three attributes you omit.

**Returns**

`create()` returns a field managed by the widget tree. `isFocused()` returns the focus state. `setFocused()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`commit`](#commit) · [Examples](#examples)

## setValue

**Synopsis**

```cpp
#include <exux2.h>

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
#include <exux2.h>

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

Arrow keys and deletion use grapheme boundaries. Extend a selection with Shift and arrows, Home or End, or drag with the pointer. In `ExHost`, use Ctrl+A to select all. With `extend` off, moving left or right collapses an existing selection to the corresponding edge.

`insert()` replaces the selection with valid text up to the first line break or NUL. `backspace()` and `erase()` delete a selection or the previous or next grapheme, respectively. During composition, the input method handles deletion first.

An insertion or deletion can join the surrounding characters. The field recomputes the [grapheme boundary](ExTextLayout.md#exgraphemeboundaries) to keep the caret outside the combined grapheme.

**Returns**

`onKeyDown()` returns `Ex_Break` for a handled key and `Ex_Continue` to allow further handling. The other functions return no value.

**Classification**

Call on the GUI thread.

**See also**

[`ExTextLayout`](ExTextLayout.md) · [`ExHost::dispatchKey`](ExHost.md#dispatchkey) · [Examples](#examples)

## textInput

**Synopsis**

```cpp
#include <exux2.h>

bool acceptsHostInput() const override;
bool textInput(const ExTextInput& input) override;
ExRect textCursorRect() const override;
```

**Arguments**

`input` requests composition display, commit, or cancellation.

**Library**

`libextk` → `libex2`

**Description**

`Preedit` draws an underlined composition in place of the selection. `Cancel` or Escape during composition removes it. `Commit` replaces the selection once. [commit()](#commit) validates the field and sends `Change` later.

`Cancel` or an empty string clears only the composition display. For other input, the field validates the entire UTF-8 string first. `Preedit` rejects CR, LF, or NUL. `Commit` inserts only the prefix before the first such character and returns `false` if the prefix is empty.

**Returns**

`acceptsHostInput()` defaults to `true`. `textInput()` returns `true` when handled and `false` on rejected input such as invalid UTF-8. `textCursorRect()` returns a client rectangle accounting for the composition caret and horizontal scrolling.

**Classification**

Call on the GUI thread.

**See also**

[`ExTextInput`](ExTextInput.md) · [`ExHangulInput`](ExHangulInput.md) · [Examples](#examples)

## commit

**Synopsis**

```cpp
#include <exux2.h>

bool commit();
void revert();
std::function<bool(const std::string&)> onCommit;
```

**Arguments**

Assign a validation callback to `onCommit`. Return `true` to accept the edited text.

**Library**

`libextk` → `libex2`

**Description**

Enter or loss of focus validates changed text. Acceptance updates the saved value and sends `ExEvent::Change` once. Rejection or `revert()` restores the previous value. With no pending composition and no changes, Escape passes through to the dialog.

Calling `setFocused(false)` alone clears the preedit and collapses the selection. To validate the value, move keyboard focus to another widget or call `commit()`. Moving focus inside `onCommit` does not trigger a second validation. If the callback destroys the field, the method returns without emitting `Change`.

**Returns**

`commit()` returns `false` on rejection and `true` on acceptance or no change. `revert()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`setValue`](#setvalue) · [`ExDialog`](ExDialog.md) · [Examples](#examples)

## Examples

![The original selection survives preedit. Committing 한 replaces it. Cancellation restores the selection.](img/ExTextInput.svg)

Call `addName()` after initializing the parent widget. Delete “홍길동” and press Enter while the field is empty. The empty value fails validation, so the field displays “홍길동” again.

```cpp
#include <exux2.h>

ExTextField* addName(ExWidget& parent) {
    auto* field = ExTextField::create(&parent);
    field->setGeometry(12, 12, 200, 36);
    field->setValue("홍길동");
    field->setPlaceholder("이름");
    field->onCommit = [](const std::string& name) { return !name.empty(); };
    return field;
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [Back to top](#extextfield-class) · [API index](README.md)
