/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __drawing_h__
#define __drawing_h__

#include <exux2.h>
#include <exhost.h>
#if CONF_CAIRO
#include "../../../../appcommon/appgl.h"
using TestGl = AppGl;
#else
using TestGl = ExglCtx;
#endif
#include <array>
#include <cassert>
#include <utility>

static_assert(!noexcept(std::declval<ExHost&>().setBackdrop(0U)));
static_assert(std::is_same_v<decltype(std::declval<ExCanvas&>().gc<TestGl>()), TestGl&>);
static_assert(noexcept(std::declval<ExCanvas&>().gc<TestGl>()));

// The application decides what a canvas backend does and when to use it.
struct ExAppGl {
    unsigned draws = 0;

    void draw(ExCanvas* cv, const ExRegion* damage)
    {
        assert(cv->prepare<TestGl>());
        TestGl& gl = cv->gc<TestGl>();
        assert(gl.saveDraw());
#if CONF_CAIRO
        cairo_identity_matrix(gl);
#else
        gl.identityMatrix();
#endif
        gl.clip(damage);
        ++draws;
#if CONF_CAIRO
        cairo_set_source_rgba(gl, 0., 1., 0., 1.);
        cairo_rectangle(gl, 4, 6, 10, 8);
        cairo_fill(gl);
        auto* const target = cairo_get_target(gl);
        assert(cairo_image_surface_get_data(target) == cv->fbo.bits);
        assert(cairo_image_surface_get_stride(target) == cv->fbo.bpl);
        assert(cairo_image_surface_get_width(target) == cv->fbo.width);
        cairo_set_source_rgb(gl, 0., 0., 1.);
        cairo_rectangle(gl, 5, 7, 1, 1);
        cairo_fill(gl);
        assert(cairo_status(gl) == CAIRO_STATUS_SUCCESS);
#else
        gl.fill_rect_rgba(4, 6, 10, 8, ExglColor(0., 1., 0.));
        gl.set_source_rgb(0., 0., 1.);
        gl.rectangle(5, 7, 1, 1);
        gl.fill();
        assert(gl.gc()->status() == ExglStatus::Ok);
#endif
        gl.restoreDraw();
    }
};

static_assert(noexcept(std::declval<ExglCtx&>().clip(static_cast<const ExRegion*>(nullptr))));
static_assert(ExglCtx::SaveCapacity == 8);

