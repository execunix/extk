/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extextlayout.h>
#include <exhanshape.h>
#include <exglfont.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <extextfield.h>
#include <exlabel_p.h>
#include <explat.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <limits>

namespace {

const std::string decomposed = u8"\u1112\u1161\u11AB"; // 한
const std::string emoji = u8"👩\u200D💻";

static void testHanShapeRtl() {
    FT_Library library = nullptr;
    assert(!FT_Init_FreeType(&library));
    const auto dir = ExPath::join(ExPath::dirName(__FILE__), "../../../appdemo/res/font");
    const auto open = [&](const char* file) {
        FT_Face face = nullptr;
        assert(!FT_New_Face(library, ExPath::join(dir, file).c_str(), 0, &face));
        return face;
    };
    const auto primary = open("NanumMyeongjo.ttf");
    const auto second = open("NanumGothic.ttf");
    const auto third = open("NanumBarunGothic.ttf");
    const auto serif = ExHanShape::load(primary);
    const auto gothic = ExHanShape::load(second);
    const auto barun = ExHanShape::load(third);
    assert(serif && gothic && barun);

    std::vector<ExHanShape::Glyph> glyphs;
    std::vector<double> positions;
    const auto shape = [&](const ExHanShape& face, std::string_view text, double cell = 0.,
                           ExHanShape::Font fallback = {}, const std::vector<ExHanShape::Font>* extra = nullptr) {
        const auto offsets = exGraphemeBoundaries(text);
        assert(ExHanShape::layout({&face, nullptr, nullptr, nullptr}, fallback, text, offsets, 24., 24., 0., cell,
                                  glyphs, positions, true, extra));
        assert(positions.size() == offsets.size());
        assert(std::is_sorted(positions.begin(), positions.end()));
    };
    // Preserve logical carets, mirror the bracket and select two fallback faces.
    const std::vector<ExHanShape::Font> extra{{barun.get(), nullptr, nullptr, nullptr}};
    shape(*serif, u8"(\u00A2\u2047", 16., {gothic.get(), nullptr, nullptr, nullptr}, &extra);
    assert(glyphs.size() == 3 && positions == std::vector<double>({0., 16., 32., 48.}));
    assert(glyphs[0].id == FT_Get_Char_Index(primary, ')') && glyphs[0].fallback == 0);
    assert(glyphs[1].id == FT_Get_Char_Index(second, 0x00A2) && glyphs[1].fallback == 1);
    assert(glyphs[2].id == FT_Get_Char_Index(third, 0x2047) && glyphs[2].fallback == 2);
    assert(glyphs[0].x == 32. && glyphs[1].x == 16. && glyphs[2].x == 0.);
    assert(glyphs[0].cluster == 0 && glyphs[1].cluster == 1 && glyphs[2].cluster == 2);
    shape(*serif, u8"\u2067A\u2069", 16.);
    assert(glyphs.size() == 1 && positions == std::vector<double>({0., 0., 16., 16.}));

    // The bundled fonts have no Hebrew or Arabic glyphs.
    FT_Face rtl = nullptr;
    if (!FT_New_Face(library, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 0, &rtl)) {
        const auto font = ExHanShape::load(rtl);
        assert(font);
        shape(*font, u8"\u05D0\u05B8\u05D1");
        assert(glyphs.size() == 3 && positions.size() == 3 && glyphs[0].x > glyphs[2].x);
        assert(glyphs[0].cluster == 0 && glyphs[1].cluster == 0 && glyphs[2].cluster == 1);
        shape(*font, u8"\u0628\u064E\u0628\u0628");
        assert(glyphs.size() == 4 && positions.size() == 4);
        assert(glyphs[0].id == FT_Get_Char_Index(rtl, 0xFE91)); // initial
        assert(glyphs[2].id == FT_Get_Char_Index(rtl, 0xFE92)); // medial
        assert(glyphs[3].id == FT_Get_Char_Index(rtl, 0xFE90)); // final
        shape(*font, u8"\u0644\u0627");
        assert(glyphs.size() == 1 && glyphs[0].id == FT_Get_Char_Index(rtl, 0xFEFB));
        assert(glyphs[0].cluster == 0);
        assert(positions[1] > 0. && positions[1] < positions[2]);
        shape(*font, u8"\u0628\u200C\u0628");
        assert(glyphs.size() == 2 && glyphs[0].id == FT_Get_Char_Index(rtl, 0x0628));
        assert(glyphs[1].id == glyphs[0].id);
        FT_Done_Face(rtl);
    }
    FT_Done_Face(third);
    FT_Done_Face(second);
    FT_Done_Face(primary);
    FT_Done_FreeType(library);
}

void testBlock(ExglFontFace* gff) {
    using Block = ExTextLayout::Block;
    ExglCtx gc;
    gc.font = gff;
    gc.fontSize = 16.;
    const auto fe = gc.fontExtents();
    ExTextLayout single;
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto inf = std::numeric_limits<double>::infinity();
    for (const double size : {0., -1., 4097., nan, inf}) {
        gc.fontSize = size;
        assert(!single.shape(&gc, "A") && single.width() == 0.);
    }
    gc.fontSize = 16.;
    assert(!single.shape(&gc, "A\tB", nan));
    assert(!single.shape(&gc, "A", 0., inf) && single.xAfter(2) == 0.);
    assert(single.shape(&gc, decomposed) && single.xAt(3) == 0. && single.xAfter(3) == single.width());

    Block block;
    Block::Options opt;
    opt.cellWidth = 10.;
    opt.lineGap = 2.;
    opt.paragraphGap = 5.;
    const ExglRect box(7, 4, 50, 200);
    assert(block.layout(&gc, "aa bbb", box, opt));
    assert(block.lineCount() == 2 && block.width() == 30.);
    assert(block.line(0).start == 0 && block.line(0).end == 3 && block.line(1).start == 3);
    assert(block.lineAt({3, true}) == 0 && block.lineAt({3, false}) == 1);
    assert(block.hitTest(37., 5.).trailing && block.hitTest(37., 5.).byte == 3);
    assert(block.caretRect({3, true}).x == 37. && block.caretRect({3, false}).x == 7.);
    assert(!block.moveVisual({3, true}, 1).trailing);
    assert(block.selectionRects(2, 5).size() == 2);
    const auto* cached = &block.line(0);
    assert(block.layout(&gc, "aa bbb", box, opt) && &block.line(0) == cached);

    assert(block.layout(&gc, "AA BB", ExglRect(0, 0, 20, 80), opt));
    assert(block.lineCount() == 2 && block.line(0).end == 2 && block.line(1).start == 3);
    assert(block.selectionRects(2, 3).size() == 1);
    const auto mixed = u8"A\r\n\nB\u2028C\u2029";
    for (uint32 h : {ExglText::Left, ExglText::Center, ExglText::Right}) {
        for (uint32 v : {ExglText::Top, ExglText::VCenter, ExglText::Bottom}) {
            opt.align = h | v;
            assert(block.layout(&gc, mixed, box, opt) && block.lineCount() == 5);
            const double height = 5. * fe.height + 4. * 2. + 3. * 5.;
            assert(block.height() == height);
            const double first = v == ExglText::Top ? box.y : box.y + (box.h - height) * (v == ExglText::Bottom ? 1. : .5);
            assert(block.line(0).x == (h == ExglText::Left ? 7. : h == ExglText::Right ? 47. : 27.));
            assert(block.line(0).baseline == first + fe.height - fe.descent);
            assert(block.line(0).end == 1 && block.line(0).next == 3);
            assert(block.line(1).start == 3 && block.line(1).end == 3);
            assert(block.line(3).y - block.line(2).y == fe.height + 2.);
            assert(block.line(4).y + block.line(4).height == first + height);
            assert(block.line(4).start == std::string_view(mixed).size());
        }
    }
    opt.align = ExglText::Top | ExglText::Left;
    assert(block.layout(&gc, {}, box, opt) && block.lineCount() == 1 && block.height() == fe.height);
    assert(block.layout(&gc, "abcdefghijk", box, opt) && block.lineCount() == 3);
    assert(block.line(0).end == 5 && block.line(1).end == 10 && block.line(2).end == 11);
    const ExglRect narrow(0, 0, 9, 80);
    assert(block.layout(&gc, decomposed + emoji + "x", narrow, opt));
    assert(block.lineCount() == 3 && block.line(0).end == 9 && block.line(1).end == 20);
    assert(block.caretRect({3, true}).x == 20. && block.caretRect({3, false}).x == 0.);
    assert(block.layout(&gc, u8"A\u00a0B", narrow, opt) && block.lineCount() == 1);
    opt.firstLineIndent = 10.;
    assert(block.layout(&gc, "abcde\nA", box, opt));
    assert(block.line(0).end == 4 && block.line(0).x == 17.);
    assert(block.line(1).x == 7. && block.line(2).x == 17.);
    opt.firstLineIndent = 0.;
    opt.tabWidth = 40.;
    assert(block.layout(&gc, "A\tBC", box, opt));
    assert(block.caretRect({2, true}).x == 47.);
    assert(block.line(0).end == 2 && block.line(1).width == 20.);
    assert(block.layout(&gc, u8"\u05d0\t", ExglRect(0, 0, 40, 80), opt));
    assert(block.lineCount() == 2 && block.width() == 40.);
    opt.wrap = Block::Wrap::NoWrap;
    assert(block.layout(&gc, "A\tBC", box, opt) && block.lineCount() == 1 && block.width() == 60.);
    const auto sample = "A" + decomposed + u8"\te\u0301B";
    assert(single.shape(&gc, sample, opt.tabWidth, opt.cellWidth));
    assert(block.layout(&gc, sample, box, opt) && block.width() == single.width());
    for (size_t byte = 0; byte <= sample.size() + 1; ++byte) {
        assert(block.caretRect({byte, false}).x == box.x + single.xAt(byte));
        assert(block.caretRect({byte, true}).x == box.x + single.xAfter(byte));
    }
    for (double x = -5.; x <= single.width() + 5.; x += 5.)
        assert(block.hitTest(box.x + x, box.y).byte == single.byteAt(x));

    const auto hebrew = u8"\u05d0\u05d1\u05d2";
    assert(block.layout(&gc, hebrew, box, opt));
    assert(block.line(0).rtl && block.caretRect({0}).x == 37.);
    assert(block.hitTest(7., 5.).byte == 6 && block.moveVisual({0}, -1).byte == 2);
    assert(block.moveVisual({4}, 1).byte == 2);
    assert(block.layout(&gc, u8"A \u05d0\u05d1 12 !", box, opt));
    assert(!block.line(0).rtl && block.caretRect({2, true}).x == 27.);
    assert(block.caretRect({2, false}).x == 77.);
    const auto spans = block.selectionRects(0, 4);
    assert(spans.size() == 2 && spans[0].x == 7. && spans[0].w == 20. && spans[1].x == 67.);
    const auto split = u8"A\u2028\u05d0\u05d1 12 !";
    assert(block.layout(&gc, split, box, opt) && !block.line(1).rtl);
    assert(block.caretRect({std::string_view(split).size()}).x == 77.);
    opt.direction = Block::Direction::Rtl;
    assert(block.layout(&gc, split, box, opt) && block.line(1).rtl);
    opt.direction = Block::Direction::Auto;
    assert(block.layout(&gc, u8"\U0001F600 \u05d0\u05d1 12", box, opt));
    assert(block.line(0).rtl && block.hitTest(7., 5.).byte == 10);
    assert(!block.layout(&gc, "\xff", box, opt) && block.lineCount() == 0);
    assert(!block.layout(nullptr, "x", box, opt) && block.width() == 0.);
    opt.lineGap = nan;
    assert(!block.layout(&gc, "x", box, opt) && block.height() == 0.);
}

void testBoundaries() {
    const std::string text = "x" + decomposed + "\r\ne\u0301" + emoji;
    const std::vector<size_t> expected{0, 1, 10, 12, 15, text.size()};
    assert(exGraphemeBoundaries(text) == expected);
    for (size_t i = 1; i < expected.size(); ++i) {
        assert(exPrevGrapheme(text, expected[i]) == expected[i - 1]);
        assert(exNextGrapheme(text, expected[i - 1]) == expected[i]);
    }
    assert(exGraphemeBoundaries("ㅎㅏㄴ") == std::vector<size_t>({0, 3, 6, 9}));
    assert(exGraphemeBoundaries({}) == std::vector<size_t>({0}));
    assert(exGraphemeBoundaries("\xC0\x81").empty());
    assert(exPrevGrapheme(text, 0) == 0 && exNextGrapheme(text, text.size()) == text.size());
    assert(exGraphemeCells("한") == 2 && exGraphemeCells(decomposed) == 2);
    assert(exGraphemeCells(u8"\uFFA1") == 2); // Halfwidth Hangul still occupies two editor cells.
    assert(exGraphemeCells("e\u0301") == 1 && exGraphemeCells(emoji) == 2);

    std::string nfc = decomposed;
    assert(exNormalizeNfc(nfc, nfc) && nfc == "한");
    assert(!exNormalizeNfc("\xED\xA0\x80", nfc) && nfc == "한");
    assert(exNormalizeNfc("ㅎㅏㄴ", nfc) && nfc == "ㅎㅏㄴ");
    assert(exNormalizeNfc(emoji + '\0' + decomposed, nfc) && nfc == emoji + '\0' + "한");
    // U+0344 expands even under NFC, so the output can be longer than the input.
    assert(exNormalizeNfc(u8"\u0344", nfc) && nfc == u8"\u0308\u0301");
    assert(exNormalizeNfc({}, nfc) && nfc.empty());
}

void testField() {
    ExTextField field;
    field.setFocused(true);
    field.setText("A" + decomposed + emoji);
    field.backspace();
    assert(field.getText() == "A" + decomposed);
    field.moveCaret(-1);
    field.erase();
    assert(field.getText() == "A");
    field.insert("ㅎㅏㄴ");
    field.backspace();
    assert(field.getText() == "Aㅎㅏ");
    field.setText("A" + decomposed + "B");
    field.moveCaret(-1);
    field.moveCaret(-1, true);
    assert(field.textInput({ExTextInput::Preedit, "가", 3}));
    field.onKeyDown(VK_BACK);
    assert(field.getText() == "A" + decomposed + "B");
    assert(field.textInput({ExTextInput::Cancel, {}}));
    field.insert("나");
    assert(field.getText() == "A나B");
    field.selectAll();
    int commits = 0;
    field.onCommit = [&](const std::string&) { ++commits; return true; };
    assert(field.textInput({ExTextInput::Preedit, "하", 3}));
    assert(field.textInput({ExTextInput::Commit, decomposed}));
    assert(field.getText() == decomposed && commits == 0);
    assert(field.commit() && commits == 1);
    assert(!field.textInput({ExTextInput::Commit, "\xFF"}));
    assert(field.textInput({ExTextInput::Preedit, "글", 3}));
    field.setFocused(false);
    field.backspace();
    assert(field.getText().empty());
    field.setText("\u1161!");
    field.home();
    field.insert("\u1112");
    field.backspace();
    assert(field.getText() == "!");
}

using Pixels = std::array<uint32, 96 * 32>;

void testDirectMasks(ExglFontFace* gff, const std::string& path) {
    FT_Library library = nullptr;
    FT_Face ref = nullptr;
    assert(!FT_Init_FreeType(&library));
    assert(!FT_New_Face(library, path.c_str(), 0, &ref));
    // Compare cold and warm masks, size switches, and oversized bitmaps
    // with FT_Load_Char. Measurement must stay independent of rendering.
    constexpr std::u32string_view sample = U"0123456789 AWi!\u00e9\u00c7\ud55c\uae00";
    for (unsigned px : {13U, 16U, 26U, 160U, 13U}) {
        assert(!FT_Set_Pixel_Sizes(ref, 0, px));
        for (const auto cp : sample) {
            for (bool render : {true, false, true}) {
                assert(!FT_Load_Char(ref, cp, FT_LOAD_NO_BITMAP | (render ? FT_LOAD_RENDER : 0)));
                const auto& slot = *ref->glyph;
                const auto& b = slot.bitmap;
                ExglGlyph g{};
                assert(gff->glyph(gff, px, cp, render, g));
                assert(g.left == slot.bitmap_left && g.top == -slot.bitmap_top && g.advance == slot.advance.x / 64.);
                assert(g.width == int(b.width) && g.height == int(b.rows));
                if (render && g.width && g.height) {
                    assert(g.mask && b.pitch == g.width);
                    assert(std::equal(g.mask, g.mask + g.width * g.height, b.buffer));
                }
            }
        }
    }
    FT_Done_Face(ref);
    FT_Done_FreeType(library);
}

void testLineClip(ExglFontFace* gff) {
    Pixels pixels{};
    auto* surface = ExglSurface::createForData(reinterpret_cast<uint8*>(pixels.data()),
                                                     ExglFormat::Argb32, 96, 32, 96 * 4);
    auto* const gc = ExglCtx::create(surface);
    assert(gc);
    gc->setFontFace(gff);
    gc->setFontSize(16.);
    gc->setSourceRgb(0., 0., 1.);
    gc->rectangle(4., 2., 83., 28.);
    gc->clip();
    gc->translate(207.25, -0.25);
    ExTextLayout line;
    const std::string sample = "A" + decomposed + u8"e\u0301\tB";
    assert(line.shape(gc, sample, 48., 12.));
    line.draw(gc, -205., 21.);
    const auto expected = pixels;
    assert(std::any_of(expected.begin(), expected.end(), [](uint32 pixel) { return pixel != 0; }));
    const std::string padding(384, ' ');
    assert(line.shape(gc, padding + sample + padding, 48., 12.));
    pixels.fill(0);
    line.draw(gc, -205. - line.xAt(padding.size()), 21.);
    assert(pixels == expected);
    assert(line.shape(gc, {}));
    line.draw(gc, 0., 21.);
    assert(pixels == expected && gc->status() == ExglStatus::Ok);
    ExglCtx::destroy(gc);
    ExglSurface::release(surface);
}

void testStyledBlock(ExglFontFace* gff) {
    using Block = ExTextLayout::Block;
    Pixels pixels{};
    auto* surface = ExglSurface::createForData(reinterpret_cast<uint8*>(pixels.data()),
                                                     ExglFormat::Argb32, 96, 32, 96 * 4);
    auto* const gc = ExglCtx::create(surface);
    assert(gc);
    gc->setFontFace(gff);
    gc->setFontSize(16.);
    gc->setSourceRgb(0., 0., 1.);
    const ExglRect box(0, 0, 96, 32);
    Block block;
    Block::Options opt;
    opt.wrap = Block::Wrap::NoWrap;
    opt.cellWidth = 12.;
    const auto paint = [&](const std::string& text, size_t tail, double dx) {
        pixels.fill(0);
        assert(block.layout(gc, text, box, opt));
        const auto* row = &block.line(0);
        block.draw(gc, dx, 0., {{tail - 1, tail, 0xffff0000U}, {tail, tail + 1, 0xff00ff00U}});
        assert(gc->color == 0xff0000ffU && &block.line(0) == row);
        return pixels;
    };
    const auto shortLine = paint(u8"A\uD55CB", 1, 0.);
    for (uint32 channel : {0xff0000U, 0xff00U, 0xffU}) {
        assert(std::any_of(pixels.begin(), pixels.end(), [channel](uint32 c) { return (c & channel) != 0; }));
    }
    assert(paint("A" + decomposed + "B", 1, 0.) == shortLine);
    assert(paint(std::string(4000, ' ') + "A" + decomposed + "B", 4001, -48000.) == shortLine);

    // A provider that emits one pixel per character makes the visible
    // glyph count and the ordering of colors in an RTL run observable.
    struct Dots : ExglFontFace {
        int draws = 0;
    } dots;
    dots.metrics = [](ExglFontFace*, double, ExglFontExtents* out) noexcept { *out = {8., 2., 10., 12., 0.}; };
    dots.glyph = [](ExglFontFace* gff, double, uint32 cp, bool render, ExglGlyph& out) noexcept {
        static const uint8 dot = 255;
        if (render) ++static_cast<Dots*>(gff)->draws;
        out = {cp == 'J' ? -119 : 0, -8, 1, 1, cp == 'N' ? -12. : 12., &dot};
        return true;
    };
    gc->setFontFace(&dots);
    // One glyph originates beyond the right edge but reaches pixel 1.
    std::string text(4000, 'A');
    text[2010] = 'J';
    ExTextLayout line;
    assert(line.shape(gc, text));
    pixels.fill(0);
    line.draw(gc, -24000., 8.);
    assert(dots.draws >= 9 && dots.draws < 32);
    assert(pixels[0] == 0xff0000ffU && pixels[1] == pixels[0] && pixels[84] == pixels[0]);
    const auto expected = pixels;
    assert(block.layout(gc, text, box, opt));
    pixels.fill(0);
    block.draw(gc, -24000., 0.);
    assert(pixels == expected);
    gc->save();
    gc->rectangle(200., 100., 2., 2.);
    gc->clip();
    dots.draws = 0;
    line.draw(gc, -24000., 8.);
    assert(!dots.draws);
    gc->restore();
    gc->save();
    gc->scale(.5, 1.);
    pixels.fill(0);
    line.draw(gc, -24000., 8.);
    assert(dots.draws == 4000 && pixels[6] == 0xff0000ffU);
    gc->restore();
    // Non-monotone advances cannot be searched by logical x.
    text[2001] = 'N';
    dots.draws = 0;
    assert(line.shape(gc, text));
    line.draw(gc, -24000., 8.);
    assert(dots.draws == 4000);
    assert(line.shape(gc, {}));
    line.draw(gc, 0., 8.);
    assert(dots.draws == 4000);
    dots.draws = 0;
    std::string rtl;
    for (int i = 0; i < 4000; ++i) rtl += u8"\u05d0";
    assert(block.layout(gc, rtl, box, opt));
    pixels.fill(0);
    block.draw(gc, -24000., 0., {{3996, 3998, 0x80ff0000U}, {3998, 4000, 0xff00ff00U}});
    assert(dots.draws >= 8 && dots.draws < 32);
    assert(pixels[0] == 0xff00ff00U && pixels[12] == 0x80800000U && pixels[24] == 0xff0000ffU);
    assert(gc->color == 0xff0000ffU && gc->status() == ExglStatus::Ok);
    ExglCtx::destroy(gc);
    ExglSurface::release(surface);
}

void testAlignment() {
    const ExglFontExtents fe{13., 3., 18., 20., 0.};
    const ExglTextExtents te{-2., -10., 15., 12., 19., 0.};
    const auto metrics = ExglTextMetrics::from(fe, te);
    const ExglCtx::Rect box(3, 5, 40, 31);
    // Align the ink at x = 3, 15.5 or 28 even with a negative left bearing.
    const uint32 horizontal[] = {ExglText::Left, ExglText::Center, ExglText::Right};
    const uint32 vertical[] = {ExglText::Top, ExglText::VCenter, ExglText::Bottom};
    const double x[] = {5., 17.5, 30.};
    const double y[] = {20., 26.5, 33.};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            const auto pt = ExglText::align(metrics, box, horizontal[i] | vertical[j]);
            assert(pt.x == x[i] && pt.y == y[j]);
        }
    }
    const auto center = ExglText::align(metrics, box);
    assert(center.x == x[1] && center.y == y[1]);
}

