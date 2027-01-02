# Choosing a CPU renderer for appdemo

[한국어](EXGL.md)

Both `make appdemo` on Linux and the appdemo project in Visual Studio use EXGL by default.
On Linux, run `make appdemo CONF_CAIRO=n` for EXGL or `make appdemo CONF_CAIRO=y` for Cairo
from `extk-1.2/`.
To build both configurations in sequence, run `make -C appdemo both`.
Run `make -C appdemo both install` to install both builds.
Run `make -C appdemo both clean` to remove their output files.
MSBuild in Visual Studio 2022 and 2026 also uses `CONF_CAIRO`.
Pass `/p:CONF_CAIRO=n` (the default) for EXGL or `/p:CONF_CAIRO=y` for Cairo.
EXGL draws ARGB32 pixels directly on the CPU and requires no OpenGL context.
Both configurations share the same [bitmap operations](../libex2/exgl/exglbitmap.cpp).

## Building and running

On x86-64 Linux, build both configurations from `extk-1.2/`.
The EXGL app uses `_exgl` in its object directory and executable names.
Both configurations share one `libex2` in the same output directory.
In GNU Make, `CONF_CAIRO` selects the app drawing code and external libraries.
When compiling directly, omit `CONF_CAIRO` or use `-DCONF_CAIRO=0` for EXGL.
Use `-DCONF_CAIRO=1` for Cairo.

```bash
out="$PWD/out/rel"
for mode in n y; do
    make -j6 -C appdemo both RELEASE_BUILD=y CONF_X11="$mode" OUTDIR="$out" \
        CONF_IMM_PNG=y CONF_IMM_JPEG=y CONF_IMM_GIF=y CONF_IMM_TIFF=y
done
# X11, x86-64
(cd appdemo && "$out/appdemo_x11_x64_exgl_a.bin")
```

These commands enable both renderers and the PNG, JPEG, GIF, and TIFF decoders for comparison.
`CONF_X11=n` builds for the framebuffer.
Displaying the result requires a physical fb0 device.
For shared linking, set `LINK_LIBEX2_AR=n` and configure the device's library search path.

## Defaults and deployment

On Linux, `make appdemo CONF_X11=y` in `extk-1.2/` builds only EXGL.
The build host needs a C++17 compiler, pkg-config, FreeType, and libpng.
When the SDK sets `PKG_CONFIG_SYSROOT_DIR`, the pack generator uses the host's
`/usr/bin/pkg-config` without the SDK search paths.
To select the host tools explicitly, set `HOSTCXX` and `HOST_PKG_CONFIG`.
In Visual Studio, the `exgl_bake` project builds the generator with libraries from the repository.

| Option | EXGL default | Behavior |
| --- | --- | --- |
| `CONF_RTTI`, `CONF_EXCEPTIONS` | `y` | Use matching app and library settings. |
| `CONF_IMM_PACK` | `y` | Converts BMP and PNG images to a single pixel pack on the build host. |
| `CONF_IMM_BMP` | `y` | Reads BMP files. You can disable this option when using a pack. |
| `CONF_IMM_PNG` | `y` | Reads and writes PNG files. |
| `CONF_IMM_JPEG` | `y` | Reads JPEG files. |
| `CONF_IMM_GIF` | `y` | Reads only the first frame of a GIF87a or GIF89a file. |
| `CONF_IMM_TIFF` | `y` | Reads only the first page of a Classic TIFF file (`.tif` or `.tiff`). |

EXGL and Cairo builds let you select the [GIF](../libex2/extk/exim-io-gif.cpp) and
[TIFF](../libex2/extk/exim-io-tiff.cpp) decoders independently.
To omit a runtime decoder, use `CONF_IMM_GIF=n` or `CONF_IMM_TIFF=n` with GNU Make,
or `/p:CONF_IMM_GIF=n` or `/p:CONF_IMM_TIFF=n` with MSBuild.
The host tool `exgl_bake` can pack the first GIF frame and the first TIFF page in `XGI1`
regardless of these settings.
The default pack uses the two BMP and PNG backgrounds.

With `CONF_CAIRO=y`, appdemo reads the original BMP and PNG files and needs both decoders.
On Linux, run `make -C appdemo install CONF_CAIRO=y` from `extk-1.2/` to copy four fonts to
`res/font/` and `S01090.bmp` and `S01051.PNG` to `res/img/` under the installation directory.

