# ExTextLayout class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTextLayout.md)

Draw `한` and its decomposed form `한` at the same width while retaining their original UTF-8 byte positions. Use `ExTextLayout` for positions on one line and [`ExTextLayout::Block`](#block) for wrapping, caret positions, and selections in multiline or bidirectional text.

`<extextlayout.h>` declares the `ExTextLayout` class for single-line layout and the grapheme and NFC functions. To find the baseline origin from saved metrics, use [`ExglText::align()`](ExglText.md#align).

[libex2/exux/extextlayout.h](../../../../libex2/exux/extextlayout.h) · [libex2/exux/extextlayout.cpp](../../../../libex2/exux/extextlayout.cpp) · [libex2/exux/extextblock.cpp](../../../../libex2/exux/extextblock.cpp) · [libex2/exux/excore.cpp](../../../../libex2/exux/excore.cpp)

[`exGraphemeBoundaries`](#exgraphemeboundaries) · [`exNormalizeNfc`](#exnormalizenfc) · [`shape`](#shape) · [`xAt`](#xat) · [`align`](#align) · [`draw`](#draw) · [`Block`](#block) · [`hitTest`](#hittest)

## exGraphemeBoundaries

**Synopsis**

```cpp
#include <extextlayout.h>

std::vector<size_t> exGraphemeBoundaries(std::string_view text);
size_t exPrevGrapheme(std::string_view text, size_t pos) noexcept;
size_t exNextGrapheme(std::string_view text, size_t pos) noexcept;
int32 exGraphemeCells(std::string_view cluster) noexcept;
```

**Arguments**

Pass the UTF-8 source in `text` and a zero-based byte position in `pos`. Pass one complete grapheme in `cluster`. Inputs are limited to `INT32_MAX` bytes.

**Library**

`libexux` → `libex2`

**Description**

ICU finds the grapheme boundaries. Before reusing the break iterator on the same thread, the toolkit detaches the previous text. One deletion removes `한` or `한`, while `ㅎㅏㄴ` consists of three separate compatibility jamo. A CR followed by LF is also a single step. Use `exPrevGrapheme()` and `exNextGrapheme()` to move one step in valid input. Cache the boundary list for repeated lookups on the same line.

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
#include <extextlayout.h>

bool exNormalizeNfc(std::string_view text, std::string& out);
```

**Arguments**

`text` is UTF-8 input. The caller owns `out`. The two arguments may refer to the same string.

**Library**

`libexux` → `libex2`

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
#include <extextlayout.h>

bool shape(ExglCtx* gc, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
```

**Arguments**

Select the font and size on `gc` first. Pass a single left-to-right line in `text`. Use a finite positive size up to 4096 for FreeType fonts. Other providers also require a finite positive size. Supply finite values for `tabWidth` and `cellWidth` in EXGL user units.

**Library**

`libexux` → `libex2`

**Description**

ICU finds grapheme boundaries in the original UTF-8 text and normalizes each grapheme to NFC for display. The caret follows the original boundaries even when normalization changes the byte count or a ligature spans several graphemes. It never stops inside a single grapheme made up of Hangul jamo or a base character and combining marks.

[HanShape](../../../../libex2/exux/exhanshape.cpp) in `libexux` lays out modern Hangul, Latin letters, and digits from left to right for supported FreeType fonts. EXGL draws the resulting glyphs by index and position in the selected font. For a missing grapheme, HanShape checks the default font and then the [additional fallback fonts](ExRes.md#setfallbackfonts) in the same registry. It uses the first face that covers the entire grapheme. EXGL uses Unicode code points for font packs and for fonts that HanShape does not support.

A positive `cellWidth` sets a fixed cell width and disables kerning (`kern`) and the `liga` and `clig` ligature features in HanShape. If `tabWidth` is zero or negative, the tab interval spans four fixed-width cells or, for variable-width text, the advance of four spaces. The default interval is at least one user unit. Use [`Block::layout()`](#block) for line separators, automatic wrapping, or bidirectional paragraphs. [appdemo2](../../../../appdemo2/src/view/drawing.cpp) uses `ExTextLayout` for `CONF_CAIRO=n`. The default `y` build draws glyphs from the same layout module with Cairo.

A successful [font lookup](ExRes.md#font) or `shape()` call does not guarantee glyph coverage. For an EXGL bitmap pack, check the required glyphs with `exglHasGlyphs()` before drawing.

**Returns**

Returns `true` if layout succeeds, even for an empty line. Returns `false` if the input is invalid or font processing fails. Each call discards the previous layout.

**Classification**

Call on the GUI thread.

**See also**

[`xAt`](#xat) · [`align`](#align) · [`draw`](#draw) · [Examples](#examples)

## xAt

**Synopsis**

```cpp
#include <extextlayout.h>

float64 width() const noexcept;
float64 xAt(size_t byte) const noexcept;
float64 xAfter(size_t byte) const noexcept;
size_t byteAt(float64 x) const noexcept;
```

**Arguments**

`byte` is a UTF-8 byte offset in the original line. `x` is the horizontal distance from the line origin.

**Library**

`libexux` → `libex2`

**Description**

Uses the last `shape()` result. Pass both selection endpoints to `xAt()` to get the highlight edges. Subtract the drawn line origin from a click coordinate before calling `byteAt()`.

For a point halfway between two distinct boundary coordinates, `byteAt()` chooses the boundary on the right. When several boundaries share a coordinate because a grapheme has zero width, a click at that coordinate returns the first such boundary. A failed `shape()` clears the previous positions, so `width()`, `xAt()`, `xAfter()`, and `byteAt()` all return zero.

**Returns**

`width()` returns the advance of the whole line. `xAt()` returns the coordinate at the boundary at or before the requested byte. `xAfter()` returns the coordinate at or after that byte. Both functions preserve an exact boundary. `byteAt()` returns the byte offset of the nearest boundary. All four return zero for an empty line.

**Classification**

Call on the GUI thread.

**See also**

[`shape`](#shape) · [`exGraphemeBoundaries`](#exgraphemeboundaries) · [Examples](#examples)

## align

**Synopsis**

```cpp
#include <extextlayout.h>

ExglPoint align(ExglCtx* gc, const ExglRect& rc, uint32 flags = 0U) const;
```

**Arguments**

- `gc` is an EXGL context with the face and size used for [`shape()`](#shape).
- `rc` is the rectangle in which to align the line.
- `flags` combines the [horizontal and vertical `ExglText` constants](ExglText.md#align) with bitwise OR. The default value of 0 centers the line on both axes.

**Library**

`libexux` → `libex2`

**Description**

Passes the total advance [`width()`](#xat) from `shape()` and the font height and descent from `gc` to [`ExglText::align()`](ExglText.md#align) with `xBearing` set to zero. The advance includes tabs, fixed-width cells, and leading and trailing spaces, so the origin can differ from the one computed with ink bounds.

**Returns**

Returns the baseline origin for [`draw()`](#draw) without drawing.

**Classification**

Call on the GUI thread.

**See also**

[`shape`](#shape) · [`width`](#xat) · [`draw`](#draw) · [`ExglTextMetrics`](ExglText.md#exgltextmetrics) · [Examples](#examples)

## draw

**Synopsis**

```cpp
#include <extextlayout.h>

void draw(ExglCtx* gc, float64 x, float64 baseline) const;
```

**Arguments**

`gc` is an EXGL context with the face and size used for [`shape()`](#shape). `x` and `baseline` are the horizontal and vertical coordinates of the baseline origin.

**Library**

`libexux` → `libex2`

**Description**

Select a source color and draw the positioned glyphs on one line. To align the line in a rectangle, pass `x` and `y` from [`align()`](#align) as `x` and `baseline`.

**Returns**

No return value.

**Classification**

Call on the GUI thread.

**See also**

[`shape`](#shape) · [`align`](#align) · [`ExTextField`](ExTextField.md) · [Examples](#examples)

## Block

**Synopsis**

```cpp
#include <extextlayout.h>

class ExTextLayout::Block {
public:
    enum class Wrap { NoWrap, Unicode, PreferSpaces };
    enum class Direction { Auto, Ltr, Rtl };
    struct Options {
        Wrap wrap = Wrap::PreferSpaces;
        Direction direction = Direction::Auto;
        uint32 align = ExglText::Left | ExglText::Top;
        float64 lineGap = 0., paragraphGap = 0., firstLineIndent = 0.;
        float64 tabWidth = 0., cellWidth = 0.;
    };
    struct Line {
        size_t start, end, next;
        float64 x, y, width, height, baseline;
        bool rtl;
    };
    struct Style {
        size_t start, end;
        uint32 color;
    };

    bool layout(ExglCtx* gc, std::string_view text, const ExglRect& box, const Options& options);
    size_t lineCount() const noexcept;
    const Line& line(size_t index) const;
    float64 width() const noexcept;
    float64 height() const noexcept;
    void draw(ExglCtx* gc, float64 dx = 0., float64 dy = 0.,
              const std::vector<Style>& styles = {}) const;
};
```

**Arguments**

These members belong to `ExTextLayout::Block`. Set the font on `gc` as for [`shape()`](#shape). Pass the original UTF-8 text in `text`. Use finite coordinates and nonnegative dimensions for `box`. `index` is the zero-based display line number. `dx` and `dy` translate the drawing only.

Omit `styles` to use the current source for the entire paragraph. Supply nonoverlapping UTF-8 byte ranges `[start, end)` in the original text, ordered by start position. Pass straight `0xAARRGGBB` values in `color`. When the style takes effect, [`ExImage::premultiplyArgb()`](ExImage.md#premultiplyargb) converts the color once.

**Library**

`libexux` → `libex2`

**Description**

| `Options` field | Default and behavior |
| --- | --- |
| `wrap` | `PreferSpaces`, the default, favors legal breaks after spaces, tabs, and ideographic spaces. `Unicode` uses ICU break opportunities. `NoWrap` honors only explicit breaks. |
| `direction` | `Auto`, the default, resolves the base direction of each paragraph. `Ltr` and `Rtl` set the paragraph base direction to left-to-right and right-to-left, respectively. |
| `align` | Defaults to `ExglText::Left \| ExglText::Top`. Aligns each line horizontally and the whole block vertically. Left and right remain physical edges in either direction. |
| `lineGap`, `paragraphGap`, `firstLineIndent` | The gap between lines, the extra gap between paragraphs, and the first-line indent from the paragraph’s leading edge. Each accepts finite nonnegative values and defaults to zero. |
| `tabWidth`, `cellWidth` | Use the units and defaults of [`shape()`](#shape). Tab stops restart on each display line. |

CRLF counts as one break. CR, LF, NEL, and U+2029 separate paragraphs. U+2028 starts a new line in the same paragraph. An empty string occupies one line. The height includes an empty line after a final break. Automatic wrapping uses measured advances to select a break, then shapes the line again to account for changes in kerning and joining forms. Long words can break at grapheme boundaries. One grapheme or a group joined by nonbreaking spaces may exceed the available width.

ICU resolves the paragraph direction before ordering the directional runs on each line. [HanShape](../../../../libex2/exux/exhanshape.cpp) handles mirrored brackets, Hebrew combining marks, Arabic joining forms, and font ligatures in right-to-left runs. Results depend on glyph coverage and the font’s OpenType tables. Register a font with Hebrew or Arabic coverage separately. Tests on Linux used DejaVu Sans for Hebrew and Arabic and Noto Sans Arabic for Arabic joining forms.

`layout()` reuses a result when the text, font, size, font registrations, box, and options match. Select the same font and size before calling `draw()`. The box sets no line limit and adds no clip. Set a clip to restrict drawing to the widget’s visible area.

For syntax highlighting, pass color ranges to `draw()` while keeping the line intact. Combining marks and ligatures take the color at the first source byte of their cluster. Gaps use the original drawing source, which remains active after drawing. Color changes preserve bidirectional ordering and caret positions.

When scrolling, keep the layout box fixed and change only `dx` and `dy`. With translation alone, EXGL locates the visible part of a long line, allowing for glyphs that extend past their cluster boundaries. FreeType faces cache small glyph masks independently of color.

**Returns**

`layout()` returns `true` on success. Invalid input, an invalid font, or a layout failure clears the previous result and returns `false`. `lineCount()` returns the number of display lines, `width()` the maximum line width including indentation, and `height()` the total height including spacing. All three return zero without a layout. `draw()` returns no value.

`line(index)` returns a const reference to a display line. An index at or above `lineCount()` throws `std::out_of_range`. `[start, end)` covers the displayed bytes in the source and `[end, next)` covers a separator. An automatic break normally has `end == next`. A single space between words that exceeds the available width becomes a separator to avoid a line containing only that space. `x` and `y` locate the top left of the line, `width` and `height` give its size, and `baseline` gives its baseline y coordinate. `rtl` identifies a right-to-left paragraph base direction.

**Classification**

Call on the GUI thread.

**See also**

[`hitTest`](#hittest) · [`ExRes::setFallbackFonts`](ExRes.md#setfallbackfonts) · [`ExLabel`](ExLabel.md) · [Examples](#examples)

## hitTest

**Synopsis**

```cpp
#include <extextlayout.h>

// ExTextLayout::Block
struct Position {
    size_t byte = 0;
    bool trailing = false;
};

size_t lineAt(Position pos) const noexcept;
Position hitTest(float64 x, float64 y) const noexcept;
ExglRect caretRect(Position pos) const noexcept;
Position moveVisual(Position pos, int dir) const noexcept;
std::vector<ExglRect> selectionRects(size_t start, size_t end) const;
```

**Arguments**

`Position::byte`, `start`, and `end` are UTF-8 byte offsets in the source. `x` and `y` use the original layout coordinates. Subtract any translation passed to `draw()` from the pointer coordinates. Use a negative `dir` for left and a positive value for right.

**Library**

`libexux` → `libex2`

**Description**

A byte offset can have two caret locations at a wrap or a change of direction. A `true` value of `trailing` attaches the caret to the end of the preceding grapheme. A `false` value attaches it to the start of the next grapheme. Keep both fields returned by `hitTest()` to restore the same location.

**Returns**

`lineAt()` returns the display line index, `hitTest()` a grapheme boundary near the pointer, and `caretRect()` the caret rectangle. `moveVisual()` returns the next position in visual order, keeping the original position for zero `dir`. `selectionRects()` returns the highlight rectangles for the source selection. A multiline selection or a single line with mixed directions can produce several rectangles.

**Classification**

Call on the GUI thread.

**See also**

[`Block`](#block) · [`ExTextField`](ExTextField.md) · [Examples](#examples)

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
         examples && /^```cpp$/ && ++n == 1 {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/en/api/ExTextLayout.md > "$work/text.cpp"
    g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
        "$work/text.cpp" \
        out/dbg/libexux_x11_x64.a out/dbg/libex2_x11_x64.a \
        -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype \
        -licui18n -licuuc -licudata -o "$work/text"
    "$work/text"
)
```

### Check wrapped lines and caret positions

The example draws `A B` and `한` on a memory canvas with NanumGothic. Each cell is 8 units wide and the line is 16 units wide. The first line contains A and a space, the second B, and the third 한 after the explicit break. B appears in orange and 한 in light blue. At byte offset 2, `trailing` distinguishes the end of the first line from the start of the second.

```cpp
#include <exux2.h>
#include <cassert>
#include <cstdio>

int main() {
    auto fonts = ExRes::makeIsolated();
    std::string error;
    if (!fonts->loadFont("body", "appdemo/res/font/NanumGothic.ttf", error)) return 1;
    ExCanvas canvas;
    if (!canvas.init(80, 120)) return 1;
    ExglCtx gl(&canvas, nullptr);
    gl.set_font(fonts->font("body"), 16.);
    gl.set_source_rgb(1., 1., 1.);

    using Block = ExTextLayout::Block;
    Block block;
    Block::Options options;
    options.wrap = Block::Wrap::PreferSpaces;
    options.align = ExglText::Left | ExglText::VCenter;
    options.cellWidth = 8.;
    options.lineGap = 2.;
    options.paragraphGap = 4.;
    const ExglRect box(8, 0, 16, 120);
    if (!block.layout(gl.gc(), u8"A B\n\uD55C", box, options)) return 1;
    assert(block.lineCount() == 3);
    assert(block.lineAt({2, true}) == 0 && block.lineAt({2, false}) == 1);
    assert(block.line(1).end == 3 && block.line(1).next == 4);
    const auto caret = block.caretRect({2, false});
    assert(block.hitTest(caret.x, caret.y).byte == 2);
    const std::vector<Block::Style> styles{{2, 3, 0xffff8800U}, {4, 7, 0xff44ccffU}};
    block.draw(gl.gc(), 0., 0., styles);
    std::printf("%zu display lines\n", block.lineCount());
}
```

On x86-64 Linux, run the commands above from `extk-1.2/`. Change `++n == 1` to `++n == 2` in the `awk` condition to extract the second example. The program prints `3 display lines` on success.

### Draw the glyphs

![In A한B the middle grapheme spans byte offsets 1 to 4 when precomposed and 1 to 10 when decomposed.](img/ExTextLayout.svg)

Call from a widget paint callback after setting a font and color. The function shapes the three decomposed jamo as one grapheme, draws it at the left edge of the rectangle with vertical centering, and returns its width.

```cpp
#include <extextlayout.h>

float64 drawSyllable(ExglCtx* gc, const ExglRect& rc) {
    ExTextLayout line;
    if (!line.shape(gc, u8"\u1112\u1161\u11AB")) return 0.;
    const auto p = line.align(gc, rc, ExglText::Left | ExglText::VCenter);
    line.draw(gc, p.x, p.y);
    return line.xAt(9);
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [Back to top](#extextlayout-class) · [API index](README.md)
