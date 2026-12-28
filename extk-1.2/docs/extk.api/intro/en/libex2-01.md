# [libex2-01] libex2 API reference (extk 1.2)

[한국어](../libex2-01.md)

[All articles](README.md) · Article 09 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=9) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-libex2-api.html) · [Previous article](appcore-04.md) · [Next article](libex2-02.md)

## Overview

**libex2** is a C++ library for building user experiences (UX) on embedded Linux and Windows. When you press a button, the library determines which widget receives the input, where focus moves, and which areas need repainting. A tree of rectangular widgets defines the screen, and callbacks define how the widgets behave.

Section 1 uses Cairo to draw a light rectangle in a window. Clicking the rectangle exits the app. The rest of the article follows the [public header](../../../../libex2/ex2.h) to explain input handling, widget lifetimes, and screen updates. The [libec2 series](libec2-01.md) covers the callbacks, watches, and timers shared with console apps. See the [API reference](../../../refdoc/en/api/README.md) for complete signatures and examples for each class.

**Key points**

- Include `ex2.h` to access the main API. `ExApp` handles initialization and the main loop. `ExWindow` serves as the root of the widget tree and provides its canvas.
- Build the screen as a tree of `ExWidget` objects. Register listeners to handle input and an `ExDrawFunc` to draw each widget.
- Schedule timers with `ExTimer`. Use `ExWatch`, `ExMsg`, and synchronization objects to communicate between worker threads and the GUI.

**Contents**

