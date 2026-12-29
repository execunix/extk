# ExTextLayout class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTextLayout.md)

Draw `한` and its decomposed form `한` at the same width while retaining their original UTF-8 byte positions. Measure editing boundaries, glyphs, selections, and pointer hits one line at a time.

[libex2/exux/extextlayout.h](../../../../libex2/exux/extextlayout.h) · [libex2/exux/extextlayout.cpp](../../../../libex2/exux/extextlayout.cpp)

[`exGraphemeBoundaries`](#exgraphemeboundaries) · [`exNormalizeNfc`](#exnormalizenfc) · [`shape`](#shape) · [`xAt`](#xat) · [`draw`](#draw)

## exGraphemeBoundaries

**Synopsis**

```cpp
#include <exux2.h>

std::vector<size_t> exGraphemeBoundaries(std::string_view text);
size_t exPrevGrapheme(std::string_view text, size_t pos) noexcept;
size_t exNextGrapheme(std::string_view text, size_t pos) noexcept;
int32 exGraphemeCells(std::string_view cluster) noexcept;
```

**Arguments**

Pass the UTF-8 source in `text` and a zero-based byte position in `pos`. Pass one complete grapheme in `cluster`. Inputs are limited to `INT32_MAX` bytes.

**Library**

`libextk` → `libex2`

**Description**

ICU supplies grapheme boundaries. One deletion removes `한` or `한`, while `ㅎㅏㄴ` consists of three separate compatibility jamo. A CR followed by LF is also a single step. Use `exPrevGrapheme()` and `exNextGrapheme()` to move one step in valid input. Cache the boundary list for repeated lookups on the same line.

| Input | UTF-8 byte boundaries | Number of fixed-width cells |
| --- | --- | --- |
| `한` | 0, 3 | 2 |
| `한` | 0, 9 | 2 |
| `ㅎㅏㄴ` | 0, 3, 6, 9 | 2 + 2 + 2 |
| `ﾡ` (halfwidth Hangul kiyeok, U+FFA1) | 0, 3 | 2 |

**Returns**

The list includes both ends. Empty input yields `{0}`. Invalid UTF-8 or an ICU failure yields an empty vector. Movement stops at either end and stays at the current position if ICU cannot initialize. `exGraphemeCells()` assigns two cells to Hangul, wide or full-width characters, and emoji presentation, and one to ordinary Latin letters.

**Classification**

String processing. Keep the input valid throughout the call.

**See also**

[`exValidUtf8`](ExIconv.md#exvalidutf8) · [`ExTextField`](ExTextField.md) · [Examples](#examples)

## exNormalizeNfc

**Synopsis**

```cpp
#include <exux2.h>

bool exNormalizeNfc(std::string_view text, std::string& out);
```

**Arguments**

`text` is UTF-8 input. The caller owns `out`. The two arguments may refer to the same string.

**Library**

`libextk` → `libex2`

**Description**

Convert to NFC for comparison or search. `한` becomes `한` and `ㅎㅏㄴ` stays unchanged. To navigate to a match, look up the same grapheme ordinal in the original and normalized strings. Keep file paths and source bytes unchanged.

Normalization continues past embedded NUL bytes. The output can be longer than the input. For example, `U+0344` expands to `U+0308 U+0301`.

**Returns**

Returns `true` on success. If the input is invalid UTF-8, exceeds `INT32_MAX` bytes, or triggers an ICU error, the function leaves `out` unchanged and returns `false`.

**Classification**

String processing. Keep the input valid throughout the call.

**See also**

[`exGraphemeBoundaries`](#exgraphemeboundaries) · [`extkbldr`](../app/extkbldr.md) · [Examples](#examples)

## shape

**Synopsis**

```cpp
#include <exux2.h>

bool shape(Exgl::Context* cr, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
```

**Arguments**

Select the font and size on `cr` first. Pass a single left-to-right line in `text`. `tabWidth` and `cellWidth` use EXGL user units.

**Library**

`libextk` → `libex2`

**Description**

ICU finds grapheme boundaries in the original UTF-8 string and normalizes each cluster to NFC. EXGL uses glyph advances from the font pack or FreeType. A positive `cellWidth` sets a fixed width for each cell. If `tabWidth` is zero or negative, the tab interval spans four fixed-width cells or, for variable-width text, the advance of four spaces. The minimum interval in this case is one user unit. [appdemo2](../../../../appdemo2/src/view/drawing.cpp) shows how the app positions glyphs with Cairo.

Missing glyphs do not trigger automatic font substitution. The caller handles bidirectional paragraphs and line wrapping.

A successful [font lookup](ExRes.md#font) or `shape()` call does not guarantee glyph coverage. For an EXGL bitmap pack, check the required glyphs with `exglHasGlyphs()` before drawing.

**Returns**

Returns `true` if layout succeeds, even for an empty line. Returns `false` if the input is invalid or font processing fails. Each call discards the previous layout.

**Classification**

Call on the GUI thread.

**See also**

[`xAt`](#xat) · [`draw`](#draw) · [Examples](#examples)

## xAt

**Synopsis**

```cpp
#include <exux2.h>

float64 width() const noexcept;
float64 xAt(size_t byte) const noexcept;
size_t byteAt(float64 x) const noexcept;
```

**Arguments**

`byte` is a UTF-8 byte offset in the original line. `x` is the horizontal distance from the line origin.

**Library**

`libextk` → `libex2`

**Description**

Uses the last `shape()` result. Pass both selection endpoints to `xAt()` to get the highlight edges. Subtract the drawn line origin from a click coordinate before calling `byteAt()`.

A point exactly halfway between two boundaries maps to the right boundary in `byteAt()`. A failed `shape()` clears the previous positions, so `width()`, `xAt()`, and `byteAt()` all return zero.

**Returns**

`width()` returns the advance of the whole line. `xAt()` returns the coordinate at the boundary at or before the requested byte. `byteAt()` returns the byte offset of the nearest boundary. All three return zero for an empty line.

**Classification**

Call on the GUI thread.

**See also**

[`shape`](#shape) · [`exGraphemeBoundaries`](#exgraphemeboundaries) · [Examples](#examples)

## draw

**Synopsis**

```cpp
#include <exux2.h>

Exgl::Point align(Exgl::Context* cr, const Exgl::Rect& rc, uint32 flags = 0U) const;
void draw(Exgl::Context* cr, float64 x, float64 baseline) const;
```

**Arguments**

`rc` is the alignment rectangle. Combine flags such as `Exgl::Left` and `Exgl::VCenter` in `flags`. `x` and `baseline` specify the line origin and baseline.

**Library**

`libextk` → `libex2`

**Description**

Keep the face and size used by `shape()` and select a source color. `align()` uses the total line advance [`width()`](#xat), including tabs and fixed-width cells, for horizontal alignment. It uses the font height and descent for vertical alignment. The default `flags` value centers the line on both axes.

**Returns**

`align()` returns the point to pass to `draw()`. `draw()` returns no value.

**Classification**

Call on the GUI thread.

**See also**

[`shape`](#shape) · [`ExTextField`](ExTextField.md) · [Examples](#examples)

## Examples

### Check Hangul and NFC

The decomposed syllable in `A한B` occupies nine bytes. This example checks its byte boundaries, the cell count for halfwidth Hangul, composition after a NUL byte, and a character that expands during normalization.

```cpp
#include <extextlayout.h>
#include <cassert>
#include <cstdio>

int main() {
    const std::string jamo = u8"\u1112\u1161\u11AB";
    const auto boundaries = exGraphemeBoundaries("A" + jamo + "B");
    assert((boundaries == std::vector<size_t>{0, 1, 10, 11}));
    assert(exGraphemeCells(u8"\uFFA1") == 2);

    const std::string prefix("A\0", 2);
    std::string nfc;
    if (!exNormalizeNfc(prefix + jamo, nfc)) return 1;
    assert(nfc == prefix + u8"\uD55C");
    if (!exNormalizeNfc(u8"\u0344", nfc)) return 1;
    assert(nfc == u8"\u0308\u0301");
    std::puts("UTF-8 and NFC checks passed");
}
```

Run from `extk-1.2/` on x86-64 Linux. The program prints `UTF-8 and NFC checks passed` on success and needs no X server.

```sh
(
    set -eu
    make -C libex2/exux CONF_X11=y target-ar
    work=$(mktemp -d)
    awk '/^## Examples$/ {examples=1}
         examples && /^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/en/api/ExTextLayout.md > "$work/text.cpp"
    g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
        "$work/text.cpp" \
        out/dbg/libextk_x11_x64.a out/dbg/libex2_x11_x64.a \
        -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype \
        -licuuc -o "$work/text"
    "$work/text"
)
```

### Draw the glyphs

![In A한B the middle grapheme spans byte offsets 1 to 4 when precomposed and 1 to 10 when decomposed.](img/ExTextLayout.svg)

Call from a widget paint callback after setting a font and color. The width comes from shaping all three decomposed jamo together.

```cpp
#include <exux2.h>

float64 drawSyllable(Exgl::Context* cr, const Exgl::Rect& rc) {
    ExTextLayout line;
    if (!line.shape(cr, u8"\u1112\u1161\u11AB")) return 0.;
    const auto p = line.align(cr, rc);
    line.draw(cr, p.x, p.y);
    return line.xAt(9);
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [Back to top](#extextlayout-class) · [API index](README.md)
