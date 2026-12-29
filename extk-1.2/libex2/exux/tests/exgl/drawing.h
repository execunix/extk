/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __drawing_h__
#define __drawing_h__

#include <exux2.h>
#include <exhost.h>
#include "../../../../appcommon/appcr.h"
#include <array>
#include <cassert>
#include <utility>

static_assert(!noexcept(std::declval<ExHost&>().setBackdrop(0U)));

// The application decides what a canvas backend does and when to use it.
struct ExAppGdc {
    unsigned draws = 0;

    void draw(ExCanvas* cv, const ExRegion* region)
    {
        ++draws;
        AppCr painter(cv, region);
        painter.fill_rect_rgba(4, 6, 10, 8, AppCr::Color(0., 1., 0.));
#if CONF_CAIRO
        auto* const target = cairo_get_target(painter);
        assert(cairo_image_surface_get_data(target) == cv->gc.bits);
        assert(cairo_image_surface_get_stride(target) == cv->gc.bpl);
        assert(cairo_image_surface_get_width(target) == cv->gc.width);
        cairo_set_source_rgb(painter, 0., 0., 1.);
        cairo_rectangle(painter, 5, 7, 1, 1);
        cairo_fill(painter);
        assert(cairo_status(painter) == CAIRO_STATUS_SUCCESS);
#else
        exgl_set_source_rgb(painter, 0., 0., 1.);
        exgl_rectangle(painter, 5, 7, 1, 1);
        exgl_fill(painter);
        assert(exgl_status(painter) == EXGL_STATUS_SUCCESS);
#endif
    }
};

// Both backends draw in window coordinates on the same padded canvas.
inline void testDrawCallbacks()
{
    constexpr uint32 sentinel = 0xff102030U;
    std::array<uint32, 12 * 8> pixels;
    pixels.fill(sentinel);
    ExAppGdc backend;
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
        canvas.gc.flushSurface();
        assert(pixels[0] == sentinel && pixels[12] == sentinel && pixels[22] == sentinel);
    };
    draw();
    assert(pixels[13] != sentinel);
    assert(button.drawFunc.reset());
    assert(button.drawFunc.bind([](ExCanvas* cv, const ExWgtRes*, const ExRegion* region) {
        if (cv->dc) return cv->dc->draw(cv, region);
        Exgl gl(cv, region);
        gl.fill_rect_rgba(4, 6, 10, 8, Exgl::Color(1., 0., 0.));
    }));
    draw();
    assert(pixels[13] == 0xffff0000U);
    canvas.dc = &backend;
    draw();
    assert(pixels[13] == 0xff0000ffU && pixels[14] == 0xff00ff00U);
    assert(canvas.cr == &canvas.base && canvas.cr->target == &canvas.gc);
    assert(canvas.resize(5, 4) && canvas.dc == &backend);
    draw();
    assert(backend.draws == 2);
    canvas.dc = nullptr;
    draw();
    assert(backend.draws == 2 && pixels[13] == 0xffff0000U);
    {
        Exgl gl(&canvas, &damage);
        gl.fill_rect_rgba(5, 7, 1, 1, Exgl::Color(1., 1., 1.));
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
    assert(backend.draws == 4 && layer.gc.getPixel(8, 6, pixel) && pixel == 0xff00ff00U);
    layer.deleteMemGC();
    assert(!layer.cr && layer.dc == &backend && !canvas.dc);

    ExHost host;
    assert(host.open("backdrop", 64, 32, ExHost::Headless));
    auto* const win = host.window();
    win->canvas->dc = &backend;
    ExRegion painted;
    win->render(painted);
    host.setBackdrop(0xff123456U);
    win->render(painted);
    assert(!painted.empty() && win->canvas->gc.getPixel(3, 3, pixel) && pixel == 0xff123456U);
    host.setBackdrop(0xff123456U);
    win->render(painted);
    assert(painted.empty());
    assert(host.resizeHeadless(32, 16) && win->canvas->dc == &backend);
    assert(host.resizeHeadless(80, 32) && win->canvas->dc == &backend);
    win->canvas->dc->draw(win->canvas, &damage);
    assert(win->canvas->gc.getPixel(5, 7, pixel) && pixel == 0xff0000ffU);
    host.close();
}

#endif//__drawing_h__
