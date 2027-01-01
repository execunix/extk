# ExRes class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExRes.md)

Give each screen its own resource scope to display different images under the same `logo` ID. `ExRes` registers fonts and images by ID and looks them up when widgets draw.

[libex2/exux/excore.h](../../../../libex2/exux/excore.h) · [libex2/exux/excore.cpp](../../../../libex2/exux/excore.cpp) · [libex2/exux/exdoc.cpp](../../../../libex2/exux/exdoc.cpp)

[`get`](#get) · [`makeIsolated`](#makeisolated) · [`loadFont`](#loadfont) · [`setFallbackFonts`](#setfallbackfonts) · [`ensureDefaultFont`](#ensuredefaultfont) · [`font`](#font) · [`loadImage`](#loadimage) · [`image`](#image) · [`clear`](#clear)

## get

**Synopsis**

```cpp
#include <exux2.h>

static ExRes& get();
```

**Library**

`libexux` → `libex2`

**Description**

Widgets without a separate scope share this registry. [ExDoc](ExDoc.md) prepares resources in a separate registry during `load()` and `build()`. It replaces the shared contents once the widget tree is complete. The registry reference remains valid, but pointers to previous fonts or images may expire.

A resource file error can leave a warning while still allowing the screen to open. If widget creation or ID assignment fails before the new tree is complete, the failed attempt does not publish its resources.

**Returns**

Returns a reference to the process-wide `ExRes` object.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`makeIsolated`](#makeisolated) · [`clear`](#clear) · [Examples](#examples)

## makeIsolated

**Synopsis**

```cpp
#include <exux2.h>

static std::shared_ptr<ExRes> makeIsolated();
```

**Library**

`libexux` → `libex2`

**Description**

For a screen created in C++, pass the result as `scope` to `ExScreen::createIsolated(parent, scope)`. At creation, descendants inherit the resource scope of the nearest [ExBasic](ExBasic.md) ancestor within the same `ExWindow`, even across an intermediate `ExWidget` such as [ExListView](ExListView.md).

For XML screens, call `buildIsolated()` on each [ExDoc](ExDoc.md) with a parent attached to a live window. Replacing one screen preserves the other screens’ independent registries and the shared registry.

**Returns**

Returns a `std::shared_ptr` to a new empty registry. The registry lives until the last owner releases it.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`get`](#get) · [`ExLabel::create`](ExLabel.md#create) · [Examples](#examples)

## loadFont

**Synopsis**

```cpp
#include <exux2.h>

bool loadFont(const std::string& id, const std::string& file, std::string& err);
void setDefaultFont(const std::string& id);
const std::string& getDefaultFont() const noexcept;
bool hasFont(const std::string& id) const;
```

**Arguments**

`id` names the resource. `file` supplies a UTF-8 path without embedded NULs. `err` receives a diagnostic on failure.

**Library**

`libexux` → `libex2`

**Description**

The loader first checks for a matching filename in the loaded EXGL font pack. If none matches, it reads the file and creates a FreeType face. A successful load replaces the previous font under the same ID. If the default ID is empty, the new font becomes the default.

For FreeType faces with a character map, EXGL shares the glyph mask cache between [direct text drawing](AppGl.md#exdrawtext) and [drawing a laid-out line](ExTextLayout.md#draw). A small mask can be reused for the same face, glyph index, and size even if the color changes.

`setDefaultFont()` stores an ID without checking the registry. Use `hasFont()` to test for an exact registration. [ExTextLayout](ExTextLayout.md#shape) can use the default FreeType font in the same registry for a grapheme missing from the selected FreeType font. If the default font also lacks the grapheme, the layout checks the [additional fallback fonts](#setfallbackfonts) in order.

**Returns**

`loadFont()` returns `true` on success. An invalid path or a failed load preserves the previous registration and returns `false`. `hasFont()` reports membership, and `getDefaultFont()` returns a const reference to the default ID. `setDefaultFont()` returns no value.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`font`](#font) · [`ensureDefaultFont`](#ensuredefaultfont) · [Examples](#examples)

## setFallbackFonts

**Synopsis**

```cpp
#include <exux2.h>

void setFallbackFonts(const std::vector<std::string>& ids);
```

**Arguments**

`ids` lists additional font IDs in priority order within this registry. An empty list clears the additional fallbacks.

**Library**

`libexux` → `libex2`

**Description**

[ExTextLayout](ExTextLayout.md#shape) and [ExTextLayout::Block](ExTextLayout.md#block) keep all characters in each grapheme in one face. HanShape checks the selected face, the default face, and the IDs in `ids` in order. It uses the first face that covers the entire grapheme. The additional list also applies when the selected face is the default.

Each call replaces the list. The lookup skips unregistered IDs and fonts that HanShape does not support. [`loadFont()`](#loadfont) rebuilds the lookup order from the saved IDs when registering or replacing a font. Call `shape()` or `layout()` again to use the new faces after changing the list. ID lookup in [`font()`](#font) stays the same.

**Returns**

Returns no value.

**Classification**

Set the list during initialization or on the GUI thread. Keep it stable while drawing.

**See also**

[`loadFont`](#loadfont) · [`ExTextLayout::Block`](ExTextLayout.md#block) · [Examples](#examples)

## ensureDefaultFont

**Synopsis**

```cpp
#include <exux2.h>

bool ensureDefaultFont(const std::string& baseDir, std::string* fallbackFile = nullptr);
```

**Arguments**

`baseDir` is the document directory. Optional `fallbackFile` receives the path of a newly loaded fallback font.

**Library**

`libexux` → `libex2`

**Description**

The function clears `fallbackFile` first. If `font("")` supplies a face, it keeps that face. Otherwise it tries the following candidates in order, registers the first successful one as `__fallback`, and makes it the default.

1. The path in the `EX_FONT` environment variable
2. `font/NanumGothic.ttf` under `baseDir`
3. On Windows, `malgun.ttf`, `segoeui.ttf`, and `arial.ttf` in the system fonts directory
4. NanumGothic, Noto Sans CJK, and DejaVu Sans candidates under `/usr/share/fonts/`

A usable face may lack individual glyphs. See [appdemo](../app/appdemo.md#exgl) for checking glyphs in an EXGL bitmap pack.

**Returns**

Returns `true` for an existing face or a successful fallback load. Only a new load writes a path to `fallbackFile`. Returns `false` when every candidate fails.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`loadFont`](#loadfont) · [`font`](#font) · [Examples](#examples)

## font

**Synopsis**

```cpp
#include <exux2.h>

ExglCtx::FontFace* font(const std::string& id) const;
```

**Arguments**

An empty `id` requests the default font.

**Library**

`libexux` → `libex2`

**Description**

If the requested ID is missing, the lookup tries the default ID and then `exglFontFace()`. This final EXGL fallback also applies to isolated registries.

**Returns**

Returns a borrowed font pointer, or `nullptr` when no face is available. Repeat the lookup after replacing a registration or clearing the registry.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`loadFont`](#loadfont) · [`ExBasic::setFont`](ExBasic.md#setfont) · [Examples](#examples)

## loadImage

**Synopsis**

```cpp
#include <exux2.h>

bool loadImage(const std::string& id, const std::string& file, std::string& err);
```

**Arguments**

`id` names the resource. `file` supplies a UTF-8 path without embedded NULs. `err` receives a diagnostic on failure.

**Library**

`libexux` → `libex2`

**Description**

The registry loads the file into a new [ExImage](ExImage.md) and replaces the previous image under that ID only after the new image is usable. Pass the same ID to [ExLabel::setSrc()](ExLabel.md#setsrc) for lookup at draw time.

The registry accepts the formats supported by [ExImage::load()](ExImage.md#load). By default, it stores the first frame of a `.gif` at the logical screen size and the first page of a Classic TIFF file with a `.tif` or `.tiff` extension. Both `<Image>` entries in XML `<Resources>` and the C++ code generated by the builder use this loader. Loading a GIF fails with `CONF_IMM_GIF=n`, and loading a TIFF fails with `CONF_IMM_TIFF=n`. Either failure leaves any existing image under the same ID intact.

**Returns**

Returns `true` on success. An invalid path or an unusable image leaves the previous registration intact and returns `false`.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`image`](#image) · [`ExLabel::setFit`](ExLabel.md#setfit) · [Examples](#examples)

## image

**Synopsis**

```cpp
#include <exux2.h>

bool hasImage(const std::string& id) const;
ExImage* image(const std::string& id) const;
```

**Arguments**

`id` identifies the image to look up.

**Library**

`libexux` → `libex2`

**Description**

Both functions use exact ID matching. The registry owns the returned image. Stop using the pointer when the registration changes or the registry is cleared or destroyed.

**Returns**

`hasImage()` reports whether the ID exists. `image()` returns the registered image pointer, or `nullptr` if the ID is missing.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`loadImage`](#loadimage) · [`clear`](#clear) · [Examples](#examples)

## clear

**Synopsis**

```cpp
#include <exux2.h>

void clear();
```

**Library**

`libexux` → `libex2`

**Description**

Clears all fonts, images, the default font ID, and the additional fallback list from this registry. Widgets keep their assigned IDs. A separately loaded EXGL font pack may still supply a face to `font("")`.

**Returns**

Returns no value.

**Classification**

Widget resources. Manage them during initialization or on the GUI thread and keep them stable while drawing.

**See also**

[`get`](#get) · [`font`](#font) · [`image`](#image) · [Examples](#examples)

## Examples

Pass a parent widget and an image path on the GUI thread. Preparing the image and font first keeps the new screen detached if either resource is unavailable.

```cpp
#include <exux2.h>

ExScreen* addPreview(ExWidget& parent, const std::string& file) {
    auto scope = ExRes::makeIsolated();
    std::string error;
    if (!scope->loadImage("logo", file, error) || !scope->ensureDefaultFont("."))
        return nullptr;
    auto* screen = ExScreen::createIsolated(&parent, scope);
    screen->setGeometry(0, 0, 320, 160);
    auto* label = ExLabel::create(screen);
    label->setGeometry(0, 0, 320, 160);
    label->setSrc("logo");
    label->setText("Preview");
    return screen;
}
```

The screen and label retain the same registry after the function returns, so the label shows `Preview` over the `logo` image. Registering another image under that ID in `ExRes::get()` leaves this screen unchanged.

Register the body font in the screen’s `scope` first. Pass paths to FreeType fonts with Hebrew and Arabic coverage to supply missing graphemes.

```cpp
#include <exux2.h>

bool addFallbacks(ExRes& scope, const std::string& hebrew,
                  const std::string& arabic, std::string& err) {
    if (!scope.loadFont("he", hebrew, err) || !scope.loadFont("ar", arabic, err))
        return false;
    scope.setFallbackFonts({"he", "ar"});
    return true;
}
```
