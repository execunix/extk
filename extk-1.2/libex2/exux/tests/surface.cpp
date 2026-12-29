/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exux2.h>
// Worker synchronization depends on the publish() calls inside assertions.
#undef NDEBUG
#include <cassert>
#include <future>
#include <thread>

namespace {
void blue(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    Exgl cr(canvas, damage);
    exgl_set_source_rgb(cr, 0., 0., 1.);
    exgl_paint(cr);
}

bool green(exgl_surface_t* image)
{
    exgl_t* cr = exgl_create(image);
    exgl_set_source_rgb(cr, 0., 1., 0.);
    exgl_paint(cr);
    const bool ok = exgl_status(cr) == EXGL_STATUS_SUCCESS;
    exgl_destroy(cr);
    return ok;
}

uint32& pixel(exgl_surface_t* image, int32 x, int32 y)
{
    uint8* row = exgl_image_surface_get_data(image) + y * exgl_image_surface_get_stride(image);
    return reinterpret_cast<uint32*>(row)[x];
}
}

void testSurface()
{
    ExWindow window;
    window.init("surface", 12, 8);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    window.drawFunc = ExDrawFunc(blue, static_cast<void*>(nullptr));
    window.setOpaque(true);
    exgl_surface_t* output = window.canvas->gc.crs;
    ExRegion painted;
    auto render = [&] {
        window.render(painted);
        exgl_surface_flush(output);
    };

    const ExRect area(2, 1, 6, 4);
    ExSurface surface;
    assert(!surface.present() && !surface.producer().publish(1, 1, green));
    surface.init(&window, "video", &area);
    auto producer = surface.producer();
    assert(!producer.publish(0, 1, green) && !producer.publish(1, -1, green));
    assert(!producer.publish(1, 1, {}));
    render();
    assert(pixel(output, 2, 1) == 0xff0000ffU);

    // Block the worker halfway through a new frame. The GUI can still
    // consume the last completed frame, skipping the first one.
    std::promise<void> started, finish;
    auto release = finish.get_future();
    std::thread worker([producer, &started, &release] {
        assert(producer.publish(6, 4, green));
        assert(producer.publish(1, 1, [](exgl_surface_t* image) {
            assert(image->bpp == 32);
            pixel(image, 0, 0) = 0x80800000U;
            return true;
        }));
        assert(producer.publish(3, 2, [&](exgl_surface_t* image) {
            pixel(image, 0, 0) = 0U;
            started.set_value();
            release.wait();
            return green(image);
        }));
    });
    started.get_future().wait();
    assert(!producer.publish(1, 1, green));
    render();
    assert(painted.empty()); // publishing cannot touch the GUI
    assert(surface.present() && !surface.present());
    render();
    assert(painted == ExBox(area));
    assert(pixel(output, 2, 1) == 0xff80007fU && pixel(output, 7, 4) == 0xff80007fU);
    assert(pixel(output, 1, 1) == 0xff0000ffU && pixel(output, 8, 4) == 0xff0000ffU);
    surface.setOpaque(true);
    render();
    assert(pixel(output, 2, 1) == 0xff800000U);
    finish.set_value();
    worker.join();

    // A failed paint or allocation must not displace the completed frame.
    assert(!producer.publish(1, 1, [](exgl_surface_t*) { return false; }));
    assert(!producer.publish(0x7fffffff, 2, green));
    assert(surface.present());
    surface.setSize(ExSize(8, 6));
    render();
    assert(pixel(output, 2, 1) == 0xff00ff00U && pixel(output, 9, 6) == 0xff00ff00U);
    pixel(output, 3, 2) = 0xffffffffU;
    exgl_surface_mark_dirty(output);
    window.damage(ExBox(2, 1, 3, 2));
    render();
    assert(pixel(output, 3, 2) == 0xffffffffU); // outside the damage clip

    // Reusing both spare images cannot change a repaint of the current front.
    for (int i = 1; i <= 6; ++i) {
        assert(producer.publish(1, 1, [i](exgl_surface_t* image) {
            pixel(image, 0, 0) = 0xff000000U | i;
            return true;
        }));
    }
    surface.damage();
    render();
    assert(pixel(output, 3, 2) == 0xff00ff00U);
    assert(surface.present());
    render();
    assert(pixel(output, 3, 2) == 0xff000006U);

    // Parent destruction retires this handle even while a callback holds
    // the old buffers. Reinitializing the same widget creates a fresh queue.
    std::promise<void> painting, resume;
    auto resumed = resume.get_future();
    std::thread late([producer, &painting, &resumed] {
        assert(!producer.publish(2, 2, [&](exgl_surface_t* image) {
            painting.set_value();
            resumed.wait();
            return green(image);
        }));
    });
    painting.get_future().wait();
    window.destroy();
    assert(!surface.present());
    surface.init(nullptr, "next", &area);
    assert(surface.producer().publish(2, 2, green));
    resume.set_value();
    late.join();
    assert(!producer.publish(1, 1, green));
    assert(surface.present() && !surface.present());
    surface.destroy();
}
