/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "texteditor.h"
#include "workfiles.h"
#include <explat.h>
#include <exproject.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace {

namespace fs = std::filesystem;
int failures = 0;

void expect(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "texteditor_test: FAILED: %s\n", what);
        ++failures;
    }
}

ExKey key(ExKeyCode code, uint32 mods = 0) {
    return {code, mods, 0, {}};
}

ExKey command(char32_t ch, uint32 mods = 0) {
    return {ExKeyCode::Char, ExModCtrl | mods, ch, {}};
}

ExKey insert(const std::string& text) {
    return {ExKeyCode::Char, 0, 0, text};
}

void write(const std::string& file, const std::string& contents) {
    std::ofstream out(fs::u8path(file), std::ios::binary);
    out << contents;
    out.close();
    expect(bool(out), "write temporary input");
}

void files(TextEditor& editor, const std::string& dir) {
    const std::string file = ExPath::join(dir, "문서.cpp");
    const std::string copy = ExPath::join(dir, "saved.cpp");
    const std::string bom = "\xef\xbb\xbf";
    const std::string sample = "a한b\r\n    2\r\n";
    std::string err, disk;
    write(file, bom + sample);
    expect(editor.loadFile(file, err) && editor.path() == file && editor.text() == sample && !editor.isDirty(),
           "load UTF-8 with BOM");
    editor.goTo(1, 3);
    editor.key(key(ExKeyCode::BackSpace));
    expect(editor.text() == "ab\r\n    2\r\n" && editor.line() == 1 && editor.column() == 2,
           "erase one Korean code point");
    editor.goTo(2);
    editor.key(key(ExKeyCode::BackSpace));
    expect(editor.text() == "ab    2\r\n" && editor.line() == 1 && editor.column() == 3,
           "erase CRLF as one unit");
    editor.undo();
    editor.key(key(ExKeyCode::End));
    editor.key(key(ExKeyCode::Return));
    expect(editor.line() == 3 && editor.column() == 5 && editor.text() == "ab\r\n    2\r\n    \r\n",
           "Enter preserves line endings and indentation");
    expect(editor.saveFile("", err) && readWorkText(file, disk, err) && disk == bom + editor.text() &&
           !editor.isDirty() && editor.canUndo(), "save preserves BOM and undo history");
    editor.undo();
    expect(editor.isDirty(), "undo across saved revision");
    write(file, std::string(disk.size(), 'x'));
    expect(!editor.saveFile(file, err) && editor.isDirty() && readWorkText(file, disk, err) &&
           disk.front() == 'x', "refuse to overwrite an external edit of the same size");
    expect(editor.saveFile(copy, err) && editor.path() == copy && !editor.isDirty(), "save a copy after conflict");
    const std::string saved = editor.text();
    expect(!editor.saveFile(file, err) && editor.path() == copy && readWorkText(file, disk, err) &&
           disk.front() == 'x', "an unconfirmed new destination cannot overwrite another text file");
    write(file, std::string("a\0b", 3));
    expect(!editor.loadFile(file, err) && !editor.saveFile(file, err, true), "refuse binary input and output");
    write(file, "\xf0\x80\x80\x80");
    expect(!editor.loadFile(file, err), "invalid UTF-8");
    write(file, std::string(textFileLimit + 1, 'x'));
    expect(!editor.loadFile(file, err) && editor.text() == saved && editor.path() == copy,
           "failed loads preserve the current document");
    fs::remove(fs::u8path(copy));
    expect(!editor.saveFile("", err), "refuse to silently recreate a removed file");
#ifndef WIN32
    const std::string side = ExPath::join(dir, "linked.txt");
    fs::remove(fs::u8path(side));
    fs::create_symlink("saved.cpp", fs::u8path(side));
    expect(!exWriteTextFile(side, "x", err) && fs::is_symlink(side), "preserve a dangling symlink");
    write(copy, "before");
    fs::permissions(copy, fs::perms::owner_exec, fs::perm_options::add);
    expect(editor.loadFile(side, err) && editor.key(insert("!")) && editor.saveFile(side, err) &&
           fs::is_symlink(side) && readWorkText(copy, disk, err) && disk == "!before" &&
           (fs::status(copy).permissions() & fs::perms::owner_exec) != fs::perms::none,
           "atomic replacement preserves the symlink and the target mode");
    fs::remove(side);
#endif
}

