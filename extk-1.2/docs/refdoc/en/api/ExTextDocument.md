# ExTextDocument class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTextDocument.md)

Manage UTF-8 text, logical lines, saved state, and undo history. [ExTextEditor](ExTextEditor.md) associates a cursor and display layout with the document.

[libex2/exux/extextdocument.h](../../../../libex2/exux/extextdocument.h) · [libex2/exux/extextdocument.cpp](../../../../libex2/exux/extextdocument.cpp) · [libex2/exux/extextsearch.cpp](../../../../libex2/exux/extextsearch.cpp)

[`text`](#text) · [`loadFile`](#loadfile) · [`replace`](#replace) · [`find`](#find)

## text

**Synopsis**

```cpp
#include <exux2.h>

ExTextDocument();
struct Change {
    size_t firstLine = 0, removedLines = 0, addedLines = 0;
    size_t start = 0, removedBytes = 0, addedBytes = 0;
};
const std::string& text() const noexcept;
size_t lineCount() const noexcept;
size_t lineStart(size_t row) const noexcept;
size_t lineEnd(size_t row) const noexcept;
size_t lineAt(size_t byte) const noexcept;
const std::string& newline() const noexcept;
uint64 revision() const noexcept;
Change lastChange() const noexcept;
```

**Arguments**

`row` is a logical line number. `byte` is a UTF-8 byte offset in the original text. Both start at zero.

**Library**

`libexux` → `libex2`

**Description**

An empty document has one line. Each LF, CRLF, or CR ends a line. A final line ending leaves an empty line. Wrapping in [ExTextLayout::Block](ExTextLayout.md) does not affect the logical line count.

After an edit, the document scans the affected range for line boundaries and adjusts the starting offsets of subsequent groups of lines. `revision()` increases on edits, undo, redo, and resets. If it advanced by one, use `lastChange()` to replace `removedLines` old lines with `addedLines` new lines starting at `firstLine`. Both counts include lines with changed text. `start` is the byte offset of the edit. `removedBytes` and `addedBytes` count the removed and inserted bytes. Recheck the full layout if you missed multiple revisions.

**Returns**

`text()` and `newline()` return references to the contents and the preferred line ending. `lineCount()` returns the line count. `lineStart()` and `lineEnd()` delimit a half-open byte range excluding the line ending. `lineAt()` returns the containing line. Out-of-range queries return the end of the document or the last line number. `revision()` and `lastChange()` return the revision number and the most recent change.

**Classification**

Use a document on one thread at a time. File operations and searches run synchronously on the calling thread.

**See also**

[`loadFile`](#loadfile) · [`replace`](#replace) · [Examples](#examples)

## loadFile

**Synopsis**

```cpp
#include <exux2.h>

const std::string& path() const noexcept;
const std::string& encoding() const noexcept;
bool bom() const noexcept;
bool isDirty() const noexcept;
void setByteLimit(size_t bytes);
void reset(std::string text = {});
bool restoreDraft(std::string text);
void markSaved() noexcept;
bool loadFile(const std::string& path, std::string& err, const std::string& encoding = "");
bool saveFile(const std::string& path, std::string& err, bool overwrite = false,
              const std::string& encoding = "");
```

**Arguments**

`path` is a UTF-8 file path. An empty save path uses the current path. `encoding` specifies the character encoding. `err` receives error details. `overwrite` permits replacing an existing text file at a different path. `text` supplies initial contents, and `bytes` sets the size limit.

**Library**

`libexux` → `libex2`

**Description**

With no encoding specified, a BOM identifies UTF-8, UTF-16LE, or UTF-16BE. A file without a BOM defaults to UTF-8. Specify CP949 explicitly. Saving without an encoding preserves the encoding and BOM setting. Saving as `UTF-8 BOM`, `UTF-16LE`, or `UTF-16BE` adds a BOM. Other encoding names supported by ICU are also accepted. Unrepresentable characters prevent saving.

Before saving the same file, the document compares the bytes on disk with those last read or written. A changed or missing file blocks saving even with `overwrite`. When saving to a new destination, the document stages the contents in a temporary file before moving it into place. Saving preserves undo history.

`reset()` clears the path and history and starts with a clean document. `restoreDraft()` restores even an empty draft as modified. `markSaved()` records the current state as saved without writing to disk. Undoing or redoing to that state clears `isDirty()`.

The limit applies to input files, decoded UTF-8 text, and encoded output. The default maximum is `INT32_MAX` bytes. Lowering the limit leaves existing contents intact. Invalid UTF-8, C0 controls other than tab, CR, and LF, DEL, and C1 controls are rejected.

**Returns**

The getters return the path, encoding name, BOM status, and modified status. `loadFile()`, `saveFile()`, and `restoreDraft()` return `true` on success. Failure preserves the document. The other functions return no value. Invalid input to `reset()` leaves the document unchanged.

**Classification**

Use a document on one thread at a time. File operations and searches run synchronously on the calling thread.

**See also**

[`text`](#text) · [`replace`](#replace) · [Examples](#examples)

## replace

**Synopsis**

```cpp
#include <exux2.h>

struct Cursor {
    size_t anchor = 0, caret = 0;
};
bool replace(size_t start, size_t end, std::string_view value, Cursor before, Cursor& after);
void beginEdit();
void endEdit();
bool canUndo() const noexcept;
bool canRedo() const noexcept;
bool undo(Cursor& out);
bool redo(Cursor& out);
```

**Arguments**

`start` and `end` delimit the range to replace. `value` is the UTF-8 text to insert. `before` and `after` hold the selection anchor and caret before and after the edit. `out` receives a restored cursor.

**Library**

`libexux` → `libex2`

**Description**

Replace `[start, end)` between two grapheme boundaries in the original text. If insertion joins adjacent characters, the caret moves past the joined grapheme. Edits between `beginEdit()` and `endEdit()` form one undo unit. Groups can nest. Undo and redo become available after the outermost group closes. Setting a savepoint also splits a group.

A new edit discards pending redo entries. History retains up to 512 groups and drops the oldest groups when inserted and removed contents exceed 8 MiB. The newest group always remains available.

**Returns**

`replace()` returns `true` for a valid edit. `canUndo()` and `canRedo()` report availability. `undo()` and `redo()` report success. The grouping functions return no value.

**Classification**

Use a document on one thread at a time. File operations and searches run synchronously on the calling thread.

**See also**

[`text`](#text) · [`find`](#find) · [Examples](#examples)

## find

**Synopsis**

```cpp
#include <exux2.h>

struct Range {
    size_t start = 0, end = 0;
};
struct Search {
    bool matchCase = false, wholeWord = false, regex = false, backward = false, wrap = true;
};
bool find(std::string_view query, size_t from, const Search& opts, Range& out, std::string& err) const;
bool replaceMatch(Range selected, std::string_view query, std::string_view replacement,
                  const Search& opts, Cursor before, Cursor& after, std::string& err);
size_t replaceAll(std::string_view query, std::string_view replacement, const Search& opts,
                  Cursor before, Cursor& after, std::string& err);
```

**Arguments**

`query` is a nonempty search string. `from` is the starting byte offset. `opts` sets the search options. `out` receives the match, `selected` specifies the range to check, and `replacement` supplies replacement text. `before` and `after` are the cursors before and after editing. `err` receives error details.

**Library**

`libexux` → `libex2`

**Description**

Literal search compares NFC-normalized text and query and returns byte ranges in the original text. The default search runs forward, ignores case, and wraps at the end of the document. `matchCase` makes matching case-sensitive. `wholeWord` requires word boundaries at both ends. `backward` reverses the search. `wrap` controls whether to continue past the document boundary.

`regex` applies ICU regular expressions to the unnormalized source with line anchors `^` and `$`. In a regex replacement, `$0` refers to the full match, `$1` to the first capture, `${name}` to a named capture, and `$$` to a dollar sign. After a zero-length match, advance one grapheme in the search direction before searching again.

Only matches with both ends on grapheme boundaries qualify. `replaceMatch()` requires an exact match for the selected range. `replaceAll()` replaces nonoverlapping matches from start to end regardless of direction and wrapping, and records one undo unit.

**Returns**

`find()` and `replaceMatch()` return `true` on success. `replaceAll()` returns the number of replacements. With no match, `err` is empty. On error, it describes the problem.

**Classification**

Use a document on one thread at a time. File operations and searches run synchronously on the calling thread.

**See also**

[`text`](#text) · [`replace`](#replace) · [Examples](#examples)

## Examples

Enclose numbers on two lines in brackets and undo both replacements together.

```cpp
#include <exux2.h>

bool editNumbers() {
    ExTextDocument doc;
    doc.reset("A1\nB2");
    ExTextDocument::Search options;
    options.regex = true;
    ExTextDocument::Cursor cursor;
    std::string error;
    const auto count = doc.replaceAll("([0-9]+)", "[$1]", options, {}, cursor, error);
    return count == 2 && doc.text() == "A[1]\nB[2]" && doc.undo(cursor) && !doc.isDirty();
}
```

[libex2/exux/tests/document.cpp](../../../../libex2/exux/tests/document.cpp) · [Top](#extextdocument-class) · [API index](README.md)
