# Choosing a CPU renderer for appdemo

[한국어](EXGL.md)

Both `make appdemo` on Linux and the appdemo project in Visual Studio use EXGL by default.
On Linux, set `RENDERER=cairo` to build only Cairo or `RENDERER=both` to build both renderers.
In Visual Studio 2022 and 2026, pass `/p:RENDERER=cairo` to MSBuild to switch to Cairo.
EXGL draws ARGB32 pixels directly on the CPU and requires no OpenGL context.
Both configurations share the same [bitmap operations](../libex2/exglbitmap.cpp).

## Building and running

On x86-64 Linux, build the `appdemo` target from `extk-1.2/`.
EXGL adds `_exgl` to the names of the library, object directory, and executable.
You can keep both configurations in the same output directory.
Use the same options for the application and the library because the renderer affects some APIs and
data layouts.
When compiling EXGL directly, define `-DEX_RENDER_EXGL`.

```bash
out="$PWD/out/rel"
for mode in n y; do
    make -j6 appdemo RELEASE_BUILD=y CONF_X11="$mode" OUTDIR="$out" \
        RENDERER=both CONF_IMAGE_PNG=y CONF_IMAGE_JPEG=y
done
# X11, x86-64
(cd appdemo && "$out/appdemo_x11_x64_exgl_a.bin")
```

These commands enable both renderers and the PNG and JPEG decoders for comparison.
`CONF_X11=n` builds for the framebuffer.
Displaying the result requires a physical fb0 device.
For shared linking, set `LINK_LIBEX2_AR=n` and configure the device's library search path.

## Defaults and deployment

On Linux, `make appdemo CONF_X11=y` in `extk-1.2/` builds only EXGL.
The build host needs a C++17 compiler, pkg-config, FreeType, and libpng.
For cross-compilation, specify the host tools in `HOSTCXX` and `HOST_PKG_CONFIG`.
In Visual Studio, the `exgl_bake` project builds the generator with libraries from the repository.

| Option | EXGL default | Behavior |
| --- | --- | --- |
| `CONF_RTTI`, `CONF_EXCEPTIONS` | `n` | Both default to `y` with Cairo. |
| `CONF_IMAGE_PACK` | `y` | Converts BMP and PNG images to a single pixel pack on the build host. |
| `CONF_IMAGE_BMP` | `y` | Reads BMP files. You can disable this option when using a pack. |
| `CONF_IMAGE_PNG` | `n` | Reads and writes PNG files. Defaults to `y` when the pack is disabled. |
| `CONF_IMAGE_JPEG` | `n` | Reads JPEG files. |

With image packing disabled, appdemo needs the original BMP and PNG files and both decoders.
When you build with `CONF_IMAGE_PACK=n`, `make -C appdemo install` leaves the original images out.
Deploy `S01090.bmp` and `S01051.PNG` together in `res/img/` under the application's working
directory.
This configuration still requires the font pack.
Cairo enables all three decoders by default.
Pass EXGL options to Visual Studio in the form `/p:CONF_IMAGE_PNG=y`.

For the default EXGL build, deploy the `.fonts` and `.images` files next to the executable.
On Linux, remove `_a.bin` or `.bin` from the executable name and append each extension.
On Windows, keep `appdemo.exe`, `appdemo.fonts`, and `appdemo.images` together.
You can specify file paths with `EXGL_FONTS` and `EXGL_IMAGES`.
The default EXGL configuration reads the original TTF and background files only on the build host.

The [image generator](tools/exgl_images.cpp) premultiplies the color channels of both background
images by alpha and stores the pixels in ARGB32 format.
The [loader](../libex2/exglpack.cpp) checks sizes and checksums during initialization.
Initialization fails if a file is unreadable or a pack is invalid.

## Image compositing paths

Set `EXGL_SIMD` to select the [shared pixel operations](../libex2/exglblend.h) for both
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
Changing modes rebuilds the core's `exgl.o`.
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
  Leave images registered with `exglMarkReadOnly()` unchanged until `clear()`.
  Stop the drawing thread and release resources in `finiRes()`.
- `ExCanvas::init(maxWidth, maxHeight)` reserves storage.
  Subsequent `resize()` calls change only the logical size and preserve the pitch.
  The function returns `false` if the requested size exceeds the reservation.
  The application prepares the main display, the bottom panel's own canvas, the 360×240 backbuffer,
  and the output buffer in advance.
  On Linux, the `WndTest` timer example opens no window and creates no separate canvas with EXGL.
- EXGL implements the subset of `ExCairo` and `cr_*` functions used by the demo.
  It supports convex polygons with up to 16 vertices, two-color linear gradients, fixed grayscale
  line rendering, translation, and alpha compositing.
  Line corners and fractional glyph positions can differ from Cairo.
  EXGL interpolates images horizontally and rounds vertical movement to whole pixels.
  Paths and color tables use the call stack.
- `ExRegion` stores a single rectangle directly in the object.
  For multiple rectangles, it uses a fixed 60 KiB pool shared within the process.
  The pool contains 64 blocks of 12 slots, 16 blocks of 64 slots, and 8 blocks of 256 slots.
  Intermediate operations count toward this limit.
  If the limit is exceeded, EXGL logs a diagnostic and `exglRegionFailed()` continues to return
  `true`.
  The application keeps the last complete frame on screen until restart.
  For production use, verify the limit with the device's largest layout.
- The caller frees the heap array returned by `getRects()`.
  During drawing, iterate over `boxes` directly.
  Creating widgets, opening popups, calling external libraries, and processing general events can
  allocate memory separately.

## Verification

On x86-64 Linux, prepare the fb0 and X11 release builds above and run these commands from
`extk-1.2/`.
The first command checks every pixel in the background PNG with Cairo.
The second tests the same image decoders with EXGL.
Both configurations run the [bitmap checks](tests/image_bitmap.cpp) for stride, clipping, alpha, and
allocations.
Both tests verify PNG colors and transparency, BMP row order, and concurrent JPEG loading.
Expect one libpng read error when the test loads a deliberately truncated PNG.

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
    make -j6 appdemo CONF_X11=n RELEASE_BUILD=y RENDERER=exgl EXGL_SIMD="$mode" \
        CXX='g++ -fno-tree-vectorize' OUTDIR="$PWD/out/plain-$mode"
done
APPDEMO_BG_ALPHA=173 PROFILE=1 ROUNDS=12 \
    SCALAR_BUILD="$PWD/out/plain-scalar" PACKED_BUILD="$PWD/out/plain-packed" \
    bash appdemo/tests/render_bench.sh "$out" "$out/profile"
```

When running directly on AArch64 or ARMv7 Linux, also set `MACH=a64` or `MACH=arm`, respectively.
Use the fb0 static core library and application objects built on that device.
You can specify other EXGL build paths in `OLD_BUILD` and `PRIOR_BUILD`.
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
- `direct` uses `ExImage::blitAlphaOver()` and `surface` uses `cr_paint()` to composite the same
  image.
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
