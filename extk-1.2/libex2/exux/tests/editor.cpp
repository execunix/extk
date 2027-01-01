/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exux2.h>
#include <explat.h>
#include <algorithm>
#include <cassert>
#include <vector>

static void testVisibleDecorations() {
    struct Editor : ExTextEditor { using ExTextEditor::paint; };
    constexpr int w = 320, h = 128;
    std::vector<uint32> pixels(w * h);
    ExCanvas canvas;
    assert(canvas.init(w, h, {pixels.data(), pixels.size() * sizeof(uint32)}));
    ExglCtx gl(&canvas, nullptr);
    Editor editor;
    editor.setGeometry(0, 0, w, h);
    editor.setFont("editor-test");
    editor.setLineNumbers(false);
    editor.setWhitespace(true);
    const ExglRect box(0, 0, w, h);
    std::string ltr, mixed;
    for (int i = 0; i < 512; ++i) {
        ltr += "A A A A ";
        mixed += u8"\u05d0 \u05d1 W\t";
    }
    // A partial repaint must agree with the full frame, including spaces
    // at wrap points and the visual edges of mixed-direction runs.
    const auto check = [&](uint32 color) {
        std::fill(pixels.begin(), pixels.end(), 0U);
        editor.paint(gl, box);
        const auto expected = pixels;
        assert(std::find(pixels.begin(), pixels.end(), 0xff838383U) != pixels.end());
        assert(std::find(pixels.begin(), pixels.end(), color) != pixels.end());
        std::fill(pixels.begin(), pixels.end(), 0U);
        gl.gc()->save();
        gl.rectangle(49., 17., 159., 74.);
        gl.gc()->clip();
        editor.paint(gl, box);
        gl.gc()->restore();
        for (int y = 17; y < 91; ++y)
            for (int x = 49; x < 208; ++x)
                assert(pixels[y * w + x] == expected[y * w + x]);
    };
    for (int size : {16, 32}) {
        editor.setEditorFontSize(size);
        for (bool wrap : {false, true}) {
            editor.setWrap(wrap);
            for (const auto* text : {&ltr, &mixed}) {
                editor.setText(*text);
                editor.restoreView({{0, text->size()}, 0, wrap ? 3U : 0U, wrap ? 0 : 37, false});
                check(0xff264f78U);
            }
        }
    }
    editor.setFlags(Ex_Focused);
    editor.setText("");
    assert(editor.textInput({ExTextInput::Preedit, mixed, mixed.size() / 2}));
    check(0xff4fc1ffU);
}

