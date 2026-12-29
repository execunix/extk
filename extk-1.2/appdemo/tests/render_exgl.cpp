/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exglapi.h>
#include <excanvas.h>
#include <exglfont.h>
#include <algorithm>
#include <cmath>
#include <cassert>
#include <cstdio>
#include <cstring>

static uint32 scale(uint32 pixel, unsigned opacity) {
    uint32 result = 0;
    for (unsigned shift = 0; shift < 32; shift += 8)
        result |= ((((pixel >> shift) & 255) * opacity + 127) / 255) << shift;
    return result;
}

// Exercise the public graphics API without a window or a native Cairo adapter.
static void testGraphics()
{
    constexpr uint32 pad = 0xff123456;
    uint32 pixels[8][12];
    for (auto& row : pixels) std::fill_n(row, 12, pad);
    auto* image = exgl_image_surface_create_for_data(reinterpret_cast<uint8*>(pixels),
            EXGL_FORMAT_ARGB32, 10, 8, sizeof(pixels[0]));
    assert(image && exgl_surface_status(image) == EXGL_STATUS_SUCCESS);
    exgl_t* c = exgl_create(image);
    assert(exgl_get_target(c) == image);
    exgl_surface_destroy(image); // the context retains the target
    assert(exgl_image_surface_get_width(exgl_get_target(c)) == 10);
    assert(exgl_image_surface_get_height(exgl_get_target(c)) == 8);
    assert(exgl_image_surface_get_stride(exgl_get_target(c)) == 48);
    exgl_set_source_rgb(c, 1, 0, 0);
    exgl_save(c);
    exgl_translate(c, 1, 1);
    exgl_scale(c, 2, 2);
    exgl_rectangle(c, 0, 0, 3, 2);
    exgl_clip(c);
    double x, y, right, bottom;
    exgl_clip_extents(c, &x, &y, &right, &bottom);
    assert(x == 0 && y == 0 && right == 3 && bottom == 2);
    exgl_set_operator(c, EXGL_OPERATOR_CLEAR);
    exgl_paint(c);
    exgl_restore(c);
    assert(pixels[0][0] == pad && pixels[1][1] == 0 && pixels[4][6] == 0 && pixels[5][7] == pad);
    exgl_rectangle(c, 0, 0, 10, 8);
    exgl_rectangle(c, 2, 2, 4, 2);
    exgl_set_fill_rule(c, EXGL_FILL_RULE_EVEN_ODD);
    exgl_fill_preserve(c);
    assert(pixels[0][0] == 0xffff0000 && pixels[2][2] == 0 && pixels[3][6] == 0xffff0000);
    exgl_set_operator(c, EXGL_OPERATOR_SOURCE);
    exgl_set_source_rgba(c, 0, 1, 0, .5);
    exgl_fill(c);
    assert(pixels[0][0] == 0x80008000);
    exgl_move_to(c, 0., 0.);
    exgl_rel_line_to(c, 9., 0.);
    exgl_rel_line_to(c, 0., 2.);
    exgl_line_to(c, 2., 2.);
    exgl_line_to(c, 2., 6.);
    exgl_line_to(c, 9., 6.);
    exgl_line_to(c, 9., 8.);
    exgl_line_to(c, 0., 8.);
    exgl_close_path(c);
    exgl_set_source_rgb(c, 0, 0, 1);
    exgl_fill(c);
    assert(pixels[3][1] == 0xff0000ff && pixels[3][2] == 0);
    exgl_save(c);
    exgl_rotate(c, 1.5707963267948966);
    exgl_move_to(c, 1., 0.);
    exgl_curve_to(c, 2., -2., 3., -4., 4., -6.);
    exgl_get_current_point(c, &x, &y);
    assert(std::abs(x-4) < 1.e-8 && std::abs(y+6) < 1.e-8);
    exgl_restore(c);
    exgl_stroke_preserve(c);
    assert(exgl_has_current_point(c));
    exgl_new_path(c);
    auto* pattern = exgl_pattern_create_linear(.5, 0, 8.5, 0);
    exgl_pattern_add_color_stop_rgb(pattern, 1, 0, 0, 1);
    exgl_pattern_add_color_stop_rgb(pattern, 0, 1, 0, 0);
    exgl_pattern_add_color_stop_rgb(pattern, .5, 0, 1, 0);
    exgl_set_source(c, pattern);
    exgl_pattern_destroy(pattern);
    exgl_paint(c);
    assert(pixels[1][0] == 0xffff0000 && pixels[1][8] == 0xff0000ff);
    assert((pixels[1][4] & 0xff00) >= 0xfe00);
    auto* source = exgl_image_surface_create(EXGL_FORMAT_ARGB32, 2, 1);
    assert(source && source->setPixel(0, 0, 0xffffffff));
    exgl_scale(c, 2, 2);
    exgl_set_source_surface(c, source, 1, 0);
    exgl_surface_destroy(source);
    exgl_save(c);
    exgl_set_source_rgb(c, 0, 0, 0);
    exgl_restore(c);
    exgl_paint(c);
    assert(pixels[1][2] == 0xffffffff && pixels[1][3] == 0xffffffff && !pixels[1][4]);
    for (auto& row : pixels) assert(row[10] == pad && row[11] == pad);
    assert(exgl_status(c) == EXGL_STATUS_SUCCESS);
    exgl_restore(c);
    assert(exgl_status(c) == EXGL_STATUS_INVALID_RESTORE);
    exgl_destroy(c);
    exgl_matrix_t matrix{1, 0, 0, 0, 1, 0};
    assert(exgl_matrix_invert(&matrix) == EXGL_STATUS_INVALID_MATRIX);
}