void testPositioning(ExglCtx::FontFace* gff) {
    ExglCtx gc;
    gc.font = gff;
    gc.fontSize = 44.;
    ExTextLayout line;
    assert(line.shape(&gc, "A"));
    const auto a = line.width();
    assert(line.shape(&gc, "V"));
    const auto v = line.width();
    assert(line.shape(&gc, "AV"));
    const auto kern = line.width() - a - v;
    assert(kern < -3. && std::abs(line.xAt(1) - (a + kern / 2.)) < .03);
    assert(line.shape(&gc, "AV\tB", 40., 10.));
    assert(line.xAt(1) == 10. && line.xAt(2) == 20. && line.xAt(3) == 40. && line.width() == 50.);
    const ExglCtx::Rect box(10, 0, 100, 50);
    assert(line.align(&gc, box, ExglText::Right).x == 60.);
    const auto fe = gc.fontExtents();
    const auto flags = ExglText::Right | ExglText::Bottom;
    const auto expected = ExglText::align({0., line.width(), fe.height, fe.descent}, box, flags);
    const auto actual = line.align(&gc, box, flags);
    assert(actual.x == expected.x && actual.y == expected.y);
    assert(line.shape(&gc, {}) && line.align(&gc, box, ExglText::Right).x == 110.);

    // The archaic trailing jamo cannot compose with the preceding syllable.
    // NFC changes the prefix length but both forms have one caret interval.
    assert(line.shape(&gc, u8"\uac00\u11f9X"));
    const auto syllable = line.xAt(6);
    const auto width = line.width();
    assert(line.shape(&gc, u8"\u1100\u1161\u11f9X"));
    assert(line.xAt(8) == 0. && line.xAt(9) == syllable && line.byteAt(syllable) == 9);
    assert(line.width() == width && line.byteAt(width) == 10);
    assert(line.shape(&gc, u8"A\u0344B"));
    assert(line.byteAt(line.xAt(3)) == 3);
}

