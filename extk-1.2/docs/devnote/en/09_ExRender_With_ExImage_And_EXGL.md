# Bitmap design and rendering performance in ExImage and EXGL

[한국어](../09_ExRender_With_ExImage_And_EXGL.md)

[Development notes](README.md) · [Previous article · Testing ExRender quality and preparing a release](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [Next article · Intrusive lists and fixed pools in ExCallback](10_ExListenerList_Intrusive_List_Review.md) · [ExImage API](../../refdoc/en/api/ExImage.md) · [Benchmark code](../../../appdemo/tests/render_bench.cpp) · [Results](../image/summary.csv)

Remeasured on 2026-12-26 at 12:02 · Source at 11:58, revision `a4417c7` plus working tree changes in `extk-1.2/libex2/` and `extk-1.2/appdemo/` · WSL Linux x86-64 · GCC 13.3 · 800 × 480 in-memory canvas

Compositing a translucent icon onto a background once and redrawing a menu, title, and buttons have different bottlenecks. With the same image at the same position, we measured three operations separately. We timed direct compositing into a pixel array, drawing onto a surface, and rendering the scene with widget callbacks.

**Design findings**

- `ExImage::blitAlphaOver()` provides a simple way to apply per-pixel alpha to two buffers of equal size. In this test, both builds took a median of about 135 µs per 800 × 480 image. The output matched surface compositing with both renderers.
- Use `ExCairo` to let the selected renderer apply the widget's damage region, origin, and global opacity. EXGL took about 39% of the time Cairo needed to draw the full scene. Some pixels differed in areas containing text and shapes.
- Allocate memory when initializing the image. Convert colors in place and use a separate buffer for scaling or rotation in 90-degree steps. Keep file I/O and PNG encoding outside the repeated drawing loop.

---
## 1. Which layer owns the pixels?

![ExImage loads a file and provides pixels for direct operations or drawing with either renderer.](img/09-01-image-path.svg)

[Figure 09-01 · View original](img/09-01-image-path.svg)

### 1.1. Roles of the image, canvas, and renderer

[ExImage](../../../libex2/eximage.h) manages the pixel buffer and the size, format, line spacing and surface. [ExCanvas](../../../libex2/excanvas.cpp) uses a `ExImage` member named `gc` as the drawing target. The widget's callback creates a [ExCairo](../../../libex2/excairo.h) drawing context for this canvas and passes the origin and damage region.

| How to prepare | `bits` | `crs` | When Used |
| --- | --- | --- | --- |
| `load(path, true)` or `loadFd(fd, format, true)` | None | None | Look up the size and calculate the output buffer. |
| `init(w, h, Ex_IMAGE_DIRECT_8888)` | Assignment, initial value unknown | None | Use the pixel directly or get the conversion result. |
| `load(path)` or `loadFd(fd, format)` | Decoded Pixel | Yes | Use as drawing source. |
| `ExCanvas::init(w, h)` | The `gc` | Yes | Direct operations and surface drawing are used together. |

In Cairo build, it is the surface of the Cairo image where `crs` refers to the same memory. In EXGL build, `crs` points to the image itself and implements a drawing function that requires [exgl.cpp](../../../libex2/exgl.cpp). Neither method recopys the pixel array for the same surface size for a single image. The reason why `ExImage` is banned from copying and moving is also in this title and in its self-referencing.

`clear()` frees the surface and storage space. Use `fill(0)` to make all pixels transparent while keeping buffers. If the scene is gone, but the previous alpha remains, you can check this difference and `fillBox()`'s existing alpha processing rules first.

### 1.2. Direct pixel access and surface operations

[eximage.cpp](../../../libex2/eximage.cpp) checks calls and clears alpha classification before writing. [exglbitmap.h](../../../libex2/exglbitmap.h), `ExGlSource` and `ExGlBitmap` borrow addresses, sizes, and line spacing for a while. The pixel cannot be changed in the read-only view.

- Direct synthesis cuts the original and target boundaries together in [exglbitmap.cpp](../../../libex2/exglbitmap.cpp) and composites them in each row. The widget's origin and damage region are reflected by the caller.
- EXGL surface synthesis uses [exglblend.h](../../../libex2/exglblend.h)'s row operations, such as direct synthesis, after applying the drawing state, damage region, and source position in [exgl.cpp](../../../libex2/exgl.cpp). The half-pixel move also reads the neighbor pixel, so it handles both ends separately.
- Cairo surface synthesis is left to Cairo by [excairo.cpp](../../../libex2/excairo.cpp). The direct operation of `ExImage` also uses common bitmap code in Cairo build. Thus, the two measurements of the direct operation result in the same implementation    on different executables.

When mixing directly with the surface, it follows [Cairo's Surface Synchronization Rules](https://www.cairographics.org/manual/cairo-cairo-surface-t.html). If you have `crs`, call `cr_surface_flush()` before reading or writing it yourself. After writing, it is known as `cr_surface_mark_dirty()` or `cr_surface_mark_dirty_rectangle()`. EXGL records immediately and clears the existing alpha classification once notice of the change is received.

---
## 2. ExImage API and EXGL architecture

### 2.1. Class relationships

![ExCanvas owns ExImage, ExCairo refers to canvas, and EXGL and direct operations are related to using the same row operations](img/09-02-image-classes.svg)

[Figure 09-02 · View original](img/09-02-image-classes.svg)

The class that owns the pixel is one `ExImage`. `ExCanvas` directly includes `ExImage` as `gc`, and `ExCairo` only points to canvas. So you can read the results drawn in canvas right in `canvas->gc.bits`.

[excairo.h](../../../libex2/excairo.h) defines the `cr_*` type differently depending on the build. The widget's drawing code uses the same name in both builds.

| Name | Cairo Build | EXGL Build |
| --- | --- | --- |
| `cr_t` | Cairo drawing context | [ExGlContext](../../../libex2/exgl.h) |
| `cr_surface_t` | Image surface of Cairo | `ExImage` |
| `cr_pattern_t` | Cairo's pattern | `ExGlGradient` |
| `cr_font_face_t` | Cairo Font | `ExGlFontFace` |
| `ExCairo`'s drawing context | Stores the state of `canvas->cr` and restores it when it disappears. | Use `local` in the object and disappear together. |

Because types vary in size and members, apps and libraries must build with the same renderer settings.

### 2.2. ExImage API

In the table below, you can select a function that matches your application and check the signature and return value in [ExImage API](../../refdoc/en/api/ExImage.md).

| Purpose | Function | Factory Tour |
| --- | --- | --- |
| Ready and unpack | `create()`, `init()`, `clear()` | `create()` assigns objects and pixel buffers, and `init()` assigns pixel buffers. Calling `init()` again to an object that has already been prepared will fail. |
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

The direct operation is the structure in which `ExImage` creates a [ExGlBitmap and ExGlSource](../../../libex2/exglbitmap.h) view and passes it to `ExGlBitmapOp`. `ExGl` is attached to the name, but is included in both builds.

Here's an example of two build synthesizing icons into canvas with the same code.

```cpp
#include <ex2.h>

bool drawIcon(ExCanvas& canvas, const ExImage& icon, int32 x, int32 y) {
    if (!canvas.gc.bits || !icon.bits) return false;
    if (icon.crs) cr_surface_flush(icon.crs);
    cr_surface_flush(canvas.gc.crs);
    canvas.gc.blitAlphaOver(x, y, icon.width, icon.height, &icon, 0, 0);
    cr_surface_mark_dirty(canvas.gc.crs);
    return true;
}
```

### 2.3. EXGL and drawing order

EXGL is a renderer that implements the functions required for `appdemo` as the CPU among `cr_*` functions. GL is in the name but does not use OpenGL or GPU. If you build with `RENDERER=exgl`, `EX_RENDER_EXGL` is defined and the following files enter instead of [excairo.cpp](../../../libex2/excairo.cpp):

| File | Role | Build Included |
| --- | --- | --- |
| [exgl.cpp](../../../libex2/exgl.cpp) | Implements the `cr_*` function and the `ExCairo` drawing function. | EXGL |
| [exglfont.cpp](../../../libex2/exglfont.cpp) | Validate pre-made glyph packs and draw letters. | EXGL |
| [exglregion.cpp](../../../libex2/exglregion.cpp) | Keep multiple rectangles of `ExRegion` in a fixed storage. | EXGL |
| [exglpresent.cpp](../../../libex2/exglpresent.cpp) | Rotate the finished pixel in 90-degree increments to synthesize the output buffer. | EXGL |
| [exglbitmap.cpp](../../../libex2/exglbitmap.cpp) | Handles the direct operation of `ExImage`. | Common |
| [exglblend.h](../../../libex2/exglblend.h), [exglpixel.h](../../../libex2/exglpixel.h) | Line unit synthesis and pixel multiplication. Select NOON, SSE2, and C++ according to the target. | Common |

![EXGL's drawing order, which prepares the resource in the initialization and composites it into the damage box and passes it to the output buffer](img/09-03-exgl-draw-flow.svg)

[Figure 09-03 · View original](img/09-03-exgl-draw-flow.svg)

1. When you create a `ExCairo`, the target image, damage region, and origin are recorded in `ExGlContext`. The damage region is borrowed as a pointer, so keep it until the drawing is finished.
2. `cr_set_source_rgba()` and `cr_set_source_surface()` only change the state. Pixels change when calling `cr_paint()`, `cr_fill_preserve()`, `cr_stroke()` or `show_text()`.
3. `clipped()` cuts the grill range into canvas and each damage box. The boxes in `ExRegion` do not overlap with each other, so the translucent color is synthesized only once per pixel.
4. The app moves the area changed to `ExGlPresenter` to fb0 or XImage. This step is in [LcdOut::onFlush()](../../../appdemo/src/lcdout.cpp).

It does not replace the entire Cairo, so check the following range before drawing a new screen.

| Feature | Support range of EXGL |
| --- | --- |
| Polygon Fill | Up to 16 convex polygons. Do not apply antialiasing on the edges. |
| Line | I just miss the line. Ignore end shapes, connection shapes, and antialiasing settings. |
| Gradient | Linear gradient of two colors. |
| Image | Supports parallel movement and full opaque diagrams. Move horizontally and round vertically to an integer. |
| Synthetic Operators | All non-`CR_OPERATOR_CLEAR` values are treated as generic synthesis. |
| Text | Use only the letters and sizes in the glyph pack. Replace missing characters with question marks, the closest to the size. |

Functions that are not implemented, such as `cr_save()` or `cr_clip()`, are not declared in EXGL build, so they appear to be compilation errors. On the other hand, settings that are ignored or altered in the table draw different results without error. You can see the font pack generation and `EXGL_SIMD` settings in [EXGL Build](../../../appdemo/EXGL.en.md).

---
## 3. Row stride, regions, and transformations

### 3.1. Why row stride is stored separately

![Example of skipping the reserved column from the original 3×2 and turning clockwise 90 degrees to 2×3](img/09-04-image-stride.svg)

[Figure 09-04 · View original](img/09-04-image-stride.svg)

In the left picture, the first pixel 4 of the second row is 20 bytes away from the start address. If you move only 12 bytes by multiplying the pixel size 4 by the width 3, you will read the booking column. The 32-bit pixel `(x, y)` is located at `bits + y × bpl + x × 4`. The unit of `bpl` is byte.

[EXGL canvas resize()](../../../libex2/excanvas.cpp) changes the size seen within the width and height first obtained. For example, if you prepare at 1,024×640 and reduce to 800×480, the row spacing will remain at 4,096 bytes. `getBitsSize()` is currently 1,966,080 bytes since `bpl × height`. The visible pixel size is 1,536,000 bytes and the original reserved size is 2,621,440 bytes. You need to separate the three values to calculate exactly the starting position and memory budget of the next row.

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

The multiplication of [exglpixel.h](../../../libex2/exglpixel.h) divides each component by 255 and rounds it. When you apply the full opaque k to the original S and draw it over the target D, you take the following two steps. The formula applies to each of the four components, including the alpha.

```text
P = round(S × k / 255)
result = min(255, P + round(D × (255 − alpha of P) / 255))
```

For example, if you draw translucent red `0x80800000` on opaque blue `0xff0000ff` with a total opaque of 255, it becomes `0xff80007f`. If you change the original to `applyOpacity(128)` once, the red and alpha will be 64, respectively. If you draw the result back on the same blue, you get `0xff4000bf`. Repeating `makeGhost()` on the same source for each frame makes the source itself increasingly transparent. To change the opaque diagram every frame, apply only at the point of drawing `cr_paint_with_alpha()`.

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

[load() and loadFd()](../../../libex2/eximage.cpp) uses the same decoder for each format. This section covers the cases in which we have built to support both BMP, PNG, and JPEG. EXGL The default configuration uses [Image Pack](../../../appdemo/EXGL.en.md) and excludes PNG and JPEG decoders. If you pass a path, select the format as an extension, open it once, read it, and close it. `loadFd()` passes the format with [ExIoFd](../../../libex2/excompat.h). Saves the current location of the file and attempts to restore both success and failure after reading from the beginning. You should not change the same file location in another thread. Rejects input that cannot be positioned like a pipe.

| Input | Selected Paths | What to check |
| --- | --- | --- |
| [BMP](../../../libex2/exim-io-bmp.cpp) | Read in the direction of a row and extend it from the back of the same row. | 8-bit palette, 16·24·32-bit uncompressed input and row padding. |
| [JPEG](../../../libex2/exim-io-jpg.cpp) | 4,096 bytes pass from input buffer to libjpeg. | Request a 1/2 magnification of the horizontal and vertical dimensions. Progressive format and truncated input are rejected. |
| [PNG](../../../libex2/exim-io-png.cpp) | Expand the palette and transparency, then multiply the alpha once in the final buffer. | Do not mix background color beforehand. Interlaced input reuses the same output row. |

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

`direct` and `surface` use identical source and destination backgrounds with global opacity fixed at 255. Source alpha ranges from 0 to 255 per pixel. `direct` calls `blitAlphaOver()`. `surface` sets up an `ExCairo` context and source surface, then calls `cr_paint()`.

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

A global alpha of 173 requires scaling all four source components first. For an opaque source, the destination multiplier is constant. With per-pixel alpha, the renderer calculates that multiplier from each pixel's adjusted alpha. EXGL uses [specialized integer arithmetic](../../../libex2/exglblend.h) for 75% opacity and for 128/255 opacity with an opaque source, so timings at those settings do not generalize to other opacities. Both builds use the same `ExImage` functions for grayscale conversion and scaling. Differences in the scaling timings do not imply different scaling algorithms.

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
make -j8 appdemo CONF_X11=n RELEASE_BUILD=y OUTDIR="$out" RENDERER=both CONF_RTTI=y CONF_EXCEPTIONS=y CONF_IMAGE_PACK=n CONF_IMAGE_PNG=y CONF_IMAGE_JPEG=y
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
PROFILE=1 CPU=8 ROUNDS=27 bash appdemo/tests/render_bench.sh "$out" "$out/results"
```

The [decoder tests](../../../appdemo/tests/image_decode.cpp) check file position restoration, truncated input, save failures, and pixel agreement between path and file-handle reads. The PNG save and reload test combines 256 alpha values with 256 color inputs and pads each row with extra columns. The [bitmap tests](../../../appdemo/tests/image_bitmap.cpp) cover out-of-bounds coordinates, invalid formats, rotation direction, and pixel selection during scaling. The truncated PNG and read-only file tests deliberately trigger libpng errors.

The source used for these measurements passed the image tests in both Cairo and EXGL builds on Linux, with the default settings and with RTTI and exceptions disabled. The EXGL renderer tests also passed with the default settings. ASan and UBSan reported no errors for `libex2` or either image test in the Linux Cairo build. On Visual Studio 2026 x64, an earlier revision linked Release `appdemo` and ran both image tests with RTTI and exceptions disabled. The measured revision has yet to be retested there. The timings above cover an in-memory canvas on x86-64. ARM NEON performance, display latency on the target board, and touch response require separate measurements.

[Development notes](README.md) · [Previous article](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [Next article](10_ExListenerList_Intrusive_List_Review.md)
