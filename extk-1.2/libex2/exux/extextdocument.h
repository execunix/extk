/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extextdocument_h__
#define __extextdocument_h__

#include <extypes.h>
#include <functional>
#include <memory>
#include <string>
#include <string_view>

// Original UTF-8 byte positions. Lines start at zero and ranges are half-open.
class ExTextDocument {
public:
    struct Cursor {
        size_t anchor = 0, caret = 0;
    };
    struct Range {
        size_t start = 0, end = 0;
    };
    struct Search {
        bool matchCase = false, wholeWord = false, regex = false, backward = false, wrap = true;
    };
    struct Change {
        size_t firstLine = 0, removedLines = 0, addedLines = 0; // includes the edited lines
        size_t start = 0, removedBytes = 0, addedBytes = 0;
    };

    ExTextDocument();
    ~ExTextDocument();
    ExTextDocument(ExTextDocument&&) noexcept;
    ExTextDocument& operator=(ExTextDocument&&) noexcept;

    const std::string& text() const noexcept;
    size_t lineCount() const noexcept;
    size_t lineStart(size_t row) const noexcept;
    size_t lineEnd(size_t row) const noexcept; // excluding the line ending
    size_t lineAt(size_t byte) const noexcept;
    const std::string& newline() const noexcept;
    const std::string& path() const noexcept;
    const std::string& encoding() const noexcept;
    bool bom() const noexcept;
    bool isDirty() const noexcept;
    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    uint64 revision() const noexcept;
    Change lastChange() const noexcept;

    void setByteLimit(size_t bytes);
    void reset(std::string text = {});
    bool restoreDraft(std::string text);
    void markSaved() noexcept;
    bool loadFile(const std::string& path, std::string& err, const std::string& encoding = "");
    bool saveFile(const std::string& path, std::string& err, bool overwrite = false,
                  const std::string& encoding = "");

    bool replace(size_t start, size_t end, std::string_view value, Cursor before, Cursor& after);
    void beginEdit();
    void endEdit();
    bool undo(Cursor& out);
    bool redo(Cursor& out);

    bool find(std::string_view query, size_t from, const Search& opts, Range& out, std::string& err) const;
    bool replaceMatch(Range selected, std::string_view query, std::string_view replacement,
                      const Search& opts, Cursor before, Cursor& after, std::string& err);
    size_t replaceAll(std::string_view query, std::string_view replacement, const Search& opts,
                      Cursor before, Cursor& after, std::string& err);

private:
    friend class ExTextEditor;
    bool boundary(size_t pos) const noexcept;
    size_t byteLimit() const noexcept;
    void observe(const std::weak_ptr<void>& life, std::function<void()> callback);
    bool type(size_t pos, std::string_view value, Cursor& caret, bool append);
    bool edit(size_t start, size_t end, std::string_view value, Cursor before, Cursor& after, bool append);
    bool initialize(std::string text, bool draft);
    struct Data;
    std::unique_ptr<Data> data;
};

#endif//__extextdocument_h__
