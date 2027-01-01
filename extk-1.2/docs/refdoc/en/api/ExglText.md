# ExglText struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExglText.md)

Compute the baseline origin in a rectangle from text and font metrics. [`ExglCtx::Text`](AppGl.md#exglctx) is an alias for `ExglText`. Use [ExTextLayout](ExTextLayout.md#shape) to lay out a line, find grapheme positions, or highlight a selection.

[libex2/exgl/exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [libex2/exgl/exgl.h](../../../../libex2/exgl/exgl.h)

[`ExglFontExtents`](#exglfontextents) · [`ExglTextExtents`](#exgltextextents) · [`ExglTextMetrics`](#exgltextmetrics) · [`align`](#align)

## ExglFontExtents

**Synopsis**

```cpp
#include <exgl.h>

struct ExglFontExtents {
    double ascent, descent, height, max_x_advance, max_y_advance;
};

ExglFontExtents ExglCtx::fontExtents() const noexcept;
```

**Arguments**

Uses the font face and size set on the current context.

**Library**

`libex2` · [exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h)

**Description**

`ascent` and `descent` are the distances above and below the baseline. `height` is the line height. `max_x_advance` and `max_y_advance` are the maximum horizontal and vertical advances of a single glyph.

**Returns**

Returns the font measurements as an `ExglFontExtents` value.

**Classification**

For use with an EXGL drawing context.

**See also**

[`ExglTextExtents`](#exgltextextents) · [`ExglTextMetrics::from()`](#exgltextmetrics) · [Examples](#examples)

## ExglTextExtents

**Synopsis**

```cpp
#include <exgl.h>

struct ExglTextExtents {
    double x_bearing, y_bearing, width, height, x_advance, y_advance;
};

ExglTextExtents ExglCtx::textExtents(const char* text) const noexcept;
```

**Arguments**

`text` is a null-terminated UTF-8 string.

**Library**

`libex2` · [exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h)

**Description**

`x_bearing` and `y_bearing` are the offsets from the baseline origin to the top left of the ink bounds. `width` and `height` are the dimensions of those bounds. `x_advance` and `y_advance` give the displacement to the next text origin. A trailing space can increase the advance without changing the ink width.

**Returns**

Returns the text measurements as an `ExglTextExtents` value.

**Classification**

For use with an EXGL drawing context.

**See also**

[`ExglFontExtents`](#exglfontextents) · [`ExglTextMetrics::from()`](#exgltextmetrics) · [Examples](#examples)

## ExglTextMetrics

**Synopsis**

```cpp
#include <exgltypes.h>

struct ExglTextMetrics {
    float64 xBearing, width, height, descent;

    template<class FontExtents, class TextExtents>
    static ExglTextMetrics from(const FontExtents& fe, const TextExtents& te) noexcept;
};
```

**Arguments**

`fe` and `te` are font and text extents measured with the same face and size. Use `ExglFontExtents` and `ExglTextExtents` with EXGL, or `cairo_font_extents_t` and `cairo_text_extents_t` with Cairo.

**Library**

`libex2` · `<exgltypes.h>`

**Description**

`xBearing` is the horizontal offset from the baseline origin to the left edge of the ink. It can be negative. `width` is the width to align. `height` and `descent` are the font height and descent. [`textMetrics()`](AppGl.md#textmetrics) uses the ink width. [`ExTextLayout::align()`](ExTextLayout.md#align) uses zero for `xBearing` and the total advance for the width.

**Returns**

`from()` returns an `ExglTextMetrics` containing `te.x_bearing`, `te.width`, `fe.height`, and `fe.descent`, in that order.

**Classification**

Metric conversion. No drawing context is required.

**See also**

[`textMetrics`](AppGl.md#textmetrics) · [`align`](#align) · [Examples](#examples)

## align

**Synopsis**

```cpp
#include <exgltypes.h>

static constexpr uint32 Left    = (1U << 0);
static constexpr uint32 Right   = (2U << 0);
static constexpr uint32 Center  = (0U << 0);
static constexpr uint32 Top     = (1U << 2);
static constexpr uint32 Bottom  = (2U << 2);
static constexpr uint32 VCenter = (0U << 2);

static ExglPoint align(const ExglTextMetrics& m, const ExglRect& r,
                       uint32 flags = 0U) noexcept;
```

**Arguments**

- `m` contains [previously computed metrics](#exgltextmetrics).
- `r` specifies the alignment rectangle.
- `flags` combines one horizontal constant (`ExglText::Left`, `ExglText::Center`, or `ExglText::Right`) with one vertical constant (`ExglText::Top`, `ExglText::VCenter`, or `ExglText::Bottom`) using bitwise OR. The default value of 0 centers the text on both axes.

**Library**

`libex2` · `<exgltypes.h>`

**Description**

The static inline function `ExglText::align()` computes the horizontal position from `xBearing` and `width` and the vertical position from `height` and `descent`. For a text string, obtain the metrics with [`gl.textMetrics(text)`](AppGl.md#textmetrics). Reuse the metrics when drawing the same string with the same face, size, and scale.

**Returns**

Returns the baseline origin to pass to [`exDrawText()`](AppGl.md#exdrawtext).

**Classification**

No drawing context is required.

**See also**

[`ExglTextMetrics`](#exgltextmetrics) · [`textMetrics`](AppGl.md#textmetrics) · [`ExTextLayout::align`](ExTextLayout.md#align) · [Examples](#examples)

## Examples

### Find the baseline origin from saved metrics

Center a label in a rectangle 100 units wide and 40 units high. The ink starts two units to the right of the baseline origin, so the baseline starts at `(34, 29)` and the left edge of the ink is at `x = 36`. With the same metrics, bottom-right alignment places the baseline origin at `(60, 41)`.

```cpp
#include <exgl.h>
#include <cassert>

int main() {
    const ExglFontExtents fe{12., 4., 16., 16., 0.};
    const ExglTextExtents te{2., -12., 48., 16., 52., 0.};
    const auto metrics = ExglTextMetrics::from(fe, te);
    const ExglRect rc(10., 5., 100., 40.);
    const auto at = ExglText::align(metrics, rc);
    assert(at.x == 34. && at.y == 29.);

    const auto corner = ExglText::align(metrics, rc, ExglText::Right | ExglText::Bottom);
    assert(corner.x == 60. && corner.y == 41.);
}
```

Set `example=ExglText` in [Run standalone examples](README.md#run-standalone-examples).

### Measure a label once and draw it twice

Call this function after selecting a font face and size. The function measures the title once, draws the shadow one pixel to the right and down from the baseline origin, and draws the text at the origin. Only `libex2` is required.

```cpp
#include <exgl.h>

void drawTitle(ExglCtx& gl, const char* title, const ExglRect& rc) {
    const auto metrics = gl.textMetrics(title);
    const auto at = ExglText::align(metrics, rc, ExglText::Right);
    const ExglPoint shadow(at.x + 1., at.y + 1.);
    exDrawText(gl, title, ExglCtx::Color(0.), shadow);
    exDrawText(gl, title, ExglCtx::Color(1.), at);
}
```

[Back to top](#exgltext-struct) · [API index](README.md)
