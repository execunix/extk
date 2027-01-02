# [libex2-01] libex2 API reference (extk 1.2)

[한국어](../libex2-01.md)

[All articles](README.md) · Article 09 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=9) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-libex2-api.html) · [Previous article](appcore-04.md) · [Next article](libex2-02.md)

## Overview

**libex2** is a C++ library for building user experiences (UX) on embedded Linux and Windows. When you press a button, the library determines which widget receives the input, where focus moves, and which areas need repainting. A tree of rectangular widgets defines the screen, and callbacks define how the widgets behave.

Section 1 uses Cairo to draw a light rectangle in a window. Clicking the rectangle exits the app. The rest of the article follows the [public header](../../../../libex2/extk/extk2.h) to explain input handling, widget lifetimes, and screen updates. The [libec2 series](libec2-01.md) covers the callbacks, watches, and timers shared with console apps. See the [API reference](../../../refdoc/en/api/README.md) for complete signatures and examples for each class.

**Key points**

- The `extk2.h` header exposes the main API. `ExApp` handles initialization and the main loop. `ExWindow` serves as the root of the widget tree and provides its canvas.
- Build the screen as a tree of `ExWidget` objects. Register listeners to handle input and an `ExDrawFunc` to draw each widget.
- Schedule timers with `ExTimer`. Use `ExWatch`, `ExMsg`, and synchronization objects to communicate between worker threads and the GUI.

**Contents**

