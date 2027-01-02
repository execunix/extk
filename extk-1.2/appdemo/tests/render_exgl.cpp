/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exgl.h>
#include <type_traits>

// The public EXGL header alone provides stateless text alignment.
static_assert(std::is_empty_v<ExglText> && std::is_trivial_v<ExglText>);
static_assert(noexcept(ExglText::align(ExglTextMetrics{}, ExglRect{})));

#include <excanvas.h>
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
    auto* image = ExglSurface::createForData(reinterpret_cast<uint8*>(pixels),
            ExglFormat::Argb32, 10, 8, sizeof(pixels[0]));
    assert(image && ExglSurface::status(image) == ExglStatus::Ok);
    ExglCtx* const gc = ExglCtx::create(image);
    assert(gc);
    assert(gc->getTarget() == image);
    ExglSurface::release(image); // the context retains the target
    const auto* const target = gc->getTarget();
    assert(target->width == 10 && target->height == 8 && target->bpl == 48);
    gc->setSourceRgb(1, 0, 0);
    gc->save();
    gc->translate(1, 1);
    gc->scale(2, 2);
    gc->rectangle(0, 0, 3, 2);
    gc->clip();
    double x, y, right, bottom;
    gc->clipExtents(x, y, right, bottom);
    assert(x == 0 && y == 0 && right == 3 && bottom == 2);
    gc->setOperator(ExglOperator::Clear);
    gc->paint();
    gc->restore();
    assert(pixels[0][0] == pad && pixels[1][1] == 0 && pixels[4][6] == 0 && pixels[5][7] == pad);
    gc->rectangle(0, 0, 10, 8);
    gc->rectangle(2, 2, 4, 2);
    gc->setFillRule(ExglFillRule::EvenOdd);
    gc->fillPreserve();
    assert(pixels[0][0] == 0xffff0000 && pixels[2][2] == 0 && pixels[3][6] == 0xffff0000);
    gc->setOperator(ExglOperator::Source);
    gc->setSourceRgba(0, 1, 0, .5);
    gc->fill();
    assert(pixels[0][0] == 0x80008000);
    gc->moveTo(0., 0.);
    gc->relLineTo(9., 0.);
    gc->relLineTo(0., 2.);
    gc->lineTo(2., 2.);
    gc->lineTo(2., 6.);
    gc->lineTo(9., 6.);
    gc->lineTo(9., 8.);
    gc->lineTo(0., 8.);
    gc->closePath();
    gc->setSourceRgb(0, 0, 1);
    gc->fill();
    assert(pixels[3][1] == 0xff0000ff && pixels[3][2] == 0);
    gc->save();
    gc->rotate(1.5707963267948966);
    gc->moveTo(1., 0.);
    gc->curveTo(2., -2., 3., -4., 4., -6.);
    gc->getCurrentPoint(x, y);
    assert(std::abs(x-4) < 1.e-8 && std::abs(y+6) < 1.e-8);
    gc->restore();
    gc->strokePreserve();
    assert(gc->hasCurrentPoint());
    gc->newPath();
    ExglPattern pattern(.5, 0, 8.5, 0);
    pattern.addColorStop(1, 0, 0, 1);
    pattern.addColorStop(0, 1, 0, 0);
    pattern.addColorStop(.5, 0, 1, 0);
    gc->setSource(pattern);
    gc->paint();
    assert(pixels[1][0] == 0xffff0000 && pixels[1][8] == 0xff0000ff);
    assert((pixels[1][4] & 0xff00) >= 0xfe00);
    auto* source = ExglSurface::create(ExglFormat::Argb32, 2, 1);
    assert(source && source->setPixel(0, 0, 0xffffffff));
    gc->scale(2, 2);
    gc->setSourceSurface(source, 1, 0);
    ExglSurface::release(source);
    gc->save();
    gc->setSourceRgb(0, 0, 0);
    gc->restore();
    gc->paint();
    assert(pixels[1][2] == 0xffffffff && pixels[1][3] == 0xffffffff && !pixels[1][4]);
    for (auto& row : pixels) assert(row[10] == pad && row[11] == pad);
    assert(gc->status() == ExglStatus::Ok);
    gc->restore();
    assert(gc->status() == ExglStatus::InvalidRestore);
    ExglCtx::destroy(gc);
    ExglMatrix matrix{1, 0, 0, 0, 1, 0};
    assert(!matrix.tryInvert());
}

