/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exclipboard.h>
#include <extextdocument.h>
#include <exproject.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <random>

namespace {

using Doc = ExTextDocument;

void testDocumentLines() {
    Doc doc;
    Doc::Cursor c;
    assert(doc.lineCount() == 1 && !doc.isDirty() && doc.lineEnd(0) == 0);
    doc.reset("a\r\nb\nc\rd");
    assert(doc.lineCount() == 4 && doc.newline() == "\r\n");
    assert(doc.lineAt(2) == 0 && doc.lineAt(3) == 1 && doc.lineEnd(0) == 1);
    assert(doc.lineStart(2) == 5 && doc.lineStart(3) == 7 && doc.lineAt(99) == 3);
    assert(!doc.replace(2, 3, "", {}, c)); // split CRLF
    assert(doc.replace(3, 4, "x\ny", {3, 4}, c));
    const auto ch = doc.lastChange();
    assert(ch.start == 3 && ch.removedBytes == 1 && ch.addedBytes == 3);
    assert(ch.firstLine == 1 && ch.removedLines == 1 && ch.addedLines == 2);
    assert(doc.text() == "a\r\nx\ny\nc\rd" && c.caret == 6 && doc.lineCount() == 5);
    assert(doc.undo(c) && c.anchor == 3 && c.caret == 4 && !doc.isDirty());
    doc.reset("a\rx\nb");
    assert(doc.replace(2, 3, {}, {}, c) && doc.text() == "a\r\nb" && doc.lineCount() == 2);
    assert(c.caret == 3 && doc.undo(c) && doc.lineCount() == 3 && doc.lineStart(2) == 4);
    assert(doc.redo(c) && doc.lineStart(1) == 3);
    doc.reset(u8"\u1161");
    assert(doc.replace(0, 0, u8"\u1112", {}, c) && c.caret == 6);
    assert(!doc.replace(0, 3, {}, {}, c));
    assert(!doc.replace(0, 1, {}, {}, c));
    assert(!doc.replace(0, 0, "\xff", {}, c));
    assert(!doc.replace(0, 0, std::string("a\0b", 3), {}, c));
    assert(doc.undo(c) && doc.text() == u8"\u1161");

    std::string lines;
    for (int i = 0; i < 6000; ++i) lines += "x\n";
    doc.reset(lines);
    assert(doc.replace(2001, 10110, "A\r\n", {}, c) && doc.lineCount() == 1947);
    assert(doc.lineStart(1001) == 2004 && doc.lineStart(1946) == doc.text().size());
    assert(doc.undo(c) && doc.text() == lines && doc.lineStart(5999) == 11998);
    doc.reset(std::string(3U * 1024 * 1024, 'x'));
    assert(doc.text().size() == 3U * 1024 * 1024 && doc.lineCount() == 1);
    assert(doc.replace(0, 0, "x\n", {}, c) && doc.lineStart(1) == 2);
}

void testDocumentHistory() {
    Doc doc;
    Doc::Cursor c{0, 0};
    assert(doc.restoreDraft("") && doc.isDirty() && !doc.canUndo() && doc.path().empty());
    doc.markSaved();
    assert(!doc.isDirty() && !doc.restoreDraft("\xff"));
    doc.beginEdit();
    const auto initial = doc.revision();
    assert(doc.replace(0, 0, "x", c, c));
    doc.beginEdit();
    assert(doc.replace(1, 1, "y", c, c));
    doc.endEdit();
    assert(!doc.canUndo() && doc.isDirty());
    doc.endEdit();
    const auto edited = doc.revision();
    assert(edited > initial && doc.undo(c) && c.caret == 0 && doc.text().empty());
    assert(doc.revision() > edited && !doc.isDirty() && doc.canRedo());
    assert(doc.redo(c) && c.caret == 2 && doc.text() == "xy");
    assert(doc.undo(c) && doc.replace(0, 0, "z", c, c) && !doc.canRedo());
    const auto rev = doc.revision();
    assert(doc.replace(0, 1, "z", c, c) && doc.revision() == rev);
    doc.setByteLimit(2);
    assert(!doc.replace(0, 1, "123", c, c) && doc.text() == "z");
    assert(doc.undo(c) && doc.text().empty());
}

void testDocumentSearch() {
    Doc doc;
    Doc::Cursor c;
    Doc::Range hit;
    Doc::Search options;
    std::string err;
    doc.reset(u8"\uac00 \U0001f603 abc abcd ABC");
    assert(doc.find("abc", 0, options, hit, err) && hit.start == 9 && hit.end == 12);
    options.wholeWord = true;
    assert(doc.find("abc", 12, options, hit, err) && hit.start == 18);
    options.backward = true;
    assert(doc.find("abc", 18, options, hit, err) && hit.start == 9);
    assert(doc.find("abc", 0, options, hit, err) && hit.start == 18);
    options.wrap = false;
    assert(!doc.find("abc", 0, options, hit, err) && err.empty());
    options.matchCase = true;
    assert(doc.find("abc", 21, options, hit, err) && hit.start == 9);
    options.regex = true;
    assert(!doc.find("(", 0, options, hit, err) && !err.empty());
    assert(!doc.find("", 0, options, hit, err) && !err.empty());
    assert(doc.replaceAll("(a)(bc)", "$2$1", options, {}, c, err) == 1);
    assert(doc.text() == u8"\uac00 \U0001f603 bca abcd ABC");
    assert(doc.undo(c) && !doc.isDirty());
    options = {};
    options.regex = true;
    doc.reset(u8"\ud55c1 \ud55c2");
    const auto query = u8"(?<letter>\ud55c)([0-9])";
    assert(doc.find(query, 0, options, hit, err) && hit.end == 4);
    assert(!doc.replaceMatch({0, 3}, query, "oops", options, {}, c, err) && err.empty());
    assert(doc.replaceMatch(hit, query, "$2${letter}", options, {}, c, err));
    assert(doc.text() == u8"1\ud55c \ud55c2" && doc.undo(c));
    assert(doc.replaceAll(query, "$2-$1", options, {}, c, err) == 2);
    assert(doc.text() == u8"1-\ud55c 2-\ud55c" && doc.undo(c) && !doc.isDirty());
    assert(!doc.replaceAll(query, "$3", options, {}, c, err) && !err.empty() && !doc.isDirty());
    assert(doc.replaceAll("(?=[0-9])", "!", options, {}, c, err) == 2);
    assert(doc.text() == u8"\ud55c!1 \ud55c!2");
    doc.reset("e\xcc\x81\r\n.");
    assert(!doc.find("e", 0, options, hit, err) && err.empty());
    assert(!doc.find("\n", 0, options, hit, err) && err.empty());
    assert(doc.replaceAll(".", "$1", {}, {}, c, err) == 1 && doc.text() == "e\xcc\x81\r\n$1");
    doc.reset(u8"x\u1112\u1161\u11ab e\u0301 \ud55c y");
    assert(doc.find(u8"\ud55c", 0, {}, hit, err) && hit.start == 1 && hit.end == 10);
    assert(doc.find(u8"\u00e9", 6, {}, hit, err) && hit.start == 11 && hit.end == 14);
    assert(doc.find(u8"\u1112\u1161\u11ab", 9, {}, hit, err) && hit.start == 15 && hit.end == 18);
    assert(doc.find("y", 16, {}, hit, err) && hit.start == 19);
    assert(doc.replaceMatch({11, 14}, u8"\u00e9", "E", {}, {}, c, err));
    assert(doc.replaceAll(u8"\ud55c", "H", {}, {}, c, err) == 2 && doc.text() == "xH E H y");
    assert(doc.undo(c) && doc.undo(c) && !doc.isDirty());
    assert(doc.find(u8"\ud55c", 0, options, hit, err) && hit.start == 15); // regex uses raw bytes
    doc.reset("ab aa");
    doc.setByteLimit(6);
    assert(!doc.replaceAll("a", "aa", {}, {}, c, err) && !err.empty() && !doc.isDirty());
    assert(doc.text() == "ab aa" && !doc.canUndo());
}

void testDocumentFiles() {
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / ("extk-document-" + std::to_string(std::random_device{}()));
    assert(fs::create_directory(dir));
    Doc doc;
    Doc::Cursor c;
    std::string err;
    const auto file = (dir / "test.txt").u8string();
    const auto copy = (dir / "copy.txt").u8string();
    const std::string source = u8"\ud55c\uae00\r\n";
    for (const auto codec : {"UTF-8", "UTF-8 BOM", "UTF-16LE", "UTF-16BE", "CP949"}) {
        doc.reset(source);
        assert(doc.saveFile(file, err, false, codec) && !doc.isDirty());
        const bool korean = doc.encoding() == "CP949";
        if (korean) {
            std::ifstream in(fs::u8path(file), std::ios::binary);
            assert(std::string(std::istreambuf_iterator<char>(in), {}) == "\xc7\xd1\xb1\xdb\r\n");
        }
        Doc other;
        assert(other.loadFile(file, err, korean ? "CP949" : ""));
        assert(other.text() == source && other.newline() == "\r\n");
        assert(other.bom() == doc.bom() && other.encoding() == doc.encoding());
        assert(other.replace(0, 0, "a", {}, c) && other.saveFile("", err));
        const auto saved = other.revision();
        assert(other.loadFile(file, err, korean ? "CP949" : "") && other.revision() == saved);
        assert(other.undo(c) && other.isDirty() && other.redo(c) && !other.isDirty());
        assert(other.replace(0, 0, u8"\U0001f600", {}, c));
        if (korean) assert(!other.saveFile("", err) && other.isDirty());
        assert(!doc.saveFile(file, err, true) && !err.empty()); // external edit
        assert(!doc.saveFile(file, err) && doc.text() == source);
        assert(doc.saveFile(copy, err) && doc.path() == copy);
        fs::remove(fs::u8path(copy));
        assert(!doc.saveFile("", err)); // external deletion
        fs::remove(fs::u8path(file));
    }
    assert(exWriteTextFile(file, std::string("\xff\xfe\x00", 3), err));
    assert(!doc.loadFile(file, err) && !err.empty() && doc.text() == source && doc.path() == copy);
    assert(exWriteTextFile(file, std::string("a\0b", 3), err));
    assert(!doc.loadFile(file, err) && !doc.saveFile(file, err, true));
    assert(exWriteTextFile(file, "original", err));
    assert(!doc.saveFile(file, err));
    assert(doc.loadFile(file, err));
    assert(exWriteTextFile(file, "external", err));
    assert(!doc.saveFile("", err) && doc.text() == "original");
#ifdef __linux__
    const auto link = dir / "link.txt";
    fs::create_symlink("test.txt", link);
    assert(exWriteTextFile(link.u8string(), "linked", err) && err.empty());
    assert(fs::is_symlink(link) && doc.loadFile(file, err) && doc.text() == "linked");
    fs::remove(fs::u8path(file));
    assert(!exWriteTextFile(link.u8string(), "replaced", err) && !err.empty());
    assert(fs::is_symlink(link) && !fs::exists(link));
#endif
    fs::remove_all(dir);
}

void testLocalClipboard() {
    ExWindow owner;
    owner.init("local", 64, 64);
    const std::string text = u8"\ud55c\uae00\nClipboard";
    assert(ExClipboard::writeText(owner, text));
    assert(!ExClipboard::writeText(owner, "\xff"));
    assert(!ExClipboard::writeText(owner, std::string("a\0b", 3)));
    assert(!ExClipboard::readText(owner, {}));
    std::string result;
    assert(ExClipboard::readText(owner, [&](const auto& value) {
        assert(ExClipboard::writeText(owner, "new"));
        result = value;
    }));
    assert(result == text);
    owner.destroy();
    ExApp::collect();
}

} // namespace

void testTextDocument() {
    testDocumentLines();
    testDocumentHistory();
    testDocumentSearch();
    testDocumentFiles();
    testLocalClipboard();
}
