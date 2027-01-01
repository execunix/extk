# ExWindow class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExWindow.md)

Show a top-level window and switch full-screen mode on or off. Manage pointer capture, keyboard focus, and display updates.

[libex2/extk/exwindow.h](../../../../libex2/extk/exwindow.h) · [libex2/extk/exwindow.cpp](../../../../libex2/extk/exwindow.cpp) · [libex2/extk/exwproc.cpp](../../../../libex2/extk/exwproc.cpp) · [libex2/excu/excallback.cpp](../../../../libex2/excu/excallback.cpp)

The base class is [ExWidget](ExWidget.md).

[`create`](#create) · [`init`](#init) · [`showWindow`](#showwindow) · [`hideWindow`](#hidewindow) · [`setTitle`](#settitle) · [`showFullScreen`](#showfullscreen) · [`isFullScreen`](#isfullscreen) · [`getHwnd`](#gethwnd) · [`destroy`](#destroy) · [`getCapture`](#getcapture) · [`getEntered`](#getentered) · [`setCapture`](#setcapture) · [`render`](#render) · [`flush`](#flush) · [`paint`](#paint) · [`addFilter`](#addfilter) · [`removeFilter`](#removefilter) · [`addHandler`](#addhandler) · [`removeHandler`](#removehandler) · [`exmsg`](#exmsg) · [`repeatMsg`](#repeatmsg) · [`onRepeatBut`](#onrepeatbut) · [`giveFocus`](#givefocus) · [`moveFocus`](#movefocus) · [`getFocused`](#getfocused)

## create

Allocate and initialize an `ExWindow` object.

**Synopsis**

```cpp
#include <extk2.h>

static ExWindow* create(const char* name, int32 w, int32 h);
```

**Arguments**

- `name` — UTF-8 name to copy. Also used as the initial title on Windows and X11.
- `w`, `h` — Logical width and height of the client area in pixels.

**Library**

`libex2`

**Description**

Sets `Ex_FreeMemory` on a new `ExWindow` and calls `init()`. Call `destroy()` when finished. Leave deletion to `ExApp::collect()`. For a window stored as a member or an instance of a derived class, use `init()` on the object you own.

`create()` prepares the `ExWindow` object. To show a native window, attach and initialize an `ExCanvas` in `canvas`, then call `showWindow()`. On Linux, set `flushFunc` before calling `showWindow()`. The window owns the attached canvas.

**Returns**

A pointer to the new `ExWindow`, or `nullptr` if allocation or `init()` fails.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::init`](ExWindow.md#init) · [`ExCanvas::init`](ExCanvas.md#init) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExApp::collect`](ExApp.md#collect) · [Examples](#examples)

## init

Initialize a top-level widget at the origin with the specified size.

**Synopsis**

```cpp
#include <extk2.h>

uint32 init(const char* name, int32 w, int32 h);
```

**Arguments**

- `name` — Window name. Windows and X11 also use this UTF-8 string as the initial window title.
- `w` — Logical display width.
- `h` — Logical display height.

**Library**

`libex2`

**Description**

Calls `ExWidget::init()` without a parent and sets `Ex_Rebuild`. The native window and canvas are created later. Register filters and handlers for window creation messages before the first call to `showWindow()` or `showFullScreen()`.

**Returns**

Returns `0` on success and `1` if storing the name failed.
For caller-owned name storage see [ExWidget::init](ExWidget.md#init).

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::create`](ExWindow.md#create) · [`ExWidget::init`](ExWidget.md#init) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::showFullScreen`](ExWindow.md#showfullscreen) · [`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [Examples](#examples)

## showWindow

Create a window or show a previously registered window.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
bool showWindow(DWORD dwExStyle, DWORD dwStyle,
                int32 x = CW_USEDEFAULT, int32 y = CW_USEDEFAULT);
#else
bool showWindow(ulong type, int32 x = 0, int32 y = 0);

bool showWindow(ulong type, int32 x, int32 y, bool legacyResize);
#endif

bool showWindow();
```

**Arguments**

- `dwExStyle`, `dwStyle` — Windows extended and basic window styles. Use `0UL` and `WS_OVERLAPPEDWINDOW` for a standard desktop window.
- `type` — Unused by the current Linux implementation. Pass `0UL` on creation.
- `x` — Horizontal position of the window on X11 or Windows. Ignored on fb0.
- `y` — Vertical position of the window on X11 or Windows. Ignored on fb0.
- `legacyResize` — The three-argument overload uses `true`. Pass `false` only for an X11 host that manages a resizable window directly.

**Library**

`libex2`

**Description**

On Windows, the size passed to `init()` determines the client area. The library adds the non-client frame and title bar before creating the Unicode window.

On X11, setting `legacyResize` to `false` suppresses both `ResizeRedirectMask` and the initial `WM_SIZE`. The host must then set the initial canvas size and handle `ConfigureNotify`. The fb0 backend ignores this option.

For the default behavior, prepare the GUI event loop and call the overload that takes arguments. It registers the handle, processes `WM_CREATE` synchronously, and queues the initial `WM_SIZE` with a lifetime token. If posting the size fails, the function unregisters and clears the handle. The no-argument overload maps an existing window on X11 and takes no further action on fb0.

Use the overload with arguments only once to create the window. On fb0, the handle defaults to the window address unless supplied explicitly. Default `WM_SIZE` processing enforces a 640 × 360 minimum for regular X11 windows. Full-screen and fb0 windows are exempt. If the size is unchanged, `WM_SIZE` skips `Ex_CbLayout`. Call `layout()` explicitly during `WM_CREATE` when the initial layout is required.

**Returns**

On Windows, returns `false` if sizing, creation, handle registration, or updating fails. A previously hidden window is expected on the first call. On Linux, returns `false` if a creation callback destroys the window or posting the initial size fails. The no-argument overload returns `true` on fb0 and for a regular X11 window. For an X11 full-screen window, it raises the window and returns the result of sending a new full-screen request. It does not wait for the X server to finish.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::hideWindow`](ExWindow.md#hidewindow) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::init`](ExWindow.md#init) · [`ExWindow::showFullScreen`](ExWindow.md#showfullscreen) · [`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExPostMessage`](Global.md#expostmessage) · [`ExWindow::destroy`](ExWindow.md#destroy) · [Examples](#examples)

## hideWindow

Hide an existing window and keep its handle.

**Synopsis**

```cpp
#include <extk2.h>

bool hideWindow();
```

**Library**

`libex2`

**Description**

On Windows, calls `ShowWindow(hwnd, SW_HIDE)`. On X11, unmaps the window with `XUnmapWindow()` and sends the request with `XFlush()`. To show the same window again, use `showWindow()` without arguments. The framebuffer display remains unchanged on fb0.

**Returns**

On Windows, returns `true` only if the window was previously visible. Returns `false` if already hidden or missing a handle. On X11, returns `true` if both the display and handle are available, otherwise `false`. Always returns `true` on fb0.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExWindow::destroy`](ExWindow.md#destroy) · [Examples](#examples)

## setTitle

Update the title of an existing window using UTF-8 text.

**Synopsis**

```cpp
#include <extk2.h>

bool setTitle(const std::string& title);
```

**Arguments**

- `title` — UTF-8 text for the window caption. An empty string clears the caption. Embedded NULs are invalid.

**Library**

`libex2`

**Description**

Call after creating the window with `showWindow()` or `showFullScreen()`. The widget name supplied to `init()` stays unchanged.

| Platform | Behavior |
| --- | --- |
| X11 | Sets `_NET_WM_NAME` as `UTF8_STRING`. Also sets `WM_NAME` using the window manager text encoding, with a UTF-8 fallback if conversion fails. |
| Windows | Converts UTF-8 to UTF-16 and calls `SetWindowTextW()`. |
| fb0 | Has no native window caption and returns `false`. |

**Returns**

On Windows, returns `true` after successfully setting the title. On X11, returns `true` after sending the request. The window manager can update the display later. Returns `false` on invalid input, a missing window handle, or a failed update.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::showWindow`](#showwindow) · [`exValidUtf8`](ExIconv.md#exvalidutf8) · [`exUtf8ToWide`](ExIconv.md#exutf8towide) · [Examples](#examples)

## showFullScreen

Create a full-screen window or switch an existing window to full screen.

**Synopsis**

```cpp
#include <extk2.h>

bool showFullScreen(ulong type = 0UL, ...);
```

**Arguments**

- `type` — Reserved. Omit it or pass `0UL`.
- `...` — Additional arguments are unused.

**Library**

`libex2`

**Description**

Prepare the GUI environment and initialize the window with `init()`. This call creates the window if needed. An existing window, including a hidden one, is shown using the same handle. Repeated calls keep the window in full-screen mode.

| Platform | Display area and behavior |
| --- | --- |
| Windows | A new window uses the primary monitor. An existing window uses its current monitor. The window covers the entire monitor with the `WS_POPUP` style. Child windows and windows with menus cannot be switched. |
| X11 | Uses the root window size and requests `_NET_WM_STATE_FULLSCREEN` with EWMH. The window manager may process the resize asynchronously. The window is borderless even without a window manager. |
| fb0 | If both dimensions of `ExApp::smSize` are positive, they specify the logical size. Otherwise, the window keeps its current logical resolution. The initial size is the one passed to `init()`. Do not swap the dimensions again to account for rotation. |

Before requesting full screen, the library prepares a canvas with origin (0, 0) at the requested size. If borrowed storage is too small or the default canvas cannot allocate the new buffer, the function returns `false` and keeps the existing buffer and layout. Retry after providing enough storage.

When creating the window on Linux, the library processes `WM_CREATE` before queuing the initial `WM_SIZE`. Register message filters and handlers before making the call.

**Returns**

Returns `true` if the library processes the full-screen request. Returns `false` for an invalid window or if creation or the display request fails. On X11, the window manager may still be processing the request after the function returns `true`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::init`](ExWindow.md#init) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::isFullScreen`](ExWindow.md#isfullscreen) · [`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [Examples](#examples)

## isFullScreen

Check whether full-screen mode has been requested for the current window.

**Synopsis**

```cpp
#include <extk2.h>

bool isFullScreen() const noexcept;
```

**Library**

`libex2`

**Description**

Reads the request state stored in `ExWindow`. It does not query the window manager for the actual display state or confirmation. On X11, use the reported window dimensions when updating the layout.

**Returns**

Returns `true` if the window is alive, has a handle, and has a full-screen request in effect. Returns `false` before the first full-screen request or after destruction. Hiding the window preserves the request state.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::showFullScreen`](ExWindow.md#showfullscreen) · [`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExWindow::destroy`](ExWindow.md#destroy) · [Examples](#examples)

## getHwnd

Get the window handle used to address messages.

**Synopsis**

```cpp
#include <extk2.h>

HWND getHwnd() const noexcept;
```

**Library**

`libex2`

**Description**

Windows uses the registered `HWND`. X11 uses the ID of the created window. On fb0, registration derives the handle from the object's address the first time the window is registered without an explicit handle. For asynchronous work, pass both the handle and a lifetime token obtained while the window is alive.

**Returns**

The stored `HWND` value. The handle alone cannot establish whether the object is still alive.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExPostMessage`](Global.md#expostmessage) · [Examples](#examples)

## destroy

Destroy the window and its descendants.

**Synopsis**

```cpp
#include <extk2.h>

uint32 destroy() override;
```

**Library**

`libex2`

**Description**

Clears the current message pointer and calls `ExWidget::destroy()` to clean up the tree. Disjoint windows attached to the tree also clear their input references and unregister their handles after each window's `Ex_CbDestroyed` notification. On X11, the function asks the server to destroy the window if a handle exists. On Windows, `DestroyWindow()` sends `WM_DESTROY` to detach the handle. A window whose lifetime has ended does not receive a new current-message pointer. Stop using the window's members after destruction. On Linux, the function unregisters any registered handle and processes `WM_DESTROY`.

Linux sends `WM_DESTROY` to the filters on detachment and then to the handlers unless a filter returns `Ex_Break`. Windows detaches the handle and returns directly for this message. Use `Ex_CbDestroyed` for cleanup shared by both platforms.

Detaching the registered main window handle clears `ExApp::mainWnd`. On Windows, the `WM_DESTROY` handler posts `WM_QUIT` with `PostQuitMessage(EXIT_SUCCESS)`. On Linux, detachment calls [`ExQuitMainLoop()`](Global.md#exquitmainloop). With a separate GUI thread running under [`ExApp::runGui()`](ExApp.md#rungui), this function requests a stop with `exWatchDisp->setHalt()`. In a single-threaded GUI, it posts `WM_QUIT` to the internal queue and calls `setHalt()` if posting fails.

`ExApp::collect()` deletes windows allocated by `create()`. Keep caller-owned windows alive until they leave the pending detachment list. Clear `ExApp::mainWnd` yourself when cleaning up a main window without a handle.

**Returns**

Returns `0` for a newly destroyed window or `1` if its memory is still valid and it was already marked as destroyed.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExApp::collect`](ExApp.md#collect) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [Examples](#examples)

## getCapture

Get the widget that holds pointer capture in this window.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getCapture() const noexcept;
```

**Library**

`libex2`

**Description**

Reads the stored target without performing a new hit test or changing focus.

**Returns**

The widget holding capture, or `nullptr` if none.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [Examples](#examples)

## getEntered

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getEntered() const noexcept;
ExWidget* getPressed() const noexcept;
```

**Library**

`libex2`

**Description**

The [default pointer handler](../../../../libex2/extk/exwproc.cpp) updates the entered widget before notifying the previous widget of a leave. If the leave callback hides or detaches the new target, the handler can skip the enter notification. During capture, the entered widget can differ from the widget under the pointer.

The handler records the pressed widget before sending `Ex_CbButPress`. On release, it sends `Ex_CbButRelease` to that widget first. It sends `Ex_CbActivate` only if the callback leaves the target intact, the release position selects the same widget, and [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) is clear.

**Returns**

`getEntered()` returns the recorded enter target and `getPressed()` returns the recorded press target. Each returns `nullptr` when its target is absent. Query again after callbacks that may hide or destroy widgets.

**Classification**

Use on the GUI thread.

**See also**

[`getCapture`](#getcapture) · [`setCapture`](#setcapture) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [Examples](#examples)

## setCapture

Specify the widget that receives captured pointer movements within the window.

**Synopsis**

```cpp
#include <extk2.h>

void setCapture(ExWidget* wgt) noexcept;
```

**Arguments**

- `wgt` — Widget in the same window. Pass `nullptr` to release capture.

**Library**

`libex2`

**Description**

Stores the capture pointer without checking window membership or visibility and without requesting an operating system pointer grab. Release capture when a drag ends or is canceled. The window releases capture when the target or an ancestor is hidden, detached, or destroyed.

Independently, the Windows procedure requests native capture on a left button press and releases it on button up. Losing capture while pressed sends a `WM_LBUTTONUP` marked with `Ex_PtrCancelled`.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::getCapture`](ExWindow.md#getcapture) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [Examples](#examples)

## render

Draw the damaged parts of the window into the back buffer.

**Synopsis**

```cpp
#include <extk2.h>

uint32 render();

uint32 render(ExRegion& painted);
```

**Arguments**

- `painted` — Separate object to receive the final update region. It must be distinct from `canvas->update`.

**Library**

`libex2`

**Description**

Requires an initialized canvas and calls `ExRender::render()`. The result may include both the old and new positions of a moved widget. After drawing, read the output argument to determine the region to copy to the display. The caller transfers that region to the device.

A change to position, size, visibility, or opacity triggers a new calculation of visible regions. Drawing calls `drawFunc` from back to front for widgets intersecting the update region, skipping areas fully covered by opaque widgets. The last argument of the [draw callback](ExCallback.md#exdrawfunc), `damage`, specifies the region to draw. The callback may read the state of any widget and draw only inside that region. The callback must never modify a widget or call [`damage()`](ExWidget.md#damage). Change widget state and request updates in an input handler or a timer callback.

**Returns**

Both overloads return `0` on success. They return `1` if the canvas is missing, the root buffer is unavailable or too small for the visible root, or the renderer discards the frame because of a shared region storage error, a clip region overflow, or a private canvas resize failure. Check `painted.empty()` only after success.
On failure the renderer clears `painted` and schedules a full rebuild for the next render. Skip copying and saving the pixels of the failed canvas.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExRender::render`](ExRender.md#render) · [`ExWidget::damage`](ExWidget.md#damage) · [`ExWindow::flush`](ExWindow.md#flush) · [Examples](#examples)

## flush

Run the display update function registered with the window.

**Synopsis**

```cpp
#include <extk2.h>

uint32 flush();
```

**Library**

`libex2`

**Description**

Requires a valid canvas and `flushFunc`. Passes the window and the address of `canvas->update` to the function. An application that drives the display directly can call `render(painted)` in that function and transfer only the resulting region.

Before waiting for input, the main loop calls `flush()` on `ExApp::mainWnd`. It retries a failed main window render even without new input. Consecutive failures double the idle wait limit from 16 ms to one second. Earlier timers and pending messages take precedence. Flush other windows explicitly.
On Windows the default `onExFlush()` copies the updated region to a device context after `render(painted)` succeeds. The Linux default is empty, so install an output function for your display.

**Returns**

The current implementation always returns `0` after `flushFunc` returns. This value indicates neither rendering nor transfer success. Check the result of [`render(painted)`](#render) in the callback and [`frameFailed()`](ExCanvas.md#framefailed) before saving the canvas rendered by that callback.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::paint`](ExWindow.md#paint) · [`ExWindow::render`](ExWindow.md#render) · [`ExWidget::damage`](ExWidget.md#damage) · [`ExMainLoop`](Global.md#exmainloop) · [Examples](#examples)

## paint

Run the presentation callback for `WM_PAINT`.

**Synopsis**

```cpp
#include <extk2.h>

uint32 paint();
```

**Library**

`libex2`

**Description**

Default processing of `WM_PAINT` calls this method when the window has a canvas. It passes the window and update region to `paintFunc(this, &canvas->update)`. Direct calls also require a valid canvas and callback.

On Windows the default `onWmPaint()` presents the result between `BeginPaint()` and `EndPaint()` only if rendering succeeds. The Linux default is empty. Configure `paintFunc` and `flushFunc` separately for the required output paths.

**Returns**

The current implementation always returns `0` after `paintFunc` returns. If rendering fails on Windows, the default callback still pairs `BeginPaint()` with `EndPaint()` and skips the pixel transfer.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::render`](ExWindow.md#render) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::addFilter`](ExWindow.md#addfilter) · [Examples](#examples)

## addFilter

Register a filter to receive window messages before default processing.

**Synopsis**

```cpp
#include <extk2.h>

void addFilter(uint32 (*f)(void*, ExWindow*, ExCbInfo*), void* d,
                const uint8 prio = 5U);

template <typename A, class W, typename C>
void addFilter(uint32 (*f)(A*, W*, C*), A* d, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addFilter(A* d, uint32 (A::*f)(W*, C*), const uint8 prio = 5U);

bool addFilter(ExCallback& cb, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddFilterCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint8 prio = 5U) noexcept;
bool addFilter(ExCallback&&, uint8 prio = 5U) = delete;
```

**Arguments**

- `f` — Function or member function. Use an `ExWidget` type for `W` and an `ExCbInfo` type for `C` compatible with the actual window and callback information.
- `d` — Data passed to the function or receiver of a member function. Keep it alive until removal.
- `cb` — A previously constructed callback.
- `pool` — [Fixed pool](ExCallback.md#excallbackpool) that stores the copy. Keep it alive until all handle use and active calls have ended.
- `src` — Callback whose target the pool copies. The copy does not extend the lifetime of the receiver or objects referenced by a capture.
- `prio` — Lower values run first. Defaults to `5U`. At equal priority, the most recent registration runs first.

**Library**

`libex2`

**Description**

Passing `cb` links the object directly without allocating a node. Overloads taking a function and a receiver or data pointer allocate a node at registration. Call `cb.unbind()` to remove that exact object.

Ordinary window messages pass through filters, default processing, and handlers in that order. `cbinfo->type` is `Ex_CbFilter`. Use `cbinfo->exmsg` only during the callback and copy any fields you need. After blocking input or handling a shortcut, return `Ex_Break` to skip the remaining filters, default processing, and handlers.

Return `Ex_Continue` to proceed, `Ex_Remove` to remove this registration and proceed, or `Ex_End` to remove it and stop the chain. A callback added to this list during dispatch becomes eligible after the outermost invocation returns.

**Returns**

The `ExCallback&` overload returns `true` on success and `false` if the callback is empty, already registered, or pending removal. The function-pointer overloads return no value. [`tryAddFilterCopy()`](ExCallback.md#excallbackpool) copies the target of `src` into `pool` and returns a registration handle, or an empty handle on failure.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::removeFilter`](ExWindow.md#removefilter) · [`ExWindow::addHandler`](ExWindow.md#addhandler) · [`ExWindow::exmsg`](ExWindow.md#exmsg) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [Examples](#examples)

## removeFilter

Remove one registered window filter.

**Synopsis**

```cpp
#include <extk2.h>

void removeFilter(const ExCallback& cb);
```

**Arguments**

- `cb` — Callback with the same function and data or receiver as the original registration.

**Library**

`libex2`

**Description**

Removes the first matching entry and does nothing if there is no match. For duplicate registrations, remove each one before releasing the receiver. During dispatch, removal marks the entry to be skipped and erases it when the outermost invocation finishes.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExWindow::removeHandler`](ExWindow.md#removehandler) · [Examples](#examples)

## addHandler

Register a handler to receive window messages after default processing.

**Synopsis**

```cpp
#include <extk2.h>

void addHandler(uint32 (*f)(void*, ExWindow*, ExCbInfo*), void* d,
                const uint8 prio = 5U);

template <typename A, class W, typename C>
void addHandler(uint32 (*f)(A*, W*, C*), A* d, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addHandler(A* d, uint32 (A::*f)(W*, C*), const uint8 prio = 5U);

bool addHandler(ExCallback& cb, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddHandlerCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint8 prio = 5U) noexcept;
bool addHandler(ExCallback&&, uint8 prio = 5U) = delete;
```

**Arguments**

- `f` — Function or member function. Use an `ExWidget` type for `W` and an `ExCbInfo` type for `C` compatible with the actual window and callback information.
- `d` — Data passed to the function or receiver of a member function. Keep it alive until removal.
- `cb` — A previously constructed callback.
- `pool` — [Fixed pool](ExCallback.md#excallbackpool) that stores the copy. Keep it alive until all handle use and active calls have ended.
- `src` — Callback whose target the pool copies. The copy does not extend the lifetime of the receiver or objects referenced by a capture.
- `prio` — Lower values run first. Defaults to `5U`. At equal priority, the most recent registration runs first.

**Library**

`libex2`

**Description**

Passing `cb` links the object directly without allocating a node. Overloads taking a function and a receiver or data pointer allocate a node at registration. Call `cb.unbind()` to remove that exact object.

If default processing leaves the message unconsumed and the window and handle are still valid, the callback receives `Ex_CbHandler` in `cbinfo->type`. Default processing consumes `WM_PAINT` and `WM_ERASEBKGND`, so observe them in a filter. `Ex_Break` skips the remaining handlers.

`cbinfo->exmsg` is valid only during the callback. To forward keys from the focused widget up the parent chain, call `ExFocusScope(*wnd).dispatchKey(*cbinfo->exmsg)` in either a filter or a handler.

Return `Ex_Continue` to proceed, `Ex_Remove` to remove this registration and proceed, or `Ex_End` to remove it and stop the chain. A callback added to this list during dispatch becomes eligible after the outermost invocation returns.

**Returns**

The `ExCallback&` overload returns `true` on success and `false` if the callback is empty, already registered, or pending removal. The function-pointer overloads return no value. [`tryAddHandlerCopy()`](ExCallback.md#excallbackpool) copies the target of `src` into `pool` and returns a registration handle, or an empty handle on failure.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::removeHandler`](ExWindow.md#removehandler) · [`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExEmitMessage`](Global.md#exemitmessage) · [Examples](#examples)

## removeHandler

Remove one registered window handler.

**Synopsis**

```cpp
#include <extk2.h>

void removeHandler(const ExCallback& cb);
```

**Arguments**

- `cb` — Callback with the same function and data or receiver as the original registration.

**Library**

`libex2`

**Description**

Removes the first matching entry and does nothing if there is no match. For duplicate registrations, remove each one before releasing the receiver. During dispatch, removal marks the entry to be skipped and erases it when the outermost invocation finishes.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::addHandler`](ExWindow.md#addhandler) · [`ExWindow::removeFilter`](ExWindow.md#removefilter) · [Examples](#examples)

## exmsg

Point to the message currently being dispatched.

**Synopsis**

```cpp
#include <extk2.h>

ExMsg* exmsg;
```

**Library**

`libex2`

**Description**

The pointer is valid only during dispatch. Never use the original pointer in a timer or asynchronous completion callback. Copy any values needed later before the callback returns.

**Value**

A message pointer, which may be `nullptr` when no message is being dispatched.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::repeatMsg`](ExWindow.md#repeatmsg) · [`ExMsg::ExMsg`](ExMsg.md#exmsg) · [Examples](#examples)

## repeatMsg

Store the button press message in the window.

**Synopsis**

```cpp
#include <extk2.h>

ExMsg repeatMsg{None};
```

**Library**

`libex2`

**Description**

The window copies the press message when button auto-repeat starts. Each repeat callback receives a fresh copy, so coordinate changes made during one callback do not carry over to the next.

**Value**

An `ExMsg` value owned by the window.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::onRepeatBut`](ExWindow.md#onrepeatbut) · [`ExWindow::exmsg`](ExWindow.md#exmsg) · [Examples](#examples)

## onRepeatBut

Deliver repeated input from the button auto-repeat timer.

**Synopsis**

```cpp
#include <extk2.h>

uint32 onRepeatBut(ExTimer* timer, ExCbInfo* cbinfo);
```

**Arguments**

- `timer` — Timer that triggered the repeat. The current implementation ignores this argument.
- `cbinfo` — Valid callback information supplied by the timer.

**Library**

`libex2`

**Description**

If the pointer is still over the pressed widget, the function increments the repeat count. It sends `Ex_CbButRepeat` and the repeat count to the `Ex_CbActivate` listener list. The copy of the press message referenced by `exmsg` is valid only during this call.

**Returns**

The result of listener dispatch, or `Ex_Continue` if no listener ran.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::repeatMsg`](ExWindow.md#repeatmsg) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [Examples](#examples)

## giveFocus

Move keyboard focus to a widget in the window or clear focus.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* giveFocus(ExWidget* newFocus);
```

**Arguments**

- `newFocus` — This window or a visible widget belonging to it. The caller retains ownership. Pass `nullptr` to clear focus.

**Library**

`libex2`

**Description**

Focus stays where it is if the target is hidden, destroyed, marked `Ex_Blocked`, or belongs to another window. A widget in a disjoint window can receive focus only from that window. To check `Ex_Ghost` and blocked ancestors as well, first call `ExFocusScope::available()`. When focus changes, the function updates `Ex_Focused` along the focus path and requests a redraw for widgets marked `Ex_FocusRender`. After sending `Ex_CbLostFocus`, it rechecks the new target's lifetime and parent path. If the callback detached or destroyed the target, the function skips `Ex_CbGotFocus`. For a valid target, it updates the focus pointer and sends `Ex_CbGotFocus`.

Loss notifications travel from the previous target toward its parents. Gain notifications travel down the new path to the target. Shared ancestors keep focus, but an ancestor that becomes the direct target receives `Ex_CbGotFocus`. `cbinfo->subtype` is `1` for a direct target and `0` for an ancestor. `cbinfo->data` carries the requested new target.

Each thread has room for 256 focus path nodes. If the old and new paths together with any reentrant calls exceed that limit, the function logs a warning and keeps the current focus. If a callback changes or clears focus with `giveFocus()`, the outer transition stops and preserves the new focus state.

**Returns**

A non-owning pointer to the widget that has focus when processing finishes, or `nullptr` if none. If the request is rejected, the function returns the previous pointer.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::moveFocus`](ExWindow.md#movefocus) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::move`](ExFocusScope.md#move) · [Examples](#examples)

## moveFocus

Request focus one step away in the widget tree.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* moveFocus(uint32 dir);
```

**Arguments**

- `dir` — `Ex_DirUp` selects the previous sibling, `Ex_DirDown` the next sibling, `Ex_DirLeft` the parent, and `Ex_DirRight` the first child.

**Library**

`libex2`

**Description**

The sibling list wraps. With no focus, up or left selects the window, while down or right selects the last widget returned by `last()`. This sample method tries `giveFocus()` at most once. It stops at a hidden or blocked candidate. Use `ExFocusScope::move()` for a separate traversal order.

**Returns**

The widget with focus after the request. If no move is possible, the previous focus remains. Returns `nullptr` when nothing has focus.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [`ExFocusScope::move`](ExFocusScope.md#move) · [Examples](#examples)

## getFocused

Get the widget recorded as the window's current focus target.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getFocused() const noexcept;
```

**Library**

`libex2`

**Description**

Returns the stored pointer without rechecking visibility or input eligibility. During `Ex_CbLostFocus`, the function returns the previous target. During `Ex_CbGotFocus`, it returns the new one. Query again after a callback that might change focus or destroy the target.

**Returns**

A non-owning pointer to the currently focused widget, or `nullptr` if none.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExFocusScope::available`](ExFocusScope.md#available) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [Examples](#examples)

## Examples

![The hidden field cannot take focus. After it is shown, focus moves and only the first render calls present.](img/ExWindow.svg)

Check whether a search field can take focus before asking the window to move focus. Render twice to an in-memory canvas and call `present` only when there is a region to display.

```cpp
#include <extk2.h>
#include <cstdio>

bool focusSearchField(ExWindow& window, ExWidget& field) {
    if (!ExFocusScope::available(window, &field, Ex_FocusRender)) return false;
    return window.getFocused() == &field || window.giveFocus(&field) == &field;
}

void renderFrame(ExWindow& window, void (*present)(const ExRegion&)) {
    ExRegion painted;
    if (window.render(painted) != 0U) return;
    if (!painted.empty()) present(painted);
}

void present(const ExRegion& r) {
    std::printf("present=%d\n", r.n_boxes);
}

int main() {
    ExWindow window;
    window.init("search", 320, 200);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(320, 200)) return 1;
    ExWidget field;
    const ExRect bounds(8, 8, 160, 32);
    field.init(&window, "query", &bounds);
    field.setFlags(Ex_FocusRender);

    field.setVisible(false);
    std::printf("hidden=%d\n", focusSearchField(window, field));
    field.setVisible(true);
    std::printf("shown=%d\n", focusSearchField(window, field));

    renderFrame(window, present);
    renderFrame(window, present);
    window.destroy();
}
```

The hidden field gives `hidden=0`. Showing it gives `shown=1`. Compare the result of `giveFocus()` with the target because the function returns the widget that actually has focus after the request.

The first frame updates the entire window and prints `present=1` once. The second frame leaves `painted` empty. Use the same check in a window's `flushFunc` to skip unnecessary display copies.

[Build and run this example](README.md#run-standalone-examples)

**Request full screen and check the handle**

Use this function in a GUI application after calling `init()`. It creates a full-screen window on the first display request. For an existing window, it checks that the handle is preserved.

```cpp
#include <extk2.h>

bool requestFullScreen(ExWindow& window) {
    const auto previous = window.getHwnd();
    if (!window.showFullScreen()) return false;
    return window.isFullScreen() && (!previous || previous == window.getHwnd());
}
```

Call `requestFullScreen(window)` twice. If both requests succeed, both calls return `true` and the handle stays the same. On X11, the window manager may still be processing the resize.

**Change the caption after opening a file**

Call `showFileTitle(window)` on a window that already exists on X11 or Windows. The caption shows `한글 문서.xml`. Code that looks up the widget by name can keep using its original name.

```cpp
#include <extk2.h>

bool showFileTitle(ExWindow& window) {
    return window.setTitle(u8"한글 문서.xml");
}
```

**Move focus between siblings**

Check the lifetime of a window and two siblings without opening a native window. Run outside callbacks.

```cpp
#include <extk2.h>

bool testSiblingFocus() {
    ExWindow* window = ExWindow::create("settings", 800, 480);
    ExWidget first, second;
    first.init(window, "first");
    second.init(window, "second");
    const bool moved = window->giveFocus(&first) == &first &&
                       window->moveFocus(Ex_DirDown) == &second;
    window->destroy();
    ExApp::collect();
    return moved;
}
```

A `true` result confirms that focus reached the second widget. `collect()` deletes the dynamically allocated window. The two local widgets are destroyed on return.

**Filter input and handle a refresh message**

Call `attach()` once before showing the window. The filter blocks mouse messages, and the handler accepts a refresh request from the application.

```cpp
#include <extk2.h>

constexpr int32 refreshMessage = WM_APP + 1;

struct WindowActions {
    uint32 filter(ExWindow*, ExCbInfo* info) {
        const int32 id = info->exmsg->message;
        return id >= WM_MOUSEFIRST && id <= WM_MOUSELAST ? Ex_Break : Ex_Continue;
    }

    uint32 handle(ExWindow* window, ExCbInfo* info) {
        if (info->exmsg->message != refreshMessage) return Ex_Continue;
        window->damage();
        return Ex_Break;
    }

    void attach(ExWindow& window) {
        window.addFilter(this, &WindowActions::filter, 0U);
        window.addHandler(this, &WindowActions::handle);
    }

    void detach(ExWindow& window) {
        window.removeFilter(ExCallback(this, &WindowActions::filter));
        window.removeHandler(ExCallback(this, &WindowActions::handle));
    }
};
```

After showing the window, call `ExPostMessage(ExMsg(window.getHwnd(), refreshMessage), window.lifetime())`. If posting succeeds and the message arrives, `damage()` requests a redraw. Call `detach()` while both the window and receiver are still alive.

**Connect a display callback on Linux**

This example uses the Cairo configuration of [AppGl](AppGl.md). Set `CONF_CAIRO=y` when building `appdemo` with GNU Make. To build the example directly, pass `-DCONF_CAIRO=1`, compile `appcommon/appgl.cpp` with the example, and link Cairo and FreeType. The Cairo output context must have the same logical dimensions as the initialized window canvas.

```cpp
#include <extk2.h>
#include <appgl.h>

struct ScreenOutput {
    cairo_t* out;

    void present(ExWindow* window, const ExRegion*) {
        ExRegion painted;
        if (window->render(painted) != 0U) return;
        if (painted.empty()) return;
        const auto image = AppGl::surface(window->canvas->fbo);
        if (cairo_surface_status(image.get()) != CAIRO_STATUS_SUCCESS) return;
        cairo_save(out);
        cairo_set_source_surface(out, image.get(), 0., 0.);
        cairo_paint(out);
        cairo_restore(out);
    }

    void attach(ExWindow& window) {
        window.flushFunc = ExFlushFunc(this, &ScreenOutput::present);
    }
};
```

Construct `ScreenOutput screen{out};` and call `screen.attach(window)`. A changed frame copies the entire surface. Keep `screen` and the output context alive while the callback is installed.

[x11/fullscreen.cpp](../../../../libex2/exux/tests/x11/fullscreen.cpp) · [screen.cpp](../../../../libex2/exux/tests/screen.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [Back to top](#exwindow-class) · [API index](README.md)