void testLabelAlignment(const std::shared_ptr<ExRes>& resources) {
    ExWindow win;
    win.init("alignment", 96, 96);
    win.canvas = new ExCanvas;
    assert(win.canvas->init(&win));
    auto* screen = ExScreen::createIsolated(&win, resources);
    screen->setGeometry(0, 0, 96, 96);
    auto* label = ExLabel::create(screen);
    label->setGeometry(0, 0, 96, 96);
    label->setBg(0xff000000U);
    label->setFg(0xffffffffU);
    label->setFontSize(12);
    const ExHAlign horizontal[] = {ExAlignLeft, ExAlignCenter, ExAlignRight};
    const ExVAlign vertical[] = {ExAlignTop, ExAlignMiddle, ExAlignBottom};
    // The widget enums and ExglText flags use different numeric values.
    for (const bool wrap : {false, true}) {
        label->setWrap(wrap);
        label->setText(wrap ? "A\nA" : "A");
        for (int i = 0; i < 3; ++i) {
            label->setAlign(horizontal[i]);
            for (int j = 0; j < 3; ++j) {
                label->setVAlign(vertical[j]);
                win.render();
                int bands = 0;
                bool previous = false;
                for (int y = 0; y < 96; ++y) {
                    bool ink = false;
                    for (int x = 0; x < 96; ++x) {
                        uint32 pixel = 0;
                        assert(win.canvas->fbo.getPixel(x, y, pixel));
                        if ((pixel & 255U) < 64U) continue;
                        assert(x / 32 == i && y / 32 == j);
                        ink = true;
                    }
                    if (ink && !previous) ++bands;
                    previous = ink;
                }
                assert(bands == (wrap ? 2 : 1));
            }
        }
    }
    win.destroy();
    ExApp::collect();
}