void editing(TextEditor& e) {
    e.newFile();
    e.key(insert("한e\u0301👨‍👩‍👧한"));
    expect(e.column() == 5, "count extended graphemes, including Hangul Jamo");
    e.goTo(1, 2);
    e.key(key(ExKeyCode::Delete));
    expect(e.text() == "한👨‍👩‍👧한", "delete a combined character");
    e.key(key(ExKeyCode::BackSpace));
    expect(e.text() == "👨‍👩‍👧한" && e.column() == 1, "erase a decomposed syllable");
    e.key(key(ExKeyCode::Right, ExModShift));
    e.textInput({ExTextInput::Preedit, "ㅎ", 3});
    e.textInput({ExTextInput::Preedit, "하", 3});
    expect(e.text() == "👨‍👩‍👧한", "preedit does not change the selected bytes");
    e.textInput({ExTextInput::Cancel, {}});
    e.textInput({ExTextInput::Commit, "학교"});
    expect(e.text() == "학교한" && e.column() == 3, "commit after cancel replaces original selection");
    e.undo();
    expect(e.text() == "👨‍👩‍👧한", "undo one IME transaction");
    e.newFile();
    expect(e.path().empty() && !e.isDirty() && !e.canRedo() && !e.canUndo(), "new document");
    expect(!e.key(command('s')) && !e.key(command('o')), "file shortcuts go to the builder");
    e.key(insert("abc한글\nx\nabc한글"));
    e.goTo(1, 4);
    e.key(key(ExKeyCode::Down));
    expect(e.line() == 2 && e.column() == 2, "clip navigation to short line");
    e.key(key(ExKeyCode::Down));
    expect(e.line() == 3 && e.column() == 4, "restore preferred horizontal position");
    e.key(key(ExKeyCode::End, ExModShift));
    e.key(command('x'));
    expect(e.text() == "abc한글\nx\nabc", "cut a UTF-8 selection");
    e.key(command('z'));
    e.key(command('z', ExModShift));
    e.key(command('v'));
    expect(e.text() == "abc한글\nx\nabc한글", "redo cut and paste");
    e.key(command('a'));
    e.key(key(ExKeyCode::Tab));
    expect(e.text() == "    abc한글\n    x\n    abc한글", "indent a selection");
    e.key(key(ExKeyCode::Tab, ExModShift));
    expect(e.text() == "abc한글\nx\nabc한글", "unindent a selection");
    e.key(command('c'));
    e.key(key(ExKeyCode::Delete));
    expect(e.text().empty(), "delete the selected block");
    e.key(command('v'));
    e.key(command('z'));
    e.key(insert("다른 편집"));
    expect(!e.canRedo() && e.text() == "다른 편집", "a new edit discards redo");
    bool warned = false;
    e.onError = [&warned](const std::string&) { warned = true; };
    e.key(insert(std::string(textFileLimit, 'x')));
    e.onError = {};
    expect(warned && e.text() == "다른 편집", "oversize input is reported without a partial insertion");
}

