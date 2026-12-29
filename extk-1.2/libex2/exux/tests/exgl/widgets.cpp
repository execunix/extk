/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exbuilder.h>
#include <exglblend.h>
#undef NDEBUG
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "drawing.h"

namespace {
struct List : ExListView {
    ExWidget& row(int i) { return rows[i]; }
};

void testFill() {
    std::array<uint32, 84> pixels{};
    for (int start = 1; start <= 4; ++start) {
        for (int count = 0; count <= 70; ++count) {
            pixels.fill(0U);
            ExglBlend::solid(pixels.data() + start, count, 0xffabcdefU);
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
    assert(window.canvas->gc.getPixel(32, 3, pixel) && pixel == ExTheme::get().accent);
    assert(window.canvas->gc.getPixel(95, 63, pixel) && pixel == 0xff203040U);
    doc.unload();
    window.destroy();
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
        assert(canvas.gc.getPixel(x, y, color));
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
    ExglCtx measure;
    measure.font = exglFontFace();
    measure.fontSize = 15.;
    assert(layout.shape(&measure, "A\tB", 32.));
    assert(layout.xAt(2) == 32. && layout.width() > 32. && layout.byteAt(32.) == 2);
    struct Field : ExTextField { using ExBasic::uiInit; };
    Field field;
    field.uiInit(nullptr);
    field.setText("ABC");
    field.setBg(0xff000000U);
    field.setFg(0xffffffffU);
    field.setRadius(0);
    assert(canvas.gc.fill(0xff000000U));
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
    testWidgets();
    testXml();
    exglFreeFonts();
    std::puts("EXGL widgets, text, surfaces and drawing callbacks passed");
}
