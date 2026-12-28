# [libex2-03] ExWatch event loops and synchronization on Windows and Linux

[한국어](../libex2-03.md)

[All articles](README.md) · Article 11 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=11) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-02.html) · [Previous article](libex2-02.md) · [Next article](libex2-04.md)

## Overview

In a GUI app, `ExWatch` handles timers, I/O, window messages, and screen updates on a single thread. This article compares the GUI loop with the default loop, traces input on Windows and Linux, and shows how a worker thread passes its results to the GUI.

GUI and console apps share the default loop, locking rules, I/O registration, and platform-specific waits. See [The ExWatch event loop and platform-specific waits](libec2-03.md) for these shared mechanisms and [Connecting worker threads with ExTimer and ExEvent](libec2-04.md) for a worker thread example.

**Key points**

- The GUI loop processes messages and timers, updates the screen, waits, and handles I/O in that order. It releases the lock only while waiting.
- On Windows, the GUI loop waits for handles and window messages together. On Linux, it monitors the X connection or input device file descriptors and converts input into messages.
- Worker threads report results with `ExPostMessage()` and leave widget updates to the GUI thread.

**Contents**

1. [The default loop and the GUI loop](#1-the-default-loop-and-the-gui-loop)
2. [APIs used by the GUI loop](#2-apis-used-by-the-gui-loop)
3. [Windows and Linux compared](#3-windows-and-linux-compared)
4. [Notifying the GUI from a worker thread](#4-notifying-the-gui-from-a-worker-thread)
5. [Pitfalls](#5-pitfalls)

## 1. The default loop and the GUI loop

![The default loop starts with the timer, the GUI loop starts with a message, and when both loops are queued, the lock is unlocked and locked again before I/O callback.](img/libex2-03-01-watch-loop.svg)

[Default Loop `process()`](libec2-03.md#3-default-event-loop) manages timer and input and output. [GUI Loop](../../../../libex2/exwatch.cpp) enters `ExMainLoop()` → `guiloop()` → `beginModal()` → `runModal()`. **Message Processing**(`dispatch()`) → **Run timer** → **Screen update and cleanup**(`mainWnd->flush()`, `ExApp::collect()`) → **Atmosphere and I/O processing** every cycle. If you don't have a window, skip the screen update step.

`dispatch()` handles up to 64 messages at a time. When the message is left, it wakes up the watch and continues to the next cycle. In the meantime, you can run timer and update the screen. The GUI loop calculates the wait time back to [`TimerSet::waitAt()`](../../../../libex2/extimer.cpp) after drawing. If the timer's expiry time is past during the drawing, the wait time is set to 0, processing the ready input and output, and then moving on to the next cycle.

Rehandling the event in a callback like a modal loop may result in another callback before the end of the first callback. The current control object and nested depth are stored in `modalTop` and `modalCount`, and the depth is retrieved from the outside with `modalDepth()`.

## 2. APIs used by the GUI loop

| API | Description |
| --- | --- |
| `uint32 guiloop(hook)` | GUI loop. `ExMainLoop()` calls from dispatch Watch |
| `beginModal(ctrl)` / `runModal(ctrl)` | Register and run local control objects |
| `endModal(handle, result)` / `cancelModal(handle)` | First response or cancellation record |

### Global pointers

| Name | Value |
| --- | --- |
| `exWatchMain` | `ExApp::init()` / `ExInitProcess()` Main Watch |
| `exWatchDisp` | Watch to handle GUI messages. At first, it points to Main Watch and the Watch of the GUI thread during `ExApp::runGui()` execution. |
| `exWatchLast` | Basics of `ExTimer::init(nullptr, …)`. It first points to Main Watch, and then changes with `exWatchDisp` when `runGui()` starts the GUI thread. |

## 3. Windows and Linux compared

![Linux waits for normal fd and internal timerfd·evWake, and Windows waits for HANDLE. The GUI loop on Windows also waits for a window message. Registered I/O callbacks use the ExCallback format.](img/libex2-03-02-wait-sources.svg)

| Common | Description |
| --- | --- |
| Message Queue | `ExEmitMessage()` wakes up `exWatchDisp` by putting both sides in the libex2 inner queue (`exMsgList`). |
| Modal Loop | `beginModal()`, `runModal()`, and `endModal()` are the same name and argument. |

| Item | Linux | Windows |
| --- | --- | --- |
| Wait for GUI loop | Monitors the fd of an X11 connection or input device along with other input and output. | Wait for the handle and window message together with `MsgWaitForMultipleObjectsEx()`. |
| [`dispatch()`](../../../../libex2/exwatch.cpp)'s message processing | Eject the message from the inner queue with `ExPeekMessage()`. | Remove the `ExMsg` from the inner queue and also check the Windows message queue with `PeekMessageW()`. |
| `PostMessage` | Compatible functions provided by libex2 (put into internal queue and wake up) | Win32 API (Win32 Message Queue) |
| GUI input path | Converts X11 or device input to `ExMsg`. | `DispatchMessageW()` calls the window procedure. |

The difference between the number of registrations, time resolution and `ExEvent` can be found in [Difference between Linux and Windows](libec2-03.md#5-linux-and-windows-compared).

> On Windows, the `ExMsg` is ejected from the internal queue, including coordinates and cancellation marks, while maintaining the watch lock of the GUI thread. If the inner queue is empty or the eighth turn of processing occurs, `PeekMessageW()` will check the Windows message.

## 4. Notifying the GUI from a worker thread

| Method | When to use it |
| --- | --- |
| `ExPostMessage(msg, life)` | When the window or widget announces the result. Do not pass when the target's lifespan is over |
| `ExEmitMessage()`, `ExEmitPtrMsg()` | When `exWatchDisp` publishes a message to the Watch pointed to |
| `exWatchDisp->post(callback, payload)` | When passing callback and data address to run in GUI thread |

When reading data from a worker thread from a GUI thread, lock the worker thread's watch to `enter()`. The worker thread sends notifications in the manner described above without locking the GUI thread's watch directly. You can see how to pass a lock order in [Avoid deadlocks](libec2-04.md#5-avoiding-deadlocks), a life token in [Send Message](libex2-01.md#10-messages-with-exmsg-and-exemitmessage) and [Sending thread between](libex2-02.md#89-passing-work-between-threads), and the result of processing the command that ended its life in standby.

In the GUI app, you can see examples of splitting input and screen update into two threads in [appdemo's thread](appdemo-02.md#2-responsibilities-of-each-thread) and [Targeted by platform](appdemo-02.md#4-what-each-platform-monitors).

## 5. Pitfalls

| Item | Description |
| --- | --- |
| Lock before entering the loop | When calling `process()` or `ExMainLoop()` directly, lock the watch first. `ExApp::runGui()` unlocks and calls Main Watch's lock. In the GUI entry function, the watch of the GUI thread is already locked. |
| `exWatchLast` | When running `ExApp::runGui()`, it points to the Watch in the GUI thread. specify the timer to run in the main thread as `ExTimer::init(exWatchMain, …)`. |

The re-registration of the fd and handle, the registration limit and the end order can be checked in [Note of libec2-03](libec2-03.md#7-precautions-and-known-issues).

## Wrapping up

The GUI loop adds message handling and screen updates to the default loop. When a worker sends results using messages or `post()`, the GUI thread can handle all widget updates in one place.

The next article looks at `ExRender` and how it redraws only the regions that have changed. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/libex2/exwatch.h`, `exwatch.cpp`, `exwatch_w32.cpp`, `exevent.cpp`, `exthread.cpp`)
- [[libec2-03] The ExWatch event loop and platform-specific waits](libec2-03.md)
- [[libec2-04] Connecting worker threads with ExTimer and ExEvent](libec2-04.md)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [[appdemo-02] Starting and stopping two threads](appdemo-02.md)
- [[libex2-02] ExCallback design compared with Photon callbacks and Qt signals and slots](libex2-02.md)
- License: GPL-2.0+