void testCursor(const std::shared_ptr<ExRes>& resources) {
    ExWindow win;
    win.init("text", 160, 60);
    win.canvas = new ExCanvas;
    assert(win.canvas->init(&win));
    auto* screen = ExScreen::createIsolated(&win, resources);
    screen->setGeometry(4, 3, 150, 54);
    auto* field = ExTextField::create(screen);
    field->setGeometry(8, 9, 120, 30);
    assert(win.giveFocus(field) == field);
    assert(field->isFocused());
    const ExRect start = field->textCursorRect();
    assert(start == ExRect(18, 17, 1, 20));
    assert(field->textInput({ExTextInput::Preedit, decomposed, decomposed.size()}));
    const ExRect after = field->textCursorRect();
    assert(after.x > start.x && field->getText().empty());
    win.render();
    assert(field->textInput({ExTextInput::Commit, "한"}));
    assert(field->textCursorRect() == after);
    ExMsg down(None, WM_LBUTTONDOWN);
    down.pt.set(start.x + 1, start.y);
    ExCbInfo press(Ex_CbButPress, 0U, &down);
    field->invokeListener(Ex_CbActivate, &press);
    assert(field->textCursorRect() == start);
    field->insert("A");
    assert(field->getText() == "A한");
    field->setText(std::string(80, 'W'));
    win.render();
    down.pt.x = start.x + 25;
    field->invokeListener(Ex_CbActivate, &press);
    win.render();
    const int32 clicked = field->textCursorRect().x;
    assert(clicked > start.x + 10 && clicked < start.x + 40);
    auto* other = ExTextField::create(screen);
    other->setGeometry(8, 40, 120, 12);
    int commits = 0;
    field->onCommit = [&](const std::string&) { ++commits; return true; };
    field->insert("A");
    assert(win.giveFocus(other) == other);
    assert(!field->isFocused() && other->isFocused() && commits == 1);
    win.render();
    field->setFlags(Ex_ButPressed);
    field->invokeListener(Ex_CbActivate, &press);
    field->setFlags(Ex_ButPressed, 0U);
    field->invokeListener(Ex_CbActivate, press.set(Ex_CbButRelease, 0U));
    field->insert("X");
    assert(field->getText().find('X') < 6); // hit the visible start before focus scrolled to the end
    field->end();
    field->setW(65);
    const auto beforeDraw = field->textCursorRect();
    win.render();
    assert(field->textCursorRect() == beforeDraw);
    assert(beforeDraw.x <= field->getRect().x + 65);
    auto* const list = ExListBox::create(screen);
    list->setGeometry(0, 0, 120, 40);
    list->setItems("a|b|c|d|e");
    list->setItemHeight(20);
    list->setBorderWidth(5);
    list->scrollTo(100);
    assert(list->getScroll() == 70);
    list->setBorderWidth(0);
    assert(list->getScroll() == 60);
    win.render();
    assert(list->getScroll() == 60);
    win.destroy();
    ExApp::collect();
}

