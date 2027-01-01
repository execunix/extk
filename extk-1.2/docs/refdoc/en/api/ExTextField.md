# ExTextField class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTextField.md)

Edit one or more lines of UTF-8 text. You can compose Hangul or replace a selection that spans multiple lines. `ExTextField` derives from [ExBasic](ExBasic.md) and implements [ExTextInputTarget](ExTextInput.md#extextinputtarget).

[libex2/exux/extextfield.h](../../../../libex2/exux/extextfield.h) · [libex2/exux/extextfield.cpp](../../../../libex2/exux/extextfield.cpp)

[`create`](#create) · [`setText`](#settext) · [`setMultiline`](#setmultiline) · [`moveCaret`](#movecaret) · [`textInput`](#textinput) · [`commit`](#commit)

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

`libexux` → `libex2`

**Description**

`create()` attaches the field and installs paint and focus handlers. Position it with `setGeometry()` and request keyboard focus with [giveFocus()](ExWindow.md#givefocus). `setFocused()` updates the field’s internal state only. Gaining focus places the caret at the end. The focus-loss handler clears the composition and validates edits.

The constructor sets the background color (`bg`) to `ExTheme::get().surface`, the border width (`borderWidth`) to `1`, and the corner radius (`radius`) to `ExTheme::get().radius`. In XML, `<TextField>` uses these defaults for any of the three attributes you omit.

**Returns**

`create()` returns a field managed by the widget tree. `isFocused()` returns the focus state. `setFocused()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`setText`](#settext) · [`commit`](#commit) · [Examples](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(const std::string& v);
const std::string& getText() const noexcept;
void setPlaceholder(const std::string& v);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`v` is a UTF-8 string. Call [`setMultiline(true)`](#setmultiline) to display multiple lines.

**Library**

`libexux` → `libex2`

**Description**

`setText()` sets both the current text and the value to restore when the user cancels an edit. Even if the text matches the current contents, the field updates the saved value, clears the selection and composition, and moves the caret to the end. Invalid UTF-8 leaves the field unchanged. The placeholder appears only when both the text and the composition are empty.

The field retains the single-line or multiline layout even without focus. It recomputes the layout when the text, placeholder, composition string, multiline setting, font settings, or display area size changes. Drawing and pointer hit testing share the same layout.

**Returns**

Getters return references to strings owned by the field. `getText()` includes edits and excludes the pending composition. Setters return no value.

**Classification**

Call on the GUI thread.

**See also**

[`textInput`](#textinput) · [`commit`](#commit) · [Examples](#examples)

## setMultiline

**Synopsis**

```cpp
#include <exux2.h>

bool isMultiline() const noexcept;
void setMultiline(bool on);
```

**Arguments**

Set `on` to `true` to edit multiple lines. The default is `false`.

**Library**

`libexux` → `libex2`

**Description**

In multiline mode, Enter inserts an LF at the caret. [ExTextLayout::Block](ExTextLayout.md) wraps the text to the field width, preferring spaces, and the field scrolls to keep the caret visible. Wrapping preserves the original text. In XML, use `<TextField multiline="true"/>`.

In single-line mode, Enter validates the value. Both modes validate the value when the field loses focus. Switching modes preserves the current and saved values.

**Returns**

`isMultiline()` returns `true` in multiline mode. `setMultiline()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`moveCaret`](#movecaret) · [`textInput`](#textinput) · [`commit`](#commit) · [Examples](#examples)

## moveCaret

**Synopsis**

```cpp
#include <exux2.h>

void moveCaret(int dir, bool extend = false);
void home(bool extend = false);
void end(bool extend = false);
void selectAll();
bool clipboard(char32_t command);
void insert(const std::string& s);
void backspace();
void erase();
uint32 onKeyDown(uint32 key, bool extend = false);
```

**Arguments**

Use −1 for left and +1 for right in `dir`. Set `extend` to extend the selection. `s` is UTF-8 text to insert. `key` is a virtual key such as `VK_LEFT`.

**Library**

`libexux` → `libex2`

**Description**

The `←` and `→` keys follow grapheme boundaries in visual order. In multiline mode, `↑` and `↓` move one line, and `Page Up` and `Page Down` move by the height of the editing area. `Home` and `End` move to the left and right edges of the current visual line. Calling `home()` or `end()` directly moves to the beginning or end of the original text.

To extend the selection, hold `Shift` and press a navigation key or drag with the pointer. In `ExHost`, use `Ctrl+A` to select all. With `extend` off, moving left or right collapses an existing selection to the corresponding edge.

`clipboard(command)` uses the [system clipboard](ExClipboard.md). Pass `U'c'` to copy, `U'x'` to cut, or `U'v'` to paste. In `ExHost`, hold `Ctrl` and press the corresponding key. A delayed X11 paste checks the focus, selection, and text before insertion.

`insert()` replaces the selection with valid text up to the first NUL. In single-line mode, insertion also stops before the first CR or LF. `backspace()` and `erase()` delete a selection or the previous or next grapheme, respectively. During composition, the input method handles deletion first.

An insertion or deletion can join the surrounding characters. The field recomputes the [grapheme boundary](ExTextLayout.md#exgraphemeboundaries) to keep the caret outside the combined grapheme.

**Returns**

`clipboard()` returns `true` if it handled a command or started a read. `onKeyDown()` returns `Ex_Break` for a handled key and `Ex_Continue` to allow further handling. The other functions return no value.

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

`libexux` → `libex2`

**Description**

`Preedit` draws an underlined composition in place of the selection. `Cancel` or Escape during composition removes it. `Commit` replaces the selection once. [commit()](#commit) validates the field and sends `Change` later.

`Cancel` or an empty string clears only the composition display. For other input, the field validates the entire UTF-8 string first. The restricted characters are CR, LF, and NUL in single-line mode and only NUL in multiline mode. `Preedit` rejects text containing a restricted character. `Commit` inserts the prefix before the first restricted character and returns `false` if the prefix is empty.

When a composition joins the following jamo to form a grapheme, the caret at the end of the composition appears after the combined grapheme. The caret, underline, and input method candidate window use the same layout.

**Returns**

`acceptsHostInput()` defaults to `true`. `textInput()` returns `true` when handled and `false` on rejected input such as invalid UTF-8. `textCursorRect()` returns a client rectangle accounting for the composition caret and horizontal and vertical scrolling.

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

`libexux` → `libex2`

**Description**

Losing focus or calling `commit()` validates changed text. In single-line mode, Enter also validates the text. Acceptance updates the saved value and sends `ExEvent::Change` once. Rejection or `revert()` restores the previous value. With no pending composition and no changes, Escape passes through to the dialog.

Calling `setFocused(false)` alone clears the preedit and collapses the selection. To validate the value, move keyboard focus to another widget or call `commit()`. Moving focus inside `onCommit` does not trigger a second validation. If the callback destroys the field, the method returns without emitting `Change`.

**Returns**

`commit()` returns `false` on rejection and `true` on acceptance or no change. `revert()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`setText`](#settext) · [`ExDialog`](ExDialog.md) · [Examples](#examples)

## Examples

![The original selection survives preedit. Committing 한 replaces it. Cancellation restores the selection.](img/ExTextInput.svg)

Call `addName()` after initializing the parent widget. Delete “홍길동” and press Enter while the field is empty. The empty value fails validation, so the field displays “홍길동” again.

```cpp
#include <exux2.h>

ExTextField* addName(ExWidget& parent) {
    auto* field = ExTextField::create(&parent);
    field->setGeometry(12, 12, 200, 36);
    field->setText("홍길동");
    field->setPlaceholder("이름");
    field->onCommit = [](const std::string& name) { return !name.empty(); };
    return field;
}
```

In multiline mode, Enter starts a new line. In this example, edit the two lines and move focus to another widget to commit the value.

```cpp
#include <exux2.h>

ExTextField* addNotes(ExWidget& parent) {
    auto* field = ExTextField::create(&parent);
    field->setGeometry(12, 60, 260, 100);
    field->setMultiline(true);
    field->setText("First line\nSecond line");
    return field;
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [Back to top](#extextfield-class) · [API index](README.md)
