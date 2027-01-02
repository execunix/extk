/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "demo_gl.h"
#include "view/drawing.h"
#include <excore.h>
#include <exgl.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace demo2 {
Res res;
}

namespace {
void check(bool ok) {
    if (!ok) {
        std::fputs("Text benchmark failed. Check the input fonts and renderer.\n", stderr);
        std::exit(EXIT_FAILURE);
    }
}

double cpuTime() {
    timespec now{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now)) std::abort();
    return now.tv_sec * 1.e6 + now.tv_nsec * .001;
}

template<class Draw>
double measure(Draw draw) {
    for (int i = 0; i < 300; ++i) draw();
    std::array<double, 11> times{};
    for (double& time : times) {
        const double start = cpuTime();
        for (int i = 0; i < 500; ++i) draw();
        time = (cpuTime() - start) / 500.;
    }
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

void compare(const char* backend) {
    ExCanvas canvas;
    check(canvas.init(360, 44));
    demo2::DemoGl gl(&canvas, nullptr);
    const ExglRect box(0, 0, 360, 44);
    const ExglColor white(1., 1., 1.);
    auto* const face = demo2::res.f.gothic.crf;
    check(face);
    for (const char* text : {"Move Left", u8"\uac00\uaca9 12,500\uc6d0 (VAT \ud3ec\ud568)"}) {
        if (exglFontBytes() && !exglHasGlyphs(text)) continue;
#if CONF_CAIRO
        cairo_set_font_face(gl, face);
        cairo_set_font_size(gl, 16.);
#else
        gl.set_font(face, 16.);
#endif
        const auto at = ExglText::align(gl.textMetrics(text), box);
        demo2::AppTextLayout line;
        check(line.shape(gl.gc(), text));
        const auto shaped = line.align(gl.gc(), box);
        demo2::AppTextCache cache;
        const double rect = measure([&] {
#if CONF_CAIRO
            cairo_set_font_face(gl, face);
            cairo_set_font_size(gl, 16.);
#else
            gl.set_font(face, 16.);
#endif
            exDrawText(gl, text, white, box);
        });
        const double point = measure([&] {
#if CONF_CAIRO
            cairo_set_font_face(gl, face);
            cairo_set_font_size(gl, 16.);
#else
            gl.set_font(face, 16.);
#endif
            exDrawText(gl, text, white, at);
        });
        const double fresh = measure([&] {
            demo2::drawText(gl, text, box, 16., white, 0U);
        });
        const double reused = measure([&] {
            demo2::drawText(gl, text, box, 16., white, 0U, false, &cache);
        });
#if CONF_CAIRO
        check(cairo_status(gl) == CAIRO_STATUS_SUCCESS);
#else
        check(gl.status() == ExglStatus::Ok);
#endif
        std::printf("%s,%s,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f\n", backend,
                    text[0] == 'M' ? "en" : "mixed", rect, point, fresh, reused, at.x, shaped.x);
    }
}
} // namespace

int main(int argc, char** argv) {
    auto& regular = demo2::res.f.gothic;
#if CONF_CAIRO
    (void)argc;
    (void)argv;
    AppGl::Face::initFtLib();
    check(regular.load("appdemo/res", "font/NanumGothic.ttf"));
    compare("Cairo");
    regular.destroy();
    AppGl::Face::finiFtLib();
#else
    check(argc == 2);
    auto fonts = ExRes::makeIsolated();
    std::string error;
    check(fonts->loadFont("regular", "appdemo/res/font/NanumGothic.ttf", error));
    regular.crf = fonts->font("regular");
    compare("EXGL-FreeType");
    check(exglLoadFonts(argv[1]));
    regular.crf = exglFontFace(false);
    compare("EXGL-pack");
    exglFreeFonts();
#endif
}