void testMultiField(const std::shared_ptr<ExRes>& resources) {
    ExWindow win;
    win.init("multiline", 200, 144);
    win.canvas = new ExCanvas;
    assert(win.canvas->init(&win));
    auto* screen = ExScreen::createIsolated(&win, resources);
    screen->setGeometry(4, 3, 184, 136);
    auto* field = ExTextField::create(screen);
    field->setGeometry(6, 5, 160, 112);
    field->setFontSize(16);
    assert(win.giveFocus(field) == field && !field->isMultiline());
    std::string err;
    for (const bool multi : {false, true}) {
        assert(field->setProp("multiline", multi ? "true" : "false", err));
        assert(field->isMultiline() == multi);
        // The last byte of preedit is inside the newly joined grapheme.
        field->setText(u8"\u1161");
        field->home();
        const auto before = field->textCursorRect();
        assert(field->textInput({ExTextInput::Preedit, u8"\u1112", 3}));
        const auto during = field->textCursorRect();
        assert(during.x > before.x && field->getText() == u8"\u1161");
        win.render();
        assert(field->textInput({ExTextInput::Commit, u8"\u1112"}));
        assert(field->textCursorRect() == during);
    }
    field->setText("A\r\n\r\nBCD\n");
    field->home();
    const auto first = field->textCursorRect();
    field->onKeyDown(VK_DOWN);
    const auto blank = field->textCursorRect();
    assert(blank.x == first.x && blank.y > first.y);
    field->onKeyDown(VK_DOWN);
    assert(field->textCursorRect().y > blank.y);
    field->onKeyDown(VK_END, true);
    win.render();
    field->insert("X");
    assert(field->getText() == "A\r\n\r\nX\n");
    field->onKeyDown(VK_HOME);
    field->backspace();
    assert(field->getText() == "A\r\nX\n");
    field->home();
    field->onKeyDown(VK_DOWN, true);
    field->onKeyDown(VK_RETURN);
    assert(field->getText() == "\nX\n");
    assert(field->textInput({ExTextInput::Preedit, "AB\nC", 4}));
    const auto composed = field->textCursorRect();
    assert(field->textInput({ExTextInput::Cancel, {}}));
    assert(field->textCursorRect().y < composed.y);
    assert(field->textInput({ExTextInput::Commit, "AB\nC"}));
    assert(field->textCursorRect() == composed && field->getText() == "\nAB\nCX\n");

    field->setGeometry(6, 5, 100, 50);
    field->setText(std::string(40, 'W'));
    field->home();
    field->onKeyDown(VK_END);
    assert(field->textCursorRect().y == first.y && field->textCursorRect().x > first.x);
    field->onKeyDown(VK_RIGHT);
    const auto wrapped = field->textCursorRect();
    assert(wrapped.y > first.y && wrapped.x == first.x);
    // A soft break has two caret positions at the same source offset.
    field->onKeyDown(VK_LEFT, true);
    field->onKeyDown(VK_LEFT, true);
    field->onKeyDown(VK_RIGHT);
    assert(field->textCursorRect() == wrapped);
    field->onKeyDown(VK_DOWN);
    assert(field->textCursorRect().y > first.y);
    field->setText("1\n2\n3\n4\n5\n");
    win.render();
    const auto last = field->textCursorRect();
    assert(last.y > first.y && last.bottom() <= field->getRect().bottom());
    // The final empty row is visible after scrolling. Click it in client coordinates.
    ExMsg down(None, WM_LBUTTONDOWN);
    down.pt.set(last.x + 2, last.y + last.h / 2);
    ExCbInfo press(Ex_CbButPress, 0U, &down);
    field->invokeListener(Ex_CbActivate, &press);
    field->invokeListener(Ex_CbActivate, press.set(Ex_CbButRelease, 0U));
    field->insert("Z");
    assert(field->getText() == "1\n2\n3\n4\n5\nZ");
    field->setMultiline(false);
    field->selectAll();
    field->insert("A\nB");
    assert(field->getText() == "A");
    win.destroy();
    ExApp::collect();
}

