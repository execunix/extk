# ExImage class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExImage.md)

Load an image and fill or copy its pixels. `crs` is an EXGL surface. After modifying pixels directly, call `exgl_surface_mark_dirty()` to notify EXGL of the change.

The default build reads BMP, PNG, and JPEG and writes PNG. Set `CONF_IMAGE_BMP`, `CONF_IMAGE_PNG`, or `CONF_IMAGE_JPEG` to `n` to disable a codec.

[libex2/extk/eximage.h](../../../../libex2/extk/eximage.h) · [libex2/extk/eximage.cpp](../../../../libex2/extk/eximage.cpp) · [libex2/exgl/exglbitmap.cpp](../../../../libex2/exgl/exglbitmap.cpp) · [libex2/extk/exim-io-jpg.cpp](../../../../libex2/extk/exim-io-jpg.cpp)

[`create`](#create) · [`init`](#init) · [`getBitsSize`](#getbitssize) · [`flushSurface`](#flushsurface) · [`clear`](#clear) · [`load`](#load) · [`loadFd`](#loadfd) · [`savePng`](#savepng) · [`savePngFd`](#savepngfd) · [`getPixel`](#getpixel) · [`setPixel`](#setpixel) · [`fill`](#fill) · [`makeTrans`](#maketrans) · [`makeGhost`](#makeghost) · [`applyOpacity`](#applyopacity) · [`grayscale`](#grayscale) · [`invert`](#invert) · [`flip`](#flip) · [`scaleFrom`](#scalefrom) · [`rotateFrom`](#rotatefrom) · [`exglMarkReadOnly`](#exglmarkreadonly) · [`fillBox`](#fillbox) · [`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [`blit`](#blit) · [`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover)

## create

**Synopsis**

```cpp
#include <extk2.h>

static ExImage* create(int32 width, int32 height, uint32 type);
```

**Arguments**

- `width`, `height` — Positive width and height in pixels.
- `type` — Pixel format. Use 32-bit ARGB, `Ex_IMAGE_DIRECT_8888`, for the drawing and copy operations below.

**Library**

`libex2` · EXGL

**Description**

Allocates an object and calls `init()`. Initial pixel values are unspecified. Release the object with `delete` or own it with `std::unique_ptr<ExImage>`.

**Returns**

Returns a new object, or `nullptr` if object allocation or `init()` fails.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`init`](#init) · [`clear`](#clear) · [Examples](#examples)

## init

**Synopsis**

```cpp
#include <extk2.h>

struct Buffer {
    void* data;
    size_t bytes;
    int32 stride = 0;
};
bool init(int32 width, int32 height, uint32 type);
bool init(int32 width, int32 height, uint32 type, Buffer buffer);
```

**Arguments**

- `width`, `height` — Positive width and height in pixels.
- `type` — Pixel format. Use 32-bit ARGB, `Ex_IMAGE_DIRECT_8888`, for the drawing and copy operations below.
- `buffer` — Optional writable pixel storage. `bytes` is the available size in bytes.
  A zero `stride` selects the minimum row size. A positive stride includes row padding.

**Library**

`libex2` · EXGL

**Description**

The three-argument overload allocates pixels.
The `Buffer` overload borrows the array without allocating or changing its contents.
Align the starting address and stride to four bytes. The stride must be at least
`getBytesPerLine(width, getBitsPerPixel(type))`.
Provide at least `stride × height` bytes including padding in the last row.
The total must fit in `INT32_MAX` bytes.

`bits + y * bpl` points to row y. `bpp` gives bits per pixel and `bpl` gives bytes per row.
Neither overload creates a `crs` surface.
Keep borrowed storage alive and stable until `clear()` or destruction.
Do not change the read-only `Ex_ShmemBits` flag.
Blits skip overlapping buffers and `scaleFrom()` and `rotateFrom()` reject them.
The overlap check includes row padding.
The object cannot be copied or moved. Call `clear()` before reuse.

**Returns**

Returns `true` on success. Returns `false` and preserves the object if it already holds a
buffer or surface, or if the dimensions, format, pointer, stride, or capacity are invalid.
If allocation fails, the three-argument overload clears the object and returns `false`.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`create`](#create) · [`clear`](#clear) · [`fillBox`](#fillbox) · [`ExCanvas::init`](ExCanvas.md#init) · [Examples](#examples)

## getBitsSize

**Synopsis**

```cpp
#include <extk2.h>

size_t getBitsSize() const noexcept;
```

**Library**

`libex2`

**Description**

The row stride `bpl` includes padding. For example, a 3 × 2 ARGB32 image with a 16-byte stride spans 32 bytes. Reducing the width with [`ExCanvas::resize()`](ExCanvas.md#resize) preserves the stride.

**Returns**

Returns `size_t(bpl) * height` for the current image. A metadata-only [`load()`](#load) can supply dimensions without allocating pixels. Check `bits` before accessing the data.

**Classification**

Serialize access to the same image across threads.

**See also**

[`init`](#init) · [`loadFd`](#loadfd) · [`ExCanvas::resize`](ExCanvas.md#resize) · [Examples](#examples)

## flushSurface

**Synopsis**

```cpp
#include <extk2.h>

void flushSurface() const;
void dirtySurface() const;
```

**Library**

`libex2`

**Description**

Both members pass `crs` to the [EXGL surface functions](../../../../libex2/exgl/exglctx.cpp). EXGL draws synchronously, so `flushSurface()` neither waits nor transfers pixels. `dirtySurface()` clears the cached alpha classification of the attached surface. Request a redraw separately with [`damage()`](ExWidget.md#damage).

A canvas’s `gc` and an image loaded with pixel data each point `crs` at themselves. After `init()` alone, `crs` is `nullptr` and both functions do nothing. In that case, if you directly modify pixels that [`exglMarkReadOnly()`](#exglmarkreadonly) classified, call `exgl_surface_mark_dirty(&image)` to invalidate the classification.

**Returns**

These functions return no value.

**Classification**

Serialize access to the same image across threads.

**See also**

[`exglMarkReadOnly`](#exglmarkreadonly) · [`ExCanvas::init`](ExCanvas.md#init) · [Examples](#examples)

## clear

**Synopsis**

```cpp
#include <extk2.h>

void clear();
```

**Library**

`libex2` · EXGL

**Description**

Releases the surface and frees only pixels allocated by the image.
The caller retains any borrowed storage.
Resets `crs` and `bits` to `nullptr` and dimensions and format to zero.
Finish using all addresses and contexts referencing the old surface first.
Loading a file also detaches borrowed storage before reading the new image.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`init`](#init) · [`load`](#load) · [Examples](#examples)

## load

**Synopsis**

```cpp
#include <extk2.h>

bool load(const char* fname, bool query = false);
```

**Arguments**

- `fname` — File path. Windows converts the UTF-8 path to a wide string.
- `query` — Use `true` for dimensions and format only. The default `false` also reads pixels.

**Library**

`libex2` · EXGL

**Description**

Releases existing pixels and the surface first. The extension selects the decoder, so match it to the file contents. Enabled decoders recognize `.png`, `.bmp`, `.jpg`, `.jpeg`, and `.jpe` regardless of case. GIF is unsupported. For sequential JPEG, the decoder requests half scale on each axis, including queries. Progressive JPEG is rejected. Use PNG to retain original dimensions. Uncompressed BMP supports 8, 16, 24, and 32 bits per pixel and either row order.

After a query, `width` and `height` are available while `bits` and `crs` are `nullptr`. Call `load(fname)` on the same object to prepare 32-bit ARGB pixels and the renderer surface. PNG decoding preserves transparency, skips gamma correction and background blending, and premultiplies color components once.

`load(path, true)` returns as soon as the decoder has read the metadata. It skips PNG alpha premultiplication and surface creation. A successful query does not guarantee that all pixels can be decoded. Check the result of `load(path)` before drawing.

**Returns**

Returns `true` for a successful query or load. An empty path, missing extension, file-open failure, unsupported format, decoding failure, or surface creation failure returns `false`.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`clear`](#clear) · [`blitAlphaOver`](#blitalphaover) · [`cairo_surface_flush()`](AppGl.md#cairo_surface_flush) · [Examples](#examples)

## loadFd

**Synopsis**

```cpp
#include <extk2.h>

bool loadFd(ExIoFd file, uint32 imageFormat, bool query = false);
```

**Arguments**

- `file` — File opened by the caller. Pass a file descriptor on Linux or a synchronous `HANDLE` on Windows.
- `imageFormat` — One of `Ex_IMM_BMP`, `Ex_IMM_PNG`, or `Ex_IMM_JPG`.
- `query` — Use `true` to query only the dimensions and format.

**Library**

`libex2` · EXGL

**Description**

The function saves the file position and reads from the beginning without reopening or closing the file. It attempts to restore the position even if a query or decoding fails. The file must be seekable. Pixel formats and JPEG scaling follow [`load()`](#load).

**Returns**

Returns `true` when the read or query and position restoration succeed. Failure clears the image and returns `false`. Check the file position if restoration failed.

**Classification**

Image processing on Linux and Windows. Keep exclusive access to the image and file position during the call. Use during initialization because the decoder and pixel storage can allocate memory.

**See also**

[`load`](#load) · [`clear`](#clear) · [Decoder tests](../../../../appdemo/tests/image_decode.cpp)

## savePng

**Synopsis**

```cpp
#include <extk2.h>

bool savePng(const char* fname) const;
```

**Arguments**

- `fname` — UTF-8 output path.

**Library**

`libex2` · EXGL

**Description**

Creates or truncates the file, writes an RGBA PNG, and closes it. Converts premultiplied colors to straight colors a row at a time. Zero alpha produces black RGB. Metadata and colors lost to rounding cannot be recovered. A failed write can leave a partial file.

**Returns**

Returns `true` on success or `false` for invalid input, allocation failure, or write failure.

**Classification**

File output on Linux and Windows. Run outside the real-time loop because libpng and a conversion row require allocations.

**See also**

[`loadFd`](#loadfd) · [`savePngFd`](#savepngfd) · [Examples](#examples)

## savePngFd

**Synopsis**

```cpp
#include <extk2.h>

bool savePngFd(ExIoFd file) const;
```

**Arguments**

- `file` — Writable Linux file descriptor or synchronous Windows file handle.

**Library**

`libex2` · EXGL

**Description**

Writes the same format as `savePng()` at the current position. Leaves the file open, advances its position, and leaves any trailing data intact. The caller manages positioning and truncation.

**Returns**

Returns `true` on success or `false` for invalid input, allocation failure, or write failure.

**Classification**

File output on Linux and Windows. Run outside the real-time loop because libpng and a conversion row require allocations.

**See also**

[`loadFd`](#loadfd) · [`savePng`](#savepng) · [Examples](#examples)

## getPixel

**Synopsis**

```cpp
#include <extk2.h>

bool getPixel(int32 x, int32 y, uint32& argb) const noexcept;
```

**Arguments**

- `x`, `y` — Pixel coordinates with (0, 0) at the top left.
- `argb` — Receives the stored pixel.

**Library**

`libex2` · EXGL

**Description**

Reads the stored 32-bit value. An out-of-bounds read leaves the output unchanged.

**Returns**

Returns `true` if the coordinates are in bounds and the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## setPixel

**Synopsis**

```cpp
#include <extk2.h>

bool setPixel(int32 x, int32 y, uint32 argb) noexcept;
```

**Arguments**

- `x`, `y` — Pixel coordinates with (0, 0) at the top left.
- `argb` — Premultiplied 32-bit ARGB value.

**Library**

`libex2` · EXGL

**Description**

Replaces all four channels of one pixel. An out-of-bounds write leaves the buffer unchanged.

**Returns**

Returns `true` if the coordinates are in bounds and the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## fill

**Synopsis**

```cpp
#include <extk2.h>

bool fill(uint32 argb) noexcept;
```

**Arguments**

- `argb` — Premultiplied 32-bit ARGB value.

**Library**

`libex2` · EXGL

**Description**

Replaces alpha and RGB in every visible pixel. `fill(0)` makes the image transparent while retaining storage. `fillBox()` combines alpha with a bitwise OR.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## makeTrans

**Synopsis**

```cpp
#include <extk2.h>

bool makeTrans(uint32 transColor) noexcept;
```

**Arguments**

- `transColor` — Straight RGB key. The high byte is ignored.

**Library**

`libex2` · EXGL

**Description**

Clears a pixel to zero if the key premultiplied by that pixel’s alpha matches its stored color. Low alpha can quantize distinct colors to the same value.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## makeGhost

**Synopsis**

```cpp
#include <extk2.h>

bool makeGhost() noexcept;
```

**Arguments**

None.

**Library**

`libex2` · EXGL

**Description**

Equivalent to `applyOpacity(128)`. Repeated calls progressively reduce opacity.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## applyOpacity

**Synopsis**

```cpp
#include <extk2.h>

bool applyOpacity(uint8 opacity) noexcept;
```

**Arguments**

- `opacity` — Overall opacity. Zero clears pixels and 255 preserves them.

**Library**

`libex2` · EXGL

**Description**

Scales alpha and premultiplied RGB by `opacity / 255`, rounding to the nearest integer. For non-destructive compositing use `exgl_paint_with_alpha()` when drawing.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## grayscale

**Synopsis**

```cpp
#include <extk2.h>

bool grayscale() noexcept;
```

**Arguments**

None.

**Library**

`libex2` · EXGL

**Description**

Preserves alpha and sets RGB to `ExGrayValue()`, computed as `(77R + 151G + 28B) >> 8`.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## invert

**Synopsis**

```cpp
#include <extk2.h>

bool invert() noexcept;
```

**Arguments**

None.

**Library**

`libex2` · EXGL

**Description**

Retains alpha A and replaces each premultiplied color component C with `max(A - C, 0)`.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## flip

**Synopsis**

```cpp
#include <extk2.h>

bool flip(bool horizontal, bool vertical) noexcept;
```

**Arguments**

- `horizontal` — Mirror left to right.
- `vertical` — Mirror top to bottom.

**Library**

`libex2` · EXGL

**Description**

Swaps pixels in place. If both arguments are `true`, the image rotates 180 degrees. If both are `false`, the pixels stay in place.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## scaleFrom

**Synopsis**

```cpp
#include <extk2.h>

bool scaleFrom(const ExImage& src, const ExBox* area = nullptr) noexcept;
```

**Arguments**

- `src` — 32-bit source with storage disjoint from the destination.
- `area` — Nonempty box inside the source with exclusive right and bottom edges. Pass `nullptr` to select the entire source.

**Library**

`libex2` · EXGL

**Description**

Scales the selected area to fill the preallocated destination. Each destination pixel takes the value of the source pixel nearest its center. If the selected area and destination have the same dimensions, the function copies the selected pixels without scaling.

**Returns**

Returns `true` on success or `false` if either ARGB32 buffer is invalid, the buffers start at the same address, or the source area is empty or out of bounds.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## rotateFrom

**Synopsis**

```cpp
#include <extk2.h>

bool rotateFrom(const ExImage& src, int32 degrees) noexcept;
```

**Arguments**

- `src` — 32-bit source with storage disjoint from the destination.
- `degrees` — Clockwise rotation in degrees, a multiple of 90.

**Library**

`libex2` · EXGL

**Description**

Rotates the source and copies it into the preallocated destination. For 90 or 270 degrees, swap the source width and height when sizing the destination. Negative angles rotate counterclockwise.

**Returns**

Returns `true` on success or `false` if either ARGB32 buffer is invalid, the buffers start at the same address, the angle is not a multiple of 90 degrees, or the destination dimensions do not match the rotated image.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`blit`](#blit) · [Examples](#examples)

## exglMarkReadOnly

**Synopsis**

```cpp
#include <extk2.h>

void exglMarkReadOnly(ExImage& src) noexcept;
```

**Arguments**

- `src` — A fully initialized 32-bit source image.

**Library**

`libex2` · EXGL

**Description**

Call once during initialization. The function checks for transparent, opaque, or binary alpha to skip unnecessary blending work. It neither copies pixels nor allocates memory. Keep the pixels unchanged until `clear()` or the next `load()`. Skip this call if you modify pixels using `bits` or an external surface.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`load`](#load) · [`blitAlphaOver`](#blitalphaover) · [Examples](#examples)

## fillBox

**Synopsis**

```cpp
#include <extk2.h>

void fillBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — Destination box. Pass `nullptr` or an empty box to select the whole image.
- `color` — Color in `0xAARRGGBB` format.

**Library**

`libex2` · EXGL

**Description**

Clips a valid box to the image and replaces RGB. The current implementation stores `(old & 0xFF000000U) | color`. Bitwise OR combines the old and new alpha, so `color = 0` cannot clear existing alpha. Zero the buffer for a transparent background or assign alpha separately with `fillBoxAlpha()`.

This function and the next three require a 32-bit pixel buffer. Skip the call if a computed box is empty.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [Examples](#examples)

## fillBoxRgb

**Synopsis**

```cpp
#include <extk2.h>

void fillBoxRgb(const ExBox* box, uint32 rgb);
```

**Arguments**

- `box` — Destination box. Pass `nullptr` or an empty box to select the whole image.
- `rgb` — A `0xRRGGBB` value with the high byte clear.

**Library**

`libex2` · EXGL

**Description**

Replaces RGB while preserving alpha. Ignores the high byte of the input. Supply premultiplied colors for translucent surfaces.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`fillBox`](#fillbox) · [`fillBoxAlpha`](#fillboxalpha) · [Examples](#examples)

## fillBoxAlpha

**Synopsis**

```cpp
#include <extk2.h>

void fillBoxAlpha(const ExBox* box, uint8 alpha);
```

**Arguments**

- `box` — Destination box. Pass `nullptr` or an empty box to select the whole image.
- `alpha` — Zero is transparent and 255 is opaque.

**Library**

`libex2` · EXGL

**Description**

Replaces only alpha and leaves RGB unchanged. For Cairo, ensure the RGB values remain premultiplied for the new alpha.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`blitAlpha`](#blitalpha) · [Examples](#examples)

## drawBox

**Synopsis**

```cpp
#include <extk2.h>

void drawBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — Destination box. Pass `nullptr` or an empty box to select the whole image.
- `color` — Color in `0xAARRGGBB` format.

**Library**

`libex2` · EXGL

**Description**

Writes a one-pixel border inside the clipped box without blending. A valid box entirely outside the image draws nothing.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`fillBox`](#fillbox) · [`ExBox::intersect`](ExBox.md#intersect) · [Examples](#examples)

## blit

**Synopsis**

```cpp
#include <extk2.h>

void blit(int32 dx, int32 dy, int32 w, int32 h,
          const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · EXGL

**Description**

Copies all ARGB channels to this image. All four copy routines clip to both buffers without scaling. Both images must have pixels and must be distinct. Do not rely on an assertion to stop processing invalid inputs.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover) · [Examples](#examples)

## blitRgb

**Synopsis**

```cpp
#include <extk2.h>

void blitRgb(int32 dx, int32 dy, int32 w, int32 h,
             const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · EXGL

**Description**

The implementation copies source alpha as well as RGB, like `blit()`. Save the destination alpha first if you need it.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`blit`](#blit) · [`fillBoxRgb`](#fillboxrgb) · [Examples](#examples)

## blitAlpha

**Synopsis**

```cpp
#include <extk2.h>

void blitAlpha(int32 dx, int32 dy, int32 w, int32 h,
               const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · EXGL

**Description**

Copies source alpha only, retaining destination RGB. Adjust RGB for the new alpha before compositing translucent images.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`blit`](#blit) · [`fillBoxAlpha`](#fillboxalpha) · [Examples](#examples)

## blitAlphaOver

**Synopsis**

```cpp
#include <extk2.h>

void blitAlphaOver(int32 dx, int32 dy, int32 w, int32 h,
                   const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — Destination origin.
- `w`, `h` — Width and height to copy.
- `srcimg` — A separate 32-bit source image.
- `sx`, `sy` — Source origin.

**Library**

`libex2` · EXGL

**Description**

Composites a premultiplied source over the destination. An opaque source pixel replaces the destination pixel. A transparent source pixel with a value of zero leaves the destination unchanged. For a translucent pixel, the result is the source color plus the destination color scaled by the source transparency.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`load`](#load) · [`blit`](#blit) · [Examples](#examples)

## Examples

Create a transparent 32 × 32 icon with an orange square and composite it over a checkerboard. Check the upper-left background pixel and the center.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    uint32 iconPixels[32 * 32], background[32 * 36];
    ExImage icon, dst;
    if (!icon.init(32, 32, Ex_IMAGE_DIRECT_8888, {iconPixels, sizeof(iconPixels)}) ||
        !dst.init(32, 32, Ex_IMAGE_DIRECT_8888, {background, sizeof(background), 36 * 4}))
        return 1;
    if (!icon.fill(0) || !dst.fill(0)) return 1;
    const ExBox dot(8, 8, 24, 24);
    icon.fillBox(&dot, 0xFFE08020U);
    exglMarkReadOnly(icon);
    for (int32 y = 0; y < 32; y += 8) {
        for (int32 x = 0; x < 32; x += 8) {
            const ExBox cell(x, y, x + 8, y + 8);
            dst.fillBox(&cell, ((x + y) / 8) % 2 ? 0xFFCCCCCCU : 0xFFFFFFFFU);
        }
    }
    dst.blitAlphaOver(0, 0, 32, 32, &icon, 0, 0);
    uint32 corner, center;
    if (!dst.getPixel(0, 0, corner) || !dst.getPixel(16, 16, center)) return 1;
    std::printf("%08X %08X\n", corner, center);
    return corner == 0xFFFFFFFFU && center == 0xFFE08020U ? 0 : 2;
}
```

The output `FFFFFFFF FFE08020` confirms that white shows through the transparent corner and orange covers the center.

Set `example=ExImage` in [Run standalone examples](README.md#run-standalone-examples).

Create a disabled icon from the top-left 32×32 pixels. Prepare a separate destination at the desired size before calling this function.

```cpp
#include <extk2.h>

bool prepareIcon(ExImage& dst, const ExImage& src) {
    const ExBox crop(0, 0, 32, 32);
    if (src.crs)
        exgl_surface_flush(src.crs);
    if (dst.crs)
        exgl_surface_flush(dst.crs);
    if (!dst.scaleFrom(src, &crop))
        return false;
    const bool ok = dst.grayscale() && dst.makeGhost();
    if (dst.crs)
        exgl_surface_mark_dirty(dst.crs);
    return ok;
}
```

Draw a single square icon from a horizontal strip at the widget position. Create `Icon icon;` and select the second icon with `icon.load("strip.png", 1)`. On success, use `widget.drawFunc = icon.callback();` and `widget.setSize(ExSize(icon.image.height));` to set the callback and size. Keep the registered `Icon` and its image alive while the callback is in use.

```cpp
#include <extk2.h>

struct Icon {
    ExImage image;
    int32 index = 0;

    static void draw(Icon* icon, ExCanvas* canvas, const ExWgtRes* widget,
                     const ExRegion* damage) {
        if (!icon->image.crs || damage->empty()) return;
        const ExRect rect(widget->calcRect());
        const int32 size = icon->image.height;
        ExRegion clip(ExBox(rect.x, rect.y, rect.x + size, rect.y + size));
        clip.intersect(*damage);
        if (clip.empty()) return;
        Exgl cr(canvas, &clip);
        exgl_set_source_surface(cr, icon->image.crs, rect.x - icon->index * size, rect.y);
        exgl_paint(cr);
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

[Back to top](#eximage-class) · [API index](README.md)
