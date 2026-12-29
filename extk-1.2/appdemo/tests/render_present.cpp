/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Cairo is linked only into this host-side test as a reference.
// From extk-1.2, compile with
// g++ -std=c++17 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk appdemo/tests/render_present.cpp libex2/exgl/exglpresent.cpp libex2/extk/{exscreen,exgeomet}.cpp $(pkg-config --cflags --libs cairo) -o /tmp/render_present
#include "../../appcommon/appgl.h"
#include <exglpresent.h>
#include <cairo.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

int main()
{
    constexpr int sw = 19, sh = 17, sp = 20;
    constexpr int dw = 18, dh = 10, dp = 21;
    uint32 src[sp * sh]{}, dst[dp * dh], ref[dp * dh];
    for (unsigned i = 0; i < sp * sh; ++i) {
        const unsigned a = i < sp ? 255 : ((i * 73) & 255);
        src[i] = (a << 24) | ((a / 2) << 16) | ((a / 3) << 8) | a;
    }
    auto* sb = reinterpret_cast<uint8*>(src);
    auto* db = reinterpret_cast<uint8*>(dst);
    auto* rb = reinterpret_cast<uint8*>(ref);
    auto* source = cairo_image_surface_create_for_data(sb, CAIRO_FORMAT_ARGB32, sw, sh, sp * 4);
    const ExBox clips[] = {
        {-4, -5, 40, 32}, {1, 2, 11, 6}, {15, 1, 25, 20}, {10, 8, 11, 9},
        {0, 0, 1, 1}, {20, 21, 22, 23}, {0, 0, 0, 0}
    };
    ExglPresenter presenter;
    unsigned count = 0;
    for (int degrees : {0, 90, 180, 270, -90}) {
        for (bool centered : {false, true}) {
            assert(presenter.bind(db, dw, dh, dp * 4, degrees, centered));
            const bool swap = !centered && degrees % 180 != 0;
            for (const ExBox& clip : clips) {
                std::memset(dst, 0x7f, sizeof(dst));
                std::memcpy(ref, dst, sizeof(dst));
                auto* output = cairo_image_surface_create_for_data(rb, CAIRO_FORMAT_ARGB32, dw, dh, dp * 4);
                auto* cr = cairo_create(output);
                cairo_translate(cr, dw * 0.5, dh * 0.5);
                cairo_rotate(cr, degrees * (3.141592653589793 / 180.));
                cairo_translate(cr, (swap ? dh : dw) * -0.5, (swap ? dw : dh) * -0.5);
                cairo_rectangle(cr, clip.l, clip.t, clip.width(), clip.height());
                cairo_clip(cr);
                cairo_set_source_surface(cr, source, 0, 0);
                cairo_paint(cr);
                assert(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
                cairo_destroy(cr);
                cairo_surface_flush(output);
                cairo_surface_destroy(output);

                const ExBox painted = presenter.present(sb, sw, sh, sp * 4, clip);
                assert(std::memcmp(dst, ref, sizeof(dst)) == 0); // includes row padding
                if (!painted.empty())
                    assert(ExBox(0, 0, dw, dh).contain(painted));
                for (int y = 0; y < dh; ++y)
                    for (int x = 0; x < dw; ++x)
                        assert(ref[y * dp + x] == 0x7f7f7f7f || painted.contain(x, y));
                ++count;
            }
        }
    }
    cairo_surface_destroy(source);
    assert(presenter.present(sb, sw, sh, 4, clips[0]).empty());
    assert(!presenter.bind(db, dw, dh, dp * 4, 45));
    assert(presenter.present(sb, sw, sh, sp * 4, clips[0]).empty());
    assert(!presenter.bind(db, dw, dh, dp * 4 - 1, 0));
    assert(!presenter.bind(db + 1, dw, dh, dp * 4, 0));
    assert(!presenter.bind(db, dw, dh, (dw - 1) * 4, 0));
    std::printf("EXGL present PASS %u Cairo comparisons, invalid input checks\n", count);
}
