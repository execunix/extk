# ExImage API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExImage.md)

Load images or fill and copy pixels directly. If `crs` exists, call [`cr_surface_flush()`](ExCairo.md#cr_surface_flush) before direct reads or writes and `cr_surface_mark_dirty()` after writes.

[libex2/eximage.h](../../../../libex2/eximage.h) · [libex2/eximage.cpp](../../../../libex2/eximage.cpp) · [libex2/exim-draw.cpp](../../../../libex2/exim-draw.cpp) · [libex2/exim-io-jpg.cpp](../../../../libex2/exim-io-jpg.cpp)

[`create`](#create) · [`init`](#init) · [`clear`](#clear) · [`load`](#load) · [`fillBox`](#fillbox) · [`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [`blit`](#blit) · [`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover)

## create

**Synopsis**

```cpp
#include <ex.h>

static ExImage* create(int32 width, int32 height, uint32 type);
```

**Arguments**

- `width`, `height` — Positive width and height in pixels.
- `type` — Pixel format. Use 32-bit ARGB, `Ex_IMAGE_DIRECT_8888`, for the drawing and copy operations below.

**Library**

`libex2` · Cairo

**Description**

Allocates an object and calls `init()`. Initial pixel values are unspecified. Release the object with `delete` or own it with `std::unique_ptr<ExImage>`.

**Returns**

Returns a new object or `nullptr` if `init()` fails. The initial `new` can throw on allocation failure.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`init`](#init) · [`clear`](#clear) · [Examples](#examples)

## init

**Synopsis**

```cpp
#include <ex.h>

bool init(int32 width, int32 height, uint32 type);
```

**Arguments**

- `width`, `height` — Positive width and height in pixels.
- `type` — Pixel format. Use 32-bit ARGB, `Ex_IMAGE_DIRECT_8888`, for the drawing and copy operations below.

**Library**

`libex2` · Cairo

**Description**

Allocates pixel storage on an empty object. Row y starts at `bits + y * bpl`. The fields `bpp` and `bpl` give bits per pixel and bytes per row. No `crs` surface is created. Call `clear()` before reuse to avoid leaking the previous buffer.

**Returns**

Returns `true` on allocation success and `false` after clearing on failure. Validate inputs first. This function ignores the result of the size and format check, and a zero-byte allocation can succeed.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`create`](#create) · [`clear`](#clear) · [`fillBox`](#fillbox) · [`ExCanvas::init`](ExCanvas.md#init) · [Examples](#examples)

## clear

**Synopsis**

```cpp
#include <ex.h>

void clear();
```

**Library**

`libex2` · Cairo

**Description**

Releases the surface and then the pixels, nulls `crs` and `bits`, and resets dimensions and format to zero. The object remains. Finish using borrowed addresses and contexts that reference the old surface first.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`init`](#init) · [`load`](#load) · [Examples](#examples)

## load

**Synopsis**

```cpp
#include <ex.h>

bool load(const char* fname, bool query = false);
```

**Arguments**

- `fname` — File path. Windows converts the UTF-8 path to a wide string.
- `query` — Use `true` for dimensions and format only. The default `false` also reads pixels.

**Library**

`libex2` · Cairo

**Description**

Releases existing pixels and the surface first. The extension selects the decoder, so match it to the file contents. PNG, BMP, JPG, and JPEG are supported. GIF is unsupported. For sequential JPEG, the decoder requests half scale on each axis, including queries. Progressive JPEG is rejected. Use PNG to retain original dimensions.

After a query, `width` and `height` are available while `bits` and `crs` are null. Call `load(fname)` on the same object to obtain 32-bit ARGB pixels and a Cairo surface. PNG color components are premultiplied by alpha.

`load(path, true)` returns as soon as the decoder has read the metadata. It skips PNG alpha premultiplication and Cairo surface creation. A successful query does not guarantee that all pixels can be decoded. Check the result of `load(path)` before drawing.

**Returns**

Returns `true` for a successful query or load. An empty path, missing extension, file-open failure, unsupported format, decoding failure, or surface creation failure returns `false`.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`clear`](#clear) · [`blitAlphaOver`](#blitalphaover) · [`ExCairo::cr_surface_flush`](ExCairo.md#cr_surface_flush) · [Examples](#examples)

## fillBox

**Synopsis**

```cpp
#include <ex.h>

void fillBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — Destination box. A null pointer or empty box selects the whole image.
- `color` — Color in `0xAARRGGBB` format.

**Library**

`libex2` · Cairo

**Description**

Clips a valid box to the image and replaces RGB. The current implementation stores `(old & 0xFF000000U) | color`. Bitwise OR combines the old and new alpha, so `color = 0` cannot clear existing alpha. Zero the buffer for a transparent background or assign alpha separately with `fillBoxAlpha()`.

This function and the next three require a 32-bit pixel buffer. Skip the call if a computed box is empty.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [Examples](#examples)

## fillBoxRgb

**Synopsis**

```cpp
#include <ex.h>

void fillBoxRgb(const ExBox* box, uint32 rgb);
```

**Arguments**

- `box` — Destination box. A null pointer or empty box selects the whole image.
- `rgb` — A `0xRRGGBB` value with the high byte clear.

**Library**

`libex2` · Cairo

**Description**

Replaces RGB while preserving alpha. Clear the high byte because any bits there are ORed into alpha. Supply premultiplied colors for translucent surfaces.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`fillBox`](#fillbox) · [`fillBoxAlpha`](#fillboxalpha) · [Examples](#examples)

## fillBoxAlpha

**Synopsis**

```cpp
#include <ex.h>

void fillBoxAlpha(const ExBox* box, uint8 alpha);
```

**Arguments**

- `box` — Destination box. A null pointer or empty box selects the whole image.
- `alpha` — Zero is transparent and 255 is opaque.

**Library**

`libex2` · Cairo

**Description**

Replaces only alpha and leaves RGB unchanged. For Cairo, ensure the RGB values remain premultiplied for the new alpha.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`blitAlpha`](#blitalpha) · [Examples](#examples)

## drawBox

**Synopsis**

```cpp
#include <ex.h>

void drawBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — Destination box. A null pointer or empty box selects the whole image.
- `color` — Color in `0xAARRGGBB` format.

**Library**

`libex2` · Cairo

**Description**

Writes a one-pixel border inside the clipped box without blending. Preclip first to reject boxes entirely outside the image, as in `if (box.intersect(bounds)) image.drawBox(&box, color);`. Skip the call on an empty intersection.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`fillBox`](#fillbox) · [`ExBox::intersect`](ExBox.md#intersect) · [Examples](#examples)

## blit

**Synopsis**

```cpp
#include <ex.h>

void blit(int32 dx, int32 dy, int32 w, int32 h,
          const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · Cairo

**Description**

Copies all ARGB channels to this image. All four copy routines clip to both buffers without scaling. Both images must have pixels and must be distinct. Do not rely on an assertion to stop processing invalid inputs.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover) · [Examples](#examples)

## blitRgb

**Synopsis**

```cpp
#include <ex.h>

void blitRgb(int32 dx, int32 dy, int32 w, int32 h,
             const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · Cairo

**Description**

The implementation copies source alpha as well as RGB, just like `blit()`. Save the destination alpha first if you need it.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`blit`](#blit) · [`fillBoxRgb`](#fillboxrgb) · [Examples](#examples)

## blitAlpha

**Synopsis**

```cpp
#include <ex.h>

void blitAlpha(int32 dx, int32 dy, int32 w, int32 h,
               const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · Cairo

**Description**

Copies source alpha only, retaining destination RGB. Adjust RGB for the new alpha before compositing translucent images.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`blit`](#blit) · [`fillBoxAlpha`](#fillboxalpha) · [Examples](#examples)

## blitAlphaOver

**Synopsis**

```cpp
#include <ex.h>

void blitAlphaOver(int32 dx, int32 dy, int32 w, int32 h,
                   const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · Cairo

**Description**

Composites a premultiplied source over the destination. Opaque pixels replace their targets. Zero-valued transparent pixels leave the target intact. Translucent pixels add the source to the remaining fraction of the destination.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Access a given image from one thread at a time.

**See also**

[`load`](#load) · [`blit`](#blit) · [Examples](#examples)

## Examples

Create a transparent 32 × 32 icon with an orange square and composite it over a checkerboard. Check the upper-left background pixel and the center.

```cpp
#include <ex.h>
#include <cstdio>
#include <cstring>

uint32 pixel(const ExImage& image, int32 x, int32 y) {
    uint32 result;
    std::memcpy(&result, image.bits + y * image.bpl + x * 4, sizeof(result));
    return result;
}

int main() {
    ExImage icon, dst;
    if (!icon.init(32, 32, Ex_IMAGE_DIRECT_8888) ||
        !dst.init(32, 32, Ex_IMAGE_DIRECT_8888)) return 1;
    std::memset(icon.bits, 0, icon.getBitsSize());
    std::memset(dst.bits, 0, dst.getBitsSize());
    const ExBox dot(8, 8, 24, 24);
    icon.fillBox(&dot, 0xFFE08020U);
    for (int32 y = 0; y < 32; y += 8) {
        for (int32 x = 0; x < 32; x += 8) {
            const ExBox cell(x, y, x + 8, y + 8);
            dst.fillBox(&cell, ((x + y) / 8) % 2 ? 0xFFCCCCCCU : 0xFFFFFFFFU);
        }
    }
    dst.blitAlphaOver(0, 0, 32, 32, &icon, 0, 0);
    const uint32 corner = pixel(dst, 0, 0);
    const uint32 center = pixel(dst, 16, 16);
    std::printf("%08X %08X\n", corner, center);
    return corner == 0xFFFFFFFFU && center == 0xFFE08020U ? 0 : 2;
}
```

The output `FFFFFFFF FFE08020` confirms that white shows through the transparent corner and orange covers the center.

Set `example=ExImage` in [Run standalone examples](README.md#run-standalone-examples).

Draw a single square icon from a horizontal strip at the widget position. Create `Icon icon;` and select the second icon with `icon.load("strip.png", 1)`. On success, use `widget.drawFunc = icon.callback();` and `widget.setSize(ExSize(icon.image.height));` to set the callback and size. Keep the registered `Icon` and its image alive while the callback is in use.

```cpp
#include <ex.h>

struct Icon {
    ExImage image;
    int32 index = 0;

    static void draw(Icon* icon, ExCanvas* canvas, const ExWgtRes* widget,
                     const ExRegion* damage) {
        if (!icon->image.crs || damage->empty()) return;
        ExCairo cr(canvas, damage);
        const ExRect rect(widget->calcRect());
        const int32 size = icon->image.height;
        cr_rectangle(cr, rect.x, rect.y, size, size);
        cr_clip(cr);
        cr_set_source_surface(cr, icon->image.crs, rect.x - icon->index * size, rect.y);
        cr_paint(cr);
    }

    ExDrawFunc callback() { return ExDrawFunc(draw, this); }

    bool load(const char* path, int32 i) {
        if (!image.load(path, true) || image.height <= 0 ||
            i < 0 || i >= image.width / image.height) return false;
        if (!image.load(path) || image.height <= 0 ||
            i >= image.width / image.height) return false;
        index = i;
        return true;
    }
};
```

[Back to top](#eximage-api) · [API index](README.md)
