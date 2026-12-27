/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <extk.h>
#include <exglblend.h>
#undef NDEBUG
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

namespace {
struct List : EtListView {
    ExWidget& row(int i) { return rows[i]; }
};

void testFill() {
    std::array<uint32, 84> pixels{};
    for (int start = 1; start <= 4; ++start) {
        for (int count = 0; count <= 70; ++count) {
            pixels.fill(0U);
            ExGlBlend::solid(pixels.data() + start, count, 0xffabcdefU);
            for (int i = 0; i < 84; ++i) {
                const bool inside = i >= start && i < start + count;
                assert(pixels[i] == (inside ? 0xffabcdefU : 0U));
            }
        }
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
    EtButton button;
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
    testFill();
    testWidgets();
    exglFreeFonts();
    std::puts("EXGL button, list, clipping and fill passed");
}
