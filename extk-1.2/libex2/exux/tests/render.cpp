/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extk2.h>
#include <array>
#undef NDEBUG
#include <cassert>
#include "exgl/drawing.h"
#include <random>
#include <utility>

namespace {
constexpr int width = 64, height = 40;

struct Panel : ExWidget {
    void setup(ExWidget& parent, const ExRect& box, uint32 color, int& draws, bool own = false)
    {
        init(&parent, "panel", &box);
        value = color;
        drawFunc = ExDrawFunc(&Panel::draw, &draws);
        setOpaque(true);
        if (own) {
            setFlags(Ex_HasOwnGC);
            canvas = new ExCanvas;
            assert(canvas->init(this));
        }
    }

    static void draw(int* draws, ExCanvas* target, const ExWgtRes* widget, const ExRegion* damage)
    {
        Exgl cr(target, damage);
        const auto* canvas = widget->canvas;
        if (canvas && canvas != target) {
            const auto rect = widget->calcRect();
            exgl_set_source_surface(cr, canvas->gc.crs, rect.x, rect.y);
        } else {
            ++*draws;
            const auto value = widget->value;
            exgl_set_source_rgb(cr, (value >> 16) / 255., ((value >> 8) & 255) / 255., (value & 255) / 255.);
        }
        exgl_paint(cr);
    }

    void change()
    {
        value ^= 0x00ffff;
        damage();
    }
};

void background(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    Exgl cr(canvas, damage);
    exgl_set_source_rgb(cr, 0, 0, 0);
    exgl_paint(cr);
}

struct Scene {
    int paneDraws = 0, childDraws = 0, coverDraws = 0;
    ExWindow window;
    Panel pane, child, cover;
    ExRegion painted;
    std::array<uint32, width * height> display{};

    explicit Scene(bool own, bool nested = false)
    {
        window.init("layers", width, height);
        window.canvas = new ExCanvas;
        assert(window.canvas->init(&window));
        window.drawFunc = ExDrawFunc(background, static_cast<void*>(nullptr));
        window.setOpaque(true);
        pane.setup(window, ExRect(1, 1, 20, 15), 0x00ff00, paneDraws, own);
        child.setup(pane, ExRect(2, 2, 6, 6), 0x0000ff, childDraws, nested);
        cover.setup(window, ExRect(11, 6, 20, 15), 0xff0000, coverDraws);
    }

    ~Scene() { window.destroy(); }

