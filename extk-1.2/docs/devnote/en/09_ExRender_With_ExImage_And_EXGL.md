# Bitmap design and rendering performance in ExImage and EXGL

[한국어](../09_ExRender_With_ExImage_And_EXGL.md)

[Development notes](README.md) · [Previous article · Testing ExRender quality and preparing a release](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [Next article · Intrusive lists and fixed pools in ExCallback](10_ExListenerList_Intrusive_List_Review.md) · [ExImage API](../../refdoc/en/api/ExImage.md) · [Benchmark code](../../../appdemo/tests/render_bench.cpp) · [Results](../image/summary.csv) · [Note 22 · Integrated design](22_Integrated_Design.md)

Remeasured on 2026-12-26 at 12:02 · Source at 11:58, revision `a4417c7` plus working tree changes in `extk-1.2/libex2/` and `extk-1.2/appdemo/` · WSL Linux x86-64 · GCC 13.3 · 800 × 480 in-memory canvas

Compositing a translucent icon onto a background once and redrawing a menu, title, and buttons have different bottlenecks. With the same image at the same position, we measured three operations separately. We timed direct compositing into a pixel array, drawing onto a surface, and rendering the scene with widget callbacks.

**Design findings**

- To composite pixels without scaling, use `exglBitmapBlit()` in `ExglBlitMode::Over` mode. In this test, both builds took a median of about 135 µs per 800 × 480 image. The output matched surface compositing with both renderers.
- Use `ExglCtx` or `AppGl` to apply the widget's damage region, origin, and global opacity. EXGL took about 39% of the time Cairo needed to draw the full scene. Some pixels differed in areas containing text and shapes.
- Allocate memory when initializing the image. Convert colors in place and use a separate buffer for scaling or rotation in 90-degree steps. Keep file I/O and PNG encoding outside the repeated drawing loop.

---
## 1. Which layer owns the pixels?

![ExImage loads a file and provides pixels for direct operations or drawing with either renderer.](img/09-01-image-path.svg)

[Figure 09-01 · View original](img/09-01-image-path.svg)

### 1.1. Roles of the image, canvas, and renderer

[ExImage](../../../libex2/extk/eximage.h) manages the pixel buffer, dimensions, format, and stride. [ExCanvas](../../../libex2/extk/excanvas.cpp) uses its `ExImage` member `fbo` as the drawing target. Common widgets use [ExglCtx](../../../libex2/exgl/exglctx.cpp) to apply the canvas origin and damage region. In Cairo builds, the drawing callbacks in `appdemo` use [AppGl](../../../appcommon/appgl.h).

| Initialization | `bits` | Use |
| --- | --- | --- |
| `load(path, true)` or `loadFd(fd, format, true)` | None | Look up the size and calculate the output buffer. |
| `init(w, h, Ex_IMAGE_DIRECT_8888)` | Allocated, uninitialized | Write pixels directly or store a conversion result. |
| `load(path)` or `loadFd(fd, format)` | Decoded pixels | Use the image as a drawing source. |
| `ExCanvas::init(w, h)` | Owned by `fbo` | Mix direct operations with surface drawing. |
| `init(w, h, type, buffer)` | Caller-owned | Bind writable pixels without clearing them. |
| `ExCanvas::init(w, h, buffer)` | Caller-owned | Keep the original buffer and stride when resizing within the initial dimensions. |

In both app configurations, [EXGL](../../../libex2/exgl/exgl.h) uses `ExImage` as its surface. Pass the address of an ARGB32 image so that [exglraster.cpp](../../../libex2/exgl/exglraster.cpp) draws into its pixel buffer. In an app built with Cairo, [AppGl::surface()](../../../appcommon/appgl.cpp) creates a separate Cairo image surface over the same borrowed pixels. Both paths avoid copying pixels. `ExImage` disables copying and moving to preserve buffer ownership and the image address.

`clear()` releases only pixels owned by the image. For [`ExImage::Buffer`](../../refdoc/en/api/ExImage.md#init), the caller supplies a four-byte-aligned address, capacity in bytes, and a stride including padding. Use zero for the minimum stride. Keep the storage alive until the image is cleared or the canvas releases it. Use `fill(0)` to keep the buffer and make all pixels transparent.

Prepare [EXGL fonts](../../../libex2/exgl/exglfont.h) before starting the drawing threads. `exglLoadFonts(data, bytes)` validates and borrows a bitmap pack. Keep it unchanged until `exglFreeFonts()`. Check the labels with `exglHasGlyphs()` before entering the main loop. The [font test](../../../appdemo/tests/render_font.cpp) checks the pack and UTF-8 conversions with fixed buffers. This test does not cover allocations inside Cairo or the application.

### 1.2. Direct pixel access and surface operations

`ExImage::markReadOnly()` in [eximage.cpp](../../../libex2/extk/eximage.cpp) classifies the source alpha. Pixel-writing functions clear the destination’s cached classification. The `ExglSource` and `ExglBitmap` views in [exglbitmap.h](../../../libex2/exgl/exglbitmap.h) borrow the address, dimensions, and stride for the duration of each call. The source view is read-only.

- For direct compositing, [exglbitmap.cpp](../../../libex2/exgl/exglbitmap.cpp) clips the source and destination together, then composites one row at a time. The caller accounts for the widget origin and damage region.
- EXGL surface compositing shares the row operations in [exglblend.h](../../../libex2/exgl/exglblend.h) with direct compositing. First, [exglraster.cpp](../../../libex2/exgl/exglraster.cpp) applies the drawing state, damage region, and source position. A half-pixel shift also reads adjacent pixels, so each end of the row needs separate handling.
- [appgl.cpp](../../../appcommon/appgl.cpp) delegates surface compositing to Cairo. Direct `ExImage` operations use the shared bitmap code even in a Cairo build. The two measurements for direct operations therefore cover the same implementation in separate executables.

Call `gl.restoreDraw()` before accessing the pixels directly. EXGL writes synchronously. After writing directly to `image.bits`, call [`ExglSurface::markDirty(&image)`](../../refdoc/en/api/ExglSurface.md#markdirty) to invalidate the cached alpha classification. If you keep a separate Cairo surface, follow [Cairo’s surface synchronization rules](https://www.cairographics.org/manual/cairo-cairo-surface-t.html). Call `cairo_surface_flush()` before direct access and `cairo_surface_mark_dirty()` after writing. Pass the `cairo_surface_t*` obtained with `get()` on the result of `AppGl::surface()`.

---
## 2. ExImage API and EXGL architecture

### 2.1. Class relationships

![ExCanvas owns the ExImage and lends its ExglCtx to the callback](img/09-02-image-classes.svg)

[Figure 09-02 · View original](img/09-02-image-classes.svg)

`ExCanvas` owns its `ExImage` member `fbo`, which can own or borrow the pixel buffer. The canvas provides storage for `ExglCtx` and the app’s Cairo adapter. You can read the rendered pixels from `canvas->fbo.bits`.

The [EXGL API](../../../libex2/exgl/exgl.h) uses methods such as `ExglCtx::setSourceSurface()` to set context state and free functions such as `exglBitmapBlit()` for image operations. Shared internal functions also use module prefixes, as in `exglBitmapBlitClipped()` and `exglBlendComposite()`. File-local helpers belong in anonymous namespaces. The optional [application painter](../../../appcommon/appgl.h) uses Cairo types directly.

| Name | Cairo in the app | EXGL in libex2 |
| --- | --- | --- |
| `cairo_t` / `ExglCtx` | Cairo drawing context | [ExglCtx](../../../libex2/exgl/exglctx.h) |
| Image surface | `cairo_surface_t` | `ExImage` |
| Pattern | `cairo_pattern_t` | [`ExglPattern`](../../../libex2/exgl/exglpattern.h) |
| `cairo_font_face_t` / `ExglCtx::FontFace` | Cairo Font | `ExglFontFace` |
| Context lifetime | Callbacks reuse the context attached by `prepare<AppGl>()`. Prepare it again after replacing the buffer. | Callbacks share the `ExglCtx` embedded in `ExCanvas`. |

`ExDrawFunc` forwards the arguments to the callback. Borrow EXGL with `canvas->gc()` or use `canvas->gc<AppGl>()` after `prepare<AppGl>()` succeeds. Nested callbacks share the context and preserve the state and path with `saveDraw()` and `restoreDraw()`.

In the default `appdemo` build (`CONF_CAIRO=n`), the app uses `ExglCtx` directly. With `CONF_CAIRO=y`, the app compiles [appgl.cpp](../../../appcommon/appgl.cpp) and links Cairo. The app retains ownership of any custom backend attached to [ExCanvas::dc](../../refdoc/en/api/ExCanvas.md#dc). Read the current `fbo.bits` and `fbo.bpl` on each draw.

In the [canvas implementation](../../../libex2/extk/excanvas.cpp), `resize()` changes the logical size within the reserved width and height. Row padding does not count toward the reserved width. Resizing invalidates the alpha classification and sets `update` to the entire new area at the canvas origin. When `ensureSize()` replaces an owned buffer, it retains the `dc` binding. The [drawing test](../../../libex2/exux/tests/exgl/drawing.h) checks the stride of a borrowed buffer, pixels outside the drawing area, and the `dc` binding after buffer replacement.

### 2.2. ExImage API

Choose a function in the table below, then check its signature and return value in the [ExImage API](../../refdoc/en/api/ExImage.md).

| Purpose | Function | Behavior |
| --- | --- | --- |
| Initialization and cleanup | `create()`, `init()`, `clear()` | `create()` allocates the object and its pixels. `init()` allocates pixels or borrows a supplied buffer. Initialization fails if the object already has a pixel buffer. |
| File I/O | `load()`, `loadFd()`, `savePng()`, `savePngFd()` | Read BMP, GIF (first frame), JPEG, PNG, and TIFF (first page) files and write PNG files. Keep these operations outside repeated drawing because they allocate memory. |
| Pixel access | `getPixel()`, `setPixel()` | Check the coordinates and read or write the stored pixel value directly. |
| Fill | `ExImage::fill()`, `exglBitmapFill()` | Fill the entire image or a box. `exglBitmapFill()` replaces all four channels by default. `Rgb` preserves alpha, and `Alpha` preserves RGB. `AlphaOr` replaces RGB and combines the two alpha bytes with a bitwise OR. |
| Fill inside and outside | `exglBitmapFill(dst, box, inside, outside)` | Write both values in one pass over the entire image. Avoid this overload when drawing only a damaged region. |
| Outline | `exglBitmapDrawBox()` | Draw a one-pixel border inside the clipped box. A 1×1 box draws a point, a 1×N box draws a vertical line, and an N×1 box draws a horizontal line. |
| Copy and composite | `exglBitmapBlit()` | Clip to both images without scaling. `Copy` copies all four channels by default, `Alpha` copies only alpha, and `Over` composites the source over the destination. |
| Canvas compositing | [`ExglCtx::drawImage()`](../../refdoc/en/api/ExImage.md#exglctxdrawimage) | Draw the entire source at the requested size, applying the canvas origin, clip, and damage region. |
| In-place conversion | `makeTrans()`, `applyOpacity()`, `grayscale()`, `invert()`, `flip()` | Modify the same buffer. |
| Separate destination | `scaleFrom()`, `rotateFrom()` | Write to the destination the caller prepared with `init()`. |
| Alpha classification | `ExImage::markReadOnly()` | Call once on an immutable source. Both EXGL and Cairo builds use the classification for `exglBitmapBlit()` in `Over` mode. |

- **Coordinates** — `exglBitmapBlit()` maps the source point `from` to the top left of the destination rectangle `area`. The source point defaults to `{0, 0}`.
- **Return values** — `ExImage::fill()` and `exglBitmapFill()` return `true` when they write pixels. The border and transfer functions return `void`. They skip non-32-bit images. `exglBitmapBlit()` also skips overlapping buffers and empty transfers after clipping.
- **Empty box** — With an empty box, the single-value `exglBitmapFill()` fills the image, the two-value overload uses `outside` throughout, and `exglBitmapDrawBox()` outlines the image. A valid box entirely outside the image affects only the two-value overload.
- **Allocation** — Only setup and file I/O functions allocate heap memory.

In both builds, [`exglBitmapFill()`, `exglBitmapDrawBox()`, and `exglBitmapBlit()`](../../../libex2/exgl/exglbitmap.cpp) access pixels with non-owning [ExglBitmap and ExglSource views](../../../libex2/exgl/exglbitmap.h). These functions use image coordinates. The caller applies the canvas origin and clips to the damage region.

At integer coordinates and the original size, `ExglCtx::drawImage()` applies the clip and damage region and passes each visible box to `exglBitmapBlitClipped()`. The same routine handles `exglBitmapBlit()` in `Over` mode and `ExglCtx::paint()` when compositing an untransformed image at integer coordinates with 100% global opacity. When scaling, it selects the source pixel nearest each destination pixel center. `exglBitmapBlit()`, `ExglCtx::drawImage()`, and `ExglCtx::paint()` skip image compositing when the source and destination buffers overlap, including row padding.

Both builds use the following code to composite an icon onto the canvas.

```cpp
#include <extk2.h>

void drawIcon(ExCanvas& canvas, const ExImage& icon, int32 x, int32 y) {
    exglBitmapBlit(canvas.fbo, {x, y, icon.width, icon.height}, icon,
              {0, 0}, ExglBlitMode::Over);
}
```

### 2.3. EXGL and drawing order

EXGL rasterizes shapes on the CPU. The default build uses `ExglCtx` and requires no Cairo library.

| File | Role | Build Included |
| --- | --- | --- |
| [exgltypes.h](../../../libex2/exgl/exgltypes.h) | Defines colors, coordinates, geometry, text alignment, and drawing state. | EXGL |
| [exglpattern.cpp](../../../libex2/exgl/exglpattern.cpp) | Inserts linear gradient stops in offset order. | EXGL |
| [exglsurface.cpp](../../../libex2/exgl/exglsurface.cpp) | Creates and validates surfaces, manages references, and invalidates cached alpha classifications. | EXGL |
| [exglctx.cpp](../../../libex2/exgl/exglctx.cpp) | Implements the `ExglCtx` C++ interface and manages drawing sources, drawing state, coordinate transforms, and rectangular clips. | EXGL |
| [exglpath.cpp](../../../libex2/exgl/exglpath.cpp) | Converts lines, curves, and arcs into path vertices in device coordinates. | EXGL |
| [exglraster.cpp](../../../libex2/exgl/exglraster.cpp) | Fills shapes, strokes paths, and composites images and glyphs within the damage region. | EXGL |
| [exglfont.cpp](../../../libex2/exgl/exglfont.cpp) | Validate pre-made glyph packs and draw letters. | EXGL |
| [exregion.cpp](../../../libex2/extk/exregion.cpp) | Manages region operations and a fixed-size pool shared by both app configurations. | EXGL, Cairo |
| [exglpresent.cpp](../../../libex2/exgl/exglpresent.cpp) | Rotate the finished pixels in 90-degree increments and composite them onto the output buffer. | EXGL |
| [exglbitmap.cpp](../../../libex2/exgl/exglbitmap.cpp) | Implements `exglBitmapFill()`, `exglBitmapDrawBox()`, `exglBitmapBlit()`, and image transforms. | Common |
| [exglblend.h](../../../libex2/exgl/exglblend.h), [exglpixel.h](../../../libex2/exgl/exglpixel.h) | Row compositing and pixel multiplication. The implementation selects NEON, SSE2, or portable C++ in that order, depending on the target. | Common |

![EXGL's drawing order, which prepares the resource in the initialization and composites it into the damage box and passes it to the output buffer](img/09-03-exgl-draw-flow.svg)

[Figure 09-03 · View original](img/09-03-exgl-draw-flow.svg)

1. After `saveDraw()` succeeds, set the origin and drawing region with `identityMatrix()` and `clip(damage)`. Keep the region alive through `restoreDraw()`.
2. `ExglCtx::setSourceRgba()` and `ExglCtx::setSourceSurface()` only change the state. Pixels change when calling `ExglCtx::paint()`, `ExglCtx::fillPreserve()`, `ExglCtx::stroke()`, or `ExglCtx::showText()`. [`exDrawText()`](../../refdoc/en/api/AppGl.md#exdrawtext) sets the source to the supplied RGB color and draws one line at the specified position.
3. `clipped()` clips drawing to the canvas bounds and each damage box. The boxes in `ExRegion` do not overlap, so even translucent colors are composited only once per pixel.
4. [LcdOut::onFlush()](../../../appdemo/src/lcdout.cpp) calls `window->render(painted)` to obtain the final update region, including newly exposed areas. In the EXGL build, `ExglPresenter::present()` converts `painted.extent` to output coordinates and transfers the pixels to fb0 or an XImage. If the region pool runs out of space, the app keeps the last complete frame.

With Cairo, `appdemo` borrows the same pixels via `AppGl::surface()` and applies rotation and clipping during output. On fb0, it swaps width and height when centering an image rotated by 90 or 270 degrees. On X11, it flushes the Cairo surface before `XPutImage()` reads the pixels.

EXGL implements a subset of Cairo’s functionality. Check which operations it supports before drawing a new screen.

| Feature | Support range of EXGL |
| --- | --- |
| Polygon fill | Up to 64 vertices across contours, winding or even-odd fill, and pixel-center sampling. |
| Stroke | Butt, round, or square caps and miter, round, or bevel joins. Curves use line segments. |
| Gradients | Linear gradients with up to eight stops. |
| Images | Translation, affine transforms, and opacity. The fast translation path interpolates horizontally and rounds vertically. |
| Operators | `ExglOperator::Clear`, `ExglOperator::Source`, and `ExglOperator::Over`. |
| Text | Use only the letters and sizes in the glyph pack. Replace missing characters with question marks, the closest to the size. |

`ExglCtx::save()` and `ExglCtx::restore()` nest up to eight states. `ExglCtx::clip()` accepts axis-aligned rectangles in device coordinates. Check `gc->status()` for stack and clip errors.

---
## 3. Row stride, regions, and transformations

### 3.1. Why row stride is stored separately

![Example of skipping the reserved column from the original 3×2 and turning clockwise 90 degrees to 2×3](img/09-04-image-stride.svg)

[Figure 09-04 · View original](img/09-04-image-stride.svg)

In the illustration on the left, the second row starts at pixel 4, 20 bytes from the base address. Advancing by only 12 bytes (3 pixels × 4 bytes) lands in a reserved column. The address of a 32-bit pixel at `(x, y)` is `bits + y × bpl + x × 4`, where `bpl` is the stride in bytes.

[ExCanvas::resize()](../../../libex2/extk/excanvas.cpp) changes the visible dimensions within the reserved width and height. To grow beyond those limits, `ensureSize()` can reallocate only a buffer that the canvas owns. For example, shrinking a 1,024×640 canvas to 800×480 preserves the 4,096-byte stride. The current `getBitsSize()` is `bpl × height`, or 1,966,080 bytes. The visible pixels occupy 1,536,000 bytes, and the original reservation is 2,621,440 bytes. Use these distinct sizes to calculate the next row address and the memory budget.

### 3.2. Scaling, cropping, and rotation

`scaleFrom(src, &area)` maps the specified source region onto the entire destination. The right and bottom edges are exclusive. A region outside the source bounds causes the call to fail. For matching dimensions, the function crops by copying rows. Otherwise, it selects the nearest source pixel for each destination pixel center.

If the width of the source area is S and the target width is D, the original column corresponding to the target column x is:

```text
sx = left + floor((2 × x + 1) × S / (2 × D))
```

Scaling 3 columns to 5 selects source columns 0, 0, 1, 2, and 2 from left to right. Accumulating the quotient and remainder separately avoids division at each inner-loop iteration. Downscaling does not average multiple pixels, so thin lines and small characters can disappear. Prepare glyphs at the required size in advance.

`rotateFrom(src, 90)` maps source columns to destination rows. For a nonsquare image, swap the width and height when preparing the destination. Negative angles and angles over 360 degrees are valid if they are multiples of 90 degrees. Use `flip(true, true)` for an in-place 180-degree rotation. Separate source and destination buffers for scaling and rotation avoid both overwriting unread pixels and allocating a temporary image.

---
## 4. Color and alpha processing order

### 4.1. Premultiplied ARGB32

`ExImage` stores pixels in the same format as [Cairo ARGB32](https://www.cairographics.org/manual/cairo-Image-Surfaces.html). From the most significant byte to the least, the channels are alpha, red, green, and blue. Passing straight red `0x80FF0000` to [`ExImage::premultiplyArgb()`](../../refdoc/en/api/ExImage.md#premultiplyargb) yields `0x80800000`. `setPixel()` writes that value unchanged, and `getPixel()` reads the stored pixel.

The compositing functions in [exglpixel.h](../../../libex2/exgl/exglpixel.h) apply global opacity k to source pixel S, then blend the result over destination D. The following equations apply to all four channels, including alpha, with k ranging from 0 to 255.

```text
P = round(S × k / 255)
result = min(255, P + round(D × (255 − alpha of P) / 255))
```

Drawing translucent red `0x80800000` over opaque blue `0xFF0000FF` produces `0xFF80007F`. Calling `applyOpacity(128)` once reduces both red and alpha to 64, yielding `0xFF4000BF` over the same blue. To vary opacity between frames while preserving the source, use `paintWithAlpha()` in EXGL or `cairo_paint_with_alpha()` in Cairo.

`Ramp::init()` interpolates between color stops, then premultiplies each entry in the gradient table. Each source RGB channel is at most its alpha A, and the destination contributes at most 255−A. For gradients, [`Ramp::span()` and `shade()`](../../../libex2/exgl/exglraster.cpp) can therefore use `exglOverPremultiplied()` without a carry between channels.

For solid glyphs, `mask()` checks once per mask that each RGB channel is at most alpha. Colors outside that range and image sources use saturating addition in `exglOver()` or the row kernels. Capping each sum at 255 prevents a carry into the next channel.

### 4.2. Choosing a default operation

Compare the [Qt QImage](https://doc.qt.io/qt-6/qimage.html)'s pixel approach, area copy, size and direction conversion, storage and [SDL Surface](https://wiki.libsdl.org/SDL3/CategorySurface)'s color keys, flipping, and size conversion. Among the common features, we often chose the necessary operations from apps that use buffers directly. Qt and SDL do not add to build.

| Tasks | Selected API and Handling Rules |
| --- | --- |
| One Pixel Check and Replace | `getPixel()` and `setPixel()` check the range. Preserves the output variable on read failure. |
| Replace all channels | `fill()` and the default `exglBitmapFill()` mode write all four channels. `ExglFillMode::AlphaOr` replaces RGB and combines the existing and input alpha values with a bitwise OR. |
| Color Key | `makeTrans()` compares RGB keys with alpha of each pixel. Black can also be specified as a key. If alpha is small, different colors can be rounded to the same value. |
| Opacity | `applyOpacity(128)` multiplies each channel by 128/255. `ExglFillMode::Alpha` replaces alpha alone, so RGB can exceed alpha. |
| Grayscale and reversal | `grayscale()` uses the weights 77, 151, and 28 of the existing `ExGrayValue()`. `invert()` retains alpha A and replaces each component C with `max(A − C, 0)`. |
| Left and upper flips | `flip()` only exchanges rows with visible pixels and preserves extra heat. |
| Cut/size change/rotation | `scaleFrom()` and `rotateFrom()` are written to the target prepared by the caller. Arbitrary angles and interpolation filters were excluded from the support range. |

`ExImage::markReadOnly()` scans the initialized source once to identify fully transparent, opaque, or binary alpha. At an overall opacity of 255, the renderer skips transparent sources, copies opaque sources, and copies only visible pixels for binary alpha. Intermediate alpha values require normal compositing. Do not use this classification for buffers that are still being modified via raw pointers.

---
## 5. File ownership and initialization costs

### 5.1. Paths and open files

[load() and loadFd()](../../../libex2/extk/eximage.cpp) use the same decoder for each format. The [default build](../../../libex2/exgl.mk) sets `CONF_IMM_BMP`, `CONF_IMM_GIF`, `CONF_IMM_PNG`, `CONF_IMM_JPEG`, and `CONF_IMM_TIFF` to `y`. The EXGL build of `appdemo` uses an [image pack](../../../appdemo/EXGL.en.md) by default, independently of the decoder settings. Given a path, `load()` selects a format by extension, opens the file once, reads it, and closes it. Pass an [ExIoFd](../../../libex2/excu/excompat.h) and a format to `loadFd()`. It saves the current file position, reads from the start, and attempts to restore the position on both success and failure. Other threads must leave the file position unchanged. The function rejects nonseekable inputs such as pipes.

| Input | Selected Paths | What to check |
| --- | --- | --- |
| [BMP](../../../libex2/extk/exim-io-bmp.cpp) | Read in the direction of a row and extend it from the back of the same row. | 8-bit palette, 16·24·32-bit uncompressed input and row padding. |
| [JPEG](../../../libex2/extk/exim-io-jpg.cpp) | 4,096 bytes pass from input buffer to libjpeg. | Request a 1/2 magnification of the horizontal and vertical dimensions. Progressive format and truncated input are rejected. |
| [GIF](../../../libex2/extk/exim-io-gif.cpp) | Place the first GIF87a or GIF89a image on the logical screen. | Check the local color table, transparent index, frame offset, and interlaced row order. |
| [PNG](../../../libex2/extk/exim-io-png.cpp) | Expand the palette and transparency, then multiply the alpha once in the final buffer. | Do not mix background color beforehand. Interlaced input reuses the same output row. |
| [TIFF](../../../libex2/extk/exim-io-tiff.cpp) | Read the first page of a Classic TIFF file strip by strip. | Check byte order, orientations 1–4, uncompressed, PackBits, and LZW data, horizontal differencing for 8-bit LZW, and alpha handling. |

For an open GIF file, `loadFd(file, Ex_IMM_GIF, true)` checks the logical screen dimensions, the first image rectangle, the active color table, and the minimum LZW code size. `loadFd(file, Ex_IMM_GIF)` also checks pixels and the data block terminator of the first image. The decoder skips plain text extensions before that image and the graphics control information for those extensions.

When the first frame covers only part of the logical screen and has a transparent index, the decoder leaves the area outside it transparent. Without a transparent index, it uses the global background color if valid and leaves the area transparent otherwise. Input from the start of the file through the end of the first image data and the output pixel buffer each have a 64 MiB limit. The decoder neither checks nor plays later frames.

`loadFd(file, Ex_IMM_TIFF, true)` checks the tags in the first image file directory (IFD) and the offset and length of each strip. The input file, the sum of strip lengths, and the 32-bit output buffer each have a 64 MiB limit. Each uncompressed source row is limited to 1 MiB. The first IFD can hold up to 1,024 entries, and the page can contain up to 65,536 strips.

`loadFd(file, Ex_IMM_TIFF)` reuses one row buffer during decompression. GIF and TIFF share the [LZW dictionary implementation](../../../libex2/extk/exim-lzw.h). Each decoder handles its own bit order and code width transitions. TIFF resets the dictionary per strip and reverses horizontal differencing per row for `Predictor=2`. See [supported formats](../../refdoc/en/api/ExImage.md#load) for color and channel layouts.

A metadata query may succeed even if the pixel data is truncated. Check the return value of the full load before drawing. An invalid format or a read failure leaves `ExImage` empty.

### 5.2. PNG export

`savePng(path)` creates a file or deletes existing content. `savePngFd(fd)` records the current location and leaves the file open. Do not restore the location after saving or cut the remaining data behind. The path string for Windows is received as UTF-8 and replaced with UTF-16 when opening the file.

PNG writes RGB and alpha independently. When saving, get `width × 4` byte per row and restore the pre-multiplied color C to `round(255 × C / A)` to pass in RGBA order. If A is 0, RGB is also written as 0. You cannot restore the original color information of the pixel and the metadata of the file. In addition to the 3,200 bytes required for a single line of 800 pixels, a compressed workspace of libpng is also required. PNG storage separates from repeating drawing of the main loop.

---
## 6. Timing operations on identical pixels

### 6.1. Test conditions

The [benchmark](../../../appdemo/tests/render_bench.cpp) invokes actual `appdemo` drawing callbacks on an 800 × 480 in-memory canvas. Timings exclude layout, event delivery, device output, file reads, and initialization. Draws per second therefore cannot predict the device's display refresh rate.

| Item | Conditions |
| --- | --- |
| Host | AMD Ryzen 7 5700G, WSL Linux x86-64, one thread pinned to logical CPU 8 |
| Build | GCC 13.3, C++17, `-O2`, fb0 Release, statically linked `libex2`, RTTI and exceptions enabled |
| Renderers | Cairo 1.18.0 with pixman 0.42.2, and the SSE2 path selected by EXGL's default `auto` mode |
| Repetitions | Warm up with 24 full-scene draws and 8 iterations per operation, then time 96 frames per operation. Repeat 27 times, alternating the order of the two builds. |
| Timing | Use `CLOCK_MONOTONIC_RAW`. Report p50 as the median of the run medians and p95 as the median of the 92nd sorted sample from each run. |
| Scope | `PROFILE=1` adds a mixed-alpha canvas. Timings for standalone compositing and transformations exclude background restoration. |
| Host load | WSL was idle. Other applications on Windows used approximately 11–14% of the CPU. |

![Time for direct compositing, surface compositing, per-pixel alpha combined with global opacity of 173/255, grayscale conversion, and scaling](img/09-05-image-timing.svg)

[Figure 09-05 · View original](img/09-05-image-timing.svg) · [All timings](../image/summary.csv) · [Build and input file identifiers](../image/conditions.txt)

### 6.2. Direct and surface compositing compared

`direct` and `surface` use identical source and destination backgrounds with global opacity fixed at 255. Source alpha ranges from 0 to 255 per pixel. In the [current benchmark](../../../appdemo/tests/render_bench.cpp), `direct` calls `exglBitmapBlit()` in `ExglBlitMode::Over` mode. `surface` sets the source surface on `AppGl` and calls `paint()`. The app configuration determines whether this calls `ExglCtx::paint()` or `cairo_paint()`.

| Operation | Cairo build p50 / p95 (µs) | EXGL build p50 / p95 (µs) |
| --- | ---: | ---: |
| Background copy `copy` | 33.4 / 47.7 | 32.3 / 39.5 |
| Direct compositing `direct` | 134.5 / 165.9 | 134.7 / 169.0 |
| Surface compositing `surface` | 153.7 / 198.6 | 160.4 / 212.7 |
| 75% opacity on an opaque source `over75` | 259.3 / 334.0 | 74.5 / 116.2 |
| 173/255 opacity on an opaque source `over173` | 258.7 / 346.8 | 171.2 / 258.6 |
| 173/255 opacity with per-pixel alpha `mixed173` | 247.1 / 303.9 | 189.2 / 249.6 |
| Grayscale conversion `gray` | 357.3 / 417.2 | 358.5 / 431.4 |
| Scale from 400 × 240 to 800 × 480 `zoom` | 227.8 / 311.3 | 229.6 / 349.7 |

In the EXGL build, the median for direct compositing was 25.7 µs lower than for surface compositing. The surface path includes setting up the drawing context and handling the damage region and origin. The difference alone cannot isolate the cost of each step. For the same `surface` operation, Cairo's median was 6.7 µs lower than EXGL's, and Cairo also had a lower p95. The medians ranked in that order in 26 of 27 runs.

A global alpha of 173 requires scaling all four source components first. For an opaque source, the destination multiplier is constant. With per-pixel alpha, the renderer calculates that multiplier from each pixel's adjusted alpha. EXGL uses [specialized integer arithmetic](../../../libex2/exgl/exglblend.h) for 75% opacity and for 128/255 opacity with an opaque source, so timings at those settings do not generalize to other opacities. Both builds use the same `ExImage` functions for grayscale conversion and scaling. Differences in the scaling timings do not imply different scaling algorithms.

### 6.3. Redrawing the scene

| Updated area | Cairo p50 / p95 (µs) | EXGL p50 / p95 (µs) | Ratio of medians (Cairo ÷ EXGL) |
| --- | ---: | ---: | ---: |
| Entire scene | 1,892.1 / 2,297.6 | 735.8 / 912.1 | 2.57 |
| One button | 62.8 / 90.6 | 23.9 / 26.2 | 2.63 |
| Title | 51.9 / 70.8 | 30.1 / 35.9 | 1.72 |
| Background copy and image compositing | 308.4 / 406.1 | 113.0 / 174.8 | 2.73 |

With EXGL, redrawing a single button reduced the median from 735.8 µs for the entire scene to 23.9 µs. First check whether every frame requires a full redraw. Both builds took nearly the same time to copy the background alone, so copy speed cannot explain the full difference.

### 6.4. Pixel verification and memory use

In the [output comparison](../image/alpha_pixels.csv), all four `direct` and `surface` results from the two builds matched byte for byte. The builds also matched for each of `over173`, `mixed173`, `gray`, and `zoom`. In the [full-scene comparison](../image/quality.csv), 69,811 of 384,000 pixels had different RGB values. At 4,209 pixels, at least one RGB component differed by more than 8. All alpha values matched, as did the 51,840 background-only pixels. When evaluating text and shapes, inspect the title and buttons separately as well as the overall average.

The [partial update test](../image/repair.csv) redraws the button, title, and moving widget on frame 4 in each build, then compares the result with a full redraw of frame 5. The maximum byte difference was 1 for Cairo and 0 for EXGL. This test checks how accurately each renderer updates its own previous frame.

| Item | Cairo build | EXGL build |
| --- | ---: | ---: |
| [Executable size](../image/size.csv) after `strip -s` (bytes) | 474,096 | 416,760 |
| Total font file size (bytes) | 10,794,248 | 31,557 |
| [RSS after warm-up](../image/memory.csv), median of 27 runs (KiB) | 18,492 | 12,832 |
| PSS after warm-up, median of 27 runs (KiB) | 14,253 | 9,551 |
| [Allocation calls during 64 full redraws](../image/alloc.csv) | 15,270 | 0 |
| Allocation calls during 64 direct composites | 0 | 0 |
| Allocation calls during 64 surface composites | 128 | 0 |

Executable sizes exclude shared library files. Font coverage also differs. Cairo uses four TTF files. EXGL uses three sizes of 102 code points selected by the [build tool](../../../appdemo/tools/exgl_bake.cpp). Recalculate font pack size when adding languages or sizes.

Compared with the 07:50 measurements on the same day, executable size after `strip -s` grew by 45,048 bytes for Cairo and 49,152 bytes for EXGL. Pixel comparisons, allocation counts, and font sizes were unchanged. The `libex2` callback and thread code also changed during that interval, so the size difference cannot be attributed to image processing alone.

Memory figures cover the entire process of a separate measurement program. RSS counts resident pages. PSS apportions shared pages across processes. The [allocation counter](../../../appdemo/tests/render_alloc.h) ran separately from the timing tests. A count of zero here makes no claim about allocations during initialization, PNG output, menu creation, or device output.

### 6.5. EXGL before and after optimizing premultiplied compositing

On January 2, 2027, we ran the `appdemo` [rendering benchmark](../../../appdemo/tests/render_bench.cpp) separately to measure the gradient and glyph optimizations in section 4.1. The baseline predates the uncommitted changes by two commits. The other two columns compare the same working tree before and after optimization. Full redraws took less time in all 24 rounds. Pixel hashes matched before and after optimization for all 480 frames across five scenes.

| Scene | Baseline (µs) | Before (µs) | After (µs) | Change from before |
| --- | ---: | ---: | ---: | ---: |
| Full scene | 1,079.32 | 1,491.10 | 1,044.99 | −29.9% |
| Button | 34.85 | 47.41 | 34.38 | −27.5% |
| Title | 35.66 | 43.21 | 34.79 | −19.5% |
| Animation | 21.93 | 24.16 | 21.12 | −12.6% |
| Background image | 120.78 | 115.02 | 116.47 | +1.3% |

We pinned the benchmark to logical CPU 8 in a Linux x86-64 virtual machine (VMware, Ryzen 7 5700G). All three builds used g++ 13.3.0, C++17, `-O2`, `CONF_CAIRO=n`, `CONF_X11=n`, `EXGL_SIMD=auto`, and the same image and font packs. On an 800 × 480 in-memory canvas, we warmed up with 24 full redraws and eight redraws per scene, then timed 96 redraws per scene. The table shows medians across 24 rounds, with each of the six possible execution orders appearing four times in shuffled order.

The 95th percentile for a full redraw fell from 1.963 ms to 1.390 ms. For the background image, the 95% interval from 5,000 paired bootstrap samples ranged from −3.7% to +4.6%. The interval includes zero, so the measurement shows no clear change. The test excludes display transfer time and frame rates on the target device.

---
## 7. Reproducing the tests and applying the results

Run these commands from `extk-1.2/` on a Linux x86-64 host. To reproduce the conditions in sections 6.1–6.4, enable RTTI and exception handling for both renderers and configure EXGL to read the original files instead of an image pack. Results can vary with the source revision. If CPU 8 is unavailable, choose a permitted CPU and record its number with the results.

```sh
out="$PWD/out/image-review"
make -j8 -C appdemo both CONF_X11=n RELEASE_BUILD=y OUTDIR="$out" CONF_RTTI=y CONF_EXCEPTIONS=y CONF_IMM_PACK=n CONF_IMM_PNG=y CONF_IMM_JPEG=y
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
PROFILE=1 CPU=8 ROUNDS=27 bash appdemo/tests/render_bench.sh "$out" "$out/results"
```

The [decoder tests](../../../appdemo/tests/image_decode.cpp) check file position restoration, truncated input, save failures, and pixel agreement between path and file-handle reads. The PNG save and reload test combines 256 alpha values with 256 color inputs and pads each row with extra columns. The [bitmap tests](../../../appdemo/tests/image_bitmap.cpp) cover out-of-bounds coordinates, invalid formats, rotation direction, and pixel selection during scaling. The truncated PNG and read-only file tests deliberately trigger libpng errors.

The source used for these measurements passed the image tests in both Cairo and EXGL builds on Linux, with the default settings and with RTTI and exceptions disabled. The EXGL renderer tests also passed with the default settings. ASan and UBSan reported no errors for `libex2` or either image test in the Linux Cairo build. On Visual Studio 2026 x64, an earlier revision linked Release `appdemo` and ran both image tests with RTTI and exceptions disabled. The measured revision has yet to be retested there. The timings above cover an in-memory canvas on x86-64. ARM NEON performance, display latency on the target board, and touch response require separate measurements.

[Development notes](README.md) · [Previous article](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [Next article](10_ExListenerList_Intrusive_List_Review.md)
