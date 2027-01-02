# ExImage class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExImage.md)

`ExImage` loads images and manages pixel buffers. The EXGL functions `exglBitmapFill()`, `exglBitmapDrawBox()`, and `exglBitmapBlit()` modify buffers directly in image coordinates. They do not automatically apply the canvas origin or damage region. They preserve row padding and clear the destination’s cached alpha classification when writing pixels.

Pass `&image` to use an ARGB32 image as an EXGL surface. After modifying pixels directly via `bits`, call `ExglSurface::markDirty(&image)` to notify EXGL of the change.

The default build reads BMP, GIF, PNG, JPEG, and TIFF files and writes PNG files. `CONF_IMM_BMP`, `CONF_IMM_GIF`, `CONF_IMM_PNG`, `CONF_IMM_JPEG`, and `CONF_IMM_TIFF` each default to `y`. Set an option to `n` to disable queries and decoding for that format. EXGL and Cairo builds share the built-in GIF and TIFF decoders.

[libex2/extk/eximage.h](../../../../libex2/extk/eximage.h) · [libex2/extk/eximage.cpp](../../../../libex2/extk/eximage.cpp) · [libex2/exgl/exgl.h](../../../../libex2/exgl/exgl.h) · [libex2/exgl/exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [libex2/exgl/exglbitmap.cpp](../../../../libex2/exgl/exglbitmap.cpp) · [libex2/extk/exim-io-jpg.cpp](../../../../libex2/extk/exim-io-jpg.cpp) · [libex2/extk/exim-io-gif.cpp](../../../../libex2/extk/exim-io-gif.cpp) · [libex2/extk/exim-io-tiff.cpp](../../../../libex2/extk/exim-io-tiff.cpp)

[`create`](#create) · [`init`](#init) · [`getBitsSize`](#getbitssize) · [`ExglSurface::markDirty`](ExglSurface.md#markdirty) · [`clear`](#clear) · [`load`](#load) · [`loadFd`](#loadfd) · [`savePng`](#savepng) · [`savePngFd`](#savepngfd) · [`premultiplyArgb`](#premultiplyargb) · [`getPixel`](#getpixel) · [`setPixel`](#setpixel) · [`fill`](#fill) · [`makeTrans`](#maketrans) · [`applyOpacity`](#applyopacity) · [`grayscale`](#grayscale) · [`invert`](#invert) · [`flip`](#flip) · [`scaleFrom`](#scalefrom) · [`rotateFrom`](#rotatefrom) · [`markReadOnly`](#markreadonly) · [`exglBitmapFill`](#exglbitmapfill) · [`exglBitmapDrawBox`](#exglbitmapdrawbox) · [`exglBitmapBlit`](#exglbitmapblit) · [`ExglCtx::drawImage`](#exglctxdrawimage)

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
Both `Ex_IMAGE_DIRECT_555` and `Ex_IMAGE_DIRECT_444` use 16 bits of storage per pixel.
At 17 pixels wide, both formats require a minimum stride of 36 bytes including padding.
After a metadata query, a successful `init()` resets the file format and clears the `Ex_ImageQuery` flag.
Keep borrowed storage alive and stable until `clear()` or destruction.
Do not change the read-only `Ex_ShmemBits` flag.
`exglBitmapBlit()` skips overlapping buffers, and `scaleFrom()` and `rotateFrom()` reject them.
The overlap check includes row padding.
The object cannot be copied or moved. If the image already has pixels, call `clear()` before calling `init()` again.

**Returns**

Returns `true` on success. Returns `false` and preserves the object if it already holds a
buffer, or if the dimensions, format, pointer, stride, or capacity are invalid.
If allocation fails, the three-argument overload clears the object and returns `false`.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`create`](#create) · [`clear`](#clear) · [`exglBitmapFill`](#exglbitmapfill) · [`ExCanvas::init`](ExCanvas.md#init) · [Examples](#examples)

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

## clear

**Synopsis**

```cpp
#include <extk2.h>

void clear();
```

**Library**

`libex2` · EXGL

**Description**

Frees only pixels allocated by the image.
The caller retains any borrowed storage.
Resets `bits` to `nullptr` and dimensions and format to zero.
Finish using drawing contexts that reference the old buffer first.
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

Clears the existing pixel buffer first. The extension selects the decoder, so match it to the file contents. Enabled decoders recognize `.png`, `.bmp`, `.gif`, `.jpg`, `.jpeg`, `.jpe`, `.tif`, and `.tiff` regardless of case.

For sequential JPEG, the decoder requests half scale on each axis, including queries. Progressive JPEG is rejected. Use PNG to retain original dimensions. Uncompressed BMP supports 8, 16, 24, and 32 bits per pixel and either row order.

For GIF87a and GIF89a, the decoder reads only the first frame as a still image the size of the logical screen. It places a partial frame at the offset specified in the file. A local color table takes precedence over the global table. The decoder supports transparency and interlacing. `ExImage` does not play animations or write GIF files.

GIF input from the start of the file through the end of the first image data is limited to 64 MiB. The 32-bit output buffer for the logical screen has a separate 64 MiB limit. With `query = true`, the decoder checks the logical screen dimensions, the first image rectangle, the active color table, and the minimum LZW code size without decoding pixels. Even a full load stops after the first image and leaves later frames unchecked.

For Classic TIFF, the decoder reads only the first page, identified by the first image file directory (IFD). With `query = true`, it checks the dimensions, the first IFD’s tags, and the byte ranges of the strips within the file. A query does not validate compressed data or later pages.

| TIFF feature | Supported values |
| --- | --- |
| Byte order and layout | Little-endian (`II`) and big-endian (`MM`), single or multiple strips, contiguous channels per pixel (chunky), and most significant bit first (`FillOrder=1`) |
| Orientation | `Orientation` 1–4. The decoder corrects horizontal and vertical flips. |
| Compression | Uncompressed, PackBits, and LZW. For 8-bit LZW, the decoder also reverses horizontal differencing (`Predictor=2`). |
| Grayscale and palette | 1, 2, 4, or 8 bits per pixel |
| RGB and RGBA | 8 bits per channel. The decoder multiplies straight colors (`ExtraSamples=2`) by alpha once and preserves premultiplied colors (`ExtraSamples=1`). |
| Limits | 64 MiB each for the input file, the sum of strip lengths, and the 32-bit output buffer, 1 MiB per uncompressed source row, 1,024 entries in the first IFD, and 65,536 strips |

The decoder does not support BigTIFF, tiles, separate channel planes, orientations 5–8, 16-bit channels, CMYK, or compression with Deflate, CCITT, or JPEG. `ExImage` does not support page selection or TIFF output.

A successful query sets `width`, `height`, and the `Ex_ImageQuery` flag. The `bits` pointer remains `nullptr`. Calling `load(fname)` on the same object to load 32-bit ARGB pixels clears the query flag. PNG decoding preserves transparency, skips gamma correction and background blending, and premultiplies color components once.

`load(path, true)` returns as soon as the decoder has read the metadata. It skips PNG alpha premultiplication. A successful query does not guarantee that all pixels can be decoded. Check the result of `load(path)` before drawing.

**Returns**

Returns `true` for a successful query or load. An empty path, missing extension, file-open failure, unsupported format, or decoding failure returns `false`.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`clear`](#clear) · [`exglBitmapBlit`](#exglbitmapblit) · [`cairo_surface_flush()`](AppGl.md#cairo_surface_flush) · [Examples](#examples)

## loadFd

**Synopsis**

```cpp
#include <extk2.h>

bool loadFd(ExIoFd file, uint32 imageFormat, bool query = false);
```

**Arguments**

- `file` — File opened by the caller. Pass a file descriptor on Linux or a synchronous `HANDLE` on Windows.
- `imageFormat` — One of `Ex_IMM_BMP`, `Ex_IMM_GIF`, `Ex_IMM_PNG`, `Ex_IMM_JPG`, or `Ex_IMM_TIFF`.
- `query` — Use `true` to query only the dimensions and format.

**Library**

`libex2` · EXGL

**Description**

The function saves the file position and reads from the beginning without reopening or closing the file. It attempts to restore the position even if a query or decoding fails. The file must be seekable. Pixel formats, handling of the first GIF frame and the first TIFF page, size limits, and JPEG scaling follow [`load()`](#load).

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

## premultiplyArgb

**Synopsis**

```cpp
#include <extk2.h>

static uint32 premultiplyArgb(uint32 argb) noexcept;
```

**Arguments**

- `argb` — Straight `0xAARRGGBB` with 8 bits per channel.

**Library**

`libex2` · EXGL

**Description**

Convert a straight color once before passing it to `setPixel()` or `fill()`. For each RGB component C and alpha A, the function stores the integer quotient of `(C × A + 127) / 255`. For example, `ExImage::premultiplyArgb(0x80FF0000U)` returns `0x80800000U`.

Applying the function to pixels from `load()` or other premultiplied values darkens translucent colors. When passing an external buffer to `init()`, the caller supplies premultiplied ARGB32 pixels for rendering.

**Returns**

Returns premultiplied ARGB32 with the original alpha. Zero alpha yields zero.

**Classification**

Linux and Windows. No heap allocation.

**See also**

[`setPixel`](#setpixel) · [`fill`](#fill) · [`applyOpacity`](#applyopacity) · [Examples](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

Replaces alpha and RGB in every visible pixel. `fill(0)` makes the image transparent while retaining storage. Use [`exglBitmapFill()`](#exglbitmapfill) to fill a region or selected channels.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`exglBitmapFill`](#exglbitmapfill) · [Examples](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

Scales alpha and premultiplied RGB by `opacity / 255`, rounding to the nearest integer. For non-destructive compositing use `ExglCtx::paintWithAlpha()` when drawing.

**Returns**

Returns `true` if the ARGB32 buffer is valid, or `false` otherwise.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

Returns `true` on success or `false` if either ARGB32 buffer is invalid, the buffers overlap, including row padding, or the source area is empty or out of bounds.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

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

Returns `true` on success or `false` if either ARGB32 buffer is invalid, the buffers overlap, including row padding, the angle is not a multiple of 90 degrees, or the destination dimensions do not match the rotated image.

**Classification**

Linux and Windows. No additional heap allocation. The caller synchronizes access to shared buffers.

**See also**

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

## markReadOnly

**Synopsis**

```cpp
#include <extk2.h>

void ExImage::markReadOnly() noexcept;
```

**Arguments**

None.

**Library**

`libex2` · EXGL

**Description**

Call `src.markReadOnly()` once after initializing the 32-bit source image. The method checks for transparent, opaque, or binary alpha to skip unnecessary blending work. It neither copies pixels nor allocates memory. Keep the pixels unchanged until `clear()` or the next `load()`. Skip this call if you modify pixels using `bits` or an external surface.

**Returns**

No return value.

**Classification**

Image processing on Linux and Windows. Only one thread may access the same image at a time.

**See also**

[`load`](#load) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

## exglBitmapFill

**Synopsis**

```cpp
#include <extk2.h>

enum class ExglFillMode { Replace, Rgb, Alpha, AlphaOr };

bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 value,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 inside, uint32 outside,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
```

**Arguments**

- `dst` — Writable 32-bit ARGB destination image.
- `box` — Pixel bounds including the left and top edges and excluding the right and bottom edges.
- `value` — Value to write inside the box.
- `inside`, `outside` — Values to write inside and outside the box, respectively.
- `mode` — Input format and channels to update. Defaults to `ExglFillMode::Replace`.

**Library**

`libex2` · EXGL

**Description**

With one value, the function fills only the box. With both `inside` and `outside`, it fills the entire image in one pass, including pixels outside the box even when `outside` is zero. For partial widget redraws, use the single-value overload within the damaged region.

| `ExglFillMode` | Pixel operation |
| --- | --- |
| `Replace` | Replaces alpha and RGB with the supplied `0xAARRGGBB` value. |
| `Rgb` | Replaces RGB with the low 24 bits and preserves destination alpha. |
| `Alpha` | Sets alpha to a value from 0 to 255 and preserves destination RGB. |
| `AlphaOr` | Replaces RGB and combines destination and input alpha with a bitwise OR. For example, `0x80` and `0x40` yield `0xC0`. |

The function does not premultiply colors by alpha. Lowering only alpha can leave RGB values greater than alpha. Use [`applyOpacity()`](#applyopacity) to scale alpha and RGB together when reducing the opacity of the entire image. It clips a valid box to the image bounds. If the box misses the image, the single-value overload writes nothing and the two-value overload applies `outside` to the entire image.

If the input box is empty, the single-value overload applies `value` to the entire image and the two-value overload applies `outside` to the entire image. Check [`box.empty()`](ExBox.md#empty) before calling the function to skip empty intersections.

**Returns**

Returns `true` when the call writes pixels. Returns `false` for an invalid destination or when a valid box misses the image in the single-value overload.

**Classification**

Linux and Windows. No heap allocation. Callers synchronize access to shared buffers.

**See also**

[`fill`](#fill) · [`exglBitmapDrawBox`](#exglbitmapdrawbox) · [`exglBitmapBlit`](#exglbitmapblit) · [Examples](#examples)

## exglBitmapDrawBox

**Synopsis**

```cpp
#include <extk2.h>

void exglBitmapDrawBox(ExImage& dst, const ExBox& box, uint32 argb) noexcept;
```

**Arguments**

- `dst` — Writable 32-bit ARGB destination image.
- `box` — Box to outline. The right and bottom bounds are exclusive.
- `argb` — Border color in `0xAARRGGBB` format.

**Library**

`libex2` · EXGL

**Description**

The function clips the box to the image bounds, then draws a one-pixel border inside the clipped box. It replaces border pixels, including alpha, without blending and leaves the interior unchanged.

A clipped 1×1 box draws a single point, a 1×N box draws a vertical line, and an N×1 box draws a horizontal line. For example, `ExBox(10, 20, 11, 21)` selects only the pixel at `(10, 20)`.

A valid box outside the image draws nothing. An empty input box outlines the entire image.

**Returns**

No return value.

**Classification**

Linux and Windows. No heap allocation. Callers synchronize access to shared buffers.

**See also**

[`exglBitmapFill`](#exglbitmapfill) · [`ExBox::intersect`](ExBox.md#intersect) · [Examples](#examples)

## exglBitmapBlit

**Synopsis**

```cpp
#include <extk2.h>

enum class ExglBlitMode { Copy, Alpha, Over };

void exglBitmapBlit(ExImage& dst, const ExRect& area, const ExImage& src,
                    const ExPoint& from = {0, 0}, ExglBlitMode mode = ExglBlitMode::Copy) noexcept;
```

**Arguments**

- `dst` — Writable 32-bit ARGB destination image.
- `area` — Destination origin and transfer size, specified as `ExRect(x, y, w, h)`.
- `src` — 32-bit ARGB source image whose buffer does not overlap the destination buffer.
- `from` — Source origin. Defaults to `{0, 0}`.
- `mode` — Copy or compositing operation. Defaults to `ExglBlitMode::Copy`.

**Library**

`libex2` · EXGL

**Description**

The function maps `from` in the source to `(area.x, area.y)` in the destination and transfers `area.w × area.h` pixels without scaling. Clipping at either image boundary preserves the correspondence between source and destination coordinates. The function writes nothing if either dimension is nonpositive or the clipped area is empty. It also skips transfers within one image or between buffers that overlap, including row padding.

| `ExglBlitMode` | Pixel operation |
| --- | --- |
| `Copy` | Copies both source alpha and RGB. |
| `Alpha` | Copies source alpha and preserves destination RGB. |
| `Over` | Composites the premultiplied source over the destination. Fully transparent pixels preserve the destination and opaque pixels replace it. |

**Returns**

No return value.

**Classification**

Linux and Windows. No heap allocation. Callers synchronize access to shared buffers.

**See also**

[`markReadOnly`](#markreadonly) · [`exglBitmapFill`](#exglbitmapfill) · [`ExglCtx::drawImage`](#exglctxdrawimage) · [`scaleFrom`](#scalefrom) · [Examples](#examples)

## ExglCtx::drawImage

**Synopsis**

```cpp
#include <extk2.h>

void ExglCtx::drawImage(const ExImage& src, double x, double y, double w, double h) noexcept;
```

**Arguments**

- `src` — Premultiplied ARGB32 source with storage disjoint from the destination.
- `x`, `y` — Top-left corner of the destination rectangle before applying the canvas origin.
- `w`, `h` — Positive width and height of the destination rectangle in pixels.

**Library**

`libex2` · EXGL

**Description**

[EXGL](../../../../libex2/exgl/exglraster.cpp) fits the entire source to the destination rectangle and composites it over the destination. The function applies the canvas origin, clip, and damage region. It ignores the current transformation matrix and compositing operator. To apply those settings, select the source with `ExglCtx::setSourceSurface()` and draw with `ExglCtx::paint()`.

At integer coordinates and the original size, the function uses the same row compositing routine as [`exglBitmapBlit()`](#exglbitmapblit) in `Over` mode. When scaling, it samples the source pixel nearest each destination pixel center. Each channel sum is capped at 255. Drawing skips the same image or buffers that overlap, including row padding.

**Returns**

No return value.

**Classification**

Linux and Windows. The caller synchronizes access to shared buffers.

**See also**

[`exglBitmapBlit`](#exglbitmapblit) · [`scaleFrom`](#scalefrom) · [`ExglCtx::create`](AppGl.md#exglctxcreate) · [Examples](#examples)

## Examples

Fill an orange square on a transparent 32×32 icon, draw a single red point, and composite the icon over a checkerboard.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>
#include <cstdio>

int main() {
    uint32 iconPixels[32 * 32], background[32 * 36];
    ExImage icon, dst;
    if (!icon.init(32, 32, Ex_IMAGE_DIRECT_8888, {iconPixels, sizeof(iconPixels)}) ||
        !dst.init(32, 32, Ex_IMAGE_DIRECT_8888, {background, sizeof(background), 36 * 4}))
        return 1;

    if (!exglBitmapFill(icon, ExBox(8, 8, 24, 24), 0xFFE08020U, 0U)) return 1;
    exglBitmapDrawBox(icon, ExBox(10, 20, 11, 21), 0xFFFF0000U);
    const uint32 tint = ExImage::premultiplyArgb(0x80FF0000U);
    if (!icon.setPixel(12, 20, tint)) return 1;
    icon.markReadOnly();
    for (int32 y = 0; y < 32; y += 8) {
        for (int32 x = 0; x < 32; x += 8) {
            const ExBox cell(x, y, x + 8, y + 8);
            const uint32 color = ((x + y) / 8) % 2 ? 0xFFCCCCCCU : 0xFFFFFFFFU;
            if (!exglBitmapFill(dst, cell, color)) return 1;
        }
    }
    exglBitmapBlit(dst, ExRect(0, 0, 32, 32), icon, {0, 0}, ExglBlitMode::Over);

    uint32 corner, point, neighbor, blended;
    if (!dst.getPixel(0, 0, corner) || !dst.getPixel(10, 20, point) ||
        !dst.getPixel(11, 20, neighbor) || !dst.getPixel(12, 20, blended))
        return 1;
    std::printf("%08X %08X %08X\n", corner, point, neighbor);
    return corner == 0xFFFFFFFFU && point == 0xFFFF0000U &&
           neighbor == 0xFFE08020U && blended == 0xFFE66666U ? 0 : 2;
}
```

The output `FFFFFFFF FFFF0000 FFE08020` confirms that white shows through the transparent corner, the pixel at `(10, 20)` is red, and its right neighbor remains orange. The example also checks that compositing translucent red over gray at `(12, 20)` yields `0xFFE66666`.

Set `example=ExImage` in [Run standalone examples](README.md#run-standalone-examples).

The example reads a preview from an open file only if the dimensions reported by the query fit within 1024 × 768 pixels. Call `loadPreview(file, Ex_IMM_GIF, image)` for the first GIF frame or `loadPreview(file, Ex_IMM_TIFF, image)` for the first TIFF page. In both calls, `image` is an `ExImage` object. The query and the full load each attempt to restore the file position. The caller closes the file after the function returns.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>

bool loadPreview(ExIoFd file, uint32 format, ExImage& preview) {
    if (!preview.loadFd(file, format, true))
        return false;
    if (preview.width > 1024 || preview.height > 768)
        return false;
    return preview.loadFd(file, format);
}
```

Create a disabled icon from the top-left 32×32 pixels. Prepare a destination at the desired size with storage disjoint from the source.

```cpp
#include <extk2.h>

bool prepareIcon(ExImage& dst, const ExImage& src) {
    const ExBox crop(0, 0, 32, 32);
    return dst.scaleFrom(src, &crop) && dst.grayscale() && dst.applyOpacity(128);
}
```

Draw the entire image in the widget rectangle, clipped to the supplied damage region. At integer coordinates and the original size, EXGL composites one row at a time.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>

void drawImage(ExImage* image, ExCanvas* canvas, const ExWgtRes* widget,
               const ExRegion* damage) {
    const ExRect rect(widget->calcRect());
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.drawImage(*image, rect.x, rect.y, rect.w, rect.h);
    gl.restoreDraw();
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
        if (!icon->image.bits) return;
        const ExRect rect(widget->calcRect());
        const int32 size = icon->image.height;
        ExglCtx& gl = canvas->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.rectangle(rect.x, rect.y, size, size);
        gl.clip();
        gl.set_source_surface(&icon->image, rect.x - icon->index * size, rect.y);
        gl.paint();
        gl.restoreDraw();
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
