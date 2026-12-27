# ExCairo API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCairo.md)

Use `ExCairo` to draw inside a widget’s damaged region. The `cr_*` functions also let you edit image pixels and save PNG files.

This page describes the `RENDERER=cairo` build. [EXGL, the default renderer for appdemo](../app/appdemo.md#exgl), supports only the drawing operations the demo needs. In this build, `cr_t` is `ExGlContext` and `cr_surface_t` is `ExImage`. These types cannot be passed directly to Cairo functions. When compiling manually, use `-DEX_RENDER_EXGL` for both `libex2` and its callers.

EXGL blends images in preallocated buffers without allocating memory while drawing. On 64-bit targets where automatic vectorization has little effect, set `EXGL_SIMD=packed` to [compare the C++17 pixel-pair implementation with the default path](../app/appdemo.md#compare-exgl-blending-performance). On 32-bit targets, this option selects `scalar`.

[libex2/excairo.h](../../../../libex2/excairo.h) · [libex2/excairo.cpp](../../../../libex2/excairo.cpp) · [libex2/excanvas.h](../../../../libex2/excanvas.h)

[`ExCairo`](#excairo) · [`fill_rect_rgba`](#fill_rect_rgba) · [`Face`](#face) · [`set_font`](#set_font) · [`show_text`](#show_text) · [`text_align`](#text_align) · [`text_extent`](#text_extent) · [`cr_surface_flush`](#cr_surface_flush) · [`cr_surface_write_to_png`](#cr_surface_write_to_png) · [`cr_scaled_font_text_to_glyphs`](#cr_scaled_font_text_to_glyphs)

## ExCairo

**Synopsis**

```cpp
#include <ex2.h>

ExCairo(const ExCanvas* const canvas, const ExRegion* const damage) noexcept;
~ExCairo() noexcept;
operator cr_t* () const noexcept;
cr_t* cr() const noexcept;
```

**Arguments**

- `canvas` — Initialized canvas. Keep it alive until drawing finishes.
- `damage` — Nonempty region in window coordinates.

**Library**

`libex2` · Cairo

**Description**

In the drawing callback, create a local object from the [canvas](ExCanvas.md) and nonempty damage. Skip drawing for an empty region. Both `cr()` and implicit conversion to `cr_t*` borrow the same context. Pass the object directly to `cr_move_to()` or `cr_stroke()`. Avoid `cr_reset_clip()`, which removes the damage restriction. The [Cairo manual](https://www.cairographics.org/manual/) describes the corresponding `cairo_*` functions.

The constructor saves the graphics state, adjusts for the canvas origin, and clips to the damaged region. The destructor restores the state. The current path is outside the saved state. Fill, stroke, or clear it with `cr_new_path()` before leaving the drawing callback.

| Task | Functions | Usage |
| --- | --- | --- |
| Transforms and paths | `cr_matrix_multiply`, `cr_copy_path`, `cr_append_path` | Free a copied path with `cr_path_destroy`. |
| Patterns | `cr_pattern_set_filter`, `cr_mesh_pattern_*`, `cr_raster_source_pattern_*` | Release created patterns with `cr_pattern_destroy`. |
| Recording | `cr_recording_surface_create`, `cr_recording_surface_ink_extents` | Query the bounds of the ink left by recorded operations. |
| Drawing statistics | `cr_surface_create_observer`, `cr_surface_observer_print` | Receive statistics for drawing operations made on an observer surface. |
| Document metadata | `cr_tag_begin`, `cr_tag_end`, `cr_surface_supports_mime_type` | Pair each opening tag with its closing tag. MIME support depends on the target surface. |
| Devices | `cr_surface_get_device`, `cr_device_acquire`, `cr_device_release` | A surface without a device returns `nullptr`. Release a device only after successful acquisition. |
| Fonts | `cr_font_options_set_variations`, `cr_user_font_face_*` | Set variation axes or supply glyph callbacks. |

Use `cr_ft_scaled_font_lock_face()` to borrow the native FreeType face. After a successful lock, call `cr_ft_scaled_font_unlock_face()` on the same scaled font. Fontconfig pattern functions are available when `CAIRO_HAS_FC_FONT` is set.

`CR_VERSION` identifies the Cairo headers used at build time. `cr_version_string()` identifies the running Cairo library. Without the version header, the declarations default to 1.16.0. Guard 1.18 features such as `cr_set_hairline()` and color font options with `#if CR_VERSION >= CR_VERSION_ENCODE(1, 18, 0)`. Rebuild libraries and applications with matching headers after the layout changes to `cr_path_t`, `cr_rectangle_list_t`, and `cr_glyph_t`.

**Returns**

`cr()` returns the canvas’s borrowed context. Do not call `cr_destroy()` on it. Check a context created by `cr_create()` with `cr_status()` and destroy it even on error. Use `cr_status_to_string()` to describe an error.

**Classification**

Widget drawing on the GUI thread. For worker threads, use an independent buffer from [EtSurface](EtSurface.md).

**See also**

[`fill_rect_rgba`](#fill_rect_rgba) · [ExRender](ExRender.md#render) · [ExWindow](ExWindow.md#flush) · [`cr_surface_flush`](#cr_surface_flush)

## fill_rect_rgba

**Synopsis**

```cpp
#include <ex2.h>

void fill_rect_rgba(const Rect& r, const Color& c);
void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);
```

**Arguments**

- `r` — Rectangle in window coordinates. Use `Rect(wgt->calcRect())` for a widget.
- `x`, `y`, `w`, `h` — Upper-left position and dimensions.
- `c` — Red, green, blue, and alpha, each ranging from 0 to 1.

**Library**

`libex2` · Cairo

**Description**

Appends the rectangle to the current path, fills it, and clears the path. With default compositing, alpha below 1 blends with the background. `Color(r, g, b, a)` takes alpha last, although the fields are declared as `a, r, g, b`. Use `setv(r, g, b, a)` for integer components from 0 to 255. `setv(0x2D3440U)` selects opaque RGB.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`ExCairo`](#excairo) · [`show_text`](#show_text) · [`ExImage::fillBox`](ExImage.md#fillbox) · [Examples](#examples)

## Face

**Synopsis**

```cpp
#include <ex2.h>

struct Face {
    cr_font_face_t* crf;
    ft_face_t* ftFace;
    static void initFtLib();
    static void finiFtLib();
    bool load(const char* path, const char* name);
    void destroy();
};
```

**Arguments**

- `path` — Path to the font directory.
- `name` — Font filename. Use UTF-8 for both strings on Windows.

**Library**

`libex2` · Cairo

**Description**

Each owner pairs a call to `initFtLib()` with a call to `finiFtLib()`. The last owner to call `finiFtLib()` releases FreeType. Zero both pointers with `Face face{};` and open the first face in the file with `load()`. On success, `crf` is the Cairo face and `ftFace` is the FreeType handle.

An application that owns shared fonts can initialize FreeType and load the fonts on the main thread before calling [`ExApp::runGui()`](ExApp.md#rungui). While the GUI thread runs, only that thread may use these fonts and the shared FreeType library. The main thread releases the fonts and FreeType after `runGui()` joins the GUI thread and returns.

Release these resources explicitly. Destroy the previous face before loading another into the same object. Once all windows and contexts using the font are gone, call `destroy()` on each face, then `finiFtLib()`.

**Returns**

`load()` returns `true` on success or `false` if FreeType is unavailable, an argument is null, the file cannot be opened, or face creation fails. The other functions return nothing.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread while it is running.

**See also**

[`set_font`](#set_font) · [`text_extent`](#text_extent) · [Examples](#examples)

## set_font

**Synopsis**

```cpp
#include <ex2.h>

void set_font(cr_font_face_t* font, float64 size);
```

**Arguments**

- `font` — The loaded face’s `Face::crf`.
- `size` — Size in user units, pixels under the default transform.

**Library**

`libex2` · Cairo

**Description**

Selects the face and size on the context and stores vertical metrics in `canvas->fe`. Destruction of `ExCairo` restores the prior context font. Call this in every draw callback, even for the same face, so vertical alignment uses matching metrics.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`Face`](#face) · [`show_text`](#show_text) · [`text_align`](#text_align) · [Examples](#examples)

## show_text

**Synopsis**

```cpp
#include <ex2.h>

void show_text(const char* utf8, const Color& c, const Rect& r, uint32 align = 0U);
void show_text(const char* utf8, const Color& c, const Point& p);
void show_text(const char* utf8, float64 r, float64 g, float64 b, float64 x, float64 y);
```

**Arguments**

- `utf8` — Null-terminated UTF-8 text.
- `align` — Combine one of `Left`, `Center`, or `Right` with one of `Top`, `VCenter`, or `Bottom` using bitwise OR. Zero centers on both axes.
- `c`, `r`, `g`, `b` — Text color or RGB components from 0 to 1. Alpha is ignored.
- `r` (`Rect`) — Layout rectangle.
- `p`, `x`, `y` — Baseline origin.

**Library**

`libex2` · Cairo

**Description**

Draws one line in the current font. The rectangle overload uses `text_align()`. The position overloads start at the given baseline. Text does not wrap or ellipsize, and the rectangle adds no clip. Clip explicitly to contain long labels. For translucent text, call `cr_set_source_rgba()`, `cr_move_to()`, and `cr_show_text()`.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`set_font`](#set_font) · [`text_align`](#text_align) · [EtTextLayout](EtTextLayout.md) · [Examples](#examples)

## text_align

**Synopsis**

```cpp
#include <ex2.h>

Point text_align(const char* utf8, const Rect& r, uint32 align = 0U);
static Point text_align(const cr_font_extents_t& fe, const cr_text_extents_t& te,
                        const Rect& r, uint32 align = 0U);
```

**Arguments**

- `utf8` — Null-terminated UTF-8 text.
- `align` — Combine one of `Left`, `Center`, or `Right` with one of `Top`, `VCenter`, or `Bottom` using bitwise OR. Zero centers on both axes.
- `r` — Layout rectangle.
- `fe`, `te` — Font and text metrics measured at the same face and size.

**Library**

`libex2` · Cairo

**Description**

The instance method measures the current text and uses `canvas->fe` from `set_font()`. The static method uses the supplied metrics. Positioning accounts for width and `x_bearing` horizontally, and font height and `descent` vertically.

**Returns**

Returns the baseline origin as a `Point` without drawing.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`show_text`](#show_text) · [`text_extent`](#text_extent) · [Examples](#examples)

## text_extent

**Synopsis**

```cpp
#include <ex2.h>

static void text_extent(cr_t* cr, cr_font_face_t* crf, float64 size,
                        const char* utf8, cr_text_extents_t* te);
```

**Arguments**

- `utf8` — Null-terminated UTF-8 text.
- `cr` — Cairo context to use for measurement.
- `crf`, `size` — Face and size to measure.
- `te` — Valid output address for text metrics.

**Library**

`libex2` · Cairo

**Description**

Measures ink bounds and advances without painting. It changes the face and size on the context. Call it between `cr_save()` and `cr_restore()` to preserve the previous settings. The cached `canvas->fe` is only updated by `set_font()`.

**Returns**

Returns nothing and writes the metrics to `te`.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`text_align`](#text_align) · [`set_font`](#set_font) · [Examples](#examples)

## cr_surface_flush

**Synopsis**

```cpp
#include <ex2.h>

void cr_surface_flush(cr_surface_t* surface);
void cr_surface_mark_dirty(cr_surface_t* surface);
void cr_surface_mark_dirty_rectangle(cr_surface_t* surface, int32 x, int32 y,
                                     int32 width, int32 height);
```

**Arguments**

- `surface` — Image surface whose pixels you want to access.
- `x`, `y`, `width`, `height` — Position and size of the modified rectangle in pixels.

**Library**

`libex2` · Cairo

**Description**

Call `cr_surface_flush()` before reading or writing pixels. Borrow the data pointer from `cr_image_surface_get_data()` and obtain the row stride in bytes with `cr_image_surface_get_stride()`. After writing, mark the changed rectangle or call `cr_surface_mark_dirty()` for the entire surface. A read-only access needs no dirty notification.

`cr_get_target()` returns a borrowed surface. Keep caller-provided storage for `cr_image_surface_create_for_data()` alive throughout the surface’s use. Return a mapped image from `cr_surface_map_to_image()` with `cr_surface_unmap_image()`.

**Returns**

These functions return no value. Use `cr_surface_status()` to check the surface.

**Classification**

Image buffer access. The caller must synchronize concurrent access to the same buffer.

**See also**

[`cr_surface_write_to_png`](#cr_surface_write_to_png) · [Examples](#examples)

## cr_surface_write_to_png

**Synopsis**

```cpp
#include <ex2.h>

cr_status_t cr_surface_write_to_png(cr_surface_t* surface, const char* filename);
cr_status_t cr_surface_write_to_png_stream(cr_surface_t* surface, cr_write_func_t write_func, void* closure);
cr_surface_t* cr_image_surface_create_from_png(const char* filename);
cr_surface_t* cr_image_surface_create_from_png_stream(cr_read_func_t read_func, void* closure);
```

**Arguments**

- `surface` — Surface to encode.
- `filename` — Null-terminated UTF-8 path.
- `write_func`, `read_func` — Callbacks that transfer the requested number of bytes.
- `closure` — Callback argument valid until the operation returns.

**Library**

`libex2` · Cairo

**Description**

Supply a path for file output. Use the stream variants for memory or sockets. A callback returns `CR_STATUS_SUCCESS` after the entire transfer, or `CR_STATUS_WRITE_ERROR` or `CR_STATUS_READ_ERROR` on failure. Keep C++ exceptions inside the callback.

**Returns**

The writers return `CR_STATUS_SUCCESS` or an error code. The readers return an owned surface. Check `cr_surface_status()` and call `cr_surface_destroy()` even on an error surface.

**Classification**

Synchronous PNG I/O.

**See also**

[`cr_surface_flush`](#cr_surface_flush) · [ExIconv](ExIconv.md) · [Examples](#examples)

## cr_scaled_font_text_to_glyphs

**Synopsis**

```cpp
#include <ex2.h>

cr_status_t cr_scaled_font_text_to_glyphs(cr_scaled_font_t* scaled_font, float64 x, float64 y,
        const char* utf8, int32 utf8_len, cr_glyph_t** glyphs, int32* num_glyphs);
cr_status_t cr_scaled_font_text_to_glyphs(cr_scaled_font_t* scaled_font, float64 x, float64 y,
        const char* utf8, int32 utf8_len, cr_glyph_t** glyphs, int32* num_glyphs,
        cr_text_cluster_t** clusters, int32* num_clusters, cr_text_cluster_flags_t* cluster_flags);
```

**Arguments**

- `scaled_font`, `x`, `y` — Scaled font and text origin.
- `utf8`, `utf8_len` — UTF-8 text and length in bytes. Use `-1` for a null-terminated string.
- `glyphs`, `num_glyphs` — Glyph array and count.
- `clusters`, `num_clusters`, `cluster_flags` — Mapping from input bytes to glyphs, number of mappings, and direction in the glyph array.

**Library**

`libex2` · Cairo

**Description**

The seven-argument overload returns glyphs only. Use the ten-argument overload to supply text and mappings to `cr_show_text_glyphs()`. For Cairo-allocated output, initialize array pointers to `nullptr` and counts to zero, then pass their addresses. Release those arrays with `cr_glyph_free()` and `cr_text_cluster_free()`.

**Returns**

Returns `CR_STATUS_SUCCESS` on success or `CR_STATUS_INVALID_STRING` for malformed UTF-8.

**Classification**

Glyph conversion. Use [EtTextLayout](EtTextLayout.md) for cursor boundaries in a Korean text editor.

**See also**

[EtTextLayout](EtTextLayout.md#shape) · [ExIconv](ExIconv.md#exvalidutf8) · [Examples](#examples)

## Examples

![The old and new positions of an 8 × 6 marker form the damaged region.](img/ExRender.svg)

Use the two rectangles from the [ExRender example](ExRender.md#examples) as the damaged region. Paint it white to erase the old marker, then draw a teal rectangle at the new position. Finally, change its top-left pixel to black by writing directly to the buffer.

```cpp
#include <ex2.h>
#include <cstring>

int main() {
    ExCanvas canvas;
    if (!canvas.init(800, 480)) return 1;
    cr_set_source_rgb(canvas.cr, 1., 1., 1.);
    cr_paint(canvas.cr);
    cr_set_source_rgb(canvas.cr, 1., 0., 0.);
    cr_rectangle(canvas.cr, 10., 20., 8., 6.);
    cr_fill(canvas.cr);

    ExRegion damage(ExBox(10, 20, 18, 26));
    damage.combine(ExBox(300, 400, 308, 406));
    {
        ExCairo draw(&canvas, &damage);
        cr_set_source_rgb(draw.cr(), 1., 1., 1.);
        cr_paint(draw.cr());
        draw.fill_rect_rgba(300., 400., 8., 6., ExCairo::Color(0., 0.5, 0.5));
    }
    if (cr_status(canvas.cr) != CR_STATUS_SUCCESS) return 2;

    cr_surface_t* const image = cr_get_target(canvas.cr);
    cr_surface_flush(image);
    if (cr_surface_status(image) != CR_STATUS_SUCCESS ||
        cr_image_surface_get_format(image) != CR_FORMAT_ARGB32) return 3;
    uint8* const data = cr_image_surface_get_data(image);
    const int32 stride = cr_image_surface_get_stride(image);
    if (!data) return 4;
    const uint32 black = 0xff000000U;
    std::memcpy(data + 400 * stride + 300 * sizeof(black), &black, sizeof(black));
    cr_surface_mark_dirty_rectangle(image, 300, 400, 1, 1);
    return cr_surface_write_to_png(image, "marker.png") == CR_STATUS_SUCCESS ? 0 : 5;
}
```

Set `example=ExCairo` in [Run standalone examples](README.md#run-standalone-examples). The program returns 0 and writes `marker.png` in the working directory on success. Pixel `(10, 20)` is white, `(300, 400)` black, and `(301, 400)` teal.

This callback draws an orange arc and percentage on a dark panel. The minimum width adds 12 pixels of padding on each side of the text. After `Face::initFtLib()`, prepare the font with `ExCairo::Face face{};` and `face.load(dir, "NanumGothic.ttf")`. On success, use `ExDrawFunc(drawGauge, face.crf)`.

After disposing of windows that use the face, call `face.destroy()`. Balance initialization with `Face::finiFtLib()` even if loading fails.

```cpp
#include <ex2.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

int32 fitWidth(cr_t* cr, cr_font_face_t* font, const char* text) {
    cr_text_extents_t te{};
    cr_save(cr);
    ExCairo::text_extent(cr, font, 18., text, &te);
    cr_restore(cr);
    return static_cast<int32>(std::ceil(te.width)) + 24;
}

void drawGauge(cr_font_face_t* font, ExCanvas* canvas,
               const ExWgtRes* widget, const ExRegion* damage) {
    if (!font || damage->empty()) return;
    ExCairo cr(canvas, damage);
    const ExCairo::Rect rect(widget->calcRect());
    ExCairo::Color bg;
    bg.setv(0x2D3440U);
    cr.fill_rect_rgba(rect, bg);

    const int value = std::clamp(widget->value, 0, 100);
    char text[8];
    std::snprintf(text, sizeof(text), "%d%%", value);
    if (rect.w < fitWidth(cr, font, text) || rect.h < 28.) return;
    const double radius = std::min(rect.w, rect.h) / 2. - 4.;
    constexpr double pi = 3.141592653589793;
    cr_arc(cr, rect.x + rect.w / 2., rect.y + rect.h / 2., radius,
           -pi / 2., -pi / 2. + 2. * pi * value / 100.);
    cr_set_line_width(cr, 4.);
    cr_set_source_rgb(cr, .9, .5, .1);
    cr_stroke(cr);
    cr.set_font(font, 18.);
    cr.show_text(text, ExCairo::Color(1., 1., 1.), rect,
                 ExCairo::Center | ExCairo::VCenter);
}
```

[cairo.cpp](../../../../libextk/tests/cairo.cpp) · [Back to top](#excairo-api) · [API index](README.md)