inline void testNestedDraw()
{
    uint32 pixels[4][6]{};
    ExCanvas canvas;
    canvas.origin.set(10, 20);
    assert(canvas.init(4, 4, {pixels, sizeof(pixels), 24}));
    const ExRegion damage(ExBox(11, 21, 13, 23));
    ExRegion other(ExBox(10, 20, 11, 21));
    other.combine(ExBox(13, 20, 14, 21));
    ExDrawFunc outer, inner;
    assert(inner.bind([](ExCanvas* cv, const ExWgtRes*, const ExRegion* region) {
        auto& gl = cv->gc();
        assert(gl.saveDraw());
        gl.identityMatrix();
        gl.clip(region);
        assert(!gl.hasCurrentPoint() && !gl.clipped && !gl.clipObj);
        gl.setSourceRgb(0., 1., 0.);
        gl.paint();
        gl.rectangle(10., 20., 1., 1.);
        gl.restore();
        assert(gl.status() == ExglStatus::InvalidRestore);
        gl.restoreDraw();
    }));
    assert(outer.bind([&](ExCanvas* cv, const ExWgtRes* w, const ExRegion* region) {
        auto& gl = cv->gc();
        assert(gl.saveDraw());
        gl.identityMatrix();
        gl.clip(region);
        assert(gl.depth == 1 && !gl.hasCurrentPoint() && !gl.clipped && !gl.clipObj);
        ExglClip widget(&gl, {11, 21, 2, 2});
        const auto* const box = gl.clipObj;
        gl.rectangle(11., 21., 2., 2.);
        gl.clip();
        gl.setSourceRgb(1., 0., 0.);
        gl.moveTo(12., 22.);
        const auto point = gl.path[0];
        gl.paint();
        assert(pixels[1][1] == 0xffff0000U && !pixels[3][3]);
        gl.translate(2., 3.);
        inner(cv, w, &other);
        assert(&cv->gc() == &gl && gl.status() == ExglStatus::Ok && gl.depth == 1);
        assert(gl.damage == region && gl.clipObj == box && gl.clipped);
        assert(gl.getMatrix().x0() == 2. && gl.getMatrix().y0() == 3.);
        assert(gl.hasCurrentPoint() && gl.count == 1 && gl.path[0].x == point.x && gl.path[0].y == point.y);
        assert(pixels[0][0] == 0xff00ff00U && pixels[0][3] == 0xff00ff00U && !pixels[0][1]);
        assert(!cv->resize(1, 1) && !cv->ensureSize(8, 8) && !cv->createMemGC(2, 2));
        cv->deleteMemGC();
        assert(cv->isReady());
        widget.restore();
        gl.restoreDraw();
    }));
    outer(&canvas, nullptr, &damage);
    outer(&canvas, nullptr, &damage);
    auto& gc = canvas.gc();
    assert(!gc.depth && !gc.damage && !gc.clipObj && !gc.hasCurrentPoint());
    // A normal save also restores the borrowed clip, origin and damage.
    gc.clip(&damage);
    ExglClip widget(&gc, {11, 21, 2, 2});
    const auto* const box = gc.clipObj;
    gc.save();
    gc.clip(&other);
    gc.ox = gc.oy = 0;
    gc.restore();
    assert(gc.damage == &damage && gc.clipObj == box && gc.ox == 10 && gc.oy == 20);
    widget.restore();
    gc.clip(nullptr);
    gc.save();
    for (int n = 1; n < ExglCtx::SaveCapacity; ++n) {
        assert(gc.saveDraw());
        gc.moveTo(n, n);
    }
    assert(!gc.saveDraw() && gc.status() == ExglStatus::Ok);
    for (int n = ExglCtx::SaveCapacity - 1; n; --n) {
        double x, y;
        gc.getCurrentPoint(x, y);
        assert(gc.count == 1 && x == n && y == n);
        gc.restoreDraw();
    }
    gc.restore();
    assert(!gc.depth && !gc.hasCurrentPoint());

    assert(canvas.prepare<TestGl>());
    auto& gl = canvas.gc<TestGl>();
    assert(gl.saveDraw());
#if CONF_CAIRO
    cairo_identity_matrix(gl);
#else
    gl.identityMatrix();
#endif
    gl.clip(&damage);
#if CONF_CAIRO
    cairo_set_source_rgb(gl, 0., 0., 1.);
    cairo_move_to(gl, 11., 21.);
#else
    gl.setSourceRgb(0., 0., 1.);
    gl.moveTo(11., 21.);
#endif
    assert(canvas.prepare<TestGl>() && &gl == &canvas.gc<TestGl>());
    assert(gl.saveDraw());
#if CONF_CAIRO
    cairo_identity_matrix(gl);
#else
    gl.identityMatrix();
#endif
    gl.clip(&other);
#if CONF_CAIRO
    cairo_set_source_rgb(gl, 1., 1., 0.);
    cairo_paint(gl);
    cairo_move_to(gl, 13., 20.);
#else
    gl.setSourceRgb(1., 1., 0.);
    gl.paint();
    gl.moveTo(13., 20.);
#endif
    gl.restoreDraw();
    assert(!canvas.resize(1, 1));
#if CONF_CAIRO
    double x, y;
    cairo_get_current_point(gl, &x, &y);
    assert(x == 11. && y == 21. && cairo_in_clip(gl, 11., 21.) && !cairo_in_clip(gl, 10., 20.));
    cairo_paint(gl);
#else
    assert(gl.hasCurrentPoint() && gl.damage == &damage);
    gl.paint();
#endif
    gl.restoreDraw();
    assert(pixels[0][0] == 0xffffff00U && pixels[0][3] == 0xffffff00U && !pixels[0][1]);
    assert(pixels[1][1] == 0xff0000ffU && !pixels[1][4]);
    // Empty damage suppresses all writes. Null damage permits the entire buffer.
    const ExRegion empty;
    assert(gl.saveDraw());
#if CONF_CAIRO
    cairo_identity_matrix(gl);
#else
    gl.identityMatrix();
#endif
    gl.clip(&empty);
#if CONF_CAIRO
    cairo_set_source_rgb(gl, 1., 1., 1.);
    cairo_paint(gl);
#else
    gl.setSourceRgb(1., 1., 1.);
    gl.paint();
#endif
    gl.restoreDraw();
    assert(!pixels[0][1] && pixels[1][1] == 0xff0000ffU);
    assert(gc.saveDraw());
    gc.identityMatrix();
    gc.clip(nullptr);
    gc.fill_rect_rgba(11., 20., 1., 1., ExglColor(1., 0., 0.));
    gc.restoreDraw();
    assert(pixels[0][1] == 0xffff0000U);
#if CONF_CAIRO
    assert(gl.saveDraw());
    cairo_identity_matrix(gl);
    gl.clip(nullptr);
    cairo_rectangle(gl, 11., 20., 1., 1.);
    cairo_new_sub_path(gl);
    assert(gl.saveDraw());
    cairo_identity_matrix(gl);
    gl.clip(&other);
    cairo_move_to(gl, 12., 22.);
    gl.restoreDraw();
    assert(!cairo_has_current_point(gl) && cairo_in_fill(gl, 11.5, 20.5));
    cairo_set_source_rgba(gl, 0., 0., 1., .5);
    cairo_fill(gl);
    gl.restoreDraw();
    assert(pixels[0][1] == 0xff7f0080U);
#endif
    assert(canvas.resize(2, 3) && canvas.prepare<TestGl>());
    auto& resized = canvas.gc<TestGl>();
    assert(resized.saveDraw());
#if CONF_CAIRO
    cairo_identity_matrix(resized);
#else
    resized.identityMatrix();
#endif
    resized.clip(&damage);
#if CONF_CAIRO
    cairo_set_source_rgb(resized, 1., 0., 0.);
    cairo_paint(resized);
#else
    resized.setSourceRgb(1., 0., 0.);
    resized.paint();
#endif
    resized.restoreDraw();
    assert(pixels[1][1] == 0xffff0000U && pixels[1][2] == 0xff0000ffU && canvas.fbo.bpl == 24);

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    struct Interrupted {};
    ExDrawFunc interrupted;
    assert(interrupted.bind([](ExCanvas* cv, const ExWgtRes*, const ExRegion* region) {
        auto& gl = cv->gc();
        assert(gl.saveDraw());
        gl.clip(region);
        try {
            gl.save();
            throw Interrupted{};
        } catch (...) {
            gl.restoreDraw();
            throw;
        }
    }));
    try {
        interrupted(&canvas, nullptr, &other);
        assert(false);
    } catch (const Interrupted&) {
        assert(!gc.depth && !gc.damage && canvas.resize(4, 4));
    }
#endif
#if CONF_CAIRO
    {
        // A standalone image context has no canvas or widget callback.
        ExImage image;
        assert(image.init(2, 2, Ex_IMAGE_DIRECT_8888));
        auto* const gc = ExglCtx::create(&image);
        assert(gc && !gc->getCanvas());
        {
            AppGl cr(*gc);
            cairo_set_source_rgb(cr, 0., 1., 0.);
            cairo_paint(cr);
        }
        uint32 pixel = 0;
        assert(image.getPixel(0, 0, pixel) && pixel == 0xff00ff00U);
        ExglCtx::destroy(gc);
    }
#endif
}

