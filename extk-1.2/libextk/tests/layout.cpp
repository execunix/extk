/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <ettextfield.h>
#include <ettextlayout.h>
#include <etlabel_p.h>

#include <algorithm>
#include <array>
#include <cassert>

namespace {

const std::string decomposed = u8"\u1112\u1161\u11AB"; // 한
const std::string emoji = u8"👩\u200D💻";

void testBoundaries() {
    const std::string text = "x" + decomposed + "\r\ne\u0301" + emoji;
    const std::vector<size_t> expected{0, 1, 10, 12, 15, text.size()};
    assert(etGraphemeBoundaries(text) == expected);
    for (size_t i = 1; i < expected.size(); ++i) {
        assert(etPrevGrapheme(text, expected[i]) == expected[i - 1]);
        assert(etNextGrapheme(text, expected[i - 1]) == expected[i]);
    }
    assert(etGraphemeBoundaries("ㅎㅏㄴ") == std::vector<size_t>({0, 3, 6, 9}));
    assert(etGraphemeBoundaries({}) == std::vector<size_t>({0}));
    assert(etGraphemeBoundaries("\xC0\x81").empty());
    assert(etPrevGrapheme(text, 0) == 0 && etNextGrapheme(text, text.size()) == text.size());
    assert(etGraphemeCells("한") == 2 && etGraphemeCells(decomposed) == 2);
    assert(etGraphemeCells(u8"\uFFA1") == 2); // Halfwidth Hangul still occupies two editor cells.
    assert(etGraphemeCells("e\u0301") == 1 && etGraphemeCells(emoji) == 2);

    std::string nfc = decomposed;
    assert(etNormalizeNfc(nfc, nfc) && nfc == "한");
    assert(!etNormalizeNfc("\xED\xA0\x80", nfc) && nfc == "한");
    assert(etNormalizeNfc("ㅎㅏㄴ", nfc) && nfc == "ㅎㅏㄴ");
    assert(etNormalizeNfc(emoji + '\0' + decomposed, nfc) && nfc == emoji + '\0' + "한");
    // U+0344 expands even under NFC, so the output can be longer than the input.
    assert(etNormalizeNfc(u8"\u0344", nfc) && nfc == u8"\u0308\u0301");
    assert(etNormalizeNfc({}, nfc) && nfc.empty());
}

void testField() {
    EtTextField field;
    field.setFocused(true);
    field.setValue("A" + decomposed + emoji);
    field.backspace();
    assert(field.getText() == "A" + decomposed);
    field.moveCaret(-1);
    field.erase();
    assert(field.getText() == "A");
    field.insert("ㅎㅏㄴ");
    field.backspace();
    assert(field.getText() == "Aㅎㅏ");
    field.setValue("A" + decomposed + "B");
    field.moveCaret(-1);
    field.moveCaret(-1, true);
    assert(field.textInput({EtTextInput::Preedit, "가", 3}));
    field.onKeyDown(VK_BACK);
    assert(field.getText() == "A" + decomposed + "B");
    assert(field.textInput({EtTextInput::Cancel, {}}));
    field.insert("나");
    assert(field.getText() == "A나B");
    field.selectAll();
    int commits = 0;
    field.onCommit = [&](const std::string&) { ++commits; return true; };
    assert(field.textInput({EtTextInput::Preedit, "하", 3}));
    assert(field.textInput({EtTextInput::Commit, decomposed}));
    assert(field.getText() == decomposed && commits == 0);
    assert(field.commit() && commits == 1);
    assert(!field.textInput({EtTextInput::Commit, "\xFF"}));
    assert(field.textInput({EtTextInput::Preedit, "글", 3}));
    field.setFocused(false);
    field.backspace();
    assert(field.getText().empty());
    field.setValue("\u1161!");
    field.home();
    field.insert("\u1112");
    field.backspace();
    assert(field.getText() == "!");
}

using Pixels = std::array<uint32, 96 * 32>;

void testCursor(const std::shared_ptr<EtRes>& resources) {
    ExWindow win;
    win.init("text", 160, 60);
    win.canvas = new ExCanvas;
    assert(win.canvas->init(&win));
    auto* screen = EtScreen::createIsolated(&win, resources);
    screen->setGeometry(4, 3, 150, 54);
    auto* field = EtTextField::create(screen);
    field->setGeometry(8, 9, 120, 30);
    assert(win.giveFocus(field) == field);
    assert(field->isFocused());
    const ExRect start = field->textCursorRect();
    assert(start == ExRect(18, 17, 1, 20));
    assert(field->textInput({EtTextInput::Preedit, decomposed, decomposed.size()}));
    const ExRect after = field->textCursorRect();
    assert(after.x > start.x && field->getText().empty());
    win.render();
    assert(field->textInput({EtTextInput::Commit, "한"}));
    assert(field->textCursorRect() == after);
    ExMsg down(None, WM_LBUTTONDOWN);
    down.pt.set(start.x + 1, start.y);
    ExCbInfo press(Ex_CbButPress, 0U, &down);
    field->invokeListener(Ex_CbActivate, &press);
    assert(field->textCursorRect() == start);
    field->insert("A");
    assert(field->getText() == "A한");
    field->setValue(std::string(80, 'W'));
    win.render();
    down.pt.x = start.x + 25;
    field->invokeListener(Ex_CbActivate, &press);
    win.render();
    const int32 clicked = field->textCursorRect().x;
    assert(clicked > start.x + 10 && clicked < start.x + 40);
    auto* other = EtTextField::create(screen);
    other->setGeometry(8, 40, 120, 12);
    int commits = 0;
    field->onCommit = [&](const std::string&) { ++commits; return true; };
    field->insert("A");
    assert(win.giveFocus(other) == other);
    assert(!field->isFocused() && other->isFocused() && commits == 1);
    win.destroy();
    ExApp::collect();
}

Pixels render(cr_font_face_t* face, const std::string& text) {
    Pixels pixels{};
    auto* surface = cr_image_surface_create_for_data(reinterpret_cast<uint8*>(pixels.data()),
                                                     CR_FORMAT_ARGB32, 96, 32, 96 * 4);
    auto* cr = cr_create(surface);
    cr_set_font_face(cr, face);
    cr_set_font_size(cr, 16.);
    EtTextLayout line;
    assert(line.shape(cr, text));
    assert(line.width() > 0. && line.xAt(text.size()) == line.width());
    for (size_t pos : etGraphemeBoundaries(text)) assert(line.byteAt(line.xAt(pos)) == pos);
    EtLabelLayout slot;
    EtTextLayout scratch;
    const auto* cached = slot.get(cr, text, scratch);
    assert(cached && cached != &scratch && cached->width() == line.width());
    assert(slot.get(cr, text, scratch) == cached);
    cached->draw(cr, 2., 20.);
    const double width = cached->width();
    cr_set_font_size(cr, 32.);
    assert(slot.get(cr, text, scratch)->width() > width);
    cr_set_font_size(cr, 16.);
    char label[] = "ii";
    const double narrow = slot.get(cr, label, scratch)->width();
    label[0] = 'W';
    assert(slot.get(cr, label, scratch)->width() > narrow);
    assert(!slot.get(cr, "\xFF", scratch));
    assert(slot.get(cr, std::string(257, 'A'), scratch) == &scratch);
    assert(slot.get(cr, text, scratch)->width() == width);
    assert(cr_status(cr) == CR_STATUS_SUCCESS);
    assert(line.shape(cr, "x" + decomposed + "\t" + emoji, 32., 8.));
    assert(line.xAt(1) == 8. && line.xAt(4) == 8. && line.xAt(10) == 24.);
    assert(line.byteAt(12.) == 1 && line.byteAt(21.) == 10);
    assert(line.xAt(11) == 32. && line.width() == 48.);
    assert(!line.shape(cr, "\xFF") && line.width() == 0. && line.byteAt(5.) == 0);
    assert(cr_status(cr) == CR_STATUS_SUCCESS);
    cr_destroy(cr);
    cr_surface_destroy(surface);
    return pixels;
}

} // namespace

void testTextLayout() {
    testBoundaries();
    testField();
    const auto resources = EtRes::makeIsolated();
    std::string err;
    assert(resources->loadFont("test", "../appdemo/res/font/NanumGothic.ttf", err));
    testCursor(resources);
    auto* face = resources->font("test");
    const auto composed = render(face, "A한B");
    assert(std::any_of(composed.begin(), composed.end(), [](uint32 pixel) { return pixel != 0U; }));
    assert(render(face, "A" + decomposed + "B") == composed);
}