// Use a deterministic A8 mask so coverage tests do not depend on the font pack.
static void testTextAndClip()
{
    ExCanvas canvas;
    assert(canvas.init(12, 4));
    auto* pixels = reinterpret_cast<uint32*>(canvas.fbo.bits);
    struct CountingFace : ExglFontFace {
        int fontQueries = 0;
        int glyphQueries = 0;
    } face;
    face.metrics = [](ExglFontFace* gff, double size, ExglFontExtents* fe) noexcept {
        ++static_cast<CountingFace*>(gff)->fontQueries;
        fe->height = size;
    };
    face.glyph = [](ExglFontFace* gff, double, uint32, bool render, ExglGlyph& g) noexcept {
        if (!render) ++static_cast<CountingFace*>(gff)->glyphQueries;
        static const uint8 mask[] = {255, 128, 0};
        g = {0, 0, 3, 1, 3., mask};
        return true;
    };
    ExglCtx gl(&canvas, nullptr);
    auto* const gc = gl.gc();
    gl.set_font(&face, 12.);
    gc->save();
    gl.set_font(&face, 18.);
    gc->restore();
    assert(face.fontQueries == 0 && face.glyphQueries == 0);
    const ExglRect box(0, 0, 10, 20);
    const auto cached = gl.textMetrics("x");
    assert(ExglText::align(cached, box, ExglText::Top).y == 12.);
    assert(ExglText::align(cached, box, ExglText::Right).x == 7.);
    assert(face.fontQueries == 1 && face.glyphQueries == 1);
    const ExglRect row(0., -12., 10., 12.);
    const uint32 flags = ExglText::Right | ExglText::Top;
    exDrawText(gl, "x", ExglColor(1., 0., 0., 0.), ExglText::align(cached, row, flags));
    assert(pixels[7] == 0xffff0000 && face.fontQueries == 1 && face.glyphQueries == 1);
    exDrawText(gl, "x", ExglColor(0., 1., 0.), row, flags);
    assert(pixels[7] == 0xff00ff00 && face.fontQueries == 2 && face.glyphQueries == 2);
    assert(!gc->hasCurrentPoint());
    for (int i = 0; i < 100; ++i) {
        gc->moveTo(1, 0);
        gc->showText("x");
    }
    double x, y;
    gc->getCurrentPoint(x, y);
    assert(x == 4. && y == 0. && gc->status() == ExglStatus::Ok);
    gc->save();
    gc->rectangle(5, 1, 3, 1);
    gc->clip();
    gc->setSourceRgb(1, 0, 0);
    gc->paint();
    assert(gc->status() == ExglStatus::Ok && pixels[17] == 0xffff0000 && !pixels[16]);
    gc->restore();
    assert(canvas.fbo.fill(0xffffffff));
    gc->setOperator(ExglOperator::Clear);
    gc->drawText("x", 0, 0);
    assert(!pixels[0] && pixels[1] == 0x7f7f7f7f && pixels[2] == 0xffffffff);
    gc->setOperator(ExglOperator::Source);
    gc->setSourceRgba(1, 0, 0, .5);
    gc->drawText("x", 3, 0);
    assert(pixels[3] == 0x80800000 && pixels[4] == 0xbfbf7f7f && pixels[5] == 0xffffffff);
    ExglPattern gradient(0., 1., 3., 1.);
    gradient.addColorStop(0., 0., 1., 0.);
    gradient.addColorStop(1., 0., 1., 0.);
    gc->setSource(gradient);
    gc->drawText("x", 0, 1);
    assert(pixels[12] == 0xff00ff00 && pixels[13] == 0xff7fff7f);
    gc->moveTo(4., 1.);
    gc->drawText("x", 0., 0.);
    gc->getCurrentPoint(x, y);
    assert(x == 4. && y == 1.);
    constexpr uint8 coverage[] = {255};
    const ExglGlyph glyph{0, 0, 1, 1, 1., coverage};
    gc->blitGlyph(glyph, 5., 1.);
    gc->getCurrentPoint(x, y);
    assert(x == 4. && y == 1. && pixels[17] == 0xff00ff00);
}

