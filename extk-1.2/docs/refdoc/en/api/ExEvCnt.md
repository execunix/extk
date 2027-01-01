# ExEvCnt class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExEvCnt.md)

`ExEvCnt` is an event counter for Linux and Windows. Each signal adds a specified value. A read returns the accumulated value and clears the counter.

Console apps include `<excu2.h>` and GUI apps include `<extk2.h>`. Both headers also provide [ExThread](ExThread.md) and [ExMutex](ExMutex.md). The `<exux2.h>` header provides `ExEvent` for [widget events](ClassHierarchy.md#libexux).

Linux uses `eventfd`. Windows uses a manual-reset event and a counter. On Windows, `getEvent()` and `setEvent()` use the same lock, so a concurrent signal is either included in the current read or remains pending for the next one.

[libex2/excu/exthread.h](../../../../libex2/excu/exthread.h) · [libex2/excu/exthread.cpp](../../../../libex2/excu/exthread.cpp)

[`ExEvCnt`](#exevcnt) · [`init`](#init) · [`signal`](#signal) · [`setEvent`](#setevent) · [`isSignaled`](#issignaled) · [`getEvent`](#getevent) · [`reset`](#reset) · [`fini`](#fini) · [`operator int32`](#operator-int32) · [`operator HANDLE`](#operator-int32)

## ExEvCnt

Construct an uninitialized event object.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExEvCnt() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

The constructor sets the file descriptor to `-1` on Linux or the handle to `nullptr` on Windows. Call `init()` before use. Avoid copying the object by value on Linux because both copies would close the same descriptor. Windows disables copying.

**Returns**

Constructors have no return value.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::init`](ExEvCnt.md#init) · [`ExEvCnt::fini`](ExEvCnt.md#fini) · [Examples](#examples)

## init

Create an event with an initial counter value of zero.

**Synopsis**

```cpp
#include <extk2.h>

bool init() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Call this function only when the event is closed. Linux creates an `eventfd` with `EFD_CLOEXEC`. Windows creates a manual-reset event in the nonsignaled state.

**Returns**

Returns `true` on success. On failure, the implementation checks an internal assertion and returns `false`.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::signal`](ExEvCnt.md#signal) · [`ExEvCnt::isSignaled`](ExEvCnt.md#issignaled) · [`ExEvCnt::fini`](ExEvCnt.md#fini) · [Examples](#examples)

## signal

Increment the event counter by one.

**Synopsis**

```cpp
#include <extk2.h>

bool signal() const;
```

**Library**

`libec2` / `libex2`

**Description**

Calls `setEvent(1UL)` on an initialized object. Each signal adds one to the counter until the next read.

**Returns**

Returns `true` if the write succeeds or `false` if it fails.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::setEvent`](ExEvCnt.md#setevent) · [`ExEvCnt::reset`](ExEvCnt.md#reset) · [Examples](#examples)

## setEvent

Add a specified value to the event counter.

**Synopsis**

```cpp
#include <extk2.h>

bool setEvent(uint64 u64 = 1UL) const;
```

**Arguments**

- `u64` — Amount to add. The default is 1. Linux rejects `UINT64_MAX`.

**Library**

`libec2` / `libex2`

**Description**

Linux `eventfd` accumulates the increments. Writing zero leaves blocked readers waiting. A write that would exceed the counter limit may block until a reader consumes the value. The function retries interrupted writes. Windows adds the value after `SetEvent()` succeeds. Even a zero increment signals the event.

**Returns**

Returns `true` after a complete 8-byte write on Linux or a successful `SetEvent()` call on Windows. Returns `false` on failure.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [`ExEvCnt::signal`](ExEvCnt.md#signal) · [Examples](#examples)

## isSignaled

Check whether the event is readable without blocking.

**Synopsis**

```cpp
#include <extk2.h>

bool isSignaled() const;
```

**Library**

`libec2` / `libex2`

**Description**

The function calls `poll()` on Linux or `WaitForSingleObject()` on Windows with a zero timeout. It leaves the counter intact. Another consumer can read first, so the next Linux read may still block.

**Returns**

Returns `true` if the event is readable or `false` if no signal is pending or the check fails.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [`ExEvCnt::reset`](ExEvCnt.md#reset) · [Examples](#examples)

## getEvent

Read and clear the accumulated counter in one operation.

**Synopsis**

```cpp
#include <extk2.h>

bool getEvent(uint64* u64 = nullptr) const;
```

**Arguments**

- `u64` — Address that receives the accumulated value on success. Pass `nullptr` to discard the value.

**Library**

`libec2` / `libex2`

**Description**

On Linux, a read blocks when the counter is zero and retries after an interruption. On Windows, a successful `ResetEvent()` call lets the function read and clear the counter without waiting for a signal. The result can be zero if no signal is pending.

**Returns**

Returns `true` on a complete read or `false` on failure. A failed read leaves the output argument unchanged.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::isSignaled`](ExEvCnt.md#issignaled) · [`ExEvCnt::setEvent`](ExEvCnt.md#setevent) · [`ExEvCnt::reset`](ExEvCnt.md#reset) · [Examples](#examples)

## reset

Consume a pending event and discard the accumulated value.

**Synopsis**

```cpp
#include <extk2.h>

bool reset() const;
```

**Library**

`libec2` / `libex2`

**Description**

Calls `getEvent()` without an output argument. On Linux, this call blocks if no signal is pending. In a GUI event loop, call it after confirming that the event is readable.

**Returns**

Returns `true` if the read succeeds or `false` if it fails.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::isSignaled`](ExEvCnt.md#issignaled) · [`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [Examples](#examples)

## fini

Close the file descriptor or event handle.

**Synopsis**

```cpp
#include <extk2.h>

void fini() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Call this function after all producers and consumers finish using the event. Linux closes the file descriptor and sets it to `-1`. Windows closes the handle and sets it to `nullptr`. The destructor also calls this function. Calling it again on a closed event has no effect.

**Returns**

No return value.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::init`](ExEvCnt.md#init) · [`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [Examples](#examples)

## operator int32

Get the file descriptor on Linux or the event handle on Windows.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
operator HANDLE () const;
#endif
#ifdef __linux__
operator int32 () const;
#endif
```

**Library**

`libec2` / `libex2`

**Description**

Use this descriptor to monitor the event for readability. The event object retains ownership of the descriptor.

On Windows, `operator HANDLE() const` returns the manual-reset event handle. On either platform, pass the event directly to [ExWatch::ioAdd](ExWatch.md#ioadd) and call [ioDel](ExWatch.md#iodel) before closing it.

**Returns**

Returns the file descriptor on Linux or the event handle on Windows. A closed event returns `-1` on Linux and `nullptr` on Windows.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::init`](ExEvCnt.md#init) · [`ExEvCnt::fini`](ExEvCnt.md#fini) · [Examples](#examples)

## Examples

![signal() and setEvent(2) accumulate 3. getEvent() reads 3 and resets the counter to 0.](img/ExEvCnt.svg)

Send two notifications on one thread and read the accumulated value once. Call `isSignaled()` to check for a pending notification before reading.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    ExEvCnt evcnt;
    if (!evcnt.init() || !evcnt.signal() || !evcnt.setEvent(2)) return 1;

    uint64 count = 0;
    if (!evcnt.isSignaled() || !evcnt.getEvent(&count)) return 1;
    std::printf("count=%llu pending=%d\n",
                static_cast<unsigned long long>(count), evcnt.isSignaled());
}
```

The program prints `count=3 pending=0`. `signal()` adds 1 and `setEvent(2)` adds 2. `isSignaled()` leaves the counter intact. `getEvent()` reads the total and clears the counter.

On Linux, `getEvent()` and `reset()` block when the counter is zero. If several threads read the same event, another reader can drain the counter immediately after the check.

A worker calls `post()` to signal the watch. Keep this callback as the sole reader of `evcnt`. Provide `consume()` to process the accumulated work. Stop producers before calling `detach()`. The [runnable example](ExWatch.md#examples) shows how the watch receives the signal.

```cpp
#include <extk2.h>

struct Job {
    ExEvCnt evcnt;
    void consume(uint64 count);
    ExCallback input{this, &Job::onReady};
    uint32 onReady(ExWatch*, const epoll_event*) {
        uint64 count = 0;
        if (!evcnt.getEvent(&count)) return Ex_Remove;
        consume(count);
        return Ex_Continue;
    }
    bool attach(ExWatch& watch) {
        return evcnt.init() && watch.ioAdd(input, evcnt);
    }
    bool post() { return evcnt.signal(); }
    void detach(ExWatch& watch) { watch.ioDel(evcnt); }
};
```

[Build and run this example](README.md#run-standalone-examples) · [Calling code](../../../../libex2/excu/exwatch.cpp) · [Back to top](#exevcnt-class) · [API index](README.md)