EXGL also needs both files and decoders when image packing is disabled.
`make -C appdemo install CONF_CAIRO=n CONF_IMM_PACK=n` installs only the executable and font pack.
Deploy `S01090.bmp` and `S01051.PNG` together in `res/img/` under the application's working
directory.

Pass EXGL options to Visual Studio in the form `/p:CONF_IMM_PNG=y`.

For the default EXGL build, deploy the `.fonts` and `.images` files next to the executable.
On Linux, remove `_a.bin` or `.bin` from the executable name and append each extension.
On Windows, keep `appdemo.exe`, `appdemo.fonts`, and `appdemo.images` together.
Use `EXGL_FONTS` and `EXGL_IMAGES` to specify file paths.
The default EXGL configuration reads the original TTF and background files only on the build host.

The [image generator](tools/exgl_images.cpp) reads both backgrounds with `ExImage::load()`.
The pack stores those premultiplied ARGB32 pixels unchanged.
The [loader](../libex2/exgl/exglpack.cpp) checks sizes and checksums during initialization.
Initialization fails if a file is unreadable or a pack is invalid.

## Image compositing paths

For direct writes with the [bitmap functions](../libex2/exgl/exgl.h), convert a straight ARGB
color once with [`ExImage::premultiplyArgb()`](../docs/refdoc/en/api/ExImage.md#premultiplyargb).
Pass straight color components to `setSourceRgba()` and gradient stops.

[Gradients and glyphs](../libex2/exgl/exglraster.cpp) use `exglOverPremultiplied()` when
each source color channel is at most alpha.
The gradient table guarantees this property, and EXGL checks solid text colors once per mask.
For images whose alpha can change independently, EXGL caps each channel sum at 255.

Set `EXGL_SIMD` to select the [shared pixel operations](../libex2/exgl/exglblend.h) for both
configurations.
The setting leaves Cairo's own operations unchanged.

| Value | Selection rules |
|---|---|
| `auto` | Default. Selects NEON, SSE2, or plain C++ in that order, depending on the build target. |
| `scalar` | Excludes explicit SIMD code while allowing compiler auto-vectorization. |
| `packed` | Uses plain C++ to process two pixels in a 64-bit integer. On 32-bit targets, it uses `scalar`. |
| `neon` | Requires ARM NEON. The build stops with an error if the compiler options do not support it. |

Try `packed` on 64-bit targets where the compiler struggles to vectorize the code.
It reads two consecutive ARGB32 pixels as a 64-bit integer and multiplies and rounds each channel in
four 16-bit lanes.
If the source pixels have different alpha values, the operation calculates a separate destination
weight for each.
The existing paths still handle opaque sources at 75% and 128/255, full opacity at 255, and
horizontal interpolation.
No lookup table or extra image is needed.
`scalar` can be faster when auto-vectorization works well, so `auto` keeps the original selection
order.

EXGL does not detect CPU features at runtime.
On ARMv7 processors with NEON support, check the SDK's `-mfpu=neon` option and ABI.
On AArch64, check that the toolchain supports NEON.
Changing modes rebuilds the core's `exglraster.o` and `exglbitmap.o`.
All variants use the `_exgl` suffix, so use separate `OUTDIR` values to keep multiple builds.

- Images use ARGB32 with color channels premultiplied by alpha.
  Keep source and destination memory regions separate.
  Registering a read-only image checks once whether all pixels are opaque.
- For opaque sources, the 75% and 50% blending paths use 8-bit weights of 191 and 128 to reduce
  multiplication.
  A half-pixel shift weights adjacent samples by 128 and 127.
  Colors beyond either edge count as transparent, and each term rounds in the original order.
- Other alpha values and per-pixel alpha are also supported.
  Row operations update the existing buffer directly.
  They use no extra heap buffers, deferred initialization, or per-frame caches.

On Linux, start the application with `APPDEMO_BG_ALPHA=173` to draw `wgtBkgd` over the base
background image at 173/255 opacity.
`initRes()` reads the value once.
The default opacity is 75%.
If the value is not a decimal integer from 0 to 255, the application prints a diagnostic and uses
the default.
The moving backbuffer retains its 75% opacity.

```bash
(cd appdemo && APPDEMO_BG_ALPHA=173 "$out/appdemo_x11_x64_exgl_a.bin")
```

## Initialization and capacity

- At build time, `tools/exgl_bake.cpp` generates A8 bitmaps and glyph spacing data for NanumGothic
  at 12 px and NanumGothicBold at 16 and 18 px.
  The default set includes 95 printable ASCII characters and the seven Korean characters
  “세계로한글콜백”.
  Missing characters appear as question marks, and each font uses the closest available size.
- Check the licensing and notice requirements for fonts and images separately before deployment.
- To add characters to the font pack, use the generator built earlier for X11.

```bash
"$out/appdemo_x11_x64_exgl/tools/exgl_bake" appdemo/res "$out/custom.fonts" "설정 화면 확인 취소"
(cd appdemo && EXGL_FONTS="$out/custom.fonts" "$out/appdemo_x11_x64_exgl_a.bin")
```

- `initRes()` checks the packs and loads the images.
  If either step fails, the application exits before entering the main loop.
  Leave images registered with `ExImage::markReadOnly()` unchanged until `clear()`.
  Stop the drawing thread and release resources in `finiRes()`.
- `ExCanvas::init(maxWidth, maxHeight)` reserves storage.
  Subsequent `resize()` calls change only the logical size and preserve the pitch.
  The function returns `false` if the requested size exceeds the reservation.
  The application prepares the main display, the bottom panel's own canvas, the 360×240 backbuffer,
  and the output buffer in advance.
  On Linux, the `WndTest` timer example opens no window and creates no separate canvas with EXGL.
-  The default `DemoGl` aliases `ExglCtx`.
  The `ExglCtx` API supports 64 vertices per path, multiple contours, winding and even-odd fills, and
  eight linear gradient stops.
  Save up to eight states.
  Clips accept axis-aligned rectangles.
  Line corners and fractional glyph positions can differ from Cairo.
  For overlapping segments in one `ExglCtx::stroke()` call, EXGL composites each pixel once with the
  highest coverage among the segments.
  For translated images, both `OVER` and `SOURCE` interpolate horizontally and round vertical
  movement to whole pixels.
  Paths, color tables, and the 256-pixel scratch buffer for strokes use the call stack.
- By default, `ExRegion` stores a single rectangle directly in the object.
  For multiple rectangles, it uses a fixed 60 KiB pool shared within the process.
  The pool contains 64 blocks of 12 slots, 16 blocks of 64 slots, and 8 blocks of 256 slots.
  Intermediate operations count toward this limit.
  If the limit is exceeded, EXGL logs a diagnostic and `ExRegion::poolFailed()` continues to return
  `true`.
  If the shared pool runs out during rendering, the app skips that frame.
  The next `render()` rebuilds visibility and repaints the screen.
  This diagnostic does not block output from other canvases.
  For production use, verify the limit with the device's largest layout.

### Caller-owned storage

By default, appdemo passes a font pack path to the loader in [initRes()](src/res.cpp).
Applications that already hold the pack in memory can call
[exglLoadFonts(data, bytes)](../libex2/exgl/exglfont.h) instead of loading the file.
The loader validates a pack of up to 4 MiB and reads the original data directly.
Only one pack can be active at a time.
Before starting drawing threads, call `exglHasGlyphs(text)` to check the required UTF-8 labels.
Keep the pack at the same address and unchanged until you stop the threads and call
`exglFreeFonts()`.

Pass the pixel address, total byte count, and stride in
[ExImage::Buffer](../docs/refdoc/en/api/ExImage.md#init) to
[ExCanvas::init(w, h, buffer)](../docs/refdoc/en/api/ExCanvas.md#init) to preserve existing pixels.
Align the address and stride to four bytes and reserve at least the stride times the height.
A stride of zero selects the minimum stride.
`resize()` accepts sizes within the reserved width and height.
Row padding does not increase the drawable width.
Keep the pixel address and stride stable until you call `deleteMemGC()` or destroy the canvas.
If the app attaches a drawing object to [ExCanvas::dc](../libex2/extk/excanvas.h), the app owns
the object and reads `fbo.bits` and `fbo.bpl` again on every draw.

Use [ExRegion::bindStorage()](../docs/refdoc/en/api/ExRegion.md#exregion) to attach
`ExRegion::Storage<N>` to an empty region.
Two arrays of `N` slots alternate between input and output.
Overflow empties that region and sets `overflowed()` to `true` without affecting the shared pool.
The [renderer](../libex2/extk/exrender.cpp) repaints the full extent if `canvas->update` overflows.
If fixed storage for `painted` overflows, the renderer sets the output region to the full frame.

- `getRects(out, capacity, required)` reports the required count and skips copying if space is
  insufficient.
  If you call `getRects(&boxes, &count)`, release the returned heap array after use.
- Call [bindNameBuffer()](../docs/refdoc/en/api/ExWidget.md#init) before initializing a widget.
  If the buffer is too small, `setName()` returns `false` and preserves the previous name.
- Creating widgets, opening popups, processing events, and calling Cairo or other external
  libraries can still allocate memory.

## Verification

On x86-64 Linux, prepare the fb0 and X11 release builds above and run these commands from
`extk-1.2/`.
The first command checks every pixel in the background PNG with Cairo.
The second tests the same image decoders with EXGL.
Both configurations run the [bitmap checks](tests/image_bitmap.cpp) for stride, clipping, alpha, and
allocations.
Both tests verify PNG colors and transparency, BMP row order, and concurrent JPEG loading.
The [GIF tests](tests/image_decode.cpp) check first-frame placement, transparency, interlacing,
truncated input, and file position restoration.
The TIFF tests check both byte orders, first-page selection, strip decompression, orientation,
and alpha handling.
Expect a libpng read error when the test loads a deliberately truncated PNG.
EXGL's [font test](tests/render_font.cpp) checks borrowed packs, glyphs, and fixed-buffer UTF-8
conversion.
The [GUI storage test](tests/gui_storage.cpp) checks full redraw after region overflow, callback
type collisions, and widget reclamation.

```bash
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
ROUNDS=11 CPU=8 bash appdemo/tests/render_bench.sh "$out" "$out/results"
bash appdemo/tests/render_audit.sh "$out"
(cd appdemo && EXGL_FONTS="$out/appdemo_x11_x64_exgl.fonts" \
    EXGL_IMAGES="$out/appdemo_x11_x64_exgl.images" "$out/audit-exgl")
```

Set `CPU` to a processor number to run on a specific CPU.
The comparison requires x86-64 Linux, glibc, Python 3, and GNU binutils.
The reference rendering test requires Cairo on the host.
`render_audit.sh` relinks the X11 executable.
After startup, send `halt` on standard input to print the allocation counts for `ExRender::render`.
The measurements exclude other main loop work and X11 transfers.

### Comparing compositing at arbitrary alpha values

Prepare the two fb0 release builds described above in `extk-1.2/` and add the following two
configurations.
This comparison disables GCC auto-vectorization for the two plain C++ paths.
The default EXGL and Cairo builds retain their optimization settings.
Use a fresh `OUTDIR` whenever you change compiler options.

```bash
for mode in scalar packed; do
    make -j6 appdemo CONF_X11=n RELEASE_BUILD=y CONF_CAIRO=n EXGL_SIMD="$mode" \
        CXX='g++ -fno-tree-vectorize' OUTDIR="$PWD/out/plain-$mode"
done
APPDEMO_BG_ALPHA=173 PROFILE=1 ROUNDS=12 \
    SCALAR_BUILD="$PWD/out/plain-scalar" PACKED_BUILD="$PWD/out/plain-packed" \
    bash appdemo/tests/render_bench.sh "$out" "$out/profile"
```

When running directly on AArch64 or ARMv7 Linux, also set `MACH=a64` or `MACH=arm`, respectively.
Use the fb0 static core library and application objects built on that device.
To include other EXGL builds, set `OLD_BUILD` and `PRIOR_BUILD` to their paths.
Use application builds with matching drivers, ABI, and background settings.

- `image` copies the background and then composites the widget.
  `copy` copies only the background.
  `APPDEMO_BG_ALPHA` applies to full-scene and widget rendering.
  The individual compositing tests below use their own weights.
- `over75` uses 75% opacity.
  `over37`, `over128`, `over173`, and `over229` use the number in the name divided by 255.
  `varying` changes the weight on each frame.
- `mixed` and `mixed173` apply 75% and 173/255 opacity, respectively, to a pregenerated image with
  per-pixel alpha.
  `scroll` shifts an opaque image horizontally by half a pixel and composites it at 75% opacity.
- `direct` composites the image with `exglBitmapBlit()` in `ExglBlitMode::Over` mode.
  `surface` composites the same image with `ExglCtx::paint()`.
  `gray` converts the entire background to grayscale, and `zoom` enlarges a 400×240 area to 800×480.
- Each individual compositing test restores the same background before timing starts.
  Timings exclude display transfers.
  One mixed-alpha image is for testing only, so compare memory use with the same `PROFILE` setting.
- `summary.csv` records the median and 95th percentile for each operation, and `alloc.csv` records
  allocation counts.
  `alpha_pixels.csv` records hashes for 173/255 compositing, direct and surface compositing,
  grayscale conversion, and scaling.
  All EXGL builds must produce byte-for-byte identical results for the full scene and both 173/255
  outputs.
