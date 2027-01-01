/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extexteditor_h__
#define __extexteditor_h__

#include "exbasic.h"
#include "exhost.h"
#include "extextdocument.h"

// Document editing view. All offsets refer to the original UTF-8 bytes.
// File line/column numbers are one-based, independent of visual wrapping.
class ExTextEditor : public ExBasic, public ExTextInputTarget {
public:
    using Document = ExTextDocument;
    using Cursor = Document::Cursor;
    static constexpr int32 defaultFontSize = 13;
    struct View {
        Cursor cursor;
        size_t top = 0, sub = 0;
        int32 left = 0;
        bool trailing = false;
    };

    ExTextEditor();
    ~ExTextEditor() override;
    EX_DECLARE_CLASS(ExTextEditor);
    std::shared_ptr<Document> document() const noexcept { return doc; }
    void setDocument(std::shared_ptr<Document> value);
    View view() const noexcept;
    void restoreView(const View& state);
    const std::string& text() const noexcept { return doc->text(); }
    const std::string& path() const noexcept { return doc->path(); }
    bool isDirty() const noexcept { return doc->isDirty(); }
    bool canUndo() const noexcept { return !readOnly && doc->canUndo(); }
    bool canRedo() const noexcept { return !readOnly && doc->canRedo(); }
    bool getWrap() const noexcept { return wrap; }
    bool isReadOnly() const noexcept { return readOnly; }
    bool getLineNumbers() const noexcept { return numbers; }
    bool getHighlight() const noexcept { return highlight; }
    bool getWhitespace() const noexcept { return whitespace; }
    int32 getTabWidth() const noexcept { return tabSize; }
    void setWrap(bool on);
    void setReadOnly(bool on);
    void setLineNumbers(bool on);
    void setHighlight(bool on);
    void setWhitespace(bool on);
    void setTabWidth(int32 cells);
    void setEditorFontSize(int32 pixels);
    void setText(const std::string& text);
    void newFile();
    bool loadFile(const std::string& path, std::string& err, const std::string& encoding = "");
    bool saveFile(const std::string& path, std::string& err, bool overwrite = false,
                  const std::string& encoding = "");
    Cursor selection() const noexcept { return cursor; }
    void setSelection(size_t anchor, size_t caret);
    void undo();
    void redo();
    bool find(std::string_view query, const Document::Search& options, std::string& err);
    bool replaceMatch(std::string_view query, std::string_view replacement,
                      const Document::Search& options, std::string& err);
    size_t replaceAll(std::string_view query, std::string_view replacement,
                      const Document::Search& options, std::string& err);
    bool key(const ExKey& key);
    bool textInput(const ExTextInput& input) override;
    ExRect textCursorRect() const override;
    void scroll(int32 rows);
    void scrollToCaret();
    void goTo(int32 line, int32 column = 1);
    int32 line() const noexcept;
    int32 column() const;
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    std::function<void(const std::string&)> onError;
    std::function<void()> onEdit;

protected:
    void attach(ExWidget* parent);
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void textStyleChanged() override;

private:
    using Block = ExTextLayout::Block;
    struct Layout;
    struct Paragraph;
    struct Row { size_t line = 0, sub = 0; };
    std::shared_ptr<Document> doc;
    std::unique_ptr<Layout> layout;
    std::shared_ptr<void> observer;
    uint64 typingUntil = 0;
    void observeDocument();
    Cursor cursor;
    Row top;
    bool trailing = false, wrap = false, readOnly = false, numbers = true;
    bool highlight = false, whitespace = false;
    int32 cellWidth = 8, rowHeight = 21, left = 0, tabSize = 4, scrollGrip = -1;
    double preferred = -1.;
    std::string preedit;
    size_t preeditCursor = 0;
    uint64 searchRevision = 0;
    size_t emptyMatch = std::string::npos;
    std::string lastQuery;

    int32 visibleRows() const noexcept;
    int32 gutter() const noexcept;
    int32 columns() const noexcept;
    size_t start() const noexcept { return std::min(cursor.anchor, cursor.caret); }
    size_t end() const noexcept { return std::max(cursor.anchor, cursor.caret); }
    size_t boundary(size_t pos) const;
    size_t displayOffset() const noexcept;
    std::string_view lineText(size_t n) const;
    const Paragraph& paragraph(size_t n) const;
    Row step(Row row, int32 delta) const;
    Row current() const;
    int32 distance(Row row) const;
    Block::Position hit(Row row, double x) const;
    double caretX() const;
    void invalidate();
    void edited();
    void move(size_t pos, bool extend, bool last = false);
    bool replace(size_t a, size_t b, std::string_view value);
    void indent(bool outdent);
    void paste();
    uint32 onFocus(ExWidget*, ExCbInfo*);
    ExCallback focusOut{this, &ExTextEditor::onFocus};
    ExCallback focusIn{this, &ExTextEditor::onFocus};
};

#endif//__extexteditor_h__
