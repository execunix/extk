/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exbuilder.h>
#include <exglblend.h>
#include <exglfont.h>
#include <extextdraw_p.h>
#undef NDEBUG
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "drawing.h"

namespace {
struct List : ExListView {
    ExWidget& row(int i) { return rows[i]; }
    bool trackDamaged() const { return track.getFlags(Ex_Damaged) != 0U; }
};

void testFill() {
    std::array<uint32, 84> pixels{};
    for (int start = 1; start <= 4; ++start) {
        for (int count = 0; count <= 70; ++count) {
            pixels.fill(0U);
            exglBlendSolid(pixels.data() + start, count, 0xffabcdefU);
            for (int i = 0; i < 84; ++i) {
                const bool inside = i >= start && i < start + count;
                assert(pixels[i] == (inside ? 0xffabcdefU : 0U));
            }
        }
    }
}

void testXml() {
    ExModel model;
    assert(ExModel::parseString(
        R"(<Screen w="96" h="64" bg="#203040">)"
        R"(<Gauge id="g" x="0" y="0" w="64" h="64" value="75"/>)"
        R"(<Switch id="s" x="64" y="0" w="32" h="20" checked="true"/>)"
        R"(</Screen>)", "", model));
    ExWindow window;
    window.init("xml", 96, 64);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    ExDoc doc;
    assert(doc.buildIsolated(model, &window));
    assert(doc.find("g") && doc.find("s"));
    window.render();
    uint32 pixel = 0;
    assert(window.canvas->fbo.getPixel(32, 3, pixel) && pixel == ExTheme::get().accent);
    assert(window.canvas->fbo.getPixel(95, 63, pixel) && pixel == 0xff203040U);
    doc.unload();
    window.destroy();
    ExApp::collect();
}

void testButtonText() {
    ExWindow window;
    window.init("button", 96, 32);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    ExButton button;
    assert(!button.init(&window, "caption", "Label"));
    button.setGeometry(0, 0, 96, 32);
    assert(!window.render());
    button.setText("Label");
    button.setText(std::string("Label"));
    assert(!button.getFlags(Ex_Damaged));
    button.setText(nullptr);
    assert(button.getFlags(Ex_Damaged) && button.getText().empty());
    assert(!window.render());
    button.setText(nullptr);
    assert(!button.getFlags(Ex_Damaged));
    button.setText("Next");
    assert(button.getFlags(Ex_Damaged) && !window.render());
    window.destroy();
}

void testFieldLayout() {
    // Count measurements separately from glyph draws on the default face.
    static int measured = 0;
    auto* const gff = exglFontFace();
    const auto saved = gff->glyph;
    gff->glyph = [](ExglFontFace*, double, uint32, bool render, ExglGlyph& g) noexcept {
        if (!render) ++measured;
        g = {0, 0, 0, 0, 6., nullptr};
        return true;
    };
    ExCanvas canvas;
    assert(canvas.init(160, 80));
    ExglCtx gl(&canvas, nullptr);
    assert(gl.gc() == &gl);
    assert(canvas.isReady() && gl.gc()->target == &canvas.fbo);
    gl.set_font(gff, 15.);
    ExTextLayout line;
    assert(line.shape(gl.gc(), "A\tB", 0., 7.) && line.width() == 35. && !measured);
    assert(line.shape(gl.gc(), "A\tB\tC") && line.width() == 54. && measured == 4);

    struct Field : ExTextField { using ExTextField::paint; };
    Field field;
    const auto check = [&](int width) {
        const ExglRect box(0, 0, width, 80);
        field.setGeometry(0, 0, width, 80);
        measured = 0;
        field.paint(gl, box);
        assert(measured > 0);
        measured = 0;
        field.paint(gl, box);
        (void)field.textCursorRect();
        assert(measured == 0);
    };
    field.setText("ABC");
    check(160);
    check(120);
    field.setFontSize(20);
    check(120);
    field.setMultiline(true);
    check(120);
    field.setText("");
    field.setPlaceholder("hint");
    check(120);
    field.setPlaceholder("other");
    check(120);
    gff->glyph = saved;
}

void testRowCache() {
    struct CountedLine {
        bool shape(int* count, std::string_view) { ++*count; return true; }
    };
    int calls = 0;
    const int regular = 1, bold = 2;
    ExTextRowCache<CountedLine> rows;
    const auto paint = [&](size_t index, std::string_view value, const int& face, double px) {
        auto* const slot = rows.slot(index, 3, value);
        exWithTextLine(&calls, value, slot, &face, px, [](const CountedLine&) {});
    };
    const char* items[] = {"A", "B", "C", "D"};
    for (size_t first = 0; first <= 1; ++first) {
        for (size_t i = first; i < first + 3; ++i) paint(i, items[i], regular, 15.);
    }
    assert(calls == 4); // B and C moved to other widgets but kept their layouts.
    paint(2, "C", bold, 15.);
    paint(2, "C", bold, 15.);
    paint(2, "C", bold, 16.);
    paint(2, "X", bold, 16.);
    assert(calls == 7);
    ExRes::makeIsolated()->setFallbackFonts({});
    paint(2, "X", bold, 16.);
    assert(calls == 8);
    const std::string longRow(ExTextRowCache<CountedLine>::maxBytes + 1, 'W');
    paint(2, longRow, regular, 15.);
    paint(2, longRow, regular, 15.);
    assert(calls == 10);
}

void testListSelection() {
    ExWindow window;
    window.init("rows", 192, 120);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    List list;
    assert(!list.init(&window, "list", 3));
    ExRect bounds(0, 0, 192, 120);
    list.layout(bounds);
    const char* items[] = {"A", "B", "C", "D"};
    list.setItems(items, 4);
    list.setSelect(0);
    assert(!window.render());
    list.setSelect(1);
    assert(list.row(0).getFlags(Ex_Damaged) && list.row(1).getFlags(Ex_Damaged));
    assert(!list.row(2).getFlags(Ex_Damaged) && !list.trackDamaged());
    assert(!window.render());
    list.setSelect(1);
    assert(!list.row(1).getFlags(Ex_Damaged) && !list.trackDamaged());
    list.setSelect(3);
    assert(list.getOffset() == 1 && list.trackDamaged());
    for (int i = 0; i < 3; ++i) assert(list.row(i).getFlags(Ex_Damaged));
    assert(!window.render());
    list.setItems(nullptr, 0);
    assert(!window.render());
    window.destroy();
}

void testListBoxRows() {
    struct Box : ExListBox { using ExBasic::uiInit; };
    constexpr int width = 96, height = 64;
    ExCanvas canvas;
    assert(canvas.init(width, height));
    const ExRegion full(ExBox(0, 0, width, height));
    const auto render = [&](Box& box, int offset) {
        box.scrollTo(offset);
        box.drawFunc(&canvas, &box, &full);
        return std::string(reinterpret_cast<const char*>(canvas.fbo.bits), height * canvas.fbo.bpl);
    };
    Box warm, cold;
    const std::string text = "A|B|C|D|E|F|G|H|I|J";
    for (auto* box : {&warm, &cold}) {
        box->uiInit(nullptr);
        box->setGeometry(0, 0, width, height);
        box->setItemHeight(16);
        box->setItems(text);
    }
    for (const int offset : {0, 1, 16, 17, 72, 0}) {
        cold.setItems(text);
        const auto expected = render(cold, offset);
        assert(render(warm, offset) == expected);
    }
    warm.setItems("");
    const auto blank = render(warm, 0);
    warm.setItems(std::string(ExTextRowCache<ExTextLayout>::maxBytes + 1, 'A'));
    assert(render(warm, 0) != blank);
}

void testEllipsis() {
    ExglCtx gc;
    gc.font = exglFontFace();
    gc.fontSize = 15.;
    const std::string prefix = u8"e\u0301";
    const std::string text = prefix + "WWWWWWWWWW";
    ExTextLayout line;
    for (const std::string suffix : {"...", u8"\u2026"}) {
        assert(line.shape(&gc, prefix + suffix));
        const auto width = line.width();
        assert(line.shape(&gc, text) && line.width() > width);
        assert(exEllipsizeText(&gc, line, text, width, suffix) == prefix + suffix);
        assert(line.width() == width && line.byteAt(width) == prefix.size() + suffix.size());
        assert(line.shape(&gc, suffix));
        const auto tail = line.width();
        assert(line.shape(&gc, text));
        assert(exEllipsizeText(&gc, line, text, tail, suffix) == suffix && line.width() == tail);
        assert(line.shape(&gc, text));
        assert(exEllipsizeText(&gc, line, text, tail - 1., suffix).empty());
    }
}

void testWidgets() {
    ExCanvas canvas;
    assert(canvas.init(96, 32));
    const ExRegion full(ExBox(0, 0, 96, 32));
    const ExRegion clip(ExBox(3, 2, 77, 28));
    const auto paint = [&](ExWidget& w, const ExRegion& damage) {
        w.area.set(0, 0, 96, 32);
        w.drawFunc(&canvas, &w, &damage);
    };
    const auto pixel = [&](int x, int y) {
        uint32 color = 0;
        assert(canvas.fbo.getPixel(x, y, color));
        return color;
    };
    const auto brightest = [&] {
        uint32 red = 0;
        for (int y = 1; y < 31; ++y)
            for (int x = 1; x < 95; ++x)
                red = std::max(red, (pixel(x, y) >> 16) & 255U);
        return red;
    };
    ExButton button;
    button.init(nullptr, "label", u8"\ud55c\uae00");
    paint(button, full);
    const auto normal = pixel(0, 0);
    const auto bright = brightest();
    assert(bright > 200);
    button.setEnabled(false);
    paint(button, full);
    assert(brightest() < bright && brightest() > 70);
    button.setFlags(Ex_Set);
    paint(button, clip);
    assert(pixel(2, 2) == normal && pixel(77, 2) == normal);
    assert(pixel(3, 2) != normal && pixel(76, 27) == pixel(3, 2));
    button.setFlags(Ex_Focused);
    paint(button, full);
    assert(pixel(0, 0) == pixel(95, 31) && pixel(0, 0) != pixel(1, 1));

    struct Progress : ExProgressBar { using ExBasic::uiInit; };
    Progress bar;
    bar.uiInit(nullptr);
    bar.setValue(50);
    bar.setFg(0xffff0000U);
    paint(bar, full);
    assert(pixel(47, 15) == 0xffff0000U && pixel(48, 15) != 0xffff0000U);
    assert(pixel(0, 0) != 0xffff0000U);
    const auto edge = pixel(48, 15);
    bar.setValue(100);
    paint(bar, ExRegion(ExBox(49, 0, 96, 32)));
    assert(pixel(48, 15) == edge && pixel(49, 15) == 0xffff0000U);

    ExTextLayout layout;
    ExglCtx gc;
    gc.font = exglFontFace();
    gc.fontSize = 15.;
    assert(layout.shape(&gc, "A\tB", 32.));
    assert(layout.xAt(2) == 32. && layout.width() > 32. && layout.byteAt(32.) == 2);
    // Packed strikes keep their code-point lookup and '?' substitution.
    assert(layout.shape(&gc, "?"));
    const auto missing = layout.width();
    assert(layout.shape(&gc, u8"\U0010FFFD") && layout.width() == missing);
    struct Field : ExTextField { using ExBasic::uiInit; };
    Field field;
    field.uiInit(nullptr);
    field.setText("ABC");
    field.setBg(0xff000000U);
    field.setFg(0xffffffffU);
    field.setRadius(0);
    assert(canvas.fbo.fill(0xff000000U));
    paint(field, full);
    assert(brightest() > 200);

    ExSurface video;
    video.init(nullptr);
    auto producer = video.producer();
    assert(producer.publish(2, 1, [](ExImage* image) {
        auto* row = reinterpret_cast<uint32*>(image->bits);
        row[0] = 0xff00ff00U;
        row[1] = 0xff0000ffU;
        return true;
    }));
    assert(video.present() && !video.present());
    paint(video, clip);
    assert(pixel(47, 15) == 0xff00ff00U && pixel(48, 15) == 0xff0000ffU);
    assert(pixel(77, 15) != 0xff0000ffU);

    List list;
    list.init(nullptr, "rows", 2);
    const char* items[] = {"", "A", "B"};
    list.setItems(items, 3);
    paint(list.row(0), full);
    const auto blank = brightest();
    list.setOffset(1);
    paint(list.row(0), full);
    assert(brightest() > blank);
    const auto base = pixel(0, 0);
    list.setSelect(1);
    paint(list.row(0), full);
    assert(pixel(0, 0) != base);
}
}

int main(int argc, char** argv) {
    assert(argc == 2 && exglLoadFonts(argv[1]));
    testDrawCallbacks();
    testFill();
    testButtonText();
    testFieldLayout();
    testRowCache();
    testListSelection();
    testListBoxRows();
    testEllipsis();
    testWidgets();
    testXml();
    exglFreeFonts();
    std::puts("EXGL widgets, text, surfaces and drawing callbacks passed");
}
