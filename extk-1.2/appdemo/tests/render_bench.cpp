/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Offscreen, single-threaded appdemo drawing benchmark. See render_bench.sh.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <new>
#include "view/wndmain.h"
#include "env.h"
#include "res.h"

#ifdef RENDER_COUNT
#include "render_alloc.h"
#endif

namespace {
constexpr int width = 800, height = 480;
enum Work { Full, Button, Title, Toy, Image,
#ifdef RENDER_PROFILE
            Copy, Overlay, Mid, Low, General, High, Varying, Mixed, Mixed173, Scroll, Direct, Surface, Gray, Zoom,
#endif
            Count };
const char* const names[Count] = {
    "full", "button", "title", "toy", "image",
#ifdef RENDER_PROFILE
    "copy", "over75", "over128", "over37", "over173", "over229", "varying",
    "mixed", "mixed173", "scroll", "direct", "surface", "gray", "zoom",
#endif
};

// Use fixed positions and real callbacks, without event delivery, layout, culling
// or I/O in the tested loop. Match the demo's own layer order in each repair.
struct Scene {
    ExCanvas canvas;
#ifdef RENDER_PROFILE
    ExCanvas mixed;
#endif
    WndMain win;
    ExWidget menu[5];
    ExWidget* buttons[17];
    ExRegion full{ExBox(0, 0, width, height)};
    ExRegion title, toy, bar, items[5], panes[3], keys[17];

    void place(ExWidget& w, int x, int y, int dx, int dy) {
        w.area.set(x, y, dx, dy);
        win.attachTail(&w);
    }
    bool init() {
        if (!canvas.init(width, height) || canvas.gc.bpl != width * 4 ||
            !res.f.gothic.crf || !res.f.gothic_B.crf || !res.i.bg0.bits || !res.i.bg1.crs ||
            res.i.bg0.width < width || res.i.bg0.height < height ||
            res.i.bg1.width < width || res.i.bg1.height < height) return false;
#ifdef RENDER_PROFILE
        if (!mixed.init(width, height) || mixed.gc.bpl != width * 4) return false;
#ifndef EX_RENDER_EXGL
        cr_surface_flush(mixed.gc.crs);
#endif
        auto* pixels = reinterpret_cast<uint32*>(mixed.gc.bits);
        for (unsigned i = 0; i < width*height; ++i) {
            const unsigned a = (73*i + i/width) & 255;
            pixels[i] = (a << 24) | ((a/2) << 16) | ((a/3) << 8) | a;
        }
#ifndef EX_RENDER_EXGL
        cr_surface_mark_dirty_rectangle(mixed.gc.crs, 0, 0, width, height);
#endif
#endif
        win.area.set(0, 0, width, height);
        place(win.wgtBkgd, 0, 0, width, height);
        place(win.wgtTitle, 0, 0, width, 36);
        win.wgtTitle.setTitle(u8"Welcome to Rectangles and Callbacks \uc138\uacc4\ub85c...");
        place(win.wgtMenu, 0, 36, width, 30);
        const char* labels[] = {"File", "Edit", "View", "Window", "Help"};
        for (int i = 0; i < 5; ++i) {
            Menu* m = win.wgtMenu.rootMenu.add(labels[i], i);
            ExCairo::text_extent(canvas.cr, res.f.gothic.crf, 12., labels[i], &m->extents);
            place(menu[i], i * 80, 36, 80, 30);
            menu[i].setData(m);
        }
        place(win.toy, 160, 188, 480, 80);
        place(win.panes[0], 16, 416, 768, 48);
        place(win.panes[1], 16, 80, 136, 320);
        place(win.panes[2], 648, 80, 136, 320);
        win.panes[0].setFlags(Ex_Opaque);
        int n = 0;
        for (int p = 0; p < 3; ++p) {
            ExWidget* row = p == 0 ? win.btns0 : p == 1 ? win.btns1 : win.btns2;
            for (int i = 0; i < (p ? 6 : 5); ++i) {
                if (p) place(row[i], p == 1 ? 28 : 660, 92 + 52 * i, 112, 36);
                else place(row[i], 32 + 150 * i, 420, 136, 40);
                char label[24];
                snprintf(label, sizeof label, "btns%d-%d", p, i);
                row[i].setName(label);
                // The demo derives normal border colours from addresses. Select
                // repeatable states, avoiding ASLR-induced cross-run differences.
                row[i].setFlags(i ? Ex_ButPressed : Ex_Focused);
                buttons[n++] = &row[i];
            }
        }
        ExRender::Culling4ST cull;
        cull.visit(&win, true, &canvas);
        while (auto* w = win.getChildHead()) w->detachParent();
        title.setRect(win.wgtTitle.calcBox());
        toy.setRect(win.toy.calcBox());
        bar.setRect(win.wgtMenu.calcBox());
        for (int i = 0; i < 5; ++i) items[i].setRect(menu[i].calcBox());
        for (int i = 0; i < 3; ++i) panes[i].setRect(win.panes[i].calcBox());
        for (int i = 0; i < 17; ++i) keys[i].setRect(buttons[i]->calcBox());
        return keys[5].extent.l == 28 && keys[5].extent.t == 92 && toy.extent.l == 160;
    }