    void check()
    {
        assert(window.render(painted) == 0U && !window.canvas->frameFailed());
        const auto& gc = window.canvas->gc;
        exgl_surface_flush(gc.crs);
        // Compute the expected color from relative geometry and stacking alone.
        // A simulated display receives only the rectangles returned by render().
        for (int y = 0; y < height; ++y) {
            auto* row = reinterpret_cast<const uint32*>(gc.bits + y * gc.bpl);
            for (int x = 0; x < width; ++x) {
                uint32 rgb = 0;
                if (pane.isFlagVisible() && ExBox(pane.area).contain(x, y)) {
                    rgb = pane.value;
                    if (child.isFlagVisible() && ExBox(child.area).contain(x - pane.area.x, y - pane.area.y)) {
                        rgb = child.value;
                    }
                }
                if (cover.isFlagVisible() && ExBox(cover.area).contain(x, y) &&
                    (!rgb || window.getChildTail() == &cover)) {
                    rgb = cover.value;
                }
                auto& pixel = display[y * width + x];
                if (painted.contain(x, y)) {
                    pixel = row[x];
                }
                assert(row[x] == (0xff000000U | rgb));
                assert(pixel == row[x]);
            }
        }
    }
};

void testFrameRecovery()
{
    Scene scene(true, true);
    Scene other(false);
    scene.check();
    other.check();

    // Missing damage before a frame must survive until the owner sees it.
    for (int i = 0; i <= 256; ++i) {
        const int x = 2 * (i % 32), y = 2 * (i / 32);
        scene.window.damage(ExBox(x, y, x + 1, y + 1));
    }
    assert(scene.window.canvas->update.overflowed());
    scene.child.change();
    assert(scene.window.render(scene.painted) != 0U && scene.painted.empty());
    assert(scene.window.canvas->frameFailed());
    other.pane.change();
    other.check();
    scene.check();
    assert(scene.painted == ExBox(0, 0, width, height));

    // A temporary region can also fail after some of the frame was drawn.
    bool inject = true;
    assert(scene.child.drawFunc.reset());
    assert(scene.child.drawFunc.bind([&](ExCanvas* cv, const ExWgtRes* w, const ExRegion* damage) {
        Panel::draw(&scene.childDraws, cv, w, damage);
        if (!inject) return;
        inject = false;
        ExRegion v, h;
        for (int i = 0; i < 17; ++i) v.combine(ExBox(2 * i, 0, 2 * i + 1, 32));
        for (int i = 0; i < 16; ++i) h.combine(ExBox(0, 2 * i, 34, 2 * i + 1));
        v.intersect(h);
        assert(v.overflowed() && v.empty());
    }));
    scene.child.change();
    assert(scene.window.render() != 0U && !inject);
    assert(scene.window.canvas->frameFailed());
    scene.check();
    other.check();

    // An exact visibility clip cannot expand like a damage region. Removing
    // the occluder lets the original one-box buffer hold the whole layer.
    {
        ExRegion::Storage<1> clip;
        Scene limited(true);
        assert(limited.pane.canvas->copyRgn.bindStorage(clip));
        assert(limited.window.render(limited.painted) != 0U && limited.painted.empty());
        limited.cover.setVisible(false);
        limited.check();
    }

    // A bounded output may promote presentation to a full copy. The exact
    // drawing clip must still exclude the strip between the damaged boxes.
    ExRegion::Storage<1> storage;
    ExRegion painted;
    assert(painted.bindStorage(storage));
    scene.window.damage(ExBox(0, 0, 1, 1));
    scene.window.damage(ExBox(50, 0, 51, 1));
    const int before = scene.childDraws;
    assert(scene.window.render(painted) == 0U);
    assert(!painted.overflowed() && painted == ExBox(0, 0, width, height));
    assert(scene.childDraws == before);
}

void testDrawingCapture()
{
    Scene scene(false);
    ExDrawFunc draw;
    // Exercise the active-target guard on a standalone callback.
    assert(draw.bind([&draw](ExCanvas*, const ExWgtRes*, const ExRegion*) {
        assert(!draw.reset());
    }));
    draw(nullptr, nullptr, nullptr);
    assert(draw.reset());
    assert(draw.bind([&scene](ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        assert(canvas == scene.window.canvas && wgt == &scene.child);
        assert(!damage->empty());
        Panel::draw(&scene.childDraws, canvas, wgt, damage);
    }));
    scene.child.drawFunc = std::move(draw);
    assert(!draw);
    scene.check();
    scene.child.change();
    scene.check();
    const int before = scene.childDraws;
    scene.window.dumpImage(scene.window.canvas);
    assert(scene.childDraws == before + 1);
    assert(scene.child.drawFunc.reset());
}

void exercise(bool own, bool nested = false)
{
    Scene s(own, nested);
    s.check();
    s.check();
    assert(s.painted.empty());
    const ExRegion overlap(ExBox(11, 6, 21, 16));
    s.pane.toFront();
    s.check();
    assert(s.painted.equal(overlap));
    s.cover.toFront();
    s.check();
    s.cover.toBack();
    s.check();
    assert(s.painted.equal(overlap));
    s.cover.toFront();
    s.check();
    const int draws = s.paneDraws;
    s.pane.setPos(ExPoint(8, 5));
    s.check();
    assert(!own || s.paneDraws == draws);
    s.child.change();
    s.pane.change();
    s.check();
    s.pane.setVisible(false);
    s.child.change();
    s.pane.setVisible(true);
    s.check();
    s.cover.setPos(ExPoint(48, 3));
    s.check();
    s.pane.setPos(ExPoint(-6, 0));
    s.check();
    s.pane.setPos(ExPoint(3, 2));
    s.check();
    s.child.change();
    s.pane.setPos(ExPoint(22, 14));
    s.check();

    // Combine several changes before a frame, including clipped and hidden layers.
    std::mt19937 rng(42);
    for (int i = 0; i < 300; ++i) {
        for (int j = 0; j < 3; ++j) {
            switch (rng() % 10) {
            case 0: s.pane.setPos(ExPoint(int(rng() % 95) - 24, 5)); break;
            case 1: s.child.setPos(ExPoint(int(rng() % 30) - 6, 3)); break;
            case 2: s.cover.setPos(ExPoint(rng() % 50, 5)); break;
            case 3: s.pane.setVisible(!s.pane.isFlagVisible()); break;
            case 4: s.cover.setVisible(!s.cover.isFlagVisible()); break;
            case 5: s.pane.change(); break;
            case 6: s.child.change(); break;
            case 7: s.pane.setSize(ExSize(10 + rng() % 20, 12)); break;
            case 8: s.cover.toBack(); break;
            case 9: s.cover.toFront(); break;
            }
        }
        s.check();
    }
}

struct RetryCanvas : ExCanvas {
    bool fail = false;
    bool createMemGC(int32 w, int32 h) override
    {
        return !fail && ExCanvas::createMemGC(w, h);
    }
};

void testResizeRetry()
{
    Scene s(false);
    auto* gc = new RetryCanvas;
    s.pane.canvas = gc;
    s.pane.setFlags(Ex_HasOwnGC);
    s.check();
    gc->fail = true;
    s.pane.setSize(ExSize(22, 15));
    assert(s.window.render(s.painted) != 0U && s.painted.empty());
    assert(!gc->cr && s.window.canvas->frameFailed());
    assert(s.window.render() != 0U);
    gc->fail = false;
    s.check(); // The retry must not depend on a fresh damage request.
    assert(gc->cr && gc->gc.width == 22);

    auto* child = new RetryCanvas;
    s.child.canvas = child;
    s.child.setFlags(Ex_HasOwnGC);
    child->fail = true;
    s.child.setSize(ExSize(7, 6));
    assert(s.window.render(s.painted) != 0U && s.painted.empty());
    child->fail = false;
    s.check();
    assert(child->cr && child->gc.width == 7);
}

void translucent(void*, ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage)
{
    Exgl cr(canvas, damage);
    const auto r = w->calcRect();
    if (canvas == w->canvas) {
        exgl_set_source_rgba(cr, 1, 0, 0, .5);
        exgl_paint(cr);
        exgl_set_source_rgb(cr, 0, 1, 0);
        exgl_rectangle(cr, r.x + 2, r.y + 2, r.w - 4, r.h - 4);
        exgl_fill(cr);
    } else {
        exgl_set_source_surface(cr, w->canvas->gc.crs, r.x, r.y);
        exgl_paint(cr);
    }
}

void testTranslucent()
{
    Scene s(true);
    s.child.setVisible(false);
    s.cover.setVisible(false);
    s.pane.setOpaque(false);
    s.pane.setOpaqueRegion(ExRegion(ExBox(2, 2, 18, 13)));
    s.pane.drawFunc = ExDrawFunc(translucent, static_cast<void*>(nullptr));
    for (int i = 0; i < 3; ++i) {
        s.pane.damage();
        s.window.render();
        const auto& gc = s.window.canvas->gc;
        exgl_surface_flush(gc.crs);
        assert(reinterpret_cast<uint32*>(gc.bits + 2 * gc.bpl)[2] == 0xff800000U);
        assert(reinterpret_cast<uint32*>(gc.bits + 3 * gc.bpl)[3] == 0xff00ff00U);
    }
}

}

void testRender()
{
    testDrawCallbacks();
    exercise(false);
    exercise(true);
    exercise(true, true);
    testResizeRetry();
    testTranslucent();
    testDrawingCapture();
    testFrameRecovery();

    Scene covered(false);
    covered.cover.setPos(ExPoint(1, 1));
    covered.check();
    covered.pane.setVisible(false);
    covered.check();
    assert(covered.painted.empty());
    covered.cover.setVisible(false);
    covered.cover.detachParent();
    covered.check();
    covered.cover.destroy();

    Scene s(false);
    s.cover.setPos(ExPoint(3, 3));
    s.check();
    s.pane.change();
    s.child.setPos(ExPoint(-3, 0));
    s.check();
    assert(!s.painted.contain(6, 6));

    Scene layer(true);
    layer.check();
    const ExBox a(2, 2, 3, 3), b(6, 4, 7, 5);
    layer.pane.damage(a);
    layer.pane.damage(b);
    layer.window.canvas->update.setEmpty();
    layer.pane.damage(a);
    assert(layer.window.canvas->update.equal(ExRegion(a)));
    assert(layer.pane.canvas->update.n_boxes == 2);
}