static void testPremultipliedMasks()
{
    constexpr uint8 coverage[] = {0, 1, 127, 128, 254, 255};
    const ExglGlyph glyph{0, 0, 6, 1, 6., coverage};
    constexpr uint32 background = 0x90807060U;
    ExCanvas canvas;
    assert(canvas.init(6, 1));
    ExglCtx gl(&canvas, nullptr);
    auto* const pixels = reinterpret_cast<uint32*>(canvas.fbo.bits);
    for (const uint8 alpha : coverage) {
        const double a = alpha / 255.;
        ExglPattern gradient(0., 0., 6., 0.);
        gradient.addColorStop(0., 1., 0., 1., a);
        gradient.addColorStop(1., 1., 0., 1., a);
        gl.setSource(gradient);
        assert(canvas.fbo.fill(background));
        gl.paint();
        const uint32 color = ExARGB(alpha, alpha, 0, alpha);
        for (int i = 0; i < glyph.width; ++i)
            assert(pixels[i] == color + scale(background, 255 - alpha));

        for (const bool solid : {false, true}) {
            if (solid) gl.setSourceRgba(1., 0., 1., a);
            assert(canvas.fbo.fill(background));
            gl.blitGlyph(glyph, 0., 0.);
            for (int i = 0; i < glyph.width; ++i) {
                const uint32 src = scale(color, coverage[i]);
                assert(pixels[i] == src + scale(background, 255 - (src >> 24)));
            }
        }
    }

    // A raw color or an image with a separate alpha write still needs saturation.
    ExImage image;
    assert(image.init(6, 1, Ex_IMAGE_DIRECT_8888) && image.fill(0x80ff0000U));
    gl.color = 0x80ff0000U;
    for (const bool surface : {false, true}) {
        if (surface) gl.setSourceSurface(&image, 0., 0.);
        assert(canvas.fbo.fill(0xffffffffU));
        gl.blitGlyph(glyph, 0., 0.);
        assert(pixels[0] == 0xffffffffU && pixels[5] == 0xffff7f7fU);
    }
}

static void testRectanglesAndImages()
{
    ExCanvas source, canvas;
    assert(source.init(2, 1) && canvas.init(6, 3));
    auto* pixels = reinterpret_cast<uint32*>(canvas.fbo.bits);
    ExglCtx gl(&canvas, nullptr);
    auto* const gc = gl.gc();
    const ExglColor red(1., 0., 0.);
    for (const auto op : {ExglOperator::Over, ExglOperator::Source}) {
        gc->setOperator(op);
        assert(canvas.fbo.fill(0));
        gc->rectangle(0., 0., 1., 1.);
        gl.fill_rect_rgba(2., 0., 1., 1., red);
        assert(pixels[0] == 0xffff0000 && !pixels[1] && pixels[2] == pixels[0]);
        assert(!gc->hasCurrentPoint());
        gl.fill_rect_rgba(.5, 1., 1., 1., red);
        gc->rectangle(.5, 2., 1., 1.);
        gc->fill();
        assert(pixels[6] == 0x80800000 && pixels[7] == pixels[6]);
        assert(pixels[12] == pixels[6] && pixels[13] == pixels[7]);
        gl.fill_rect_rgba(4.25, .25, .5, .5, red);
        assert(pixels[4] == 0x40400000);
    }
    gc->setAntialias(ExglAntialias::Disabled);
    gl.fill_rect_rgba(3.5, 1., 1., 1., red);
    assert(pixels[9] == 0xffff0000 && !pixels[10]);
    assert(source.fbo.setPixel(0, 0, 0xffff0000) && source.fbo.setPixel(1, 0, 0xff0000ff));
    for (const double offset : {-.5, .25, .5, 1.75}) {
        uint32 reference[18];
        gc->setSourceSurface(&source.fbo, offset, .5);
        assert(canvas.fbo.fill(0));
        gc->setOperator(ExglOperator::Over);
        gc->paint();
        std::copy_n(pixels, 18, reference);
        if (offset == .5) {
            assert(reference[6] == 0x7f7f0000 && reference[7] == 0xff80007f && reference[8] == 0x80000080);
        }
        assert(canvas.fbo.fill(0xffffffff));
        gc->setOperator(ExglOperator::Source);
        gc->paint();
        assert(std::equal(pixels, pixels+18, reference));
        assert(canvas.fbo.fill(0));
        gc->rectangle(0., 0., 6., 3.);
        gc->fill();
        assert(std::equal(pixels, pixels+18, reference));
    }
}