    // Start each isolated blend with the same background, even after warm-up.
    // The caller invokes this outside the timer.
    void prepare(Work kind) {
#ifdef RENDER_PROFILE
        if (kind > Copy) draw(Copy, 0);
#else
        (void)kind;
#endif
    }

    void draw(Work kind, int frame) {
#ifdef RENDER_PROFILE
        // Isolate one operation. The measured draw does not reset the target.
        if (kind == Direct || kind == Gray || kind == Zoom) {
            cr_surface_flush(canvas.gc.crs);
            if (kind == Direct) {
                cr_surface_flush(mixed.gc.crs);
                canvas.gc.blitAlphaOver(0, 0, width, height, &mixed.gc, 0, 0);
            } else if (kind == Gray) {
                if (!canvas.gc.grayscale())
                    std::abort();
            } else {
                const ExBox crop(100, 70, 500, 310);
                if (!canvas.gc.scaleFrom(res.i.bg1, &crop))
                    std::abort();
            }
            cr_surface_mark_dirty(canvas.gc.crs);
            return;
        }
        if (kind > Copy) {
            {
                ExCairo cr(&canvas, &full);
                const bool perPixel = kind == Mixed || kind == Mixed173 || kind == Surface;
                auto* src = perPixel ? mixed.gc.crs : res.i.bg1.crs;
                cr_set_source_surface(cr, src, kind == Scroll ? -.5 : 0., 0.);
                double opacity = .75;
                switch (kind) {
                case Low: opacity = 37./255; break;
                case Mid: opacity = 128./255; break;
                case General:
                case Mixed173: opacity = 173./255; break;
                case High: opacity = 229./255; break;
                case Varying: opacity = (1+(73*frame+12)%254)/255.; break;
                default: break;
                }
                if (kind == Surface)
                    cr_paint(cr);
                else
                    cr_paint_with_alpha(cr, opacity);
            }
#ifndef EX_RENDER_EXGL
            cr_surface_flush(canvas.gc.crs);
#endif
            return;
        }
#endif
        const ExRegion& clip = kind == Button ? keys[5] : kind == Title ? title :
                               kind == Toy ? toy : full;
        const ExBox& b = clip.extent;
#ifndef EX_RENDER_EXGL
        cr_surface_flush(canvas.gc.crs);
#endif
        canvas.gc.blitRgb(b.l, b.t, b.width(), b.height(), &res.i.bg0, b.l, b.t);
#ifndef EX_RENDER_EXGL
        cr_surface_mark_dirty_rectangle(canvas.gc.crs, b.l, b.t, b.width(), b.height());
#endif
#ifdef RENDER_PROFILE
        if (kind == Copy) return;
#endif
        win.onDrawBkgd(&canvas, &win.wgtBkgd, &clip);
        if (kind == Full || kind == Title)
            win.wgtTitle.onDrawTitle(&canvas, &win.wgtTitle, &title);
        if (kind == Full) {
            win.wgtMenu.onDrawMenuBarBkgd(&canvas, &win.wgtMenu, &bar);
            for (int i = 0; i < 5; ++i)
                win.wgtMenu.onDrawMenuBar(&canvas, &menu[i], &items[i]);
            for (int i = 0; i < 3; ++i)
                win.onDrawPane(&canvas, &win.panes[i], &panes[i]);
        }
        if (kind == Full || kind == Button) {
            buttons[5]->setFlags(Ex_PtrEntered, frame & 1 ? Ex_PtrEntered : 0);
            if (kind == Button) win.onDrawPane(&canvas, &win.panes[1], &keys[5]);
            for (int i = kind == Button ? 5 : 0; i < (kind == Button ? 6 : 17); ++i)
                win.onDrawBtns(&canvas, buttons[i], &keys[i]);
        }
        if (kind == Full || kind == Toy) {
            win.toyFrame.text = (frame / 16) % 2;
            win.toyFrame.alpha = .85f;
            win.toyFrame.scale = 1.f + (frame % 8) * .025f;
            win.toyFrame.delta = (frame % 9 - 4) * .125f;
            win.onDrawToy(&canvas, &win.toy, &toy);
        }
#ifndef EX_RENDER_EXGL
        cr_surface_flush(canvas.gc.crs);
#endif
    }
};

#ifndef RENDER_COUNT
long long now() {
    timespec stamp;
    clock_gettime(CLOCK_MONOTONIC_RAW, &stamp);
    return stamp.tv_sec * 1000000000LL + stamp.tv_nsec;
}

void memory(const char* stage) {
    FILE* f = fopen("/proc/self/smaps_rollup", "r");
    if (!f) std::abort();
    long rss = 0, pss = 0, clean = 0, dirty = 0;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        sscanf(line, "Rss: %ld", &rss);
        sscanf(line, "Pss: %ld", &pss);
        sscanf(line, "Private_Clean: %ld", &clean);
        sscanf(line, "Private_Dirty: %ld", &dirty);
    }
    fclose(f);
    if (!rss || !pss) std::abort();
    printf("mem,%s,%ld,%ld,%ld\n", stage, rss, pss, clean + dirty);
}
#endif

