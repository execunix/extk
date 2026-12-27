/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <excanvas.h>
#include <exglfont.h>
#include <cassert>
#include <cstdio>
#include <cstring>

static uint32 scale(uint32 pixel, unsigned opacity) {
    uint32 result = 0;
    for (unsigned shift = 0; shift < 32; shift += 8)
        result |= ((((pixel >> shift) & 255) * opacity + 127) / 255) << shift;
    return result;
}

int main(int argc, char** argv) {
    assert(argc == 2);
    assert(!exglLoadFonts("/dev/null"));
    assert(exglLoadFonts(argv[1]));
    assert(!exglLoadFonts(argv[1]) && exglFontBytes() > 0);
    ExCairo::Face face{};
    assert(face.load("", "font/NanumGothic.ttf"));
    cr_text_extents_t missing, fallback;
    exglTextExtents(face.crf, 12., u8"\u2603", &missing);
    exglTextExtents(face.crf, 12., "?", &fallback);
    assert(!std::memcmp(&missing, &fallback, sizeof(missing)));

    ExCanvas src, target;
    assert(src.init(31, 4) && target.init(37, 4));
    target.origin.set(10, 20);
    auto* const p = reinterpret_cast<uint32*>(src.gc.bits);
    auto* const q = reinterpret_cast<uint32*>(target.gc.bits);
    assert(!target.resize(38, 4) && !target.resize(10, 5));
    assert(!target.resize(0, 0) && target.resize(31, 4));
    assert(target.gc.bits == reinterpret_cast<uint8*>(q) && target.gc.bpl == 37*4);
    ExRegion clip(ExBox(9, 19, 29, 23));
    clip.combine(ExBox(31, 19, 45, 23));
    constexpr uint32 bg = 0xff5379af;
    for (int solid = 0; solid < 2; ++solid) {
        for (unsigned i = 0; i < 124; ++i)
            p[i] = scale(0xff000000U | (i*0x2e71U), solid ? 255 : (i*73U)%256);
        if (solid) exglMarkReadOnly(src.gc);
        for (unsigned opacity = 0; opacity <= 255; ++opacity) {
            std::fill_n(q, 37*4, bg);
            ExCairo cr(&target, &clip);
            cr_set_source_surface(cr, src.gc.crs, 10, 20);
            cr_paint_with_alpha(cr, opacity/255.);
            for (int y = 0; y < 4; ++y) {
                for (int x = 0; x < 37; ++x) {
                    uint32 want = bg;
                    if (y < 3 && x < 31 && (x < 19 || x >= 21)) {
                        const auto s = scale(p[31*y+x], opacity);
                        want = s + scale(bg, 255 - (s >> 24));
                    }
                    assert(q[37*y+x] == want);
                }
            }
        }
        // Cover both transparent endpoints, narrow clips, and the vector tail.
        for (int offset : {-1, 0}) {
            for (int w : {1, 31}) {
                std::fill_n(q, 37*4, bg);
                const int left = w == 1 && offset ? 30 : 0;
                ExRegion part(ExBox(10+left, 20, 10+left+w, 24));
                ExCairo draw(&target, &part);
                cr_set_source_surface(draw, src.gc.crs, 10.5+offset, 20);
                cr_paint_with_alpha(draw, .75);
                for (int y = 0; y < 4; ++y) {
                    for (int x = 0; x < 37; ++x) {
                        uint32 want = bg;
                        if (x >= left && x < left+w) {
                            const int i = x-offset;
                            const uint32 a = i > 0 ? p[31*y+i-1] : 0;
                            const uint32 b = i < 31 ? p[31*y+i] : 0;
                            const uint32 s = scale(scale(a, 128)+scale(b, 127), 191);
                            want = s + scale(bg, 255-(s >> 24));
                        }
                        assert(q[37*y+x] == want);
                    }
                }
            }
        }
    }
    std::fill_n(q, 37*4, bg);
    ExCairo cr(&target, &clip);
    cr_set_operator(cr, CR_OPERATOR_CLEAR);
    cr_paint(cr);
    assert(q[0] == 0 && q[20] == bg && q[30] == 0 && q[31] == bg);
    std::fill_n(q, 37*4, 0xffffffffU);
    cr_paint_with_alpha(cr, 0.);
    assert(q[0] == 0xffffffffU);
    cr_paint_with_alpha(cr, .5);
    assert(q[0] == 0x7f7f7f7fU && q[20] == 0xffffffffU);
    cr_set_operator(cr, CR_OPERATOR_OVER);
    auto* gradient = cr.linear(10., 20., 12., 20.);
    cr_pattern_add_color_stop_rgb(gradient, 0., 1., 0., 0.);
    cr_pattern_add_color_stop_rgb(gradient, 1., 0., 0., 1.);
    cr_set_source(cr, gradient);
    cr_paint(cr);
    assert(q[0] == 0xffbf0040U && q[1] == 0xff4000bfU && q[20] == 0xffffffffU);
    cr_set_operator(cr, CR_OPERATOR_CLEAR);
    cr_paint(cr);
    cr_move_to(cr, 10., 20.);
    for (int i = 0; i < cr_t::PathCapacity; ++i) cr_line_to(cr, 10.+i, 21.);
    assert(cr_status(cr) == CR_STATUS_INVALID_PATH_DATA);
    cr_stroke(cr);
    assert(cr_status(cr) == CR_STATUS_SUCCESS && q[0] == 0);
    face.destroy();
    exglFreeFonts();
    assert(!exglFontBytes() && !exglRegionFailed());
    puts("EXGL alpha x 256, stride, origin, half-pixel edges, damage, clear, resize, path and font checks passed");
}
