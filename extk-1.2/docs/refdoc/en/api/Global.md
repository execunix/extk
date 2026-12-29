# Global functions and constants

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/Global.md)

Post messages, start the main event loop, and request that the loop exit.

[libex2/extk/exmessage.h](../../../../libex2/extk/exmessage.h) · [libex2/extk/exapp.h](../../../../libex2/extk/exapp.h) · [libex2/extk/exmessage.cpp](../../../../libex2/extk/exmessage.cpp) · [libex2/extk/exapp.cpp](../../../../libex2/extk/exapp.cpp) · [libex2/excu/exwatch.cpp](../../../../libex2/excu/exwatch.cpp) · [libex2/extk/exmodal.cpp](../../../../libex2/extk/exmodal.cpp)

[`onXeventSample`](#onxeventsample) · [`Ex_PtrCancelled`](#ex_ptrcancelled) · [`ExMainLoop`](#exmainloop) · [`ExQuitMainLoop`](#exquitmainloop) · [`ExPostMessage`](#expostmessage) · [`ExEmitMessage`](#exemitmessage) · [`ExEmitPtrMsg`](#exemitptrmsg) · [`PostMessage`](#postmessage) · [`ExPeekMessage`](#expeekmessage)

Read the monotonic clock with [`ExGetTickCount()`](ExWatch.md#gettick) and test the halt bit with [`ExIsHalt()`](ExCallback.md#excallbackret).

## onXeventSample

**Synopsis**

```cpp
#include <extk2.h>
#ifdef CONF_X11
uint32 onXeventSample(void* data, const epoll_event* ev);
#endif
```

**Arguments**

- `data` points to the `ExWatch` that reads this connection.
- `ev` describes readiness on the X11 socket. Pass `nullptr` to drain input buffered by Xlib.

**Library**

`libex2` · Linux `CONF_X11=y` · Xlib

**Description**

[appdemo](../app/appdemo.md) registers the connection once on `exWatchDisp`.
The [registration code](../../../../appdemo/src/watch.cpp) and [presentation code](../../../../appdemo/src/lcdout.cpp) use the same callback.
Xlib can read input before the socket generates another notification. Call the reader after mapping the window and after sending pixels.
[ExHost](ExHost.md) and appdemo2 have their own readers. Keep a single reader on each connection.

Messages retain their target window ID. `WM_KEYDOWN` and `WM_KEYUP` combine `Ex_KeyModShift`, `Ex_KeyModCtrl`, and `Ex_KeyModAlt` in `lParam`.
Each printable scalar committed by XIM generates a `WM_CHAR`. Vertical and horizontal wheel messages use `WM_MOUSEWHEEL` and `WM_MOUSEHWHEEL`.
`pt` holds client coordinates. The upper 16 bits of `wParam`, read as a signed integer, hold +120 for up or right and −120 for down or left.
A filter can veto `WM_CLOSE` by returning `Ex_Break`. A native `DestroyNotify` reports a window that has already been destroyed.

**Returns**

Returns `Ex_Continue` during normal processing and for unrelated notifications. On `EPOLLERR` or `EPOLLHUP`, requests shutdown and returns `Ex_Halt`.
If the message queue fills, the reader retains the remaining messages for the current input and posts them first on the next call.

**Classification**

Use a single X11 event reader on Linux. Window filters and widget callbacks run on the GUI thread.

**See also**

[`ExApp::initX11`](ExApp.md#initx11) · [`ExApp::finiX11`](ExApp.md#finix11) · [ExPostMessage](#expostmessage) · [ExWindow::showWindow](ExWindow.md#showwindow) · [AppDemo design document](../../../../appdemo/SDD.en.md) · [Examples](#examples)

## Ex_PtrCancelled

Marks a release message as part of a canceled pointer gesture.

**Synopsis**

```cpp
#include <extk2.h>

constexpr uint32 Ex_PtrCancelled = 1U;
```

**Library**

`libex2`

**Description**

When the input driver cancels a gesture, set `msg.flag |= Ex_PtrCancelled` on the release message. If a widget is pressed, its `Ex_CbActivate` listeners receive `Ex_CbButRelease`. The widget skips the final click event (`info->type == Ex_CbActivate`) even if the pointer is released over the original button.

**Value**

`1U` in `ExMsg::flag`.

**Classification**

Event constant.

**See also**

[`ExPostMessage`](Global.md#expostmessage) · [`ExWindow::setCapture`](ExWindow.md#setcapture) · [Examples](#examples)

## ExMainLoop

Run the display event loop.

**Synopsis**

```cpp
#include <extk2.h>

int32 ExMainLoop();
```

**Library**

`libex2`

**Description**

In a single-threaded GUI, `exWatchDisp` points to the Main Watch. During [`ExApp::runGui()`](ExApp.md#rungui), it points to the watch on the separate GUI thread. Only the watch responsible for the GUI can enter a [modal loop](ExWatch.md#beginmodal), and `ExMainLoop()` consumes one level of depth. Calling `guiloop()` directly on another watch returns `EXIT_FAILURE` and leaves the messages queued.

The `runGui()` callback already holds the `exWatchDisp` lock. Prepare the window and call `ExMainLoop()` in that callback. Between steps, the loop checks for a stop request or modal response before continuing.

1. Process up to 64 messages. Ordinary window messages pass to filters, default processing, and handlers in order. Skip `WM_NULL` and `WM_ExEvWake` after removing them.
2. Run up to 64 callbacks for expired timers.
3. If `ExApp::mainWnd` exists, call its [`flush()`](ExWindow.md#flush) and then [`ExApp::collect()`](ExApp.md#collect). Update other `ExWindow` objects explicitly.
4. If entries remain in the internal queue, poll I/O with a zero timeout. Otherwise, wait until the next timer, subject to the [retry interval](ExWindow.md#flush) if the main window discarded a frame. The watch releases its lock while waiting and reacquires it before invoking callbacks.

On Windows, every eighth dispatch slot checks the native queue first, even under continuous internal traffic. The GUI loop holds the `exWatchDisp` lock during `PeekMessageW()`, `DispatchMessageW()`, and window moves or resizes handled by `DefWindowProcW()`.

Receiving `WM_QUIT` or a callback returning `Ex_Halt` stops the watch. A subsequent call on the stopped watch returns without processing events.

**Returns**

Returns the `wParam` of a `WM_QUIT` handled by the main loop as an `int32`. A normal quit request uses `EXIT_SUCCESS`. The loop returns `0` when a callback stops the watch with `Ex_Halt`. If the watch has already stopped or the modal depth limit prevents [loop registration](ExWatch.md#beginmodal), the function returns `EXIT_FAILURE`.

**Classification**

Event loop. Call from the GUI thread.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExApp::collect`](ExApp.md#collect) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [`ExWatch::runModal`](ExWatch.md#beginmodal) · [`ExWindow::flush`](ExWindow.md#flush) · [Examples](#examples)

## ExQuitMainLoop

Request termination of the main event loop.

**Synopsis**

```cpp
#include <extk2.h>

void ExQuitMainLoop();
```

**Library**

`libex2`

**Description**

During [`ExApp::runGui()`](ExApp.md#rungui), the function requests a stop of the GUI loop and its nested modal loops with [`exWatchDisp->setHalt()`](ExWatch.md#sethalt) without posting `WM_QUIT`. The Main Watch can also make this request. The wakeup works even when both queues are full. The active callback runs until it returns.

In a single-threaded GUI, call from the GUI thread. On Windows, the function posts `WM_QUIT` with `PostQuitMessage(EXIT_SUCCESS)`. On Linux, it calls `ExEmitMessage(WM_QUIT, EXIT_SUCCESS)` to post to the internal queue. If posting fails because the queue is full, the function requests a stop with `exWatchDisp->setHalt()`.

**Returns**

No return value.

**Classification**

Event loop. In a two-thread application, either the main or the GUI thread can call this function.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`ExEmitMessage`](Global.md#exemitmessage) · [Examples](#examples)

## ExPostMessage

Copy a complete message into the GUI queue and wake `exWatchDisp` when needed. While [ExApp::runGui()](ExApp.md#rungui) runs, `exWatchDisp` points to the watch on the GUI thread.

**Synopsis**

```cpp
#include <extk2.h>

bool ExPostMessage(const ExMsg& em, bool mergeMoves = false);

bool ExPostMessage(const ExMsg& em, const ExWeakLife& receiver);
```

**Arguments**

- `em` — The complete message to copy. The copy contains the original pointers. The caller must keep the data they reference alive until processing finishes.
- `mergeMoves` — Set to `true` to merge compatible consecutive `WM_MOUSEMOVE` messages. Defaults to `false`.
- `receiver` — A lifetime token obtained from the receiver on the GUI thread. The token neither owns the receiver nor selects the destination window.

**Library**

`libex2`

**Description**

Worker threads can call this function while `exWatchDisp` is valid. Passing a receiver token disables move merging. If the token expires after posting, the queue skips the message at dispatch time. Disable merging for drags or input playback that require intermediate positions.

Successive posts and merged moves share one notification until the queue drains. Custom loops must drain messages before waiting again. The default loop processes up to 64 messages per pass and signals again when it reaches that limit.

On Windows, the internal queue preserves the entire message, including `pt` and `flag`. Post `WM_CHAR` separately when replaying text. Only native keyboard events go through `TranslateMessage()`.

For native `WM_CHAR` messages on Windows, each window combines a UTF-16 surrogate pair into one Unicode code point for filters and handlers. An isolated low surrogate produces `U+FFFD`. Losing focus discards a pending high surrogate. When posting directly, put a code point in `wParam`.

To merge, both the last queued message and the new one must be `WM_MOUSEMOVE` events posted with merging enabled. Neither can have a lifetime token, `data`, or `collector`, and `hwnd`, `emitter`, `wParam`, and `flag` must match. The complete new message then replaces the tail entry even in a full queue. Capture the handle and lifetime token on the GUI thread before starting a worker.

**Returns**

Returns `false` when `exWatchDisp` is unset, the receiver token has expired, or the queue can neither append nor merge the message. Accepting the message or replacing the last move returns `true`. The callback may still be skipped if the receiver expires.

If the wakeup fails after the queue accepts the message, the message remains queued and the call returns `true`. Linux treats `EAGAIN` as an already pending wakeup. Other wakeup failures request a watch halt. Do not post the same message again.

**Classification**

Message posting. Worker threads may call this function while `exWatchDisp` is valid.

**See also**

[`PostMessage`](Global.md#postmessage) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [`ExEmitMessage`](Global.md#exemitmessage) · [Examples](#examples)

## ExEmitMessage

Post a complete message or a message number and its arguments to the global GUI queue.

**Synopsis**

```cpp
#include <extk2.h>

bool ExEmitMessage(const ExMsg& em);

bool ExEmitMessage(int32 message, uint32 wParam, int64 lParam = 0LL);
```

**Arguments**

- `em` — Message to copy. The caller manages the lifetime of data referenced by pointers.
- `message` — Message number for the main window. This overload sets the window handle to `None`.
- `wParam` — An unsigned 32-bit value whose meaning depends on the message.
- `lParam` — A signed 64-bit value whose meaning depends on the message. Defaults to `0`.

**Library**

`libex2`

**Description**

Posts with `ExPostMessage()` without merging moves or checking receiver lifetimes.

An ordinary message with `hwnd` set to `None` uses `ExApp::mainWnd` at dispatch. It cannot reach a window without a registered main window handle. Choose an unused application message number such as `WM_APP + 1`. Frequent updates can fill the 256-slot queue. Store the latest value separately with synchronization and keep at most one notification outstanding.

**Returns**

Returns `true` on success or `false` when `exWatchDisp` is unavailable or the queue is full.

**Classification**

Message posting. Worker threads may call this function while `exWatchDisp` is valid.

**See also**

[`ExPostMessage`](Global.md#expostmessage) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [Examples](#examples)

## ExEmitPtrMsg

Send pointer coordinates and the modifier keys active at the time of the event to the main window.

**Synopsis**

```cpp
#include <extk2.h>

bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y);

bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers);
```

**Arguments**

- `message` — Message number for a pointer press, release, or move.
- `pt_x` — Horizontal position in pixels relative to the window.
- `pt_y` — Vertical position in pixels relative to the window.
- `pointerModifiers` — A bitmask formed by combining `Ex_PtrModShift` and `Ex_PtrModCtrl` with bitwise OR. The three-argument overload uses zero.

**Library**

`libex2`

**Description**

The function writes the coordinates to `pt` and `lParam`, and the modifier keys to `wParam`. Cancellation has a separate flag, `Ex_PtrCancelled` in `ExMsg::flag`. Call this function while `exWatchDisp` is valid.

For a tap, post `WM_MOUSEMOVE`, `WM_LBUTTONDOWN`, and `WM_LBUTTONUP` in order. The function sets `lParam` to `MAKELPARAM(pt_x, pt_y)` and `time` to the low 32 bits of `ExGetTickCount() / 1000U`. Handle right and middle button messages in a window filter or handler because default widget input processing skips them.

**Returns**

Returns `true` on success or `false` when `exWatchDisp` is unavailable or the queue is full.

**Classification**

Message posting. Worker threads may call this function while `exWatchDisp` is valid.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExEmitMessage`](Global.md#exemitmessage) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [Examples](#examples)

## PostMessage

Post an asynchronous message to a specified window on Linux.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef __linux__
bool PostMessage(HWND hwnd, int32 message, uint32 wparam = 0U, int64 lparam = 0LL);
#endif
```

**Arguments**

- `hwnd` — Destination handle. `None` routes ordinary messages to the main window at dispatch.
- `message` — Message number to post.
- `wparam`, `lparam` — Unsigned 32-bit and signed 64-bit arguments. Both default to zero.

**Library**

`libex2`

**Description**

On Linux, the function constructs `ExMsg(hwnd, message, wparam, lparam)`, calls `ExPostMessage()` to copy it, and returns immediately. It skips move merging and lifetime checks. To cancel pending messages when a window is destroyed, use `ExPostMessage()` with a receiver lifetime token.

On Windows, `PostMessage()` is a native operating system API and posts to the native queue. Use `ExPostMessage()` for consistent internal queue behavior across both platforms.

**Returns**

On Linux, returns `true` if queued or `false` if `exWatchDisp` is unavailable or the queue is full. Does not wait for delivery.

**Classification**

Message posting. Worker threads may call this function while `exWatchDisp` is valid.

**See also**

[`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExApp::mainWnd`](ExApp.md#mainwnd) · [`ExPostMessage`](Global.md#expostmessage) · [`ExPeekMessage`](Global.md#expeekmessage) · [Examples](#examples)

## ExPeekMessage

Remove the next queued message without waiting.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
bool ExPeekMessage(MSG& msg);
#endif
#ifdef __linux__
bool ExPeekMessage(ExMsg& em);
#endif
```

**Arguments**

- `msg` — Destination `MSG` object on Windows.
- `em` — Destination `ExMsg` object on Linux.

**Library**

`libex2`

**Description**

Use directly only in a custom loop. Expired receiver tokens are skipped in the internal queue. The loop does not automatically dispatch retrieved messages. Check retrieved messages for `WM_QUIT`. [`ExQuitMainLoop()`](#exquitmainloop) can request a stop without posting a message, so also check `ExIsHalt(exWatchDisp->getHalt())` before waiting again. To inspect the internal queue without removing entries, use `exMsgList.seekMessage(copy)`. To remove a range of message numbers, use `exMsgList.filter()`. Drain the queue before waiting again.

On Windows, the function copies `hwnd`, `message`, `wParam`, `lParam`, `time`, and `pt` from an internal message. It substitutes the main window handle for `None` when available. Fields such as `ExMsg::flag` are lost. When the internal queue is empty, the function calls `PeekMessageW(..., PM_REMOVE)` with `exWatchDisp` locked. The window procedure can run on the same GUI thread before that call returns.

**Returns**

Returns `true` if a message was retrieved or `false` when none is available.

**Classification**

Message retrieval. Call on the GUI thread while holding `exWatchDisp` lock.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`PostMessage`](Global.md#postmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [Examples](#examples)

## Examples

Call `registerReader()` once after calling `ExApp::initX11()` and initializing `exWatchDisp`.

```cpp
#include <extk2.h>

#ifdef CONF_X11
bool registerReader(ExWatch& gui)
{
    Display* const display = ExApp::x11.display;
    static ExCallback reader(+[](void*, ExWatch* watch, const epoll_event* ev) -> uint32 {
        return onXeventSample(watch, ev);
    }, static_cast<void*>(nullptr));
    if (!display || !gui.ioAdd(reader, ConnectionNumber(display)))
        return false;
    (void)onXeventSample(&gui, nullptr);
    return true;
}
#endif
```

![The worker posts progress 25. The GUI handles the message only if the window is still alive.](img/Global.svg)

Send progress from a worker thread and update the window on the GUI thread. After initializing a `ProgressWindow` and successfully calling `showWindow()`, call `auto target = window.connectProgress()` once on the GUI thread. Pass `target` to the worker by value.

```cpp
#include <extk2.h>
#include <cstdio>

constexpr uint32 progressCommand = 1001U;

struct ProgressTarget {
    HWND hwnd;
    ExWeakLife life;

    bool post(uint32 percent) const {
        if (hwnd == None || percent > 100) return false;
        ExMsg msg(hwnd, WM_COMMAND, progressCommand, percent);
        return ExPostMessage(msg, life);
    }
};

struct ProgressWindow : ExWindow {
    uint32 percent = 0;

    ProgressTarget connectProgress() {
        addFilter(this, &ProgressWindow::onProgress);
        return {getHwnd(), lifetime()};
    }

    uint32 onProgress(ExWindow*, ExCbInfo* info) {
        const ExMsg* msg = info->exmsg;
        if (!msg || msg->message != WM_COMMAND || msg->wParam != progressCommand)
            return Ex_Continue;
        if (msg->lParam >= 0 && msg->lParam <= 100) {
            percent = static_cast<uint32>(msg->lParam);
            std::printf("progress=%u%%\n", percent);
            damage();
        }
        return Ex_Break;
    }
};
```

When the worker calls `target.post(25)`, the GUI prints `progress=25%` and requests a redraw as it processes the message. `target.post(101)` returns `false` before queuing anything.

Even if `post()` returns `true`, the queue skips the message if the window is destroyed before delivery. Check the return value in the worker and finish posting before the GUI event loop exits.

**Retrieve a posted message on Linux**

Run only in an isolated test with an empty queue and no other producers. Initialize and lock `exWatchDisp`, then call before entering the main loop.

```cpp
#include <extk2.h>

#ifdef __linux__
bool testQueueCopy() {
    constexpr int32 request = WM_APP + 2;
    if (!PostMessage(None, request, 7U, 42LL)) return false;
    ExMsg copy(None);
    if (!ExPeekMessage(copy)) return false;
    return copy.message == request && copy.wParam == 7U &&
           copy.lParam == 42LL && !ExPeekMessage(copy);
}
#endif
```

Returns `true` if the first retrieval copied the arguments and the second found an empty queue. The test consumes the message before it can reach a window.

**Post pointer motion and an application notification**

After registering the main window, forward coordinates from an input device.

```cpp
#include <extk2.h>

bool postSample(int32 x, int32 y, uint32 sequence) {
    if (!ExEmitPtrMsg(WM_MOUSEMOVE, x, y, Ex_PtrModShift)) return false;
    return ExEmitMessage(WM_APP + 3, sequence);
}
```

A `true` result means that both posts succeeded. If the second post fails, the move can still be queued or already processed.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [dialog.cpp](../../../../libex2/exux/tests/dialog.cpp) · [Back to top](#global-functions-and-constants) · [API index](README.md)
