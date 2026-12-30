/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __texteditor_h__
#define __texteditor_h__

#include <exhost.h>
#include <exbasic.h>

#include <deque>
#include <functional>
#include <string>
#include <vector>

// One UTF-8 document. EditorView routes file commands, text input and wheel events.
class TextEditor final : public ExBasic, public ExTextInputTarget {
public:
    static constexpr int32 defaultFontSize = 13;
    static TextEditor* create(ExWidget* parent);
    void setEditorFontSize(int32 size);
    void newFile();
    bool loadFile(const std::string& path, std::string& err);
    bool saveFile(const std::string& path, std::string& err, bool overwrite = false);
    const std::string& path() const noexcept { return file; }
    const std::string& text() const noexcept { return buffer; }
    bool isDirty() const noexcept { return buffer != original; }
    bool canUndo() const noexcept { return applied != 0; }
    bool canRedo() const noexcept { return applied != edits.size(); }
    void undo();
    void redo();

    std::function<void(const std::string&)> onError;
    std::function<void()> onEdit;
    bool key(const ExKey& key);
    bool textInput(const ExTextInput& input) override;
    ExRect textCursorRect() const override;
    void scroll(int32 lines);
    // Line and column are one-based. A tab and each grapheme count as one column.
    void goTo(int32 line, int32 column = 1);
    int32 line() const noexcept;
    int32 column() const;
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    Ex_DECLARE_TYPEINFO(TextEditor, ExBasic);

protected:
    void paint(Exgl& cr, const Exgl::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;

private:
    uint32 onFocus(ExWidget*, ExCbInfo* info);
    ExCallback focusIn{this, &TextEditor::onFocus};
    ExCallback focusOut{this, &TextEditor::onFocus};
    // Byte offsets stay on character boundaries, including across a CRLF pair.
    struct Cursor {
        size_t anchor = 0;
        size_t caret = 0;
    };
    struct Edit {
        Cursor before;
        size_t start;
        std::string removed;
        std::string inserted;
        size_t bytes() const noexcept { return removed.size() + inserted.size(); }
    };

    void reset();
    void indexLines();
    int32 rowOf(size_t offset) const noexcept;
    size_t endOf(int32 row) const noexcept;
    size_t offsetAt(int32 row, float64 cell) const;
    int32 caretCell() const;
    size_t displayOffset() const noexcept;
    int32 visibleRows() const noexcept;
    int32 gutter() const noexcept;
    void reveal();
    void move(size_t offset, bool extend);
    bool replace(size_t start, size_t end, const std::string& value);
    void apply(const Edit& edit, bool forward);
    void indent(bool outdent);

    std::string file;
    std::string buffer;
    std::string original;
    std::string clipboard;
    std::string preedit;
    size_t preeditCursor = 0;
    std::string newline = "\n";
    bool bom = false;
    std::vector<size_t> lines{0};
    Cursor cursor;
    int32 cellWidth = 8;
    int32 rowHeight = 21;
    int32 top = 0;
    int32 left = 0;
    int32 preferredCell = -1;
    int32 scrollGrip = -1;
    std::deque<Edit> edits;
    size_t applied = 0;
    size_t historyBytes = 0;
};

#endif//__texteditor_h__
