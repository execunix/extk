# Global API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/Global.md)

Post messages and control the main event loop and nested modal loops.

[libex2/exmessage.h](../../../../libex2/exmessage.h) · [libex2/exapp.h](../../../../libex2/exapp.h) · [libex2/exmessage.cpp](../../../../libex2/exmessage.cpp) · [libex2/exapp.cpp](../../../../libex2/exapp.cpp) · [libex2/exwatch.cpp](../../../../libex2/exwatch.cpp)

[`onXeventSample`](#onxeventsample) · [`Ex_PtrCancelled`](#ex_ptrcancelled) · [`ExMainLoop`](#exmainloop) · [`ExQuitMainLoop`](#exquitmainloop) · [`ExModalBlock`](#exmodalblock) · [`ExModalUnblock`](#exmodalunblock) · [`ExPostMessage`](#expostmessage) · [`ExEmitMessage`](#exemitmessage) · [`ExEmitPtrMsg`](#exemitptrmsg) · [`PostMessage`](#postmessage) · [`ExPeekMessage`](#expeekmessage)

Read the monotonic clock with [`ExGetTickCount()`](ExWatch.md#gettick) and test the halt bit with [`ExIsHalt()`](ExCallback.md#excallbackret).

## onXeventSample

**Synopsis**

```cpp
#include <ex.h>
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

[appdemo](../app/appdemo.md) registers the connection once on the GUI watch.
The [registration code](../../../../appdemo/src/watch.cpp) and [presentation code](../../../../appdemo/src/lcdout.cpp) use the same callback.
Xlib can read input before the socket generates another notification. Call the reader after mapping the window and after sending pixels.
[EtHost](EtHost.md) and appdemo2 have their own readers. Keep a single reader on each connection.

Messages retain their target window ID. `WM_KEYDOWN` and `WM_KEYUP` combine `Ex_KeyModShift`, `Ex_KeyModCtrl`, and `Ex_KeyModAlt` in `lParam`.
Each printable scalar committed by XIM generates a `WM_CHAR`. Vertical and horizontal wheel messages use `WM_MOUSEWHEEL` and `WM_MOUSEHWHEEL`.
`pt` holds client coordinates. The signed high word of `wParam` carries +120 for up or right and −120 for down or left.
A filter can veto `WM_CLOSE` by returning `Ex_Break`. A native `DestroyNotify` reports a window that has already been destroyed.

**Returns**

Returns `Ex_Continue` during normal processing and for unrelated notifications. On `EPOLLERR` or `EPOLLHUP`, requests shutdown and returns `Ex_Halt`.
If the message queue fills, the reader retains the remaining messages for the current input and posts them first on the next call.

**Classification**

Use a single X11 event reader on Linux. Window filters and widget callbacks run on the GUI thread.

**See also**

[`ExApp::initX11`](ExApp.md#initx11) · [`ExApp::finiX11`](ExApp.md#finix11) · [ExPostMessage](#expostmessage) · [ExWindow::showWindow](ExWindow.md#showwindow) · [Examples](#examples)

## Ex_PtrCancelled

Marks a release message as part of a canceled pointer gesture.

**Synopsis**

```cpp
#include <ex.h>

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
#include <ex.h>

int32 ExMainLoop();
```

**Library**

`libex2`

**Description**

After `ExApp::init()`, initialize `exWatchDisp` and enter the loop with the GUI thread holding the watch lock. Each iteration runs the following steps.

1. Process pending messages. Ordinary window messages go through filters, default processing, and handlers in order.
2. Invoke callbacks for expired timers.
3. If `ExApp::mainWnd` exists, call its `flush()` and then `ExApp::collect()`. Update other windows explicitly.
4. Wait for the next timer or I/O event. The watch releases its lock while waiting.

Receiving `WM_QUIT` or a callback returning `Ex_Halt` stops the watch. A subsequent call on the stopped watch returns without processing events.

**Returns**

Returns the `wParam` of a `WM_QUIT` handled by the main loop as an `int32`. A normal quit request uses `EXIT_SUCCESS`. The default result when a callback stops the watch with `Ex_Halt` is `0`.

**Classification**

Event loop. Call from the GUI thread.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExApp::collect`](ExApp.md#collect) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [`ExModalBlock`](Global.md#exmodalblock) · [`ExWindow::flush`](ExWindow.md#flush) · [Examples](#examples)

## ExQuitMainLoop

Request termination of the main event loop.

**Synopsis**

```cpp
#include <ex.h>

void ExQuitMainLoop();
```

**Library**

`libex2`

**Description**

On Linux, this function calls `ExEmitMessage()` to post `WM_QUIT` with `EXIT_SUCCESS`. The current callback continues to run after the request. If the queue is full, the caller receives no indication that the post failed.

On Windows, `PostQuitMessage(EXIT_SUCCESS)` targets the calling thread’s queue, so call on the GUI thread. Processing `WM_QUIT` also ends nested modal loops on the same watch. To stop the watch directly from a callback, return `Ex_Halt`.

**Returns**

None.

**Classification**

Event loop. Call from the GUI thread.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`ExEmitMessage`](Global.md#exemitmessage) · [Examples](#examples)

## ExModalBlock

Run a nested event loop while waiting for a response.

**Synopsis**

```cpp
#include <ex.h>

void* ExModalBlock(ExModalCtrl* const ctrl);
```

**Arguments**

- `ctrl` — A default-constructed `ExModalCtrl` dedicated to this loop. Keep it alive until the function returns.

**Library**

`libex2`

**Description**

Call this function on the GUI thread while holding the GUI watch lock. The loop continues to process messages, timers, drawing requests, and other callbacks while it waits. Use a separate control object for each nesting level. For a standard dialog, you can call `EtDialog::exec()`.

Close nested loops from the inside out. Each call needs a fresh `ctrl` because a completed one retains its stop flag. Other widgets still receive input. Install a window filter to restrict it. Use a non-null pointer for a normal answer if you need to distinguish it from application shutdown.

**Returns**

On normal completion, the result passed to `ExModalUnblock()`. A quit request can also end the loop. The result may be `nullptr`.

**Classification**

Event loop. Call from the GUI thread.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExModalUnblock`](Global.md#exmodalunblock) · [`EtDialog::exec`](EtDialog.md#exec) · [`ExMainLoop`](Global.md#exmainloop) · [Examples](#examples)

## ExModalUnblock

Set the result of the innermost modal loop and request that it exit.

**Synopsis**

```cpp
#include <ex.h>

void ExModalUnblock(ExModalCtrl* const ctrl, void* result);
```

**Arguments**

- `ctrl` — The control object for the innermost pending call to `ExModalBlock()`.
- `result` — The pointer to return to the caller. Keep the object it points to alive for as long as the caller needs it.

**Library**

`libex2`

**Description**

Call this function once on the GUI thread while holding the GUI watch lock. It stores the result, sets the exit flag, removes the control object from the list, and wakes the loop. Unblocking an outer loop first or unblocking the same control object twice violates an internal assertion.

`ExModalBlock()` returns after the current callback finishes. If a response can arrive twice, clear the stored `ctrl` pointer before unblocking and ignore the second response.

**Returns**

None.

**Classification**

Event loop. Call from the GUI thread.

**See also**

[`ExModalBlock`](Global.md#exmodalblock) · [`EtDialog::accept`](EtDialog.md#accept) · [`EtDialog::reject`](EtDialog.md#reject) · [Examples](#examples)

## ExPostMessage

Copy a complete message into the GUI queue and wake the event loop that dispatches it.

**Synopsis**

```cpp
#include <ex.h>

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

Worker threads can call this function while `exWatchDisp` is valid. Passing a receiver token disables move merging. If the token expires after posting, the queue skips the message at dispatch time. Disable merging for drags or input playback that require intermediate positions. A successful post requests a wakeup of the event loop.

On Windows, the internal queue preserves the entire message, including `pt` and `flag`. Post `WM_CHAR` separately when replaying text. Only native keyboard events go through `TranslateMessage()`.

To merge, both the last queued message and the new one must be `WM_MOUSEMOVE` events posted with merging enabled. Neither can have a lifetime token, `data`, or `collector`, and `hwnd`, `emitter`, `wParam`, and `flag` must match. The complete new message then replaces the tail entry even in a full queue. Capture the handle and lifetime token on the GUI thread before starting a worker.

**Returns**

`true` if the queue copied the message or merged it with the last move. Returns `false` if `exWatchDisp` is unavailable, the token has expired, or a full queue prevents posting. A successful post does not guarantee callback execution.

**Classification**

Message posting. Worker threads may call this function while the GUI watch is valid.

**See also**

[`PostMessage`](Global.md#postmessage) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [`ExEmitMessage`](Global.md#exemitmessage) · [Examples](#examples)

## ExEmitMessage

Post a message to the global GUI queue using the legacy pointer-returning interface.

**Synopsis**

```cpp
#include <ex.h>

ExMsg* ExEmitMessage(const ExMsg* const em = nullptr);

ExMsg* ExEmitMessage(int32 message, uint32 wParam, int64 lParam = 0LL);
```

**Arguments**

- `em` — Address of the message to copy. The caller owns any data referenced by pointers in the message. Passing `nullptr` queues an empty message.
- `message` — Message number for the main window. This overload sets the window handle to `None`.
- `wParam` — An unsigned 32-bit value whose meaning depends on the message.
- `lParam` — A signed 64-bit value whose meaning depends on the message. Defaults to `0`.

**Library**

`libex2`

**Description**

The function queues the message without merging moves or checking lifetimes, and wakes the event loop on success. Omitting `em` clears the slot, including any previous key or pointer data. Another thread can consume the message immediately. Never fill in the message through the returned pointer. In new code, prepare the complete message first and call `ExPostMessage()`.

An ordinary message with `hwnd` set to `None` uses `ExApp::mainWnd` at dispatch. It cannot reach a window without a registered main window handle. Choose an unused application message number such as `WM_APP + 1`. Frequent updates can fill the 256-slot queue. Store the latest value separately with synchronization and keep at most one notification outstanding.

**Returns**

Returns a non-owning pointer into the queue on success or `nullptr` if the GUI watch is unavailable or the queue is full. Use the pointer only to check whether the call succeeded.

**Classification**

Message posting. Worker threads may call this function while the GUI watch is valid.

**See also**

[`ExPostMessage`](Global.md#expostmessage) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [Examples](#examples)

## ExEmitPtrMsg

Send pointer coordinates and the modifier keys active at the time of the event to the main window.

**Synopsis**

```cpp
#include <ex.h>

ExMsg* ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y);

ExMsg* ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers);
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

Returns a non-owning pointer into the queue on success or `nullptr` if the GUI watch is unavailable or the queue is full. Use the pointer only to check whether the call succeeded.

**Classification**

Message posting. Worker threads may call this function while the GUI watch is valid.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExEmitMessage`](Global.md#exemitmessage) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [Examples](#examples)

## PostMessage

Post an asynchronous message to a specified window on Linux.

**Synopsis**

```cpp
#include <ex.h>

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

Message posting. Worker threads may call this function while the GUI watch is valid.

**See also**

[`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExApp::mainWnd`](ExApp.md#mainwnd) · [`ExPostMessage`](Global.md#expostmessage) · [`ExPeekMessage`](Global.md#expeekmessage) · [Examples](#examples)

## ExPeekMessage

Remove the next queued message without waiting.

**Synopsis**

```cpp
#include <ex.h>

#ifdef WIN32
MSG* ExPeekMessage(MSG* msg = nullptr);
#endif
#ifdef __linux__
ExMsg* ExPeekMessage(ExMsg* em = nullptr);
#endif
```

**Arguments**

- `msg` — Windows `MSG` destination. Omitting it uses thread-local storage.
- `em` — Linux `ExMsg` destination for a copy. Omitting it still removes the message.

**Library**

`libex2`

**Description**

Use directly only in a custom loop. Expired receiver tokens are skipped in the internal queue. The loop does not automatically dispatch retrieved messages. Check for `WM_QUIT` so a quit request is not lost. To inspect the internal queue without removing entries, use `exMsgList.seekMessage()`. To invalidate a range of message numbers, use `exMsgList.filter()`.

On Windows, the function copies `hwnd`, `message`, `wParam`, `lParam`, `time`, and `pt` from an internal message. It substitutes the main window handle for `None` when available. Fields such as `ExMsg::flag` are lost. When the internal queue is empty, the function releases the GUI watch lock, calls `PeekMessageW(..., PM_REMOVE)`, and reacquires the lock.

**Returns**

Returns `nullptr` if no message is available. On Windows, it returns `msg` or the address of thread-local storage. On Linux, it returns a reusable queue slot. Test the pointer for success and process the copy in `em`.

**Classification**

Message retrieval. Call on the GUI thread while holding the GUI watch lock.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`PostMessage`](Global.md#postmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [Examples](#examples)

## Examples

Call this once after initializing the GUI watch and calling `ExApp::initX11()`.

```cpp
#include <ex.h>

#ifdef CONF_X11
bool registerReader(ExWatch& gui)
{
    Display* const display = ExApp::x11.display;
    if (!display || !gui.ioAdd(&onXeventSample, &gui, ConnectionNumber(display)))
        return false;
    (void)onXeventSample(&gui, nullptr);
    return true;
}
#endif
```

![The worker posts progress 25. The GUI handles the message only if the window is still alive.](img/Global.svg)

Send progress from a worker thread and update the window on the GUI thread. After initializing a `ProgressWindow` and successfully calling `showWindow()`, call `auto target = window.connectProgress()` once on the GUI thread. Pass `target` to the worker by value.

```cpp
#include <ex.h>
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

**End a modal loop from a timer**

Run on the GUI thread with the initialized GUI watch locked. This example assumes no other modal loop starts during the wait.

```cpp
#include <ex.h>

uint32 finishWait(ExModalCtrl* ctrl, ExTimer*, ExCbInfo*) {
    ExModalUnblock(ctrl, ctrl);
    return Ex_Continue;
}

bool waitForTimer() {
    ExModalCtrl ctrl;
    ExTimer timer;
    timer.init(exWatchDisp, finishWait, &ctrl);
    timer.start(10U);
    void* result = ExModalBlock(&ctrl);
    timer.fini();
    return result == &ctrl;
}
```

Returns `true` when the timer fires. If application shutdown ends the wait first, the function returns `false`, and `timer.fini()` cancels the pending timer. The result is compared only while the local `ctrl` is alive.

**Retrieve a posted message on Linux**

Run only in an isolated test with an empty queue and no other producers. Initialize and lock the GUI watch, then call before entering the main loop.

```cpp
#include <ex.h>

#ifdef __linux__
bool testQueueCopy() {
    constexpr int32 request = WM_APP + 2;
    if (!PostMessage(None, request, 7U, 42LL)) return false;
    ExMsg copy(None);
    if (!ExPeekMessage(&copy)) return false;
    return copy.message == request && copy.wParam == 7U &&
           copy.lParam == 42LL && ExPeekMessage(&copy) == nullptr;
}
#endif
```

Returns `true` if the first retrieval copied the arguments and the second found an empty queue. The test consumes the message before it can reach a window.

**Post pointer motion and an application notification**

After registering the main window, forward coordinates from an input device.

```cpp
#include <ex.h>

bool postSample(int32 x, int32 y, uint32 sequence) {
    if (!ExEmitPtrMsg(WM_MOUSEMOVE, x, y, Ex_PtrModShift)) return false;
    return ExEmitMessage(WM_APP + 3, sequence) != nullptr;
}
```

A `true` result means that both posts succeeded. If the second post fails, the move can still be queued or already processed. The example retains no queue pointers.

[test.cpp](../../../../libextk/tests/test.cpp) · [dialog.cpp](../../../../libextk/tests/dialog.cpp) · [Back to top](#global-api) · [API index](README.md)
