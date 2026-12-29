# [libex2-03] ExWatch event loops and synchronization on Windows and Linux

[한국어](../libex2-03.md)

[All articles](README.md) · Article 11 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=11) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-02.html) · [Previous article](libex2-02.md) · [Next article](libex2-04.md)

## Overview

When `ExApp::runGui()` starts a GUI thread, the Main Watch handles shared I/O and timers on the main thread. The GUI thread’s `ExWatch` handles window messages, screen updates, and the timers and I/O registered on that watch. This article compares the loops, traces input on Windows and Linux, and shows how a worker thread passes results to the GUI.

GUI and console apps share the default loop, locking rules, I/O registration, and platform-specific waits. See [The ExWatch event loop and platform-specific waits](libec2-03.md) for these shared mechanisms and [Connecting worker threads with ExTimer and ExEvCnt](libec2-04.md) for a worker thread example.

**Key points**

- The GUI loop processes messages and timers, updates the screen, waits, and handles I/O in that order. It releases the lock only while waiting.
- On Windows, the GUI loop waits for handles and window messages together. On Linux, it monitors the file descriptors for the X connection or input devices and converts input into messages.
- Worker threads report results with `ExPostMessage()` and leave widget updates to the GUI thread.

**Contents**

1. [The default loop and the GUI loop](#1-the-default-loop-and-the-gui-loop)
2. [APIs used by the GUI loop](#2-apis-used-by-the-gui-loop)
3. [Windows and Linux compared](#3-windows-and-linux-compared)
4. [Notifying the GUI from a worker thread](#4-notifying-the-gui-from-a-worker-thread)
5. [Pitfalls](#5-pitfalls)

## 1. The default loop and the GUI loop

![The default loop starts with timers and the GUI loop with messages. Both loops release the watch lock before waiting and reacquire it before invoking I/O callbacks.](img/libex2-03-01-watch-loop.svg)

The [default loop `process()`](libec2-03.md#3-default-event-loop) handles timers and I/O. The [GUI loop](../../../../libex2/extk/exmodal.cpp) starts with `ExMainLoop()` → `guiloop()` → `beginModal()` → `runModal()`. Each cycle dispatches messages with `dispatch()`, invokes timers, updates the display and reclaims widgets with `mainWnd->flush()` and `ExApp::collect()`, then waits for I/O. The loop skips the display step when there is no main window.

Each cycle handles up to 64 messages followed by up to 64 expired timers. When `dispatch()` reaches its message limit, it wakes the watch again. Pending messages force a zero timeout even if a nested loop consumed the wakeup. If the queue is empty, [`TimerSet::waitAt()`](../../../../libex2/excu/extimer.cpp) recomputes the timeout after drawing. If a timer is already due, the loop polls for ready I/O and starts the next cycle.

A callback that opens a modal loop waits for the dialog to close. The GUI thread continues to handle input and update the screen, so another callback can run before the first returns. Only GUI builds include the [modal control types](../../../../libex2/extk/exmodal.h) and modal state in `ExWatch`.

## 2. APIs used by the GUI loop

| API | Description |
| --- | --- |
| `uint32 guiloop(hook)` | GUI loop that [ExMainLoop()](../../../../libex2/extk/exapp.cpp) calls on `exWatchDisp` |
| `beginModal(ctrl)` | Registers a fresh local `ExModalCtrl` for each call and returns an `ExModalHandle` for replies. An empty handle indicates failure. |
| `runModal(ctrl)` | Runs the loop on the registering thread and returns an `ExModalResult` with the end reason and value. |
| `endModal(handle, value)` / `cancelModal(handle)` | Any thread can respond or cancel. Only the first accepted request for a handle takes effect. |

[ExDialog::exec()](../../../../libex2/exux/exdialog.cpp) calls `beginModal()` before showing the dialog. Calling `dialog.exec(*exWatchDisp)` in a GUI input handler lets you open another dialog inside a dialog. Even if the outer loop receives its reply first, the innermost `runModal()` call returns first.

[`modalDepth()`](../../../../libex2/excu/exwatch.h) includes the loop started by `ExMainLoop()`. The default depth limit is eight. To receive the result without nesting loops, pass a completion callback to [`ExDialog::open()`](../../../../libex2/exux/exdialog.h).

### Global pointers

| Name | Value |
| --- | --- |
| `exWatchMain` | The Main Watch passed to `ExApp::init()` or `ExInitProcess()` |
| `exWatchDisp` | The watch that handles GUI messages. After initialization it points to the Main Watch and switches to the GUI thread’s watch during `ExApp::runGui()`. |
| `exWatchLast` | Default watch for `ExTimer::init(nullptr, …)`. After initialization it points to the Main Watch and changes along with `exWatchDisp` when `runGui()` starts the GUI thread. |

When the GUI entry function returns, [`ExApp::runGui()`](../../../../libex2/extk/exapp.cpp) asks the Main Watch to stop. The main thread releases the Main Watch lock, waits for the GUI thread to finish, and clears `exMsgList`. `exWatchDisp` returns to the Main Watch and `exWatchLast` regains its previous value.

## 3. Windows and Linux compared

![Linux waits for normal fd and internal timerfd·evWake, and Windows waits for HANDLE. The GUI loop on Windows also waits for a window message. Registered I/O callbacks use the ExCallback format.](img/libex2-03-02-wait-sources.svg)

| Common | Description |
| --- | --- |
| Message queue | On both platforms, `ExEmitMessage()` copies the message into `exMsgList`. Subsequent posts share a notification until the queue drains. |
| Modal Loop | `beginModal()`, `runModal()`, and `endModal()` are the same name and argument. |

| Item | Linux | Windows |
| --- | --- | --- |
| Wait for GUI loop | Monitors the fd of an X11 connection or input device along with other input and output. | Wait for the handle and window message together with `MsgWaitForMultipleObjectsEx()`. |
| [`dispatch()`](../../../../libex2/extk/exmodal.cpp)'s message processing | Eject the message from the inner queue with `ExPeekMessage()`. | Remove the `ExMsg` from the inner queue and also check the Windows message queue with `PeekMessageW()`. |
| `PostMessage` | Compatible functions provided by libex2 (put into internal queue and wake up) | Win32 API (Win32 Message Queue) |
| GUI input path | Converts X11 or device input to `ExMsg`. | `DispatchMessageW()` calls the window procedure. |

See [Differences between Linux and Windows](libec2-03.md#5-linux-and-windows-compared) for registration limits, timer resolution, and how `ExEvCnt` differs between the two platforms.

> On Windows, the GUI thread holds its watch lock while retrieving the full `ExMsg`, including coordinates and cancellation flags. If the internal queue is empty or on every eighth turn, `PeekMessageW()` checks the Windows message queue.

## 4. Notifying the GUI from a worker thread

| Method | When to use it |
| --- | --- |
| `ExPostMessage(msg, life)` | Notify a window or widget of a result. Delivery stops if the receiver expires. |
| `ExEmitMessage()`, `ExEmitPtrMsg()` | Queue a general message or pointer input with coordinates on the internal queue. |
| `exWatchDisp->post(callback, payload)` | Pass a callback and a data pointer to the GUI thread. |

[ExMsgFifo](../../../../libex2/extk/exmessage.h) has 256 slots and copies each `ExMsg`. The queue copies the `data` pointer without copying the object it points to. `ExPostMessage(msg, life)` returns `false` if the token has expired at posting time. If the token expires in the queue, the reader skips the message.

[`ExWatch::post()`](libec2-03.md#4-api-summary) stores the **addresses** of the callback and data in the watch’s own queue, which has 64 slots by default. Keep both objects alive until the GUI thread finishes calling `callback(exWatchDisp, payload)`. On entry, [`runModal()`](../../../../libex2/extk/exmodal.cpp) checks for pending work with `drainPosts()`. A nested loop opened by a posted callback can process the remaining work in the same batch.

When reading data protected by a worker’s watch, call `enter()` on that watch and pair each successful call with `leave()`. The worker uses the methods above to notify the GUI thread without locking its watch directly. See [Avoiding deadlocks](libec2-04.md#5-avoiding-deadlocks) for the lock order. [Posting messages](libex2-01.md#10-messages-with-exmsg-and-exemitmessage) and [Passing work between threads](libex2-02.md#89-passing-work-between-threads) show how to pass a lifetime token and what happens if the receiver expires while a command is queued.

In [appdemo on Linux](appdemo-02.md#2-responsibilities-of-each-thread), the Main Watch monitors standard input and the command FIFO. The GUI thread handles both [X11 or touch input](appdemo-02.md#4-what-each-platform-monitors) and screen updates.

## 5. Pitfalls

| Item | Description |
| --- | --- |
| Lock before entering the loop | Lock the watch before calling `process()` or `ExMainLoop()` directly. [ExApp::runGui()](../../../../libex2/extk/exapp.cpp) returns `EXIT_FAILURE` if the caller holds the Main Watch lock. The GUI thread already holds its watch lock when the entry function starts. |
| Modal loop ownership | When `exWatchDisp` is set, only the watch responsible for the GUI can enter a modal loop. On any other watch, `beginModal()` returns an empty handle even in a single-threaded GUI. Other threads can request a dialog with `post()`. |
| `exWatchLast` | During `ExApp::runGui()`, this pointer refers to the GUI thread’s watch. Use `ExTimer::init(exWatchMain, …)` for a timer that must run on the main thread. |

See [Precautions and known issues in libec2-03](libec2-03.md#7-precautions-and-known-issues) for instructions on registering a file descriptor or handle again, registration limits, and shutdown order.

## Wrapping up

The GUI loop adds message handling and screen updates to the default loop. When a worker sends results using messages or `post()`, the GUI thread can handle all widget updates in one place.

The next article looks at `ExRender` and how it redraws only the regions that have changed. Thank you for reading.

## References

- [ExWatch](../../../../libex2/excu/exwatch.h) · [Modal control types](../../../../libex2/extk/exmodal.h) · [GUI loop](../../../../libex2/extk/exmodal.cpp) · [Message queue](../../../../libex2/extk/exmessage.cpp)
- [[libec2-03] The ExWatch event loop and platform-specific waits](libec2-03.md)
- [[libec2-04] Connecting worker threads with ExTimer and ExEvCnt](libec2-04.md)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [[appdemo-02] Starting and stopping two threads](appdemo-02.md)
- [[libex2-02] ExCallback design compared with Photon callbacks and Qt signals and slots](libex2-02.md)
- License: MPL-2.0
