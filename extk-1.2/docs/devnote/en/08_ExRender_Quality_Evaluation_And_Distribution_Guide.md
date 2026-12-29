# Testing ExRender quality and preparing a release

[한국어](../08_ExRender_Quality_Evaluation_And_Distribution_Guide.md)

[Development notes](README.md) · [Performance examples](03_ExRender_Performance_Guide.md) · [Change history by regression test](../../../libex2/exux/CHANGELOG.en.md) · [Next article · ExImage and EXGL](09_ExRender_With_ExImage_And_EXGL.md)

If a moving panel leaves a trail or a hidden widget's color reappears, check both **the final image and the update region**. Even a correct back buffer can leave stale pixels on screen if the device receives too small a region. Conversely, a requested rectangle can remain in the update region even when no pixels change color.

Revision `8eb306e` changed [occlusion calculations and compositing](../../../libex2/extk/exrender.cpp) and made the final update region available from [render(painted)](../../../libex2/extk/exwindow.cpp#L631). Check three outcomes separately.

1. **Is the image correct?** Compare the window canvas pixels with their expected colors, including the background, obscured children, and translucent edges.
2. **Does the output cover enough pixels?** Copy only the rectangles in `painted` onto the previous frame. The result must match the window canvas.
3. **Did the change reduce unnecessary work?** For the same image, compare content draws on dedicated canvases, composites onto the parent, and the total area of the output rectangles separately. Use the [troubleshooting guide](05_ExRender_Advanced_Guide.md#31-troubleshooting-by-symptom) to locate the cause of each symptom.

---
## 1. Comparing against a reference image

In the [rendering test](../../../libex2/exux/tests/render.cpp), `Scene::check()` calculates expected colors from widget positions and stacking order. It checks every pixel of the canvas against those colors and copies only the `painted` region into an array holding the previous frame. The updated array must also match the final canvas. Follow the coordinates in the [illustrated scene](04_ExRender_Visual_Analysis.md) and check the cases below.

| Change | Expected result | Where to look if the result differs |
| --- | --- | --- |
| Continuous rendering without changing | The first screen is maintained and the second `painted` is empty. | Check the [ExRender::render()](../../../libex2/extk/exrender.cpp)'s update region consumption and return time. |
| Back-to-back order of stacked panels | Moving the panel of `Scene` to the front, `painted` matches the 100 pixels of the mating `ExBox(11, 6, 21, 16)`. | Check out `toFront()` and `toBack()` in [ExWidget](../../../libex2/extk/exwidget.cpp) |
| Move, hide, and restore | The old position is restored. When the panel reappears, the child shows the color set while the panel was hidden. | Check [visibility and occlusion](07_ExRender_ShowHide_OpaqueCaching_Analysis.md). |
| Ordinary panel, private canvas, and nested private canvases | The same operation produces the expected colors in all three configurations. Moving a panel with a private canvas without changing its contents skips the internal redraw. | Compare the internal update region with the region composited onto the parent in the [OwnGC analysis](02_ExRender_OwnGC_Analysis.md). |
| Translucent border and opaque interior | Three times again, the border of the window coordinates (2, 2) is `0xff800000`, and the interior of 3, 3) is `0xff00ff00`. | Alpha processing of `testTranslucent()`, check `setOpaque(false)` and `setOpaqueRegion()`. |
| Reallocation of a dedicated canvas fails | If allocation fails while increasing the width from 20 to 22 pixels, `gc->cr` is `nullptr`. Remove the cause of the failure, call `damage()` on the panel, and render again to recover the 22-pixel-wide image and its contents. | See [testResizeRetry()](../../../libex2/exux/tests/render.cpp#L270) and [ExCanvas::ensureSize()](../../../libex2/extk/excanvas.cpp#L42). |

The [exercise()](../../../libex2/exux/tests/render.cpp#L203) inspects three configurations of direct drawing, panel-only use of canvas, and panel-only usage of canvas for both children and panels. After a fixed operation in each configuration, select the random seed 42 three times per frame to check for an additional 300 frames. For example, a behavior that changes the color of a child, moves or hides the parent, and then displays it again, may overlap in one frame.

### 1.1. Common pitfalls in partial updates

| Check | Expected result |
| --- | --- |
| [Separate update requests](../../../libex2/exux/tests/screen.cpp#L51) | Updating the clock and status bar returns two distinct rectangles. Rendering empties the `update` region of `ExWindow`. A second call with no changes should also leave `painted` empty. |
| [Requests outside the window](../../../libex2/exux/tests/screen.cpp#L61) | Pass one rectangle across the upper-left corner of an 800 × 480 `ExWindow` and another entirely to its right. Only `ExBox(0, 0, 6, 8)` should remain. Clipping to the window bounds must also work on frames that skip occlusion culling. |
| [Move without an explicit update request](../../../libex2/exux/tests/screen.cpp#L66) | Moving an 8 × 6 pixel child widget from (10, 20) to (300, 400) returns two rectangles, one for each position. There is no need to transfer the entire bounding box. |
| [Overlapping requests for nested canvas](../../../libex2/exux/tests/render.cpp#L363-L371) | Enroll two squares in the panel, empty only `update` of `ExWindow`, and then request the first square again. There are two left on the panel, and the first square needs to be re-entered in `ExWindow`. |

If the pixel check passes, but the update range is increased, compare the square count and the actual area, as in [An example of updating two fallen areas](06_ExRender_Performance_Code_Recommendations.md).

---
## 2. Host regression tests

Run from `extk-1.2/` on a Linux x86-64 host that does not have the SDK configured. The first two checks below use GNU Make, C++17 compiler, and the project's development library. The final scan should be `Xvfb`, `xvfb-run` and `xauth`.

```sh
(
    set -eu
    make -C libex2/exux CONF_X11=n test
    make -C libex2/exux CONF_X11=y test
    xvfb-run -a -s '-screen 0 480x320x24' make -C libex2/exux CONF_X11=y test-x11
)
```

- If the `test` of [Ordinary test](../../../libex2/exux/Makefile) succeeds, the `libex2 + libextk tests passed` will be output. Check the memory rendering results for both fb0 and X11 configurations. This step does not measure the time that the pixel is sent to the actual display.
- [X11 Window Test](../../../libex2/exux/tests/x11/fullscreen.cpp) checks for both opening a full screen from scratch and switching an existing window to a full screen. View display size, window position and properties, and the number of handles and creations when iterative requests are made. [Event Inspection](../../../libex2/exux/tests/x11/events.cpp#L130) again checks whether the drawing, moving, and size change notification is delivered to the target window. On the physical desktop, also check the settings that the window manager sent you.
- After a code change, look for matching tests in [connections and lifetimes](../../../libex2/exux/tests/connection.cpp), [focus](../../../libex2/exux/tests/focus.cpp), [input](../../../libex2/exux/tests/input.cpp), [coordinate transforms](../../../libex2/exux/tests/screen.cpp), and [frame delivery from a worker](../../../libex2/exux/tests/surface.cpp). The `ExSurface` tests also check that unfinished images stay hidden and that a handle from a destroyed widget cannot affect a new one.

### 2.1. Testing EGL compositing

With the EGL and OpenGL ES 3 development packages installed, run the [offscreen compositing test](../../../libex2/exux/tests/gles/composite.cpp) on the same host from the same working directory.

```sh
make -C libex2/exux CONF_X11=y test-gles
```

In the 96 × 64 pixel buffer, `gui_upload` counts the pixels actually transferred and `expected` gives the expected count. Frames 0 through 3 should transfer 6,144, 0, 684, and 0 pixels, respectively. The numerator of `wrong_gt1` counts pixels for which a channel differs from the reference by more than 1. It should be 0. This test uses an offscreen EGL buffer. Check presentation and frame synchronization separately on the target device.

### 2.2. Verification results

We ran these tests on December 21, 2026 using a working tree based on `36224a9` on `dev-test` with additional listener changes. The x86-64 Linux host used GCC 14.2.0, C++17, Cairo 1.18.4, and the default debug configuration.

| Environment | Results |
| --- | --- |
| fb0 and X11 in-memory canvases | Both configurations passed `libextk test`. The [test entry point](../../../libex2/exux/tests/test.cpp#L956) checks screen coordinates, rendering, and frame delivery from a worker thread in sequence. |
| [Movement example in note 04](04_ExRender_Visual_Analysis.md#4-reproducing-the-test-scene) | Both paths updated 219 pixels, of which 186 changed color. Direct drawing repainted the panel background once. The dedicated canvas skipped that draw. |
| [Partial update example in note 06](06_ExRender_Performance_Code_Recommendations.md#1-inspecting-the-update-region) | Two updated rectangles covered 24 pixels in total. Their bounding box covered 364 pixels. |
| Xvfb, 480 × 320, 24-bit | All full-screen and event tests passed. |
| EGL 1.5, OpenGL ES 3.2, Mesa 25.0.7 llvmpipe | The four frames uploaded 6,144, 0, 684, and 0 GUI pixels, respectively. Each frame reported `wrong_gt1=0/6144` and `max_diff=0`. |

The [upload function in the compositing test](../../../libex2/exux/tests/gles/composite.cpp#L87) sends each rectangle in `painted` separately. Only the 38 × 18 pixel badge changes in the third frame, so the upload covers 684 pixels. Even frames with zero GUI uploads change the background color and perform compositing. This EGL test used a software renderer. The next section covers separate checks for physical GPU transfer time, display and touch on the board, and Windows behavior.

---
## 3. Checking the app and target device

| Environment | Actions to verify | Leave a note |
| --- | --- | --- |
| [appdemo](../../refdoc/en/app/appdemo.md) | Move a panel with a private canvas so it overlaps other panels. | Record the display before and after moving the panel and the first position where a trail appears, if any. |
| [appdemo2](../../refdoc/en/app/appdemo2.md) | While the robot animation is running, switch to another page and back. Also check list view input and scrolling. | In the [animation code](../../../appdemo2/src/view/wgtpages.cpp), distinguish the prepared frames from the direct drawing path. |
| i.MX8 board | After rotating and flipping the display, tap the corners on the actual device. Check full-screen display and partial updates. | Record the SDK, display resolution, logical size, touch coordinates, and elapsed time including the display transfer. |
| Windows | Check the window resizing, typing, capture, command pipe and exit behavior. | Make a distinction between the actual Windows and Wine implementations. |

i.MX8 cross build should run in a separate shell on the Linux host. The following command will be executed on `extk-1.2/` if the SDK is installed at the specified location. If the build is successful, check the architecture and link of the library and app to move to the board.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n RELEASE_BUILD=y appdemo2
```

On Windows, use the MSYS2 MINGW64 shell that matches the [win32.mk](../../../appdemo2/win32.mk). Run on `extk-1.2/` with other `appdemo2` instances not using the command pipe.

```sh
make -C appdemo2 -f win32.mk test
```

---
## 4. Recording performance results

The [performance example](03_ExRender_Performance_Guide.md) distinguishes moves, color changes, moves after a color change, and frames with no changes. Even when the renderer skips drawing the contents, compositing the cached image and restoring the parent background take time. First verify that the inputs and final images match across runs.

| Item | Value to record |
| --- | --- |
| Environment | Change source revisions and commits, record CPU or board, OS, compiler, optimization options, Cairo version, fb0 or X11. |
| Scene | Enter the window and panel size, number of children, opaque range, change frequency and repeat order. |
| Cost | Record the warm-up period, sample count, p50 and p95 of `render(painted)` with units, draw and compositing counts, and extra image storage in bytes. |
| Output | Measure in-memory rendering and [presentation](../../../appdemo2/src/lcdout.cpp) separately. Record how you determined when the display transfer finished. |
| Verdict | distinguish between pixel differences and missing areas, improved scenes and slowed scenes, and devices you haven't seen yet. |

---
## 5. Checking release files and documentation

- The [build configuration](../../../mkcore/config.mk) defaults to `out/dbg/`. The `release` target and `RELEASE_BUILD=y` use `out/rel/`. If you set `OUTDIR`, check that directory. Apps linked statically with `libex2` end in `_a.bin`. With shared linking, `.bin` immediately follows the architecture. For example, the i.MX8 fb0 build of `appdemo2` produces `appdemo2_fb0_a64_a.bin` or `appdemo2_fb0_a64.bin`.
- If the layout of a public type changes, rebuild the libraries and apps with the same headers. Link static libraries in the order `libextk`, `libex2`, then system libraries. For shared linking, verify that the runtime can locate the libraries.
- Compare the resource and executable paths in the [app manuals](../../refdoc/en/app/README.md) with the deployment layout. Keep the standard copyright notice and the appropriate SPDX identifier (`MPL-2.0` for libraries and the builder, `MIT` for examples and generated templates) in project C/C++ source and header files. Preserve third-party notices.
- From the [shared index](../../refdoc/README.en.md), switch between the [Korean](../../refdoc/ko/api/ClassHierarchy.md) and [English](../../refdoc/en/api/ClassHierarchy.md) pages. When moving documents, preserve relative paths to each document's `img/` directory and source files. When publishing only a subset, adjust links to omitted files for the published location.
- Record implemented behavior in the [change history](../../refdoc/libextk.en.md) and repeatable steps and outstanding checks in the [implementation notes](../../../libex2/exux/workmemo.en.md). Mark untested environments as unverified.
