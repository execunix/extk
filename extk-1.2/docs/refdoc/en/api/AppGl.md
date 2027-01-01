# AppGl class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/AppGl.md)

`libex2` draws ARGB32 images with `ExglCtx`. The app header aliases `AppGl` to `ExglCtx` by default.

When you select `CONF_CAIRO=y` for a [GUI app](../app/README.md#examples), the [build rules](../../../../mkcore/cairo.mk) set the C++ macro `CONF_CAIRO` to `1`. The app calls native Cairo with the `AppGl` class. The following `AppGl` and `cairo_*` entries describe this configuration. With `CONF_CAIRO=n`, `AppGl` aliases `ExglCtx`. Use `#if CONF_CAIRO` to select the path in C++.

The application defines `ExAppGl` for [`ExCanvas::dc`](ExCanvas.md#dc). Its draw callback can borrow an `AppGl` with `canvas->gc<AppGl>()` that shares the current canvas’s `fbo`.

EXGL blends images in preallocated buffers without allocating memory while drawing. On 64-bit targets where automatic vectorization has little effect, set `EXGL_SIMD=packed` to [compare the C++17 pixel-pair implementation with the default path](../app/appdemo.md#compare-exgl-blending-performance). On 32-bit targets, this option selects `scalar`.

[The application adapter](../../../../appcommon/appgl.cpp) supplies the Cairo implementation. Link it with Cairo and FreeType in the executable for both static and shared toolkit builds. Neither `libex2` nor `libexux` links Cairo directly.

[appcommon/appgl.h](../../../../appcommon/appgl.h) · [appcommon/appgl.cpp](../../../../appcommon/appgl.cpp) · [libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h)

[`ExglCtx`](#exglctx) · [`ExglMatrix`](#exglmatrix) · [`ExglCtx::setMatrix`](#exglctxsetmatrix) · [`ExglStatus`](#exglstatus) · [`ExglPattern`](#exglpattern) · [`ExglCtx::create`](#exglctxcreate) · [`ExglClip`](#exglclip) · [`ExglCtx::newPath`](#exglctxnewpath) · [`ExglCtx::drawImage`](ExImage.md#exglctxdrawimage) · [`ExglCtx::drawText`](#exglctxdrawtext) · [`AppGl`](#appgl) · [`fill_rect_rgba`](#fill_rect_rgba) · [`Face`](#face) · [`set_font`](#set_font) · [`exDrawText`](#exdrawtext) · [`textMetrics`](#textmetrics) · [`cairo_surface_flush`](#cairo_surface_flush) · [`cairo_surface_write_to_png`](#cairo_surface_write_to_png) · [`cairo_scaled_font_text_to_glyphs`](#cairo_scaled_font_text_to_glyphs)

## ExglCtx

**Synopsis**

```cpp
#include <extk2.h>

using Point = ExglPoint;
using Size = ExglSize;
using Rect = ExglRect;
using Box = ExglBox;
using Color = ExglColor;
using Text = ExglText;
using Matrix = ExglMatrix;
using Pattern = ExglPattern;

ExglCtx() = default;
ExglCtx(ExCanvas* canvas, const ExRegion* damage) noexcept;
~ExglCtx() noexcept;
ExglCtx* gc() noexcept;
const ExglCtx* gc() const noexcept;
void fill_rect_rgba(const Rect& r, const Color& c);
```

**Arguments**

`canvas` is the drawing canvas. `damage` specifies the damaged region in window coordinates. `r` and `c` specify the rectangle and fill color.

**Library**

`libex2`

**Description**

Widgets borrow an `ExglCtx` with [canvas->gc()](ExCanvas.md#gc). `gl.gc()` returns the address of that same object. Use `ExglCtx::create()` for a standalone image or a default-constructed `ExglCtx` to measure text.

Include [exgltypes.h](../../../../libex2/exgl/exgltypes.h) alone to use floating-point coordinates, colors, and text alignment. `ExglCtx` provides the following type aliases.

| Type | Alias | Purpose |
| --- | --- | --- |
| `ExglPoint` | `ExglCtx::Point` | Point coordinates `x` and `y` |
| `ExglSize` | `ExglCtx::Size` | Width `w` and height `h` |
| `ExglRect` | `ExglCtx::Rect` | Upper-left coordinates and dimensions. `p2()` returns the lower-right point. |
| `ExglBox` | `ExglCtx::Box` | Four edges `l`, `t`, `r`, and `b`. `width()` and `height()` return `r - l` and `b - t`, respectively. |
| [`ExglText`](ExglText.md) | `ExglCtx::Text` | Baseline placement from text and font metrics |
| [`ExglMatrix`](#exglmatrix) | `ExglCtx::Matrix` | 2D affine transformation |
| [`ExglPattern`](#exglpattern) | `ExglCtx::Pattern` | Linear gradient axis and color stops |
| `ExglColor` | `ExglCtx::Color` | `setv(r, g, b, a)` uses `FD8V()` to divide each channel by 255. `setv(rgb)` uses only the low 24 bits and sets alpha to 1. |

**Returns**

`gc()` returns a pointer to this context.

**Classification**

Use on the GUI thread.

**See also**

[ExCanvas](ExCanvas.md) · [AppGl](#appgl) · [Callback replacement example](../../../../libex2/exux/tests/exgl/drawing.h)

## ExglMatrix

**Synopsis**

```cpp
#include <exglmatrix.h>

class ExglMatrix {
public:
    constexpr ExglMatrix() noexcept = default;
    constexpr ExglMatrix(double xx, double yx, double xy, double yy, double x0, double y0) noexcept;
    constexpr double xx() const noexcept;
    constexpr double yx() const noexcept;
    constexpr double xy() const noexcept;
    constexpr double yy() const noexcept;
    constexpr double x0() const noexcept;
    constexpr double y0() const noexcept;
    constexpr bool isTranslation() const noexcept;
    constexpr bool isIdentity() const noexcept;
    static constexpr ExglMatrix translation(double x, double y) noexcept;
    static constexpr ExglMatrix scaling(double x, double y) noexcept;
    static ExglMatrix rotation(double radians) noexcept;
    void translate(double x, double y) noexcept;
    void scale(double x, double y) noexcept;
    void rotate(double radians) noexcept;
    [[nodiscard]] bool tryInvert() noexcept;
    [[nodiscard]] ExglMatrix then(const ExglMatrix& next) const noexcept;
    void transformDistance(double& x, double& y) const noexcept;
    void transformPoint(double& x, double& y) const noexcept;
};
```

**Arguments**

`xx`, `yx`, `xy`, and `yy` are the linear coefficients. `x0` and `y0` are the translation offsets. `x` and `y` specify offsets, scale factors, or coordinates. `radians` is the rotation angle in radians. `next` is the matrix to apply next.

**Library**

`libex2` · [exglmatrix.h](../../../../libex2/exgl/exglmatrix.h) · [exglmatrix.cpp](../../../../libex2/exgl/exglmatrix.cpp)

**Description**

The default constructor creates the identity matrix. `translation()`, `scaling()`, and `rotation()` return new matrices. `a.then(b)` returns a matrix that applies `a` first and `b` second. `translate()`, `scale()`, and `rotate()` change the current matrix so the new transform applies first.

`transformPoint()` maps the input to `(xx*x + xy*y + x0, yx*x + yy*y + y0)`. `transformDistance()` omits the translation offsets. Both functions write the results to `x` and `y`.

**Returns**

The six accessors return the coefficients and offsets. `isIdentity()` returns true for the identity matrix. `isTranslation()` returns true for the identity matrix or a pure translation. `tryInvert()` replaces the matrix with its inverse and returns `true` on success. On failure, it leaves the matrix unchanged and returns `false`.

**Classification**

A copyable value type that works without a drawing context.

**See also**

[ExglCtx](#exglctx) · [ExScreenTransform::matrix](ExScreenTransform.md#matrix) · [Examples](#examples)

## ExglCtx::setMatrix

**Synopsis**

```cpp
#include <exglctx.h>

const ExglMatrix& ExglCtx::getMatrix() const noexcept;
void ExglCtx::setMatrix(const ExglMatrix& value) noexcept;
void ExglCtx::identityMatrix() noexcept;
void ExglCtx::transform(const ExglMatrix& value) noexcept;
void ExglCtx::translate(double x, double y) noexcept;
void ExglCtx::scale(double x, double y) noexcept;
void ExglCtx::rotate(double radians) noexcept;
void ExglCtx::userToDevice(double& x, double& y) const noexcept;
void ExglCtx::deviceToUser(double& x, double& y) const noexcept;
```

**Arguments**

`value` is the matrix to set or compose. `x` and `y` specify offsets, scale factors, or coordinates. `radians` is the rotation angle in radians.

**Library**

`libex2` · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp)

**Description**

On a context borrowed from `gl.gc()`, `setMatrix()` replaces the current matrix and `identityMatrix()` resets it to the identity. `transform(value)` sets the matrix to `value.then(getMatrix())`. `translate()`, `scale()`, and `rotate()` also apply the new transform first. `ExglCtx::save()` and `ExglCtx::restore()` include the current matrix.

`userToDevice()` applies the current matrix and subtracts the canvas origin. `deviceToUser()` adds the origin and applies the inverse matrix. Both write the results to `x` and `y`. If inversion fails, `deviceToUser()` leaves the input coordinates unchanged.

If the requested matrix cannot be inverted, the context keeps the previous matrix and records `ExglStatus::InvalidMatrix`. If inversion fails while setting an image or gradient source, the previous source remains active.

**Returns**

`getMatrix()` returns a const reference to the current matrix. To retain a copy across changes, use `const auto m = gc->getMatrix();`. The other functions return no value.

**Classification**

The caller synchronizes access to a context shared by multiple threads.

**See also**

[ExglMatrix](#exglmatrix) · [ExglStatus](#exglstatus) · [ExglCtx::create](#exglctxcreate) · [Examples](#examples)

## ExglStatus

**Synopsis**

```cpp
#include <exgl.h>

enum class ExglStatus {
    Ok = 0, NullPointer, InvalidPathData, InvalidRestore,
    InvalidMatrix, InvalidClip, StackOverflow, InvalidSize
};

ExglStatus ExglCtx::status() const noexcept;
static ExglStatus ExglCtx::statusOf(const ExglCtx* gc) noexcept;
const char* exglStatusToString(ExglStatus status) noexcept;
```

**Arguments**

`gc` is the context to check. `status` is the status code to convert to a string.

**Library**

`libex2` · [exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exgl.h](../../../../libex2/exgl/exgl.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp)

**Description**

`ExglCtx` and [ExglSurface::status()](ExglSurface.md#status) share the same status codes. After drawing with a borrowed context, check `gl.gc()->status()`. Use `ExglCtx::statusOf(gc)` when the pointer may be null, as with the result of `ExglCtx::create()`.

When a path exceeds the vertex limit, `status()` reports `ExglStatus::InvalidPathData` ahead of any stored error. Clearing the path with `ExglCtx::newPath()` resets the overflow flag and preserves the stored error.

**Returns**

`status()` returns `ExglStatus::NullPointer` if the context has no target image. Otherwise, it returns the current error code or `ExglStatus::Ok` if there is no error. `statusOf(gc)` returns `ExglStatus::NullPointer` if `gc` is null and `gc->status()` otherwise.

`exglStatusToString()` returns a string describing the status or `"unknown status"` for an unrecognized code.

**Classification**

The caller synchronizes access to a context shared by multiple threads.

**See also**

[ExglCtx](#exglctx) · [ExglSurface::status](ExglSurface.md#status) · [ExglCtx::create](#exglctxcreate) · [Examples](ExCanvas.md#examples)

## ExglPattern

**Synopsis**

```cpp
#include <exglpattern.h>

class ExglPattern {
public:
    static constexpr int StopCapacity = 8;
    struct Stop { double r, g, b, a, offset; };

    ExglPattern() noexcept = default;
    ExglPattern(double x0, double y0, double x1, double y1) noexcept;
    double x0() const noexcept;
    double y0() const noexcept;
    double x1() const noexcept;
    double y1() const noexcept;
    void addColorStop(double offset, double r, double g, double b, double a = 1.) noexcept;
    int count() const noexcept;
    const Stop& stop(int i) const noexcept;
};

#include <exgl.h>

void ExglCtx::setSource(const ExglPattern& pattern) noexcept;
void ExglCtx::set_source(const Pattern& pattern);
```

**Arguments**

The axis runs from (`x0`, `y0`) to (`x1`, `y1`). `offset` specifies a position along the axis. `r`, `g`, `b`, and `a` specify color and alpha values from 0 to 1. The stop index `i` must satisfy `0 <= i < count()`. `pattern` is the gradient to copy into the context.

**Library**

`libex2` · [exglpattern.h](../../../../libex2/exgl/exglpattern.h) · [exglpattern.cpp](../../../../libex2/exgl/exglpattern.cpp) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp)

**Description**

The caller constructs each `ExglPattern` and controls its lifetime. The default constructor sets both endpoints to the origin. Copies are independent.

`addColorStop()` stores up to eight stops in offset order and preserves insertion order for equal offsets. It clamps finite offsets to the range from 0 to 1 and ignores nonfinite offsets and additions beyond the limit. The default alpha is 1.

`ExglCtx::setSource()` and `ExglCtx::set_source()` copy the pattern into the drawing state. Changing or destroying the original leaves both the active source and any source saved by `ExglCtx::save()` unchanged.

**Returns**

`x0()`, `y0()`, `x1()`, and `y1()` return the endpoint coordinates. `count()` returns the number of stops. `stop(i)` returns a const reference to the specified stop. Adding a stop and setting the source return no value.

**Classification**

The caller synchronizes concurrent access to a shared pattern or context.

**See also**

[ExglCtx](#exglctx) · [ExglCtx::create](#exglctxcreate) · [Examples](#examples)

## ExglCtx::create

**Synopsis**

```cpp
#include <exgl.h>

static ExglCtx* ExglCtx::create(ExImage* target) noexcept;
static void ExglCtx::destroy(ExglCtx* gc) noexcept;
ExImage* ExglCtx::getTarget() noexcept;
const ExImage* ExglCtx::getTarget() const noexcept;

[[nodiscard]] bool ExglCtx::saveDraw() noexcept;
void ExglCtx::restoreDraw() noexcept;
void ExglCtx::save() noexcept;
void ExglCtx::restore() noexcept;
void ExglCtx::setOperator(ExglOperator value) noexcept;
void ExglCtx::setLineWidth(double w) noexcept;
void ExglCtx::setLineCap(ExglLineCap value) noexcept;
void ExglCtx::setLineJoin(ExglLineJoin value) noexcept;
void ExglCtx::setAntialias(ExglAntialias value) noexcept;
void ExglCtx::setFillRule(ExglFillRule value) noexcept;

void ExglCtx::setSourceRgb(double r, double g, double b) noexcept;
void ExglCtx::setSourceRgba(double r, double g, double b, double a) noexcept;
void ExglCtx::setSourceSurface(ExImage* source, double x, double y) noexcept;
void ExglCtx::clip(const ExRegion* region) noexcept;
void ExglCtx::clip();
void ExglCtx::clipPreserve() noexcept;
void ExglCtx::resetClip() noexcept;
void ExglCtx::clipExtents(double& x0, double& y0, double& x1, double& y1) const noexcept;

void ExglCtx::setFontFace(ExglFontFace* gff) noexcept;
void ExglCtx::setFontSize(double size) noexcept;
void ExglCtx::showText(const char* text);
```

**Arguments**

`region` specifies the drawing region in window coordinates.

`target` and `source` are the destination and source ARGB32 images, respectively. `gc` is the drawing context. `x` and `y` specify the source position.

`value` selects the compositing operator, line cap, line join, antialiasing mode, or fill rule. In `setLineWidth()`, `w` specifies the line width. `r`, `g`, `b`, and `a` are color components and alpha from 0 to 1. `x0`, `y0`, `x1`, and `y1` receive the clip bounds. `gff` is a borrowed font face, `size` is the font size, and `text` is a null-terminated UTF-8 string.

| Method | Argument type | Default | Available values |
| --- | --- | --- | --- |
| `setOperator()` | `ExglOperator` | `Over` | `Clear`, `Source`, `Over` |
| `setLineCap()` | `ExglLineCap` | `Butt` | `Butt`, `Round`, `Square` |
| `setLineJoin()` | `ExglLineJoin` | `Miter` | `Miter`, `Round`, `Bevel` |
| `setAntialias()` | `ExglAntialias` | `Default` | `Default`, `Disabled`, `Gray` |
| `setFillRule()` | `ExglFillRule` | `Winding` | `Winding`, `EvenOdd` |

Qualify each value with its type, as in `gc->setLineCap(ExglLineCap::Round)` and `gc->setLineJoin(ExglLineJoin::Round)`.

**Library**

`libex2` · [exgl.h](../../../../libex2/exgl/exgl.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp) · [exgl.cpp](../../../../libex2/exgl/exgl.cpp) · [exglpath.cpp](../../../../libex2/exgl/exglpath.cpp) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

Use `ExglCtx::destroy()` only for contexts from `ExglCtx::create()`. In a widget, borrow the context with `canvas->gc()`. Keep borrowed images alive until their last use. [`ExglSurface::createForData()`](ExglSurface.md#createfordata) borrows the pixel buffer, including row padding. Use [`ExglSurface::release()`](ExglSurface.md#release) to release references to images created by `ExglSurface`.

To draw into an [`ExImage`](ExImage.md) named `dst`, call `ExglCtx::create(&dst)`. To apply the transformation matrix and compositing operator, set the source with `gc->setSourceSurface(&src, x, y)` and call `gc->paint()`. EXGL skips image compositing when the source and destination buffers overlap, including row padding. Use [`ExglCtx::drawImage()`](ExImage.md#exglctxdrawimage) to specify the size and position directly.

`save()` and `saveDraw()` share eight slots. Both preserve the source, transform, origin, line and font settings, `damage`, `clipObj`, and rectangular clip. Ordinary `save()` leaves the path alone. `saveDraw()` copies vertices only for an unfinished path and starts an empty path. Only after success, call `restoreDraw()` to restore the state and path.

`clip(region)` applies the current canvas origin and replaces the initial clip with the supplied region. Gaps between rectangles stay untouched. An empty region excludes every pixel. `nullptr` removes the region restriction. Keep the region alive through restoration. `clip()` narrows the clip to an axis-aligned rectangle and consumes the path. Paths hold up to 64 vertices and linear gradients accept up to eight stops.

`clipPreserve()` applies the clip and retains the path. `resetClip()` clears only the user clip and preserves the borrowed widget clip (`clipObj`) and the damage region. `clipExtents()` writes the visible bounds in user coordinates. It sets all four values to zero for an empty region and leaves them unchanged if there is no target.

Consecutive `ExglCtx::moveTo()` calls without a segment retain only the last position. `ExglCtx::showText()` advances the current point by the text advance. An isolated move does not affect a rectangular clip added after the text. If the path already contains shapes, clear it with `ExglCtx::newPath()` before adding the clip rectangle.

`ExglCtx::fill_rect_rgba()` appends a rectangle, fills the entire path, and clears it. For a single axis-aligned rectangle, EXGL uses the covered area of each edge pixel. With `ExglAntialias::Disabled`, EXGL tests pixel centers. A single `ExglCtx::stroke()` call composites each pixel once even where segments overlap.

`ExglCtx::showText()` and `ExglCtx::drawText()` apply the current source and compositing operator to the glyph mask. `ExglCtx::textMetrics()` uses the font and size restored by `ExglCtx::restore()`. For translated images, `ExglOperator::Over` and `ExglOperator::Source` use the same horizontal interpolation and vertical rounding.

**Returns**

`saveDraw()` returns `true` on success. `ExglCtx::create()` returns a context or `nullptr`. Check the result before calling instance methods. `getTarget()` returns a borrowed pointer to the target or `nullptr` if no target is set. `destroy(nullptr)` does nothing. Check the drawing result with [ExglStatus](#exglstatus). An oversized path is discarded at the next fill or stroke.

**Classification**

Synchronous CPU drawing. Serialize access to shared pixels.

**See also**

[ExglCtx](#exglctx) · [ExImage](ExImage.md) · [EXGL test](../../../../appdemo/tests/render_exgl.cpp)

## ExglClip

**Synopsis**

```cpp
#include <exglctx.h>

ExglClip(ExglCtx* gc, const ExglRect& r) noexcept;
~ExglClip() = default;
void restore() noexcept;
```

**Arguments**

- `gc` — A valid EXGL context that outlives the `ExglClip` object.
- `r` — A rectangle in window coordinates.

**Library**

`libex2`

**Description**

The constructor rounds each edge, subtracts the canvas origin, and intersects the rectangle with any enclosing `ExglClip`. An empty intersection prevents drawing.
The current path and damage region stay unchanged. `ExglCtx::resetClip()` leaves the `ExglClip` restriction in place.

Call `restore()` before leaving the block. Restore nested clips from the inside out. The destructor leaves the clip unchanged. `ExglClip` is noncopyable.

**Returns**

`restore()` returns no value.

**Classification**

Linux and Windows. Serialize access to the same context.

**Examples**

```cpp
#include <exglctx.h>

void paintClipped(ExglCtx& gl, const ExglRect& bounds) {
    ExglClip clip(&gl, bounds);
    gl.setSourceRgb(0., 0.5, 1.);
    gl.paint();
    clip.restore();
}
```

**See also**

[ExglCtx::clip](#exglctxcreate) · [ExglCtx::resetClip](#exglctxcreate) · [ExCanvas::gc](ExCanvas.md#gc)

## ExglCtx::newPath

**Synopsis**

```cpp
#include <exgl.h>

void ExglCtx::newPath() noexcept;
void ExglCtx::newSubPath() noexcept;
void ExglCtx::moveTo(double x, double y) noexcept;
void ExglCtx::lineTo(double x, double y) noexcept;
void ExglCtx::relMoveTo(double dx, double dy) noexcept;
void ExglCtx::relLineTo(double dx, double dy) noexcept;
void ExglCtx::curveTo(double x1, double y1, double x2, double y2, double x3, double y3) noexcept;
void ExglCtx::closePath() noexcept;
void ExglCtx::rectangle(double x, double y, double w, double h) noexcept;
void ExglCtx::arc(double x, double y, double radius, double start, double end) noexcept;
void ExglCtx::arcNegative(double x, double y, double radius, double start, double end) noexcept;
bool ExglCtx::hasCurrentPoint() const noexcept;
void ExglCtx::getCurrentPoint(double& x, double& y) const noexcept;

void ExglCtx::paint();
void ExglCtx::paintWithAlpha(double alpha);
void ExglCtx::stroke();
void ExglCtx::strokePreserve();
void ExglCtx::fill();
void ExglCtx::fillPreserve();
```

**Arguments**

`x` and `y` specify a point, the rectangle origin, or the center of an arc. `dx` and `dy` are offsets from the current point. `w` and `h` specify the rectangle width and height. `curveTo()` takes two control points (`x1`, `y1`) and (`x2`, `y2`) and an endpoint (`x3`, `y3`).

`radius` is the arc radius. `start` and `end` are angles in radians. `alpha` specifies the opacity from 0 to 1. In `getCurrentPoint()`, `x` and `y` receive the current point in user coordinates.

**Library**

`libex2` · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglpath.cpp](../../../../libex2/exgl/exglpath.cpp) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

`newPath()` clears the path. `newSubPath()` keeps existing contours and clears the current point. `closePath()` closes the current contour and returns the current point to its start. `arc()` follows increasing angles and `arcNegative()` follows decreasing angles.

`paint()` and `paintWithAlpha()` composite the source within the clip and retain the path. `fill()` and `stroke()` clear the path after drawing. `fillPreserve()` and `strokePreserve()` keep it for the next operation.

**Returns**

`hasCurrentPoint()` returns `true` if the path has a current point. Otherwise, `getCurrentPoint()` writes zero to both coordinates. All other methods return `void`.

**Classification**

Synchronous CPU drawing. Serialize access to shared pixels.

**See also**

[ExglCtx::create](#exglctxcreate) · [ExglStatus](#exglstatus) · [Examples](#examples)

## ExglCtx::drawText

**Synopsis**

```cpp
#include <exglfont.h>

void ExglCtx::drawText(const char* text, double x, double baseline);
void ExglCtx::blitGlyph(const ExglGlyph& glyph, double x, double baseline);
```

**Arguments**

`text` is a null-terminated UTF-8 string. `glyph` supplies a borrowed 8-bit coverage mask and its offsets. `x` and `baseline` specify the baseline origin in user coordinates.

**Library**

`libex2` · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglfont.h](../../../../libex2/exgl/exglfont.h) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

`drawText()` draws a string with the current font and size. `blitGlyph()` composites one positioned mask. Both methods transform the baseline origin, apply the current source, operator, and clip, and preserve the current point. Use `showText()` to draw at the current point and advance it.

Keep the mask readable until `blitGlyph()` returns. A font provider may reuse its buffer on the next glyph request.

**Returns**

Neither method returns a value.

**Classification**

Synchronous CPU drawing. Serialize access to shared pixels.

**See also**

[ExglCtx::showText](#exglctxcreate) · [exDrawText](#exdrawtext) · [Examples](#examples)

## AppGl

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

AppGl(ExCanvas* canvas, const ExRegion* damage) noexcept;
explicit AppGl(ExglCtx& gl) noexcept;
[[nodiscard]] bool saveDraw() noexcept;
void identityMatrix() noexcept;
void clip(const ExRegion* region) noexcept;
void restoreDraw() noexcept;
static ImageSurface surface(const ExImage& image) noexcept;
~AppGl() noexcept;
operator cairo_t* () const noexcept;
cairo_t* gc() const noexcept;
using Pattern = ExglPattern;
void set_source(const Pattern& pattern);
void set_source(cairo_pattern_t* pattern);
```

**Arguments**

- `canvas` — Initialized canvas. Keep it alive until drawing finishes.
- `damage` — Region in window coordinates. In a Draw callback, pass the region validated by the caller unchanged. For standalone image drawing, pass `nullptr` to omit the additional clip.
- `gl` supplies a standalone EXGL image target. `region` specifies the drawing region in window coordinates.
- `image` — ARGB32 image supplying the pixel address, width, height, and stride for `surface()`.
- `pattern` — An [ExglPattern](#exglpattern) object or a pointer to a Cairo pattern.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

After `canvas->prepare<AppGl>()` succeeds, borrow [`canvas->gc<AppGl>()`](ExCanvas.md#gc). Both `gc()` and implicit conversion to `cairo_t*` borrow the same context. Pass the object directly to `cairo_move_to()` or `cairo_stroke()`. Avoid `cairo_reset_clip()`, which removes the damage restriction. The [Cairo manual](https://www.cairographics.org/manual/) describes the corresponding `cairo_*` functions.

The Cairo context reuses the canvas pixels. `saveDraw()` marks external writes dirty, preserves the current path, and calls `cairo_save()` and `cairo_new_path()`. After `identityMatrix()`, `clip(damage)` adjusts the origin and calls `cairo_clip()` once for all rectangles. `restoreDraw()` clears the path, calls `cairo_restore()`, restores the previous path, flushes the surface, and invalidates the EXGL pixel cache. Keep standalone image pixels alive until the context is released.

`AppGl::Pattern` aliases `ExglPattern` in both configurations. In the Cairo build, each call to `set_source(const Pattern&)` creates a Cairo linear gradient, sets it as the source, and releases the temporary reference. Use `set_source(cairo_pattern_t*)` for more than eight stops or other pattern types.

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

`saveDraw()` returns `true` on success. The constructor and destructor return no value. `AppGl` owns the pointer obtained from `gc()` or conversion to `cairo_t*`. Do not call `cairo_destroy()` on it. `surface()` returns an `ImageSurface` smart pointer that calls `cairo_surface_destroy()`. It owns the surface and borrows the pixels. After `auto s = AppGl::surface(image)`, check the status with `cairo_surface_status(s.get())`.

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

[`AppGl`](#appgl) · [`exDrawText`](#exdrawtext) · [`exglBitmapFill`](ExImage.md#exglbitmapfill) · [Examples](#examples)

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

[`set_font`](#set_font) · [`textMetrics`](#textmetrics) · [Examples](#examples)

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

Selects the font face and size in the context. Call it before drawing in each callback.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`Face`](#face) · [`exDrawText`](#exdrawtext) · [`textMetrics`](#textmetrics) · [Examples](#examples)

## exDrawText

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color,
                const ExglPoint& point);
void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color,
                const ExglRect& box, uint32 flags = 0U);

#if CONF_CAIRO
void exDrawText(AppGl& gl, const char* text, const ExglColor& color,
                const ExglPoint& point);
void exDrawText(AppGl& gl, const char* text, const ExglColor& color,
                const ExglRect& box, uint32 flags = 0U);
#endif
```

**Arguments**

- `gl` — An `ExglCtx` or `AppGl` object with a selected font face and size.
- `text` — Null-terminated UTF-8 text.
- `color` — Text color. The function uses RGB components in the range 0 to 1 and ignores alpha.
- `point` — Baseline origin.
- `box` — Rectangle for alignment.
- `flags` — Combine the [horizontal and vertical alignment constants](ExglText.md#align) with bitwise OR. `ExglText::Left | ExglText::VCenter` aligns text to the left and centers it vertically. The default value of 0 centers the text on both axes.

**Library**

`libex2` provides the `ExglCtx` overloads. With `CONF_CAIRO=n`, `AppGl` is an alias for `ExglCtx`. With `CONF_CAIRO=y`, compile [appcommon/appgl.cpp](../../../../appcommon/appgl.cpp) with the app and link Cairo and FreeType.

**Description**

The free function `exDrawText()` takes a drawing object as its first argument and draws one line. The rectangle overload measures the text with [`gl.textMetrics(text)`](#textmetrics) and computes the baseline origin with [`ExglText::align()`](ExglText.md#align). The point overload draws at the specified origin without measuring the text again. The rectangle adds no wrapping, ellipsis, or clipping. Set a separate clip to contain long labels.

EXGL leaves the current point unchanged. Use `ExglCtx::showText()` to draw with the current source at the current point and advance the point to the end of the text. The Cairo overload of `exDrawText()` moves to the baseline origin, draws the text, and advances the current point.

Use [ExTextLayout](ExTextLayout.md#shape) to find grapheme positions or lay out paragraphs.

**Returns**

No return value.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`set_font`](#set_font) · [`textMetrics`](#textmetrics) · [`ExglText::align`](ExglText.md#align) · [Examples](#examples)

## textMetrics

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

// ExglCtx
ExglTextMetrics textMetrics(const char* text) const noexcept;

// AppGl (CONF_CAIRO=1)
ExglTextMetrics textMetrics(const char* text) const;
```

**Arguments**

`text` is a null-terminated UTF-8 string. Select the face and size with [`set_font()`](#set_font) first.

**Library**

`libex2` provides `ExglCtx`. The Cairo implementation of `AppGl` uses `appcommon/appgl.cpp` and Cairo.

**Description**

Measures the string with the current font face and size. For a label drawn repeatedly, such as a menu item, save the metrics during layout and pass them to [`ExglText::align()`](ExglText.md#align) when drawing. Measure again if the text, font face, size, or scale changes.

For vertical ink bounds or the text advance, call [`ExglCtx::textExtents()`](ExglText.md#exgltextextents) with EXGL or `cairo_text_extents()` with Cairo.

**Returns**

Returns [`ExglTextMetrics`](ExglText.md#exgltextmetrics) with the horizontal ink bearing, ink width, font height, and descent.

**Classification**

Widget drawing on Linux and Windows. Use the GUI thread.

**See also**

[`exDrawText`](#exdrawtext) · [`ExglText::align`](ExglText.md#align) · [Examples](#examples)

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

Glyph conversion. Use [`exGraphemeBoundaries()`](ExTextLayout.md#exgraphemeboundaries) for cursor boundaries in a Korean text editor.

**See also**

[ExTextLayout](ExTextLayout.md#shape) · [ExIconv](ExIconv.md#exvalidutf8) · [Examples](#examples)

## Examples

Draw a marker and a label on the same baseline without moving the current point. Set the font, size, and source before calling `drawLabel()`.

```cpp
#include <exglfont.h>

void drawLabel(ExglCtx& gc, const char* text, const ExglGlyph& marker) {
    gc.blitGlyph(marker, 4., 20.);
    gc.drawText(text, 16., 20.);
}
```

Starting at x = 1, translating by 10 and then doubling the result gives 22. Setting the translation on a context and composing the scale applies the scale first, giving 12.

```cpp
#include <exgl.h>
#include <cassert>

void checkMatrix()
{
    const auto move = ExglMatrix::translation(10., 0.);
    const auto zoom = ExglMatrix::scaling(2., 2.);
    double x = 1., y = 0.;
    move.then(zoom).transformPoint(x, y);
    assert(x == 22.);

    ExglCtx gc;
    gc.setMatrix(move);
    gc.transform(zoom);
    x = 1.;
    gc.userToDevice(x, y);
    assert(x == 12.);
    gc.deviceToUser(x, y);
    assert(x == 1.);
}
```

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
        AppGl gl(&canvas, nullptr);
        cairo_set_source_rgb(gl, 1., 1., 1.);
        cairo_paint(gl);
        cairo_set_source_rgb(gl, 1., 0., 0.);
        cairo_rectangle(gl, 10., 20., 8., 6.);
        cairo_fill(gl);
    }

    ExRegion damage(ExBox(10, 20, 18, 26));
    damage.combine(ExBox(300, 400, 308, 406));
    {
        AppGl gl(&canvas, &damage);
        cairo_set_source_rgb(gl.gc(), 1., 1., 1.);
        cairo_paint(gl.gc());
        gl.fill_rect_rgba(300., 400., 8., 6., AppGl::Color(0., 0.5, 0.5));
        if (cairo_status(gl) != CAIRO_STATUS_SUCCESS) return 2;
    }

    auto surface = AppGl::surface(canvas.fbo);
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

The `drawGauge` callback draws an orange arc and percentage on a dark panel. The callback measures the text once to calculate the minimum width and center the text. The minimum width includes 12 pixels of padding on each side. After `Face::initFtLib()`, prepare the font with `AppGl::Face face{};` and `face.load(dir, "NanumGothic.ttf")`. On success, use `ExDrawFunc(drawGauge, face.crf)`.

After disposing of windows that use the face, call `face.destroy()`. Balance initialization with `Face::finiFtLib()` even if loading fails.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <exgltypes.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

void drawGauge(cairo_font_face_t* font, ExCanvas* canvas,
               const ExWgtRes* widget, const ExRegion* damage) {
    if (!font) return;
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    const AppGl::Rect rect(widget->calcRect());
    AppGl::Color bg;
    bg.setv(0x2D3440U);
    gl.fill_rect_rgba(rect, bg);

    const int value = std::clamp(widget->value, 0, 100);
    char text[8];
    std::snprintf(text, sizeof(text), "%d%%", value);
    gl.set_font(font, 18.);
    const auto metrics = gl.textMetrics(text);
    if (rect.w < std::ceil(metrics.width) + 24. || rect.h < 28.) return gl.restoreDraw();
    const double radius = std::min(rect.w, rect.h) / 2. - 4.;
    constexpr double pi = 3.141592653589793;
    cairo_arc(gl, rect.x + rect.w / 2., rect.y + rect.h / 2., radius,
           -pi / 2., -pi / 2. + 2. * pi * value / 100.);
    cairo_set_line_width(gl, 4.);
    cairo_set_source_rgb(gl, .9, .5, .1);
    cairo_stroke(gl);
    const auto at = ExglText::align(metrics, rect);
    exDrawText(gl, text, AppGl::Color(1., 1., 1.), at);
    gl.restoreDraw();
}
```

This function sets a red-to-blue gradient as the source of an existing EXGL context.

```cpp
#include <exgl.h>

void setGradient(ExglCtx* gc)
{
    if (!gc) return;
    ExglPattern pattern(0., 0., 100., 0.);
    pattern.addColorStop(0., 1., 0., 0.);
    pattern.addColorStop(1., 0., 0., 1.);
    gc->setSource(pattern);
}
```

[cairo.cpp](../../../../libex2/exux/tests/cairo.cpp) · [Back to top](#appgl-class) · [API index](README.md)
