# EtTextInput API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtTextInput.md)

System input methods and the built-in keyboard use the same events to show composition, commit text, and cancel input. The target preserves the original document until commit.

[libextk/ettextinput.h](../../../../libextk/ettextinput.h) · [libextk/ettextinput.cpp](../../../../libextk/ettextinput.cpp)

[`EtTextInput`](#ettextinput) · [`EtTextInputTarget`](#ettextinputtarget) · [`EtInputMethod`](#etinputmethod) · [`character`](#character)

## EtTextInput

**Synopsis**

```cpp
#include <extk.h>

struct EtTextInput {
    enum Type { Preedit, Commit, Cancel };
    Type type;
    std::string text;
    size_t cursor = 0;
};
```

**Library**

`libextk` → `libex2`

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

[`EtHost::dispatchTextInput`](EtHost.md#dispatchtextinput) · [`EtHangulInput::dispatch`](EtHangulInput.md#dispatch) · [Examples](#examples)

## EtTextInputTarget

**Synopsis**

```cpp
#include <extk.h>

virtual bool acceptsHostInput() const;
virtual bool textInput(const EtTextInput& input) = 0;
virtual ExRect textCursorRect() const = 0;
static EtTextInputTarget* focused(ExWidget& boundary);
```

**Arguments**

`input` is the current event. `boundary` is the root of the widget tree to search for focus.

**Library**

`libextk` → `libex2`

**Description**

Implement this interface for a custom editor. `acceptsHostInput()` defaults to `true`. To own input routing, return `false` and supply a target selector with [EtHost::textTarget](EtHost.md#dispatchtextinput). When a modal dialog is active, the default lookup is confined to it.

**Returns**

`textInput()` returns `true` when handled. `textCursorRect()` returns the caret rectangle in window client coordinates for candidate placement. `focused()` returns a borrowed pointer to an eligible focused target or `nullptr`.

**Classification**

Call on the GUI thread.

**See also**

[`EtTextField`](EtTextField.md) · [`ExFocusScope`](ExFocusScope.md) · [Examples](#examples)

## EtInputMethod

**Synopsis**

```cpp
#include <extk.h>

EtInputMethod();
void open(ExWindow& window);
void update();
void close();
std::function<EtTextInputTarget*()> target;
```

**Arguments**

`window` is a native window. If the `target` function is missing or returns `nullptr`, `EtTextInputTarget::focused()` locates the input target.

**Library**

`libextk` → `libex2`

**Description**

`EtHost` manages the input method automatically. Applications with their own windows use one instance per window. Call `open()` after creating the native window and `update()` after focus or caret changes. Changing targets cancels the previous composition. Call `close()` before destroying the window or disconnecting the display.

**Returns**

The three functions return no value. Inline composition and candidate positioning depend on the system input method.

**Classification**

Call on the GUI thread.

**See also**

[`character`](#character) · [`EtHost`](EtHost.md) · [Examples](#examples)

## character

**Synopsis**

```cpp
#include <extk.h>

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

`libextk` → `libex2`

**Description**

- On X11, call `filterX11()` before normal dispatch. Read the remaining key events with `lookupX11()`. For long XIM commits, `lookupX11()` grows the buffer and retries. Use a single path such as `EtKey::text` to forward the result.
- On Windows, `filterWin32()` delivers `GCS_RESULTSTR` as `Commit`. Use the updated `lp` for default processing of unhandled messages. Convert ordinary `WM_CHAR` input with `character()`.

**Returns**

When a filter returns `true`, stop processing that event. `lookupX11()` sets `keysym` and returns an empty string on key release. `character()` returns UTF-8, or an empty string for a pending high surrogate or invalid value.

**Classification**

Call on the GUI thread.

**See also**

[`EtInputMethod`](#etinputmethod) · [`EtHost::dispatchKey`](EtHost.md#dispatchkey) · [Examples](#examples)

## Examples

![The original selection survives preedit. Committing 한 replaces it. Cancellation restores the selection.](img/EtTextInput.svg)

Show “하” provisionally and then commit “한”. During composition, `getText()` still returns the original value.

```cpp
#include <extk.h>

bool compose(EtTextField& field) {
    const std::string before = field.getText();
    if (!field.textInput({EtTextInput::Preedit, "하", 3})) return false;
    if (field.getText() != before) return false;
    return field.textInput({EtTextInput::Commit, "한"});
}
```

[libextk/tests/layout.cpp](../../../../libextk/tests/layout.cpp) · [Back to top](#ettextinput-api) · [API index](README.md)
