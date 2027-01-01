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
        ExglCtx& gl = target->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        auto* const canvas = widget->canvas;
        if (canvas && canvas != target) {
            const auto rect = widget->calcRect();
            gl.set_source_surface(&canvas->fbo, rect.x, rect.y);
        } else {
            ++*draws;
            const auto value = widget->value;
            gl.set_source_rgb((value >> 16) / 255., ((value >> 8) & 255) / 255., (value & 255) / 255.);
        }
        gl.paint();
        gl.restoreDraw();
    }

    void change()
    {
        value ^= 0x00ffff;
        damage();
    }
};

void background(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.set_source_rgb(0, 0, 0);
    gl.paint();
    gl.restoreDraw();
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
        const auto& fbo = window.canvas->fbo;
        // Compute the expected color from relative geometry and stacking alone.
        // A simulated display receives only the rectangles returned by render().
        for (int y = 0; y < height; ++y) {
            auto* row = reinterpret_cast<const uint32*>(fbo.bits + y * fbo.bpl);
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

    // Exhausted drawing slots discard the partial frame and allow a retry.
    auto& gl = scene.window.canvas->gc();
    for (int i = 0; i < ExglCtx::SaveCapacity; ++i) gl.save();
    scene.window.damage();
    assert(scene.window.render(scene.painted) != 0U && scene.painted.empty());
    assert(gl.depth == ExglCtx::SaveCapacity && gl.status() == ExglStatus::Ok);
    for (int i = 0; i < ExglCtx::SaveCapacity; ++i) gl.restore();
    scene.check();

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
    const ExRegion damage(ExBox(0, 0, 1, 1));
    draw(scene.window.canvas, &scene.child, &damage);
    assert(draw.reset());
    ExCanvas capture;
    assert(capture.init(width, height));
    assert(draw.bind([&scene, &capture](ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        assert((canvas == scene.window.canvas || canvas == &capture) && wgt == &scene.child);
        assert(canvas->gc().getTarget() == &canvas->fbo);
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
    // Capture just the child into an unrelated image without repainting the window.
    const auto windowPixel = scene.display[4 * width + 4];
    scene.child.value ^= 0x00ffff;
    scene.child.dumpImage(&capture);
    assert(scene.childDraws == before + 2);
    uint32 pixel = 0;
    assert(capture.fbo.getPixel(4, 4, pixel) && pixel == (0xff000000U | scene.child.value));
    assert(capture.fbo.getPixel(1, 1, pixel) && pixel == 0);
    assert(scene.window.canvas->fbo.getPixel(4, 4, pixel) && pixel == windowPixel);
    // dumpImage must skip a widget with no visible pixels.
    scene.cover.setPos(ExPoint(1, 1));
    scene.check();
    scene.child.dumpImage(&capture);
    assert(scene.childDraws == before + 2);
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
    auto* paneCanvas = new RetryCanvas;
    s.pane.canvas = paneCanvas;
    s.pane.setFlags(Ex_HasOwnGC);
    s.check();
    paneCanvas->fail = true;
    s.pane.setSize(ExSize(22, 15));
    assert(s.window.render(s.painted) != 0U && s.painted.empty());
    assert(!paneCanvas->isReady() && s.window.canvas->frameFailed());
    assert(s.window.render() != 0U);
    paneCanvas->fail = false;
    s.check(); // The retry must not depend on a fresh damage request.
    assert(paneCanvas->isReady() && paneCanvas->fbo.width == 22);

    auto* child = new RetryCanvas;
    s.child.canvas = child;
    s.child.setFlags(Ex_HasOwnGC);
    child->fail = true;
    s.child.setSize(ExSize(7, 6));
    assert(s.window.render(s.painted) != 0U && s.painted.empty());
    child->fail = false;
    s.check();
    assert(child->isReady() && child->fbo.width == 7);
}

void testCanvasStorage()
{
    struct CountingCanvas : ExCanvas {
        int releases = 0;
        void deleteMemGC() override {
            ++releases;
            ExCanvas::deleteMemGC();
        }
    } canvas;

    canvas.origin.set(20, 30);
    assert(canvas.init(8, 8));
    assert(canvas.update == ExBox(20, 30, 28, 38));
    const auto* const bits = canvas.fbo.bits;

    assert(canvas.ensureSize(2, 2) && canvas.ensureSize(8, 8));
    assert(canvas.fbo.bits == bits && canvas.isReady() && canvas.releases == 0);

    // Reject invalid dimensions before releasing the existing storage.
    assert(!canvas.ensureSize((INT32_MAX - 31) / 32 + 1, 1));
    assert(!canvas.ensureSize(65536, 8192));
    assert(!canvas.init(0, 2));
    assert(!canvas.createMemGC(2, -1));
    assert(canvas.fbo.bits == bits && canvas.isReady() && canvas.releases == 0);
    assert(canvas.update == ExBox(20, 30, 28, 38));

    assert(canvas.ensureSize(12, 10) && canvas.releases == 1);
    assert(canvas.update == ExBox(20, 30, 32, 40));
    assert(canvas.init(2, 2) && canvas.releases == 2);
    assert(canvas.update == ExBox(20, 30, 22, 32));

    uint32 pixels[6] = {};
    ExCanvas borrowed;
    const ExImage::Buffer buffer{pixels, sizeof(pixels), 12};
    borrowed.origin.set(INT32_MAX - 1, 30);
    assert(!borrowed.init(2, 2, buffer) && !borrowed.fbo.bits);
    borrowed.origin.set(20, 30);
    assert(borrowed.init(2, 2, buffer));
    assert(borrowed.update == ExBox(20, 30, 22, 32));
    assert(!borrowed.ensureSize(3, 2) && borrowed.fbo.bits == buffer.data);
    assert(borrowed.fbo.bpl == 12 && borrowed.reservedWidth == 2);
}

void testRootCanvas()
{
    uint32 pixels[16]{};
    ExWindow window;
    window.init("root", 8, 8);
    ExRegion painted(ExBox(1, 1, 2, 2));
    assert(window.render() && window.render(painted) && painted.empty());
    auto* const canvas = new ExCanvas;
    window.canvas = canvas;
    int draws = 0;
    window.drawFunc = ExDrawFunc(&Panel::draw, &draws);
    painted.setRect(ExBox(1, 1, 2, 2));
    assert(!canvas->isReady() && !canvas->covers(ExBox(0, 0, 1, 1)));
    assert(window.render(painted) && canvas->frameFailed() && painted.empty());
    assert(canvas->init(4, 4, {pixels, sizeof(pixels)}));
    assert(canvas->isReady() && !canvas->covers(ExBox(0, 0, 8, 8)));
    assert(window.render(painted) && canvas->frameFailed() && painted.empty() && !draws);
    canvas->deleteMemGC();
    assert(canvas->init(12, 10) && canvas->covers(ExBox(0, 0, 8, 8)));
    assert(!canvas->covers(ExBox(0)) && !canvas->covers(ExBox(-1, 0, 2, 2)));
    assert(!window.render(painted) && !canvas->frameFailed());
    assert(painted == ExBox(0, 0, 8, 8) && draws == 1);
    // Check an ordinary damage pass too, without a geometry change.
    assert(canvas->resize(4, 4));
    assert(window.render(painted) && painted.empty() && draws == 1);
    assert(canvas->resize(8, 8));
    assert(!window.render(painted) && painted == ExBox(0, 0, 8, 8) && draws == 2);
    window.destroy();
}

void testCanvasOrigin()
{
    ExCanvas canvas;
    canvas.origin.set(INT32_MIN, INT32_MIN);
    assert(canvas.init(8, 8));
    assert(canvas.covers(canvas.update.extent));
    assert(!canvas.covers(ExBox(INT32_MIN, INT32_MIN, INT32_MAX, INT32_MAX)));
    ExRegion damage(ExBox(INT32_MIN + 2, INT32_MIN + 3, INT32_MAX, INT32_MAX));
    {
        ExglCtx gl(&canvas, &damage);
        double l, t, r, b;
        gl.gc()->clipExtents(l, t, r, b);
        assert(l == INT32_MIN + 2 && t == INT32_MIN + 3);
        assert(r == INT32_MIN + 8 && b == INT32_MIN + 8);
        gl.set_source_rgb(1., 0., 0.);
        gl.paint();
    }
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            uint32 pixel = 0;
            assert(canvas.fbo.getPixel(x, y, pixel));
            assert(pixel == (x >= 2 && y >= 3 ? 0xffff0000U : 0U));
        }
    }
}

void testLayerReinit()
{
    Scene s(true);
    s.pane.setPos(ExPoint(32, 20));
    s.check();
    assert(s.pane.canvas->init(&s.pane));
    s.window.damage(ExBox(s.pane.area));
    s.check();
}

void translucent(void*, ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage)
{
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    const auto r = w->calcRect();
    if (canvas == w->canvas) {
        gl.set_source_rgba(1, 0, 0, .5);
        gl.paint();
        gl.set_source_rgb(0, 1, 0);
        gl.rectangle(r.x + 2, r.y + 2, r.w - 4, r.h - 4);
        gl.fill();
    } else {
        gl.set_source_surface(&w->canvas->fbo, r.x, r.y);
        gl.paint();
    }
    gl.restoreDraw();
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
        const auto& fbo = s.window.canvas->fbo;
        assert(reinterpret_cast<uint32*>(fbo.bits + 2 * fbo.bpl)[2] == 0xff800000U);
        assert(reinterpret_cast<uint32*>(fbo.bits + 3 * fbo.bpl)[3] == 0xff00ff00U);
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
    testCanvasStorage();
    testRootCanvas();
    testCanvasOrigin();
    testLayerReinit();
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