void testTextEditor() {
    ExHost host;
    assert(host.open("editor", 450, 300, ExHost::Headless));
    auto* win = host.window();
    auto* a = ExTextEditor::create(win);
    auto* b = ExTextEditor::create(win);
    a->setGeometry(0, 0, 180, 180);
    b->setGeometry(200, 0, 200, 180);
    const auto font = ExPath::join(ExPath::dirName(__FILE__), "../../../appdemo/res/font/NanumGothic.ttf");
    std::string err;
    assert(ExRes::get().loadFont("editor-test", font, err));
    testVisibleDecorations();
    a->setFont("editor-test");
    b->setFont("editor-test");
    assert(ExTextEditor::klass.findProp("wrap") && ExTextEditor::klass.findProp("readOnly"));
    assert(win->giveFocus(a) == a && ExTextInputTarget::focused(*win) == a);
    const auto cmd = [&](char32_t c) { return host.dispatchKey({ExKeyCode::Char, ExModCtrl, c, {}}); };
    const auto input = [&](const std::string& s) { return host.dispatchKey({ExKeyCode::Char, 0, 0, s}); };
    assert(input("a") && input("b") && input("c"));
    assert(cmd('z') && a->text().empty());
    assert(cmd('y') && a->text() == "abc");
    assert(host.dispatchKey({ExKeyCode::Left, 0, 0, {}}) && a->column() == 3);
    assert(input("Z") && a->text() == "abZc");
    assert(cmd('a') && cmd('c'));
    assert(win->giveFocus(b) == b && cmd('v') && b->text() == a->text());
    assert(host.dispatchKey({ExKeyCode::Char, ExModCtrl | ExModAlt, U'q', "@"}));
    assert(b->text() == "abZc@");
    assert(!ExHost::dispatchKeyTo(*a, {ExKeyCode::Char, ExModCtrl, U'z', {}}));
    b->setReadOnly(true);
    assert(cmd('z') && cmd('a') && cmd('x') && b->text() == "abZc@");
    assert(!host.dispatchTextInput({ExTextInput::Commit, "discard"}));
    b->setReadOnly(false);
    b->setDocument(a->document());
    b->setSelection(2, 3);
    a->goTo(1);
    assert(a->textInput({ExTextInput::Commit, "new "}));
    assert(b->selection().anchor == 6 && b->selection().caret == 7);
    a->undo();
    assert(b->selection().anchor == 2 && b->selection().caret == 3);
    a->setText(u8"x\u1112\u1161\u11abx\r\nx\ud55cx");
    ExTextDocument::Search opts;
    b->goTo(1);
    assert(b->find(u8"\ud55c", opts, err));
    assert(b->selection().anchor == 1 && b->selection().caret == 10);
    assert(b->replaceAll(u8"\ud55c", "K", opts, err) == 2 && b->text() == "xKx\r\nxKx");
    b->undo();
    assert(b->text() == u8"x\u1112\u1161\u11abx\r\nx\ud55cx");
    opts.regex = true;
    opts.wrap = false;
    b->goTo(1);
    assert(b->find("(?=x)", opts, err) && b->selection().caret == 0);
    assert(b->find("(?=x)", opts, err) && b->selection().caret == 10);
    b->setText("one two three four five six seven eight nine ten");
    b->setWrap(true);
    b->setHighlight(true);
    b->setWhitespace(true);
    const auto initial = b->textCursorRect();
    const auto original = b->text();
    assert(host.dispatchKey({ExKeyCode::Down, 0, 0, {}}));
    assert(b->line() == 1 && b->textCursorRect().y > initial.y && b->text() == original && !b->isDirty());
    const auto view = b->view();
    b->setSelection(0, 0);
    b->restoreView(view);
    assert(b->selection().caret == view.cursor.caret);
    b->setText(u8"a\u05d0\u05d1b\r\nab");
    b->setSelection(1, 5);
    assert(host.dispatchTextInput({ExTextInput::Preedit, u8"\ud55c", 0}));
    const auto before = b->textCursorRect();
    assert(host.dispatchTextInput({ExTextInput::Preedit, u8"\ud55c", 3}));
    assert(b->textCursorRect().x > before.x);
    win->render();
    assert(b->text() == u8"a\u05d0\u05d1b\r\nab" && !b->canUndo());
    assert(host.dispatchTextInput({ExTextInput::Commit, u8"\ud55c"}));
    assert(b->text() == u8"a\ud55cb\r\nab" && cmd('z'));
    assert(b->selection().anchor == 1 && b->selection().caret == 5);
    b->setWrap(false);
    b->setText(std::string(1024 * 1024, 'x'));
    b->goTo(1, 1000000);
    assert(b->column() == 1000000);
    assert(host.dispatchKey({ExKeyCode::Right, 0, 0, {}}) && b->column() == 1000001);
    b->setWrap(true);
    b->goTo(1, 900001);
    assert(b->line() == 1 && b->column() == 900001 && b->view().sub > 100);
    const auto wrapped = b->textCursorRect();
    assert(host.dispatchKey({ExKeyCode::Up, 0, 0, {}}));
    assert(b->column() < 900001 && b->textCursorRect().x == wrapped.x);
    win->render();
    b->setText(std::string(5000, 'a') + u8"\t\ud55c\u1100\u1161");
    b->goTo(1, 5004);
    assert(b->column() == 5004 && b->selection().caret == b->text().size());
    b->setWrap(false);
    assert(host.dispatchKey({ExKeyCode::BackSpace, 0, 0, {}}) && b->column() == 5003);
    win->render();
    b->setText("one two");
    int edits = 0;
    b->onEdit = [&]() { ++edits; };
    b->setSelection(0, 3);
    assert(b->replaceMatch("one", "one", {}, err) && !edits && !b->isDirty());
    assert(b->replaceAll("one", "one", {}, err) == 1 && !edits && !b->isDirty());
    b->onEdit = {};
    b->goTo(1);
    assert(host.dispatchKey({ExKeyCode::Right, ExModCtrl, 0, {}}) && b->column() == 4);
    assert(host.dispatchKey({ExKeyCode::Delete, ExModCtrl, 0, {}}) && b->text() == "one");
    auto* field = ExTextField::create(win);
    field->setGeometry(0, 200, 180, 32);
    field->setText("single");
    assert(win->giveFocus(field) == field && cmd('a') && cmd('x') && field->getText().empty());
    assert(cmd('v') && field->getText() == "single");
    host.close();
}
