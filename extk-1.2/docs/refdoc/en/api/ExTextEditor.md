# ExTextEditor class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTextEditor.md)

Edit a UTF-8 document with line numbers, search, replacement, and undo. `ExTextEditor` derives from [ExBasic](ExBasic.md) and implements [ExTextInputTarget](ExTextInput.md#extextinputtarget). For fields that validate a value on commit, use [ExTextField](ExTextField.md).

[libex2/exux/extexteditor.h](../../../../libex2/exux/extexteditor.h) · [libex2/exux/extexteditor.cpp](../../../../libex2/exux/extexteditor.cpp) · [libex2/exux/extextsearch.cpp](../../../../libex2/exux/extextsearch.cpp)

[`create`](#create) · [`setDocument`](#setdocument) · [`setWrap`](#setwrap) · [`loadFile`](#loadfile) · [`setSelection`](#setselection) · [`find`](#find) · [`key`](#key)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExTextEditor();
static ExTextEditor* create(ExWidget* parent);
void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`parent` is the parent widget. `x` and `y` specify the position in the parent. `w` and `h` specify the width and height.

**Library**

`libexux` → `libex2`

**Description**

Attaches an editor with an empty document to its parent. Set the size with `setGeometry()` and request keyboard focus with [giveFocus()](ExWindow.md#givefocus). In XML, use [`<TextEditor>`](../../../../extkbldr/WIDGETS.md).

**Returns**

`create()` returns the editor managed by the widget tree. `setGeometry()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`setDocument`](#setdocument) · [`setWrap`](#setwrap) · [Examples](#examples)

## setDocument

**Synopsis**

```cpp
#include <exux2.h>

using Document = ExTextDocument;
using Cursor = Document::Cursor;
struct View {
    Cursor cursor;
    size_t top = 0, sub = 0;
    int32 left = 0;
    bool trailing = false;
};

std::shared_ptr<Document> document() const noexcept;
void setDocument(std::shared_ptr<Document> value);
View view() const noexcept;
void restoreView(const View& state);
const std::string& text() const noexcept;
void setText(const std::string& text);
void newFile();
```

**Arguments**

`value` is a document handle. `state` is a saved view, and `text` is UTF-8 text.

**Library**

`libexux` → `libex2`

**Description**

`setDocument()` switches documents and resets the caret and scroll position. An empty handle creates a new document. Keep the results of `document()` and `view()` for each tab. Call `restoreView()` after `setDocument()` to restore the selection and scroll position.

`top` and `sub` give the zero-based indices of the logical line and wrapped row at the top of the view. `left` specifies the horizontal scroll position. `trailing` chooses between two visual caret positions at the same byte offset. `setText()` resets the current document’s text and undo history. `newFile()` resets the document to an empty string.

Editors attached to the same document share its text and undo history. Each view keeps its own selection and scroll position. When another view edits the document, the editor adjusts both selection endpoints using the changed byte range.

**Returns**

`document()` returns a shared pointer, `view()` returns a copy of the view state, and `text()` returns a const reference to the text. The other functions return no value.

**Classification**

Call on the GUI thread.

**See also**

[ExTextDocument](ExTextDocument.md) · [`setSelection`](#setselection) · [`loadFile`](#loadfile) · [Examples](#examples)

## setWrap

**Synopsis**

```cpp
#include <exux2.h>

static constexpr int32 defaultFontSize = 13;
void setWrap(bool on);
bool getWrap() const noexcept;
void setReadOnly(bool on);
bool isReadOnly() const noexcept;
void setLineNumbers(bool on);
bool getLineNumbers() const noexcept;
void setHighlight(bool on);
bool getHighlight() const noexcept;
void setWhitespace(bool on);
bool getWhitespace() const noexcept;
void setTabWidth(int32 cells);
int32 getTabWidth() const noexcept;
void setEditorFontSize(int32 pixels);
```

**Arguments**

`on` enables or disables the feature. `cells` sets the tab interval in cells, and `pixels` sets the font size in pixels.

**Library**

`libexux` → `libex2`

**Description**

Line numbers are visible by default. Tabs default to four cells and the font to 13 px. The editor clamps tab intervals to 1–32 cells and font sizes to 9–32 px. Wrapping, read-only mode, syntax highlighting, and space and tab markers default to off.

When EXGL applies only translation, the editor limits position calculations for space and tab markers, selections, matching bracket highlights, and preedit underlines to the potentially visible area. Scrolling preserves the selection in the original text.

Wrapping leaves the original line endings intact. Switching to read-only mode cancels any active composition. Read-only mode allows selection, copying, searching, and saving.

**Returns**

Getters return the current settings. Setters return no value.

**Classification**

Call on the GUI thread.

**See also**

[`setSelection`](#setselection) · [ExTextLayout::Block](ExTextLayout.md#block) · [Examples](#examples)

## loadFile

**Synopsis**

```cpp
#include <exux2.h>

bool loadFile(const std::string& path, std::string& err, const std::string& encoding = "");
bool saveFile(const std::string& path, std::string& err, bool overwrite = false,
              const std::string& encoding = "");
const std::string& path() const noexcept;
bool isDirty() const noexcept;
```

**Arguments**

`path` specifies the file. `err` receives an error message. `encoding` selects an encoding, and `overwrite` allows overwriting.

**Library**

`libexux` → `libex2`

**Description**

File operations follow the encoding and external change checks of [ExTextDocument](ExTextDocument.md#loadfile). Check `isDirty()` before replacing a document and decide whether to save it. The editor does not prompt to save.

**Returns**

File operations return `true` on success. On failure they return `false` and set `err`. `path()` returns a const reference to the path. `isDirty()` reports whether the document has unsaved changes.

**Classification**

Call on the GUI thread.

**See also**

[`setDocument`](#setdocument) · [ExTextDocument::loadFile](ExTextDocument.md#loadfile) · [Examples](#examples)

## setSelection

**Synopsis**

```cpp
#include <exux2.h>

Cursor selection() const noexcept;
void setSelection(size_t anchor, size_t caret);
void goTo(int32 line, int32 column = 1);
int32 line() const noexcept;
int32 column() const;
void scroll(int32 rows);
void scrollToCaret();
```

**Arguments**

`anchor` is the fixed endpoint and `caret` is the moving endpoint. `line` and `column` locate a position in the document. `rows` specifies the number of displayed rows to scroll.

**Library**

`libexux` → `libex2`

**Description**

Selection endpoints are zero-based byte offsets in the original UTF-8 text. An offset inside a grapheme advances to the next boundary. Equal endpoints clear the selection. `goTo()` counts lines and columns from 1. A tab or a combined grapheme counts as one column. Wrapped rows do not increment the line number. Positive `scroll()` values scroll down. `scrollToCaret()` brings the caret into view.

**Returns**

`selection()` returns both endpoints in selection order. `line()` and `column()` return the caret’s line and column. The other functions return no value.

**Classification**

Call on the GUI thread.

**See also**

[`find`](#find) · [`key`](#key) · [Examples](#examples)

## find

**Synopsis**

```cpp
#include <exux2.h>

bool find(std::string_view query, const Document::Search& options, std::string& err);
bool replaceMatch(std::string_view query, std::string_view replacement,
                  const Document::Search& options, std::string& err);
size_t replaceAll(std::string_view query, std::string_view replacement,
                  const Document::Search& options, std::string& err);
```

**Arguments**

`query` specifies the search pattern and `replacement` specifies the replacement text. `options` controls the search. `err` receives error messages.

**Library**

`libexux` → `libex2`

**Description**

`find()` searches forward from the end of the selection or backward from the start when `backward` is set. It selects the match and advances one grapheme on a repeated search after an empty match. `replaceMatch()` replaces the current selection when it matches the pattern. `replaceAll()` operates on the whole document.

**Returns**

`find()` and `replaceMatch()` return whether the operation succeeded. `replaceAll()` returns the replacement count. A result of `false` or zero with an empty `err` indicates no match.

**Classification**

Call on the GUI thread.

**See also**

[ExTextDocument::find](ExTextDocument.md#find) · [`setSelection`](#setselection) · [Examples](#examples)

## key

**Synopsis**

```cpp
#include <exux2.h>

bool key(const ExKey& key);
bool textInput(const ExTextInput& input) override;
ExRect textCursorRect() const override;
bool canUndo() const noexcept;
bool canRedo() const noexcept;
void undo();
void redo();
std::function<void(const std::string&)> onError;
std::function<void()> onEdit;
```

**Arguments**

`key` is a key event. `input` is an [ExTextInput](ExTextInput.md) for a commit, preedit, or cancellation.

**Library**

`libexux` → `libex2`

**Description**

`Ctrl+A` selects all. `Ctrl+C`, `Ctrl+X`, and `Ctrl+V` copy, cut, and paste. `Ctrl+Z` undoes an edit, and `Ctrl+Y` or `Ctrl+Shift+Z` redoes it. Preedit text enters the document on commit. An edit calls `onEdit`, then emits `onChange` with value 0 if the widget still exists. `onError` receives an error message if an edit has invalid text or an invalid range, or exceeds the document size limit.

When the input method moves only the caret within the same preedit string, the editor reuses the paragraph layout and updates the caret and scroll position. A change to the preedit string triggers a new layout.

With no selection, consecutive printable ASCII keys other than spaces form one undo step if typed within one second of each other. Each paste or input method commit is a separate step. Hold `Ctrl` and press a horizontal arrow key to move by word.

**Returns**

`key()` and `textInput()` report whether the editor handled the input. `textCursorRect()` returns the caret rectangle for the input method. `canUndo()` and `canRedo()` indicate whether the operation is available. `undo()` and `redo()` return no value.

**Classification**

Call on the GUI thread.

**See also**

[ExClipboard](ExClipboard.md) · [ExTextInputTarget](ExTextInput.md#extextinputtarget) · [Examples](#examples)

## Examples

The example replaces `Ready` on the second line with `Online`. Focus the editor and press `Ctrl+Z` to restore `Ready`.

```cpp
#include <exux2.h>

ExTextEditor* createNotes(ExWidget* parent) {
    auto* editor = ExTextEditor::create(parent);
    editor->setGeometry(20, 20, 320, 160);
    editor->setWrap(true);
    editor->setText("Camera 01\nReady");
    std::string error;
    ExTextDocument::Search options;
    if (editor->find("Ready", options, error))
        editor->replaceMatch("Ready", "Online", options, error);
    return editor;
}
```
