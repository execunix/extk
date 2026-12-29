# AppGl class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/AppGl.md)

`libex2` draws ARGB32 images with `Exgl` and `exgl_*` functions. The app header aliases `AppGl` to `Exgl` by default.

When you select `CONF_CAIRO=y` for [appdemo](../app/appdemo.md#exgl), the [build rules](../../../../mkcore/cairo.mk) set the C++ macro `CONF_CAIRO` to `1`. The app calls native Cairo with the `AppGl` class. The following `AppGl` and `cairo_*` entries describe this configuration.

The application defines `ExAppGl` for [`ExCanvas::dc`](ExCanvas.md#dc). Its draw callback can create an `AppGl` that shares the current canvas’s `gc`.

EXGL blends images in preallocated buffers without allocating memory while drawing. On 64-bit targets where automatic vectorization has little effect, set `EXGL_SIMD=packed` to [compare the C++17 pixel-pair implementation with the default path](../app/appdemo.md#compare-exgl-blending-performance). On 32-bit targets, this option selects `scalar`.

[The application adapter](../../../../appcommon/appgl.cpp) supplies the native implementation. Link it with Cairo and FreeType in the executable for both static and shared toolkit builds. Neither `libex2` nor `libextk` links Cairo directly.

[appcommon/appgl.h](../../../../appcommon/appgl.h) · [appcommon/appgl.cpp](../../../../appcommon/appgl.cpp) · [libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h)

[`Exgl`](#exgl) · [`exgl_create`](#exgl_create) · [`AppGl`](#appgl) · [`fill_rect_rgba`](#fill_rect_rgba) · [`Face`](#face) · [`set_font`](#set_font) · [`show_text`](#show_text) · [`text_align`](#text_align) · [`text_extent`](#text_extent) · [`cairo_surface_flush`](#cairo_surface_flush) · [`cairo_surface_write_to_png`](#cairo_surface_write_to_png) · [`cairo_scaled_font_text_to_glyphs`](#cairo_scaled_font_text_to_glyphs)

## Exgl

**Synopsis**

```cpp
#include <extk2.h>

using Point = ExglPoint;
using Size = ExglSize;
using Rect = ExglRect;
using Box = ExglBox;
using Color = ExglColor;

Exgl(const ExCanvas* canvas, const ExRegion* damage) noexcept;
~Exgl() noexcept;
exgl_t* eg() const noexcept;
ExglCtx* cr() const noexcept;
void fill_rect_rgba(const Rect& r, const Color& c);
```

**Arguments**

`canvas` is the drawing canvas. `damage` specifies the damaged region in window coordinates. `r` and `c` specify the rectangle and fill color.

**Library**

`libex2`

**Description**

`Exgl` owns an EXGL draw context of type [`ExglCtx`](../../../../libex2/exgl/exglctx.h). `eg()` and `cr()` return the same pointer. When sharing pixels with Cairo, finish the `AppGl` scope before returning to EXGL.

Include [exgltypes.h](../../../../libex2/exgl/exgltypes.h) alone to use floating-point coordinates and colors. The existing names in `Exgl` are aliases for these types.

| Type | Alias | Purpose |
| --- | --- | --- |
| `ExglPoint` | `Exgl::Point` | Point coordinates `x` and `y` |
| `ExglSize` | `Exgl::Size` | Width `w` and height `h` |
| `ExglRect` | `Exgl::Rect` | Upper-left coordinates and dimensions. `p2()` returns the lower-right point. |
| `ExglBox` | `Exgl::Box` | Four edges `l`, `t`, `r`, and `b`. `width()` and `height()` return `r - l` and `b - t`, respectively. |
| `ExglColor` | `Exgl::Color` | `setv(r, g, b, a)` uses `FD8V()` to divide each channel by 255. `setv(rgb)` uses only the low 24 bits and sets alpha to 1. |

**Returns**

`cr()` returns an EXGL context valid only for the current drawing scope.

**Classification**

Use on the GUI thread.

**See also**

[ExCanvas](ExCanvas.md) · [AppGl](#appgl) · [Callback replacement example](../../../../libex2/exux/tests/exgl/drawing.h)

## exgl_create

**Synopsis**

```cpp
#include <exglapi.h>

exgl_t* exgl_create(exgl_surface_t* target);
void exgl_destroy(exgl_t* c);
void exgl_save(exgl_t* c);
void exgl_restore(exgl_t* c);
void exgl_rectangle(exgl_t* c, double x, double y, double w, double h);
void exgl_clip(exgl_t* c);
void exgl_fill(exgl_t* c);
exgl_status_t exgl_status(const exgl_t* c);
```

**Arguments**

`target` is an ARGB32 image. `c` is the drawing context. `x`, `y`, `w`, and `h` specify a rectangle in user coordinates.

**Library**

`libex2` · [exglapi.h](../../../../libex2/exgl/exglapi.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp) · [exglapi.cpp](../../../../libex2/exgl/exglapi.cpp) · [exglpath.cpp](../../../../libex2/exgl/exglpath.cpp) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

Use `exgl_destroy()` only for contexts from `exgl_create()`. In a widget, borrow `draw.eg()` from an `Exgl draw(canvas, damage)` scope. Keep borrowed images alive until their last use. `exgl_image_surface_create_for_data()` borrows the pixel buffer, including any row padding. Release surfaces from the image factories with `exgl_surface_destroy()`.

The state stack holds eight entries. It saves the source, transformation, rectangular clip, line style, and font. The current path remains outside the stack. Each path holds 64 vertices across all contours. `exgl_clip()` consumes an axis-aligned rectangle in device coordinates. `exgl_fill()` fills and clears the path. `exgl_fill_preserve()` retains it. Linear gradients accept up to eight stops.

Consecutive `exgl_move_to()` calls without a segment retain only the last position. `exgl_show_text()` advances the current point by the text advance. An isolated move does not affect a rectangular clip added after the text. If the path already contains shapes, clear it with `exgl_new_path()` before adding the clip rectangle.

`Exgl::fill_rect_rgba()` appends a rectangle, fills the entire path, and clears it. For a single axis-aligned rectangle, EXGL uses the covered area of each edge pixel. With `EXGL_ANTIALIAS_NONE`, EXGL tests pixel centers. A single `exgl_stroke()` call composites each pixel once even where segments overlap.

`exgl_show_text()` and `exglText()` apply the current source and compositing operator to the glyph mask. The instance overload of `Exgl::text_align()` uses the font and size restored by `exgl_restore()`. For translated images, `EXGL_OPERATOR_OVER` and `EXGL_OPERATOR_SOURCE` use the same horizontal interpolation and vertical rounding.

**Returns**

`exgl_create()` returns a context or `nullptr`. Check `exgl_status()` for `EXGL_STATUS_SUCCESS` or an error. An oversized path is discarded at the next fill or stroke.

**Classification**

Synchronous CPU drawing. Serialize access to shared pixels.

**See also**

[Exgl](#exgl) · [ExImage](ExImage.md) · [EXGL test](../../../../appdemo/tests/render_exgl.cpp)

## AppGl

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

AppGl(const ExCanvas* const canvas, const ExRegion* const damage) noexcept;
explicit AppGl(const Exgl& gl) noexcept;
static ImageSurface surface(const ExImage& image) noexcept;
~AppGl() noexcept;
operator cairo_t* () const noexcept;
cairo_t* cr() const noexcept;
```

**Arguments**

- `canvas` — Initialized canvas. Keep it alive until drawing finishes.
- `damage` — Region in window coordinates. In a Draw callback, pass the supplied region unchanged. A null pointer adds no clip.
- `gl` — `Exgl` that supplies the canvas and damage region. The constructor does not copy the current EXGL path or color.
- `image` — ARGB32 image supplying the pixel address, width, height, and stride for `surface()`.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

In the drawing callback, create a local object from the [canvas](ExCanvas.md) and nonempty damage. Skip drawing for an empty region. Both `cr()` and implicit conversion to `cairo_t*` borrow the same context. Pass the object directly to `cairo_move_to()` or `cairo_stroke()`. Avoid `cairo_reset_clip()`, which removes the damage restriction. The [Cairo manual](https://www.cairographics.org/manual/) describes the corresponding `cairo_*` functions.

The constructor wraps the canvas pixels in a Cairo surface and creates a context with the canvas origin and damage clip. The destructor flushes the surface, destroys the context, and marks the EXGL pixels dirty. Keep the original pixels alive while using a surface returned by `surface()`.

| Task | Functions | Usage |
| --- | --- | --- |
| Transforms and paths | `cairo_matrix_multiply`, `cairo_copy_path`, `cairo_append_path` | Free a copied path with `cairo_path_destroy`. |
| Patterns | `cairo_pattern_set_filter`, `cairo_mesh_pattern_*`, `cairo_raster_source_pattern_*` | Release created patterns with `cairo_pattern_destroy`. |
| Recording | `cairo_recording_surface_create`, `cairo_recording_surface_ink_extents` | Query the bounds of the ink left by recorded operations. |
| Drawing statistics | `cairo_surface_create_observer`, `cairo_surface_observer_print` | Receive statistics for drawing operations made on an observer surface. |
| Document metadata | `cairo_tag_begin`, `cairo_tag_end`, `cairo_surface_supports_mime_type` | Pair each opening tag with its closing tag. MIME support depends on the target surface. |
| Devices | `cairo_surface_get_device`, `cairo_device_acquire`, `cairo_device_release` | A surface without a device returns `nullptr`. Release a device only after successful acquisition. |
| Fonts | `cairo_font_options_set_variations`, `cairo_user_font_face_*` | Set variation axes or supply glyph callbacks. |

Use `cairo_ft_scaled_font_lock_face()` to borrow the native FreeType face. After a successful lock, call `cairo_ft_scaled_font_unlock_face()` on the same scaled font. Fontconfig pattern functions are available when `CAIRO_HAS_FC_FONT` is set.

`CAIRO_VERSION` identifies the build headers. `cairo_version_string()` reports the runtime version.

**Returns**

The constructor and destructor return no value. `AppGl` owns the pointer obtained from `cr()` or conversion to `cairo_t*`. Do not call `cairo_destroy()` on it. `surface()` returns an `ImageSurface` smart pointer that calls `cairo_surface_destroy()`. It owns the surface and borrows the pixels. After `auto s = AppGl::surface(image)`, check the status with `cairo_surface_status(s.get())`.

**Classification**

Widget drawing on the GUI thread. For worker threads, use an independent buffer from [ExSurface](ExSurface.md).

**See also**

[`fill_rect_rgba`](#fill_rect_rgba) · [ExRender](ExRender.md#render) · [ExWindow](ExWindow.md#flush) · [`cairo_surface_flush`](#cairo_surface_flush)

## fill_rect_rgba

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void fill_rect_rgba(const Rect& r, const Color& c);
void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);
```

**Arguments**

- `r` — Rectangle in window coordinates. Use `Rect(wgt->calcRect())` for a widget.
- `x`, `y`, `w`, `h` — Upper-left position and dimensions.
- `c` — Red, green, blue, and alpha, each ranging from 0 to 1.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

Appends the rectangle to the current path, fills it, and clears the path. With default compositing, alpha below 1 blends with the background. `Color(r, g, b, a)` takes alpha last, although the fields are declared as `a, r, g, b`. Use `setv(r, g, b, a)` for integer components from 0 to 255. `setv(0x2D3440U)` selects opaque RGB.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`AppGl`](#appgl) · [`show_text`](#show_text) · [`ExImage::fillBox`](ExImage.md#fillbox) · [Examples](#examples)

## Face

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

struct Face {
    cairo_font_face_t* crf;
    struct FT_FaceRec_* ftFace;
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

`appcommon/appgl.cpp` · Cairo

**Description**

Each owner pairs a call to `initFtLib()` with a call to `finiFtLib()`. The last owner to call `finiFtLib()` releases FreeType. Zero both pointers with `Face face{};` and open the first face in the file with `load()`. On success, `crf` is the Cairo face and `ftFace` is the FreeType handle.

An application that owns shared fonts can initialize FreeType and load the fonts on the main thread before calling [`ExApp::runGui()`](ExApp.md#rungui). While the GUI thread runs, only that thread may use these fonts and the shared FreeType library. The main thread releases the fonts and FreeType after `runGui()` joins the GUI thread and returns.

The application must release the font held by each `Face`. Before loading a different font into the same object, dispose of all `ExWindow` objects and drawing contexts that use the previous font, then call `destroy()`. At shutdown, release each font in the same order and call `finiFtLib()` last.

**Returns**

`load()` returns `true` on success or `false` if FreeType is unavailable, an argument is null, the file cannot be opened, or face creation fails. The other functions return nothing.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread while it is running.

**See also**

[`set_font`](#set_font) · [`text_extent`](#text_extent) · [Examples](#examples)

## set_font

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void set_font(cairo_font_face_t* font, float64 size);
```

**Arguments**

- `font` — The loaded face’s `Face::crf`.
- `size` — Size in user units, pixels under the default transform.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

Selects the face and size and stores vertical metrics in `canvas->fe`. Call it before drawing in each callback.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`Face`](#face) · [`show_text`](#show_text) · [`text_align`](#text_align) · [Examples](#examples)

## show_text

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void show_text(const char* utf8, const Color& c, const Rect& r, uint32 align = 0U);
void show_text(const char* utf8, const Color& c, const Point& p);
void show_text(const char* utf8, float64 r, float64 g, float64 b, float64 x, float64 y);
```

**Arguments**

- `utf8` — Null-terminated UTF-8 text.
- `align` — Combine one of `Left`, `Center`, or `Right` with one of `Top`, `VCenter`, or `Bottom` using bitwise OR. Zero centers on both axes.
- `c`, `r`, `g`, `b` — The text color or individual RGB components in the range 0 to 1. The function ignores alpha.
- `r` (`Rect`) — Layout rectangle.
- `p`, `x`, `y` — Baseline origin.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

Draws one line in the current font. The rectangle overload uses `text_align()`. The position overloads start at the given baseline. Text does not wrap or ellipsize, and the rectangle adds no clip. Clip explicitly to contain long labels. For translucent text, call `cairo_set_source_rgba()`, `cairo_move_to()`, and `cairo_show_text()`.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`set_font`](#set_font) · [`text_align`](#text_align) · [ExTextLayout](ExTextLayout.md) · [Examples](#examples)

## text_align

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

Point text_align(const char* utf8, const Rect& r, uint32 align = 0U);
static Point text_align(const cairo_font_extents_t& fe, const cairo_text_extents_t& te,
                        const Rect& r, uint32 align = 0U);
```

**Arguments**

- `utf8` — Null-terminated UTF-8 text.
- `align` — Combine one of `Left`, `Center`, or `Right` with one of `Top`, `VCenter`, or `Bottom` using bitwise OR. Zero centers on both axes.
- `r` — Layout rectangle.
- `fe`, `te` — Font and text metrics measured at the same face and size.

**Library**

`appcommon/appgl.cpp` · Cairo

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
#include <extk2.h>
#include <appgl.h>

static void text_extent(cairo_t* cr, cairo_font_face_t* crf, float64 size,
                        const char* utf8, cairo_text_extents_t* te);
```

**Arguments**

- `utf8` — Null-terminated UTF-8 text.
- `cr` — Cairo context to use for measurement.
- `crf`, `size` — Face and size to measure.
- `te` — Valid output address for text metrics.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

Measures ink bounds and advances without painting. It changes the face and size on the context. Call it between `cairo_save()` and `cairo_restore()` to preserve the previous settings. The cached `canvas->fe` is only updated by `set_font()`.

**Returns**

Returns nothing and writes the metrics to `te`.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`text_align`](#text_align) · [`set_font`](#set_font) · [Examples](#examples)

## cairo_surface_flush

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void cairo_surface_flush(cairo_surface_t* surface);
void cairo_surface_mark_dirty(cairo_surface_t* surface);
void cairo_surface_mark_dirty_rectangle(cairo_surface_t* surface, int32 x, int32 y,
                                     int32 width, int32 height);
```

**Arguments**

- `surface` — Image surface whose pixels you want to access.
- `x`, `y`, `width`, `height` — Position and size of the modified rectangle in pixels.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

Call `cairo_surface_flush()` before reading or writing pixels. Borrow the data pointer from `cairo_image_surface_get_data()` and obtain the row stride in bytes with `cairo_image_surface_get_stride()`. After writing, mark the changed rectangle or call `cairo_surface_mark_dirty()` for the entire surface. A read-only access needs no dirty notification.

`cairo_get_target()` returns a borrowed surface. Keep caller-provided storage for `cairo_image_surface_create_for_data()` alive throughout the surface’s use. Return a mapped image from `cairo_surface_map_to_image()` with `cairo_surface_unmap_image()`.

**Returns**

These functions return no value. Use `cairo_surface_status()` to check the surface.

**Classification**

Image buffer access. The caller must synchronize concurrent access to the same buffer.

**See also**

[`cairo_surface_write_to_png`](#cairo_surface_write_to_png) · [Examples](#examples)

## cairo_surface_write_to_png

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

// AppGl
static cairo_status_t writePng(cairo_surface_t* surface, const char* filename);
static cairo_surface_t* readPng(const char* filename);

cairo_status_t cairo_surface_write_to_png(cairo_surface_t* surface, const char* filename);
cairo_status_t cairo_surface_write_to_png_stream(cairo_surface_t* surface, cairo_write_func_t write_func, void* closure);
cairo_surface_t* cairo_image_surface_create_from_png(const char* filename);
cairo_surface_t* cairo_image_surface_create_from_png_stream(cairo_read_func_t read_func, void* closure);
```

**Arguments**

- `surface` — Surface to encode.
- `filename` — Null-terminated UTF-8 path.
- `write_func`, `read_func` — Callbacks that transfer the requested number of bytes.
- `closure` — Callback argument valid until the operation returns.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

Use [`AppGl::writePng()` and `AppGl::readPng()`](../../../../appcommon/appgl.cpp) for UTF-8 file paths. On Windows the adapter converts the path, opens the file with `_wfopen()`, and calls the Cairo stream functions. The writer also reports errors when closing the file. On Linux the adapter passes valid paths to the Cairo file functions.

For direct transfers to memory or sockets, use the stream functions. The callback returns `CAIRO_STATUS_SUCCESS` after transferring all requested bytes, or `CAIRO_STATUS_WRITE_ERROR` or `CAIRO_STATUS_READ_ERROR` on failure. Keep C++ exceptions inside the callback.

**Returns**

The writers return `CAIRO_STATUS_SUCCESS` or an error code. The readers return an owned surface. Check `cairo_surface_status()` and call `cairo_surface_destroy()` even on an error surface.

**Classification**

Synchronous PNG I/O.

**See also**

[`cairo_surface_flush`](#cairo_surface_flush) · [ExIconv](ExIconv.md) · [Examples](#examples)

## cairo_scaled_font_text_to_glyphs

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

cairo_status_t cairo_scaled_font_text_to_glyphs(cairo_scaled_font_t* scaled_font, float64 x, float64 y,
        const char* utf8, int32 utf8_len, cairo_glyph_t** glyphs, int32* num_glyphs,
        cairo_text_cluster_t** clusters, int32* num_clusters, cairo_text_cluster_flags_t* cluster_flags);
```

**Arguments**

- `scaled_font`, `x`, `y` — Scaled font and text origin.
- `utf8`, `utf8_len` — UTF-8 text and length in bytes. Use `-1` for a null-terminated string.
- `glyphs`, `num_glyphs` — Glyph array and count.
- `clusters`, `num_clusters`, `cluster_flags` — Mapping from input bytes to glyphs, number of mappings, and direction in the glyph array.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

Pass `nullptr` for all three cluster outputs when only glyphs are needed. To let Cairo allocate the arrays, initialize each array pointer to `nullptr` and each count to zero, then pass their addresses. Release the glyph array allocated by Cairo with `cairo_glyph_free()` and the cluster array with `cairo_text_cluster_free()`.

**Returns**

Returns `CAIRO_STATUS_SUCCESS` on success or `CAIRO_STATUS_INVALID_STRING` for malformed UTF-8.

**Classification**

Glyph conversion. Use [ExTextLayout](ExTextLayout.md) for cursor boundaries in a Korean text editor.

**See also**

[ExTextLayout](ExTextLayout.md#shape) · [ExIconv](ExIconv.md#exvalidutf8) · [Examples](#examples)

## Examples

![The old and new positions of an 8 × 6 marker form the damaged region.](img/ExRender.svg)

Use the two rectangles from the [ExRender example](ExRender.md#examples) as the damaged region. Paint it white to erase the old marker, then draw a teal rectangle at the new position. Finally, change its top-left pixel to black by writing directly to the buffer.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <cstring>

int main() {
    ExCanvas canvas;
    if (!canvas.init(800, 480)) return 1;
    {
        AppGl background(&canvas, nullptr);
        cairo_set_source_rgb(background, 1., 1., 1.);
        cairo_paint(background);
        cairo_set_source_rgb(background, 1., 0., 0.);
        cairo_rectangle(background, 10., 20., 8., 6.);
        cairo_fill(background);
    }

    ExRegion damage(ExBox(10, 20, 18, 26));
    damage.combine(ExBox(300, 400, 308, 406));
    {
        AppGl draw(&canvas, &damage);
        cairo_set_source_rgb(draw.cr(), 1., 1., 1.);
        cairo_paint(draw.cr());
        draw.fill_rect_rgba(300., 400., 8., 6., AppGl::Color(0., 0.5, 0.5));
        if (cairo_status(draw) != CAIRO_STATUS_SUCCESS) return 2;
    }

    auto surface = AppGl::surface(canvas.gc);
    cairo_surface_t* const image = surface.get();
    cairo_surface_flush(image);
    if (cairo_surface_status(image) != CAIRO_STATUS_SUCCESS ||
        cairo_image_surface_get_format(image) != CAIRO_FORMAT_ARGB32) return 3;
    uint8* const data = cairo_image_surface_get_data(image);
    const int32 stride = cairo_image_surface_get_stride(image);
    if (!data) return 4;
    const uint32 black = 0xff000000U;
    std::memcpy(data + 400 * stride + 300 * sizeof(black), &black, sizeof(black));
    cairo_surface_mark_dirty_rectangle(image, 300, 400, 1, 1);
    return cairo_surface_write_to_png(image, "marker.png") == CAIRO_STATUS_SUCCESS ? 0 : 5;
}
```

Set `example=AppGl` in [Run standalone examples](README.md#run-standalone-examples). The program returns 0 and writes `marker.png` in the working directory on success. Pixel `(10, 20)` is white, `(300, 400)` black, and `(301, 400)` teal.

The `drawGauge` callback draws an orange arc and percentage on a dark panel. The minimum width adds 12 pixels of padding on each side of the text. After `Face::initFtLib()`, prepare the font with `AppGl::Face face{};` and `face.load(dir, "NanumGothic.ttf")`. On success, use `ExDrawFunc(drawGauge, face.crf)`.

After disposing of windows that use the face, call `face.destroy()`. Balance initialization with `Face::finiFtLib()` even if loading fails.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

int32 fitWidth(cairo_t* cr, cairo_font_face_t* font, const char* text) {
    cairo_text_extents_t te{};
    cairo_save(cr);
    AppGl::text_extent(cr, font, 18., text, &te);
    cairo_restore(cr);
    return static_cast<int32>(std::ceil(te.width)) + 24;
}

void drawGauge(cairo_font_face_t* font, ExCanvas* canvas,
               const ExWgtRes* widget, const ExRegion* damage) {
    if (!font || damage->empty()) return;
    AppGl cr(canvas, damage);
    const AppGl::Rect rect(widget->calcRect());
    AppGl::Color bg;
    bg.setv(0x2D3440U);
    cr.fill_rect_rgba(rect, bg);

    const int value = std::clamp(widget->value, 0, 100);
    char text[8];
    std::snprintf(text, sizeof(text), "%d%%", value);
    if (rect.w < fitWidth(cr, font, text) || rect.h < 28.) return;
    const double radius = std::min(rect.w, rect.h) / 2. - 4.;
    constexpr double pi = 3.141592653589793;
    cairo_arc(cr, rect.x + rect.w / 2., rect.y + rect.h / 2., radius,
           -pi / 2., -pi / 2. + 2. * pi * value / 100.);
    cairo_set_line_width(cr, 4.);
    cairo_set_source_rgb(cr, .9, .5, .1);
    cairo_stroke(cr);
    cr.set_font(font, 18.);
    cr.show_text(text, AppGl::Color(1., 1., 1.), rect,
                 AppGl::Center | AppGl::VCenter);
}
```

[cairo.cpp](../../../../libex2/exux/tests/cairo.cpp) · [Back to top](#appgl-class) · [API index](README.md)
