# Measuring dedicated canvas performance

[한국어](../03_ExRender_Performance_Guide.md)

[Development notes](README.md) · [Using and troubleshooting OwnGC](05_ExRender_Advanced_Guide.md) · [Potential optimizations and how to test them](06_ExRender_Performance_Code_Recommendations.md)

When a panel moves, its dedicated canvas (OwnGC) lets the renderer composite saved pixels onto the parent without redrawing the contents. Does that make updates faster? This experiment measures **content draws, composites onto the parent, rendering time, and extra pixel buffer space**. For a simple solid-color panel, compositing the saved image can take longer than filling the panel again.

---
## 1. What does the benchmark measure?

In `8eb306e`, [ExRender](../../../libex2/extk/exrender.cpp) separated the region to redraw inside a dedicated canvas from `copyRgn`, the region to composite onto the parent. [ExWindow::render(painted)](../../../libex2/extk/exwindow.cpp#L640) also reports the region updated in `ExWindow` for the current frame. This example uses the current implementation to compare direct drawing and a dedicated canvas for the same panel.

**Even if a panel moves the same distance, changes to its contents affect cache reuse.** The `move` and `color+move` cases update the same area in the window. Compare `fills` to see whether the renderer redrew the panel contents. See also [when cached pixels can be reused](02_ExRender_OwnGC_Analysis.md#4-when-cached-pixels-can-no-longer-be-reused) and the [example of overlapping widgets](04_ExRender_Visual_Analysis.md).

---
## 2. Test conditions

Place one opaque 48 × 32 pixel panel on a black 128 × 80 pixel `ExWindow`. The panel starts green with its top-left corner at (8, 12). Each test combination starts with a fresh widget tree.

| Input | Changes to apply to panels | `painted` to verify every frame |
| --- | --- | --- |
| `move` | Let y be 12 and alternate between 24 and 8. | `[8, 72) × [12, 44)`, 2,048 pixels with the new location combined. |
| `color` | Set the position, alternate red and green, and then call `damage()`. | The panel itself is the `[8, 56) × [12, 44)`, 1,536 pixels. |
| `color+move` | Change the color, call `damage()`, and move on to the same frame. | Same as `move` is 2,048 pixels. You should see the changed color in the new location. |
| `idle` | Draw the first screen and don't change anything. | Empty area. Neither method draws or composites panels. |

`plain` directly to the window canvas and `own` to add `Ex_HasOwnGC` and dedicated canvas to the panel. Both use the same [The drawing path.](../../../libex2/extk/exrender.cpp). `render4MT()` is also a compatible entry point to call `render()`.

---
## 3. Building and running the example

Run on Linux x86-64 host `extk-1.2/`. Use the default `OUTDIR` without activating the SDK. Get ready for GNU Make, g++ with C++17 support, pkg-config, and project development packages. [Core Static Library Makefile](../../../libex2/target-ar/Makefile) and [Build settings](../../../mkcore/config.mk).

The commands below extract the first C++ block in this note into a temporary directory, compile it, and run it. The compiler flag `-DCONF_X11` matches the `CONF_X11=y` build. The example opens no native window, so it runs without an X server.

```sh
(
    set -eu
    make -C libex2/target-ar -j4 CONF_X11=y RELEASE_BUILD=y all
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/en/03_ExRender_Performance_Guide.md > "$work/bench.cpp"
    g++ -std=c++17 -Wall -O2 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp \
        "$work/bench.cpp" out/rel/libex2_x11_x64.a \
        $(pkg-config --libs cairo x11 libjpeg libpng freetype2) -pthread \
        -o "$work/bench"
    DISPLAY= "$work/bench"
    rm "$work/bench.cpp" "$work/bench"
    rmdir "$work"
)
```

On success, the program prints eight lines from `plain move` through `own idle`. It checks initialization, pixels, update regions, draw and composite counts, and the final idle frame. If a check fails, the program reports the failing combination on standard error and exits with a nonzero status. The temporary files remain available for diagnosis.

---
## 4. Benchmark code

Measure 256 frames after excluding the initial render and 32 warm-up frames. Use `steady_clock` to time each call to [`ExWindow::render(painted)`](../../refdoc/en/api/ExWindow.md#render). Change state and check pixels outside the timed interval. Keep `painted` separate from `window.canvas->update`.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <appgl.h>
#include <cairo/cairo.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>

struct Scene {
    ExWindow window;
    ExWidget panel;
    int fills = 0, copies = 0;

    ~Scene() { window.destroy(); }

    void draw(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
        if (!target->prepare<AppGl>()) return;
        AppGl& gl = target->gc<AppGl>();
        if (!gl.saveDraw()) return;
        cairo_identity_matrix(gl);
        gl.clip(damage);
        if (w == &window) {
            cairo_set_source_rgb(gl, 0, 0, 0);
        } else if (panel.canvas && target != panel.canvas) {
            ++copies;
            const auto r = panel.calcRect();
            cairo_set_source_surface(gl, AppGl::surface(panel.canvas->fbo).get(), r.x, r.y);
        } else {
            ++fills;
            cairo_set_source_rgb(gl, panel.value, 1 - panel.value, 0);
        }
        cairo_paint(gl);
        gl.restoreDraw();
    }

    bool init(bool own) {
        window.init("bench", 128, 80);
        const ExRect r(8, 12, 48, 32);
        panel.init(&window, "panel", &r);
        panel.value = 0;
        window.drawFunc = ExDrawFunc(this, &Scene::draw);
        panel.drawFunc = ExDrawFunc(this, &Scene::draw);
        panel.setOpaque(true);
        window.canvas = new ExCanvas;
        if (!window.canvas->init(&window)) return false;
        if (own) {
            panel.canvas = new ExCanvas;
            if (!panel.canvas->init(&panel)) return false;
            panel.setFlags(Ex_HasOwnGC);
        }
        window.render();
        return true;
    }

    bool check() const {
        const auto& image = window.canvas->fbo;
        const ExBox box(panel.area);
        const uint32 color = panel.value ? 0xffff0000U : 0xff00ff00U;
        for (int y = 0; y < image.height; ++y) {
            const auto* row = reinterpret_cast<const uint32*>(image.bits + y * image.bpl);
            for (int x = 0; x < image.width; ++x) {
                if (row[x] != (box.contain(x, y) ? color : 0xff000000U)) return false;
            }
        }
        return true;
    }
};

struct Scenario {
    const char* name;
    bool recolor;
    bool move;
};

bool run(bool own, const Scenario& action) {
    Scene s;
    if (!s.init(own)) return false;
    using Clock = std::chrono::steady_clock;
    constexpr int warm = 32, count = 256;
    std::array<long long, count> ns{};
    ExRegion painted;
    for (int i = 0; i < warm + count; ++i) {
        if (i == warm) s.fills = s.copies = 0;
        if (action.recolor) {
            s.panel.value ^= 1;
            s.panel.damage();
        }
        if (action.move) s.panel.setPos(ExPoint(i % 2 ? 8 : 24, 12));
        const auto start = Clock::now();
        s.window.render(painted);
        const auto elapsed = Clock::now() - start;
        if (!s.check()) return false;
        if (action.move || action.recolor) {
            if (!(painted == ExBox(8, 12, action.move ? 72 : 56, 44))) return false;
        } else if (!painted.empty()) {
            return false;
        }
        if (i >= warm) {
            ns[i - warm] = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
        }
    }
    s.window.render(painted);
    const int framesChanged = action.move || action.recolor ? count : 0;
    const int expectedFills = own && !action.recolor ? 0 : framesChanged;
    const int expectedCopies = own ? framesChanged : 0;
    if (!painted.empty() || s.fills != expectedFills || s.copies != expectedCopies) return false;
    std::sort(ns.begin(), ns.end());
    const auto* gc = s.panel.canvas;
    std::printf("%s %s p50=%lld p95=%lld ns fills=%d copies=%d extra=%zu B\n",
                own ? "own" : "plain", action.name,
                ns[(count * 50 + 99) / 100 - 1], ns[(count * 95 + 99) / 100 - 1],
                s.fills, s.copies, gc ? gc->fbo.getBitsSize() : size_t{0});
    return true;
}

int main() {
    constexpr Scenario actions[] = {
        {"move", false, true}, {"color", true, false},
        {"color+move", true, true}, {"idle", false, false}
    };
    for (const auto& action : actions) {
        for (const bool own : {false, true}) {
            if (!run(own, action)) {
                std::fprintf(stderr, "check failed: own=%d action=%s\n", own, action.name);
                return EXIT_FAILURE;
            }
        }
    }
}
```

---
## 5. Interpreting the results

- Sort the 256 measurements in ascending order. `p50` is the 128th value and `p95` is the 244th. The unit is nanoseconds (ns) per call. Reporting nanoseconds does not guarantee that the clock has nanosecond resolution.
- `fills` counts direct color fills of the panel and `copies` counts composites of its dedicated image onto the parent. Rendering time includes background drawing, which neither counter tracks.
- `extra` reports the panel's dedicated image size in bytes (B), as returned by [`ExImage::getBitsSize()`](../../../libex2/extk/eximage.h). It equals the actual row stride `bpl` times the height. It excludes the shared window image, Cairo objects, region arrays, and allocator overhead.

### 5.1. Measurements for the current implementation

Measurements on December 21, 2026 used a working tree based on `36224a9` on `dev-test`, including listener changes. The [renderer source](../../../libex2/extk/exrender.cpp) matches `8eb306e`. The test ran entirely on an in-memory canvas with the static X11 library on x86-64 Linux, Intel Xeon Gold 5420+, g++ 14.2.0, Cairo 1.18.4, C++17, and `-O2`.

Replace `DISPLAY= "$work/bench"` in the build commands above with the following loop to run the same sequence nine times. We used Linux `taskset` to pin the benchmark to logical CPU 7 on this host. Run `taskset -cp $$` to see which CPUs are available on another system.

```sh
for run in 1 2 3 4 5 6 7 8 9; do
    DISPLAY= taskset -c 7 "$work/bench"
done
```

The p50 and p95 columns each report the median of the nine values for that percentile. Counts are totals for one run, excluding warm-up. All nine runs passed the pixel, update region, and operation count checks.

| Case | p50 (ns) | p95 (ns) | `fills` (calls) | `copies` (calls) | `extra` (B) |
| --- | ---: | ---: | ---: | ---: | ---: |
| `plain move` | 2,338 | 2,473 | 256 | 0 | 0 |
| `own move` | 3,238 | 3,713 | 0 | 256 | 6,144 |
| `plain color` | 1,145 | 1,228 | 256 | 0 | 0 |
| `own color` | 3,866 | 4,124 | 256 | 256 | 6,144 |
| `plain color+move` | 2,311 | 2,416 | 256 | 0 | 0 |
| `own color+move` | 5,091 | 5,393 | 256 | 256 | 6,144 |
| `plain idle` | 33 | 40 | 0 | 0 | 0 |
| `own idle` | 34 | 36 | 0 | 0 | 6,144 |

- **Movement only.** The `own move` case skipped all 256 fills. It still composited the panel onto the parent 256 times and restored the background at the old position. In this solid-color scene, p50 was 900 ns higher than with direct drawing.
- **Color and position changed together.** A pending [update requested before the move](../../../libex2/extk/exrender.cpp#L105) makes the renderer redraw the dedicated canvas at the new position. Both `own color+move` and `own move` updated 2,048 pixels in `ExWindow`, but `own color+move` also filled the panel every time. Several operations contribute to the difference, including clearing and repainting the dedicated buffer.
- **No changes.** The [renderer entry point](../../../libex2/extk/exrender.cpp#L212) skips both occlusion calculations and drawing. A call and a clock read still take time on an empty frame. The dedicated canvas retains its 6,144 B buffer.

The previous results came from a single run on an AMD Ryzen 7 PRO 4750G with x86-64 Linux, g++ 13.3.0, Cairo 1.18.0, `-O2`, and a static X11 build. CPU frequency and load varied. For movement, p50/p95 was 1,854/1,913 ns with direct drawing and 2,715/3,036 ns with a dedicated canvas. For color changes, the corresponding results were 902/932 ns and 3,156/3,196 ns. The difference between hosts cannot establish a speedup from code changes.

---
## 6. Extending the test to a real display

1. **Vary the measurement order.** Run several times on the same host and reverse the order of `plain` and `own`. Record the CPU, compiler, Cairo version, optimization flags, screen size, and p50 and p95 for each run. Reading the full image for verification every frame can affect the next frame's cache state.
2. **Isolate the source of the cost.** Keep the movement path and panel size fixed and replace the solid fill with text and shapes from the actual app. Adapt `check()` to the new drawing or compare with a reference image drawn directly. See [separating region calculations from drawing costs](06_ExRender_Performance_Code_Recommendations.md).
3. **Time display output separately.** This example measures drawing to an in-memory canvas. After rendering, [`LcdOut::onFlush()`](../../../appdemo2/src/lcdout.cpp) clips the output and sends it to the display. Measure the entire operation and `render(painted)` separately in the app to isolate the transfer cost. An output request may return before the display finishes updating, so do not report the reciprocal of the measured time as device FPS.

[ExRender API](../../refdoc/en/api/ExRender.md) · [Pixel regression test](../../../libex2/exux/tests/render.cpp) · [OwnGC Application and Diagnosis](05_ExRender_Advanced_Guide.md)