Pixels render(ExglFontFace* gff, const std::string& text) {
    Pixels pixels{};
    auto* surface = ExglSurface::createForData(reinterpret_cast<uint8*>(pixels.data()),
                                                     ExglFormat::Argb32, 96, 32, 96 * 4);
    auto* const gc = ExglCtx::create(surface);
    assert(gc);
    gc->setFontFace(gff);
    gc->setFontSize(16.);
    ExTextLayout line;
    assert(line.shape(gc, text));
    assert(line.width() > 0. && line.xAt(text.size()) == line.width());
    for (size_t pos : exGraphemeBoundaries(text)) assert(line.byteAt(line.xAt(pos)) == pos);
    line.draw(gc, 2., 20.);
    const double width = line.width();
    gc->setFontSize(32.);
    assert(line.shape(gc, text) && line.width() > width);
    gc->setFontSize(16.);
    assert(line.shape(gc, "ii"));
    const double narrow = line.width();
    assert(line.shape(gc, "Wi") && line.width() > narrow);
    assert(line.shape(gc, std::string(257, 'A')));
    assert(line.shape(gc, text) && line.width() == width);
    assert(ExglCtx::statusOf(gc) == ExglStatus::Ok);
    assert(line.shape(gc, "x" + decomposed + "\t" + emoji, 32., 8.));
    assert(line.xAt(1) == 8. && line.xAt(4) == 8. && line.xAt(10) == 24.);
    assert(line.byteAt(12.) == 1 && line.byteAt(21.) == 10);
    assert(line.xAt(11) == 32. && line.width() == 48.);
    assert(!line.shape(gc, "\xFF") && line.width() == 0. && line.byteAt(5.) == 0);
    assert(ExglCtx::statusOf(gc) == ExglStatus::Ok);
    ExglCtx::destroy(gc);
    ExglSurface::release(surface);
    return pixels;
}

} // namespace

