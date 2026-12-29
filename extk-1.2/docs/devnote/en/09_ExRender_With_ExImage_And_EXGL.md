# Bitmap design and rendering performance in ExImage and EXGL

[한국어](../09_ExRender_With_ExImage_And_EXGL.md)

[Development notes](README.md) · [Previous article · Testing ExRender quality and preparing a release](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [Next article · Intrusive lists and fixed pools in ExCallback](10_ExListenerList_Intrusive_List_Review.md) · [ExImage API](../../refdoc/en/api/ExImage.md) · [Benchmark code](../../../appdemo/tests/render_bench.cpp) · [Results](../image/summary.csv) · [Note 22 · Integrated design](22_Integrated_Design.md)

Remeasured on 2026-12-26 at 12:02 · Source at 11:58, revision `a4417c7` plus working tree changes in `extk-1.2/libex2/` and `extk-1.2/appdemo/` · WSL Linux x86-64 · GCC 13.3 · 800 × 480 in-memory canvas

Compositing a translucent icon onto a background once and redrawing a menu, title, and buttons have different bottlenecks. With the same image at the same position, we measured three operations separately. We timed direct compositing into a pixel array, drawing onto a surface, and rendering the scene with widget callbacks.

**Design findings**

- `ExImage::blitAlphaOver()` provides a simple way to apply per-pixel alpha to two buffers of equal size. In this test, both builds took a median of about 135 µs per 800 × 480 image. The output matched surface compositing with both renderers.
- Use `AppCr` to let the selected renderer apply the widget's damage region, origin, and global opacity. EXGL took about 39% of the time Cairo needed to draw the full scene. Some pixels differed in areas containing text and shapes.
- Allocate memory when initializing the image. Convert colors in place and use a separate buffer for scaling or rotation in 90-degree steps. Keep file I/O and PNG encoding outside the repeated drawing loop.

---
## 1. Which layer owns the pixels?

![ExImage loads a file and provides pixels for direct operations or drawing with either renderer.](img/09-01-image-path.svg)

[Figure 09-01 · View original](img/09-01-image-path.svg)

### 1.1. Roles of the image, canvas, and renderer

[ExImage](../../../libex2/extk/eximage.h) manages the pixel buffer, dimensions, format, stride, and surface. [ExCanvas](../../../libex2/extk/excanvas.cpp) uses its `ExImage` member `gc` as the drawing target. Shared widgets use [Exgl](../../../libex2/exgl/exglapi.cpp) to apply the canvas origin and damage region. The drawing callbacks in `appdemo` use [AppCr](../../../appcommon/appcr.h).

| Initialization | `bits` | `crs` | Use |
| --- | --- | --- | --- |
| `load(path, true)` or `loadFd(fd, format, true)` | None | None | Look up the size and calculate the output buffer. |
| `init(w, h, Ex_IMAGE_DIRECT_8888)` | Allocated, uninitialized | None | Write pixels directly or store a conversion result. |
| `load(path)` or `loadFd(fd, format)` | Decoded pixels | Yes | Use the image as a drawing source. |
| `ExCanvas::init(w, h)` | Owned by `gc` | Yes | Mix direct operations with surface drawing. |
| `init(w, h, type, buffer)` | Caller-owned | None | Bind writable pixels without clearing them. |
| `ExCanvas::init(w, h, buffer)` | Caller-owned | Yes | Keep the original surface and stride when resizing within the initial dimensions. |

In both app configurations, `crs` has type [`exgl_surface_t*`](../../../libex2/exgl/exgltypes.h). When the surface is ready, `crs` points to the image itself and [exglraster.cpp](../../../libex2/exgl/exglraster.cpp) draws into its pixel buffer. In an app built with Cairo, [AppCr::surface()](../../../appcommon/appcr.cpp) creates a separate Cairo image surface over the same borrowed pixels. Both paths avoid copying pixels. Buffer ownership and self-references explain why `ExImage` disables copy and move operations.

`clear()` releases the surface and any pixels owned by the image. For [`ExImage::Buffer`](../../refdoc/en/api/ExImage.md#init), the caller supplies a four-byte-aligned address, capacity in bytes, and a stride including padding. Use zero for the minimum stride. Keep the storage alive until the image is cleared or the canvas releases it. Use `fill(0)` to keep the buffer and make all pixels transparent.

Prepare [EXGL fonts](../../../libex2/exgl/exglfont.h) before starting the drawing threads. `exglLoadFonts(data, bytes)` validates and borrows a bitmap pack. Keep it unchanged until `exglFreeFonts()`. Check the labels with `exglHasGlyphs()` before entering the main loop. The [font test](../../../appdemo/tests/render_font.cpp) checks the pack and UTF-8 conversions with fixed buffers. This test does not cover allocations inside Cairo or the application.

### 1.2. Direct pixel access and surface operations

[eximage.cpp](../../../libex2/extk/eximage.cpp) checks calls and clears alpha classification before writing. [exglbitmap.h](../../../libex2/exgl/exglbitmap.h), `ExglSource` and `ExglBitmap` borrow addresses, sizes, and line spacing for a while. The pixel cannot be changed in the read-only view.

- Direct synthesis cuts the original and target boundaries together in [exglbitmap.cpp](../../../libex2/exgl/exglbitmap.cpp) and composites them in each row. The widget's origin and damage region are reflected by the caller.
- EXGL surface synthesis uses [exglblend.h](../../../libex2/exgl/exglblend.h)'s row operations, such as direct synthesis, after applying the drawing state, damage region, and source position in [exglraster.cpp](../../../libex2/exgl/exglraster.cpp). The half-pixel move also reads the neighbor pixel, so it handles both ends separately.
- Cairo surface synthesis is left to Cairo by [appcr.cpp](../../../appcommon/appcr.cpp). The direct operation of `ExImage` also uses common bitmap code in Cairo build. Thus, the two measurements of the direct operation result in the same implementation    on different executables.

End the `AppCr` drawing scope before accessing the pixels directly. EXGL writes synchronously. After modifying the pixels of an image with a non-null `crs`, call `dirtySurface()` to clear its cached alpha classification. If you keep a separate Cairo surface, follow [Cairo’s surface synchronization rules](https://www.cairographics.org/manual/cairo-cairo-surface-t.html). Call `cairo_surface_flush()` before direct access and `cairo_surface_mark_dirty()` after writing. Pass the `cairo_surface_t*` obtained with `get()` on the result of `AppCr::surface()`. Never pass `crs` to Cairo functions.

---
## 2. ExImage API and EXGL architecture

### 2.1. Class relationships

![ExCanvas owns ExImage, Exgl refers to canvas, and EXGL and direct operations are related to using the same row operations](img/09-02-image-classes.svg)

[Figure 09-02 · View original](img/09-02-image-classes.svg)

`ExCanvas` owns its `ExImage` member `gc`, which can own or borrow the pixel buffer. `Exgl` borrows the canvas and stores a local `ExglCtx`. You can read the rendered pixels from `canvas->gc.bits`.

The [EXGL API](../../../libex2/exgl/exglapi.h) uses `exgl_*`. The optional [application painter](../../../appcommon/appcr.h) uses Cairo types directly.

| Name | Cairo in the app | EXGL in libex2 |
| --- | --- | --- |
| `cairo_t` / `exgl_t` | Cairo drawing context | [ExglCtx](../../../libex2/exgl/exglctx.h) |
| `cairo_surface_t` / `exgl_surface_t` | Image surface of Cairo | `ExImage` |
| `cairo_pattern_t` / `exgl_pattern_t` | Cairo's pattern | `ExglGradient` |
| `cairo_font_face_t` / `exgl_font_face_t` | Cairo Font | `ExglFontFace` |
| Context lifetime | `AppCr` creates a Cairo context over the borrowed pixels and releases it on destruction. | `Exgl` owns a local `ExglCtx` for its drawing scope. |

Both app configurations use the same `libex2`. On an initialized canvas, `ExCanvas::cr` is an `exgl_t*` pointing to the canvas’s `ExglCtx`. The type of `ExImage::crs` is `exgl_surface_t*`. The `CONF_CAIRO=y` option selects the app’s `AppCr` implementation and leaves both pointer types unchanged.

In the default `appdemo` build (`CONF_CAIRO=n`), `AppCr` is an alias for `Exgl`. With `CONF_CAIRO=y`, the app compiles [appcr.cpp](../../../appcommon/appcr.cpp) and links Cairo. The app retains ownership of any custom backend attached to [ExCanvas::dc](../../refdoc/en/api/ExCanvas.md#dc). Read the current `gc.bits` and `gc.bpl` on each draw.

In the [canvas implementation](../../../libex2/extk/excanvas.cpp), `resize()` changes the logical size within the reserved width and height. Row padding does not count toward the reserved width. Resizing invalidates the alpha classification and sets `update` to the entire new area at the canvas origin. When `ensureSize()` replaces an owned buffer, it retains the `dc` binding. The [drawing test](../../../libex2/exux/tests/exgl/drawing.h) checks the stride of a borrowed buffer, pixels outside the drawing area, and the `dc` binding after buffer replacement.

### 2.2. ExImage API

In the table below, you can select a function that matches your application and check the signature and return value in [ExImage API](../../refdoc/en/api/ExImage.md).

| Purpose | Function | Factory Tour |
| --- | --- | --- |
| Initialization and cleanup | `create()`, `init()`, `clear()` | `create()` allocates the object and its pixels. `init()` allocates pixels or borrows a supplied buffer. Initialization fails if the object already has pixels or a surface. |
| File Input/Output | `load()`, `loadFd()`, `savePng()`, `savePngFd()` | Read and save BMP, JPEG, PNG as PNG. Assigns memory, so excludes iterative drawing. |
| The Pixel Approach | `getPixel()`, `setPixel()` | The coordinates are checked and the saved values are returned as they are. |
| Fill | `fill()`, `fillBox()`, `fillBoxRgb()`, `fillBoxAlpha()`, `drawBox()` | `fill()` and `drawBox()` replace four components. `fillBoxRgb()` and `fillBoxAlpha()` change only the elements in the name. |
| Fill the inside out. | `fillBoxEx()`, `fillBoxRgbEx()`, `fillBoxAlphaEx()` | We use different values inside and outside the box. |
| Copying and Synthesis | `blit()`, `blitRgb()`, `blitAlpha()`, `blitAlphaOver()` | Cut boundaries without changing size. `blitAlpha()` moves only alpha and `blitAlphaOver()` composites. |
| In Place Conversion | `makeTrans()`, `makeGhost()`, `applyOpacity()`, `grayscale()`, `invert()`, `flip()` | Fix the same buffer. |
| Convert to Star Target | `scaleFrom()`, `rotateFrom()` | The caller writes to the destination prepared by `init()`. |
| Alpha Classification | `exglMarkReadOnly()` | Call the original once it won't change. Unlike the name, it also applies to the `blitAlphaOver()` in Cairo build. |

- Unlike the **`blitRgb()` and Alpha:** name, it is the same function as `blit()` and copies up to alpha.
- In the **Check for failure:** fill, the function with the exception of `fill()` and the copy/synthetic function have no return value. 32-bit or nothing. Copying and compositing are skipped when there are no overlapping areas or when the original and the object are the same image.
- If you pass a `nullptr` or an empty box to **Empty Box:** `fillBox()`, `fillBoxRgb()`, `fillBoxAlpha()`, or `drawBox()`, select the entire image. The function `Ex` handles the whole out of the box.
- Functions other than **Assignment:** preparation and file I/O do not assign heaps.

The direct operation is the structure in which `ExImage` creates a [ExglBitmap and ExglSource](../../../libex2/exgl/exglbitmap.h) view and passes it to `ExglBitmapOp`. `Exgl` is attached to the name, but is included in both builds.

Here's an example of two build synthesizing icons into canvas with the same code.

```cpp
#include <extk2.h>

bool drawIcon(ExCanvas& canvas, const ExImage& icon, int32 x, int32 y) {
    if (!canvas.gc.bits || !icon.bits) return false;
    if (icon.crs) icon.flushSurface();
    canvas.gc.flushSurface();
    canvas.gc.blitAlphaOver(x, y, icon.width, icon.height, &icon, 0, 0);
    canvas.gc.dirtySurface();
    return true;
}
```

### 2.3. EXGL and drawing order

EXGL rasterizes shapes on the CPU. The default build uses `exgl_*` and requires no Cairo library.

| File | Role | Build Included |
| --- | --- | --- |
| [exgltypes.h](../../../libex2/exgl/exgltypes.h) | Defines colors, coordinates, geometry, and drawing state. | EXGL |
| [exglapi.cpp](../../../libex2/exgl/exglapi.cpp) | Configures drawing sources and gradients and implements the `Exgl` C++ interface. | EXGL |
| [exglctx.cpp](../../../libex2/exgl/exglctx.cpp) | Manages surfaces, drawing state, coordinate transforms, and rectangular clips. | EXGL |
| [exglpath.cpp](../../../libex2/exgl/exglpath.cpp) | Converts lines, curves, and arcs into path vertices in device coordinates. | EXGL |
| [exglraster.cpp](../../../libex2/exgl/exglraster.cpp) | Fills shapes, strokes paths, and composites images and glyphs within the damage region. | EXGL |
| [exglfont.cpp](../../../libex2/exgl/exglfont.cpp) | Validate pre-made glyph packs and draw letters. | EXGL |
| [exregion.cpp](../../../libex2/extk/exregion.cpp) | Manages region operations and a fixed-size pool shared by both app configurations. | EXGL, Cairo |
| [exglpresent.cpp](../../../libex2/exgl/exglpresent.cpp) | Rotate the finished pixel in 90-degree increments to synthesize the output buffer. | EXGL |
| [exglbitmap.cpp](../../../libex2/exgl/exglbitmap.cpp) | Handles the direct operation of `ExImage`. | Common |
| [exglblend.h](../../../libex2/exgl/exglblend.h), [exglpixel.h](../../../libex2/exgl/exglpixel.h) | Line unit synthesis and pixel multiplication. Select NOON, SSE2, and C++ according to the target. | Common |

![EXGL's drawing order, which prepares the resource in the initialization and composites it into the damage box and passes it to the output buffer](img/09-03-exgl-draw-flow.svg)

[Figure 09-03 · View original](img/09-03-exgl-draw-flow.svg)

1. `Exgl` stores the target image, damage region, and origin in its `ExglCtx`. The damage region is borrowed as a pointer, so keep it until the drawing is finished.
2. `exgl_set_source_rgba()` and `exgl_set_source_surface()` only change the state. Pixels change when calling `exgl_paint()`, `exgl_fill_preserve()`, `exgl_stroke()` or `show_text()`.
3. `clipped()` cuts the grill range into canvas and each damage box. The boxes in `ExRegion` do not overlap with each other, so the translucent color is synthesized only once per pixel.
4. [LcdOut::onFlush()](../../../appdemo/src/lcdout.cpp) calls `window->render(painted)` to obtain the final update region, including newly exposed areas. In the EXGL build, `ExglPresenter::present()` converts `painted.extent` to output coordinates and transfers the pixels to fb0 or an XImage. If the region pool runs out of space, the app keeps the last complete frame.

With Cairo, `appdemo` borrows the same pixels via `AppCr::surface()` and applies rotation and clipping during output. On fb0, it swaps width and height when centering an image rotated by 90 or 270 degrees. On X11, it flushes the Cairo surface before `XPutImage()` reads the pixels.

It does not replace the entire Cairo, so check the following range before drawing a new screen.

| Feature | Support range of EXGL |
| --- | --- |
| Polygon fill | Up to 64 vertices across contours, winding or even-odd fill, and pixel-center sampling. |
| Stroke | Butt, round, or square caps and miter, round, or bevel joins. Curves use line segments. |
| Gradients | Linear gradients with up to eight stops. |
| Images | Translation, affine transforms, and opacity. The fast translation path interpolates horizontally and rounds vertically. |
| Operators | `EXGL_OPERATOR_CLEAR`, `EXGL_OPERATOR_SOURCE`, and `EXGL_OPERATOR_OVER`. |
| Text | Use only the letters and sizes in the glyph pack. Replace missing characters with question marks, the closest to the size. |

`exgl_save()` and `exgl_restore()` nest up to eight states. `exgl_clip()` accepts axis-aligned rectangles in device coordinates. Check `exgl_status()` for stack and clip errors.

---
## 3. Row stride, regions, and transformations

### 3.1. Why row stride is stored separately

![Example of skipping the reserved column from the original 3×2 and turning clockwise 90 degrees to 2×3](img/09-04-image-stride.svg)

[Figure 09-04 · View original](img/09-04-image-stride.svg)

In the left picture, the first pixel 4 of the second row is 20 bytes away from the start address. If you move only 12 bytes by multiplying the pixel size 4 by the width 3, you will read the booking column. The 32-bit pixel `(x, y)` is located at `bits + y × bpl + x × 4`. The unit of `bpl` is byte.

[ExCanvas::resize()](../../../libex2/extk/excanvas.cpp) changes the visible dimensions within the reserved width and height. To grow beyond those limits, `ensureSize()` can reallocate only a buffer that the canvas owns. For example, shrinking a 1,024×640 canvas to 800×480 preserves the 4,096-byte stride. The current `getBitsSize()` is `bpl × height`, or 1,966,080 bytes. The visible pixels occupy 1,536,000 bytes, and the original reservation is 2,621,440 bytes. Use these distinct sizes to calculate the next row address and the memory budget.

### 3.2. Scaling, cropping, and rotation

`scaleFrom(src, &area)` moves the original region to the entire target, except for the right and bottom ends. If the region is outside the original range, it fails. If the area and the target size are the same, you can cut them with a copy of the row units. If the target is larger or smaller, select the nearest source pixel based on the pixel center.

If the width of the source area is S and the target width is D, the original column corresponding to the target column x is:

```text
sx = left + floor((2 × x + 1) × S / (2 × D))
```

If you increase 3 spaces by 5 spaces, columns 0, 0, 1, 2, and 2 will be selected from the left. The implementation accumulates the shares and the rest separately, not dividing them in the inner loop every time. As you shrink, you don't average multiple pixels, so the line or the small letter may disappear. Glyphs should be prepared in advance to the required size.

`rotateFrom(src, 90)` moves the original column to the destination row. Images with different widths and widths alternate between two lengths to prepare the subject. Handles negative angles and 90 degree multiples over 360 degrees. Use `flip(true, true)` to rotate the image 180 degrees in place. If you separate the source and the target from the zoom and rotation, you can avoid overwriting the previously unread pixel and avoid temporary image allocation.

---
## 4. Color and alpha processing order

### 4.1. Premultiplied ARGB32

From the top 8 bits of the constant value, like [Cairo ARGB32](https://www.cairographics.org/manual/cairo-Image-Surfaces.html), it contains alpha, red, green, and blue. RGB is already multiplying by alpha. Translucent red is stored as `0x80800000`. `setPixel()` and `getPixel()` return this value as is.

The multiplication of [exglpixel.h](../../../libex2/exgl/exglpixel.h) divides each component by 255 and rounds it. When you apply the full opaque k to the original S and draw it over the target D, you take the following two steps. The formula applies to each of the four components, including the alpha.

```text
P = round(S × k / 255)
result = min(255, P + round(D × (255 − alpha of P) / 255))
```

For example, if you draw translucent red `0x80800000` on opaque blue `0xff0000ff` with a total opaque of 255, it becomes `0xff80007f`. If you change the original to `applyOpacity(128)` once, the red and alpha will be 64, respectively. If you draw the result back on the same blue, you get `0xff4000bf`. Repeating `makeGhost()` on the same source for each frame makes the source itself increasingly transparent. To change the opaque diagram every frame, apply only at the point of drawing `cairo_paint_with_alpha()`.

### 4.2. Choosing a default operation

Compare the [Qt QImage](https://doc.qt.io/qt-6/qimage.html)'s pixel approach, area copy, size and direction conversion, storage and [SDL Surface](https://wiki.libsdl.org/SDL3/CategorySurface)'s color keys, flipping, and size conversion. Among the common features, we often chose the necessary operations from apps that use buffers directly. Qt and SDL do not add to build.

| Tasks | Selected API and Handling Rules |
| --- | --- |
| One Pixel Check and Replace | `getPixel()` and `setPixel()` check the range. Preserves the output variable on read failure. |
| Full Replacement to Alpha | `fill()` replaces your components. The existing `fillBox()` combines the input alpha with the existing alpha as a bit OR. |
| Color Key | `makeTrans()` compares RGB keys with alpha of each pixel. Black can also be specified as a key. If alpha is small, different colors can be rounded to the same value. |
| Opaque | `makeGhost()` is defined as `applyOpacity(128)`. It differs from the existing `fillBoxAlpha()`, which only changes alpha. |
| Grayscale and reversal | `grayscale()` uses the weights 77, 151, and 28 of the existing `ExGrayValue()`. `invert()` retains alpha A and replaces each component C with `max(A − C, 0)`. |
| Left and upper flips | `flip()` only exchanges rows with visible pixels and preserves extra heat. |
| Cut/size change/rotation | `scaleFrom()` and `rotateFrom()` are written to the target prepared by the caller. Arbitrary angles and interpolation filters were excluded from the support range. |

`exglMarkReadOnly()` scans the initialized source once and classifies it as either fully transparent, opaque, or binary alpha. If the overall opaque degree is 255, skip the transparent source, copy the opaque source, and copy only the pixels that are visible in the binary alpha. If the intermediate alpha is mixed, use normal synthesis. This category does not apply to buffers that continue to use raw pointers.

---
## 5. File ownership and initialization costs

### 5.1. Paths and open files

[load() and loadFd()](../../../libex2/extk/eximage.cpp) use the same decoder for each format. The [default build](../../../libex2/exgl.mk) sets `CONF_IMAGE_BMP`, `CONF_IMAGE_PNG`, and `CONF_IMAGE_JPEG` to `y`. The EXGL build of `appdemo` uses an [image pack](../../../appdemo/EXGL.en.md) by default, independently of the decoder settings. Given a path, `load()` selects a format by extension, opens the file once, reads it, and closes it. Pass an [ExIoFd](../../../libex2/excu/excompat.h) and a format to `loadFd()`. It saves the current file position, reads from the start, and attempts to restore the position on both success and failure. Other threads must leave the file position unchanged. The function rejects nonseekable inputs such as pipes.

| Input | Selected Paths | What to check |
| --- | --- | --- |
| [BMP](../../../libex2/extk/exim-io-bmp.cpp) | Read in the direction of a row and extend it from the back of the same row. | 8-bit palette, 16·24·32-bit uncompressed input and row padding. |
| [JPEG](../../../libex2/extk/exim-io-jpg.cpp) | 4,096 bytes pass from input buffer to libjpeg. | Request a 1/2 magnification of the horizontal and vertical dimensions. Progressive format and truncated input are rejected. |
| [PNG](../../../libex2/extk/exim-io-png.cpp) | Expand the palette and transparency, then multiply the alpha once in the final buffer. | Do not mix background color beforehand. Interlaced input reuses the same output row. |

If the metadata lookup is successful, the rear pixel data may be cropped. Check the return value of the entire decoding again before actually drawing. If the format goes wrong or fails to read, `ExImage` returns to an empty state.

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

`direct` and `surface` use identical source and destination backgrounds with global opacity fixed at 255. Source alpha ranges from 0 to 255 per pixel. In the [current benchmark](../../../appdemo/tests/render_bench.cpp), `direct` calls `blitAlphaOver()`. `surface` sets the source surface on `AppCr` and calls `paint()`. The app configuration determines whether this calls `exgl_paint()` or `cairo_paint()`.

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

---
## 7. Reproducing the tests and applying the results

Run from `extk-1.2/` on a Linux x86-64 host. To meet the same conditions as at the time of measurement, both renderer turn on RTTI and exception handling, and set EXGL to read the original file instead of the image pack. Running with the current source may result in code changes. If you can't write CPU 8, select the number allowed in the current environment and record the results together.

```sh
out="$PWD/out/image-review"
make -j8 -C appdemo both CONF_X11=n RELEASE_BUILD=y OUTDIR="$out" CONF_RTTI=y CONF_EXCEPTIONS=y CONF_IMAGE_PACK=n CONF_IMAGE_PNG=y CONF_IMAGE_JPEG=y
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
PROFILE=1 CPU=8 ROUNDS=27 bash appdemo/tests/render_bench.sh "$out" "$out/results"
```

The [decoder tests](../../../appdemo/tests/image_decode.cpp) check file position restoration, truncated input, save failures, and pixel agreement between path and file-handle reads. The PNG save and reload test combines 256 alpha values with 256 color inputs and pads each row with extra columns. The [bitmap tests](../../../appdemo/tests/image_bitmap.cpp) cover out-of-bounds coordinates, invalid formats, rotation direction, and pixel selection during scaling. The truncated PNG and read-only file tests deliberately trigger libpng errors.

The source used for these measurements passed the image tests in both Cairo and EXGL builds on Linux, with the default settings and with RTTI and exceptions disabled. The EXGL renderer tests also passed with the default settings. ASan and UBSan reported no errors for `libex2` or either image test in the Linux Cairo build. On Visual Studio 2026 x64, an earlier revision linked Release `appdemo` and ran both image tests with RTTI and exceptions disabled. The measured revision has yet to be retested there. The timings above cover an in-memory canvas on x86-64. ARM NEON performance, display latency on the target board, and touch response require separate measurements.

[Development notes](README.md) · [Previous article](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [Next article](10_ExListenerList_Intrusive_List_Review.md)