static void testStrokeCoverage()
{
    constexpr int width = 600, height = 16;
    ExCanvas canvas;
    assert(canvas.init(width, height));
    auto* pixels = reinterpret_cast<uint32*>(canvas.fbo.bits);
    ExglCtx gl(&canvas, nullptr);
    auto* const gc = gl.gc();
    gc->setSourceRgba(1., 0., 0., .5);
    gc->setLineWidth(4.);
    gc->moveTo(2, 8);
    gc->lineTo(256, 8);
    gc->lineTo(598, 8);
    gc->stroke();
    for (int x = 2; x < 598; ++x) assert(pixels[width*8+x] == 0x80800000);
    assert(!pixels[width*8+1] && !pixels[width*8+598]);
    assert(canvas.fbo.fill(0));
    gc->moveTo(2, 4);
    gc->lineTo(598, 4);
    gc->lineTo(598, 12);
    gc->moveTo(256, 0);
    gc->lineTo(256, 16);
    gc->strokePreserve();
    assert(gc->hasCurrentPoint());
    for (int x = 2; x < 598; ++x) assert(pixels[width*4+x] == 0x80800000);
    for (int i = 0; i < width*height; ++i) assert((pixels[i] >> 24) <= 128);
    gc->newPath();
    assert(canvas.fbo.fill(0));
    gc->setLineWidth(2.);
    gc->moveTo(0., 0.);
    gc->lineTo(600., 16.);
    gc->moveTo(600., 16.);
    gc->lineTo(0., 0.);
    gc->stroke();
    for (int y = 0; y < height; ++y) {
        const int x = int((y+.5)*width/height);
        assert(pixels[y*width+x] == 0x80800000);
        assert(!pixels[y*width+(x+150)%width]);
    }
    // An off-canvas stroke must not change which edge pixels the first line covers.
    gc->setAntialias(ExglAntialias::Disabled);
    gc->setLineWidth(1.);
    for (const auto cap : {ExglLineCap::Butt, ExglLineCap::Square}) {
        gc->setLineCap(cap);
        for (const bool vertical : {false, true}) {
            for (const bool reverse : {false, true}) {
                uint32 reference[width * height];
                for (const bool grouped : {false, true}) {
                    assert(canvas.fbo.fill(0));
                    const double a = reverse ? 14.5 : 2.5;
                    const double b = reverse ? 2.5 : 14.5;
                    gc->moveTo(vertical ? 4. : a, vertical ? a : 4.);
                    gc->lineTo(vertical ? 4. : b, vertical ? b : 4.);
                    if (grouped) {
                        gc->moveTo(2., 24.);
                        gc->lineTo(14., 24.);
                    }
                    gc->stroke();
                    if (grouped) assert(std::equal(pixels, pixels + width * height, reference));
                    else std::copy_n(pixels, width * height, reference);
                }
            }
        }
    }
    assert(gc->status() == ExglStatus::Ok);
}

