# ExWatch API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExWatch.md)

A watch serializes timer and I/O callbacks on one thread.

[libex2/exwatch.h](../../../../libex2/exwatch.h) · [libex2/exwatch.cpp](../../../../libex2/exwatch.cpp) · [libex2/exwatch_w32.cpp](../../../../libex2/exwatch_w32.cpp) · [libex2/extypes.h](../../../../libex2/extypes.h)

[`init`](#init) · [`fini`](#fini) · [`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [`ioDel`](#iodel) · [`enter`](#enter) · [`leave`](#leave) · [`wakeup`](#wakeup) · [`setHalt`](#sethalt) · [`getTick`](#gettick)

## init

Prepare a watch to dispatch I/O and timer callbacks.

**Synopsis**

```cpp
#include <ex.h>

explicit ExWatch(const char* name) noexcept;
bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);

ExHookProc hookStartup;
ExHookProc hookProcess;
ExHookProc hookCleanup;
```

**Arguments**

- `name` — Name for diagnostics. The object stores the pointer, so use a string literal or other long-lived storage.
- `max_iomux` — Registration capacity. The default Linux epoll backend uses two slots for the timer and wakeup. Windows limits the set to `MAXIMUM_WAIT_OBJECTS - 1`. Use a positive capacity to run a loop.
- `stacksize` — Stack size in bytes. Specify `0` for the already registered current thread.

**Library**

`libex2`

**Description**

For a GUI watch, associate the current thread with `ExApp::init()`, call `init(16UL, 0UL)`, acquire the lock with `enter()`, and run `ExMainLoop()`. The [timer example](ExTimer.md#examples) registers the thread with `ExInitProcess()` without creating a window.

With the default arguments, a worker thread takes the lock and calls `hookStartup`, `hookProcess`, and `hookCleanup` in order. The default process hook is `ExWatch::process`. Assign hooks for opening and closing devices before `init()`. Initialize each object only once.

**Returns**

Returns `true` if wakeup setup and any requested thread creation succeed, or `false` on failure.

**Classification**

Linux and Windows. Call on the thread that configures the watch.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExMainLoop`](Global.md#exmainloop) · [`ExThread::create`](ExThread.md#create) · [`fini`](#fini) · [Examples](#examples)

## fini

Stop a worker and release the watch resources.

**Synopsis**

```cpp
#include <ex.h>

bool fini();
```

**Library**

`libex2`

**Description**

Request a stop, wait for the worker to finish its callbacks and cleanup hook, then clear the I/O set, scheduled timers, and wakeup event. The borrowed main thread is never joined. Exit the GUI loop with `ExQuitMainLoop()` before cleanup. The destructor also calls `fini()`. If a hook uses members of a derived class, call `fini()` explicitly before those members are destroyed.

Joining from a callback on the worker itself or while holding a lock the worker needs can deadlock. Release the GUI lock before waiting if the worker may acquire it.

**Returns**

Returns `true` if no join was needed or the join succeeded, and `false` if the join failed.

**Classification**

Linux and Windows. Call on the thread that configures the watch.

**See also**

[`setHalt`](#sethalt) · [`ExThread::join`](ExThread.md#join) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [Examples](#examples)

## ioAdd

Register a callback for I/O readiness.

**Synopsis**

```cpp
#include <ex.h>

bool ioAdd(uint32 (*f)(void*, const epoll_event*), void* d,
           const ExIoFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
template <typename A, typename T>
bool ioAdd(A* d, uint32 (A::*f)(T*), const ExIoFd mux_fd,
           const uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `f, d` — Function and data, or receiver and member function. Keep the receiver alive for all callback invocations.
- `mux_fd` — An open Linux file descriptor or a waitable Windows handle.
- `events` — Event mask on Linux. Windows waits for the handle to become signaled.

**Library**

`libex2`

**Description**

On Linux, monitor sockets, serial ports, pipes, or an `ExEvent`. epoll rejects regular files. The watch thread passes the descriptor in `ev->data.fd` and the mask in `ev->events`. Windows supplies the handle in `ev->data` and reports `EPOLLIN`. Read the input or clear the signal to avoid repeated notifications.

`Ex_Halt` stops the watch. `Ex_Remove` drops the registration. Linux preserves a replacement made during the callback. Call `ioDel()` explicitly before closing the descriptor.

**Returns**

Returns `true` on success and `false` on capacity or registration failure. A duplicate leaves the old callback intact and returns `false` on Linux. Windows replaces the callback and returns `true`.

**Classification**

Linux and Windows. Registration takes the watch lock and may wait for callbacks on another thread.

**See also**

[`ioMod`](#iomod) · [`ioDel`](#iodel) · [`ExEvent::getEvent`](ExEvent.md#getevent) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [Examples](#examples)

## ioMod

Update a callback and its readiness mask.

**Synopsis**

```cpp
#include <ex.h>

bool ioMod(uint32 (*f)(void*, const epoll_event*), void* d,
           const ExIoFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
template <typename A, typename T>
bool ioMod(A* d, uint32 (A::*f)(T*), const ExIoFd mux_fd,
           const uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `f, d` — Function and data, or receiver and member function. Keep the receiver alive for all callback invocations.
- `mux_fd` — An open Linux file descriptor or a waitable Windows handle.
- `events` — Event mask on Linux. Windows waits for the handle to become signaled.

**Library**

`libex2`

**Description**

Supply the callback and data even for a mask-only change. On Linux, request `EPOLLOUT` while output is pending and clear it when the write completes. Windows updates only the callback.

**Returns**

Returns `true` on success or `false` if the registration is missing or the update fails.

**Classification**

Linux and Windows. Registration takes the watch lock and may wait for callbacks on another thread.

**See also**

[`ioAdd`](#ioadd) · [`ioDel`](#iodel) · [Examples](#examples)

## ioDel

Remove an I/O registration.

**Synopsis**

```cpp
#include <ex.h>

bool ioDel(const ExIoFd mux_fd);
```

**Arguments**

- `mux_fd` — An open Linux file descriptor or a waitable Windows handle.

**Library**

`libex2`

**Description**

The caller retains ownership. Unregister before closing so a reused descriptor cannot collide with the old entry. Linux epoll checks the registration identity and skips stale events in the current batch. On Windows, another thread may still be waiting on the handle. Unregister and close it on the watch thread, or wait for the thread to finish before closing it.

**Returns**

Returns `true` on removal. A halted watch, a missing entry, or an OS removal failure returns `false`.

**Classification**

Linux and Windows. Registration takes the watch lock and may wait for callbacks on another thread.

**See also**

[`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [Examples](#examples)

## enter

Acquire the recursive watch lock.

**Synopsis**

```cpp
#include <ex.h>

bool enter() const;
```

**Library**

`libex2`

**Description**

The loop holds the lock during callbacks and releases it for the I/O wait. Direct GUI access from another thread requires locking `exWatchDisp` and ensuring widget lifetime. Acquire multiple watches in a consistent order. Keep long work outside the lock and use `ExPostMessage()` to pass values.

**Returns**

Returns `true` on acquisition.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`leave`](#leave) · [`ExMutex::lock`](ExMutex.md#lock) · [`ExPostMessage`](Global.md#expostmessage) · [Examples](#examples)

## leave

Release one level of the watch lock.

**Synopsis**

```cpp
#include <ex.h>

bool leave() const;
```

**Library**

`libex2`

**Description**

Balance each successful `enter()` on the owning thread. To request a redraw, call `wakeup()` after releasing the lock.

**Returns**

Returns `true` on release.

**Classification**

Linux and Windows. Call on the owning thread.

**See also**

[`enter`](#enter) · [`wakeup`](#wakeup) · [Examples](#examples)

## wakeup

Signal a waiting watch.

**Synopsis**

```cpp
#include <ex.h>

bool wakeup() const;
```

**Library**

`libex2`

**Description**

Signal the event created by `init()` so that the loop resumes. The GUI loop can process queued messages and redraws. Message posting and `start()` for a new earliest timer already signal the loop as needed.

**Returns**

Returns `true` if signaling succeeds.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`ExEvent::signal`](ExEvent.md#signal) · [`ExTimer::start`](ExTimer.md#start) · [`ExEmitMessage`](Global.md#exemitmessage) · [Examples](#examples)

## setHalt

Request a stop and read the stop flags.

**Synopsis**

```cpp
#include <ex.h>

uint32 setHalt(uint32 r = Ex_Halt);
uint32 getHalt() const;
```

**Arguments**

- `r` — Stop code containing `Ex_Halt`.

**Library**

`libex2`

**Description**

The default `setHalt()` records the halt bit and wakes the watch. It does not signal a wakeup when `r` includes other bits. I/O and timer callbacks can return `Ex_Halt` to request a stop. `proc()` ignores the return values of the startup, process, and cleanup hooks, so call `setHalt()` directly to stop from a startup hook. The current callback runs to completion. Use a new watch to restart because the halt bit cannot be cleared.

**Returns**

Both return the current flags. Test `ExIsHalt(watch.getHalt())`. Zero means that no stop was requested.

**Classification**

Linux and Windows. Synchronize state reads and updates with the watch lock.

**See also**

[`fini`](#fini) · [`wakeup`](#wakeup) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [Examples](#examples)

## getTick

Read the loop timestamp or sample the current clock.

**Synopsis**

```cpp
#include <ex.h>

uint64 getTick() const;
uint32 getTickMs() const;
static uint64 tickAppLaunch;

uint64 ExGetTickCount();
```

**Library**

`libex2`

**Description**

`getTick()` reads a timestamp cached at initialization and after I/O callbacks. A callback can still see the time from before the wait. `tickAppLaunch` records the timestamp at library startup. For elapsed time, call the global `ExGetTickCount()` before and after the operation. Linux uses `CLOCK_MONOTONIC`. The default Windows build multiplies the millisecond value of `GetTickCount64()` by 1,000.

**Returns**

Timestamps are in microseconds. `getTickMs()` returns a 32-bit millisecond value that wraps about every 49.7 days.

**Classification**

Linux and Windows. Read cached time on the owning loop.

**See also**

[`ExTimer::tick`](ExTimer.md#tick) · [`ExTimer::start`](ExTimer.md#start) · [Examples](#examples)

## Examples

The worker registers an already signaled event at startup. The callback reads the count and returns `Ex_Halt`. After joining the thread, check for `count=3`.

```cpp
#include <ex.h>
#include <cstdio>

struct DeviceWatch : ExWatch {
    ExEvent ready;
    uint64 count = 0;
    DeviceWatch() : ExWatch("device") {
        hookStartup = ExHookProc(this, &DeviceWatch::open);
        hookCleanup = ExHookProc(this, &DeviceWatch::close);
    }
    uint32 open(uint32) {
        if (!ioAdd(this, &DeviceWatch::readReady, ready)) setHalt();
        return Ex_Continue;
    }
    uint32 readReady(const epoll_event*) {
        ready.getEvent(&count);
        return Ex_Halt;
    }
    uint32 close(uint32) {
        ready.fini();
        return Ex_Continue;
    }
};

int main() {
    ExWatch mainWatch("main");
    ExInitProcess(&mainWatch, "./device");
    DeviceWatch worker;
    const bool started = worker.ready.init() && worker.ready.setEvent(3) && worker.init();
#ifdef WIN32
    const bool ok = started && worker.join(INFINITE);
#else
    const bool ok = started && worker.join();
#endif
    worker.fini();
    ExFiniProcess();
    if (!ok) return 1;
    std::printf("count=%llu\n", static_cast<unsigned long long>(worker.count));
    return worker.count == 3 ? 0 : 1;
}
```

This Linux fragment monitors a nonblocking descriptor. Enable write notifications with `writePending()` and turn them off once output is drained. `detach()` unregisters the descriptor before closing it.

```cpp
#include <ex.h>
#include <unistd.h>
#include <cerrno>

struct SerialPort {
    ExWatch& loop;
    int fd;
    bool attach() { return loop.ioAdd(this, &SerialPort::onEvent, fd); }
    bool writePending(bool pending) {
        return loop.ioMod(this, &SerialPort::onEvent, fd,
                          EPOLLIN | (pending ? EPOLLOUT : 0U));
    }
    uint32 onEvent(const epoll_event* ev) {
        if (ev->events & (EPOLLIN | EPOLLHUP)) {
            char data[256];
            for (;;) {
                const ssize_t n = read(ev->data.fd, data, sizeof(data));
                if (n > 0) {
                    consume(data, n);
                    continue;
                }
                if (n < 0 && errno == EINTR) continue;
                if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
                return Ex_Remove;
            }
        }
        if (ev->events & (EPOLLERR | EPOLLHUP)) return Ex_Remove;
        if ((ev->events & EPOLLOUT) && drainOutput()) writePending(false);
        return Ex_Continue;
    }
    void consume(const char*, ssize_t);
    bool drainOutput();
    void detach() {
        if (fd < 0) return;
        loop.ioDel(fd);
        ::close(fd);
        fd = -1;
    }
};
```

Call the first function from a worker while the widget is guaranteed to live, and the second from the GUI thread. The first requests a redraw. The second measures rendering in microseconds.

```cpp
#include <ex.h>

void requestRedraw(ExWidget& gauge, int32 value) {
    if (!exWatchDisp->enter()) return;
    gauge.value = value;
    gauge.damage();
    exWatchDisp->leave();
    exWatchDisp->wakeup();
}

uint64 measureRender(ExWindow& window) {
    const uint64 start = ExGetTickCount();
    window.render();
    return ExGetTickCount() - start;
}
```

[Build and run](README.md#run-standalone-examples) · [Top](#exwatch-api) · [API index](README.md)
