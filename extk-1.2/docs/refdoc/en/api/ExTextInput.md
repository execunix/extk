# ExTextInput struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTextInput.md)

The system input method and the built-in keyboard use the same events to display text during composition, commit it, or cancel it. The input target preserves the original text until the change is committed.

[libex2/exux/extextinput.h](../../../../libex2/exux/extextinput.h) · [libex2/exux/extextinput.cpp](../../../../libex2/exux/extextinput.cpp)

[`ExTextInput`](#extextinput) · [`ExTextInputTarget`](#extextinputtarget) · [`ExInputMethod`](#exinputmethod) · [`character`](#character)

## ExTextInput

**Synopsis**

```cpp
#include <exux2.h>

struct ExTextInput {
    enum Type { Preedit, Commit, Cancel };
    Type type;
    std::string text;
    size_t cursor = 0;
};
```

**Library**

`libexux` → `libex2`

**Description**

`text` contains UTF-8. `cursor` is a zero-based UTF-8 byte offset within the composition. The end of “한” is 3. Keep provisional text out of saved data, searches, and undo history.

**Value**

| `type` | Handling |
| --- | --- |
| `Preedit` | Replace the entire displayed composition with `text` and preserve the document and selection. |
| `Commit` | Replace the selection with `text` once and clear the composition. A prior `Preedit` is optional. |
| `Cancel` | Clear the composition and restore the original document and selection. |

**Classification**

Call on the GUI thread.

**See also**

[`ExHost::dispatchTextInput`](ExHost.md#dispatchtextinput) · [`ExHangulInput::dispatch`](ExHangulInput.md#dispatch) · [Examples](#examples)

## ExTextInputTarget

**Synopsis**

```cpp
#include <exux2.h>

virtual ~ExTextInputTarget() = default;
virtual bool acceptsHostInput() const;
virtual bool textInput(const ExTextInput& input) = 0;
virtual ExRect textCursorRect() const = 0;
static ExTextInputTarget* focused(ExWidget& boundary);
```

**Arguments**

`input` is the current event. `boundary` is the root of the widget tree to search for focus.

**Library**

`libexux` → `libex2`

**Description**

Without compiler RTTI, `focused()` recognizes `ExTextField`, [ExTextEditor](ExTextEditor.md), and their subclasses. Supply other custom editors with the `target` function.

Implement this interface for a custom editor. `acceptsHostInput()` defaults to `true`. To own input routing, return `false` and supply a target selector with [ExHost::textTarget](ExHost.md#dispatchtextinput). When a modal dialog is active, the default lookup is confined to it.

`focused()` uses [ExFocusScope::available()](ExFocusScope.md#available) to check the target and its ancestors for visibility and input eligibility. The target needs `Ex_Selectable` or `Ex_FocusRender`. Returning `false` from `acceptsHostInput()` excludes it from automatic lookup.

A [multiline field](ExTextField.md#setmultiline) accounts for wrapping and vertical scrolling when it reports the caret position.

**Returns**

`textInput()` returns `true` when handled. `textCursorRect()` returns the caret rectangle in window client coordinates for candidate placement. `focused()` returns a borrowed pointer to an eligible focused target or `nullptr`.

**Classification**

Call on the GUI thread.

**See also**

[`ExTextField`](ExTextField.md) · [`ExFocusScope`](ExFocusScope.md) · [Examples](#examples)

## ExInputMethod

**Synopsis**

```cpp
#include <exux2.h>

ExInputMethod();
~ExInputMethod();
void open(ExWindow& window);
void update();
void close();
std::function<ExTextInputTarget*()> target;
```

**Arguments**

`window` is a native window. If the `target` function is missing or returns `nullptr`, `ExTextInputTarget::focused()` locates the input target.

**Library**

`libexux` → `libex2`

**Description**

`ExHost` manages the input method automatically. Applications with their own windows use one instance per window. Call `open()` after creating the native window and `update()` after focus or caret changes. Changing targets cancels the previous composition. Call `close()` before destroying the window or disconnecting the display.

`open()` closes any previous input context first. When the previous object’s lifetime has ended, `update()` switches targets even if the new object occupies the same address. The destructor calls `close()`, which on X11 requires a live display connection.

**Returns**

The three functions return no value. Inline composition and candidate positioning depend on the system input method.

**Classification**

Call on the GUI thread.

**See also**

[`character`](#character) · [`ExHost`](ExHost.md) · [Examples](#examples)

## character

**Synopsis**

```cpp
#include <exux2.h>

std::string character(uint32 value);
#ifdef WIN32
bool filterWin32(uint32 message, WPARAM wp, LPARAM& lp);
#elif defined(CONF_X11)
bool filterX11(void* event);
std::string lookupX11(void* event, unsigned long& keysym);
#endif
```

**Arguments**

`value` is a UTF-16 code unit on Windows or a Unicode scalar on Linux. Pass an `XEvent*` to `filterX11()` and an `XKeyEvent*` to `lookupX11()`. On Windows, supply the window message and its two parameters.

**Library**

`libexux` → `libex2`

**Description**

- On X11, call `filterX11()` before normal dispatch. Read the remaining key events with `lookupX11()`. For long XIM commits, `lookupX11()` grows the buffer and retries. Use a single path such as `ExKey::text` to forward the result.
- On Windows, `filterWin32()` delivers `GCS_RESULTSTR` as `Commit`. Use the updated `lp` for default processing of unhandled messages. Convert ordinary `WM_CHAR` input with `character()`.

**Returns**

When a filter returns `true`, stop processing that event. `lookupX11()` sets `keysym` and returns an empty string on key release. `character()` returns UTF-8, or an empty string for a pending high surrogate or invalid value.

**Classification**

Call on the GUI thread.

**See also**

[`ExInputMethod`](#exinputmethod) · [`ExHost::dispatchKey`](ExHost.md#dispatchkey) · [Examples](#examples)

## Examples

![The original selection survives preedit. Committing 한 replaces it. Cancellation restores the selection.](img/ExTextInput.svg)

Show “하” provisionally and then commit “한”. During composition, `getText()` still returns the original value.

```cpp
#include <exux2.h>

bool compose(ExTextField& field) {
    const std::string before = field.getText();
    if (!field.textInput({ExTextInput::Preedit, "하", 3})) return false;
    if (field.getText() != before) return false;
    return field.textInput({ExTextInput::Commit, "한"});
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [Back to top](#extextinput-struct) · [API index](README.md)
