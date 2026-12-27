# Hands-on guide to the libex2 API

[한국어](../01_libex2_API_Reference.md)

[Development notes](README.md) · [libex2 hierarchy](../../refdoc/en/api/ClassHierarchy.md#libex2) · [Toolkit hierarchy](../../refdoc/en/api/ClassHierarchy.md#libextk) · [API reference by function](../../refdoc/en/api/README.md) · [Korean and English API indexes](../../refdoc/README.en.md)

[libex2](../../../libex2/) provides the widget tree, `ExWindow`, rendering, and the event loop. In the first example, activate a widget and check the color change on an in-memory canvas. Use the table to jump to the exercises, class declarations, and build instructions.

| Goal | Quick links |
| --- | --- |
| Test widgets without opening a window. | [Running with an in-memory canvas](#1-running-with-an-in-memory-canvas) · [Creating and destroying widgets](#2-creating-and-destroying-widgets) · [Callbacks and lifetimes](#6-callbacks-and-lifetimes) |
| Explore drawing and input handling. | [Coordinates and regions](#3-coordinates-and-regions) · [Rendering and display](#4-rendering-and-display) · [Colors and images](#5-colors-and-images) · [Messages, timers, and worker threads](#7-messages-timers-and-worker-threads) |
| Find public headers and declarations. | [Detailed API reference](#9-detailed-api-reference) · [Contents by section](#contents) · [Header layout](#91-header-layout) |
| Build a sample app. | [An app using only libex2](#9231-apps-that-only-use-libex2) · [An X11 toolkit app with PNG export](#9232-show-x11-window-with-toolkit-and-save-png) · [Build and run](#9233-build-and-run) |
| Diagnose runtime issues. | [Troubleshooting steps](#8-troubleshooting-steps) · [Pitfalls](#924-pitfalls) |

---
## 1. Running with an in-memory canvas

Give the green area focus and activate it. The area turns red. After you destroy the receiver, repeating the input leaves the area red and creates no new damage region. Reproducing these steps in memory shows how the **widget tree, listener lifetime, and update region** interact.

The project header contains only [ex2.h](../../../libex2/ex2.h). Give focus to a widget selectable with [ExFocusScope](../../../libex2/exfocus.h) and check the connection status with [ExLink](../../../libex2/exlink.h). Scans colors and coordinates in Cairo images without opening the window on the screen, such as [Regression tests](../../../libextk/tests/render.cpp).

| Step | Controls | Confirm Results |
| --- | --- | --- |
| 1 | Place the 48×24 pixels widget on the 160×96 pixels `ExWindow`. | The first frame (10, 12) is green. |
| 2 | I miss it again without change. | `painted.empty()` is correct. |
| 3 | Send `Ex_CbActivate` to `focus.activate(key)`. | The receiver changes `value` and calls `damage()`. Only the widget area turns red. |
| 4 | Destroy and reactivate the receiver. | The widget that received the focus remains, but the number of calls is kept at 1. |

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <ex2.h>
#include <cairo/cairo.h>
#include <cassert>
#include <cstdio>

struct Receiver : ExWidget {
    int count = 0;

    uint32 activate(ExWidget* sender, ExCbInfo*) {
        ++count;
        sender->value = 2;
        sender->damage();
        return Ex_Continue;
    }
};

void paint(void*, ExCanvas* target, const ExWgtRes* widget, const ExRegion* clip) {
    ExCairo cr(target, clip);
    cr_set_source_rgb(cr, widget->value == 2, widget->value == 1, 0);
    cr_paint(cr);
}

int main() {
    ExWindow window;
    window.init("example", 160, 96);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) {
        window.destroy();
        return 1;
    }
    window.drawFunc = ExDrawFunc(paint, static_cast<void*>(nullptr));
    window.setOpaque(true);

    ExWidget field;
    const ExRect area(10, 12, 48, 24);
    field.init(&window, "field", &area);
    field.drawFunc = ExDrawFunc(paint, static_cast<void*>(nullptr));
    field.value = 1;
    field.setOpaque(true);
    field.setFlags(Ex_Selectable);

    Receiver receiver;
    receiver.init(nullptr, "receiver");
    const auto link = field.link(&receiver, &Receiver::activate, Ex_CbActivate);
    ExFocusScope focus(window);
    focus.move(1);
    assert(window.getFocused() == &field && link.linked());

    const auto pixel = [&window](int x, int y) {
        const auto& gc = window.canvas->gc;
        cairo_surface_flush(gc.crs);
        return reinterpret_cast<const uint32*>(gc.bits + y * gc.bpl)[x];
    };
    ExRegion painted;
    window.render(painted);
    assert(painted.contain(10, 12));
    assert(pixel(10, 12) == ExARGB(255, 0, 255, 0));
    window.render(painted);
    assert(painted.empty());

    ExMsg key(window.getHwnd(), WM_KEYDOWN, VK_RETURN);
    focus.activate(key);
    window.render(painted);
    assert(receiver.count == 1 && painted == ExBox(area));
    assert(pixel(10, 12) == ExARGB(255, 255, 0, 0));
    assert(painted.contain(57, 35) && !painted.contain(58, 36));

    receiver.destroy();
    focus.activate(key);
    window.render(painted);
    assert(!link.linked() && receiver.count == 1 && painted.empty());
    std::printf("count=%d linked=%d empty=%d\n",
                receiver.count, link.linked(), painted.empty());
    window.destroy();
}
```

On the Linux x86-64 host, run the following command in `extk-1.2/`: Use the default debug path and fb0 configuration on a shell that has not enabled the SDK. In our example, we read the Cairo surface directly, so we specify `RENDERER=cairo`. With `pkg-config`, you should be able to find Cairo, JPEG, PNG, and FreeType development packages.

```sh
(
    set -eu
    make -C libex2/target-ar CONF_X11=n RENDERER=cairo all
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/01_libex2_API_Reference.md > "$work/field.cpp"
    g++ -std=c++17 -Wall -Ilibex2 $(pkg-config --cflags cairo) \
        "$work/field.cpp" out/dbg/libex2_fb0_x64.a \
        $(pkg-config --libs cairo libjpeg libpng freetype2) -pthread \
        -o "$work/field"
    "$work/field"
    rm "$work/field.cpp" "$work/field"
    rmdir "$work"
)
```

If successful, print out the `count=1 linked=0 empty=1`. `assert` examines pixels and regions, so do not define `NDEBUG` when compiling. To check the X11 configuration, use `CONF_X11=y`, `-DCONF_X11`, and `out/dbg/libex2_x11_x64.a` together and add `x11` to the link library.

This example creates a key message itself and calls `activate()`. In a real app, check the result of [dispatchKey()](../../refdoc/en/api/ExFocusScope.md#dispatchkey) when processing keys, and select a key for activation from among unprocessed keys in the app.

---
## 2. Creating and destroying widgets

It is derived from [ExObject](../../../libex2/exobject.h) in the order `ExWgtRes`, [ExWidget](../../refdoc/en/api/ExWidget.md) and [ExWindow](../../refdoc/en/api/ExWindow.md). `field` and `receiver` both provide the API for `ExWidget`, but in the example, the child of `ExWindow` is one `field`. The behavior of connecting the listener does not change the parent.

| Tasks | How to use and how to live |
| --- | --- |
| Put the widget on the stack. | Connect to `init(parent, name, &area)`. Call the parent or the widget's `destroy()` before the local object is out of range and remove it from the tree. |
| Create dynamically. | Objects created by `ExWidget::create()` are set to `Ex_FreeMemory`. do not release the destroyed object directly as [ExApp::collect()](../../../libex2/exapp.cpp) will recover it. |
| Change the child order. | Find both ends with `getChildHead()` and `getChildTail()` and change the overlap order with `toFront()` or `toBack()`. |
| Sets the display and input. | Switch the mark to `setVisible()` and allow selection to `setFlags(Ex_Selectable)`. [available()](../../refdoc/en/api/ExFocusScope.md#available) also checks hidden, `Ex_Ghost`, `Ex_Blocked`, and `Ex_Destroyed` paths to `ExWindow`. |
| Destroys the object. | [destroy()](../../refdoc/en/api/ExWidget.md#destroy) invalidates the lifetime token from the child and separates it from the parent. `onWidgetDestroyed()` and `Ex_CbDestroyed` notices to clean up the connection. |

In the example `window.canvas`, we specified a dedicated object that `ExWindow` owns. Since [The ExWgtRes Destroyer](../../../libex2/exwidget.cpp) deletes `canvas`, do not substitute the address of the local variable or substitute one pointer into two widgets together.

---
## 3. Coordinates and regions

The coordinates and sizes of [Geometric Type](../../../libex2/exgeomet.h) are `int32`. In the example, `field` is the direct child of `ExWindow` at the origin, so you can compare `ExBox(area)` directly to its update region.

| Type | Meaning of Value | Results in examples |
| --- | --- | --- |
| `ExPoint(x, y)`, `ExSize(w, h)` | Describe the location and size of each. | Position (10, 12), size is 48×24. |
| `ExRect(x, y, w, h)` | The widget's `area` is the parent-based location and size. | `ExRect(10, 12, 48, 24)`. |
| `ExBox(l, t, r, b)` | Excluding the right and bottom boundaries. | The last pixel of `ExBox(10, 12, 58, 36)` is (57, 35). |
| [ExRegion](../../../libex2/exregion.h) | Combine or subtract multiple squares to represent a discontinuous area. | A square can be compared to a `painted == ExBox(area)`. |

- If the parent is a panel at (20, 5), the upper left-hand corner of the same `field` is at `ExWindow` (30, 17). Send **Window Coordinates** to [damage(clip)](../../refdoc/en/api/ExWidget.md#damage). When the whole widget is changed, `damage()` without arguments is enough.
- `combine()` joins together, `intersect()` joins together and `subtract()` stores the difference in the current area. `contain(x, y)` returns the inclusion of points, and `contain(box)` returns the degree of overlap. An empty space between the separated areas can only be included in [External square](06_ExRender_Performance_Code_Recommendations.md).
- If you have rotation or reversal, convert the input pixel to `toLogical()` in [ExScreenTransform](../../refdoc/en/api/ExScreenTransform.md) and the output range to `toPhysical()` The dot is a pixel index and the squares are bounded, so use an overload for each type.

---
## 4. Rendering and display

[ExWindow::init()](../../refdoc/en/api/ExWindow.md#init) sets the logical size. In an app that uses a native window, register the filter to receive the generated message first, then call `showWindow()` or [showFullScreen()](../../refdoc/en/api/ExWindow.md#showfullscreen). The above memory practice omits this step and initializes canvas itself.

| Step | Checked Value |
| --- | --- |
| Change request | For details, use `damage()`, `setPos()`, `setSize()`, and `setArea()` for location and size. You can use it directly on the `area` to skip the calculation of the area required for changing the position. |
| Calculation of visible areas | [Culling4ST](../../../libex2/exrender.cpp) accumulates the opaque area of the widget in front of it. Apply `setOpaque(true)` only to the widget that fills the entire opaque. The partially covered range is set to the widget reference `setOpaqueRegion()`. |
| Drawing | `Drawing4ST` calls forward `drawFunc` from the back. When you apply a callback clip to `ExCairo cr(target, clip)`, `cr_paint()` only draws within that area. |
| Deliver Results | `window.render(painted)` updates the back buffer and writes the final area to `painted`. Pass `ExRegion`, which is separate from [Canvas](../../../libex2/excanvas.h)'s `update`. Check the [flush()](../../refdoc/en/api/ExWindow.md#flush) and `flushFunc` of the app for the actual display path. |

[ExRender](../../refdoc/en/api/ExRender.md)'s `render4MT()` is a compatible function that connects to `render()`. The widget callback runs in the GUI thread. When moving the content fixed panel, check the pixel to synthesize to the parent with `copyRgn` in [OwnGC](02_ExRender_OwnGC_Analysis.md). In worker thread, you can use [EtSurface](../../refdoc/en/api/EtSurface.md) to create the following images:

### 4.1. Requesting a full-screen update

The `bool showFullScreen(ulong type = 0UL, ...)` can be used for the first display and for switching existing windows. Check the return value and read the status of the request with `isFullScreen()`. To determine the actual display size, the backend handles the resizing and compares the windows and canvas together.

| Configuration | Reference size and verification method |
| --- | --- |
| fb0 | Use the logical size specified in `ExApp::smSize`. Retains the initialized logical size when unset. |
| X11 | Request based on root window size. You can check the window manager's asynchronous response in [Check Code](../../../libextk/tests/x11/fullscreen.cpp). |
| Windows | Fits to the entire area of the target monitor. Check the build and execution environment in [appdemo2 Manual](../../refdoc/en/app/appdemo2.md). |

---
## 5. Colors and images

Comes with color macro and `ExImage` in [eximage.h](../../../libex2/eximage.h). When checking a pixel, distinguish between channel order of integers, row spacing of memory, and alpha processing.

| Purpose | API and Caution to Check |
| --- | --- |
| Combine Channels | `ExRGB(255, 0, 0)` is `0x00ff0000`. Make opaque red in `ExRGBA(255, 0, 0, 255)` or `ExARGB(255, 255, 0, 0)`. |
| Channel Extraction and Conversion | It reads channels `ExAValue`, `ExRValue`, `ExGValue` and `ExBValue`. With `Ex8888to565` and `Ex565to8888`, the low bit and alpha information disappears. |
| translucent color | The channel combination macro does not multiply the RGB by alpha. When writing directly to the Cairo ARGB32 buffer, use the alpha multiplier. When drawing with Cairo, you can use `cr_set_source_rgba()`. |
| Read Image File | [load(path, true)](../../../libex2/eximage.cpp) is used for information inquiry. If you need a pixel, check the success of `load(path)` and `bits`. When you reload an existing image, the previous buffer may be turned off. |
| The buffer approach | `getBitsSize()` is `bpl × height` byte. Find a row in `bits + y * bpl` as an example. Call `cairo_surface_flush()` before reading the Cairo surface directly, write it yourself, and then let `cairo_surface_mark_dirty()` know. |
| Drawing and Copy | Fill the area with `fillBox()` and copy it to `blit()`. `clear()` disables the image resource, so use the Fill function when painting the screen in solid color. |

---
## 6. Callbacks and lifetimes

[link()](../../refdoc/en/api/ExWidget.md#link) returns `ExLink`, which represents the registered case. You can register the same event multiple times. The smaller the priority value, the earlier it is called, and in the same order the recently registered listener will be executed first.

- If the receiver is a widget, `link()` calls `lifetime()`. If you are a regular C++ object, put [ExLife](../../refdoc/en/api/ExLife.md) in the receiver and pass the [ExWeakLife](../../refdoc/en/api/ExWeakLife.md) from `weak()` to `link()`. Weak tokens do not extend the life of the object.
- To check the connection status with [linked()](../../refdoc/en/api/ExLink.md#linked) and cancel while the receiver is alive, call `unlink()`. If you drop the handle, the listener remains. Connect and disconnect in the owner's event loop.
- [invokeListener()](../../refdoc/en/api/ExWidget.md#invokelistener) is a synchronous call. `Ex_Continue` continues and `Ex_Remove` removes the current entry. `Ex_Break` stops the circuit, while `Ex_End` removes and stops. `Ex_Halt` requests the end of the watch if `exWatchDisp` is set.

---
## 7. Messages, timers, and worker threads

| Purpose | API and Execution Location |
| --- | --- |
| Message Configuration | `set()` in [ExMsg](../../refdoc/en/api/ExMsg.md) only replaces the target, message number, and two arguments. Call `clear()` first when dropping the previous coordinates and flags. |
| Notifications from other threads | After securing the target handle and the lifetime token in the GUI thread, the worker passes the completed value to [ExPostMessage()](../../refdoc/en/api/Global.md#expostmessage). Return value to fail. Manage the life of the data pointed by the pointer separately. |
| Queue Queue | [ExMsgFifo](../../refdoc/en/api/ExMsgFifo.md) is a queue of 256. Subtract the value from `getMessage(&copy)`. The message of the expired receiver skips and merges only when the conditions are correct, such as the destination and the input state. |
| Repeated Actions | Connect [ExTimer](../../refdoc/en/api/ExTimer.md) to `init()` or `initBound()` to [ExWatch](../../../libex2/exwatch.h). `start(100, 20)` requests 100 ms for the first standby and 20 ms for subsequent cycles. If the repetition value is 0, it is executed only once. |
| _Other Organiser | Check out [ExThread](../../../libex2/exthread.h)'s `create()`. After requesting an exit, the joinable worker can check the success of `join()` and then release the task data and the synchronization object. |
| Synchronization | Limit access to shared data with [ExMutex and ExAutoLock](../../../libex2/exevent.h). [ExEvent](../../refdoc/en/api/ExEvent.md) on Linux can accumulate and read signals after `init()`. |

---
## 8. Troubleshooting steps

| Symptom | First things first |
| --- | --- |
| The window opens, but there is no content. | Check the canvas initialization results, size, status of the `drawFunc`, ancestor widget, and the first `painted` region. |
| When activated, the color does not change. | `getFocused()`, `link.linked()`, `activate()`, and the receiver's `damage()` call. |
| There are still traces left after the move. | If you compare it to [Updated Region](04_ExRender_Visual_Analysis.md), you can see if the previous position is restored and whether [Opaque area](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) is wider than it actually is. |
| Callback is slow. | Measure content drawing, parent synthesis, additional memory and elapsed time separately with [Performance measurement examples](03_ExRender_Performance_Guide.md). |
| Access error when exiting. | Compare the destroying order of widgets, `Ex_FreeMemory`, scheduled timer, message, and worker exit with [Life Test](../../../libextk/tests/connection.cpp). |

When using buttons, layouts, and XML widgets, check the required header in [Toolkit class hierarchy](../../refdoc/en/api/ClassHierarchy.md#libextk). You can check the static linking order in [Toolkit and Builder](#922-toolkit-and-builder-extkh-etbuilderh) and [Build and run](#9233-build-and-run).

---
## 9. Detailed API reference

- 9.1–9.22 The declaration is a reference to the members and overloads needed in the open header. Inline implementation, omitted some fields and platform-specific branches. Check the actual memory placement and build conditions of the class associated header.
- The two examples in [Section 9.23](#923-examples-and-a-minimal-app) each build into a separate C++17 source file. In the `libex2` example, check the initialization, update region, and exit processing of `ExWindow` and timer, display a button in the toolkit app, or save it as PNG. Use the same header, preprocessing options and libraries as the configuration to test.
- `EXTK2LIBNAME` and `EXTK2LIBVER` of [ex2.h](../../../libex2/ex2.h) are `"libextk2"` and `0x20050101`, respectively. Check the filenames for links in [Build settings](../../../mkcore/config.mk) and [Library Makefile](../../../libex2/Makefile). The source's SPDX identifier is `GPL-2.0+`.

### Contents

- [9.1. Header layout](#91-header-layout)
- [9.2. Basic data types and common constants (exconfig.h, extypes.h, and excompat.h)](#92-basic-data-types-and-common-constants-exconfigh-extypesh-and-excompath)
- [9.3. ExObject and runtime type information (exobject.h)](#93-exobject-and-runtime-type-information-exobjecth)
- [9.4. Geometry types (exgeomet.h)](#94-geometry-types-exgeometh)
- [9.5. ExRegion (exregion.h)](#95-exregion-exregionh)
- [9.6. Callback system (excallback.h)](#96-callback-system-excallbackh)
- [9.7. ExWidget (exwidget.h)](#97-exwidget-exwidgeth)
- [9.8. ExWindow (exwindow.h)](#98-exwindow-exwindowh)
- [9.9. ExCanvas (excanvas.h)](#99-excanvas-excanvash)
- [9.10. ExRender (exrender.h)](#910-exrender-exrenderh)
- [9.11. ExApp and the main loop (exapp.h)](#911-exapp-and-the-main-loop-exapph)
- [9.12. ExWatch (exwatch.h)](#912-exwatch-exwatchh)
- [9.13. ExTimer (extimer.h)](#913-extimer-extimerh)
- [9.14. Messages (exmessage.h)](#914-messages-exmessageh)
- [9.15 Thread and Synchronization](#915-threads-and-synchronization-exthreadh-exeventh)
- [9.16. ExImage and color macros (eximage.h)](#916-eximage-and-color-macros-eximageh)
- [9.17. Cairo wrapper (excairo.h)](#917-cairo-wrapper-excairoh)
- [9.18. Memory utilities (exmemory.h)](#918-memory-utilities-exmemoryh)
- [9.19. Strings, encoding, and tools (exiconv.h, extools.h)](#919-strings-encoding-and-tools-exiconvh-extoolsh)
- [9.20. Debugging (exdebug.h)](#920-debugging-exdebugh)
- [9.21. Other APIs](#921-other-apis)
- [9.22. Toolkit and builder (extk.h, etbuilder.h)](#922-toolkit-and-builder-extkh-etbuilderh)
- [9.23. Examples and a minimal app](#923-examples-and-a-minimal-app)
- [9.24. Pitfalls](#924-pitfalls)

---
### 9.1. Header layout

The default widget-only apps use `#include <ex2.h>` and `libex2`. [ex2.h](../../../libex2/ex2.h) brings together the main headers, including [extools.h](../../../libex2/extools.h). If you need a separate interface like [exwproc.h](../../../libex2/exwproc.h), include that header yourself.

Button group, dialog, layout, list view, and text input are used in [extk.h](../../../libextk/extk.h). For example, [EtButton](../../refdoc/en/api/EtButton.md) inherits [ExWidget](../../refdoc/en/api/ExWidget.md). [EtHost](../../../libextk/ethost.h) manages the display and input per platform. include [etbuilder.h](../../../libextk/etbuilder.h) in your XML project and builder API. The static linking sequence is `libextk`, `libex2`, and the system library.

| Header | Description |
|---|---|
| [`ex2.h`](../../../libex2/ex2.h) | `libex2` Integrated header |
| [`exconfig.h`](../../../libex2/exconfig.h) | Platform configuration, integer/error typedef |
| [`extypes.h`](../../../libex2/extypes.h) | forward declaration, callback return value/type constant, direction·scroll enum, time function |
| [`excompat.h`](../../../libex2/excompat.h) | Win32 compatible typedef for Linux(`HWND`, `DWORD` ...), `ExOsFd` |
| [`exmacro.h`](../../../libex2/exmacro.h) | stringing·Offset macro, `_func_`, `_fileline_` |
| [`exobject.h`](../../../libex2/exobject.h) | `ExObject`, `ExTypeInfo`, `ExIsBase`, `ExIsType` |
| [`exgeomet.h`](../../../libex2/exgeomet.h) | `ExPoint`, `ExSize`, `ExRect`, `ExBox`, `ExArc`, `ExSpan`, `ExTile` |
| [`exregion.h`](../../../libex2/exregion.h) | `ExRegion`, `ExOverlap` |
| [`excallback.h`](../../../libex2/excallback.h) | `ExCbInfo`, `ExPolyFunc`, `ExCallback`, `ExDrawFunc`, `ExFlushFunc`, `ExCallbackList`, `ExListenerList` |
| [`exlink.h`](../../../libex2/exlink.h) | `ExLife`, `ExWeakLife`, `ExLink` |
| [`exfocus.h`](../../../libex2/exfocus.h) | `ExFocusScope`, focus movement and key transfer |
| [`exscreen.h`](../../../libex2/exscreen.h) | `ExScreenTransform`, Logical and Physical Coordinates Conversion |
| [`exwidget.h`](../../../libex2/exwidget.h) | `ExWgtRes`, `ExWidget`, and widget flags |
| [`exwindow.h`](../../../libex2/exwindow.h) | `ExWindow`, full screen display, focus, input and update |
| [`excanvas.h`](../../../libex2/excanvas.h) | `ExCanvas` (with Win32 dedicated subclass) |
| [`exrender.h`](../../../libex2/exrender.h) | `ExRender`, dimming calculation and drawing, return change zone |
| [`exapp.h`](../../../libex2/exapp.h) | `ExApp`, `ExMainLoop`, `ExQuitMainLoop` |
| [`exwatch.h`](../../../libex2/exwatch.h) | `ExWatch`, `ExModalCtrl`, `ExModalHandle`, `ExModalResult`, `ExHookProc` |
| [`extimer.h`](../../../libex2/extimer.h) | `ExTimer`, Life integration and repeat execution |
| [`exmessage.h`](../../../libex2/exmessage.h) | `ExMsg`, `ExMsgFifo`, `WM_*`/`VK_*` constants for Linux |
| [`exthread.h`](../../../libex2/exthread.h) | `ExThread`, `ExMutex` compatible alias, process initialization |
| [`exevent.h`](../../../libex2/exevent.h) | `ExEvent`, `ExMutex`, `ExAutoLock` |
| [`eximage.h`](../../../libex2/eximage.h) | `ExImage`, color/pixel format macro |
| [`excairo.h`](../../../libex2/excairo.h) | Cairo API alias (`cr_*`), `ExCairo` helper |
| [`exmemory.h`](../../../libex2/exmemory.h) | `tmemfifo`, heap/memory function |
| [`exiconv.h`](../../../libex2/exiconv.h) | Converting code pages, string Separation/trim |
| [`extools.h`](../../../libex2/extools.h) | `systemf`, `atoi32` series, `tstring`, `ttocken` |
| [`exdebug.h`](../../../libex2/exdebug.h) | `dprint`, `exassert`, `exerror` |
| [`exwproc.h`](../../../libex2/exwproc.h) | `ExWindowMap`, `DefWndProc` |
| [`exgdiobj.h`](../../../libex2/exgdiobj.h) | Win32 GDI wrapper (Win32 only) |
| [`exregion_p.h`](../../../libex2/exregion_p.h) | Internal (not public API) |

---
### 9.2. Basic data types and common constants (exconfig.h, extypes.h, and excompat.h)

#### 9.2.1. Integer and error types

| Name | Real Type |
|---|---|
| `int8` `int16` `int32` `int64` | `int8_t` … `int64_t` |
| `sint8` … `sint64` | Same as above (signed explicit) |
| `uint8` … `uint64` | `uint8_t` … `uint64_t` |
| `float32` / `float64` / `float64x` | `float` / `double` / `long double` |
| `ucs2_t` / `ucs4_t` / `wchar` | Linux `uint16_t`/`wchar_t`/`wchar_t` |

`EX2CONF_64BIT` is a 64-bit target macro defined in build 1. `EX2CONF_DISABLE_STDCALL` is 0 if `_MSC_VER` or `STDCPP_EABI` is defined and 1 otherwise. If the value is 1, use `invoker` for callback calls. `ucs2_t` is `wchar_t` and `ucs4_t` is `uint32_t`.

#### 9.2.2. Linux compatibility types (excompat.h)

Linux defines Win32 names as they should be.

```text
typedef ulong HWND;
typedef uint16 WORD;
typedef uint32 UINT;
typedef uint32 DWORD;
typedef uint32 WPARAM;
typedef int64 LPARAM;
typedef int64 LRESULT;
typedef void* HANDLE;
typedef void* HDC;
typedef void* HRGN;
typedef void* HINSTANCE;
typedef void* ATOM;
typedef int32 ExOsFd;
```

On Linux, `HWND` contains an X11 window ID or fb0 registration handle. On Linux that does not use X11, `None` is `0UL`. On Windows, `ExOsFd` is `HANDLE`.

`LOWORD`, `HIWORD`, `MAKELONG`, `MAKEWPARAM` and `MAKELPARAM` macros are also available on Linux.

#### 9.2.3. Callback return values

Filter, handler, listener and timer callback return `uint32`. The following constants correspond to the `ExCallbackRet` enumeration type.

| Constant | Value | Meaning |
|---|---|---|
| `Ex_Continue` | 0x00 | Continue to the next callback |
| `Ex_Remove` | 0x01 | Remove this callback from the list (one-shot) |
| `Ex_Discard` | 0x01 | Same as `Ex_Remove` |
| `Ex_Break` | 0x02 | Stops callback after event consumption |
| `Ex_End` | 0x03 | `Ex_Remove` and `Ex_Break` bit OR |
| `Ex_Halt` | 0x80 | Abort request in the loop being processed |

```text
inline bool ExIsHalt(const uint32 r);
```

`ExIsHalt()` checks if the `Ex_Halt` bit is turned on. The condition that timer stops repeating is checked in [Section 9.13](#913-extimer-extimerh).

#### 9.2.4. Callback types (`Ex_Cb*`)

A `uint32` constant that corresponds to a `ExCallbackType` that represents the callback type. Some use it to select the destination from the widgets `link()` and `addListener()`. The `ExCbInfo::type` that is actually delivered may vary depending on the input step.

| Constant | When it occurred |
|---|---|
| `Ex_CbUnknown` | Unspecified callback type |
| `Ex_CbDestroyed` | widget showing destruction (`destroy()`) |
| `Ex_CbRealized` / `Ex_CbUnrealized` | `realize()` / `unrealize()` (legacy) |
| `Ex_CbBlocked` | Ignore the event because of `Ex_Blocked` |
| `Ex_CbFilter` / `Ex_CbHandler` | Filter and handler before and after window message processing |
| `Ex_CbHotkey` | Keyboard shortcuts |
| `Ex_CbDeploy`, `Ex_CbExtent` | Type of area related |
| `Ex_CbLayout` | Layout start/end. `subtype` `Ex_LayoutInit` / `Ex_LayoutDone` |
| `Ex_CbResize` | Change Container Size |
| `Ex_CbOutBound` | Press and hold the button to move out of widget (to start the drag) |
| `Ex_CbDND` | drag-and-drop |
| `Ex_CbPtrMove` / `Ex_CbPtrEnter` / `Ex_CbPtrLeave` | Pointer Event (`Ex_Selectable`) |
| `Ex_CbButPress` / `Ex_CbButRepeat` / `Ex_CbButRelease` | Button event (`Ex_Selectable` required) |
| `Ex_CbKeyPress` / `Ex_CbKeyRepeat` / `Ex_CbKeyRelease` | Key event (`Ex_Selectable` required) |
| `Ex_CbActivate` | Active listener list and real activation notification |
| `Ex_CbGotFocus` / `Ex_CbLostFocus` | Changes in focus |
| `Ex_CbEnumEnter` / `Ex_CbEnumLeave` / `Ex_CbException` | Tri-Tour Entry, Departure and Exceptions Classification |
| `Ex_CbInput`, `Ex_CbTimer` | input, timer |
| `Ex_CbUser` | 0x100. Start value of user-defined type |

#### 9.2.5. Other enums and functions

Pointer input cancellation is confirmed by `ExMsg::flag`'s [Ex_PtrCancelled](../../refdoc/en/api/Global.md#ex_ptrcancelled) bit. Be careful not to select the action you clicked and then canceled.

```text
enum ExDirType     { Ex_DirBack, Ex_DirHome, Ex_DirEnd, Ex_DirUp, Ex_DirDown,
                     Ex_DirLeft, Ex_DirRight, Ex_DirTabPrev, Ex_DirTabNext };
enum ExMenuDirType { Ex_MenuDirParent, Ex_MenuDirChild, Ex_MenuDirNext, Ex_MenuDirPrev };
enum ExOrientation { Ex_OrientationHorizontal, Ex_OrientationVertical };
enum ExScrollType  { Ex_ScrollNone, Ex_ScrollJump, Ex_ScrollStepBackward, Ex_ScrollStepForward,
                     Ex_ScrollPageBackward, Ex_ScrollPageForward, Ex_ScrollStepUp, Ex_ScrollStepDown,
                     Ex_ScrollPageUp, Ex_ScrollPageDown, Ex_ScrollStepLeft, Ex_ScrollStepRight,
                     Ex_ScrollPageLeft, Ex_ScrollPageRight, Ex_ScrollStart, Ex_ScrollEnd };
enum ExSortType    { Ex_SortAscending, Ex_SortDescending };

#define Ex_BitFalse (0U)
#define Ex_BitTrue  (0xffffffffU)

template <typename T> inline T& exmin(T& a, T& b);
template <typename T> inline T& exmax(T& a, T& b);
template <typename T> inline void exswap(T& a, T& b);
template <typename T> constexpr ssize_t ssizeof();          // signed sizeof
template <typename T> constexpr ssize_t ssizeof(const T&);

typedef void (*ExDestroyNotify)(void* data);
int32  exmsleep(const uint32 msec);
int32  exusleep(const uint32 usec);
uint64 ExGetTickCount();
```

---
### 9.3. ExObject and runtime type information (exobject.h)

It is a lightweight device that determines the type without C++ RTTI.

```text
class ExObject {
protected:
    virtual ~ExObject() noexcept;
    explicit ExObject() noexcept;
public:
    const char* getTypeName() const;
    virtual const ExTypeInfo* getDynamicTypeInfo() const;
    static const ExTypeInfo* getStaticTypeInfo();
};

template <typename T> inline bool ExIsBase(const ExObject* obj);
template <typename T> inline bool ExIsType(const ExObject* obj);
```

Put `Ex_DECLARE_TYPEINFO(ClassName, BaseClass)` in the public area of the derived class to connect static and dynamic type information. For valid object pointer `widget`, `ExIsBase<ExWindow>(widget)` allows up to the derived class, and `ExIsType<ExWindow>(widget)` compares the exact type. `ExTypeInfo::isBase(const ExTypeInfo* type) const noexcept` inspects the underlying type chain.

---
### 9.4. Geometry types (exgeomet.h)

Defined in the `#pragma pack(push, 1)` range. The basic constructor of points, sizes, and rectangles does not initialize the coordinates, so specify a value like `ExPoint(0)`, `ExSize(0)`, `ExRect(0)`, or `ExBox(0)`.

#### 9.4.1. ExPoint / ExSize

```text
struct ExPoint {
    int32 x;
    int32 y;
    ExPoint() noexcept;
    ExPoint(int32 i) noexcept;
    ExPoint(int32 x, int32 y) noexcept;
    void rotccw(ExPoint* dst) const noexcept;
    void rotcw(ExPoint* dst) const noexcept;
    void rotccw() noexcept;
    void rotcw() noexcept;
    void neg() noexcept;
    ExPoint& set(int32 x, int32 y) noexcept;
    bool equal(int32 x, int32 y) const noexcept;
    static int32 dotProduct(const ExPoint& p1, const ExPoint& p2) noexcept;
    static int32 crossPruduct(const ExPoint& p1, const ExPoint& p2) noexcept;
};

struct ExSize {
    int32 w;
    int32 h;
    ExSize() noexcept;
    ExSize(int32 i) noexcept;
    ExSize(int32 w, int32 h) noexcept;
    void clamp() noexcept;
    ExSize& set(int32 w, int32 h) noexcept;
    bool zero() const noexcept;
    bool empty() const noexcept;
    bool equal(int32 w, int32 h) const noexcept;
};
```

`ExPoint` and `ExSize` have comparison, addition and subtraction, and integer scaling operations. `crossPruduct` is the spelling defined in the header. `clamp()` changes the negative axis to 0, and `zero()` checks whether both axes are 0 and `empty()` is 0 or less.

#### 9.4.2. ExRect (x, y, w, h)

```text
struct ExRect {
    union {
        struct { int32 x, y, w, h; };
        struct { ExPoint pt; ExSize sz; } u;
    };
    ExRect() noexcept;
    ExRect(int32 i) noexcept;
    ExRect(int32 x, int32 y, int32 w, int32 h) noexcept;
    ExRect(const ExPoint& pt, const ExSize& sz) noexcept;
    ExRect(const ExBox& bx) noexcept;
    int32 left() const noexcept;
    int32 top() const noexcept;
    int32 right() const noexcept;
    int32 bottom() const noexcept;
    int32 width() const noexcept;
    int32 height() const noexcept;
    ExPoint center() const noexcept;
    void center(int32* px, int32* py) const noexcept;
    void center(ExPoint& pt) const noexcept;
    void offset(int32 l, int32 t, int32 r, int32 b) noexcept;
    void inset(int32 dx, int32 dy) noexcept;
    void inset(const ExPoint& pt) noexcept;
    void move(int32 dx, int32 dy) noexcept;
    void move(const ExPoint& pt) noexcept;
    void init0() noexcept;
    ExRect& set(int32 x, int32 y, int32 w, int32 h) noexcept;
    ExRect& set(const ExPoint& pt, const ExSize& sz) noexcept;
    bool valid() const noexcept;
    bool empty() const noexcept;
    bool equal(int32 x, int32 y, int32 w, int32 h) const noexcept;
    bool contain(const ExPoint& pt) const noexcept;
    bool contain(const ExRect& rc) const noexcept;
    bool contain(int32 x, int32 y) const noexcept;
    bool contain(int32 x, int32 y, int32 w, int32 h) const noexcept;
};
```

`valid()` is true when both width and height are positive. Make sure the width and height are valid after `inset()`.

#### 9.4.3. ExBox (l, t, r, b)

`r` and `b` are exclusive. Clipping and region calculations use `ExBox`.

```text
struct ExBox {
    union {
        struct { int32 x1, y1, x2, y2; };
        struct { int32 l, t, r, b; };
        struct { ExPoint ul, lr; } u;
    };
    ExBox() noexcept;
    ExBox(int32 i) noexcept;
    ExBox(int32 l, int32 t, int32 r, int32 b) noexcept;
    ExBox(const ExPoint& ul, const ExPoint& lr) noexcept;
    ExBox(const ExRect& rc) noexcept;
    int32 left() const noexcept;
    int32 top() const noexcept;
    int32 right() const noexcept;
    int32 bottom() const noexcept;
    int32 width() const noexcept;
    int32 height() const noexcept;
    ExSize size() const noexcept;
    ExPoint center() const noexcept;
    void center(int32* px, int32* py) const noexcept;
    void center(ExPoint& pt) const noexcept;
    void offset(int32 l, int32 t, int32 r, int32 b) noexcept;
    void inset(int32 dx, int32 dy) noexcept;
    void inset(const ExPoint& pt) noexcept;
    void move(int32 dx, int32 dy) noexcept;
    void move(const ExPoint& pt) noexcept;
    void init0() noexcept;
    void sort() noexcept;
    ExBox& set(int32 l, int32 t, int32 r, int32 b) noexcept;
    ExBox& set(const ExPoint& ul, const ExPoint& lr) noexcept;
    bool valid() const noexcept;
    bool empty() const noexcept;
    bool equal(int32 l, int32 t, int32 r, int32 b) const noexcept;
    bool contain(const ExPoint& pt) const noexcept;
    bool contain(const ExBox& bx) const noexcept;
    bool contain(int32 x, int32 y) const noexcept;
    bool contain(int32 l, int32 t, int32 r, int32 b) const noexcept;
    static bool isIntersect(const ExBox& b1, const ExBox& b2) noexcept;
    bool intersect(const ExBox& bx) noexcept;
    bool intersect(const ExBox& b1, const ExBox& b2) noexcept;
    bool intersect(int32 l, int32 t, int32 r, int32 b) noexcept;
    void join(const ExBox& bx) noexcept;
    void join(int32 l, int32 t, int32 r, int32 b) noexcept;
};
```

`sort()` arranges the left and upper boundary in ascending order. `intersect()` stores the intersection area, and `join()` obtains a bounding box that wraps together.

#### 9.4.4. Other

```text
struct ExArc  { int32 x, y; uint32 w, h; int32 angle1, angle2; };
struct ExSpan { int32 x, y, w; };
struct ExTile { ExBox box; ExTile* next; };
```

#### 9.4.5. Screen Coordinate Conversion (exscreen.h)

[ExScreenTransform](../../refdoc/en/api/ExScreenTransform.md) converts input coordinates and drawing regions based on physical screen size and rotation. Public member of [exscreen.h](../../../libex2/exscreen.h).

```text
class ExScreenTransform {
public:
    ExScreenTransform() noexcept = default;
    ExScreenTransform(int32 width, int32 height, int32 degrees = 0) noexcept;
    void setPhysicalSize(int32 width, int32 height) noexcept;
    bool setRotation(int32 degrees) noexcept;
    void setFlip(bool horizontal, bool vertical) noexcept;
    ExSize physicalSize() const noexcept;
    ExSize logicalSize() const noexcept;
    ExPoint toPhysical(const ExPoint& pixel) const noexcept;
    ExPoint toLogical(const ExPoint& pixel) const noexcept;
    ExBox toPhysical(const ExBox& box) const noexcept;
    ExBox toLogical(const ExBox& box) const noexcept;
    cr_matrix_t matrix() const noexcept;
};
```

`setRotation()` normalizes a multiple of 90 degrees clockwise. Other values keep the existing angle and return `false`. At 90/270 degree rotation, the logic width and height change. `setFlip()` is applied based on the physical axis after rotation.

Convert the pointer to `toLogical(ExPoint)`, and the area of change to output to `toPhysical(ExBox)`. The dot is calculated based on the pixel index, box and `matrix()` boundary. If the physical screen is 800×480 and the rotation is 90 degrees, the logical screen is 480×800 and the logical pixel (0, 0) is the physical pixel (799, 0).

---
### 9.5. ExRegion (exregion.h)

An area represented by a non-overlapping square (`ExBox`) list. Calculation and damage calculations.
If there is only one square, use `extent` as storage without using the heap.

```text
enum ExOverlap {
    Ex_OverlapIn,
    Ex_OverlapOut,
    Ex_OverlapPart,
};
typedef void (*ExSpanFunc)(ExSpan* span, void* data);
struct ExRegion {
    int32 size;
    int32 n_boxes;
    ExBox* boxes;
    ExBox extent;
    ~ExRegion() noexcept;
    explicit ExRegion() noexcept;
    explicit ExRegion(const ExBox& box) noexcept;
    explicit ExRegion(const ExRegion& srcrgn);
    ExRegion& operator = (const ExRegion& srcrgn);
    void clear() noexcept;
    void copy(const ExRegion& srcrgn);
    void getClipRect(ExBox& box) const noexcept;
    void getRects(ExBox** boxes, int32* n_boxes) const;
    void setRect(const ExBox& box) noexcept;
    void setEmpty() noexcept;
    void move(int32 dx, int32 dy) noexcept;
    void move(const ExPoint& pt) noexcept;
    void shrink(int32 dx, int32 dy);
    void shrink(const ExPoint& pt);
    void combine(const ExRegion& srcrgn);
    void combine(const ExBox& box);
    void intersect(const ExRegion& srcrgn);
    void intersect(const ExBox& box);
    void subtract(const ExRegion& srcrgn);
    void subtract(const ExBox& box);
    void x_or(const ExRegion& srcrgn);
    bool empty() const noexcept;
    bool equal(const ExRegion& rgn) const noexcept;
    bool operator == (const ExRegion& rgn) const noexcept;
    bool operator == (const ExBox& box) const noexcept;
    bool contain(int32 x, int32 y) const noexcept;
    ExOverlap contain(const ExBox& box) const noexcept;
    void enumSpansintersect(const ExSpan* spans,
                            int32 n_spans,
                            bool sorted,
                            ExSpanFunc spanfunc,
                            void* data);
};
```

The array returned by `getRects()` is disabled by the caller to `free()`. `setEmpty()` maintains storage space and clears areas. `move()` is a parallel shift, `shrink()` is a contraction when it is positive, and an expansion when it is negative. Each of the `combine()`, `intersect()`, `subtract()`, and `x_or()` are used. The dot-included check returns `bool`, and the box-included checks return `ExOverlap`.

Since the copy constructor is `explicit`, it cannot be passed to a value or copied in `ExRegion r = other;` form. I use the `ExRegion r(other);`.

---
### 9.6. Callback system (excallback.h)

#### 9.6.1. ExCbInfo

The widget listener receives `ExCbInfo*` after the sender pointer. You can inherit `ExCbInfo` to add information.

```text
struct ExCbInfo {
    uint32 type;
    uint32 subtype;
    ExMsg* exmsg;
    void* data;
    ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr) noexcept;
    ExTimer* timer() const noexcept;
    ExCbInfo* set(uint32 t, uint32 s, ExMsg* e, void* d = nullptr);
    ExCbInfo* set(uint32 t, uint32 s);
    ExCbInfo* set(uint32 t);
    ExCbInfo& operator () (uint32 t, uint32 s, ExMsg* e, void* d = nullptr);
    ExCbInfo& operator () (uint32 t, uint32 s);
    ExCbInfo& operator () (uint32 t);
};
```

#### 9.6.2. ExPolyFunc and Callback

`ExPolyFunc<Signature, Bytes>` is a function object that specifies the number of bytes to store the call type and capture of a function.
The member function and the general function are specified as follows.

- Member functions are `(obj, &Class::method)` → `obj->method(args...)`
- `(func, data)` → `func(data, args...)`

| Type | Signatures | Where to Write |
|---|---|---|
| `ExCallback` | `uint32 f(A*, B*, C*)` | listener, filter, handler, timer |
| `ExDrawFunc` | `void f(A*, ExCanvas*, const ExWgtRes*, const ExRegion*)` | `ExWgtRes::drawFunc` |
| `ExFlushFunc` | `void f(A*, W*, const ExRegion*)` | `ExWindow::flushFunc`, `paintFunc` |
| `ExCallback` | `uint32 f(A*, ExWatch*, const epoll_event*)` | `ExWatch::ioAdd` |
| `ExHookProc` | `uint32 f(A*, uint32)` | `ExWatch::hook*` |

`ExThread::Proc` is a star type. Calls the `uint32 f(A*, B*)` or member function pointer as the original type.

Specifies the call target, such as `ExCallback cb(this, &MyWnd::onKey)`. Use `ExCallback cb(&onKeyFree, userData)` for general functions. Make sure `if (cb)` has a call target and then call `cb(object, cbinfo)`.

`ExCallback` places four size capture storage space on `ExPolyFunc`. Create a capture directly with [bind](../../refdoc/en/api/ExCallback.md#bind) and register `cb` in the list. Unregister with `unbind()` and then destroy capture with `reset()`. `reset()` fails while the gate or timer references the capture.

Lambda without capture can be passed to the `uint32(*)(void*, ExWidget*, ExCbInfo*)` overlord.

#### 9.6.3. ExCallbackList / ExListenerList

This is a callback list written independently outside of widget·`ExWindow`. The primary priority is 5.

`ExCallbackList` and window filters and handlers use `ExCallback::List<1>`, respectively. `ExListenerList` and widget listeners use `ExCallback::List<4>`, respectively. You can select a bucket with `type & 3U` and then compare the entire type to register multiple event types in the same bucket. Nested calls to other buckets also withhold the execution of the new item until the outermost call is completed.

Both lists directly manage nested call depth and hold status, thus prohibiting copying and moving. When using the same list in other functions, pass it as a reference. `ExCallback` is also prohibited from copying and moving, and you can register one object only once. Use [How to copy to a fixed pool](10_ExListenerList_Intrusive_List_Review.md#4-fixed-pool-capacity-and-reclamation) to register the same call target multiple times. `cb.unbind()` keeps the call target and releases only the listing of that object. If you turn it off during a call, you can re-register after the outermost call is over.

```text
class ExCallbackList {
public:
    ExCallbackList() noexcept;
    ExCallbackList(const ExCallbackList&) = delete;
    ExCallbackList& operator=(const ExCallbackList&) = delete;
    bool add(ExCallback& cb, uint8 prio = 5U) noexcept;
    template <typename A, typename B, typename C>
    void add(uint32 (*f)(A*, B*, C*), A* d, uint8 prio = 5U);
    template <typename A, typename B, typename C>
    void add(A* d, uint32 (A::*f)(B*, C*), uint8 prio = 5U);
    void remove(const ExCallback& cb);
    template <typename B, typename C>
    uint32 invoke(B* object, C* cbinfo);
    size_t size() const;
};

class ExListenerList {
public:
    ExListenerList() noexcept;
    ExListenerList(const ExListenerList&) = delete;
    ExListenerList& operator=(const ExListenerList&) = delete;
    bool add(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
    template <typename A, typename B, typename C>
    void add(uint32 (*f)(A*, B*, C*), A* d, uint32 type, uint8 prio = 5U);
    template <typename A, typename B, typename C>
    void add(A* d, uint32 (A::*f)(B*, C*), uint32 type, uint8 prio = 5U);
    size_t remove();
    size_t remove(uint32 type);
    bool remove(uint32 type, uint8 prio);
    bool remove(uint32 type, const ExCallback& cb);
    template <typename B, typename C>
    uint32 invoke(uint32 type, B* object, C* cbinfo);
    size_t size() const;
};
```

`ExListenerList::remove()` removes the full registration, `remove(type)` removes all registrations in `type` and returns the number of entries. If you pass two arguments, the first match in the call sequence is removed and returned if successful. Use `remove(type, 5U)` to remove only one priority 5 like the previous `remove(type)`.

#### 9.6.4. Lifespan and connection (exlink.h)

[exlink.h](../../../libex2/exlink.h) and [exlink.cpp](../../../libex2/exlink.cpp) provide the lifetime management and listener connections that widget, timer, and message use together.

```text
class ExWeakLife {
public:
    bool expired() const noexcept;
};

class ExLife {
public:
    ExLife() noexcept = default;
    ExLife(const ExLife&) = delete;
    ExLife& operator=(const ExLife&) = delete;
    ExWeakLife weak() const;
    void invalidate() noexcept;
};

class ExLink {
public:
    ExLink() noexcept = default;
    bool linked() const noexcept;
    bool unlink() const noexcept;
};
```

- [ExLife](../../refdoc/en/api/ExLife.md) is owned by receiver and passes [ExWeakLife](../../refdoc/en/api/ExWeakLife.md) on registration. Weak tokens do not extend the life of the receiver. `invalidate()` or the existing token expires upon expiration. `weak()` then starts a new life.
- [ExLink](../../refdoc/en/api/ExLink.md) points to a registration. When the handle is removed, the connection is maintained. Calling `unlink()` from one of the copies will unregister the same. Returns `false` if it has already been released.
- Disconnect, invalidation, and callback in the event loop of the owner. The widget provides `lifetime()`, and the regular receiver explicitly delivers the token.

---
### 9.7. ExWidget (exwidget.h)

#### 9.7.1. Class Flag (`getClassFlags`)

| Constant | Meaning |
|---|---|
| `Ex_RECTANGULAR` | Square widget |
| `Ex_CONTAINER` | Picture your child in their area. |
| `Ex_DISJOINT` | Coordinate System (Window, Menu) |

`getClassFlags()` is a protected member that overrides the derived class. `ExWidget` adds `Ex_RECTANGULAR` and `Ex_CONTAINER`, and `ExWindow` adds `Ex_DISJOINT` here.

#### 9.7.2. Widget flag (`Ex_*`)

RO is not directly changed as it is a value that is managed by the library.

| Constant | Bits | RW | Meaning |
|---|---|---|---|
| `Ex_Destroyed` | 0 | RO | Destructive Displayed |
| `Ex_Realized` | 1 | RO | Realized (legacy) |
| `Ex_HasOwnGC` | 2 | RW | Own canvas (Set `ExWindow` on creation) |
| `Ex_AutoHighlight` | 3 | RW | Point of entry, focus |
| `Ex_Highlighted` | 4 | RW | Allow Highlight |
| `Ex_FocusRender` | 5 | RW | Focus Display Picture |
| `Ex_Focused` | 6 | RO | Focus status |
| `Ex_Selectable` | 7 | RW | Pointer/Key Callback |
| `Ex_PtrEntered` | 8 | RO | The pointer is up. |
| `Ex_ButPressed` | 9 | RO | Button Pressed |
| `Ex_Visible` | 10 | RO | Display status to change to `setVisible()` |
| `Ex_Blocked` | 11 | RW | Block yourself and your child’s event |
| `Ex_Ghost` | 12 | RW | Excluding inactive expressions and focus. The raw input is checked separately. |
| `Ex_Set` | 13 | RW | set(optional) status |
| `Ex_Toggle` | 14 | RW | Switch to set/unset every time |
| `Ex_Opaque` | 15 | RW | Opaque state to change to `setOpaque()` |
| `Ex_Damaged` | 27 | RO | Need to redraw |
| `Ex_Exposed` | 28 | RO | Reconstruct yourself and your child (show/hide/move) |
| `Ex_Rebuild` | 29 | RO | You need to calculate the culling |
| `Ex_SkipLayout` | 30 | RO | Layout omitted markers |
| `Ex_FreeMemory` | 31 | RW | Collect after `destroy()` |

```text
uint32 getFlags(uint32 masks) const noexcept;
uint32 setFlags(uint32 masks, uint32 value = Ex_BitTrue) noexcept;
```

`getFlags()` reads the bit corresponding to the specified mask. Use `setFlags(Ex_Ghost, 0U)` to turn off the flag. The display status must be `setVisible()` and the opaque state must be `setOpaque()`, so the change area is also updated.

#### 9.7.3. ExWgtRes (widget resource)

`ExWgtRes` is the base class of [ExWidget](../../refdoc/en/api/ExWidget.md). `area` is for parents, and `calcBox()` and `calcRect()` calculate the drawing range from window-based origin to widget size. When using [Dedicated canvases](02_ExRender_OwnGC_Analysis.md), `ExCairo` reflects the origin of the canvas. `userdata` is 256 bytes of public storage. `userdata_of<T>()` returns a reference, so check the size, alignment, and object life.

```text
class ExWgtRes : public ExObject {
public:
    ExCanvas* canvas;
    ExDrawFunc drawFunc;
    ExRect area;
    int32 id;
    int32 value;
    int32 shape;
    int32 state;
    void* style;
    union {
        mutable uint64 u64[32];
        mutable uint32 u32[64];
        mutable void* ptr[32];
    } userdata;
    template <typename T> T& userdata_of() const noexcept;
    ~ExWgtRes() noexcept override;
    explicit ExWgtRes() noexcept;
    const char* getName() const noexcept;
    void setName(const char* text);
    void* getData() const noexcept;
    void setData(void* p) noexcept;
    bool isOpaque() const noexcept;
    ExBox& calcBox(ExBox& bx) const noexcept;
    ExRect& calcRect(ExRect& rc) const noexcept;
    ExBox calcBox() const noexcept;
    ExRect calcRect() const noexcept;
};
```

The name, display range, selection margin, coordinates origin, visible and opaque areas and flags are protected members. `getName()`, `getData()`, `isOpaque()`, etc. Without a name, `getName()` returns `"(null)"`. `isOpaque()` is true if `Ex_Opaque` is on or if the opaque area is not empty.

#### 9.7.4. Creation and Destruction

```text
~ExWidget() noexcept override;
explicit ExWidget() noexcept;
uint32 init(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
static ExWidget* create(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
virtual uint32 destroy();
virtual uint32 realize();
virtual uint32 unrealize();
```

The new widget is set to `Ex_Visible` by default. `Ex_Destroyed` is also set before initialization. `init()` releases `Ex_Destroyed` and sets the name and the received area. If you have a parent, attach it to the front with `attachTail()`. Display `Ex_Exposed` and `Ex_Damaged` and request a dimming calculation.

`destroy()` indicates the state of destruction from the subwidget and invalidates the lifetime token. Clean up input references and parent connections, and then call `onWidgetDestroyed()` and `Ex_CbDestroyed`. If you need to be notified of your own destruction, use `addListener()` with no lifetime linkage and ensure the receiver's survival.

If there is a `Ex_FreeMemory` flag set by `create()`, [ExApp::collect()](../../../libex2/exapp.cpp) will collect the object. do not set this flag for local variables and member objects. If you need to call a delay without saving your address, first take `lifetime()` and check for expiration before accessing it.

#### 9.7.5. Tier Structure

Siblings form a circular linked list. The head is at the back and the tail is at the front.

```text
ExWindow* getWindow() const;
ExWidget* getParent() const noexcept;
void detachAll();
void detachParent();
void attachHead(ExWidget* child);
void attachTail(ExWidget* child);
static ExWidget* seekNext(ExWidget* seek) noexcept;
static ExWidget* seekPrev(ExWidget* seek) noexcept;
static ExWidget* seekLast(ExWidget* seek) noexcept;
ExWidget* next() noexcept;
ExWidget* prev() noexcept;
ExWidget* last() noexcept;
void dumpBackToFront(ExWidget* end = nullptr);
void dumpFrontToBack(ExWidget* end = nullptr);
ExWidget* getChildHead() noexcept;
const ExWidget* getChildHead() const noexcept;
ExWidget* getChildTail() noexcept;
const ExWidget* getChildTail() const noexcept;
ExWidget* getBroPrev() noexcept;
const ExWidget* getBroPrev() const noexcept;
ExWidget* getBroNext() noexcept;
const ExWidget* getBroNext() const noexcept;
void toBack();
void toFront();
static ExWidget* enumBackToFront(ExWidget* begin, ExWidget* end, const ExCallback& cb, ExCbInfo* cbinfo);
static ExWidget* enumFrontToBack(ExWidget* begin, ExWidget* end, const ExCallback& cb, ExCbInfo* cbinfo);
```

To traverse back to front, use `getChildHead()` and `getBroNext()`. To traverse front to back, use `getChildTail()` and `getBroPrev()`. Sibling accessors return `nullptr` at a list boundary or when the widget has no parent. For a `const ExWidget`, child and sibling accessors return `const ExWidget*`.

#### 9.7.6. Area, visibility, drawing again

```text
virtual void setVisible(bool show);
bool isVisible() const;
bool isFlagVisible() const noexcept;
bool isClassDisjoint() const;
uint32 vanish(ExWindow* window);
uint32 layout(ExRect& ar);
uint32 damage();
uint32 damage(const ExBox& clip);
bool isExtentContainPoint(const ExPoint& pt) const noexcept;
bool isSelectContainPoint(const ExPoint& pt) const noexcept;
virtual bool isSelectable(const ExPoint& pt);
ExWidget* getPointOwner(const ExPoint& pt);
ExWidget* getSelectable(const ExPoint& pt);
ExBox& getBox(ExBox& bx) const;
ExRect& getRect(ExRect& rc) const;
ExBox getBox() const;
ExRect getRect() const;
void setOpaqueRegion(const ExRegion& op);
void setOpaque(bool set);
void setSelect(const ExBox& box) noexcept;
void setArea(const ExRect& area);
void setSize(const ExSize& size);
void setPos(const ExPoint& pos);
void dumpImage(const ExCanvas* canvas);
```

`isFlagVisible()` looks up its own display bit. `isVisible()` also checks the display status of the top widget. `getBox()` and `getRect()` find the window reference location for the input processing.

`damage()` returns 0 if you add a change zone, 1 if you already have a change/exposed state or an empty visible area, and `static_cast<uint32>(-1)` if the display bit is turned off. `damage(const ExBox&)` only adds a valid box and returns 0. Check out the actual changes in [rendering](#910-exrender-exrenderh).

#### 9.7.7. Listener (widget callback)

```text
ExWeakLife lifetime() const;
template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32(A::*method)(W*, C*), uint32 type, uint8 prio = 5U);
template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32(A::*method)(W*, C*),
            uint32 type, uint8 prio = 5U);
bool addListener(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
void addListener(uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, const uint32 type, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addListener(uint32(*f)(A*, W*, C*), A* d, const uint32 type, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addListener(A* d, uint32(A::*f)(W*, C*), const uint32 type, const uint8 prio = 5U);
void removeListener(const uint32 type, const uint8 prio = 5U);
uint32 invokeListener(const uint32 type);
uint32 invokeListener(const uint32 type, const ExCbInfo* cbinfo);
```

[link()](../../refdoc/en/api/ExWidget.md#link) uses the receiver's `lifetime()` or receives the [Weak lifetime token](../../refdoc/en/api/ExWeakLife.md) as its first argument. If the receiver or method is null or expired, return an unconnected handle if the sender is destroyed. `W` and `C` must be either `ExWidget` and `ExCbInfo` or their derivative types, respectively.

Calls start with a low priority number, and the same priority calls the registrations added later. Enrollment added during a call will work after the outermost call is completed. `removeListener()` looks for types and priorities. To clear one of the multiple registrations correctly, use the `unlink()` from the handle returned by `link()`.

#### 9.7.8. Focus range (exfocus.h)

[ExFocusScope](../../refdoc/en/api/ExFocusScope.md) borrows a subtree for a single search. The root is a navigation boundary and is excluded from the tab move target.

```text
class ExFocusScope {
public:
    explicit ExFocusScope(ExWidget& root) noexcept;
    static bool available(const ExWidget& root, const ExWidget* widget,
                          uint32 required = Ex_Selectable);
    ExWidget* move(int32 steps, std::initializer_list<ExWidget*> order = {}) const;
    bool dispatchKey(ExMsg& message) const;
    bool activate(ExMsg& message) const;
};
```

The `available()` checks visibility and inactivity from the target to the `ExWindow`. If `required` is 0, no selection flag is required. `move()` circulates along the tree order or the order passed. `dispatchKey()` passes the key from the widget with focus to the top. `activate()` passes `Ex_CbActivate` to the currently active target.

---
### 9.8. ExWindow (exwindow.h)

[ExWindow](../../refdoc/en/api/ExWindow.md) inherits from `ExWidget` and uses independent coordinate system and `Ex_HasOwnGC`. Basic `flushFunc` is `onExFlush()`, basic `paintFunc` is `onWmPaint()`. The following is a public member for the creation, display, input status and update of windows.

```text
ExWidget* getCapture() const noexcept;
ExWidget* getEntered() const noexcept;
ExWidget* getPressed() const noexcept;
ExWidget* getFocused() const noexcept;
void setCapture(ExWidget* wgt) noexcept;
void setEntered(ExWidget* wgt) noexcept;
void setPressed(ExWidget* wgt) noexcept;
void setFocused(ExWidget* wgt) noexcept;
ExFlushFunc flushFunc;
ExFlushFunc paintFunc;
ExMsg* exmsg;
ExMsg repeatMsg{None};
~ExWindow() noexcept override;
explicit ExWindow() noexcept;
uint32 init(const char* name, int32 w, int32 h);
static ExWindow* create(const char* name, int32 w, int32 h);
uint32 destroy() override;
bool showFullScreen(ulong type = 0UL, ...);
bool isFullScreen() const noexcept;
#ifdef WIN32
bool showWindow(DWORD dwExStyle, DWORD dwStyle, int32 x = CW_USEDEFAULT, int32 y = CW_USEDEFAULT);
bool showWindow();
bool hideWindow();
#endif
#ifdef __linux__
bool showWindow(ulong type, int32 x = 0, int32 y = 0);
bool showWindow(ulong type, int32 x, int32 y, bool legacyResize);
bool showWindow();
bool hideWindow();
#endif
HWND getHwnd() const noexcept;
void setHwnd(HWND h) noexcept;
ExWidget* giveFocus(ExWidget* newFocus);
ExWidget* moveFocus(uint32 dir);
uint32 render();
uint32 render(ExRegion& painted);
uint32 flush();
uint32 paint();
```

- `init()` sets the logical size. Before normal display, prepare `ExCanvas`, use `showWindow(0UL)` for Linux and `showWindow(0UL, WS_OVERLAPPEDWINDOW)` for Windows when you first create a window. Formats without arguments display an existing window.
- The default creation path for Linux publishes the first `WM_SIZE` with the lifetime token after processing `WM_CREATE`. If you specify the fourth argument `legacyResize` as `false` in X11, the `ResizeRedirectMask` and the first `WM_SIZE` are omitted, so the host must handle the canvas initial size and `ConfigureNotify`.
- `giveFocus()` returns the widget that received the actual focus after the request. use `exmsg` only during message processing. `repeatMsg` is a copy that `ExWindow` keeps for button loop processing.
- `render(painted)` writes the calculated area of change to `ExRegion` separately. `flush()` and `paint()` call `flushFunc` and `paintFunc`, respectively. Prepare the canvas before you call.

#### 9.8.1. Message filter / handler

Handles `ExMsg` entering the window. Overload configuration is the same as listener and has no `type` argument.

```text
void addFilter(uint32(*f)(void*, ExWindow*, ExCbInfo*), void* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addFilter(uint32(*f)(A*, W*, C*), A* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addFilter(A* d, uint32(A::*f)(W*, C*), const uint8 prio = 5U);
bool addFilter(ExCallback& cb, uint8 prio = 5U) noexcept;
void removeFilter(const ExCallback& cb);
uint32 invokeFilter(const ExCbInfo* const cbinfo);
void addHandler(uint32(*f)(void*, ExWindow*, ExCbInfo*), void* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addHandler(uint32(*f)(A*, W*, C*), A* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addHandler(A* d, uint32(A::*f)(W*, C*), const uint8 prio = 5U);
bool addHandler(ExCallback& cb, uint8 prio = 5U) noexcept;
void removeHandler(const ExCallback& cb);
uint32 invokeHandler(const ExCbInfo* const cbinfo);
```

The filter is used before the basic treatment, and the handler after the treatment. For example, in a filter, if `info->exmsg` is valid and `message == WM_KEYDOWN`, `wParam == VK_ESCAPE`, you can call `ExQuitMainLoop()` and prevent further transfer of that input to `Ex_Break`.

#### 9.8.2. Other

```text
void onExFlush(ExWindow* window, const ExRegion* updateRgn);
void onWmPaint(ExWindow* window, const ExRegion* updateRgn);
uint32 onRepeatBut(ExTimer* timer, ExCbInfo* cbinfo);
uint32 onRepeatKey(ExTimer* timer, ExCbInfo* cbinfo);
#ifdef WIN32
static LPCSTR getClassName();
static ATOM initClass(HINSTANCE hInstance);
#endif
extern ExDrawFunc exDrawFuncTrap;
enum ExRenderFlags {
    Ex_RenderRebuild = 1U << 3,
    Ex_RenderDamaged = 1U << 4,
};
```

#### 9.8.3. Full Screen Display

[showFullScreen()](../../refdoc/en/api/ExWindow.md#showfullscreen) calls after the GUI environment and `init()` is ready. Leave `type` or pass `0UL`. No additional variable arguments are used. If there is no canvas, initialize it and create it without a window. Existing windows or hidden windows are displayed with the same handle and will retain the entire screen even if they are repeated.

| Platform | Display Area and Processing Method |
|---|---|
| Windows | The new window uses the default monitor, and the old window uses the entire area of the monitor with the window. Switch to `WS_POPUP` and you cannot switch to a window with child windows or menus. |
| X11 | Use the root window size and EWMH `_NET_WM_STATE_FULLSCREEN`. Show without border even when there is no window manager. |
| fb0 | If the two axes of `ExApp::smSize` are positive, use this logical size. Otherwise, it retains its existing logical size (the size of `init()` at first display). do not change the axis again because of rotation. |

Returns `false` when an invalid window or a request to create or display fails. [isFullScreen()](../../refdoc/en/api/ExWindow.md#isfullscreen) returns the status of the request stored in a live window with a handle. If you hide the window, the request status is retained. It may be later when the X11 window manager approves the actual size change.

---
### 9.9. ExCanvas (excanvas.h)

The drawing buffer. `gc`(ExImage) has a pixel memory, and `cr` has a Cairo context above it.

```text
class ExCanvas : public ExObject {
public:
    ExPoint origin;
    ExRegion update;
    ExRegion opaque;
    ExRegion copyRgn;
    ExImage gc;
#ifdef WIN32
    ExMemDC* dc;
#endif
    cr_t* cr;
    mutable cr_font_extents_t fe;
public:
    ~ExCanvas() noexcept override;
    explicit ExCanvas() noexcept;
    bool init(ExWidget* widget);
    bool init(int32 w, int32 h);
    bool resize(int32 w, int32 h);
    virtual void deleteMemGC();
    virtual bool createMemGC(int32 width, int32 height);
};
```

`init(ExWidget*)` uses the widget size, and `nullptr` uses `ExApp::smSize` when passing. `resize()` recreates the surface in Cairo, and in EXGL only changes the width and height within [Pre-supply](09_ExRender_With_ExImage_And_EXGL.md). `update` records the grill area, `opaque` the opaque area, and `copyRgn` the area to be synthesized. On Windows, you can also see the `ExCairoCanvas`, `ExImageCanvas`, `ExGdiCanvas`, `ExTripleCanvas` and `ExRegionToGdi()` declarations.

---
### 9.10. ExRender (exrender.h)

[ExRender](../../refdoc/en/api/ExRender.md) draws widget tree in GUI thread. `render4MT()` is a compatible entry point calling the same `render()`.

1. When `Ex_Rebuild` is set, it calculates the front-to-back relationship. Reflects newly exposed areas and opaque areas.
2. Cut the change area to the window boundary, and copy the result to that area if `painted` is present. forward `canvas->update` and separate objects.
3. If the change area remains, draw forward from the back. When outputting, you can check `painted` to omit the copy of the blank frame.

```text
struct ExRender {
    static void render4MT(ExCanvas* canvas, ExWidget* widget);
    struct Culling4ST {
        ExRegion exposeAcc;
        ExRegion opaqueAcc;
        void startCull(ExWidget* w, ExCanvas* canvas);
        void visit(ExWidget* w, bool inherited, ExCanvas* target);
        void contents(ExWidget* w, bool changed, ExCanvas* target);
        void layer(ExWidget* w, bool changed, ExBox oldExtent);
        static void hide(ExWidget* w) noexcept;
    };
    struct Drawing4ST {
        ExCanvas* canvas;
        ExRegion damageRgn;
        explicit Drawing4ST(ExCanvas* canvas) noexcept;
        void startDraw(ExWidget* w);
        void drawWidget(ExWidget* w, const ExRegion& visible);
        void drawRecurs(ExWidget* w);
    };
    static void render(ExCanvas* canvas, ExWidget* widget);
    static void render(ExCanvas* canvas, ExWidget* widget, ExRegion* painted);
};
```

The widget with its own canvas distinguishes between the content update of that canvas and the process of synthesizing it with the parent canvas. Check with [exrender.cpp](../../../libex2/exrender.cpp). To publish the finished Cairo frame in the worker thread, you can use the [EtSurface](../../refdoc/en/api/EtSurface.md) in the toolkit.

#### 9.10.1. By drawFunc

Find the window reference coordinates with `self->calcRect()` or `self->calcBox()` in callback and limit the drawing range to `ExCairo cr(canvas, damage)`. See how to connect [9.23 for example.](#923-examples-and-a-minimal-app) to `ExDrawFunc` with member functions.

---
### 9.11. ExApp and the main loop (exapp.h)

#### 9.11.1. ExApp (Static Global Status)

```text
class ExApp {
public:
    static const char* appName;
    static ExWindow* mainWnd;
#ifdef WIN32
    static HINSTANCE hInstance;
    static HINSTANCE hPrevInstance;
    static LPSTR lpCmdLine;
    static int32 nCmdShow;
#endif
#ifdef __linux__
    static int32 argc;
    static char** argv;
#endif
#ifdef CONF_X11
    enum : int32 {
        WM_PROTOCOLS,
        WM_TAKE_FOCUS,
        WM_SAVE_YOURSELF,
        WM_DELETE_WINDOW,
        WM_MAX
    };
    struct EnvX11 {
        Atom wm_atom[WM_MAX];
        Display* display;
        Visual* visual;
        int32 screen;
        int32 depth;
        Window root;
        XImage* ximg;
    };
    static EnvX11 x11;
#endif
    static ExSize smSize;
    static ExTimer but_timer;
    static ExTimer key_timer;
    static uint64 key_flags;
    static uint32 key_state;
    static int32 button_x[2];
    static int32 button_y[2];
    static uint32 double_click_distance;
    static uint32 double_click_count;
    static uint32 button_react_delay;
    static uint64 button_click_time[2];
    static uint32 double_click_time;
    static uint32 button_number[2];
    static ExWidget* button_widget[2];
    static ExWindow* button_window[2];
#ifdef OSAL_WIN32
    static uint32 regAppMsgIndex;
#endif
    static void addCollectWidget(ExWidget* widget);
    static void addCollectWindow(ExWindow* window);
    static void collect();
    static void fini(int32 retCode);
#ifdef WIN32
    static void init(ExWatch* self, HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int32 nCmdShow);
#endif
#ifdef __linux__
    static void init(ExWatch* self, int argc, char* argv[]);
#endif
    static int32 runGui(ExWatch& gui, int32 (*entry)(void*), void* data = nullptr, size_t maxIomux = 256U);
    static bool initX11(ExWatch* watch);
    static bool finiX11(ExWatch* watch);
    static uint64 btnClickTime();
    static uint32& butRepeatCnt();
    static uint32& keyRepeatCnt();
};
```

Button and key repeat times are in milliseconds. `ex_but_timer_default_initial` and `ex_but_timer_default_repeat` set the initial delay and repetition period of the button. The keys use `ex_key_timer_default_initial` and `ex_key_timer_default_repeat`, as well as the `instant` family.

#### 9.11.2. Loop Function

```text
int32 ExMainLoop();
void ExQuitMainLoop();
#ifdef OSAL_WIN32
inline uint32 ExRegAppMessage();
#endif
```

`ExMainLoop()` runs the GUI loop of `exWatchDisp`. contact `ExQuitMainLoop()`. [`watch.beginModal(ctrl)`](../../refdoc/en/api/ExWatch.md#beginmodal) registers local control objects and passes the same watch and handle to respondents. `watch.runModal(ctrl)` distinguishes between the normal response of `watch.endModal(handle)` and the cancellation of `watch.cancelModal(handle)`. `ExApp::fini(retCode)` terminates the process after cleaning, so in the example of returning to `main()`, it cleans up directly to `ExFiniProcess()`.

#### 9.11.3. Flush in the main loop

[GUI Loops in ExWatch](../../../libex2/exwatch.cpp) processes up to 64 messages in `dispatch()` and executes up to 64 expired timer on a single iteration. If the main window exists, call `ExApp::mainWnd->flush()` and `ExApp::collect()`. At the end of the output, the next timer deadline is recalculated to set the I/O wait time. Call `ExApp::collect()` at the end of loop.

When handling the native windows of X11 directly, initialize the watch, prepare the display connection to `ExApp::initX11(&watch)`, clean up the window, and disconnect to `ExApp::finiX11(&watch)`.

The default `onExFlush()` in Windows handles GDI output after rendering. When outputting from Linux to a physical window, the app specifies `flushFunc` and passes the change area to X11 or framebuffer. With [EtHost](../../../libextk/ethost.h), you can leave this task to platform-specific implementations.

---
### 9.12. ExWatch (exwatch.h)

`ExWatch` inherits `ExThread` and manages timer sets and I/O monitoring. Linux uses epoll by default. There is also a handle standby path for `IOMUX_PPOLL` and Windows.

```text
static uint64 tickAppLaunch;
ExHookProc hookStartup;
ExHookProc hookProcess;
ExHookProc hookCleanup;
~ExWatch() noexcept override;
static constexpr size_t DefaultModalLimit = 8U;
explicit ExWatch(const char* name, size_t modalLimit = DefaultModalLimit) noexcept;
bool fini();
bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);
bool leave() const;
bool enter() const;
bool isOwner() const noexcept;
bool wakeup() const;
uint32 setHalt(uint32 r = Ex_Halt);
uint32 getHalt() const;
uint64 getTick() const;
uint32 getTickMs() const;
uint32 onWake(ExWatch*, const epoll_event* ev);
uint32 proc(const ExThread* const self);
uint32 process(uint32 hook = ExHookProc::Process);
uint32 guiloop(uint32 hook = ExHookProc::Process);
[[nodiscard]] ExModalHandle beginModal(ExModalCtrl& ctrl);
[[nodiscard]] ExModalResult runModal(ExModalCtrl& ctrl);
[[nodiscard]] bool endModal(ExModalHandle handle, void* value = nullptr);
[[nodiscard]] bool cancelModal(ExModalHandle handle);
size_t modalDepth() const noexcept;
size_t modalLimit() const noexcept;
size_t modalPeak() const noexcept;
bool ioAdd(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
bool ioMod(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
bool ioDel(const ExIoFd mux_fd);

extern ExWatch* exWatchMain;
extern ExWatch* exWatchLast;
extern ExWatch* exWatchDisp;
enum class ExModalEnd : uint8 {
    Pending, Answered, Cancelled, Halted, Invalid, DepthLimit
};
struct ExModalResult { ExModalEnd end; void* value; };
struct ExModalCtrl {
    ExModalCtrl() noexcept;
    ~ExModalCtrl() noexcept;
    ExModalEnd status() const noexcept;
};
```

`ExHookProc`, `Startup`, `Process`, `Cleanup` are the steps of each hook. The default for `hookProcess` is `ExWatch::process`. The default event for `ioAdd()` and `ioMod()` is `EPOLLIN | EPOLLERR`. Turn off surveillance with `ioDel()`.

`ExApp::init()` registers the first thread in Main Watch. When calling [`ExApp::runGui()`](../../refdoc/en/api/ExApp.md#rungui), `exWatchMain` handles a common input and output, and `exWatchLast` and `exWatchDisp` point to the GUI thread's watch. The GUI entry function already holds the watch lock. [`isOwner()`](../../refdoc/en/api/ExWatch.md#isowner) checks whether the call thread holds the lock. `getTick()` is in microseconds and `getTickMs()` is in milliseconds.

---
### 9.13. ExTimer (extimer.h)

[ExTimer](../../refdoc/en/api/ExTimer.md) runs in the event loop of `ExWatch`. The address of the registered timer must be maintained, so copying and moving is prohibited.

```text
const void* object;
union {
    mutable uint64 u64[4];
    mutable uint32 u32[8];
    mutable void* ptr[4];
};
template <typename T> T& userdata_of() const;
~ExTimer() noexcept override;
explicit ExTimer() noexcept;
ExTimer(const ExTimer&) = delete;
ExTimer& operator=(const ExTimer&) = delete;
ExTimer(ExTimer&&) = delete;
ExTimer& operator=(ExTimer&&) = delete;
void fini();
void setup(ExWatch* watch, const ExCallback& callback, const void* object = nullptr);
void init(ExWatch* watch, uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, ExWidget* widget);
void init(ExWatch* watch, uint32(*f)(void*, ExTimer*, ExCbInfo*), void* d);
template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d);
template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*));
template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d, B* obj);
template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*), B* obj);
template <typename A, typename B, typename C>
void initBound(ExWatch* watch, A* receiver, uint32(A::*method)(B*, C*));
template <typename A, typename B, typename C>
void initBound(ExWatch* watch, const ExWeakLife& life, A* receiver,
               uint32(A::*method)(B*, C*));
bool isActive() const noexcept;
void stop();
void start(uint32 initial, uint32 repeat = 0U);
uint64 tick() const;
operator uint64 () const;
```

- `init()` and `setup()` register their own managed callbacks. If `watch` is `nullptr`, use `exWatchLast`. If you omit an object from `init()`, callback receives `ExTimer*` or `ExObject*`. If you specify an object, you must be able to convert it to the pointer format of callback, and if you pass an empty pointer, you unregister with `fini()`. `setup()` requires the caller to match the type of the object.
- `ExCbInfo::timer()` returns the timer contained in `Ex_CbTimer` to `data`, and other events return `nullptr`. [timer regression test](../../../appdemo/tests/watch_timer.cpp) checks to see if it can distinguish the expired timer even if it passes a widget to the same callback.
- `initBound()` uses the receiver's `lifetime()` or the weakest token specified. Callback gets `ExTimer*` and `ExCbInfo*`. If the receiver is invalidated, the reservation will be cancelled and it will not work if you call `start()` until you reset it.
- `start(initial, repeat)`'s argument is milliseconds. If `repeat` is 0, run only once. The `tick()` is the time of the connected watch, the `uint64` conversion is the stored expiry time, and they are all microseconds. Use the `tick()` only while the watch is connected.
- Make sure that `isActive()` is registered in the timer set. The registration will be unregistered just before executing the expiry callback. Calling `stop()`, `start()`, or `fini()` in callback cancels an existing recurring reservation.
- If you return `Ex_Remove` or `Ex_Break`, the auto-repeat ends and `Ex_Halt` requests to stop watching. You can also use local timer if you clean it up before watch. `stop()` cancels bookings only, and `fini()` also unlinks lifetime connections and watch references.

---
### 9.14. Messages (exmessage.h)

#### 9.14.1. ExMsg

```text
struct ExMsg {
    HWND hwnd;
    int32 message;
    uint32 wParam;
    int64 lParam;
    int64 lResult;
    uint32 time;
    uint32 flag;
    ExPoint pt;
    ExSize sz;
    uint64 u64[8];
    ExObject* emitter;
    ExObject* collector;
    void* data;
    ExMsg() noexcept;
    ExMsg(HWND hwnd, int32 message = 0, uint32 wParam = 0U, int64 lParam = 0LL) noexcept;
    ExMsg(const ExMsg&) noexcept = default;
    ExMsg& operator = (const ExMsg&) noexcept = default;
    ExMsg& set(HWND wnd, int32 msg, int32 wpa, int64 lpa) noexcept;
    void clear() noexcept;
};
```

`ExMsg()` initializes the field into `None` and 0, the board pointer. `set()` only updates the target, type, `wParam`, `lParam`, so call `clear()` to reuse the entire message.

Linux defines the `WM_CREATE`, `WM_DESTROY`, `WM_SIZE`, `WM_PAINT`, `WM_CLOSE`, `WM_QUIT`, `WM_KEYDOWN`, `WM_KEYUP`, `WM_CHAR`, `WM_MOUSEMOVE`, `WM_LBUTTONDOWN` ... `WM_MBUTTONDBLCLK`, `WM_APP` and `VK_*` key codes as the same values as Win32. `MSG` structure is also defined.

Internal messages are `WM_CbRemove`, `WM_ExEvEmit` and `WM_ExEvWake`. `flag`'s `Ex_PtrCancelled` indicates a pointer cancel, while `Ex_PtrModShift` and `Ex_PtrModCtrl` in `wParam` in the pointer message indicate an auxiliary key.

#### 9.14.2. Message Queue

```text
class ExMsgFifo : public tmemfifo<ExMsg, 256U> {
public:
    bool enter() const;
    bool leave() const;
    ~ExMsgFifo() noexcept;
    ExMsgFifo() noexcept;
    bool post(const ExMsg& em, bool mergeMoves = false, const ExWeakLife* context = nullptr);
    ExMsg* getMessage(ExMsg* const em = nullptr);
    ExMsg* seekMessage(const size_t seek = 0UL);
    ExMsg* emitMessage(const ExMsg* const em = nullptr);
    ExMsg* emitMessage(HWND hwnd, int32 message, uint32 wParam = 0U, int64 lParam = 0LL);
    uint32 filter(const int32 msg_min, const int32 msg_max);
    uint32 filter(int32 msg_min, int32 msg_max, HWND hwnd);
};
extern ExMsgFifo exMsgList;
bool ExPostMessage(const ExMsg& em, bool mergeMoves = false);
bool ExPostMessage(const ExMsg& em, const ExWeakLife& receiver);
ExMsg* ExEmitMessage(const ExMsg* const em = nullptr);
ExMsg* ExEmitMessage(int32 message, uint32 wParam, int64 lParam = 0LL);
ExMsg* ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y);
ExMsg* ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers);
#ifdef __linux__
bool PostMessage(HWND hwnd, int32 message, uint32 wparam = 0U, int64 lparam = 0LL);
#endif
#ifdef WIN32
MSG* ExPeekMessage(MSG* msg = nullptr);
#endif
#ifdef __linux__
ExMsg* ExPeekMessage(ExMsg* em = nullptr);
#endif
```

- The [ExMsgFifo](../../refdoc/en/api/ExMsgFifo.md) uses 256 slots. `post()` returns `false` if it cannot be copied or if the passed token has already expired. [ExPostMessage()](../../refdoc/en/api/Global.md#expostmessage) will fail if `exWatchDisp` is empty. When you put a message in the queue, it wakes up `exWatchDisp`.
- You can only merge successive `WM_MOUSEMOVE`s that allow `mergeMoves`. The window, generator, helper key, button status, and flag must be the same, and there must be no life-time token, separate data, and no object to be collected. The second `ExPostMessage()` overload checks the lifetime and does not merge the movement.
- `seekMessage()` skips expired items and looks up in a valid order. `getMessage(&copy)` copies the valid items out. do not store return pointers pointing to internal slots.
- `filter()` contains both ends of the range and replaces the target message with `WM_NULL`. Passing a handle is limited to that window, and the main window also includes messages sent to `None`. `ExEmitMessage()` and `ExEmitPtrMsg()` are ready for `exWatchDisp`.

---
### 9.15. Threads and synchronization (exthread.h, exevent.h)

#### 9.15.1. ExThread

```text
class ExThread : public ExObject {
public:
    const char* name;
    enum Attr { Detached = 0, Joinable = 1 };
    enum Prio { PrioLow, PrioNormal, PrioHigh, PrioUrgent };  // Linux
    class Proc;
    enum class State : uint8 { Idle, Borrowed, Joinable, Detached };
    State getState() const noexcept;
    using Mutex = ExMutex;

    explicit ExThread(const char* name) noexcept;
    bool create(const Proc& proc, size_t stacksize = 1048576UL, bool joinable = true);
    bool join(uint wait = 4000U);
#ifdef WIN32
    DWORD id() const noexcept;
    static void exit(DWORD dwExitCode);
    int32 getPriority() const noexcept;
    int32 setPriority(int32 priority);
#else
    pthread_t id() const noexcept;
    static void exit(void* retval);
#endif
    static ExThread* self() noexcept;           // Current thread stored in TLS
    static ExThread* getTlsSelf() noexcept;
    static void setTlsSelf(ExThread* self) noexcept;
};
using ExThreadMutex = ExMutex;
#define ExThreadExit ExThread::exit
#define ExThreadSelf ExThread::self

extern const char* exModulePath;
extern const char* exModuleName;
bool   ExInitProcess(ExWatch* self, const char* pathname = nullptr);
void   ExFiniProcess();
void   ExGetCurrentTime(ExTimeVal* result) noexcept;
uint64 ExThreadGetTime() noexcept;
```

Create `ExThread worker("worker")` and start with `worker.create(ExThread::Proc(this, &MyObj::run))`. The receiver must be alive until the end of the `uint32 MyObj::run(const ExThread*)` callback. Check and clean the `join()` result for the thread to join. `ExThread::self()` looks up the TLS of the current thread.

On Windows, if `join()` returns `false` with timeout, it retains the handle, so you can wait again. Linux ignores `wait`. You can check the status transition and the process registration and release conditions in [ExThread API](../../refdoc/en/api/ExThread.md).

#### 9.15.2. ExEvent / ExMutex / ExAutoLock

```text
class ExEvent {
public:
    explicit ExEvent() noexcept;
    ~ExEvent() noexcept;
    bool init() noexcept;
    void fini() noexcept;
    bool signal() const;                    // setEvent(1)
    bool reset() const;                     // getEvent()
    bool getEvent(uint64* u64 = nullptr) const;
    bool setEvent(uint64 u64 = 1UL) const;
    bool isSignaled() const;
#ifdef WIN32
    operator HANDLE () const;
#else
    operator int32 () const;
#endif
};

class ExMutex {
public:
    explicit ExMutex() noexcept;
    ~ExMutex() noexcept;
    bool lock() const noexcept;
    bool trylock() const noexcept;
    bool unlock() const noexcept;
    bool isowner() const noexcept;
};

class ExAutoLock {         // RAII
public:
    explicit ExAutoLock(const ExMutex& mutex) noexcept;
    ~ExAutoLock() noexcept;
    ExAutoLock(const ExAutoLock&) = delete;
    ExAutoLock& operator = (const ExAutoLock&) = delete;
};
```

[ExEvent](../../refdoc/en/api/ExEvent.md) uses the `eventfd` event handle on Linux and Windows. `signal()` adds 1 and `setEvent(n)` adds the specified value. `isSignaled()` checks the status without consuming. `getEvent(&count)` reads the cumulative value, emptys the signal, and `reset()` discards the value. On Linux, when you read with no signal, you wait, so check the ready state and configure it to be handled by one consumer.

[ExMutex](../../refdoc/en/api/ExMutex.md) allows reentry of proprietary thread. `ExThread::Mutex` and `ExThreadMutex` are the same. Use `trylock()` when trying to lock without waiting. The range-based lock uses `ExAutoLock` and stops running if the lock or release fails.

---
### 9.16. ExImage and color macros (eximage.h)

#### 9.16.1. ExImage

```text
class ExImage : public ExObject {
public:
    uint32 type;
    int32 bpp;
    int32 bpl;
    int32 width;
    int32 height;
    uint32 format;
    uint32 chroma;
    uint32 flags;
    uint8* bits;
    cr_surface_t* crs;
    ~ExImage() noexcept override;
    explicit ExImage() noexcept;
    static ExImage* create(int32 width, int32 height, uint32 type);
    bool init(int32 width, int32 height, uint32 type);
    bool load(const char* fname, bool query = false);
    size_t getBitsSize() const noexcept;
    bool loadFd(ExIoFd file, uint32 imageFormat, bool query = false);
    bool savePng(const char* fname) const;
    bool savePngFd(ExIoFd file) const;
    bool getPixel(int32 x, int32 y, uint32& argb) const noexcept;
    bool setPixel(int32 x, int32 y, uint32 argb) noexcept;
    bool fill(uint32 argb) noexcept;
    bool makeTrans(uint32 transColor) noexcept;
    bool makeGhost() noexcept;
    bool applyOpacity(uint8 opacity) noexcept;
    bool grayscale() noexcept;
    bool invert() noexcept;
    bool flip(bool horizontal, bool vertical) noexcept;
    bool scaleFrom(const ExImage& src, const ExBox* area = nullptr) noexcept;
    bool rotateFrom(const ExImage& src, int32 degrees) noexcept;
    void clear();
    void fillBoxAlphaEx(const ExBox* box, uint8 alpha, uint8 a_out);
    void fillBoxAlpha(const ExBox* box, uint8 alpha);
    void fillBoxRgbEx(const ExBox* box, uint32 rgb, uint32 rgb_out);
    void fillBoxRgb(const ExBox* box, uint32 rgb);
    void fillBoxEx(const ExBox* box, uint32 color, uint32 c_out);
    void fillBox(const ExBox* box, uint32 color);
    void drawBox(const ExBox* box, uint32 color);
    void blit(int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    void blitRgb(int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    void blitAlpha(int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    void blitAlphaOver(int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    static void Blit(ExImage* dstimg, int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    static void BlitRgb(ExImage* dstimg, int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    static void BlitAlpha(ExImage* dstimg, int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    static void BlitAlphaOver(ExImage* dstimg, int32 dx, int32 dy, int32 w, int32 h, const ExImage* srcimg, int32 sx, int32 sy);
    static int32 getBitsPerPixel(uint32 type) noexcept;
    static int32 getBytesPerLine(int32 w, int32 bpp) noexcept;
};
```

`bits` is the pixel data, `bpl` is the number of bytes in a row aligned to the 32-bit boundary, and `crs` is the surface used by renderer. `getBitsSize()` returns the product of `bpl` and `height`. `blitRgb()` copies the entire ARGB, `blitAlpha()` copies only the alpha, and `blitAlphaOver()` composites the alpha.

[eximage.cpp](../../../libex2/eximage.cpp)'s `load()` selects PNG, BMP, and JPEG loaders based on their extension. `query = true` will only search for information. After reading the pixel, apply the alpha dictionary multiplication to the 32bpp `Ex_IMAGE_DIRECT_8888` PNG. `loadFd()` and `savePngFd()` are used by the caller to open `ExIoFd`. `makeTrans()` makes the color key transparent, and `makeGhost()` multiplies all components by 128/255. Compare conversion and performance in [ExImage and EXGL](09_ExRender_With_ExImage_And_EXGL.md).

#### 9.16.2. Pixel Format

| Constant | Value | Layout | bpp |
|---|---|---|---|
| `Ex_IMAGE_DIRECT_8888` | 0x20 | AARRGGBB | 32 |
| `Ex_IMAGE_DIRECT_888` | 0x21 | RRGGBB | 24 |
| `Ex_IMAGE_DIRECT_565` | 0x22 | RGB565 | 16 |
| `Ex_IMAGE_DIRECT_555` | 0x23 | xRGB555 | 15 |
| `Ex_IMAGE_DIRECT_444` | 0x24 | xRGB444 | 12 |
| `Ex_IMAGE_DIRECT_4444` | 0x25 | ARGB4444 | 16 |
| `Ex_IMAGE_DIRECT_1555` | 0x26 | ARGB1555 | 16 |

`Ex_IMM_BMP`(0) `GIF` `JPG` `PCX` `TGA` `PNG`(5) `TIFF` `XBM` `PHIMAGE` and load options `Ex_IMM_LOAD`, `Ex_IMM_QUERY`,.

#### 9.16.3. Color macro (uint32 = 0xAARRGGB)

| Category | Macro |
|---|---|
| Create | `ExRGB(r,g,b)`, `ExRGBA(r,g,b,a)`, `ExARGB(a,r,g,b)`, `ExGray(v)`/`ExGrey(v)`, `ExCMY`, `ExCMYK` |
| Decomposition | `ExRValue(c)`, `ExGValue(c)`, `ExBValue(c)`, `ExAValue(c)`, `ExGrayValue(c)` |
| Operation | `ExLighterColor(c)`, `ExDarkerColor(c)`, `ExALighterColor`, `ExADarkerColor`, `ExAverageColor(a,b)` |
| 16-bit conversion | `Ex565to8888`, `Ex8888to565`, `ExRGB565`, `Ex555to8888`, `Ex8888to555`, `ExRGB555`, `Ex1555to8888`, `Ex8888to1555`, `ExRGB1555`, `Ex444to8888`, `Ex8888to444`, `ExRGB444`, `Ex4444to8888`, `Ex8888to4444`, `ExRGB4444` |
| 16-bit decomposition | `ExRedValue565`, `Value565`, `Value555`, `Value1555`, `Value444`, `Value4444` series of RGB channels and `ExAlphaValue1555`, `ExAlphaValue4444` etc. |
| Other | `_ExSWAPRGB(c)` (R  B exchange), `ExCalcPercentage(a,b)` (16.16 fixed point a/b percentage) |

---
### 9.17. Cairo wrapper (excairo.h)

#### 9.17.1. `cr_*` Alias

This is the declaration that replaced the `cairo_` prefix of the Cairo API with `cr_` (`cr_t`, `cr_surface_t`, `cr_pattern_t`, `cr_matrix_t`, `cr_region_t`, `cr_font_face_t`, etc.).
Provides context, path, fill/line, clip, font/text, surface, pattern, matrix, and region functions in the same sense as Cairo.

```text
cr_t* cr_create(cr_surface_t* target);
void cr_set_source_rgb(cr_t* cr, float64 red, float64 green, float64 blue);
void cr_rectangle(cr_t* cr, float64 x, float64 y, float64 width, float64 height);
void cr_fill(cr_t* cr);
bool cr_write_to_png(cr_t* cr, const char* filename);
```

`FD8V()` divides the value of `int32` or `uint32` by 255. Returns `float32` on Windows and `float64` on Linux.

#### 9.17.2. ExCairo

This is a helper in `drawFunc`. When creating, move `cairo_save` to `-canvas->origin` and clip to the damage region. Return to `cairo_restore` when destroyed.

```text
class ExCairo {
public:
    struct Face {
        cr_font_face_t* crf;
        ft_face_t* ftFace;
        static void finiFtLib();
        static void initFtLib();
        bool load(const char* path, const char* name);
        void destroy();
    };
    struct Color {
        float64 a, r, g, b;
        Color() noexcept;
        Color(float64 f) noexcept;
        Color(float64 r, float64 g, float64 b) noexcept;
        Color(float64 r, float64 g, float64 b, float64 a) noexcept;
        void set(float64 r, float64 g, float64 b) noexcept;
        void set(float64 r, float64 g, float64 b, float64 a) noexcept;
        void setv(int32 r, int32 g, int32 b) noexcept;
        void setv(int32 r, int32 g, int32 b, int32 a) noexcept;
        void setv(uint32 rgb) noexcept;
    };
    struct Point {
        float64 x, y;
        Point() noexcept;
        Point(float64 f) noexcept;
        Point(float64 x, float64 y) noexcept;
        Point(int32 x, int32 y) noexcept;
        void set(float64 x, float64 y) noexcept;
        void set(int32 x, int32 y) noexcept;
    };
    struct Size {
        float64 w, h;
        Size() noexcept;
        Size(float64 f) noexcept;
        Size(float64 w, float64 h) noexcept;
        Size(int32 w, int32 h) noexcept;
        void set(float64 w, float64 h) noexcept;
        void set(int32 w, int32 h) noexcept;
    };
    struct Rect {
        union {
            struct { float64 x, y, w, h; };
            struct { Point pt; Size sz; } u;
        };
        Rect() noexcept;
        Rect(ExRect rc) noexcept;
        Rect(int32 x, int32 y, int32 w, int32 h) noexcept;
        Rect(float64 x, float64 y, float64 w, float64 h) noexcept;
        void set(ExRect rc) noexcept;
        void set(int32 x, int32 y, int32 w, int32 h) noexcept;
        void set(float64 x, float64 y, float64 w, float64 h) noexcept;
        Point p2() const;
    };
    struct Box {
        union {
            struct { float64 l, t, r, b; };
            struct { Point p1, p2; } u;
        };
        Box() noexcept;
        Box(ExBox bx) noexcept;
        Box(int32 l, int32 t, int32 r, int32 b) noexcept;
        Box(float64 l, float64 t, float64 r, float64 b) noexcept;
        float64 width() const;
        float64 height() const;
        void set(ExBox bx) noexcept;
        void set(int32 l, int32 t, int32 r, int32 b) noexcept;
        void set(float64 l, float64 t, float64 r, float64 b) noexcept;
    };
    ~ExCairo() noexcept;
    ExCairo(const ExCanvas* const canvas, const ExRegion* const damage) noexcept;
    operator cr_t* () const noexcept;
    cr_t* cr() const noexcept;
    void fill_rect_rgba(const Rect& r, const Color& c);
    void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);
    static void text_extent(cr_t* cr, cr_font_face_t* crf, float64 size,
                            const char* utf8, cr_text_extents_t* te);
    static const uint32 Left = (1U << 0);
    static const uint32 Right = (2U << 0);
    static const uint32 Center = (0U << 0);
    static const uint32 Top = (1U << 2);
    static const uint32 Bottom = (2U << 2);
    static const uint32 VCenter = (0U << 2);
    static Point text_align(const cr_font_extents_t& fe, const cr_text_extents_t& te,
                            const Rect& r, uint32 align = 0U);
    Point text_align(const char* utf8, const Rect& r, uint32 align = 0U);
    void show_text(const char* utf8, const Color& c, const Rect& r, uint32 align = 0U);
    void show_text(const char* utf8, const Color& c, const Point& p);
    void show_text(const char* utf8, float64 r, float64 g, float64 b, float64 x, float64 y);
    void set_font(cr_font_face_t* font, float64 size);
};
```

`Color` constructors are red, green, blue, and alpha. `setv()` sets an 8-bit channel value. Text alignment combines horizontal and vertical flags. `Center` and `VCenter` are both 0.

---
### 9.18. Memory utilities (exmemory.h)

#### 9.18.1. Tmemfifo

Fixed size circular FIFO. No dynamic allocations.

```text
template <typename T, size_t Capacity = 64UL>
class tmemfifo {
public:
    tmemfifo() noexcept;
    size_t size() const;
    size_t capacity() const;
    size_t spare() const;
    bool is_full() const;
    bool empty() const;
    void clear();
    T& at(size_t i);
    T& head();
    T& tail();
    const T& at(size_t i) const;
    const T& head() const;
    const T& tail() const;
    T& pull_head();
    T& push_tail();
    size_t truncat2(size_t len);
    size_t peek(T* const buf, size_t len) const;
    size_t pull(T* const buf, size_t len);
    size_t push(const T* const buf, size_t len);
};
```

Before calling `push_tail()` and `pull_head()`, make sure that you have empty space and data respectively. `push()` and `pull()` return the actual number of treatments. `peek()` retains the data, and `truncat2()` discards the number specified in front of it.

#### 9.18.2. Function

```text
#ifdef WIN32
void* ExShmemCreate(size_t size, const char* name);
int32 ExShmemDestroy(void* addr);
#endif
void* ExHeapAllocate(size_t size);
void ExHeapDeallocate(void* ptr);
template <typename T> struct ExHeapManager {
    static T* allocate(size_t num_entry);
    static void deallocate(void* ptr);
};
inline void exbcopy(const void* src_ptr, void* dst_ptr, size_t n_bytes);
inline void exmemmove(void* dst_ptr, const void* src_ptr, size_t n_bytes);
inline void* exmemdup(const void* mem, size_t n_bytes);
inline char* exstrdup(const char* mbs);
inline wchar* exwcsdup(const wchar* wcs);
inline void* exmemset4(void* dst_ptr, uint32 set_val, size_t n_bytes);
inline void* exmemcpy4(void* dst_ptr, const void* src_ptr, size_t n_bytes);
inline void* exmemmov4(void* dst_ptr, const void* src_ptr, size_t n_bytes);
inline int32 exmemcmp4(const void* buf1, const void* buf2, size_t n_bytes);
inline uint32 exmemsum4(const void* data, size_t n_bytes);
inline uint8 exmemsum(const void* data, size_t n_bytes);
extern char* exstrcpy(char* __restrict __dest, const char* __restrict __src);
extern char* exstrncpy(char* __restrict __dest, const char* __restrict __src, size_t __n);
extern char* exstrcat(char* __restrict __dest, const char* __restrict __src);
extern char* exstrncat(char* __restrict __dest, const char* __restrict __src, size_t __n);
extern int exstrcmp(const char* __s1, const char* __s2);
extern int exstrncmp(const char* __s1, const char* __s2, size_t __n);
```

`exbcopy()` is the original, the target order, and `exmemmove()` is the target, the original order. Specify the number of bytes in the `exmemset4()` and 4 bytes unit functions.

---
### 9.19. Strings, encoding, and tools (exiconv.h, extools.h)

#### 9.19.1. Exiconv.h

```text
class ExCPACP0 {
public:
    union {
        char* mbs;
        wchar* wcs;
    };
    ~ExCPACP0();
    ExCPACP0(const char* src);
    ExCPACP0(const wchar* src);
    operator char* ();
    operator wchar* ();
};
class ExCPUTF8 {
public:
    union {
        char* mbs;
        wchar* wcs;
    };
    ~ExCPUTF8();
    ExCPUTF8(const char* src);
    ExCPUTF8(const wchar* src);
    operator char* ();
    operator wchar* ();
};
int32 mbs2wcs(wchar* wcs, int wcslen, const char* src, int srclen, uint codepage);
int32 wcs2mbs(char* mbs, int mbslen, const wchar* src, int srclen, uint codepage);
const char* wcs2utf8(const ucs2_t* wcs);
const char* wcs2utf8(const ucs4_t* wcs);
int32 strsplit(char** const toc, const int tno, char* src, const char del);
char* strltrim(char* src, const char* const tch);
char* strrtrim(char* src, const char* const tch);
char* strtrim(char* const src, const char* const tch);
```

`ExCPACP0` and `ExCPUTF8` support system code pages and UTF-8 conversions, respectively. `wcs2utf8()` uses an internal static buffer, so to keep the result, copy it before the next call. `strsplit()` modifies the original string.

#### 9.19.2. Extools.h

```text
bool system1(const char* const command);
template <typename... Args>
bool systemf(const char* const fmt, Args&&... arg);
inline int8 atoi8(const char* const str);
inline uint8 atou8(const char* const str);
inline int16 atoi16(const char* const str);
inline uint16 atou16(const char* const str);
inline int32 atoi32(const char* const str);
inline uint32 atou32(const char* const str);
inline int64 atoi64(const char* const str);
inline uint64 atou64(const char* const str);
inline float32 atof32(const char* const str);
inline float64 atof64(const char* const str);
inline float32 absf32(const float32 value);
inline float64 absf64(const float64 value);
inline const char* tstrchr(const char* const sp, const char ch);
inline size_t tstrchrnul_u64(const char* const sp, const char ch);
inline ssize_t tstrchrnul_i64(const char* const sp, const char ch);

template <size_t Size>
class tstring : public std::array<char, Size> {
public:
    operator const char*() const;
    char* ptr() const;
    char* ptr(size_t i);
    int32 ssize() const;
    char& at(const int32 idx);
    const char& at(const int32 idx) const;
};
template <size_t Size=32UL>
class ttocken : public std::array<char*, Size> {
public:
    ttocken() noexcept;
    size_t strsplit(char* src, const char del);
    size_t getTockenCount() const;
    char* get(const int32 i);
    const char* get(const int32 i) const;
    char& get(const int32 i, const int32 j);
    const char& get(const int32 i, const int32 j) const;
};
```

`systemf()`'s command buffer is 1,024 bytes. The number conversion function identifies the input pointer as `exassert2()`, so pass a valid string. `tstring` and `ttocken` are fixed buffers in size, and `at()` and `get()` of `const` objects return read-only references or pointers.

---
### 9.20. Debugging (exdebug.h)

```text
extern int32 dprint_charset;
extern std::atomic<int32> dprint_verbose;
extern int32 (*ex_dprint_appinfo)(char* const mbs, const int32 len);
extern int32 (*ex_dprint_handler)(const int32 lvl, const char* mbs);
int32 debug_vprintf(int32 lvl, const wchar* fmt, va_list arg);
int32 debug_vprintf(int32 lvl, const char* fmt, va_list arg);
void debug_print(int32 lvl, const wchar* fmt, ...);
void debug_print(int32 lvl, const char* fmt, ...);
void debug_print(const wchar* fmt, ...);
void debug_print(const char* fmt, ...);
inline void exassert2(bool expr, const char* msg = "THROW");
extern int32 (*ex_error_handler)(const char* mbs);
int32 exerror(const wchar* fmt, ...);
int32 exerror(const char* fmt, ...);
const char* exstrerr();
```

Set the log level and output path in [exdebug.h](../../../libex2/exdebug.h). `dprint_charset` defaults to `CP_UTF8` and `dprint_verbose` defaults to 999. Changed `dprint_verbose` to an atomic type so that both threads can read and write log levels. Use `dprint_verbose.load()` to copy values or pass them to a variable argument.

| Item | Behavior |
|---|---|
| `dprint()` | When `DPRINT` is defined, connect to `debug_print()`. |
| `dprint0()`, `dprint1()` | Each call is omitted or `debug_print()` is called. |
| `exassert()` | Check the condition and print the diagnosis if it fails. |
| `exassert2()` | If it fails, it traps on Linux, and Windows requests a debug abort. |
| `exassertstatic()` | Checks the conditions when compiling. |
| `exerror()`, `exstrerr()` | Record errors or query error strings. |

---
### 9.21. Other APIs

#### 9.21.1. Window procedure (exwproc.h)

```text
struct ExWindowMap : public std::map<const HWND, const ExWindow*> {
    bool detach(const HWND hwnd);
    bool attach(const HWND hwnd, const ExWindow* window);
    ExWindow* search(const HWND hwnd) const;
};
extern ExWindowMap exWndProcMap;
uint32 ProcWndEvent(ExWindow* window, ExCbInfo* cbinfo);
int64 DefWndProc(ExMsg& em);
#ifdef WIN32
LRESULT CALLBACK DefWndProc(HWND, UINT, WPARAM, LPARAM);
#endif
```

`exWndProcMap` connects the registered handle to `ExWindow`. If you keep the pointer returned by `search()` in an asynchronous operation, keep the lifetime separately.

#### 9.21.2. Win32 GDI wrapper (exgdiobj.h, WIN32 only)

There are `ExGdiObj`, `ExGdiBmp`, `ExGdiBrush`, `ExGdiFont`, `ExGdiPen`, `ExGdiDC`, `ExWndDC` and `ExMemDC`. Check [exgdiobj.h](../../../libex2/exgdiobj.h) for overloading of handle connections, object creation and release, and bitmap copy function `ExBmpBlt()`.

---
### 9.22. Toolkit and builder (extk.h, etbuilder.h)

Select the widget for [libextk's Class Layer](../../refdoc/en/api/ClassHierarchy.md#libextk). [EtButton](../../refdoc/en/api/EtButton.md) and XML's `<Button>`, `EtXmlButton` is a separate type. The default C++ button inherits directly from `ExWidget`, and the XML button uses the properties and events of [EtWidget](../../../libextk/etwidget.h).

| Tasks | header and entry point |
|---|---|
| Button creation and selection | [etbutton.h](../../../libextk/etbutton.h) `EtButton::init()` and [etbuttongroup.h](../../../libextk/etbuttongroup.h) `EtButtonGroup::addButton()`. |
| Display Layout | [EtLayout](../../refdoc/en/api/EtLayout.md) places the borrowed widget. There is a stack of horizontal/vertical/stack placements. |
| Dialogue and list view | [EtDialog](../../refdoc/en/api/EtDialog.md), [EtListView](../../refdoc/en/api/EtListView.md) and [EtListModel](../../refdoc/en/api/EtListModel.md). |
| Text input and worker thread output | [EtTextField](../../../libextk/ettextfield.h) gets one line input. [EtSurface](../../refdoc/en/api/EtSurface.md) passes the finished frame from the worker thread to the GUI. |
| XML validation and widget generation | [etdoc.h](../../../libextk/etdoc.h)'s `EtModel` checks the document and `EtDoc` creates a screen under the parent widget. |
| Project display and code generation | [EtProject](../../../libextk/etproject.h) reads the project and [EtProjectView](../../../libextk/etprojectview.h) configures the screen. Create a C++ output file with [EtCodegen](../../../libextk/etcodegen.h). |

The following are the button API provided by [extk.h](../../../libextk/extk.h) and the host API of [ethost.h](../../../libextk/ethost.h).

```text
// EtButton
uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
const char* getText() const noexcept;
void setText(const char* text);
void setEnabled(bool enable);
bool isEnabled() const noexcept;
template <typename A>
ExLink linkGroup(const ExWeakLife& life, A* receiver,
                 uint32(A::*method)(ExWidget*, ExCbInfo*));

// EtButtonGroup
bool addButton(EtButton* button, int32 id);
void setExclusive(bool enabled);
bool setCheckedId(int32 id, bool checked = true);
int32 checkedId() const noexcept;
bool isChecked(int32 id) const noexcept;

// EtHost
bool open(const std::string& title, int32 w, int32 h, uint32 flags = 0U);
ExWindow* window() const noexcept;
bool resizeHeadless(int32 w, int32 h);
bool renderPng(const std::string& path);
int run();
void quit(int rc = 0);
int finish(int rc);
```

General apps register in groups with [addButton()](../../refdoc/en/api/EtButtonGroup.md#addbutton). Custom groups are available with [linkGroup()](../../refdoc/en/api/EtButton.md#linkgroup). If a button has a valid group connection, the second registration returns an empty handle.

[etbuilder.h](../../../libextk/etbuilder.h) includes `extk.h` and a host, XML, project, and code generation header. Below are the declarations used for screen loading and project configuration.

```text
// EtModel
static bool parseFile(const std::string& path, EtModel& out);
static bool parseString(const std::string& xml, const std::string& baseDir, EtModel& out);
bool ok() const noexcept;
std::string report() const;

// EtDoc
bool load(const std::string& path, ExWidget* parent);
bool build(const EtModel& model, ExWidget* parent);
bool buildIsolated(const EtModel& model, ExWidget* parent);
void unload();
EtScreen* screen() const noexcept;
EtWidget* find(const std::string& id) const;
template <typename T> T* get(const std::string& id) const;

// EtProject
static bool load(const std::string& file, EtProject& out, std::string& err);

// EtProjectView
bool build(const EtProject& project, ExWidget* parent, std::string& err,
           int32 width = 0, int32 height = 0);
bool openDialog(const std::string& id, std::string& err);
void reset();

// EtCodegen
static bool generate(const EtModel& model, const EtCodegenOptions& opt,
                     std::vector<EtCodegenFile>& files, std::string& err);
```

When using the `buildIsolated()`, pass the parents connected to the live `ExWindow`. Manage resource ranges in the generated screen tree. Check out [extkbldr Manual](../../refdoc/en/app/extkbldr.md) to edit and preview your files.

---
### 9.23. Examples and a minimal app

#### 9.23.1. Apps that only use libex2

This example draws three frames from the memory canvas and exits. No need for a separate X server or framebuffer device. Connect `ExWindow` with timer with `ExTimer::initBound()` and make sure there is a real change zone with `render(painted)`. This outputs the processing results to the terminal, so it does not create a native window or specify `ExApp::mainWnd`.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <ex2.h>
#include <cstdio>

struct Demo : ExWindow {
    ExTimer tick;
    int frames = 0;

    void draw(ExCanvas* target, const ExWgtRes* self, const ExRegion* damage) {
        ExCairo cr(target, damage);
        cr.fill_rect_rgba(self->calcRect(), ExCairo::Color(0.1, 0.1, frames * 0.2));
    }

    uint32 onTick(ExTimer*, ExCbInfo*) {
        ++frames;
        damage();
        ExRegion painted;
        render(painted);
        std::printf("frame=%d painted=%d\n", frames, !painted.empty());
        if (frames == 3) {
            ExQuitMainLoop();
            return Ex_Remove;
        }
        return Ex_Continue;
    }
};

int main(int argc, char* argv[]) {
    ExWatch watch("demo");
    ExApp::init(&watch, argc, argv);
    if (!watch.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    watch.enter();
    int result = 1;
    {
        Demo window;
        window.init("demo", 320, 180);
        window.canvas = new ExCanvas;
        if (window.canvas->init(&window)) {
            window.drawFunc = ExDrawFunc(&window, &Demo::draw);
            window.tick.initBound(&watch, &window, &Demo::onTick);
            window.tick.start(10, 10);
            result = ExMainLoop();
        }
        window.destroy();
        ExApp::collect();
    }
    watch.leave();
    watch.fini();
    ExFiniProcess();
    return result;
}
```

Expected output. The debug build can also display initialization and shutdown logs.

```text
frame=1 painted=1
frame=2 painted=1
frame=3 painted=1
```

#### 9.23.2. Show X11 window with toolkit and save PNG

[EtHost](../../../libextk/ethost.h) is responsible for display, input and platform-specific output processing of normal windows. Run without argument and press the Exit button, the listener registered with `ExWidget::link()` will request to exit. If you specify `--png`, it stores the `button.png` in the current directory in the size of 240×96 without a display connection.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <extk.h>
#include <ethost.h>
#include <cstring>

struct ExitButton : EtButton {
    EtHost& host;
    explicit ExitButton(EtHost& host) : host(host) {}

    uint32 activate(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && isEnabled()) host.quit();
        return Ex_Continue;
    }
};

int main(int argc, char* argv[]) {
    const bool snapshot = argc > 1 && std::strcmp(argv[1], "--png") == 0;
    EtHost host(argc, argv);
    if (!host.open("Demo", 240, 96, snapshot ? EtHost::Headless : 0U))
        return host.finish(1);

    ExitButton button(host);
    button.init(host.window(), "exit", "Exit");
    ExRect bounds(20, 20, 200, 56);
    button.layout(bounds);
    const auto link = button.link(&button, &ExitButton::activate, Ex_CbActivate);
    if (!link.linked()) return host.finish(1);
    if (snapshot) return host.finish(host.renderPng("button.png") ? 0 : 1);
    return host.run();
}
```

Hosts initialized with `EtHost(argc, argv)` exit the process from `run()` or `finish()`. When connecting to an already initialized GUI environment, use the default constructor and caller-side cleanup procedure.

#### 9.23.3. Build and run

Run from `extk-1.2/` on a Linux x86-64 host that does not have the SDK configured. The command below extracts only the code in clauses 9.23.1 and 9.23.2, respectively, into `core.cpp` and `button.cpp` and links to the static library of the default debug configuration. Toolkit examples also require HarfBuzz and ICU development packages. Sources, executables, and PNGs are stored in the `demo` temporary directory.

```sh
make CONF_X11=y RENDERER=cairo libextk
demo=$(mktemp -d)
awk -v dir="$demo" '
    /^#### 9[.]23[.]1[.] / {file = dir "/core.cpp"}
    /^#### 9[.]23[.]2[.] / {file = dir "/button.cpp"}
    /^```cpp$/ && file {code = 1; next}
    /^```$/ && code {close(file); file = ""; code = 0; next}
    code {print > file}
' docs/devnote/01_libex2_API_Reference.md
g++ -std=c++17 -DCONF_X11 -Ilibex2 "$demo/core.cpp" \
    out/dbg/libex2_x11_x64.a -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg \
    -lpixman-1 -lfreetype -lfontconfig -o "$demo/core"
g++ -std=c++17 -DCONF_X11 -Ilibex2 -Ilibextk "$demo/button.cpp" \
    out/dbg/libextk_x11_x64.a out/dbg/libex2_x11_x64.a \
    -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig \
    -lharfbuzz -licui18n -licuuc -licudata -o "$demo/button"
(cd "$demo" && ./core && ./button --png && file button.png)
```

If you run `"$demo/button"` with the same shell in an X server-connected environment, you can press the button directly. Prepare fb0 host build with `make CONF_X11=n RENDERER=cairo libextk`, subtract `-DCONF_X11` and `-lX11` from the compilation command, and replace `_x11_x64.a` with `_fb0_x64.a`. Run the toolkit example in fb0 configuration with `--png`.

| Configuration | Selection method and output |
|---|---|
| Build the `libex2` | Build the necessary libraries for the memory canvas example in Section 9.23.1 with `make CONF_X11=y RENDERER=cairo libex2`. |
| debug·Release | The base is `out/dbg/`. If you choose `make release`, `RELEASE_BUILD=y`, `BUILD_VARIANT=release`, or `VARIANT=release`, use `out/rel/`. If you specify `OUTDIR`, the path takes precedence. |
| i.MX8 | Set up the SDK from the separate shell to `. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux` and run `make CONF_SDK=MX8 CONF_X11=n RENDERER=cairo libextk`. The architecture suffix is `_a64`. |
| App Link | `LINK_LIBEX2_AR` selects one method for setting or specifying the target Makefile. The static linking app is `_a.bin`, and the shared link app is `.bin` after the architecture. The library file name does not include the `_a` suffix of the app. |

---
### 9.24. Pitfalls

| Topic | What to check |
|---|---|
| Widget lifetime | A stored pointer may be invalid after `destroy()`. Use `lifetime()`, `link()`, `initBound()`, and the overload of `ExPostMessage()` that accepts a lifetime token. |
| Tree queries | `getBroPrev()` and `getBroNext()` return `nullptr` for a widget without a parent. Query the window handle only on a valid object. |
| Visibility and input | Use `setVisible()` and `damage()` for managed flags such as `Ex_Visible` and `Ex_Damaged`. Even with `Ex_Ghost` set, [EtButton](../../refdoc/en/api/EtButton.md#setenabled) may receive raw input. Check `isEnabled()` before processing a command. |
| Callback return values | `Ex_Remove` and `Ex_Discard` both equal `0x01`. Context determines whether the value removes a registration, skips part of a tree traversal, or has another meaning. |
| Time and events | Timers accept milliseconds and track time internally in microseconds. On Linux, `ExEvent::reset()` reads the event and blocks if it has no signal. |
| Damage region | `ExRegion` has an explicit copy constructor. Pass a region separate from the canvas's `update` object to `render(painted)`. |
| Rendering | `render4MT()` calls `render()` on the calling thread. On Linux, use a display callback or host to show the result in a real window. |
| Images | `ExImage::load()` selects PNG, BMP, or JPEG. `ExAAverageColor(a,b)` averages the two pixels component by component, including alpha. |
| Types and memory | `exmin()` and `exmax()` take lvalue references. The first argument of `exbcopy()` is the source. Avoid concurrent use of the static buffer in `wcs2utf8()`. |
| Build | If a public class layout or function signature changes, rebuild the library and its apps with the same headers and settings. |
