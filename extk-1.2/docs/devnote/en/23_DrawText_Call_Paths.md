# exDrawText call paths and layout reuse

[한국어](../23_DrawText_Call_Paths.md)

[Development notes](README.md) · [Previous note 22](22_Integrated_Design.md) · [AppGl](../../refdoc/en/api/AppGl.md#exdrawtext) · [ExglText](../../refdoc/en/api/ExglText.md) · [ExTextLayout](../../refdoc/en/api/ExTextLayout.md) · [Benchmark](../text/bench.cpp) · [Run script](../text/run.sh) · [Measurements](../text/results.csv)

2027-01-01 · EXTK 1.2 working tree based on `3ffb223f` · Ubuntu 24.04 x86-64 virtual machine, GCC 13.3, X11 release build

The title in `appdemo` casts a shadow just below and to the right of the text. The app draws the title twice but computes its origin once. A button in `appdemo2` reuses the same glyph layout when its position or color changes.

**Design conclusion** — Use `exDrawText()` to draw one line in a rectangle or at a baseline origin. Widgets that need glyph positioning reuse a prepared layout in the private `exDrawText<Layout>()` helper. Both paths share `ExglText::align()`. Multiline editing retains the paragraph layout and its mapping to source positions.

---
## 1. How text reaches the screen

![Direct drawing, single-line widget layout, and multiline drawing](img/23-01-draw-text-paths.svg)

[View the original diagram](img/23-01-draw-text-paths.svg)

### 1.1. Direct drawing

With `CONF_CAIRO=n`, the app uses `ExglCtx` directly. With `CONF_CAIRO=y`, it includes [appgl.h](../../../appcommon/appgl.h) and uses `AppGl` for Cairo. When given a rectangle, the [EXGL implementation](../../../libex2/exgl/exglctx.cpp#L366-L382) and the [Cairo implementation](../../../appcommon/appgl.cpp#L295-L314) call `textMetrics()` for the ink bounds and font height. They compute the baseline origin with [ExglText::align()](../../../libex2/exgl/exgltypes.h) and pass it to the point overload of `exDrawText()`.

| Call sites in `appdemo` | Drawing method |
| --- | --- |
| 30 sites including the [channel display](../../../appdemo/src/view/wgtchannels.cpp) | Pass a rectangle and alignment flags. Omitting the flags centers the text on both axes. |
| 2 [menu](../../../appdemo/src/view/wgtmenu.cpp) sites and 2 [stress meter](../../../appdemo/src/view/stressmeter.cpp) sites | Compute the origin in the current rectangle from the saved metrics of fixed labels. The meter measures changing numbers on each draw. |
| 4 [main window](../../../appdemo/src/view/wndmain.cpp) sites | Align the title and status text once each and offset only the shadow. |

[ExglCtx::drawText()](../../../libex2/exgl/exglraster.cpp) transforms the coordinates and calls [exglDrawText()](../../../libex2/exgl/exglfont.cpp). `walk()` obtains masks from a font pack or font callback, and `mask()` composites the pixels. Cairo calls `cairo_move_to()` and `cairo_show_text()`. Direct drawing in `appdemo` does not require `libexux`.

### 1.2. Single-line glyph layout

[ExBasic::drawText()](../../../libex2/exux/exbasic.cpp) accepts a `std::string_view` and converts widget alignment values to `ExglText` flags. [demo2::drawText()](../../../appdemo2/src/view/drawing.cpp) selects the app font and size. Both functions use the [private single-line helper](../../../libex2/exux/extextdraw_p.h).

1. The helper aligns a prepared layout immediately. Given a cache, it compares the font, size, font revision, and text. It calls `shape()` when no reusable layout is available.
2. The helper computes the origin in the current rectangle with `align()`, sets the color, and calls `draw()`. Changes to position, alignment, or color do not require reshaping a line.
3. [EXGL](../../../libex2/exux/extextlayout.cpp) shapes supported FreeType fonts with HanShape and draws them with `ExglCtx::blitGlyph()`. For a font pack, it calls `ExglCtx::drawText()` for each grapheme cluster. [AppTextLayout](../../../appdemo2/src/view/drawing.h) aliases `ExTextLayout` in EXGL. In Cairo, it groups glyphs by font and draws them with `cairo_show_glyphs()`.

### 1.3. Paragraph layout and editing

[ExTextField](../../../libex2/exux/extextfield.cpp) uses `Block` even for a single line when the text needs bidirectional processing. [ExTextEditor](../../../libex2/exux/extexteditor.cpp) uses the same paragraph layout for selections, preedit text, and syntax colors. [EXGL paragraphs](../../../libex2/exux/extextblock.cpp) and [Cairo popup text](../../../appdemo2/src/view/drawing.cpp) use `ExTextPlan::layout()` for line breaks and visual order. The final argument to `Block::draw()` accepts a style list and defaults to an empty list.

Both renderers share the [grapheme boundary lookup](../../../libex2/exux/extextlayout_p.h) for single lines. For a UTF-8 byte inside a grapheme cluster, `xAt()` returns the coordinate of the preceding boundary and `xAfter()` returns the coordinate of the following one. `byteAt()` returns the byte offset of the boundary nearest to a coordinate. The [name editor](../../../appdemo2/src/view/wgtuseredit.cpp) combines the source and preedit strings only while a composition is visible.

---
## 2. Direct drawing behavior

| Property | Behavior |
| --- | --- |
| Color | `exDrawText()` uses only RGB, so `ExglColor(0.)` draws black. Single-line widget text honors the specified alpha. Pass straight ARGB colors to paragraph styles. The [layout code](../../../libex2/exux/extextlayout.cpp) converts each style color with `ExImage::premultiplyArgb()`. |
| Current point | EXGL preserves the current point. Cairo advances from the origin by the text advance. The low-level [ExglCtx::showText()](../../../libex2/exgl/exglctx.cpp) draws with the current source at the current point and advances the point. |
| Alignment | Direct drawing uses horizontal ink bounds. `ExTextLayout` uses the advance including spaces. Cairo single-line layout uses ink bounds for cases such as surrounding spaces or mixed fonts. |
| Drawing area | The rectangle controls alignment only. Callers choose wrapping, ellipsis, and clipping. |

---
## 3. Reusing layouts

### 3.1. Sharing a baseline origin

Both overloads in the [public EXGL header](../../../libex2/exgl/exgl.h) take the drawing object as their first argument. Call this example after selecting the font and size. It shares an origin for the title and its shadow and right-aligns the status text in a separate rectangle.

```cpp
#include <extk2.h>

void drawHeader(ExglCtx& gl, const char* title, const char* status,
                const ExglRect& heading, const ExglRect& info) {
    const auto pt = ExglText::align(gl.textMetrics(title), heading);
    const ExglColor white(1., 1., 1.);
    exDrawText(gl, title, ExglColor(0.), ExglPoint(pt.x + 2., pt.y + 2.));
    exDrawText(gl, title, white, pt);
    exDrawText(gl, status, white, info, ExglText::Right);
}
```

### 3.2. Reducing repeated work

| Target | What the renderer reuses |
| --- | --- |
| [ExButton](../../../libex2/exux/exbutton.cpp) and [ExLabel](../../../libex2/exux/exbasic.cpp) | The first single-line draw creates the cache. An [appdemo2 button](../../../appdemo2/src/view/wgtbutton.cpp) with a custom draw callback uses only its own title cache. |
| [Builder tab titles](../../../extkbldr/src/workbench.cpp) and [appkodi](../../../appkodi/src/gui.cpp) | If the text overflows, the helper cuts it at a grapheme boundary and checks the final width with the ellipsis. The tab draws the layout that supplied the final width. |
| Long lines | At 128 FreeType glyphs or packed grapheme clusters, EXGL narrows the drawing range using the clip and the glyph overhang. Rotation and scaling disable this optimization. |
| [Text fields](../../../libex2/exux/extextfield.cpp) | Input and drawing share the last successful layout. The field keeps it after losing focus if the text, placeholder, preedit string, multiline setting, font, and layout area stay the same. |
| [ExListBox](../../../libex2/exux/exbasic.cpp), [ExListView](../../../libex2/exux/exlistview.cpp), and [WgtList](../../../appdemo2/src/view/wgtlist.cpp) | The cache reserves slots for visible rows and finds each slot by data index. Pixel scrolling in `ExListBox` adds one slot for partially visible rows. Rows longer than 4,096 bytes still get a full layout, which the cache discards after drawing. |
| Paragraphs and editor | Paragraphs keep one set of boundaries and advances per run. Moving the preedit cursor within the same string preserves the layout. The editor limits whitespace marks, selections, and preedit underlines using the positions of lines and bidirectional runs on screen. |
| Grapheme boundaries | Each thread reuses one ICU grapheme iterator and detaches the source UTF-8 buffer before returning the iterator. |
| FreeType glyphs | Direct drawing with a character map and shaped drawing share up to 256 masks per font. The renderer uses the current glyph bitmap if the mask exceeds 4,096 bytes or cache allocation fails. |

---
## 4. Reusing measurements and layouts

### 4.1. Direct drawing and single-line layout

The table shows thread CPU time per draw. The point column uses a precomputed origin. The last two columns call `demo2::drawText()` with no cache or with the same text in the cache. All four measurements include font selection and color setup.

| Renderer and input | Rectangle | Point | Fresh layout | Reused layout |
| --- | ---: | ---: | ---: | ---: |
| EXGL font pack, English | 1.45 µs | 1.41 µs | 1.77 µs | 1.57 µs |
| EXGL FreeType, English | 10.28 µs | 2.12 µs | 3.14 µs | 2.07 µs |
| EXGL FreeType, Korean and English | 24.68 µs | 5.23 µs | 8.64 µs | 5.13 µs |
| Cairo, English | 2.61 µs | 2.17 µs | 3.72 µs | 2.25 µs |
| Cairo, Korean and English | 4.91 µs | 3.82 µs | 8.53 µs | 4.20 µs |

The EXGL build of `appdemo` uses a font pack. In the EXGL FreeType comparison, the centered mixed sample started at 87.50px with direct drawing and 88.94px with layout. Ink bounds and advances can give different origins. Use one path to compute the shared origin for text and its shadow.

### 4.2. Running the benchmark

On x86-64 Linux, install GCC, GNU Make, and the X11, Cairo, FreeType, ICU, PNG, and JPEG development packages. Run the following command from `extk-1.2/`. It builds the benchmark in the specified directory and writes CSV to standard output. Omit `CPU=6` or select another logical CPU if CPU 6 is unavailable.

```sh
CPU=6 bash docs/devnote/text/run.sh out/text-bench
```

The benchmark ran on logical CPU 6 of a Ryzen 7 5700G virtual machine with C++17 `-O2` and static toolkit libraries. It drew “Move Left” and “가격 12,500원 (VAT 포함)” on a 360×44px memory canvas using NanumGothic at 16px or the corresponding font pack strike. The pack lacked glyphs for the mixed sample, so the benchmark skipped that case. Each path ran 300 warm-up iterations and 11 batches of 500 draws. The table reports the median of five runs, each represented by its median batch. Font loading and screen transfer are excluded.

### 4.3. Long lines and digits

The same memory canvas showed the middle of a line of 8,000 W characters in NanumGothic at 16px. The origin was at −45% of the line width. The line number test drew 32 numbers from 1234 to 1265 at 13px. The [long line and digit measurements](../text/redraw.csv) ran separately from the single-line benchmark in section 4.2.

| EXGL FreeType operation | Before optimization | With optimization |
| --- | ---: | ---: |
| Layout only | 1,279.83 µs | 1,191.64 µs |
| New layout and one draw | 1,322.29 µs | 1,111.53 µs |
| Redraw an existing layout | 232.79 µs | 10.60 µs |
| Draw 32 line numbers | 307.46 µs | 29.37 µs |

The baseline visits every glyph on the line and renders the masks for line numbers on each draw. Layout checks how far glyphs extend beyond their boundaries on long lines. Redrawing processed only the glyphs near the clip and took 95.4% less time. This result covers redrawing a partially visible line on the memory canvas.

Each operation ran five warm-up iterations and nine timed batches. Each batch repeated layout and first drawing three times each, redrawing four times, and the line number test 45 times. The table reports the median of 21 runs, alternating the order of the two builds and taking the median of nine batches in each run.

---
## 5. Verification scope

The [output test](../../../libex2/exux/tests/appdemo2/x11.cpp) combines five strings, nine horizontal and vertical alignment combinations, two colors, and two overloads. For each renderer, it compares the pixels in 180 cases with direct calls to low-level functions and checks the current point after drawing. The [layout tests](../../../libex2/exux/tests/layout.cpp) check for missing glyphs when clipping or transforming a partially visible long line. The [widget tests](../../../libex2/exux/tests/exgl/widgets.cpp) check when text fields and lists reuse layouts. The [editor tests](../../../libex2/exux/tests/editor.cpp) compare partial repaints of whitespace marks, selections, and preedit underlines with the same area of a full frame.

The tests ran on memory canvases and Xvfb on a Linux host. The builds covered `appdemo`, `appdemo2`, `apptetris`, `appcai`, `appkodi`, and `extkbldr` with `CONF_CAIRO=n/y`. The `appcai` builds used `APPCAI_MEDIA=n`. The measurements exclude display and input tests on native Windows and physical i.MX8 boards.
