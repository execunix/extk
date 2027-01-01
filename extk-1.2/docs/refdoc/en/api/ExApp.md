# ExApp class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExApp.md)

Associate the Main Watch with the main thread, manage the X11 connection and the lifetime of each `ExWindow`, and terminate the process.

[libex2/extk/exapp.h](../../../../libex2/extk/exapp.h) · [libex2/extk/exapp.cpp](../../../../libex2/extk/exapp.cpp) · [libex2/excu/exthread.cpp](../../../../libex2/excu/exthread.cpp) · [libex2/excu/exwatch.cpp](../../../../libex2/excu/exwatch.cpp) · [libex2/extk/exmodal.cpp](../../../../libex2/extk/exmodal.cpp)

[`init`](#init) · [`runGui`](#rungui) · [`mainWnd`](#mainwnd) · [`initX11`](#initx11) · [`finiX11`](#finix11) · [`btnClickTime`](#btnclicktime) · [`collect`](#collect) · [`fini`](#fini)

## init

Initialize the library and associate the Main Watch with the calling thread.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
static void init(ExWatch* self, HINSTANCE hInstance, HINSTANCE hPrevInstance,
                 LPSTR lpCmdLine, int32 nCmdShow);
#endif
#ifdef __linux__
static void init(ExWatch* self, int argc, char* argv[]);
#endif
```

**Arguments**

- `self` — Main Watch to keep alive until process shutdown. Pass `nullptr` to use the default `exWatchMain`.
- `argc`, `argv` — Arguments to `main()` on Linux. The function reads `argv[0]` and stores `ExApp::argc` and `ExApp::argv`. Keep the array and strings alive.
- `hInstance`, `hPrevInstance`, `lpCmdLine`, `nCmdShow` — Arguments to `WinMain()` on Windows. Each is stored in the static member with the same name.

**Library**

`libex2`

**Description**

Call once on the main thread at startup. [`ExModule::init()`](ExModule.md#init) sets `exWatchMain`, `exWatchDisp`, and `exWatchLast` to the same watch. On Windows, registration fails if the executable’s full path exceeds [511 bytes](ExModule.md#max_path) in UTF-8. If registration fails, `ExApp::init()` stops the process. Standalone programs can check the return value of `ExModule::init()` directly.

On Windows, the function records the primary screen size in `smSize` and registers the window class. On Linux, it initializes `smSize` to `(0, 0)`. Query X11 or the framebuffer for the screen dimensions if needed.

For a GUI application, initialize the Main Watch on the main thread with `exWatchMain->init(16U, 0U)` and call [`runGui()`](#rungui) with the watch unlocked. Existing single-threaded applications can initialize and lock `exWatchDisp` and call `ExMainLoop()` directly.

**Returns**

No return value. On Windows, the function only logs a failure to register the window class.

**Classification**

Application startup and shutdown. Call from the main thread.

**See also**

[`ExHost::init`](ExHost.md#init) · [`ExApp::initX11`](ExApp.md#initx11) · [`ExApp::mainWnd`](ExApp.md#mainwnd) · [`ExMainLoop`](Global.md#exmainloop) · [`ExApp::fini`](ExApp.md#fini) · [Examples](#examples)

## runGui

Process common I/O on the main thread and run the GUI on a second thread.

**Synopsis**

```cpp
#include <extk2.h>

static int32 runGui(ExWatch& gui, int32 (*entry)(void*), void* data = nullptr,
                    size_t maxIomux = 256U);
```

**Arguments**

- `gui` — A separate, uninitialized watch. Keep it alive until the function returns.
- `entry` — Function to call on the GUI thread. Create the windows, call [`ExMainLoop()`](Global.md#exmainloop), release widgets and windows, and return the exit code.
- `data` — Pointer passed to `entry`. Keep the object alive for the entire call.
- `maxIomux` — Maximum number of I/O registrations on `gui`, including the wake event. See [`ExWatch::init()`](ExWatch.md#init) for platform limits.

**Library**

`libex2`

**Description**

After [`init()`](#init), prepare the Main Watch on the main thread with `init(max, 0)`. Initialization leaves the Main Watch unlocked. If you subsequently lock it with `enter()`, release it with `leave()`. Supply a separate idle watch for `gui`. Call `runGui()` before assigning `mainWnd`, with both watches unlocked and neither running a modal loop.

| Thread | Watch | Responsibilities |
| --- | --- | --- |
| Main thread | `exWatchMain` | Console, pipe, and socket I/O and communication timers |
| GUI thread | `exWatchDisp` | Native events, widgets, GUI timers, rendering, and modal loops |

During the call, `exWatchDisp` and the default target `exWatchLast` point to `gui`. `runGui()` initializes and locks `gui` before calling `entry`. Do not initialize or lock it again inside `entry`. Only the watch responsible for the GUI can enter a [modal loop](ExWatch.md#beginmodal). Specify `exWatchMain` when registering common I/O.

Read values protected by another watch between [`enter()`](ExWatch.md#enter) and [`leave()`](ExWatch.md#leave). For work that must run on a particular thread, use its watch’s [`post()`](ExWatch.md#post). Send GUI input with [`ExPostMessage()`](Global.md#expostmessage).

When `entry` returns, the Main Watch wakes up and stops. If the Main Watch stops first, the caller asks `gui` to stop. The main thread joins the GUI thread, [clears any remaining messages](ExMsgFifo.md#clear) from the session, and restores the watch pointers and process hook. Unregister devices on the main thread, call `fini()` on the Main Watch, and finish with [`ExApp::fini()`](#fini).

**Returns**

Returns the exit code from `entry`. Returns `EXIT_FAILURE` if an argument is invalid, a precondition is unmet, or `gui` fails to start. With exceptions enabled, the main thread rethrows exceptions from `entry` after joining the GUI thread.

**Classification**

Linux and Windows. Call on the registered main thread.

**See also**

[`ExWatch::init`](ExWatch.md#init) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [`ExHost::runGui`](ExHost.md#rungui) · [Examples](#examples)

## mainWnd

Select the default message destination and the window to flush automatically.

**Synopsis**

```cpp
#include <extk2.h>

static ExWindow* mainWnd;
```

**Library**

`libex2`

**Description**

Ordinary messages with `hwnd` set to `None` use the main window handle at dispatch time. They have no recipient until a window is registered. When a main window exists, the GUI loop calls its `flush()` and then `ExApp::collect()` before waiting. Prepare the canvas and output callback before the first flush. The app updates all other `ExWindow` objects explicitly.

Releasing the registered main window handle clears the pointer and requests termination of the loop. If window creation fails and leaves no handle, clear the pointer before destroying the window.

**Value**

A non-owning window pointer, initially `nullptr`.

**Classification**

Application state. Set on the GUI thread.

**See also**

[`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExPostMessage`](Global.md#expostmessage) · [Examples](#examples)

## initX11

Open the X server connection and query the default screen.

**Synopsis**

```cpp
#include <extk2.h>

static bool initX11(ExWatch* watch);
```

**Arguments**

- `watch` — `exWatchDisp` for this connection. Passed to `finiX11()` on failure.

**Library**

`libex2`

**Description**

In a `CONF_X11` build, call before creating the first window. The function uses `:0.0` when `DISPLAY` is unset. It records the display, screen number, depth, visual, root window, and window manager atoms in `ExApp::x11`.

Register one event reader per connection with `ioAdd()`. The sample reader is `onXeventSample()`. If showing a window or another startup operation leaves buffered Xlib events, call `onXeventSample(watch, nullptr)` before waiting for input.

**Returns**

Returns `true` on success. Cleans up and returns `false` if the display cannot be opened, the default screen lacks a 24- or 32-bit TrueColor visual, or no root window is available. Without `CONF_X11`, returns `true` without opening a connection.

**Classification**

X11 connection management. Call from the GUI thread.

**See also**

[`ExApp::init`](ExApp.md#init) · [`onXeventSample`](Global.md#onxeventsample) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExApp::finiX11`](ExApp.md#finix11) · [Examples](#examples)

## finiX11

Release X11 input resources and close the display connection.

**Synopsis**

```cpp
#include <extk2.h>

static bool finiX11(ExWatch* watch);
```

**Arguments**

- `watch` — `exWatchDisp` passed to `initX11()`. The current implementation leaves watch deregistration to the caller.

**Library**

`libex2`

**Description**

First remove the registered reader with `watch->ioDel(ConnectionNumber(ExApp::x11.display))` and release windows and graphics resources that use this connection. If the display is open, the function releases X11 input resources, calls `XCloseDisplay()`, and clears `display`, `visual`, and `root`. Discard all handles from the closed connection.

**Returns**

Returns `true` even if already closed or built without `CONF_X11`.

**Classification**

X11 connection management. Call from the GUI thread.

**See also**

[`ExApp::initX11`](ExApp.md#initx11) · [`onXeventSample`](Global.md#onxeventsample) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExApp::fini`](ExApp.md#fini) · [Examples](#examples)

## btnClickTime

**Synopsis**

```cpp
#include <extk2.h>

static uint64 btnClickTime();
static uint32& butRepeatCnt();
static uint32& keyRepeatCnt();
```

**Library**

`libex2`

**Description**

On `WM_LBUTTONDOWN`, the [default input handler](../../../../libex2/extk/exwproc.cpp) converts the millisecond value in `ExMsg::time` to microseconds. If the value is zero, it reads `ExGetTickCount()`. The time returned by `btnClickTime()` records the press.

When the repeat timer starts after press handling, `butRepeatCnt()` starts at zero. [`onRepeatBut()`](ExWindow.md#onrepeatbut) increments it when the pressed and entered widgets coincide. `WM_KEYDOWN` sets the initial key count to one and increments it for each repeat of the same key. `WM_KEYUP` resets it to zero.

**Returns**

`btnClickTime()` returns the latest press time in microseconds. `butRepeatCnt()` and `keyRepeatCnt()` return references to the application’s button and key counters. For the count associated with a particular button repeat, check the callback’s `subtype`.

**Classification**

Use on the GUI thread.

**See also**

[`ExWindow::repeatMsg`](ExWindow.md#repeatmsg) · [`ExMsg`](ExMsg.md#exmsg) · [Examples](#examples)

## collect

Destroy detached windows and reclaim widgets scheduled for deletion.

**Synopsis**

```cpp
#include <extk2.h>

static void collect();
```

**Library**

`libex2`

**Description**

Drains pending window closures before reclaiming each widget.
The two intrusive queues ignore duplicate entries.
`create()` marks objects with `Ex_FreeMemory` for deferred deletion.
An owner-managed widget can register a [reclaimer](ExWidget.md#destroy).
Calls to `collect()` during subtree destruction, X11 destroy callbacks or collection
defer work to the outer or next collection pass.

With a main window, the GUI loop collects after `flush()`. Collection also runs on leaving a modal loop, so recheck widget lifetimes after nested loops. Calling this function directly inside a callback can delete the object executing it. Use it for final cleanup after the loop exits and you have destroyed the remaining windows.

**Returns**

No return value.

**Classification**

Object lifetime management. Call from the GUI thread.

**See also**

[`ExWindow::create`](ExWindow.md#create) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExMainLoop`](Global.md#exmainloop) · [`ExWatch::runModal`](ExWatch.md#beginmodal) · [Examples](#examples)

## fini

Release process-wide resources and terminate the application.

**Synopsis**

```cpp
#include <extk2.h>

static void fini(int32 retCode);
```

**Arguments**

- `retCode` — Process exit status. Use `EXIT_SUCCESS` for success or `EXIT_FAILURE` for failure.

**Library**

`libex2`

**Description**

After the main loop exits, stop workers and close files and windows. Collect the remaining widgets, close X11, and finalize the watches. Call this function last on the main thread that initialized the application. Automatic objects in the calling scope do not have their destructors run.

On Windows, a remaining `mainWnd` triggers destruction of that window and a call to `collect()` before `ExModule::fini()` and `ExitProcess()`. Linux calls only `ExModule::fini()` and `exit()`, so complete window destruction and collection first.

**Returns**

Does not return.

**Classification**

Application startup and shutdown. Call from the main thread.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [`ExApp::collect`](ExApp.md#collect) · [`ExApp::finiX11`](ExApp.md#finix11) · [Examples](#examples)

## Examples

**Run the main loop without a window**

On Linux, the Main Watch waits for I/O while a one-shot timer on the GUI thread requests shutdown. The example runs without an X display or framebuffer.

```cpp
#include <extk2.h>

#include <cstdio>
#include <cstdlib>

uint32 stopLoop(void*, ExTimer*, ExCbInfo*) {
    ExQuitMainLoop();
    return Ex_Continue;
}

int32 runDisplay(void*) {
    if (!exWatchDisp->isOwner()) return EXIT_FAILURE;
    ExTimer timer;
    timer.init(exWatchDisp, stopLoop, nullptr);
    timer.start(10U);
    return ExMainLoop();
}

int main(int argc, char* argv[]) {
    ExWatch mainWatch("main"), gui("gui");
    ExApp::init(&mainWatch, argc, argv);
    int32 status = EXIT_FAILURE;
    if (mainWatch.init(16U, 0U)) {
        status = ExApp::runGui(gui, runDisplay);
        (void)mainWatch.fini();
    }
    std::printf("status=%d\n", status);
    ExApp::fini(status);
}
```

The timer requests termination after about 10 ms. A normal run prints `status=0`.

[Build and run this example](README.md#run-standalone-examples)

**Register and remove the X11 event reader**

Call `openDisplay(gui)` once with the initialized `exWatchDisp` locked. A registration failure also closes the connection.

```cpp
#include <extk2.h>

#ifdef CONF_X11
bool openDisplay(ExWatch& gui) {
    if (!ExApp::initX11(&gui)) return false;
    const int fd = ConnectionNumber(ExApp::x11.display);
    static ExCallback reader(+[](void*, ExWatch* watch, const epoll_event* ev) -> uint32 {
        return onXeventSample(watch, ev);
    }, static_cast<void*>(nullptr));
    if (gui.ioAdd(reader, fd)) return true;
    (void)ExApp::finiX11(&gui);
    return false;
}

void closeDisplay(ExWatch& gui) {
    if (!ExApp::x11.display) return;
    (void)gui.ioDel(ConnectionNumber(ExApp::x11.display));
    (void)ExApp::finiX11(&gui);
}
#endif
```

On success, show the window and call `onXeventSample(&gui, nullptr)` before entering the main loop. After the loop, release the windows and call `closeDisplay(gui)` before `gui.fini()`.

[Back to top](#exapp-class) · [API index](README.md)