// Both backends draw in window coordinates on the same padded canvas.
inline void testDrawCallbacks()
{
    testNestedDraw();
    constexpr uint32 sentinel = 0xff102030U;
    std::array<uint32, 12 * 8> pixels;
    pixels.fill(sentinel);
    ExAppGl backend;
    ExCanvas canvas;
    assert(!canvas.dc);
    assert(canvas.init(10, 8, {pixels.data(), sizeof(pixels), 12 * 4}));
    canvas.origin.set(4, 6);
    const ExRegion damage(ExBox(5, 7, 13, 13));
    ExButton button;
    button.init(nullptr, "callback", "");
    button.area.set(4, 6, 10, 8);
    auto draw = [&] {
        button.drawFunc(&canvas, &button, &damage);
        assert(pixels[0] == sentinel && pixels[12] == sentinel && pixels[22] == sentinel);
    };
    draw();
    assert(pixels[13] != sentinel);
    assert(button.drawFunc.reset());
    assert(button.drawFunc.bind([](ExCanvas* cv, const ExWgtRes*, const ExRegion* damage) {
        if (cv->dc) return cv->dc->draw(cv, damage);
        ExglCtx& gl = cv->gc();
        assert(gl.saveDraw());
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(4, 6, 10, 8, ExglColor(1., 0., 0.));
        gl.restoreDraw();
    }));
    draw();
    assert(pixels[13] == 0xffff0000U);
    canvas.dc = &backend;
    draw();
    assert(pixels[13] == 0xff0000ffU && pixels[14] == 0xff00ff00U);
    assert(canvas.isReady());
    assert(canvas.resize(5, 4) && canvas.dc == &backend);
    draw();
    assert(backend.draws == 2);
    canvas.dc = nullptr;
    draw();
    assert(backend.draws == 2 && pixels[13] == 0xffff0000U);
    {
        ExglCtx gl(&canvas, &damage);
        gl.fill_rect_rgba(5, 7, 1, 1, ExglColor(1., 1., 1.));
    }
    assert(pixels[13] == 0xffffffffU);

    // Recreate the owned buffer while keeping the app binding.
    ExCanvas layer;
    layer.origin = canvas.origin;
    layer.dc = &backend;
    assert(layer.init(2, 2) && layer.dc == &backend);
    button.drawFunc(&layer, &button, &damage);
    assert(layer.ensureSize(10, 8) && layer.dc == &backend);
    button.drawFunc(&layer, &button, &damage);
    uint32 pixel = 0;
    assert(backend.draws == 4 && layer.fbo.getPixel(8, 6, pixel) && pixel == 0xff00ff00U);
    layer.deleteMemGC();
    assert(!layer.isReady() && layer.dc == &backend && !canvas.dc);

    ExHost host;
    assert(host.open("backdrop", 64, 32, ExHost::Headless));
    auto* const win = host.window();
    win->canvas->dc = &backend;
    ExRegion painted;
    win->render(painted);
    host.setBackdrop(0xff123456U);
    win->render(painted);
    assert(!painted.empty() && win->canvas->fbo.getPixel(3, 3, pixel) && pixel == 0xff123456U);
    host.setBackdrop(0xff123456U);
    win->render(painted);
    assert(painted.empty());
    assert(host.resizeHeadless(32, 16) && win->canvas->dc == &backend);
    assert(host.resizeHeadless(80, 32) && win->canvas->dc == &backend);
    win->canvas->dc->draw(win->canvas, &damage);
    assert(win->canvas->fbo.getPixel(5, 7, pixel) && pixel == 0xff0000ffU);
    host.close();
}

#endif//__drawing_h__
