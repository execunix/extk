# ExLabel class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExLabel.md)

Use `create()` for text alone or text over an image. The image-only factory `createImage()` also returns `ExLabel*`. These two factories correspond to the XML tags `<Label>` and `<Image>`, respectively.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`createImage`](#createimage) · [`setText`](#settext) · [`setSrc`](#setsrc) · [`setFit`](#setfit) · [`setAlign`](#setalign) · [`setWrap`](#setwrap)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExLabel* create(ExWidget* parent);
```

**Arguments**

`parent` is the parent widget for the label.

**Library**

`libexux` → `libex2`

**Description**

A new label starts at the origin with zero width and height. Set the bounds with [setGeometry()](ExBasic.md#setgeometry) and the text with [setText()](#settext). When a source ID is set, the label paints the background and border, then the image, then the text. The image and text share the same widget bounds.

At initialization the label inherits the [resource scope](ExRes.md#makeisolated) of its nearest [ExBasic](ExBasic.md) ancestor in the same `ExWindow`. Destroy the label with its parent or call `destroy()`. `ExApp::collect()` reclaims the memory.

**Returns**

Returns a pointer to the dynamically allocated label. `uiClass()` returns `&ExLabel::klass`. Object allocation failure throws `std::bad_alloc`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`createImage`](#createimage) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## createImage

**Synopsis**

```cpp
#include <exux2.h>

static ExLabel* createImage(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the parent widget for the label.

**Library**

`libexux` → `libex2`

**Description**

An image-only label adds `src` and `fit` to the common properties. Its XML descriptor omits `text`, `align`, `valign`, and `wrap`, so [setProp()](ExBasic.md#setprop) rejects them. Calling `setText()` in C++ stores the string without drawing it.

An empty or unresolved source produces a rectangle with two diagonals. A regular label skips the image entirely when `src` is empty.

**Returns**

`createImage()` returns an `ExLabel*` with the same lifetime rules as [create()](#create). Its `uiClass()` returns `&ExLabel::imageClass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`create`](#create) · [`ExRegistry`](ExRegistry.md) · [`ExCodegen`](ExCodegen.md) · [Examples](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(std::string_view v);
void setText(const char* text);
const std::string& getText() const noexcept;
```

**Arguments**

- `v` is a range of UTF-8 bytes to display. It needs no null terminator.
- `text` is a null-terminated UTF-8 string. Pass `nullptr` or an empty string to clear the caption.

**Library**

`libexux` → `libex2`

**Description**

Both overloads copy the text into the label and request a redraw only when the caption changes. The caller can reuse the original buffer after the call. The label looks up a font with [ExRes::font()](ExRes.md#font) and shapes the text with [ExTextLayout](ExTextLayout.md#shape). A missing font or failed layout skips only the text. Use [ExBasic::setFont()](ExBasic.md#setfont) and `setFontSize()` to select a font and size.

For nonempty single-line labels, the widget reuses the glyph layout while the text, font, size, and font resources stay the same. Moving the label or changing its color only updates the drawing position or color.

**Returns**

`setText()` returns no value. `getText()` returns a const reference to the label’s string. [ExButton](ExButton.md#gettext) inherits both functions.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setAlign`](#setalign) · [`ExRes::ensureDefaultFont`](ExRes.md#ensuredefaultfont) · [Examples](#examples)

## setSrc

**Synopsis**

```cpp
#include <exux2.h>

void setSrc(const std::string& v);
const std::string& getSrc() const noexcept;
```

**Arguments**

`v` is an image ID registered with [ExRes::loadImage()](ExRes.md#loadimage).

**Library**

`libexux` → `libex2`

**Description**

`setSrc()` copies the ID and requests a redraw. Drawing looks up the image in the current resource scope. Passing a path does not load the file. On a regular label, a nonempty unresolved ID displays text over the placeholder. An empty ID leaves only the text.

**Returns**

`setSrc()` returns no value. `getSrc()` returns a const reference to the stored ID.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setFit`](#setfit) · [`ExRes::image`](ExRes.md#image) · [Examples](#examples)

## setFit

**Synopsis**

```cpp
#include <exux2.h>

enum ExFit : int32 { ExFitNone = 0, ExFitStretch, ExFitContain, ExFitCenter };
void setFit(int32 v);
int32 getFit() const noexcept;
```

**Arguments**

`v` is the `ExFit` value that determines the image size and position.

**Library**

`libexux` → `libex2`

**Description**

The rectangular widget bounds clip the image. The `radius` setting leaves the image corners square.

| C++ | XML `fit` | Effect |
| --- | --- | --- |
| `ExFitNone` | `none` | Place the original image at the top left. |
| `ExFitStretch` | `stretch` | Scale width and height independently to fill the widget. |
| `ExFitContain` | `contain` | Fit the whole image inside the widget, preserve its aspect ratio, and center it. This is the default. |
| `ExFitCenter` | `center` | Center the image at its original size. |

**Returns**

`getFit()` returns the current fit mode. `setFit()` returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setSrc`](#setsrc) · [`setAlign`](#setalign) · [Examples](#examples)

## setAlign

**Synopsis**

```cpp
#include <exux2.h>

enum ExHAlign : int32 { ExAlignLeft = 0, ExAlignCenter, ExAlignRight };
enum ExVAlign : int32 { ExAlignTop = 0, ExAlignMiddle, ExAlignBottom };
void setAlign(int32 v);
int32 getAlign() const noexcept;
void setVAlign(int32 v);
int32 getVAlign() const noexcept;
```

**Arguments**

Pass a horizontal value to `setAlign()` and a vertical value to `setVAlign()`.

**Library**

`libexux` → `libex2`

**Description**

The defaults are `ExAlignLeft` horizontally and `ExAlignMiddle` vertically. Each horizontal text inset equals the border width plus four pixels, or just the border width for centered text. Changing text alignment leaves the image in place.

**Returns**

Getters return the current alignment values. Setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setText`](#settext) · [`setFit`](#setfit) · [Examples](#examples)

## setWrap

**Synopsis**

```cpp
#include <exux2.h>

void setWrap(bool v);
bool getWrap() const noexcept;
```

**Arguments**

Pass `true` for multiline text. The default is `false`.

**Library**

`libexux` → `libex2`

**Description**

Call `setWrap(true)` or use `<Label wrap="true">` in XML to lay out text within the label’s inner width with [ExTextLayout::Block](ExTextLayout.md). The label preserves explicit line breaks, prefers breaks after spaces, and splits long words at grapheme boundaries.

`setAlign()` positions each line horizontally. `setVAlign()` positions the entire block vertically. The label keeps its size and clips overflowing text. A change in color or position alone reuses the layout. Call `setWrap(false)` to return to a single line.

**Returns**

`setWrap()` returns no value. `getWrap()` returns `true` when multiline display is enabled.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setText`](#settext) · [`setAlign`](#setalign) · [Examples](#examples)

## Examples

Register a `"camera"` image and a default font in the parent’s resource scope, then call this function on the GUI thread.

```cpp
#include <exux2.h>

ExLabel* addCaption(ExWidget& parent) {
    auto* label = ExLabel::create(&parent);
    label->setGeometry(10, 10, 160, 80);
    label->setSrc("camera");
    label->setFit(ExFitContain);
    label->setWrap(true);
    label->setText("Camera 03\nOnline");
    label->setAlign(ExAlignCenter);
    label->setVAlign(ExAlignBottom);
    return label;
}
```

A square image occupies the center 80 × 80 pixels. The caption shows `Camera 03` above `Online` at the bottom center of the image. Calling `label->setSrc("")` removes only the image.