// Use a deterministic A8 mask so coverage tests do not depend on the font pack.
static void testTextAndClip()
{
    ExCanvas canvas;
    assert(canvas.init(12, 4));
    auto* pixels = reinterpret_cast<uint32*>(canvas.gc.bits);
    ExglFontFace face{};
    face.metrics = [](ExglFontFace*, double size, exgl_font_extents_t* fe) noexcept {
        fe->height = size;
    };
    face.glyph = [](ExglFontFace*, double, uint32, bool, ExglGlyph& g) noexcept {
        static const uint8 mask[] = {255, 128, 0};
        g = {0, 0, 3, 1, 3., mask};
        return true;
    };
    Exgl draw(&canvas, nullptr);
    auto* c = draw.cr();
    draw.set_font(&face, 12.);
    exgl_save(c);
    draw.set_font(&face, 18.);
    exgl_restore(c);
    assert(draw.text_align("x", ExglRect(0, 0, 10, 20), Exgl::Top).y == 12.);
    for (int i = 0; i < 100; ++i) {
        exgl_move_to(c, 1, 0);
        exgl_show_text(c, "x");
    }
    double x, y;
    exgl_get_current_point(c, &x, &y);
    assert(x == 4. && y == 0. && exgl_status(c) == EXGL_STATUS_SUCCESS);
    exgl_save(c);
    exgl_rectangle(c, 5, 1, 3, 1);
    exgl_clip(c);
    exgl_set_source_rgb(c, 1, 0, 0);
    exgl_paint(c);
    assert(exgl_status(c) == EXGL_STATUS_SUCCESS && pixels[17] == 0xffff0000 && !pixels[16]);
    exgl_restore(c);
    assert(canvas.gc.fill(0xffffffff));
    exgl_set_operator(c, EXGL_OPERATOR_CLEAR);
    exglText(c, "x", 0, 0);
    assert(!pixels[0] && pixels[1] == 0x7f7f7f7f && pixels[2] == 0xffffffff);
    exgl_set_operator(c, EXGL_OPERATOR_SOURCE);
    exgl_set_source_rgba(c, 1, 0, 0, .5);
    exglText(c, "x", 3, 0);
    assert(pixels[3] == 0x80800000 && pixels[4] == 0xbfbf7f7f && pixels[5] == 0xffffffff);
    auto* gradient = draw.linear(0., 1., 3., 1.);
    exgl_pattern_add_color_stop_rgb(gradient, 0., 0., 1., 0.);
    exgl_pattern_add_color_stop_rgb(gradient, 1., 0., 1., 0.);
    exgl_set_source(c, gradient);
    exglText(c, "x", 0, 1);
    assert(pixels[12] == 0xff00ff00 && pixels[13] == 0xff7fff7f);
}

