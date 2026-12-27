# ExEvent API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExEvent.md)

On Linux and Windows, each signal adds a specified value to the event counter. Read the counter to obtain the accumulated value.

The blocking behavior and descriptor conversion below describe Linux. On Windows, the object uses a manual-reset event and a counter. `getEvent()` reads the counter and resets the event without waiting for a signal. It uses the same lock as `setEvent()`, so a concurrent signal is either included in this read or remains pending for the next one. Call `fini()` after all threads using the event have stopped.

[libex2/exevent.h](../../../../libex2/exevent.h) · [libex2/exevent.cpp](../../../../libex2/exevent.cpp)

[`ExEvent`](#exevent) · [`init`](#init) · [`signal`](#signal) · [`setEvent`](#setevent) · [`isSignaled`](#issignaled) · [`getEvent`](#getevent) · [`reset`](#reset) · [`fini`](#fini) · [`operator int32`](#operator-int32)

## ExEvent

Construct an uninitialized event object.

**Synopsis**

```cpp
#include <ex2.h>

explicit ExEvent() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

On Linux, the constructor sets the file descriptor to `-1`. Call `init()` before using the object. Copying an event object by value can cause two objects to close the same handle.

**Returns**

Constructors have no return value.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::init`](ExEvent.md#init) · [`ExEvent::fini`](ExEvent.md#fini) · [Examples](#examples)

## init

Create a Linux event with an initial counter value of zero.

**Synopsis**

```cpp
#include <ex2.h>

bool init() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Call this function only when the event is closed. It creates an `eventfd` with `EFD_CLOEXEC`. Schedule reads carefully because a read blocks when no value is available.

**Returns**

Returns `true` on success. On failure, the implementation checks an internal assertion and returns `false`.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::signal`](ExEvent.md#signal) · [`ExEvent::isSignaled`](ExEvent.md#issignaled) · [`ExEvent::fini`](ExEvent.md#fini) · [Examples](#examples)

## signal

Increment the event counter by one.

**Synopsis**

```cpp
#include <ex2.h>

bool signal() const;
```

**Library**

`libec2` / `libex2`

**Description**

Calls `setEvent(1UL)` on an initialized object. Each signal adds one to the counter until the next read.

**Returns**

Returns `true` if the write succeeds or `false` if it fails.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::setEvent`](ExEvent.md#setevent) · [`ExEvent::reset`](ExEvent.md#reset) · [Examples](#examples)

## setEvent

Add a specified value to the event counter.

**Synopsis**

```cpp
#include <ex2.h>

bool setEvent(uint64 u64 = 1UL) const;
```

**Arguments**

- `u64` — Amount to add. The default is 1. The maximum value `UINT64_MAX` is invalid.

**Library**

`libec2` / `libex2`

**Description**

Linux `eventfd` accumulates the increments. Writing zero leaves blocked readers waiting. A write that would exceed the counter limit may block until a reader consumes the value. The function retries interrupted writes.

**Returns**

Returns `true` if the function writes all 8 bytes or `false` otherwise.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::getEvent`](ExEvent.md#getevent) · [`ExEvent::signal`](ExEvent.md#signal) · [Examples](#examples)

## isSignaled

Check whether the event is readable without blocking.

**Synopsis**

```cpp
#include <ex2.h>

bool isSignaled() const;
```

**Library**

`libec2` / `libex2`

**Description**

On Linux, this function calls `poll()` with a zero timeout and leaves the counter intact. Another consumer can read the value first, so the next read may still block.

**Returns**

Returns `true` if the event is readable or `false` if no signal is pending or the check fails.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::getEvent`](ExEvent.md#getevent) · [`ExEvent::reset`](ExEvent.md#reset) · [Examples](#examples)

## getEvent

Read and clear the accumulated counter in one operation.

**Synopsis**

```cpp
#include <ex2.h>

bool getEvent(uint64* u64 = nullptr) const;
```

**Arguments**

- `u64` — Address that receives the accumulated value on success. Pass `nullptr` to discard the value.

**Library**

`libec2` / `libex2`

**Description**

If the counter is zero, the read blocks until a signal arrives. The function retries interrupted reads and stores the result of a successful read in a local variable.

**Returns**

Returns `true` on a complete read or `false` on failure. A failed read leaves the output argument unchanged.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::isSignaled`](ExEvent.md#issignaled) · [`ExEvent::setEvent`](ExEvent.md#setevent) · [`ExEvent::reset`](ExEvent.md#reset) · [Examples](#examples)

## reset

Consume a pending event and discard the accumulated value.

**Synopsis**

```cpp
#include <ex2.h>

bool reset() const;
```

**Library**

`libec2` / `libex2`

**Description**

Calls `getEvent()` without an output argument. On Linux, this call blocks if no signal is pending. In a GUI event loop, call it after confirming that the event is readable.

**Returns**

Returns `true` if the read succeeds or `false` if it fails.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::isSignaled`](ExEvent.md#issignaled) · [`ExEvent::getEvent`](ExEvent.md#getevent) · [Examples](#examples)

## fini

Close the event file descriptor.

**Synopsis**

```cpp
#include <ex2.h>

void fini() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

First ensure that producers and consumers have stopped accessing this event. If the descriptor is open, the function closes it and sets it to `-1`. The destructor also calls this function. Calling it again on a closed event has no effect.

**Returns**

No return value.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::init`](ExEvent.md#init) · [`ExEvent::getEvent`](ExEvent.md#getevent) · [Examples](#examples)

## operator int32

Get the file descriptor for a Linux event.

**Synopsis**

```cpp
#include <ex2.h>

operator int32 () const;
```

**Library**

`libec2` / `libex2`

**Description**

Use this descriptor to monitor the event for readability. The event object retains ownership of the descriptor.

On Windows, `operator HANDLE() const` returns the manual-reset event handle. On either platform, pass the event directly to [ExWatch::ioAdd](ExWatch.md#ioadd) and call [ioDel](ExWatch.md#iodel) before closing it.

**Returns**

The initialized file descriptor, or `-1` if closed.

**Classification**

Linux events. Reads and writes can block.

**See also**

[`ExEvent::init`](ExEvent.md#init) · [`ExEvent::fini`](ExEvent.md#fini) · [Examples](#examples)

## Examples

![signal() and setEvent(2) accumulate 3. getEvent() reads 3 and resets the counter to 0.](img/ExEvent.svg)

Send two notifications on one thread and read the accumulated value once. Call `isSignaled()` to check for a pending notification before reading.

```cpp
#include <ex2.h>
#include <cstdio>

int main() {
    ExEvent ready;
    if (!ready.init() || !ready.signal() || !ready.setEvent(2)) return 1;

    uint64 count = 0;
    if (!ready.isSignaled() || !ready.getEvent(&count)) return 1;
    std::printf("count=%llu pending=%d\n",
                static_cast<unsigned long long>(count), ready.isSignaled());
}
```

The program prints `count=3 pending=0`. `signal()` adds 1 and `setEvent(2)` adds 2. `isSignaled()` leaves the counter intact. `getEvent()` reads the total and clears the counter.

On Linux, `getEvent()` and `reset()` block when the counter is zero. If several threads read the same event, another reader can drain the counter immediately after the check.

A worker calls `post()` to signal the watch. Keep this callback as the sole reader of `ready`. Provide `consume()` to process the accumulated work. Stop producers before calling `detach()`. The [runnable example](ExWatch.md#examples) shows how the watch receives the signal.

```cpp
#include <ex2.h>

struct Job {
    ExEvent ready;
    void consume(uint64 count);
    ExCallback input{this, &Job::onReady};
    uint32 onReady(ExWatch*, const epoll_event*) {
        uint64 count = 0;
        if (!ready.getEvent(&count)) return Ex_Remove;
        consume(count);
        return Ex_Continue;
    }
    bool attach(ExWatch& watch) {
        return ready.init() && watch.ioAdd(input, ready);
    }
    bool post() { return ready.signal(); }
    void detach(ExWatch& watch) { watch.ioDel(ready); }
};
```

[Build and run this example](README.md#run-standalone-examples) · [Calling code](../../../../libex2/exwatch.cpp) · [Back to top](#exevent-api) · [API index](README.md)
