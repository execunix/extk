/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exscreen.h>

// The return type must be complete before other toolkit headers are included.
static_assert(noexcept(ExScreenTransform{}.matrix()));

#include <exwindow.h>
#include <cassert>

void testScreen()
{
    const ExBox panel(0, 0, 480, 800);
    const ExPoint origins[] = {{0, 0}, {479, 0}, {479, 799}, {0, 799}};
    for (int32 turn = 0; turn < 4; ++turn) {
        ExScreenTransform screen(480, 800, turn * 90);
        const ExSize size = screen.logicalSize();
        assert(size == ((turn % 2) ? ExSize(800, 480) : ExSize(480, 800)));
        assert(screen.toPhysical(ExPoint(0)) == origins[turn]);
        const ExBox full(0, 0, size.w, size.h);
        const ExBox partial(1, 2, 200, 76);
        const ExPoint pixels[] = {{0, 0}, {size.w - 1, 0}, {0, size.h - 1},
                                  {size.w - 1, size.h - 1}, full.center()};
        for (int flip = 0; flip < 4; ++flip) {
            screen.setFlip((flip & 1) != 0, (flip & 2) != 0);
            assert(screen.toPhysical(full) == panel);
            assert(screen.toLogical(panel) == full);
            assert(screen.toLogical(screen.toPhysical(partial)) == partial);
            const ExglMatrix m = screen.matrix();
            for (const ExPoint& point : pixels) {
                const ExPoint mapped = screen.toPhysical(point);
                assert(panel.contain(mapped));
                assert(screen.toLogical(mapped) == point);
                const ExBox cell(point.x, point.y, point.x + 1, point.y + 1);
                assert(screen.toPhysical(cell).u.ul == mapped);
                // Rendering transforms pixel centers, touch input uses pixel indices.
                const double x = point.x + 0.5;
                const double y = point.y + 0.5;
                assert(m.xx() * x + m.xy() * y + m.x0() == mapped.x + 0.5);
                assert(m.yx() * x + m.yy() * y + m.y0() == mapped.y + 0.5);
            }
        }
    }

    ExWindow window;
    window.init("screen", 800, 480);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    window.canvas->update.setEmpty(); // Isolate the initial exposure from culling.
    ExRegion painted;
    window.render(painted);
    assert(painted == ExBox(0, 0, 800, 480)); // includes initial exposure from culling

    const ExBox clock(600, 0, 800, 44);
    const ExBox status(520, 450, 800, 480);
    window.damage(clock);
    window.damage(status);
    window.render(painted);
    assert(window.canvas->update.empty());
    assert(painted.n_boxes == 2 && painted.boxes[0] == clock && painted.boxes[1] == status);
    window.render(painted);
    assert(painted.empty());

    window.damage(ExBox(-5, -5, 6, 8));
    window.damage(ExBox(900, 100, 910, 110));
    window.render(painted);
    assert(painted == ExBox(0, 0, 6, 8));

    // A moved child adds *both* rectangles during culling, even without damage().
    ExWidget child;
    const ExRect start(10, 20, 8, 6);
    child.init(&window, "moving", &start);
    window.render(painted);
    assert(painted == ExBox(start));
    child.setPos(ExPoint(300, 400));
    window.render(painted);
    assert(painted.n_boxes == 2 && painted.boxes[0] == ExBox(start));
    assert(painted.boxes[1] == ExBox(300, 400, 308, 406));
    child.destroy();
}
