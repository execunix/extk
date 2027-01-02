/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Exercise the application's real fb0 flush path with an in-memory display.
#include "lcdout.h"
#include "env.h"
#include "view/wndtest.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

static void paint(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.set_source_rgb(1., 1., 1.);
    gl.paint();
    gl.set_source_rgb(1., 0., 0.);
    gl.rectangle(2., 3., 1., 1.);
    gl.fill();
    gl.restoreDraw();
}

extern "C" int __wrap_main(int argc, char** argv)
{
    assert(argc == 2);
    env.fb0_w = 80;
    env.fb0_h = 48;
    env.fb0_bpl = 4 * env.fb0_w;
    env.fb0_bpp = 32;
    for (const int angle : {0, 90, 180, 270, -90}) {
        const ExScreenTransform transform(env.fb0_w, env.fb0_h, angle);
        const ExSize size = transform.logicalSize();
        std::vector<uint32> panel(env.fb0_w * env.fb0_h);
        env.fb0_bits = reinterpret_cast<uint8*>(panel.data());
        // A long INI comment must not hide subsequent settings.
        std::ofstream(argv[1]) << '#' << std::string(300, 'x') << "\nfb0_rotate=" << angle << '\n';
        assert(loadEnv(argv[1]) && env.fb0_rotate == angle);
        WndMain window;
        assert(window.init("memory", size.w, size.h) == 0);
        window.canvas = new ExCanvas;
        assert(window.canvas->init(size.w, size.h));
        // Background and trace writes must also set alpha on a fresh canvas.
        const ExRegion area(ExBox(1, 1, 4, 4));
        uint32 pixel = 0;
        window.img_pt0.set(8, 8);
        window.onDrawBkgd(window.canvas, &window, &area);
        assert(window.canvas->fbo.getPixel(2, 2, pixel) && ExAValue(pixel) == 255);
        assert(window.canvas->fbo.fill(0));
        WndTest test;
        test.onDrawBkgd(window.canvas, &test, &area);
        assert(window.canvas->fbo.getPixel(2, 2, pixel) && ExAValue(pixel) == 255);
        assert(window.canvas->fbo.fill(0));
        window.onDrawTrap(window.canvas, &window, &area);
        assert(window.canvas->fbo.getPixel(1, 1, pixel) && ExAValue(pixel) == 255);
        assert(window.canvas->fbo.getPixel(2, 2, pixel) && !pixel);
        assert(window.canvas->fbo.getPixel(0, 0, pixel) && !pixel);
        window.drawFunc = ExDrawFunc(paint, static_cast<void*>(nullptr));
        window.setOpaque(true);
        assert(gLcdOut.init());
        gLcdOut.onFlush(&window, nullptr);
        assert(gLcdOut.fini());
        const ExPoint red = transform.toPhysical(ExPoint(2, 3));
        assert(panel[red.y * env.fb0_w + red.x] == 0xffff0000U);
        assert(std::count(panel.begin(), panel.end(), 0xffffffffU) == env.fb0_w * env.fb0_h - 1);
        window.destroy();
        env.fb0_bits = nullptr;
    }
    std::puts("appdemo fb0 rotation PASS");
    return 0;
}
