# ExglSurface class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExglSurface.md)

EXGL uses [ExImage](ExImage.md) as a surface. The static members of `ExglSurface` create ARGB32 surfaces and manage references. Pass existing images and [ExCanvas::fbo](ExCanvas.md#fbo) by address. Their owners must keep them alive until the last use.

[libex2/exgl/exglsurface.h](../../../../libex2/exgl/exglsurface.h) · [libex2/exgl/exglsurface.cpp](../../../../libex2/exgl/exglsurface.cpp)

[`create`](#create) · [`createForData`](#createfordata) · [`strideForWidth`](#strideforwidth) · [`status`](#status) · [`retain`](#retain) · [`release`](#release) · [`markDirty`](#markdirty)

## create

**Synopsis**

```cpp
#include <exglsurface.h>

static ExImage* create(ExglFormat format, int width, int height);
```

**Arguments**

`format` is `ExglFormat::Argb32`. `width` and `height` are positive dimensions in pixels.

**Library**

`libex2` · EXGL

**Description**

Allocates an image and its pixel buffer and initializes every pixel to transparent black. Releasing the last reference frees the pixels as well.

**Returns**

Returns an `ExImage*` with one reference on success or `nullptr` for invalid arguments or allocation failure.

**Classification**

The caller synchronizes concurrent access to references and pixels of the same image.

**See also**

[createForData](#createfordata) · [release](#release) · [Examples](#examples)

## createForData

**Synopsis**

```cpp
#include <exglsurface.h>

static ExImage* createForData(uint8* data, ExglFormat format, int width, int height, int stride);
```

**Arguments**

`format` is `ExglFormat::Argb32`. `width` and `height` are positive dimensions in pixels. `data` points to writable pixels. `stride` counts bytes per row, including padding.

**Library**

`libex2` · EXGL

**Description**

Creates an image that borrows premultiplied ARGB32 pixels without copying them. The address and stride must be multiples of four. Use a nonzero stride at least as large as the minimum from [strideForWidth()](#strideforwidth).

The function takes no buffer length. The caller supplies at least `stride * height` bytes and keeps the buffer valid until the last reference is released. The product must fit in `INT32_MAX`.

**Returns**

Returns an `ExImage*` with one reference on success or `nullptr` for invalid arguments or allocation failure.

**Classification**

The caller synchronizes concurrent access to references and pixels of the same image.

**See also**

[ExImage::init](ExImage.md#init) · [release](#release) · [Examples](#examples)

## strideForWidth

**Synopsis**

```cpp
#include <exglsurface.h>

static int strideForWidth(ExglFormat format, int width) noexcept;
```

**Arguments**

`format` is `ExglFormat::Argb32`. `width` is the width in pixels.

**Library**

`libex2` · EXGL

**Description**

Computes the minimum number of bytes per row.

**Returns**

Returns `width * 4` for a supported format and a positive width if the result fits in `INT32_MAX`. Otherwise, returns -1.

**Classification**

Accesses no image state.

**See also**

[createForData](#createfordata) · [Examples](#examples)

## status

**Synopsis**

```cpp
#include <exglsurface.h>

static ExglStatus status(const ExImage* surface) noexcept;
```

**Arguments**

`surface` points to the image to check.

**Library**

`libex2` · EXGL

**Description**

Checks the ARGB32 format, dimensions, stride, address alignment, and total byte count.

**Returns**

Returns `ExglStatus::Ok` for a valid image, `ExglStatus::NullPointer` for a null image or pixel pointer, or `ExglStatus::InvalidSize` otherwise.

**Classification**

The caller synchronizes concurrent access to references and pixels of the same image.

**See also**

[ExglStatus](AppGl.md#exglstatus) · [ExglCtx::create](AppGl.md#exglctxcreate) · [Examples](#examples)

## retain

**Synopsis**

```cpp
#include <exglsurface.h>

static ExImage* retain(ExImage* surface) noexcept;
```

**Arguments**

`surface` is an image pointer or `nullptr`.

**Library**

`libex2` · EXGL

**Description**

Adds one reference to an image from `create()` or `createForData()`. Other `ExImage` objects keep their original lifetime.

**Returns**

Returns the input pointer.

**Classification**

The caller synchronizes concurrent access to references and pixels of the same image.

**See also**

[release](#release) · [ExglCtx::create](AppGl.md#exglctxcreate) · [Examples](#examples)

## release

**Synopsis**

```cpp
#include <exglsurface.h>

static void release(ExImage* surface) noexcept;
```

**Arguments**

`surface` is an image pointer or `nullptr`.

**Library**

`libex2` · EXGL

**Description**

Releases one reference acquired from either factory or `retain()`. The last release deletes the image. The caller owns any external buffer. Other `ExImage` objects and `nullptr` are unaffected.

**Returns**

None.

**Classification**

The caller synchronizes concurrent access to references and pixels of the same image.

**See also**

[retain](#retain) · [create](#create) · [createForData](#createfordata) · [Examples](#examples)

## markDirty

**Synopsis**

```cpp
#include <exglsurface.h>

static void markDirty(ExImage* surface) noexcept;
```

**Arguments**

`surface` is an image pointer or `nullptr`.

**Library**

`libex2` · EXGL

**Description**

Call `ExglSurface::markDirty(&image)` after direct pixel writes to discard the cached alpha classification. A null pointer has no effect. EXGL writes synchronously. Request a redraw separately with [damage()](ExWidget.md#damage).

Avoid [ExImage::markReadOnly()](ExImage.md#markreadonly) on images you modify directly. Pixel writers in `ExImage` and EXGL invalidate the classification automatically.

**Returns**

None.

**Classification**

The caller synchronizes concurrent access to references and pixels of the same image.

**See also**

[ExImage](ExImage.md) · [ExCanvas::init](ExCanvas.md#init) · [Examples](#examples)

## Examples

The context retains the target, so the caller can release the initial reference immediately. Fill a 2×2 area in red and check the last pixel and padding of the second row.

```cpp
#include <extk2.h>

int main()
{
    uint32 pixels[2][3] = {};
    auto* const image = ExglSurface::createForData(
        reinterpret_cast<uint8*>(pixels), ExglFormat::Argb32, 2, 2, sizeof(pixels[0]));
    if (!image) return 1;
    ExglCtx* const gc = ExglCtx::create(image);
    ExglSurface::release(image);
    if (!gc) return 1;
    gc->setSourceRgb(1., 0., 0.);
    gc->paint();
    ExglCtx::destroy(gc);
    return pixels[1][1] == 0xffff0000U && pixels[1][2] == 0 ? 0 : 1;
}
```
