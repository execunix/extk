# [libec2-03] The ExWatch event loop and platform-specific waits

[한국어](../libec2-03.md)

[All articles](README.md) · Article 03 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=3) · [Blog (Korean)](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) · [Previous article](libec2-02.md) · [Next article](libec2-04.md)

## Overview

**ExWatch** associates one event loop and one mutex with a single thread. That thread handles timers, notifications from file descriptors or handles, and work posted by other threads in sequence. The same API supports epoll on Linux and waits on handles on Windows, so device input and communication code can run on either platform.

This article explains when the loop releases its lock, what it waits for, and where the operating systems differ. See [libex2-03](libex2-03.md) for the GUI loop that also processes window messages and display updates.

**Key points**

- Callbacks registered on one watch run sequentially on its thread. The default loop releases the lock only while waiting in the operating system.
- The loop processes expired timers first, then waits for I/O until the next timer expires.
- `ioAdd()` and the callback signature are the same on both platforms. The supported I/O objects, registration limits, and clock resolution differ.

**Contents**

1. [Synchronization model](#1-synchronization-model)
2. [Components](#2-components)
3. [Default event loop](#3-default-event-loop)
4. [API summary](#4-api-summary)
5. [Linux and Windows compared](#5-linux-and-windows-compared)
6. [Registering an I/O source](#6-registering-an-io-source)
7. [Precautions and known issues](#7-precautions-and-known-issues)

## 1. Synchronization model

The default `ExWatch` loop holds the watch mutex while running timer and I/O callbacks and releases it while waiting in the operating system.

- Callbacks registered with the same watch run sequentially on a single thread.
- Once another thread acquires the mutex with `enter()`, that thread has exclusive access to the protected data until it calls `leave()`. Acquiring the lock alone tells you nothing about whether the watch thread is inside the wait function.
- To give work to a waiting watch, wake it with `post()`, `ExEvCnt::signal()`, or `wakeup()`.

Each watch acts as a monitor with its own thread and lock. One mutex protects all the data the watch manages.

## 2. Components

[`ExWatch`](../../../../libex2/excu/exwatch.h) inherits from `ExThread` and has the following components.

| Component | Role |
| --- | --- |
| `mutex` (`ExMutex`) | Recursive mutex locked with `enter()` and unlocked with `leave()` |
| `iomuxmap` | Stores monitored objects (file descriptors or HANDLEs) and their notification callbacks (`ExCallback`). Also implements the wait function. |
| `timerset` | Intrusive red-black tree that orders timers by expiration time |
| `evWake` (`ExEvCnt`) | Wakes the waiting loop. `init()` registers this event automatically. |
| `halt` | Termination flag. The loop exits when `Ex_Halt` is set. |
| `hookStartup` / `hookProcess` / `hookCleanup` | Hooks (`ExHookProc`) that run at thread startup, during the loop, and at shutdown |
| Post queue | Stores the addresses of the callback and payload for each entry. The default queue holds 64 entries and delivers them in posting order. |

## 3. Default event loop

A watch running on a new thread follows this sequence in [`proc()`](../../../../libex2/excu/exwatch.cpp). Hook return values do not determine whether the loop stops.

```text
proc()
  enter()                                // Hold the lock except while waiting
  hookStartup(Startup)                   // Initialize on this thread (ioAdd, etc.)
  hookProcess(Process)                   // Defaults to process()
     while (!ExIsHalt(getHalt())) {
        if (timerset.empty()) { iomuxmap.invoke(); continue; }
        tickCount = ExGetTickCount()
        timerset.invoke(tickCount, 64U)  // Up to 64 at a time
        if (ExIsHalt(getHalt())) break
        waittick = timerset.waitAt(ExGetTickCount())  // µs
        iomuxmap.invoke(waittick)
            leave()                      // ← Release the lock only here
            epoll_wait / WaitForMultipleObjects (up to waittick)
            enter()
            run callbacks for signaled fd/HANDLE entries
     }
  hookCleanup(Cleanup)                   // Clean up on this thread
  leave()
```

`timerset.invoke()` invokes up to 64 expired timers. [`TimerSet::waitAt()`](../../../../libex2/excu/extimer.cpp) calculates the time until the next expiration. It returns 0 if a timer is already due and 60,000,000 µs if there are no timers or the next expiration is at least 60 seconds away.

When `evWake` signals, [`onWake()`](../../../../libex2/excu/exwatch.cpp) clears the counter and calls `drainPosts()`. By default, each call processes up to 64 posted tasks. Below that limit, the watch checks for expired timers every eight tasks. If a timer is due, the watch returns to the event loop. It signals itself again if tasks remain. A successful `postBatch()` accepts the entire batch, but the watch can process the tasks over several passes.

## 4. API summary

| API | Description |
| --- | --- |
| `ExWatch(const char* name)` | Constructs a watch and uses `name` in log messages. |
| `bool init(max_iomux = 256, stacksize = 1048576)` | Sets up the I/O registrations and wake event and starts a thread. If `stacksize` is 0, initialization uses the current thread and succeeds only when `ExThread::self()` is this watch. Register the Main Watch with `ExInitProcess()` first. |
| `bool init(store, stacksize = 1048576)` | Uses the caller’s I/O slots and post queue. Keep `store` at a stable address until `fini()` succeeds. |
| `bool fini()` | Requests termination and joins the thread only if the watch created it and it is joinable. Releases monitoring resources. |
| `bool enter()` / `bool leave()` | Lock or unlock the recursive watch mutex. |
| `bool wakeup()` | Wakes the loop by signaling `evWake`. |
| `uint32 setHalt(r = Ex_Halt)` / `getHalt()` | Set or read the termination flag. Calling `setHalt()` without arguments also wakes a waiting watch. |
| `uint64 getTick()` / `uint32 getTickMs()` | Return the last timestamp recorded by the loop in µs or ms. |
| `ioAdd(callback, fd, events)` | Registers the owner's `ExCallback`. The callback receives `ExWatch*` and `const epoll_event*`. |
| `post(callback, payload)` / `postBatch(items, count)` | Queue callbacks and data pointers from another thread. Both return `false` if there is insufficient space. A batch is accepted or rejected as a unit. |
| `setPostBudget(n)` / `setTimerCheckInterval(n)` | Before initialization, set the maximum number of posts per turn and the number of callbacks between timer checks. Both accept 1–64. Defaults are 64 and 8, respectively. |
| `postOverflows()` | Counts submissions rejected for lack of space. A rejected batch counts once. |
| `ioMod(...)` / `ioDel(fd)` | Change the callback or event mask, or remove the registration. |
| `uint32 process(hook)` | Runs the [default loop](#3-default-event-loop). Acquire the lock with `enter()` first. |
| `hookStartup`, `hookProcess`, `hookCleanup` | Hooks for each stage (`ExHookProc(this, &C::f)`, `uint32 f(uint32 hook)`) |
| `static uint64 tickAppLaunch` | Program start time (µs) |

[`ExWatch::Storage<32, 8>`](../../../refdoc/en/api/ExWatch.md#init) reserves 32 I/O slots including internal handles, eight post slots, and the Linux wait array. Each live watch needs its own storage. The post count must be a power of two from 1 to 64. This avoids heap allocation for the arrays. Starting a thread or running application code may still allocate memory.

Check the return value of `post()` for every command. For a display that polls only the latest status, [`ExWatch::Latest<T>`](../../../refdoc/en/api/ExWatch.md#post) holds one value under a mutex. `publish()` replaces any unread value, `take()` consumes it, and `replacements()` counts overwrites. Publishing does not wake the watch.

## 5. Linux and Windows compared

### Common behavior

- **Shared API.** Both platforms use the same names and arguments for `init`, `fini`, `enter`, `leave`, `wakeup`, `setHalt`, `ioAdd`, `ioMod`, `ioDel`, `post`, hooks, and timers.
- **Same loop structure.** The loop runs timers, calculates the timeout, releases the lock, waits, and reacquires the lock to run callbacks.
- **Same callback signature.** I/O callbacks receive `const epoll_event*` on both platforms. Windows uses a compatible structure defined in [excompat.h](../../../../libex2/excu/excompat.h).
- **Common type for monitored objects.** `ExIoFd` is an `int` (file descriptor) on Linux and a `HANDLE` on Windows. `ExEvCnt` converts to `ExIoFd` on both platforms, so `ioAdd(handler, evcnt)` compiles unchanged.
- **Same locking and wakeup model.** Both platforms use a recursive mutex, release the lock while waiting, and use an event to wake the loop.

### Platform differences

| Item | Linux | Windows |
| --- | --- | --- |
| I/O wait implementation | [exwatch.cpp](../../../../libex2/excu/exwatch.cpp) | [exwatch_w32.cpp](../../../../libex2/excu/exwatch_w32.cpp) |
| Wait function | `epoll_wait()` with `timerfd`, or `ppoll()` or `epoll_pwait2()` depending on the configuration | `WaitForMultipleObjects()` |
| Monitored objects | File descriptors for devices, sockets, pipes, FIFOs, eventfd, X server connections, and more | Waitable HANDLEs for events, change notifications, processes, threads, and more |
| Registration limit | With the default epoll configuration, `max_iomux` is 256. The app can use 254 slots after reserving two for `timerfd` and `evWake`. | The smaller of `max_iomux` and `MAXIMUM_WAIT_OBJECTS`. In `libec2`, the limit is 64 including `evWake`. |
| `events` argument | Passes `EPOLLIN`, `EPOLLET`, and other flags directly to epoll | Ignored. Windows checks only whether the HANDLE is signaled. The callback always receives `EPOLLIN`. |
| Callback `ev->data` | `ev->data.fd` (int) | `ev->data` (HANDLE) |
| I/O callback returns `Ex_Remove` | Automatically removes the file descriptor registration | Automatically removes the HANDLE registration |
| `ioAdd()` on an existing registration | Rejects the duplicate and returns `false` | Rejects the duplicate and returns `false` |
| `ioAdd` from another thread | Updates epoll immediately | If the loop is waiting, the registration code calls `wakeup()`. The HANDLE array includes the new entry on the next wait. |
| Time (`ExGetTickCount`) | Microseconds based on `CLOCK_MONOTONIC` | `QueryPerformanceCounter()` converted to µs |
| Wake counter (`ExEvCnt`) | Application counters use blocking `eventfd` reads by default. `ExWatch::init()` sets `O_NONBLOCK` on its own `evWake`. | A manual-reset event and a counter protected by a lock. A read does not wait for a signal. |
| Mutex (`ExMutex`) | Recursive `pthread_mutex` | `CRITICAL_SECTION` |
| Thread (`ExThread`) | `pthread_create` with configurable stack size. Priority control is not implemented. | `CreateThread`, `getPriority()` / `setPriority()` |

> Use [`ioMod()`](../../../refdoc/en/api/ExWatch.md#iomod) to change the callback of an already registered object in common code.

## 6. Registering an I/O source

This Linux example waits once for a file descriptor to become readable. After initializing the watch, register the descriptor on the watch thread and remove the registration when input arrives. The owner must close the descriptor.

```cpp
#include <excu2.h>

class WatchDev : public ExWatch {
public:
    WatchDev() : ExWatch("dev") {}
    ExCallback input{this, &WatchDev::onInput};
    uint32 onInput(ExWatch*, const epoll_event*) { return Ex_Remove; }
    bool watchOnce(int fd) {
        return ioAdd(input, fd, EPOLLIN);
    }
};
```

Use these guidelines when writing code for both operating systems.

- Register **a separate callback for each monitored object**. The callback itself identifies the object, so there is no need to read `ev->data`.
- Use `ExEvCnt` to signal another watch. The same `ioAdd` call works on both platforms.
- On Windows, some HANDLEs require an explicit reset. Call `ResetEvent` for a manual-reset event or `FindNextChangeNotification` for a change notification. Otherwise, the callback keeps firing. For `ExEvCnt`, call `reset()`.

For examples of registering touch devices, FIFOs, and Windows events, see [Platform-specific objects monitored by appdemo](appdemo-02.md#4-what-each-platform-monitors).

## 7. Precautions and known issues

![After fd 7 is removed and registered again, the loop skips events with the old serial number 41 because the new registration has serial number 42.](img/libec2-03-01-fd-reuse.svg)

The [Linux epoll implementation](../../../../libex2/excu/exwatch.cpp) can receive several events at once. If the first callback closes another file descriptor and registers a new object with the same descriptor number, some events may still refer to the old registration. `IomuxMap::install()` stores a serial number together with the slot number. The loop checks this pair against the current registration when adding events to the ready list and again just before handling `Ex_Remove`.

| Item | Description |
| --- | --- |
| Main Watch shutdown | Call `fini()` even for a Main Watch initialized with `init(…, 0)`. Before stopping a worker thread, release any locks it needs. |
| Locking before loop entry | Before calling `process()` directly, lock the watch with `enter()`. On a worker thread, `proc()` manages the lock. |
| I/O callback returns `Ex_Remove` | Both platforms remove only the registration. The owner closes the file descriptor or HANDLE. Both platforms check the registration ID, so a new registration made during the callback survives. |
| Windows registration limit | `libec2` reserves one of 64 slots for the wake event, leaving up to 63 HANDLEs for the app. In `libex2`, a watch that supports modal loops reserves another slot for the message queue, leaving up to 62. |
| Windows timer resolution | Windows rounds a positive wait up to whole milliseconds. The clock measures shorter intervals, but a callback can run late. |
| Linux thread priority | `ExThread` does not yet support priority settings on Linux. Call `pthread_setschedparam(watch.id(), …)` directly if needed. |

## Wrapping up

Knowing where the loop releases the lock tells you when another thread can modify the data. A separate callback for each monitored object identifies the event source without decoding platform-specific event structures.

In the next article, we use timers and signals to exchange work and results between two watches. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/libex2/excu/exwatch.h`,`exwatch.cpp`,`exwatch_w32.cpp`)
- [[libex2-03] ExWatch event loops and synchronization on Windows and Linux](libex2-03.md)
- [ExWatch reference](../../../refdoc/en/api/ExWatch.md)
- License: MPL-2.0