int main(int argc, char** argv) {
    testTextAndClip();
    testPremultipliedMasks();
    testRectanglesAndImages();
    testStrokeCoverage();
    testGraphics();
    assert(argc == 2);
    assert(!exglLoadFonts("/dev/null"));
    assert(exglLoadFonts(argv[1]));
    assert(!exglLoadFonts(argv[1]) && exglFontBytes() > 0);
    ExglCtx::Face face{};
    assert(face.load("", "font/NanumGothic.ttf"));
    ExglTextExtents missing, fallback;
    exglTextExtents(face.crf, 12., u8"\u2603", &missing);
    exglTextExtents(face.crf, 12., "?", &fallback);
    assert(!std::memcmp(&missing, &fallback, sizeof(missing)));

    ExCanvas src, target;
    assert(src.init(31, 4) && target.init(37, 4));
    target.origin.set(10, 20);
    auto* const p = reinterpret_cast<uint32*>(src.fbo.bits);
    auto* const q = reinterpret_cast<uint32*>(target.fbo.bits);
    assert(!target.resize(38, 4) && !target.resize(10, 5));
    assert(!target.resize(0, 0) && target.resize(31, 4));
    assert(target.fbo.bits == reinterpret_cast<uint8*>(q) && target.fbo.bpl == 37*4);
    ExRegion clip(ExBox(9, 19, 29, 23));
    clip.combine(ExBox(31, 19, 45, 23));
    constexpr uint32 bg = 0xff5379af;
    for (int solid = 0; solid < 2; ++solid) {
        for (unsigned i = 0; i < 124; ++i)
            p[i] = scale(0xff000000U | (i*0x2e71U), solid ? 255 : (i*73U)%256);
        if (solid) src.fbo.markReadOnly();
        for (unsigned opacity = 0; opacity <= 255; ++opacity) {
            std::fill_n(q, 37*4, bg);
            ExglCtx gl(&target, &clip);
            gl.set_source_surface(&src.fbo, 10, 20);
            gl.paint_with_alpha(opacity/255.);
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
                ExglCtx gl(&target, &part);
                gl.set_source_surface(&src.fbo, 10.5+offset, 20);
                gl.paint_with_alpha(.75);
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
    ExglCtx gl(&target, &clip);
    gl.gc()->setOperator(ExglOperator::Clear);
    gl.paint();
    assert(q[0] == 0 && q[20] == bg && q[30] == 0 && q[31] == bg);
    std::fill_n(q, 37*4, 0xffffffffU);
    gl.paint_with_alpha(0.);
    assert(q[0] == 0xffffffffU);
    gl.paint_with_alpha(.5);
    assert(q[0] == 0x7f7f7f7fU && q[20] == 0xffffffffU);
    gl.gc()->setOperator(ExglOperator::Over);
    ExglPattern gradient(10., 20., 12., 20.);
    gradient.addColorStop(0., 1., 0., 0.);
    gradient.addColorStop(1., 0., 0., 1.);
    gl.set_source(gradient);
    gl.paint();
    assert(q[0] == 0xffbf0040U && q[1] == 0xff4000bfU && q[20] == 0xffffffffU);
    gl.gc()->setOperator(ExglOperator::Clear);
    gl.paint();
    gl.move_to(10., 20.);
    for (int i = 0; i < ExglCtx::PathCapacity; ++i) gl.line_to(10.+i, 21.);
    assert(gl.gc()->status() == ExglStatus::InvalidPathData);
    gl.stroke();
    assert(gl.gc()->status() == ExglStatus::Ok && q[0] == 0);
    face.destroy();
    exglFreeFonts();
    assert(!exglFontBytes() && !ExRegion::poolFailed());
    puts("EXGL alpha x 256, stride, origin, half-pixel edges, damage, clear, resize, path and font checks passed");
}