1. [Headers and a minimal app](#1-headers-and-a-minimal-app)
2. [Basic types and return codes](#2-basic-types-and-return-codes)
3. [Callbacks with ExCallback and ExCbInfo](#3-callbacks-with-excallback-and-excbinfo)
4. [Initialization and the main loop with ExApp](#4-initialization-and-the-main-loop-with-exapp)
5. [The ExWidget tree](#5-the-exwidget-tree)
6. [Top-level windows with ExWindow](#6-top-level-windows-with-exwindow)
7. [Drawing with ExCanvas, ExCairo, and ExDrawFunc](#7-drawing-with-excanvas-excairo-and-exdrawfunc)
8. [Scheduling timers with ExTimer](#8-scheduling-timers-with-extimer)
9. [Event loop threads with ExWatch and ExThread](#9-event-loop-threads-with-exwatch-and-exthread)
10. [Messages with ExMsg and ExEmitMessage](#10-messages-with-exmsg-and-exemitmessage)
11. [Synchronization with ExEvent, ExMutex, and ExAutoLock](#11-synchronization-with-exevent-exmutex-and-exautolock)
12. [Geometry and regions with ExPoint, ExRect, ExBox, and ExRegion](#12-geometry-and-regions-with-expoint-exrect-exbox-and-exregion)
13. [Working with images using ExImage](#13-working-with-images-using-eximage)
14. [Runtime type checks with ExObject](#14-runtime-type-checks-with-exobject)

## 1. Headers and a minimal app

The main API of libex2 that we write in this article is called `ex2.h`.

```cpp
#include "ex2.h"   // exapp.h, excairo.h, exwidget.h, exwindow.h, extimer.h, exwatch.h ...
```

The default flow of the app is **Reset → Create window and widget → Main loop → Cleanup**.

![The Main Watch monitors the X11 input and displays the first screen. If you press and hold a bright square, it will finish the main loop and clean up the windows and X11 connections.](img/libex2-01-01-x11-loop.svg)

The following Linux X11 example assumes a 32-bit pixel layout that is compatible with a 24-/32-bit TrueColor screen. Press and hold the bright rectangle in the upper left to exit. It has an 800×480 canvas. When you rotate the screen, [Output Step](appdemo-03.md#8-display-output-with-lcdout) converts the coordinates.

```cpp
#include <ex2.h>
#include <X11/Xutil.h>

static ExWatch gWatchGui("Gui");

static void flushX11(void*, ExWindow* window, const ExRegion*) {
    ExRegion painted;
    window->render(painted);
    auto& x = ExApp::x11;
    if (!painted.empty()) {
        auto& gc = window->canvas->gc;
        cr_surface_flush(gc.crs);
        XImage* image = XCreateImage(x.display, x.visual, x.depth, ZPixmap, 0,
            reinterpret_cast<char*>(gc.bits), gc.width, gc.height, 32, gc.bpl);
        if (image) {
            if (image->bits_per_pixel == 32 && image->bytes_per_line == gc.bpl) {
                const ExBox& b = painted.extent;
                XPutImage(x.display, window->getHwnd(), DefaultGC(x.display, x.screen),
                          image, b.l, b.t, b.l, b.t, b.width(), b.height());
            }
            image->data = nullptr;    // The canvas owns the pixel memory
            XDestroyImage(image);
            XFlush(x.display);
        }
    }
    onXeventSample(&gWatchGui, nullptr);  // Also handle events already queued by Xlib
}

static uint32 onActivate(void*, ExWidget*, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        ExQuitMainLoop();             // Request main loop shutdown
        return Ex_Break;
    }
    return Ex_Continue;
}

static void drawBkgd(void*, ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    const double shade = wgt == ExApp::mainWnd ? .2 : .8;
    cr.fill_rect_rgba(ExCairo::Rect(wgt->calcRect()), ExCairo::Color(shade, shade, shade));
}

static int runWindow() {
    ExWindow* wnd = ExWindow::create("Main", 800, 480);
    if (!wnd) return 1;
    ExApp::mainWnd = wnd;
    wnd->canvas = new ExCanvas;
    if (!wnd->canvas->init(wnd)) return 1;
    wnd->drawFunc = ExDrawFunc(drawBkgd, static_cast<void*>(nullptr));
    wnd->flushFunc = ExFlushFunc(flushX11, static_cast<void*>(nullptr));
    wnd->addFilter([](void*, ExWindow* window, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_SIZE) return Ex_Break;
        if (info->exmsg->message != WM_PAINT) return Ex_Continue;
        // Redraw the entire window on the next flush() after exposure.
        window->canvas->update.setRect(ExBox(0, 0, 800, 480));
        return Ex_Break;
    }, nullptr);

    ExRect rc(100, 100, 120, 40);
    ExWidget* btn = ExWidget::create(wnd, "button", &rc);
    if (!btn) return 1;
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight);
    btn->drawFunc = ExDrawFunc(drawBkgd, static_cast<void*>(nullptr));
    btn->addListener(onActivate, static_cast<void*>(nullptr), Ex_CbActivate);

    if (!wnd->showWindow(0UL, 0, 0)) return 1;
    wnd->flush();
    return ExMainLoop();
}

int main(int argc, char* argv[]) {
    ExApp::init(&gWatchGui, argc, argv);
    if (!gWatchGui.init(16UL, 0UL)) ExApp::fini(1);
    gWatchGui.enter();
    int result = 1;
    ExCallback reader(+[](void*, ExWatch* watch, const epoll_event* ev) -> uint32 {
        return onXeventSample(watch, ev);
    }, static_cast<void*>(nullptr));
    const bool connected = ExApp::initX11(&gWatchGui);
    if (connected) {
        int fd = ConnectionNumber(ExApp::x11.display);
        if (gWatchGui.ioAdd(reader, fd)) {
            result = runWindow();
            if (ExApp::mainWnd) {
                ExApp::mainWnd->destroy();
                ExApp::mainWnd = nullptr;
            }
            ExApp::collect();
        }
    }
    gWatchGui.leave();
    gWatchGui.fini();
    if (connected) ExApp::finiX11(&gWatchGui);
    ExApp::fini(result);
    return result;
}
```

Prepare [Development Packages](libex2-06.md#2-default-build-settings) in X11 environment on Linux x86-64 and save the above example as `extk-1.2/example.cpp`. Run the following command in the same directory:

```sh
make -j"$(nproc)" CONF_X11=y RENDERER=cairo libex2
c++ -std=c++17 -DCONF_X11 -Ilibex2 example.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o example
./example
```

> In this single thread example, `init(16, 0)` prepares a watchlist for the current thread. Catch the lock with `enter()` and then run the main loop. `initX11()` connects to the X server. To monitor the file descriptors for that connection, the app must register itself. Read one display event in one place. The example checks the Xlib buffer in the same thread when registering and outputting [onXeventSample()](../../../../libex2/exapp.cpp) to Main Watch.
>
> If `ExApp::runGui()` separates the main thread from the GUI thread, you can check the initialization order in [Starting and stopping two threads](appdemo-02.md#3-startup-sequence).

## 2. Basic types and return codes

The value inside the widget and the callback argument use [Basic type of core](libec2-01.md#4-basic-types-and-utilities). For example, the window filter returns `uint32`, and the `message` of the message received by the filter is `int32`.

### Callback return codes

`ExCallback` delivers the results of filters, handlers, listeners, and timer callbacks as `uint32`. Lambdas registered with `bind()` can also return `ExCallbackRet` or `void`. A `void` return counts as `Ex_Continue` and passes control to the next callback. `Ex_Break` consumes the event and stops the chain. See [Return codes](libec2-02.md#5-return-codes) for the full list and how to combine flags.

If you return `Ex_Discard` (0x01) from `Ex_CbEnumEnter` when you enumerate the widget tree, you skip the offspring of that widget and `Ex_CbEnumLeave`. When you return `Ex_Halt` (0x80) from widget or timer callback, the watch asks you to exit.

`Ex_BitTrue`(0xffffffff) and `Ex_BitFalse`(0) write the value argument of the flag setting function.

### Widget callback types (`Ex_Cb*`)

| Type | On Call |
| --- | --- |
| `Ex_CbDestroyed` | After subtree separation and lifetime invalidation, before memory recovery |
| `Ex_CbRealized` / `Ex_CbUnrealized` | `realize()`/`unrealize()` changed the state of the widget |
| `Ex_CbLayout` | Call from `layout(ar)` to `subtype = Ex_LayoutInit`, `data = &ar`(`ExRect*`). No separate completion notification |
| `Ex_CbPtrMove` / `Ex_CbPtrEnter` / `Ex_CbPtrLeave` | Pointer movement, entry, exit |
| `Ex_CbButPress` / `Ex_CbButRepeat` / `Ex_CbButRelease` | Button press, repeat, release |
| `Ex_CbActivate` | When activated with a valid click |
| `Ex_CbKeyPress` / `Ex_CbKeyRepeat` / `Ex_CbKeyRelease` | `ExFocusScope::dispatchKey()` forwards from focus widget to ancestor |
| `Ex_CbGotFocus` / `Ex_CbLostFocus` | Focus on loss/loss |
| `Ex_CbTimer` | timer expires. `ExTimer*` `data` |
| `Ex_CbUser` (0x100) | Start value of user-defined type |

In the basic pointer processing, register **The `Ex_CbActivate` Listener** with the `Ex_Selectable` widget and distinguish between moving, pressing, releasing, and activating `cbinfo->type`. If `cbinfo->exmsg->flag` has `Ex_PtrCancelled` in the release message, click to disable it. When [Basic X11 Converter](../../../../libex2/exapp.cpp) announces a focus loss or window hiding, [Window Handler](../../../../libex2/exwproc.cpp) releases the capture and forwards the cancelled release message to the target.

The key input is passed to the key type listener by calling [ExFocusScope::dispatchKey()](../../../../libex2/exfocus.cpp) from the window filter. `move()` loops the candidate in the range, and `activate()` calls the activation listener for the current focus target. For examples of using a separate navigation table, see [keyboard filter](appdemo-03.md#7-keyboard-filters).

`Ex_CbBlocked`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbHotkey`, `Ex_CbDND` and `Ex_CbInput` waterways are also declared. At this time, these notifications are not sent automatically on the default widget processing path.

## 3. Callbacks with ExCallback and ExCbInfo

[ExPolyFunc](../../../../libex2/excallback.h) stores a free function with a data pointer or a member function with its receiver. `ExCallback` and `ExDrawFunc` also use `bind()` to store a capturing lambda that fits in their fixed storage.

```cpp
#include <ex2.h>

uint32 onClick(void*, ExWidget*, ExCbInfo*) { return Ex_Continue; }

class MyWnd : public ExWindow {
public:
    uint32 onButton(ExWidget*, ExCbInfo*) { return Ex_Continue; }

    void bindButton(ExWidget& button) {
        button.addListener(onClick, nullptr, Ex_CbActivate);
        button.addListener(this, &MyWnd::onButton, Ex_CbActivate);
        button.addListener([](void*, ExWidget*, ExCbInfo*) -> uint32 {
            return Ex_Continue;
        }, nullptr, Ex_CbActivate);
    }
};
```

### Callback structures

| Type | Free function signature | Use |
| --- | --- | --- |
| `ExCallback` | `uint32 (A*, B*, C*)` | listener, filter, handler, timer |
| `ExDrawFunc` | `void (A*, ExCanvas*, const ExWgtRes*, const ExRegion*)` | The widget drawing |
| `ExFlushFunc` | `void (A*, W*, const ExRegion*)` | Display window contents on screen |

[ExDrawFunc](../../../../libex2/excallback.h) checks if the widget argument is `const ExWgtRes*` or not. It is the third argument in a regular function and the second argument in a member function. The type of I/O notification and watch hook can be found in [libec2-02](libec2-02.md#4-core-callback-types).

### ExCbInfo

Below is an excerpt from [ExCbInfo](../../../../libex2/excallback.h)'s field. `exmsg` in callback without the original message is `nullptr` like timer.

```text
struct ExCbInfo {
    uint32  type;     // Callback type (Ex_Cb*)
    uint32  subtype;  // Subtype (for example, Ex_LayoutInit)
    ExMsg*  exmsg;    // Original message that triggered the callback
    void*   data;     // Additional data for this callback
};
```

### Priority and invocation order

The final registration argument, `prio`, defaults to 5. **Lower values run first.** At equal priority, **the last callback registered runs first**. See [Call order and priority](libec2-02.md#6-call-order-and-priority) for changes during traversal and for standalone callback lists.

## 4. Initialization and the main loop with ExApp

`ExApp` is a static class with global status. Call `ExApp::init()` once in the main thread. When separating the GUI, prepare Main Watch with `init(…, 0)` and call [ExApp::runGui()](../../../../libex2/exapp.cpp) without holding the lock. The GUI thread executes the entry function with its Watch initialized and locked.

| API | Description |
| --- | --- |
| `ExApp::init(ExWatch* self, int argc, char* argv[])` | Linux initialization. Register `self` to Main Watch |
| `ExApp::init(self, hInstance, hPrevInstance, lpCmdLine, nCmdShow)` | Windows initialization. Register `self` to Main Watch |
| `ExApp::initX11(ExWatch*)` / `finiX11(ExWatch*)` | Open and close the X11 connection. The app monitors your connection with `ioAdd()` and cleans up your Watch's watch list first when you quit. |
| `ExApp::fini(int32 retCode)` | End the process, so the cleanup operation ends before the call |
| `ExApp::collect()` | Remove the widget from the memory recovery list after processing the pending `ExWindow` |
| `ExApp::mainWnd` | Main window pointer |
| `ExApp::smSize` | Screen size. Only filled with Win32 and left with 0 on Linux |
| `ExApp::double_click_time`, `double_click_distance` | The upper limit of the double-click time difference (  s) and the coordinate difference (the sum of the horizontal and vertical distances, px) |
| `ExApp::x11` | X11 Environment: `display`, `visual`, `screen`, `depth`, `root` |

### Main loop functions

| Function | Description |
| --- | --- |
| `int32 ExMainLoop()` | Running GUI loops on the dispatch Watch. Returns the exit code |
| `void ExQuitMainLoop()` | GUI loop termination request. GUI thread starting with `runGui()` notifies with `setHalt()` |

Modal control uses [`ExWatch` member function](../../../refdoc/en/api/ExWatch.md#beginmodal). Run on the registered watch, and pass the same watch and handle to the respondent.

| `ExWatch` member function | Description |
| --- | --- |
| `ExModalHandle beginModal(ExModalCtrl&)` | Register the control object in the caller's stack and return the response handle. |
| `ExModalResult runModal(ExModalCtrl&)` | The registered watch processes the input and drawing and returns the reason and value for the shutdown. |
| `bool endModal(ExModalHandle, void* value = nullptr)` | Record the first response. The call returns from the inside. |
| `bool cancelModal(ExModalHandle)` | Cancel the wait before responding. |

## 5. The ExWidget tree

Base class of all widgets. The inheritance structure is `ExObject → ExWgtRes → ExWidget → ExWindow`. The widget is linked to the sibling list below the parent, **The head is behind the screen**, **The tail is in front.** in the list.

### Creation and destruction

| API | Description |
| --- | --- |
| `static ExWidget* create(parent, name, const ExRect* area)` | Create to heap. Set up a `Ex_FreeMemory` and register it in the `destroy()` after collection list |
| `uint32 init(parent, name, const ExRect* area)` | Initialize the own object and attach it to the parent's front tail |
| `ExWeakLife lifetime() const` | A lifetime token that does not own a widget. The token of the discarded widget is true `expired()` |
| `uint32 realize()` | Set and notify `Ex_Realized` on the widget that appears to be averted from self to the last child |
| `uint32 unrealize()` | Turns the same range backwards and turns off the existing `Ex_Realized` until the hidden widget. |
| `virtual uint32 destroy()` | From the offspring to the `Ex_Destroyed` setting, life invalidation, after the separation of the tree, the destruction notification. If already destroyed 1. |

`realize()` and `unrealize()` return 1 if the start widget is already requested and 0 when the circuit is finished. Disposal and display are in star status. After `destroy()`, the `Ex_FreeMemory` object is released from `ExApp::collect()`. Objects directly initialized with `init()` are managed by the owner.

If callback can destroy the target, get the token with the call **Before** `auto life = widget->lifetime();`, and check `life.expired()` after the call. If you reset the object to the same address, the old token remains expired.

### Public resources (ExWgtRes)

| Members | Description |
| --- | --- |
| `ExRect area` | Parent-relative position and Size |
| `ExDrawFunc drawFunc` | drawing function |
| `ExCanvas* canvas` | Grilled canvas (mainly set to `ExWindow`) |
| `int32 id, value, shape, state` | The value the app freely spends |
| `void* style` | Style Structure Pointer |
| `userdata` | 256 bytes of user data. Access to `userdata_of<T>()` |
| `getName()` / `setName()`, `getData()` / `setData()` | Name and internal data pointer |
| `calcRect()` / `calcBox()` | Window coordinates based on the `origin` saved at the time of area calculation. Used in `drawFunc` |

### Modifying and traversing the tree

| API | Description |
| --- | --- |
| `getParent()`, `getWindow()` | Parents, the window |
| `attachHead(child)` / `attachTail(child)` | Put your child in the front/back |
| `detachParent()` / `detachAll()` | Keep the offspring and disconnect from the parent/disconnect the entire connection of the subtree, including yourself. Maintains lifetime |
| `toBack()` / `toFront()` | Move behind or in front of all siblings |
| `getChildHead()` / `getChildTail()` | The front and back child. |
| `getBroNext()` / `getBroPrev()` | Get the adjacent sibling toward the front or back |
| `getPointOwner(pt)`, `getSelectable(pt)` | Under Coordinates widget / Selectable widget |

```cpp
#include <ex2.h>
#include <cstdio>

void printChildren(ExWidget& parent) {
    // Visit children from back to front
    for (auto* w = parent.getChildHead(); w; w = w->getBroNext())
        std::puts(w->getName());
    // Visit children from front to back
    for (auto* w = parent.getChildTail(); w; w = w->getBroPrev())
        std::puts(w->getName());
}
```

### Layout and visibility

| API | Description |
| --- | --- |
| `setArea(rc)`, `setPos(pt)`, `setSize(sz)` | Change position and size (automatic redrawing) |
| `getRect()` / `getBox()` | Compute the window coordinates to the ancestral position with the current `area`. Can be used before the next rendering |
| `setVisible(bool)`, `isVisible()` | Change the display status / check whether the display includes an ancestor. Clear input status when hiding |
| `setOpaque(bool)`, `setOpaqueRegion(rgn)` | Specify the entire opaque flag and the widget reference portion of the opaque area respectively. To disable both, call `setOpaque(false)` and `setOpaqueRegion(ExRegion())` |
| `damage()` / `damage(clip)` | Request to renew a valid square of the visible area/window coordinates. The squares are limited to the extent that the caller needs them. |
| `setSelect(box)` | Specify the selection (touch) area wider than the extent |

### Widget flags

Set to `setFlags(masks, value = Ex_BitTrue)` and read to `getFlags(masks)`. Use it as a `setFlags(Ex_Ghost, Ex_BitFalse)`.

| Flag | RW | Meaning |
| --- | --- | --- |
| `Ex_Selectable` | RW | Participate in the basic focus circuit of the `ExFocusScope` with the pointer decision. |
| `Ex_AutoHighlight` | RW | Join the scorer and ask for update when entering, leaving, and disabling. Focus is `giveFocus()`. |
| `Ex_FocusRender` | RW | If focus changes, request a update. Focus marks are handled by the drawing function. |
| `Ex_Toggle` / `Ex_Set` | RW | Toggle button / set status |
| `Ex_Blocked` | RW | Block yourself and your child’s event |
| `Ex_Ghost` | RW | Except for the `ExFocusScope`. The pointer listener can be run, so check the inactive state yourself. |
| `Ex_Opaque` | RW | Full back cover |
| `Ex_FreeMemory` | RW | Automatically disable memory in the event of destruction |
| `Ex_Visible`, `Ex_Focused`, `Ex_PtrEntered`, `Ex_ButPressed` | RO | Indication, focus, pointer entry, pressed state |
| `Ex_Destroyed`, `Ex_Realized`, `Ex_Damaged`, `Ex_Exposed` | RO | Destruction, realize, damage, reconfiguration required status |

### Listeners

![When the incoming widget ends in its lifetime, the link listener is released, the initBound timer is stopped, and the waiting message with the lifetime token is not delivered.](img/libex2-01-02-receiver-lifetime.svg)

| API | Description |
| --- | --- |
| `link(receiver, &Class::method, type, prio = 5)` | The receiver connects to the lifetime and returns `ExLink`. You can also give a separate `ExWeakLife` as the first argument |
| `linked()` / `unlink()` | Confirm/disable registration pointed to by `ExLink`. Copying the handle will point to the same registration, and keep the registration even if you discard it |
| `addListener(f, data, type, prio = 5)` | Registering a functional listener |
| `addListener(obj, &Class::method, type, prio = 5)` | Registered member function listener. Normal `addListener()` does not track receiver life |
| `removeListener(type, prio = 5)` | Remove the first listener with the same type and priority |
| `invokeListener(type [, cbinfo])` | Direct call to listener of `type` |

Connections, disconnects, and receivers are processed by the same event loop. You can compare lifetime and manual release on the [callback example](libex2-02.md).

## 6. Top-level windows with ExWindow

It inherits from `ExWidget`, and is associated with operating system windows (Windows on `HWND` and X11). Manage focus, capture, and message filters.

| API | Description |
| --- | --- |
| `static ExWindow* create(name, w, h)` / `init(name, w, h)` | Window Creation / Reset |
| `showWindow(ulong type, x = 0, y = 0)` | Create an X11 window on Linux or prepare an internal handle for fb0. |
| `showWindow(type, x, y, false)` | Used to handle resizing directly in X11. `ResizeRedirectMask` and early `WM_SIZE` are omitted. |
| `showWindow(dwExStyle, dwStyle, x, y)` | Win32: Show after `CreateWindowEx` |
| `showWindow()` / `hideWindow()` | Show / hide existing windows. X11 uses `XMapWindow`/`XUnmapWindow` |
| `showFullScreen()` / `isFullScreen()` | Create a full-screen window or view the full-screen transition / status of an existing window |
| `setTitle(title)` | Apply the UTF-8 title to the operating system window. Keep the widget name as it is |
| `getHwnd()` | Operating system window handle |
| `render()` / `render(ExRegion& painted)` | Back to the buffer. The second format is also copied to the returned argument in the updated area this time |
| `flush()` | `flushFunc` on the screen |
| `paint()` | If you receive a `WM_PAINT`, call `paintFunc`. In X11, implement the action that will be displayed again on exposure in the app. |
| `giveFocus(widget)` | Focus on moving. Blocked or invisible widget returns existing focus |
| `getFocused()`, `getCapture()`, `getEntered()`, `getPressed()` | focus, capture, pointer entry, click widget |

### Filters and handlers

`ExWindow` has two callback chains that handle the original message (`ExMsg`). The filter is called widget handling **I'm...**, the handler is called **After**. The original message is received in `cbinfo->exmsg`. [Window message handler](../../../../libex2/exwproc.cpp) omits any subsequent steps when the filter or default handler returns `Ex_Break`.

```cpp
#include <ex2.h>

void bindEscape(ExWindow& window) {
    window.addFilter([](void*, ExWindow* w, ExCbInfo* ci) -> uint32 {
        ExMsg* msg = ci->exmsg;
        if (!msg) return Ex_Continue;
        if (ExFocusScope(*w).dispatchKey(*msg)) return Ex_Break;
        if (msg->message != WM_KEYDOWN || msg->wParam != VK_ESCAPE)
            return Ex_Continue;
        ExQuitMainLoop();
        return Ex_Break;
    }, nullptr);
}
```

The life of receivers registered with `addFilter()` and `addHandler()` is managed by the caller. turn off `removeFilter()` and `removeHandler()` before destroying the receiver. For direct calls, use `invokeFilter()`, `invokeHandler()`.

## 7. Drawing with ExCanvas, ExCairo, and ExDrawFunc

### Drawing sequence

1. When the content changes, it shows where to update to `damage()`. When the placement changes, the exposure area is also calculated in the next rendering.
2. `flush()` is called `flushFunc`. On Linux, the app provides this function, and on Win32, you can use the default `ExWindow::onExFlush`.
3. Create a separate `ExRegion painted;` from the output function and call `window->render(painted)`. The renderer curls from front to back if necessary, and draws only the visible area and the area where the update region overlaps from behind.
4. Send the parts of the `painted` to the device. The first `canvas->update` received by `flushFunc` will be empty after drawing, so write the received area separately to the output. You can also see layer processing in [Rendering Description](libex2-04.md).

### ExCanvas

| API | Description |
| --- | --- |
| `init(w, h)` / `resize(w, h)` | Create / resize memory canvas of the specified size |
| `init(ExWidget*)` | Create as widget size |
| `gc` (`ExImage`) | The Pixel Buffer |
| `cr` (`cr_t*`) | Cairo Context |
| `update`, `opaque` (`ExRegion`) | Update region, opaque area |

### Writing an ExDrawFunc callback

```cpp
#include <ex2.h>

static void drawLabel(void*, ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
    ExCairo cr(canvas, damage);                 // Clip to damage on creation, restore on destruction
    ExCairo::Rect rc(wgt->calcRect());
    cr.fill_rect_rgba(rc, ExCairo::Color(.5, .5, .5, .8));
    cr_set_font_size(cr, 12.);
    cr.show_text(wgt->getName(), ExCairo::Color(1.), rc);   // Centered by default
}

void bindLabel(ExWidget& label) {
    label.drawFunc = ExDrawFunc(drawLabel, static_cast<void*>(nullptr));
}
```

### ExCairo

RAII helper wrapped around Cairo. Because it is implicitly converted to `cr_t*`, you can call the `cr_*` function (name rule like the Cairo API).

| API | Description |
| --- | --- |
| `ExCairo(canvas, damage)` | Cairo context with clipping set |
| `fill_rect_rgba(rect, color)` | Square Fill |
| `set_font(cr_font_face_t*, size)` | font is specified |
| `show_text(utf8, color, rect, align)` | Print text aligned inside a square |
| `show_text(utf8, color, point)` | Print text to the specified location |
| `text_align(utf8, rect, align)` | Calculate Sorting Location |
| Sort Constants | `Left`, `Right`, `Center`, `Top`, `Bottom`, `VCenter` (OR combination, default 0 = center) |

Type of assistance:

- `ExCairo::Color(r, g, b [, a])`: 0~1 error. Receive 0 to 255 integers with `setv(0xRRGGBB)` or `setv(r, g, b)`.
- Converts directly from `ExCairo::Rect`, `Box`, `Point`, `Size`: `ExRect` and `ExBox`.
- `ExCairo::Face`: FreeType font. Read `load(path, name)` and pass `crf` to `set_font`.

## 8. Scheduling timers with ExTimer

To update the watch widget, register the timer on the `exWatchDisp`, the watch of the GUI thread. `ClockWidget::onTick()` will ask you to increase the counter each time it is called and draw the widget again with `damage()`.

```cpp
#include <ex2.h>

class ClockWidget : public ExWidget {
    ExTimer timer;
    uint32 onTick(ExTimer* t, ExCbInfo*) {
        ++t->u32[0];
        damage();
        return Ex_Continue;
    }
public:
    void startClock() {
        timer.initBound(exWatchDisp, this, &ClockWidget::onTick);
        timer.start(1U, 1000U);  // Initial delay of 1 ms, repeat every second
    }
};
```

The first call and repeat intervals can be checked in [Book your time with ExTimer](libec2-04.md#1-scheduling-timers-with-extimer), and in [Timer and receiver](libec2-04.md#2-timers-and-receiver-lifetimes), where the attention is taken to discard the widget connected to `initBound()`.

## 9. Event loop threads with ExWatch and ExThread

[ExWatch](../../../../libex2/exwatch.h) handles timer and input/output in thread one. The GUI loop forwards the window message and also updates the screen. The GUI loop on Windows waits for the event handle and window message together. Device input or communication can be separated by a separate Watch.

[ExInitProcess()](../../../../libex2/exthread.cpp) sets both `exWatchMain`, `exWatchDisp` and `exWatchLast` to **Main Watch**. During `ExApp::runGui()` execution, `exWatchMain` remains in the main thread, and `exWatchDisp` and `exWatchLast` point to the Watch in the GUI thread. `ExPostMessage()` wakes up `exWatchDisp` and `ExTimer::init(nullptr, …)` registers the timer in `exWatchLast`.

| What to check | Text |
| --- | --- |
| `init()`, `ioAdd()`, `post()`, hook and default loop | [libec2-03](libec2-03.md) |
| `ExThread`, worker thread and signal | [libec2-04](libec2-04.md) |
| Handle GUI loops and messages | [libex2-03](libex2-03.md) |

## 10. Messages with ExMsg and ExEmitMessage

Linux also uses the same message models as Win32 (`WM_*`, `VK_*`). App-specific messages are specified from `WM_APP` (0x8000), but avoid [Reservation value of the library](../../../../libex2/exmessage.h) from `WM_APP + 0x3FFD` to `WM_APP + 0x3FFF`. Below is the data field of `ExMsg`.

```text
struct ExMsg {
    HWND    hwnd;
    int32   message;   // WM_*
    uint32  wParam;
    int64   lParam;
    int64   lResult;   // Result returned by a filter
    uint32  time, flag;
    ExPoint pt;        // Pointer coordinates
    ExSize  sz;
    uint64  u64[8];    // 64 bytes of additional data
    ExObject *emitter, *collector;
    void*   data;
};
```

| Function | Description |
| --- | --- |
| `ExPostMessage(msg, mergeMoves = false)` | Copy the completed `ExMsg` and register it in the queue and return it with success. Optionally merge consecutive moving messages |
| `ExPostMessage(msg, life)` | The receiver passes the life-cycle token together. Don't forward expired messages |
| `ExEmitMessage(message, wParam, lParam)` / `ExEmitMessage(const ExMsg*)` | Existing message issuing function. The returned queue slot will not be modified after issuance |
| `ExEmitPtrMsg(message, x, y [, pointerModifiers])` | Pointer message issued |
| `PostMessage(hwnd, message, wParam, lParam)` | Linux-compatible functions. Windows uses the operating system API |
| `ExPeekMessage(…)` | Turn off a message. Linux uses `ExMsg*` and Windows uses `MSG*`. the `nullptr` |

Before starting the worker thread, get the handle and `lifetime()` from the GUI thread. The pointer in the message only copies the address, so the life of the data that you are pointing to should be managed separately.

```cpp
#include <ex2.h>

bool postProgress(HWND target, const ExWeakLife& life, uint32 percent) {
    const ExMsg msg(target, WM_APP + 1, percent);
    return ExPostMessage(msg, life);
}
```

[ExPostMessage()](../../../../libex2/exmessage.cpp) can fail if `exWatchDisp` is missing, the queue is full, or the specified lifetime has already expired. Success means registration. After the lifetime is over, [Message Queue](../../../../libex2/exmessage.h) skips the message.

When you turn on `mergeMoves`, all the last and new messages in the queue are combined only when `WM_MOUSEMOVE` allows merging. A window, sender, `wParam`, and `flag` must be the same, and will not merge messages with `data` or `collector` with a lifetime token.

## 11. Synchronization with ExEvent, ExMutex, and ExAutoLock

When reading or changing data from a GUI thread in another thread, `ExAutoLock` sets the lock range and informs `ExEvent` or [Message](#10-messages-with-exmsg-and-exemitmessage) that something needs to be done. The APIs and examples of the three classes can be found in [ExEvent, ExMutex, and ExAutoLock](libec2-04.md#3-exevent-exmutex-and-exautolock).

## 12. Geometry and regions with ExPoint, ExRect, ExBox, and ExRegion

| Type | Configuration | Main methods |
| --- | --- | --- |
| `ExPoint` | `x, y` | `set`, `equal`, `neg`, `rotcw` / `rotccw` |
| `ExSize` | `w, h` | `set`, `empty`, `zero`, `clamp` |
| `ExRect` | `x, y, w, h` | `set`, `move`, `inset`, `offset`, `contain`, `center`, `right()` / `bottom()` |
| `ExBox` | `l, t, r, b` (= `x1, y1, x2, y2`) | `set`, `move`, `inset`, `intersect`, `join`, `contain`, `sort`, `size()` |

`ExRect` (position+size) and `ExBox` (both vertices) are converted to each other. `ExBox`, `r`, and `b` are end coordinates that are not included in the area.

### ExRegion

An area of multiple boxes, again used for drawing and clipping.

| Method | Description |
| --- | --- |
| `setRect(box)`, `setEmpty()`, `clear()`, `copy(rgn)` | Settings and Reset |
| `combine(rgn \| box)` | Join |
| `intersect(rgn \| box)` | Intersection |
| `subtract(rgn \| box)` | Car Assembly |
| `x_or(rgn)` | Exclusive Sum |
| `move(dx, dy)`, `shrink(dx, dy)` | Move, Reduce |
| `empty()`, `equal(rgn)`, `contain(x, y)` | Check if it is empty, same, or contains a dot. |
| `contain(box)` | Returns one of `Ex_OverlapIn`(0), `Ex_OverlapOut`(1), and `Ex_OverlapPart`(2). Direct comparison with enumerated values |
| `getClipRect(box)`, `getRects(&boxes, &n)` | Outer box, a copy of the configuration box. Arrays received in `getRects()` release in `free()` |

`setEmpty()` converts to `n_boxes` million 0. Check with `empty()` before reading `extent`. `boxes` inside an object is a borrowed array, and if you change the area, the address may be different.

![Subtract 20 pixels from the center of the 100×60 area and examine the boxes in the left, middle and two parts.](img/libex2-01-03-region.svg)

```cpp
#include <ex2.h>
#include <cassert>

int main() {
    ExRegion visible(ExBox(0, 0, 100, 60));
    visible.subtract(ExBox(40, 0, 60, 60));
    assert(visible.contain(ExBox(0, 0, 40, 60)) == Ex_OverlapIn);
    assert(visible.contain(ExBox(40, 0, 60, 60)) == Ex_OverlapOut);
    assert(visible.contain(ExBox(30, 0, 50, 60)) == Ex_OverlapPart);
    visible.setEmpty();
    assert(visible.empty());
}
```

## 13. Working with images using ExImage

| API | Description |
| --- | --- |
| `static create(w, h, type)` / `init(w, h, type)` | Pixel memory allocation. Initial color and Cairo surface prepared separately |
| `load(fname, query = false)` | Read BMP, JPG, PNG. Information query (`query = true`), `bits` and `crs` are empty. Gifs to Migu |
| `getBitsSize()` / `clear()` | Number of bytes per line × height / release surface and pixel memory |
| `fillBox`, `fillBoxRgb`, `fillBoxAlpha`, `drawBox` | Fill and border. `fillBox` ORIGinates existing alpha bits and input colors |
| `blit`, `blitRgb`, `blitAlpha`, `blitAlphaOver` | Pixel copy, alpha copy and composite. `blitRgb` Copies to Alpha Byte |
| Members | `width`, `height`, `bpp`, `bpl`, `bits`, `crs` (Cairo surface) |

JPEG currently reads at a 1/2 scale and returns the output size of the information lookup. Progressive JPEG is not supported. 32-bit PNG pre-multiplys the alpha to the color when reading. `preMultiply()` is a protective member. For configurations that support PNG writing, you can save images with the public function [`savePng()`](../../../refdoc/en/api/ExImage.md#savepng). This function returns `true` if it succeeds in saving.

The example below first clears the pixel memory of the new image to zero and fills it with translucent red. Since only `ExImage::init()` is used, it handles memory directly without `crs`.

```cpp
#include <ex2.h>
#include <cstring>

int main() {
    ExImage image;
    if (!image.init(32, 16, Ex_IMAGE_DIRECT_8888)) return 1;
    std::memset(image.bits, 0, image.getBitsSize());
    ExBox box(0, 0, image.width, image.height);
    image.fillBox(&box, 0x80800000U);
    uint32 pixel = 0;
    std::memcpy(&pixel, image.bits, sizeof(pixel));
    return pixel == 0x80800000U ? 0 : 1;
}
```

## 14. Runtime type checks with ExObject

[`getWindow()`](../../../../libex2/exwidget.cpp), which is called from child widget, follows its parent from itself and looks for its `ExWindow`. What happens to the child in a tree when the panel is separated?

![While the panel is connected to the Preview, the child passes through the panel to reach the Preview. If the panel is separated, the child's parent remains, but getWindow() returns nullptr.](img/libex2-01-04-window-tree.svg)

The following example attaches a panel and a child to `Preview`, a subclass of `ExWindow`. Declaring [type information](../../../../libex2/exobject.h) lets you check whether the actual object is a `Preview` even when the return type is `ExWindow*`. The example builds the widget tree without creating an operating system window.

```cpp
#include <ex2.h>
#include <cstdio>

class Preview : public ExWindow {
public:
    Ex_DECLARE_TYPEINFO(Preview, ExWindow);
};

static bool checkWindow()
{
    Preview window;
    ExWidget panel, child;
    window.attachTail(&panel);
    panel.attachTail(&child);
    const ExWindow* const root = child.getWindow();
    const bool attached = root == &window && ExIsBase<ExWindow>(root)
        && !ExIsType<ExWindow>(root) && ExIsType<Preview>(root);
    panel.detachParent();
    const bool detached = child.getWindow() == nullptr;
    child.detachParent();
    std::printf("parent: Preview=%d, detached: null=%d\n", attached, detached);
    return attached && detached;
}

int main() {
    return checkWindow() ? 0 : 1;
}
```

On x86-64 Linux, save the code as `extk-1.2/preview.cpp`. Run the following commands from `extk-1.2/` using the X11 library built in [Section 1](#1-headers-and-a-minimal-app).

```sh
c++ -std=c++17 -DCONF_X11 -Ilibex2 preview.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o preview
./preview
```

The example prints `parent: Preview=1, detached: null=1`. The first value confirms that `root` points to `window`. The [base type and actual type](libec2-01.md#5-checking-types-without-rtti) are `ExWindow` and `Preview`, respectively. The second value shows that after `panel.detachParent()`, walking up the tree from `child` no longer reaches `window`. The final `child.detachParent()` detaches `child` from `panel`.

## Wrapping up

In this example, `drawBkgd()` paints the main window and button backgrounds at different brightness levels. When you press and release the button, `onActivate()` requests that the main loop exit. Separating drawing from input handling lets you change the button's appearance and behavior independently.

The next article explores the design of `ExCallback`, which handles button actions. To run an example that uses this API, follow [Using the appdemo example](appdemo-01.md). Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/libex2/`)
- [Building your own app from the example patterns in appdemo](appdemo-03.md)
- License: GPL-2.0+
