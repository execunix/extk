# ExClipboard class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExClipboard.md)

Copy and paste UTF-8 text. [ExTextEditor](ExTextEditor.md) rechecks the document and selection when an asynchronous response arrives.

[libex2/exux/exclipboard.h](../../../../libex2/exux/exclipboard.h) · [libex2/exux/exclipboard.cpp](../../../../libex2/exux/exclipboard.cpp)

[`writeText`](#writetext) · [`readText`](#readtext)

## writeText

**Synopsis**

```cpp
#include <exux2.h>

static bool writeText(ExWindow& owner, const std::string& text);
```

**Arguments**

`owner` is the window using the clipboard, and `text` is the UTF-8 string to copy.

**Library**

`libexux` → `libex2`

**Description**

Windows uses `CF_UNICODETEXT`. On X11 the window owns the `CLIPBOARD` selection, and the [ExHost](ExHost.md) event loop answers `TARGETS` and `UTF8_STRING` requests from other applications. Larger transfers use `INCR` chunks. Contents may expire when the owner window closes.

Headless windows and fb0 builds share contents only within the process. The limit is 16 MiB in UTF-8. Embedded NULs are invalid.

**Returns**

Returns `true` on success. When implementing Cut, delete the selection only after copying succeeds.

**Classification**

Call on the GUI thread.

**See also**

[`readText`](#readtext) · [Examples](#examples)

## readText

**Synopsis**

```cpp
#include <exux2.h>

static bool readText(ExWindow& owner, std::function<void(const std::string&)> receive);
```

**Arguments**

`owner` is the requesting window. `receive` is a callback that accepts valid UTF-8 text.

**Library**

`libexux` → `libex2`

**Description**

The callback can run before the function returns. On X11, the event loop receives the reply when another application owns the selection. Only one read can be pending. Transfers time out after 10 seconds of inactivity. Closing the window or a failed conversion cancels delivery.

The string reference is valid only during the callback. Before pasting, check the target widget’s lifetime and focus, the document revision, and the selection.

**Returns**

Returns `true` when the request completes or starts. The callback confirms a successful asynchronous read.

**Classification**

Call on the GUI thread.

**See also**

[`writeText`](#writetext) · [Examples](#examples)

## Examples

Print the received text inside the callback.

```cpp
#include <exux2.h>

#include <iostream>

bool readClipboard(ExWindow& window) {
    return ExClipboard::readText(window, [](const std::string& text) {
        std::cout << text << '\n';
    });
}
```

[libex2/exux/tests/x11/clipboard.cpp](../../../../libex2/exux/tests/x11/clipboard.cpp) · [Top](#exclipboard-class) · [API index](README.md)