bool measure(Scene& s, const char* path) {
#ifdef RENDER_COUNT
    (void)path;
    void* (*volatile alloc)(size_t) = malloc;
    counting = true;
    void* p = alloc(17);
    void* q = ::operator new(19);
    ::operator delete(q);
    free(p);
    counting = false;
    if (allocations != 2 || releases != 2 || bytes != 36) return false;
    for (int t = -1; t < Count; ++t) {
        if (t == 0) {
            for (int i = 0; i < 24; ++i) s.draw(Full, i);
        }
        allocations = releases = bytes = 0;
        const int n = t == -1 ? 1 : 64;
        counting = true;
        const auto kind = t == -1 ? Full : Work(t);
        for (int i = 0; i < n; ++i) {
            s.prepare(kind);
            s.draw(kind, i);
        }
        counting = false;
        printf("alloc,%s,%d,%zu,%zu,%zu\n", t == -1 ? "first" : names[t],
               n, allocations, releases, bytes);
    }
#else
    memory("ready");
    for (int i = 0; i < 24; ++i) s.draw(Full, i);
    memory("warm");
    constexpr int samples = 96;
    long long durations[Count][samples];
    for (int t = 0; t < Count; ++t) {
        for (int i = 0; i < 8; ++i) {
            s.prepare(Work(t));
            s.draw(Work(t), i);
        }
        for (int i = 0; i < samples; ++i) {
            s.prepare(Work(t));
            auto start = now();
            s.draw(Work(t), i);
            durations[t][i] = now() - start;
        }
    }
    memory("end");
    for (int t = 0; t < Count; ++t)
        for (int i = 0; i < samples; ++i)
            printf("time,%s,%d,%lld\n", names[t], i, durations[t][i]);

    if (path) {
#ifdef RENDER_PROFILE
        // Save single operations outside the measurement interval.
        for (Work kind : {General, Mixed173, Direct, Surface, Gray, Zoom}) {
            s.prepare(kind);
            s.draw(kind, 0);
            char filename[4096];
            const int len = snprintf(filename, sizeof filename, "%s.%s", path, names[kind]);
            if (len < 0 || size_t(len) >= sizeof filename) return false;
            FILE* image = fopen(filename, "wb");
            if (!image) return false;
            const auto written = fwrite(s.canvas.gc.bits, width*4, height, image);
            if (fclose(image) || written != height) return false;
        }
#endif
        s.draw(Full, 5);
        FILE* f = fopen(path, "w+b");
        if (!f) return false;
        const auto n = fwrite(s.canvas.gc.bits, width * 4, height, f);
        if (n != height) { fclose(f); return false; }
        // Frame 4 differs only in button state and toy text. Repair those
        // layers and the title, then compare with the full rendering of 5.
        rewind(f);
        s.draw(Full, 4);
        s.draw(Button, 5);
        s.draw(Toy, 5);
        s.draw(Title, 5);
        uint8 row[width * 4];
        int worst = 0;
        for (int y = 0; y < height; ++y) {
            if (fread(row, sizeof row, 1, f) != 1) { fclose(f); return false; }
            const uint8* p = s.canvas.gc.bits + y * sizeof row;
            for (size_t i = 0; i < sizeof row; ++i) {
                int delta = std::abs(int(row[i]) - int(p[i]));
                if (delta > worst) worst = delta;
            }
        }
        printf("repair,%d\n", worst);
        if (fclose(f)) return false;
    }
#endif
#ifdef EX_RENDER_EXGL
    return !exglRegionFailed() && s.canvas.cr->target == &s.canvas.gc;
#else
    return cr_status(s.canvas.cr) == CR_STATUS_SUCCESS;
#endif
}
} // namespace

int main(int argc, char** argv) {
    // Diagnostics use unbuffered writes and can split a buffered CSV line.
    dprint_verbose = -1;
    env.cwd = "."; // run in appdemo/
    if (!initRes()) return 2;
    bool ok;
    {
        Scene scene;
        ok = scene.init() && measure(scene, argc > 1 ? argv[1] : nullptr);
    }
    finiRes();
    return ok ? 0 : 3;
}