static void testRectanglesAndImages()
{
    ExCanvas source, canvas;
    assert(source.init(2, 1) && canvas.init(6, 3));
    auto* pixels = reinterpret_cast<uint32*>(canvas.gc.bits);
    Exgl draw(&canvas, nullptr);
    auto* c = draw.cr();
    const ExglColor red(1., 0., 0.);
    for (const auto op : {EXGL_OPERATOR_OVER, EXGL_OPERATOR_SOURCE}) {
        exgl_set_operator(c, op);
        assert(canvas.gc.fill(0));
        exgl_rectangle(c, 0., 0., 1., 1.);
        draw.fill_rect_rgba(2., 0., 1., 1., red);
        assert(pixels[0] == 0xffff0000 && !pixels[1] && pixels[2] == pixels[0]);
        assert(!exgl_has_current_point(c));
        draw.fill_rect_rgba(.5, 1., 1., 1., red);
        exgl_rectangle(c, .5, 2., 1., 1.);
        exgl_fill(c);
        assert(pixels[6] == 0x80800000 && pixels[7] == pixels[6]);
        assert(pixels[12] == pixels[6] && pixels[13] == pixels[7]);
        draw.fill_rect_rgba(4.25, .25, .5, .5, red);
        assert(pixels[4] == 0x40400000);
    }
    exgl_set_antialias(c, EXGL_ANTIALIAS_NONE);
    draw.fill_rect_rgba(3.5, 1., 1., 1., red);
    assert(pixels[9] == 0xffff0000 && !pixels[10]);
    assert(source.gc.setPixel(0, 0, 0xffff0000) && source.gc.setPixel(1, 0, 0xff0000ff));
    for (const double offset : {-.5, .25, .5, 1.75}) {
        uint32 reference[18];
        exgl_set_source_surface(c, &source.gc, offset, .5);
        assert(canvas.gc.fill(0));
        exgl_set_operator(c, EXGL_OPERATOR_OVER);
        exgl_paint(c);
        std::copy_n(pixels, 18, reference);
        if (offset == .5) {
            assert(reference[6] == 0x7f7f0000 && reference[7] == 0xff80007f && reference[8] == 0x80000080);
        }
        assert(canvas.gc.fill(0xffffffff));
        exgl_set_operator(c, EXGL_OPERATOR_SOURCE);
        exgl_paint(c);
        assert(std::equal(pixels, pixels+18, reference));
        assert(canvas.gc.fill(0));
        exgl_rectangle(c, 0., 0., 6., 3.);
        exgl_fill(c);
        assert(std::equal(pixels, pixels+18, reference));
    }
}

static void testStrokeCoverage()
{
    constexpr int width = 600, height = 16;
    ExCanvas canvas;
    assert(canvas.init(width, height));
    auto* pixels = reinterpret_cast<uint32*>(canvas.gc.bits);
    Exgl draw(&canvas, nullptr);
    auto* c = draw.cr();
    exgl_set_source_rgba(c, 1., 0., 0., .5);
    exgl_set_line_width(c, 4.);
    exgl_move_to(c, 2, 8);
    exgl_line_to(c, 256, 8);
    exgl_line_to(c, 598, 8);
    exgl_stroke(c);
    for (int x = 2; x < 598; ++x) assert(pixels[width*8+x] == 0x80800000);
    assert(!pixels[width*8+1] && !pixels[width*8+598]);
    assert(canvas.gc.fill(0));
    exgl_move_to(c, 2, 4);
    exgl_line_to(c, 598, 4);
    exgl_line_to(c, 598, 12);
    exgl_move_to(c, 256, 0);
    exgl_line_to(c, 256, 16);
    exgl_stroke_preserve(c);
    assert(exgl_has_current_point(c));
    for (int x = 2; x < 598; ++x) assert(pixels[width*4+x] == 0x80800000);
    for (int i = 0; i < width*height; ++i) assert((pixels[i] >> 24) <= 128);
    exgl_new_path(c);
    assert(canvas.gc.fill(0));
    exgl_set_line_width(c, 2.);
    exgl_move_to(c, 0., 0.);
    exgl_line_to(c, 600., 16.);
    exgl_move_to(c, 600., 16.);
    exgl_line_to(c, 0., 0.);
    exgl_stroke(c);
    for (int y = 0; y < height; ++y) {
        const int x = int((y+.5)*width/height);
        assert(pixels[y*width+x] == 0x80800000);
        assert(!pixels[y*width+(x+150)%width]);
    }
    // An off-canvas stroke must not change which edge pixels the first line covers.
    exgl_set_antialias(c, EXGL_ANTIALIAS_NONE);
    exgl_set_line_width(c, 1.);
    for (const auto cap : {EXGL_LINE_CAP_BUTT, EXGL_LINE_CAP_SQUARE}) {
        exgl_set_line_cap(c, cap);
        for (const bool vertical : {false, true}) {
            for (const bool reverse : {false, true}) {
                uint32 reference[width * height];
                for (const bool grouped : {false, true}) {
                    assert(canvas.gc.fill(0));
                    const double a = reverse ? 14.5 : 2.5;
                    const double b = reverse ? 2.5 : 14.5;
                    exgl_move_to(c, vertical ? 4. : a, vertical ? a : 4.);
                    exgl_line_to(c, vertical ? 4. : b, vertical ? b : 4.);
                    if (grouped) {
                        exgl_move_to(c, 2., 24.);
                        exgl_line_to(c, 14., 24.);
                    }
                    exgl_stroke(c);
                    if (grouped) assert(std::equal(pixels, pixels + width * height, reference));
                    else std::copy_n(pixels, width * height, reference);
                }
            }
        }
    }
    assert(exgl_status(c) == EXGL_STATUS_SUCCESS);
}