1. [Headers and a minimal app](#1-headers-and-a-minimal-app)
2. [Basic types and return codes](#2-basic-types-and-return-codes)
3. [Callbacks with ExCallback and ExCbInfo](#3-callbacks-with-excallback-and-excbinfo)
4. [Initialization and the main loop with ExApp](#4-initialization-and-the-main-loop-with-exapp)
5. [The ExWidget tree](#5-the-exwidget-tree)
6. [Top-level windows with ExWindow](#6-top-level-windows-with-exwindow)
7. [Drawing with ExCanvas, AppGl, and ExDrawFunc](#7-drawing-with-excanvas-appgl-and-exdrawfunc)
8. [Scheduling timers with ExTimer](#8-scheduling-timers-with-extimer)
9. [Event loop threads with ExWatch and ExThread](#9-event-loop-threads-with-exwatch-and-exthread)
10. [Messages with ExMsg and ExEmitMessage](#10-messages-with-exmsg-and-exemitmessage)
11. [Synchronization with ExEvCnt, ExMutex, and ExAutoLock](#11-synchronization-with-exevcnt-exmutex-and-exautolock)
12. [Geometry and regions with ExPoint, ExRect, ExBox, and ExRegion](#12-geometry-and-regions-with-expoint-exrect-exbox-and-exregion)
13. [Working with images using ExImage](#13-working-with-images-using-eximage)
14. [Runtime type checks with ExObject](#14-runtime-type-checks-with-exobject)

## 1. Headers and a minimal app

Choose the public header and libraries for the features the app uses.

| Features | Public header | Libraries in link order |
| --- | --- | --- |
| Console callbacks, watches, and timers | [excu2.h](../../../../libex2/excu/excu2.h) | `libec2` |
| GUI event loop, EXGL, `ExWidget`, and `ExWindow` | [extk2.h](../../../../libex2/extk/extk2.h) | `libex2` |
| `ExLabel`, `ExButton`, list views, and layouts | [exux2.h](../../../../libex2/exux/exux2.h) | `libexux`, `libex2` |
| XML document loading, code generation, and window hosting | [exbuilder.h](../../../../libex2/exux/exbuilder.h) | `libexux`, `libex2` |

The `libex2` build combines sources from `excu/`, `exgl/`, and `extk/` under `extk-1.2/libex2/`. GUI apps get the console core from `libex2` and need no separate `libec2` link. The common widgets and builder runtime in `exux/` build into `libexux`.

The example creates the light rectangle by setting `Ex_Selectable` on an `ExWidget` and registering an `Ex_CbActivate` listener. The app includes `<extk2.h>` for the widget API. To draw with Cairo, it also includes [appgl.h](../../../../appcommon/appgl.h) and compiles [appgl.cpp](../../../../appcommon/appgl.cpp).

The app **initializes the runtime, creates the window and widgets, runs the main loop, and releases resources**.

![The Main Watch monitors the X11 input and displays the first screen. When you press and release the bright rectangle, the app exits the main loop, destroys the window, and closes the X11 connection.](img/libex2-01-01-x11-loop.svg)

The following Linux X11 example assumes a 32-bit pixel layout that is compatible with a 24-/32-bit TrueColor screen. Press and release the bright rectangle in the upper left to exit. It has an 800×480 canvas. When you rotate the screen, [Output Step](appdemo-03.md#8-display-output-with-lcdout) converts the coordinates.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <X11/Xutil.h>

static ExWatch gWatchGui("Gui");

static void flushX11(void*, ExWindow* window, const ExRegion*) {
    ExRegion painted;
    window->render(painted);
    auto& x = ExApp::x11;
    if (!painted.empty()) {
        auto& fbo = window->canvas->fbo;
        XImage* image = XCreateImage(x.display, x.visual, x.depth, ZPixmap, 0,
            reinterpret_cast<char*>(fbo.bits), fbo.width, fbo.height, 32, fbo.bpl);
        if (image) {
            if (image->bits_per_pixel == 32 && image->bytes_per_line == fbo.bpl) {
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
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    const double shade = wgt == ExApp::mainWnd ? .2 : .8;
    const ExglRect rect(wgt->calcRect());
    cairo_set_source_rgb(gl, shade, shade, shade);
    cairo_rectangle(gl, rect.x, rect.y, rect.w, rect.h);
    cairo_fill(gl);
    gl.restoreDraw();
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
make -j"$(nproc)" CONF_X11=y libex2
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp example.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' $(pkg-config --libs cairo freetype2) -o example
./example
```

> In this single-threaded example, `init(16, 0)` prepares the current thread’s I/O monitoring list. Acquire the lock with `enter()` before running the main loop. `initX11()` connects to the X server. The app must register the connection’s file descriptor to monitor it. Read events for each display in only one place. The example registers [onXeventSample()](../../../../libex2/extk/exapp.cpp) with the Main Watch and checks the Xlib buffer on the same thread during output.
>
> If you use `ExApp::runGui()` to separate the main and GUI threads, see [Starting and stopping two threads](appdemo-02.md#3-startup-sequence) for the initialization order.

## 2. Basic types and return codes

Widget fields and callback arguments use the [core types](libec2-01.md#4-basic-types-and-utilities). For example, a window filter returns `uint32`, and the `message` field in `ExMsg` is an `int32`.

### Callback return codes

`ExCallback` delivers the results of filters, handlers, listeners, and timer callbacks as `uint32`. Lambdas registered with `bind()` can also return `ExCallbackRet` or `void`. A `void` return counts as `Ex_Continue` and passes control to the next callback. `Ex_Break` consumes the event and stops the chain. See [Return codes](libec2-02.md#5-return-codes) for the full list and how to combine flags.

During tree traversal, returning `Ex_Discard` (0x01) from `Ex_CbEnumEnter` skips the widget’s descendants and its `Ex_CbEnumLeave` callback. Returning `Ex_Halt` (0x80) from a widget or timer callback asks the watch to stop.

Pass `Ex_BitTrue` (0xffffffff) or `Ex_BitFalse` (0) as the value when setting flags.

### Widget callback types (`Ex_Cb*`)

| Type | When the callback runs |
| --- | --- |
| `Ex_CbDestroyed` | After the subtree is detached and its lifetime tokens expire, before memory reclamation |
| `Ex_CbRealized` / `Ex_CbUnrealized` | `realize()`/`unrealize()` changed the state of the widget |
| `Ex_CbLayout` | `layout(ar)` passes `subtype = Ex_LayoutInit` and `data = &ar` (`ExRect*`). There is no separate completion notification. |
| `Ex_CbPtrMove` / `Ex_CbPtrEnter` / `Ex_CbPtrLeave` | Pointer movement, entry, exit |
| `Ex_CbButPress` / `Ex_CbButRepeat` / `Ex_CbButRelease` | Button press, repeat, release |
| `Ex_CbActivate` | When activated with a valid click |
| `Ex_CbKeyPress` / `Ex_CbKeyRepeat` / `Ex_CbKeyRelease` | `ExFocusScope::dispatchKey()` forwards the key event from the focused widget up the ancestor chain. |
| `Ex_CbGotFocus` / `Ex_CbLostFocus` | The widget gains or loses focus. |
| `Ex_CbTimer` | When the timer expires, `data` holds an `ExTimer*`. |
| `Ex_CbUser` (0x100) | Start value of user-defined type |

Register **one `Ex_CbActivate` listener** on an `Ex_Selectable` widget. In the default pointer handler, `cbinfo->type` distinguishes movement, press, release, and activation. If `cbinfo->exmsg->flag` includes `Ex_PtrCancelled` on release, the click does not activate the widget. When the [default X11 event translator](../../../../libex2/extk/exapp.cpp) reports that the window has lost focus or become hidden, the [window procedure](../../../../libex2/extk/exwproc.cpp) releases pointer capture and sends a canceled release to the pressed widget.

In the window filter, call [ExFocusScope::dispatchKey()](../../../../libex2/extk/exfocus.cpp) to forward key events to listeners registered for each key event type. `move()` cycles through candidates in the focus scope. `activate()` invokes the activation listener for the focused widget. See the [keyboard filter](appdemo-03.md#7-keyboard-filters) for an example that uses a separate navigation table.

The library also defines `Ex_CbBlocked`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbHotkey`, `Ex_CbDND`, and `Ex_CbInput`. The default widget handlers do not send these notifications automatically.

## 3. Callbacks with ExCallback and ExCbInfo

[ExPolyFunc](../../../../libex2/excu/excallback.h) stores a free function with a data pointer or a member function with its receiver. `ExCallback` and `ExDrawFunc` also use `bind()` to store a capturing lambda that fits in their fixed storage.

```cpp
#include <extk2.h>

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
| `ExDrawFunc` | `void (A*, ExCanvas*, const ExWgtRes*, const ExRegion*)` | Draw a widget |
| `ExFlushFunc` | `void (A*, W*, const ExRegion*)` | Display window contents on screen |

[ExDrawFunc](../../../../libex2/extk/excbfunc.h) checks at compile time that the widget argument has type `const ExWgtRes*`. The widget is the third argument of a free function and the second argument of a member function. See [libec2-02](libec2-02.md#4-core-callback-types) for the I/O notification and watch hook types.

### ExCbInfo

The following excerpt shows the fields of [ExCbInfo](../../../../libex2/excu/excallback.h). For callbacks without an originating message, such as timer callbacks, `exmsg` is `nullptr`.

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

`ExApp` stores global state. Call `ExApp::init()` once on the main thread. For a separate GUI thread, initialize the Main Watch with `init(…, 0)` and call [ExApp::runGui()](../../../../libex2/extk/exapp.cpp) without holding the lock. The GUI thread enters its entry function with its own watch initialized and locked.

| API | Description |
| --- | --- |
| `ExApp::init(ExWatch* self, int argc, char* argv[])` | Initialize the app on Linux and register `self` as the Main Watch. |
| `ExApp::init(self, hInstance, hPrevInstance, lpCmdLine, nCmdShow)` | Initialize the app on Windows and register `self` as the Main Watch. |
| `ExApp::initX11(ExWatch*)` / `finiX11(ExWatch*)` | Open or close the X11 connection. The app monitors the connection with `ioAdd()`. Remove the watch’s I/O registrations before closing the connection. |
| `ExApp::fini(int32 retCode)` | Exit the process. Finish cleanup before calling this function. |
| `ExApp::collect()` | Processes `ExWindow` objects awaiting detachment before deleting widgets or returning them to their owners. |
| `ExApp::mainWnd` | Main window pointer |
| `ExApp::smSize` | Screen dimensions. Win32 sets both values. On Linux both remain zero. |
| `ExApp::double_click_time`, `double_click_distance` | Maximum elapsed time (µs) and sum of horizontal and vertical distances (px) for a double-click |
| `ExApp::x11` | X11 Environment: `display`, `visual`, `screen`, `depth`, `root` |

### Main loop functions

| Function | Description |
| --- | --- |
| `int32 ExMainLoop()` | Run the GUI event loop and return its exit code. |
| `void ExQuitMainLoop()` | Request that the GUI loop stop. For a separate GUI thread started by `runGui()`, this calls `setHalt()`. |

Use the [`ExWatch` member functions](../../../refdoc/en/api/ExWatch.md#beginmodal) to control modal loops. When `exWatchDisp` is set, only that watch can register and run modal loops. The Main Watch handles this in a single-threaded GUI. During `ExApp::runGui()`, the watch on the GUI thread takes this role. Pass the same watch and handle to the responder.

| `ExWatch` member function | Description |
| --- | --- |
| `ExModalHandle beginModal(ExModalCtrl&)` | Register the control object on the caller’s stack and return a response handle. |
| `ExModalResult runModal(ExModalCtrl&)` | Process input and drawing on the registered watch. Return the reason the loop ended and the response value. |
| `bool endModal(ExModalHandle, void* value = nullptr)` | Record the first response. Nested calls return from the innermost loop outward. |
| `bool cancelModal(ExModalHandle)` | Cancel the wait before responding. |

## 5. The ExWidget tree

`ExWidget` inherits from `ExWgtRes`, which derives from `ExObject`. Both `ExWindow` and `ExBasic` derive directly from `ExWidget`. The [widget hierarchy](libex2-05.md#11-widget-inheritance) shows how `ExBasic` leads to `ExLabel` and `ExButton`.

At runtime, each parent links its children as siblings. The **head** is at the back of the display order and the **tail** is at the front.

### Creation and destruction

| API | Description |
| --- | --- |
| `static ExWidget* create(parent, name, const ExRect* area)` | Allocates a widget and sets `Ex_FreeMemory` for collection after `destroy()`. |
| `uint32 init(parent, name, const ExRect* area)` | Initializes a caller-owned widget and appends it to its parent’s list. Returns 1 if it cannot store the name. |
| `ExWeakLife lifetime() const` | Returns a nonowning token. After destruction, `expired()` returns `true`. |
| `uint32 realize()` | Sets `Ex_Realized` and notifies visible widgets in the subtree, starting at the root. |
| `uint32 unrealize()` | Traverses in reverse order and clears `Ex_Realized`. |
| `virtual uint32 destroy()` | Sets `Ex_Destroyed` on descendants first, invalidates lifetime tokens, detaches the subtree, and sends destruction notifications. Returns 1 if the widget was already destroyed. |
| `setReclaimer(owner, fn)` | Registers an owner callback for deferred reclamation. Use it only on caller-owned widgets. |

`realize()` and `unrealize()` return 1 if the root already has the requested state or 0 when traversal completes. Hiding a widget does not destroy it. After `destroy()`, `ExApp::collect()` deletes objects marked `Ex_FreeMemory`. Callers manage the objects they initialize with `init()`.

If a callback can destroy its target, save `auto life = widget->lifetime();` before invoking it. Check `life.expired()` after it returns. Reusing the same address for a new object leaves the old token expired.

### Public resources (ExWgtRes)

| Members | Description |
| --- | --- |
| `ExRect area` | Position relative to the parent and size of the widget |
| `ExDrawFunc drawFunc` | Drawing callback |
| `ExCanvas* canvas` | Drawing canvas, usually set on an `ExWindow` |
| `int32 id, value, shape, state` | Integer fields for application use |
| `void* style` | Pointer to a style structure |
| `userdata` | 256 bytes of user data accessible with `userdata_of<T>()` |
| `getName()`, `getData()` / `setData()` | Name and internal data pointer |
| `bindNameBuffer(buffer, capacity)` / `setName(text)` | Bind a name buffer before the first assignment. `setName()` returns `true` on success. On failure, it preserves the previous name and returns `false`. |
| `calcRect()` / `calcBox()` | Window coordinates based on the `origin` stored during region calculation. Use these methods inside `drawFunc`. |

### Modifying and traversing the tree

| API | Description |
| --- | --- |
| `getParent()`, `getWindow()` | Return the parent or the containing window, respectively. |
| `attachHead(child)` / `attachTail(child)` | Attach a child at the back or front of the stacking order, respectively. |
| `detachParent()` / `detachAll()` | Detach the widget from its parent while keeping its descendants, or remove all links in the subtree, including the widget’s parent link. Both operations preserve widget lifetimes. |
| `toBack()` / `toFront()` | Move behind or in front of all siblings |
| `getChildHead()` / `getChildTail()` | Return the backmost or frontmost child, respectively. |
| `getBroNext()` / `getBroPrev()` | Get the adjacent sibling toward the front or back |
| `getPointOwner(pt)`, `getSelectable(pt)` | Find the widget at the given point or the selectable widget at that point. |

```cpp
#include <extk2.h>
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
| `getRect()` / `getBox()` | Compute window coordinates from the current `area` and ancestor positions, even before the next render. |
| `setVisible(bool)`, `isVisible()` | Change visibility or check whether the widget and its ancestors are visible. Hiding the widget clears its input state. |
| `setOpaque(bool)`, `setOpaqueRegion(rgn)` | Mark the entire widget as opaque or specify an opaque region in widget coordinates. Clear both with `setOpaque(false)` and `setOpaqueRegion(ExRegion())`. |
| `damage()` / `damage(clip)` | Request a redraw of the visible region or the valid rectangle `clip` in window coordinates. The caller limits the rectangle to the area that needs redrawing. |
| `setSelect(box)` | Extend the touch target beyond the widget’s bounds. |

### Widget flags

Set to `setFlags(masks, value = Ex_BitTrue)` and read to `getFlags(masks)`. Use it as a `setFlags(Ex_Ghost, Ex_BitFalse)`.

| Flag | RW | Meaning |
| --- | --- | --- |
| `Ex_Selectable` | RW | Includes the widget in pointer hit testing and default focus traversal in `ExFocusScope`. |
| `Ex_AutoHighlight` | RW | Includes the widget in pointer hit testing and requests a redraw on pointer entry, exit, press, and release. Use `giveFocus()` to set focus. |
| `Ex_FocusRender` | RW | If focus changes, request an update. Focus marks are handled by the drawing function. |
| `Ex_Toggle` / `Ex_Set` | RW | Toggle button / set status |
| `Ex_Blocked` | RW | Block events for the widget and its descendants. |
| `Ex_Ghost` | RW | Excludes the widget from `ExFocusScope` traversal. Pointer listeners can still run, so check for the disabled state in the listener. |
| `Ex_Opaque` | RW | The widget completely obscures the content behind it. |
| `Ex_FreeMemory` | RW | Delete the widget during collection after `destroy()`. |
| `Ex_Visible`, `Ex_Focused`, `Ex_PtrEntered`, `Ex_ButPressed` | RO | Visibility, focus, pointer entry, and button press states |
| `Ex_Destroyed`, `Ex_Realized`, `Ex_Damaged`, `Ex_Exposed` | RO | Destruction, realization, damage, and pending region recalculation |

### Listeners

![When a receiving widget is destroyed, its link listener disconnects, its initBound timer stops, and queued messages bearing its lifetime token are skipped.](img/libex2-01-02-receiver-lifetime.svg)

| API | Description |
| --- | --- |
| `link(receiver, &Class::method, type, prio = 5)` | Tie the listener to the receiver’s lifetime and return an `ExLink`. You can also pass a separate `ExWeakLife` as the first argument. |
| `linked()` / `unlink()` | Check or remove the registration identified by `ExLink`. Copies refer to the same registration. Discarding the handle leaves the listener registered. |
| `addListener(f, data, type, prio = 5)` | Register a free function as a listener. |
| `addListener(obj, &Class::method, type, prio = 5)` | Register a member function as a listener. An ordinary `addListener()` call does not track the receiver’s lifetime. |
| `removeListener(type, prio = 5)` | Remove the first listener with the same type and priority |
| `invokeListener(type [, cbinfo])` | Invoke listeners registered for `type` directly. |

Connect and disconnect listeners and destroy receivers on the same event loop. The [callback examples](libex2-02.md) compare automatic disconnection at the end of the receiver’s lifetime with manual disconnection.

## 6. Top-level windows with ExWindow

`ExWindow` derives from `ExWidget`. It uses an `HWND` on Windows or a `Window` on X11 to identify the operating system window. On fb0, it uses an internal handle. It manages focus, pointer capture, and message filters.

| API | Description |
| --- | --- |
| `static ExWindow* create(name, w, h)` / `init(name, w, h)` | Create or initialize a window. |
| `showWindow(ulong type, x = 0, y = 0)` | Create an X11 window on Linux or prepare an internal handle for fb0. |
| `showWindow(type, x, y, false)` | Used to handle resizing directly in X11. `ResizeRedirectMask` and early `WM_SIZE` are omitted. |
| `showWindow(dwExStyle, dwStyle, x, y)` | Win32: Show after `CreateWindowEx` |
| `showWindow()` / `hideWindow()` | Show / hide existing windows. X11 uses `XMapWindow`/`XUnmapWindow` |
| `showFullScreen()` / `isFullScreen()` | Creates a full-screen window or switches an existing window to full-screen mode / checks the current mode. |
| `setTitle(title)` | Apply the UTF-8 title to the operating system window. Keep the widget name as it is |
| `getHwnd()` | Operating system window handle |
| `render()` / `render(ExRegion& painted)` | Draws into the back buffer. Returns 0 on success or 1 if the renderer discards the frame. The second overload also copies the update region to the output argument. |
| `flush()` | Call `flushFunc` to present the window contents. |
| `paint()` | Calls `paintFunc` on `WM_PAINT`. On X11, the app must handle redisplay when the window is exposed. |
| `giveFocus(widget)` | Move focus to the widget. If the widget is blocked or invisible, return the current focus. |
| `getFocused()`, `getCapture()`, `getEntered()`, `getPressed()` | Return the widget with focus, the widget with pointer capture, the widget under the pointer, and the pressed widget, respectively. |

### Filters and handlers

`ExWindow` has two callback chains for the original message (`ExMsg`). Filters run **before** widget processing and handlers run **after** it. Both receive the message in `cbinfo->exmsg`. If a filter or the default handler returns `Ex_Break`, the [window procedure](../../../../libex2/extk/exwproc.cpp) skips the remaining steps.

```cpp
#include <extk2.h>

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

The caller manages the lifetime of receivers registered with `addFilter()` and `addHandler()`. Call `removeFilter()` and `removeHandler()` before destroying a receiver. Use `invokeFilter()` and `invokeHandler()` for direct calls.

## 7. Drawing with ExCanvas, AppGl, and ExDrawFunc

### Drawing sequence

1. Mark changes with `damage()`. If the layout changed, the renderer also computes the exposed area on the next frame.
2. `flush()` calls `flushFunc`. The app supplies this function on Linux. Win32 provides `ExWindow::onExFlush` as the default.
3. In the output callback, declare a separate `ExRegion painted;` and call `window->render(painted)`. When necessary, the renderer computes occlusion from front to back. It then draws from back to front, clipping each widget to its visible, damaged area.
4. If `render()` succeeds, send the rectangles in `painted` to the device. Drawing clears the original `canvas->update` passed to `flushFunc`, so use the separate output region. See [layer rendering](libex2-04.md) for details.

### ExCanvas

| API | Description |
| --- | --- |
| `init(w, h)` / `resize(w, h)` | Create a memory canvas. `resize()` changes the logical size within the reserved dimensions. |
| `ensureSize(w, h)` | Allocate storage as needed for an owned buffer. Borrowed buffers cannot grow. |
| `init(w, h, buffer)` | Borrows pixels from `ExImage::Buffer`. The initial dimensions limit subsequent resizes. |
| `init(ExWidget*)` | Create a canvas the size of the widget. |
| `fbo` (`ExImage`) | Pixel buffer |
| `gc()` (`ExglCtx&`) | Returns a reference to the EXGL context embedded in the [canvas](../../../../libex2/extk/excanvas.h). This accessor also works in Cairo builds. |
| `update`, `opaque` (`ExRegion`) | Update region, opaque area |
| `dc` (`ExAppGl*`) | Optional drawing object supplied and owned by the app. Read `fbo.bits` and `fbo.bpl` again for each draw. |

### Writing an ExDrawFunc callback

The following example uses the Cairo configuration from Section 1 (`-DCONF_CAIRO=1`). A Draw callback may only read widget state and paint within `damage`. Call `bindLabel()` before drawing.

```cpp
#include <extk2.h>
#include <appgl.h>

static void drawLabel(void*, ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    const ExglRect rc(wgt->calcRect());
    cairo_set_source_rgba(gl, .5, .5, .5, .8);
    cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
    cairo_fill(gl);
    cairo_set_font_size(gl, 12.);
    const auto flags = ExglText::Center | ExglText::VCenter;
    exDrawText(gl, wgt->getName(), ExglColor(1.), rc, flags);
    gl.restoreDraw();
}

void bindLabel(ExWidget& label) {
    label.drawFunc = ExDrawFunc(drawLabel, static_cast<void*>(nullptr));
}
```

### AppGl

The default EXGL build uses `ExglCtx`. In the Cairo build, the app includes [appgl.h](../../../../appcommon/appgl.h) and calls [`prepare<AppGl>()`](../../../../appcommon/appgl.cpp) to reuse a Cairo context on the canvas pixel buffer. The implicit conversion to `cairo_t*` lets you call Cairo functions such as `cairo_set_font_size()`. The table below describes the Cairo configuration.

| API | Description |
| --- | --- |
| `canvas->gc<AppGl>()` | Prepared Cairo context |
| `cairo_set_source_rgba()`, `cairo_rectangle()`, `cairo_fill()` | Fill a rectangle |
| `cairo_set_font_face()`, `cairo_set_font_size()` | Set the font face and size. |
| `exDrawText(gl, text, color, box, flags)` | Draw text aligned inside a rectangle |
| `exDrawText(gl, text, color, point)` | Draw text at the specified baseline origin |
| `gl.textMetrics(text)` | Measure the text for alignment in the current font |
| [`ExglText::align(metrics, rect, flags)`](../../../../libex2/exgl/exgltypes.h) | Compute the baseline origin from the metrics |
| Horizontal alignment | `ExglText::Left`, `ExglText::Center`, or `ExglText::Right` |
| Vertical alignment | `ExglText::Top`, `ExglText::VCenter`, or `ExglText::Bottom` |

Combine one horizontal and one vertical constant with bitwise OR for `flags` in the free function `exDrawText()` or the static function `ExglText::align()`. In the example above, `ExglText::Center | ExglText::VCenter` equals the default value of 0, so omitting the last argument also centers the text.

The following helper types work with `AppGl`.

- `ExglColor(r, g, b [, a])` takes floating-point values from 0 to 1. Use `setv(0xRRGGBB)` or `setv(r, g, b)` for integer components from 0 to 255.
- `ExglRect` and `ExglBox` accept an `ExRect` and an `ExBox`, respectively. Pass coordinates to `ExglPoint` and a width and height to `ExglSize`.
- `AppGl::Face` represents a FreeType font. Call `load(path, name)` and pass `crf` to `cairo_set_font_face()`.

## 8. Scheduling timers with ExTimer

To update the clock widget, register its timer with `exWatchDisp`, the GUI thread’s watch. Each call to `ClockWidget::onTick()` increments the counter and calls `damage()` to request a redraw.

```cpp
#include <extk2.h>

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

[ExWatch](../../../../libex2/excu/exwatch.h) processes timers and I/O on a single thread. The GUI loop also dispatches window messages and updates the display. On Windows, the loop waits for both event handles and window messages. A separate watch can handle device input or communications.

[ExModule::init()](../../../../libex2/excu/exmodule.cpp) sets `exWatchMain`, `exWatchDisp`, and `exWatchLast` to the **Main Watch**. During `ExApp::runGui()`, `exWatchMain` stays on the main thread. The other two pointers refer to the GUI thread’s watch. Calls to `ExPostMessage()` share a wakeup for `exWatchDisp` until the queue empties. `ExTimer::init(nullptr, …)` registers the timer with `exWatchLast`.

| Topic | Article |
| --- | --- |
| `init()`, `ioAdd()`, `post()`, hook and default loop | [libec2-03](libec2-03.md) |
| `ExThread`, worker thread and signal | [libec2-04](libec2-04.md) |
| GUI event loop and message processing | [libex2-03](libex2-03.md) |

## 10. Messages with ExMsg and ExEmitMessage

Linux uses the same message model as Win32 (`WM_*`, `VK_*`). Application messages start at `WM_APP` (0x8000). Avoid the [values reserved by the library](../../../../libex2/extk/exmessage.h) from `WM_APP + 0x3FFD` through `WM_APP + 0x3FFF`. The following fields belong to `ExMsg`.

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
    uint64  u64[2];    // 16 bytes of additional data
    ExObject *emitter, *collector;
    void*   data;
};
```

| Function | Description |
| --- | --- |
| `ExPostMessage(msg, mergeMoves = false)` | Copy the `ExMsg` into the queue and return whether posting succeeded. Optionally merge consecutive pointer moves. |
| `ExPostMessage(msg, life)` | Post a message with the receiver’s lifetime token. Skip delivery if the token expires. |
| `ExEmitMessage(message, wParam, lParam)` / `ExEmitMessage(const ExMsg&)` | Copy the message into the queue and return whether the post succeeded |
| `ExEmitPtrMsg(message, x, y [, pointerModifiers])` | Post a pointer message. |
| `PostMessage(hwnd, message, wParam, lParam)` | Use the compatibility function on Linux or the operating system API on Windows. |
| `ExPeekMessage(…)` | Retrieve the next message into an `ExMsg&` on Linux or a `MSG&` on Windows. Return `false` when empty. |

On the GUI thread, obtain the handle and the token returned by `lifetime()` before starting the worker thread. A message copies only the pointer value. Manage the lifetime of the data it points to separately.

```cpp
#include <extk2.h>

bool postProgress(HWND target, const ExWeakLife& life, uint32 percent) {
    const ExMsg msg(target, WM_APP + 1, percent);
    return ExPostMessage(msg, life);
}
```

[ExPostMessage()](../../../../libex2/extk/exmessage.cpp) fails if `exWatchDisp` is missing or the receiver has expired. When all 256 slots in [ExMsgFifo](../../../../libex2/extk/exmessage.h) are occupied, the queue reclaims expired entries in order. Posting fails if there is still no space. The queue skips a posted message if the receiver expires before retrieval.

With `mergeMoves` enabled, the queue can merge an incoming `WM_MOUSEMOVE` with the last queued message only if both are mergeable mouse moves with the same window, sender, `wParam`, and `flag`. A `data` or `collector` pointer or a lifetime token prevents merging.

## 11. Synchronization with ExEvCnt, ExMutex, and ExAutoLock

Use `ExAutoLock` to protect shared data. A worker thread signals an `ExEvCnt` or posts a [message](#10-messages-with-exmsg-and-exemitmessage). The GUI thread updates the widgets. See [ExEvCnt, ExMutex, and ExAutoLock](libec2-04.md#3-exevcnt-exmutex-and-exautolock) for the APIs and examples.

## 12. Geometry and regions with ExPoint, ExRect, ExBox, and ExRegion

| Type | Configuration | Main methods |
| --- | --- | --- |
| `ExPoint` | `x, y` | `set`, `equal`, `neg`, `rotcw` / `rotccw` |
| `ExSize` | `w, h` | `set`, `empty`, `zero`, `clamp` |
| `ExRect` | `x, y, w, h` | `set`, `move`, `inset`, `offset`, `contain`, `center`, `right()` / `bottom()` |
| `ExBox` | `l, t, r, b` (= `x1, y1, x2, y2`) | `set`, `move`, `inset`, `intersect`, `join`, `contain`, `sort`, `size()` |

Convert between `ExRect` (position and size) and `ExBox` (two corners). The right and bottom coordinates `r` and `b` of an `ExBox` are exclusive.

### ExRegion

An `ExRegion` represents a set of rectangles used for redrawing and clipping.

| Method | Description |
| --- | --- |
| `setRect(box)`, `setEmpty()`, `clear()`, `copy(rgn)` | Set, reset, or copy a region |
| `combine(rgn \| box)` | Union |
| `intersect(rgn \| box)` | Intersection |
| `subtract(rgn \| box)` | Set difference |
| `x_or(rgn)` | Symmetric difference (exclusive OR) |
| `move(dx, dy)`, `shrink(dx, dy)` | Move or shrink the region |
| `empty()`, `equal(rgn)`, `contain(x, y)` | Test for emptiness, equality, or point containment. |
| `contain(box)` | Compare the result with `Ex_OverlapIn` (0), `Ex_OverlapOut` (1), or `Ex_OverlapPart` (2). |
| `getClipRect(box)`, `getRects(&boxes, &n)` | Read the bounds or obtain a copy of the rectangle array. Release the array returned by `getRects()` with `free()`. |
| `bindStorage(store)` / `overflowed()` | Bind an empty region to `ExRegion::Storage<N>`. Check whether a set operation exceeded capacity. |
| `getRects(out, capacity, required)` | Copies all rectangles into caller storage or returns `false` without copying a partial result. |

Check `empty()` before reading `extent`. The internal `boxes` pointer can change when you modify the region.

![Removing a 20-pixel-wide vertical strip from the center of a 100×60 region leaves two boxes, one on each side.](img/libex2-01-03-region.svg)

```cpp
#include <extk2.h>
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
| `static create(w, h, type)` / `init(w, h, type)` | Pixel memory allocation. Set the initial color separately |
| `init(w, h, type, buffer)` | Borrows writable pixels. A zero stride selects the minimum row size. |
| `load(fname, query = false)` | Reads supported BMP, GIF, JPEG, PNG, and TIFF files. With `query = true`, `bits` stays `nullptr`. |
| `loadFd(file, imageFormat, query = false)` | Reads an open file from the beginning and restores its position. Pass `Ex_IMM_GIF` for GIF or `Ex_IMM_TIFF` for TIFF. |
| `getBitsSize()` / `clear()` | Return stride × height or release owned pixels. The caller retains borrowed memory. |
| [`ExImage::premultiplyArgb(argb)`](../../../refdoc/en/api/ExImage.md#premultiplyargb) | Converts straight `0x80FF0000` to `0x80800000` for `setPixel()` or `fill()`. |
| `ExImage::fill()`, `exglBitmapFill()` | Fill the whole image or a box. Passing inside and outside values to `exglBitmapFill()` fills the entire image in one pass. |
| `exglBitmapDrawBox()` | Draw a one-pixel border inside the clipped box. A 1×1 box draws one pixel. |
| `exglBitmapBlit()` | Copy all four channels (`Copy`, the default), copy only alpha (`Alpha`), or composite premultiplied pixels (`Over`). |
| [`ExglCtx::drawImage()`](../../../refdoc/en/api/ExImage.md#exglctxdrawimage) | Composite the image at the requested size with the canvas origin, clip, and damage region applied. |
| Members | `width`, `height`, `bpp`, `bpl`, `bits` |

[GIF decoding](../../../refdoc/en/api/ExImage.md#load) defaults to `CONF_IMM_GIF=y` in EXGL and Cairo builds. The decoder reads the first frame of a GIF87a or GIF89a file as a still image the size of the logical screen. It supports transparency and interlacing. `ExImage` does not play animations or write GIF files.

For Classic TIFF (`.tif` or `.tiff`), the decoder reads only the first page. With the default `CONF_IMM_TIFF=y`, EXGL and Cairo share a built-in decoder for uncompressed, PackBits, and LZW data. Check the [supported formats and size limits](../../../refdoc/en/api/ExImage.md#load) when preparing files.

The JPEG decoder currently reads images at half scale. Image queries also report the output dimensions. The decoder does not support progressive JPEG. When reading a 32-bit PNG, the decoder premultiplies the color channels by alpha. `preMultiply()` is a protected member. In builds that support PNG output, the public [`savePng()`](../../../refdoc/en/api/ExImage.md#savepng) function returns `true` on success.

The example initializes the image to transparent black with `fill(0)` and fills a smaller box with translucent red. [`exglBitmapFill()`](../../../../libex2/exgl/exgl.h) uses `ExglFillMode::Replace` by default, so it writes all four channels directly. The example checks the first pixel in the box with `getPixel()`.

```cpp
#include <extk2.h>

int main() {
    ExImage image;
    if (!image.init(32, 16, Ex_IMAGE_DIRECT_8888) || !image.fill(0)) return 1;
    const ExBox box(4, 2, 28, 14);
    if (!exglBitmapFill(image, box, 0x80800000U)) return 1;
    uint32 pixel = 0;
    return image.getPixel(box.l, box.t, pixel) && pixel == 0x80800000U ? 0 : 1;
}
```

## 14. Runtime type checks with ExObject

Called on a child widget, [`getWindow()`](../../../../libex2/extk/exwidget.cpp) follows the parent chain to its `ExWindow`. What happens when you detach the panel containing the child?

![When the panel is attached to Preview, the path from the child to Preview runs through the panel. Detaching the panel preserves the child’s parent, but getWindow() returns nullptr.](img/libex2-01-04-window-tree.svg)

The following example attaches a panel and a child to `Preview`, a subclass of `ExWindow`. Declaring [type information](../../../../libex2/excu/exobject.h) lets you check whether the actual object is a `Preview` even when the return type is `ExWindow*`. The example builds the widget tree without creating an operating system window.

```cpp
#include <extk2.h>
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

On x86-64 Linux, save the code as `extk-1.2/preview.cpp`. Run the following commands from `extk-1.2/` using the X11 library built in [Section 1](#1-headers-and-a-minimal-app). This example needs only `libex2` to check types and tree links.

```sh
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    $(pkg-config --cflags freetype2) preview.cpp -Lout/dbg -lex2_x11_x64 \
    -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o preview
./preview
```

The example prints `parent: Preview=1, detached: null=1`. The first value confirms that `root` points to `window`. The [base type and actual type](libec2-01.md#5-checking-types-without-rtti) are `ExWindow` and `Preview`, respectively. The second value shows that after `panel.detachParent()`, walking up the tree from `child` no longer reaches `window`. The final `child.detachParent()` detaches `child` from `panel`.

## Wrapping up

In this example, `drawBkgd()` paints the main window and button backgrounds at different brightness levels. When you press and release the button, `onActivate()` requests that the main loop exit. Separating drawing from input handling lets you change the button's appearance and behavior independently.

The next article explores the design of `ExCallback`, which handles button actions. To run an example that uses this API, follow [Using the appdemo example](appdemo-01.md). Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/libex2/`)
- [Building your own app from the example patterns in appdemo](appdemo-03.md)
- License: MPL-2.0