void pointer(ExHost& host, TextEditor& editor, const std::string& dir) {
    expect(editor.getFontSize() == 13, "initial editor font");
    editor.newFile();
    host.window()->giveFocus(&editor);
    expect(host.dispatchTextInput({ExTextInput::Preedit, "한", 9}), "dispatch to focused editor");
    expect(!editor.isDirty() && !editor.canUndo(), "preedit is presentation only");
    const auto after = editor.textCursorRect();
    expect(host.renderPng(ExPath::join(dir, "preedit.png")), "render preedit");
    host.window()->giveFocus(nullptr);
    expect(editor.textCursorRect().x == after.x - 16, "focus loss clears two-cell Hangul");
    host.window()->giveFocus(&editor);
    const std::string longCommit(512, 'a');
    expect(host.dispatchTextInput({ExTextInput::Commit, longCommit + "한글"}) &&
           editor.text() == longCommit + "한글", "long IME commit");
    // The existing variation selector makes the composed heart two cells wide.
    editor.newFile();
    editor.key(insert("\uFE0F"));
    editor.goTo(1);
    const int32 start = editor.textCursorRect().x;
    expect(host.dispatchTextInput({ExTextInput::Preedit, "\u2764", 3}), "preedit before a joining suffix");
    const auto caret = editor.textCursorRect();
    host.window()->render();
    uint32 ink = 0;
    const auto& canvas = host.window()->canvas->fbo;
    expect(caret.x == start + 16 && canvas.getPixel(caret.x, caret.y + 1, ink) && ink == 0xffaeafadU &&
           canvas.getPixel(caret.x - 1, caret.y + caret.h - 2, ink) && ink == 0xff4fc1ffU,
           "paint the caret and underline to the full joined boundary reported to the IME");
    expect(host.dispatchTextInput({ExTextInput::Commit, "\u2764"}) && editor.text() == "\u2764\uFE0F" &&
           editor.column() == 2 && editor.textCursorRect().x == caret.x, "commit keeps the joined caret");
    editor.newFile();
    editor.key(insert("int main() {\n    // UTF-8 편집기\n    return 0;\n}\n"));
    editor.goTo(1);
    host.window()->render();
    // A failed clip after the line numbers leaves the document area blank.
    // Check the first line away from the gutter, caret and right scrollbar.
    bool hasInk = false;
    const auto& image = host.window()->canvas->fbo;
    for (int y = 8; y < 29 && !hasInk; ++y) {
        for (int x = 64; x < 180; ++x) {
            uint32 pixel;
            if (image.getPixel(x, y, pixel) && (pixel & 0xffU) > 100) {
                hasInk = true;
                break;
            }
        }
    }
    expect(hasInk, "source text is visible after painting line numbers");
    auto send = [&](uint32 type, int32 x, int32 y = 18) {
        ExMsg msg(static_cast<HWND>(0));
        msg.pt = ExPoint(x, y);
        ExCbInfo info(type, 0, &msg);
        (void)editor.invokeListener(Ex_CbActivate, &info);
    };
    send(Ex_CbButPress, 56);
    send(Ex_CbPtrMove, 80);
    send(Ex_CbButRelease, 80);
    expect(host.window()->getFocused() == &editor && !host.window()->getCapture(), "mouse selection and focus");
    editor.key(insert("void"));
    expect(editor.text().find("void main()") == 0, "replace the dragged selection");
    expect(host.renderPng(ExPath::join(dir, "texteditor.png")), "render code in a headless window");
    editor.key(key(ExKeyCode::End, ExModCtrl));
    editor.key(insert(std::string(100, '\n')));
    editor.scroll(-1000);
    send(Ex_CbButPress, 56);
    send(Ex_CbButRelease, 56);
    expect(editor.line() == 1, "scroll and mouse hit testing use the same first row");
    editor.key(key(ExKeyCode::PageDown));
    expect(editor.line() > 1, "next page");
    editor.key(key(ExKeyCode::PageUp));
    expect(editor.line() == 1, "page navigation clamps at start");

    editor.newFile();
    editor.key(insert("first\na한b\nlast"));
    editor.setEditorFontSize(100);
    expect(editor.getFontSize() == 32, "font size upper bound");
    host.window()->render();
    // At 32 px the second row starts at y=59. The Hangul glyph spans x=108..145.
    send(Ex_CbButPress, 122, 80);
    send(Ex_CbButRelease, 133, 80);
    expect(editor.line() == 2 && editor.column() == 3, "hit the right half of a wide glyph");
    editor.setEditorFontSize(0);
    expect(editor.getFontSize() == 9, "font size lower bound");
    editor.key(insert("글"));
    expect(editor.text() == "first\na글b\nlast", "zoom preserves the UTF-8 selection");
    editor.undo();
    expect(editor.text() == "first\na한b\nlast", "zoom does not change text history");
    host.window()->render();
    send(Ex_CbButPress, 52, 29);
    send(Ex_CbButRelease, 52, 29);
    expect(editor.line() == 2 && editor.column() == 2, "small-font hit testing");

    editor.newFile();
    editor.key(insert(std::string(59, '\n') + std::string(100, 'x')));
    editor.setEditorFontSize(32);
    host.window()->render();
    send(Ex_CbButPress, 469, 180);
    send(Ex_CbButRelease, 469, 180);
    expect(editor.line() == 60 && editor.column() == 100, "zoom reveals the caret on both axes");
    editor.goTo(1);
    editor.scroll(20);
    editor.setEditorFontSize(TextEditor::defaultFontSize);
    send(Ex_CbButPress, 56);
    send(Ex_CbButRelease, 56);
    expect(editor.line() == 21, "zoom keeps a manually scrolled view");
    editor.undo();
    expect(!editor.isDirty() && !editor.canUndo(), "resetting the font is not a document edit");
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return EXIT_FAILURE;
    const std::string dir = argv[1];
    fs::create_directories(fs::u8path(dir));
    ExHost host(argc, argv);
    if (!host.open("texteditor_test", 540, 240, ExHost::Headless)) return host.finish(EXIT_FAILURE);
    (void)ExRes::get().ensureDefaultFont(ExPath::join("..", "appdemo/res"));
    auto* editor = TextEditor::create(host.window());
    editor->setGeometry(0, 0, 540, 240);
    files(*editor, dir);
    editing(*editor);
    pointer(host, *editor, dir);
    std::printf("texteditor_test: %s\n", failures ? "FAILED" : "ok");
    return host.finish(failures ? EXIT_FAILURE : EXIT_SUCCESS);
}