int main(int argc, char** argv) {
    testTextAndClip();
    testRectanglesAndImages();
    testStrokeCoverage();
    testGraphics();
    assert(argc == 2);
    assert(!exglLoadFonts("/dev/null"));
    assert(exglLoadFonts(argv[1]));
    assert(!exglLoadFonts(argv[1]) && exglFontBytes() > 0);
    Exgl::Face face{};
    assert(face.load("", "font/NanumGothic.ttf"));
    exgl_text_extents_t missing, fallback;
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
            Exgl cr(&target, &clip);
            exgl_set_source_surface(cr, src.gc.crs, 10, 20);
            exgl_paint_with_alpha(cr, opacity/255.);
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
                Exgl draw(&target, &part);
                exgl_set_source_surface(draw, src.gc.crs, 10.5+offset, 20);
                exgl_paint_with_alpha(draw, .75);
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
    Exgl cr(&target, &clip);
    exgl_set_operator(cr, EXGL_OPERATOR_CLEAR);
    exgl_paint(cr);
    assert(q[0] == 0 && q[20] == bg && q[30] == 0 && q[31] == bg);
    std::fill_n(q, 37*4, 0xffffffffU);
    exgl_paint_with_alpha(cr, 0.);
    assert(q[0] == 0xffffffffU);
    exgl_paint_with_alpha(cr, .5);
    assert(q[0] == 0x7f7f7f7fU && q[20] == 0xffffffffU);
    exgl_set_operator(cr, EXGL_OPERATOR_OVER);
    auto* gradient = cr.linear(10., 20., 12., 20.);
    exgl_pattern_add_color_stop_rgb(gradient, 0., 1., 0., 0.);
    exgl_pattern_add_color_stop_rgb(gradient, 1., 0., 0., 1.);
    exgl_set_source(cr, gradient);
    exgl_paint(cr);
    assert(q[0] == 0xffbf0040U && q[1] == 0xff4000bfU && q[20] == 0xffffffffU);
    exgl_set_operator(cr, EXGL_OPERATOR_CLEAR);
    exgl_paint(cr);
    exgl_move_to(cr, 10., 20.);
    for (int i = 0; i < exgl_t::PathCapacity; ++i) exgl_line_to(cr, 10.+i, 21.);
    assert(exgl_status(cr) == EXGL_STATUS_INVALID_PATH_DATA);
    exgl_stroke(cr);
    assert(exgl_status(cr) == EXGL_STATUS_SUCCESS && q[0] == 0);
    face.destroy();
    exglFreeFonts();
    assert(!exglFontBytes() && !ExRegion::poolFailed());
    puts("EXGL alpha x 256, stride, origin, half-pixel edges, damage, clear, resize, path and font checks passed");
}