void testTextLayout() {
    testHanShapeRtl();
    testBoundaries();
    testField();
    testAlignment();
    const auto resources = ExRes::makeIsolated();
    std::string err;
    const auto font = ExPath::join(ExPath::dirName(__FILE__), "../../../appdemo/res/font/NanumGothic.ttf");
    assert(resources->loadFont("test", font, err));
    testLabelAlignment(resources);
    testCursor(resources);
    testMultiField(resources);
    auto* face = resources->font("test");
    testDirectMasks(face, font);
    testPositioning(face);
    testBlock(face);
    testStyledBlock(face);
    const auto composed = render(face, "A한B");
    assert(std::any_of(composed.begin(), composed.end(), [](uint32 pixel) { return pixel != 0U; }));
    assert(render(face, "A" + decomposed + "B") == composed);
    const auto serifFile = ExPath::join(ExPath::dirName(font), "NanumMyeongjo.ttf");
    assert(resources->loadFont("serif", serifFile, err));
    auto* serif = resources->font("serif");
    const auto accent = render(face, u8"\u00e9");
    assert(render(serif, u8"e\u0301") == accent);
    resources->setDefaultFont("serif");
    assert(render(serif, u8"\u00e9") != accent);
    resources->setFallbackFonts({"missing", "test"});
    assert(render(serif, u8"\u00e9") == accent);
    resources->setFallbackFonts({});
    assert(render(serif, u8"\u00e9") != accent);
    resources->setDefaultFont("test");
    assert(render(serif, u8"\u00e9") == accent);
    testLineClip(serif);
}
