# [libec2-02] ExCallback structure and invocation order

[한국어](../libec2-02.md)

[All articles](README.md) · Article 02 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=2) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) · [Previous article](libec2-01.md) · [Next article](libec2-03.md)

## Overview

Register four callbacks in the order 2, 3, 1, 9. They run in the order 1, 3, 2, 9, and callback 9 disappears on the second invocation. What determines this order? Start with [`ExCallback`](../../../../libex2/excu/excallback.h), which stores a function and its data in a single object.

Timers, I/O notifications, posted work, and widget listeners all use this structure. For the ideas behind the widget callback design, see [ExCallback design compared with Photon callbacks and Qt signals and slots](libex2-02.md).

**Key points**

- `ExCallback` stores a function pointer with a receiver or data pointer, or uses `bind()` to store a capturing lambda inline.
- Lower priority values run first. At equal priority, the most recently registered callback runs first.
- A callback can return `Ex_Remove` to unregister itself or `Ex_Break` to stop the remaining calls.

**Contents**

1. [How ExPolyFunc stores functions and captures](#1-how-expolyfunc-stores-functions-and-captures)
2. [Lifetimes of callbacks and their targets](#2-lifetimes-of-callbacks-and-their-targets)
3. [Invoking function pointers and captured callables](#3-invoking-function-pointers-and-captured-callables)
4. [Core callback types](#4-core-callback-types)
5. [Return codes](#5-return-codes)
6. [Call order and priority](#6-call-order-and-priority)
7. [Four ways to bind callbacks](#7-four-ways-to-bind-callbacks) · [Value and reference captures](#capturing-by-value-and-by-reference) · [Move-only captures](#move-only-captures-and-timers)

## 1. How ExPolyFunc stores functions and captures

![A member function uses a receiver and method, a free function uses a data pointer and function pointer, and a capturing lambda stores its closure. All three paths receive object and info at invocation.](img/libec2-02-01-binding.svg)

The first template parameter of [ExPolyFunc](../../../../libex2/excu/excallback.h) specifies the function signature. The second, `Bytes`, sets the storage capacity for a closure and defaults to 0. The zero-capacity specialization supports free and member functions. `ExCallback` sets `Bytes` to `4 * sizeof(void*)` to support all three paths below.

| Binding | What `ExCallback` stores | Invocation |
| --- | --- | --- |
| `ExCallback(obj, &Receiver::onEvent)` | Receiver address and member function pointer | `obj->onEvent(object, info)` |
| `ExCallback(handle, data)` | Pointer to a free or static member function and a data pointer | `handle(data, object, info)` |
| `cb.bind<ExTimer, ExCbInfo>(fn)` | The closure, including its captures | `fn(object, info)` |

For example, a free function that adds 2 to a running total receives the address of the total as its first argument, `data`. A lambda with `[&total, step = 2]` captures `total` by reference and stores `step` by value. The caller supplies just the timer and callback information.

## 2. Lifetimes of callbacks and their targets

An `ExCallback` stores its own list links, so it cannot be copied or moved. A single object can belong to only one list at a time. The [registration method](../../../../libex2/excu/excallback.h) determines where the list entry lives.

| `ExCallbackList` registration | Storage and lifetime |
| --- | --- |
| `list.add(cb)` | The caller keeps `cb` at a fixed address. Registration uses the links in `cb` and allocates no extra node. |
| `list.add(func, data)` or `list.add(obj, &C::method)` | The list allocates and owns a node. The caller keeps the data or receiver alive. |
| `list.tryAddCopy(pool, cb)` | The list uses a copy of the target in a pool slot. Keep the pool alive while using the registration or its handle. A full pool or a target that cannot be copied yields an empty handle. |

The following operations apply to a caller-owned `cb`.

| State or action | API |
| --- | --- |
| Check for a call target | `if (cb)` |
| Check list membership | `cb.registered()` |
| Remove the registration and keep the target | Call `cb.unbind()` or return `Ex_Remove` from a list callback |
| Destroy the stored closure and clear the callback | Call `cb.reset()` after removal and invocation have finished |

If you request removal during traversal, `registered()` remains true until the outermost call returns. During this interval, or while a timer borrows the closure, `reset()` fails. See [Move-only captures and timers](#move-only-captures-and-timers) for how to release a timer’s reference.

**Objects captured by value** are destroyed with the stored closure. The caller must keep **objects captured by reference**, data accessed through pointers, and member function receivers alive through the last call. The `ExCallback` holding a closure must also stay alive while the closure runs.

`copy.tryCopyFrom(cb)` copies only the call target into an empty `copy`. Copying a closure requires trivial copy construction and destruction, and the copy constructor must be nonthrowing. A running closure or a move-only closure cannot be copied. Free and member function targets can be copied during invocation. Check the return value of `tryCopyFrom()` to see whether the copy succeeded.

See [Timers and receiver lifetimes](libec2-04.md#2-timers-and-receiver-lifetimes) for automatic cancellation when the receiver's lifetime ends.

## 3. Invoking function pointers and captured callables

Free and member function pointers retain their original types. At invocation, the callback looks up the appropriate operation in a type-specific table and calls the target with `std::invoke()`.

A lambda bound with [`bind<S, C>(fn)`](../../../refdoc/en/api/ExCallback.md#bind) goes through three stages.

1. **Storage** — Passing `fn` copies the closure. Passing `std::move(fn)` allows it to be moved. `ExCallback` constructs the closure directly in its internal storage and stores the operations table for the closure type.
2. **Invocation** — The stored closure receives `S*` and `C*`. The types must match the actual arguments, including `const` qualifiers, because there is no runtime type check.
3. **Destruction** — When `reset()` succeeds or the `ExCallback` is destroyed, the operations table supplies the destructor for the stored closure.

| Binding | When two callbacks compare equal |
| --- | --- |
| Constructor taking a function pointer | The operations table, receiver or data address, and function pointer all match. |
| `bind()` | Both refer to the same `ExCallback` object. Separate objects are distinct even when their captured values are equal. |

`ExCallback::capacity` is the size of four pointers. That gives a closure up to 32 bytes on x64, or 16 bytes on a 32-bit system with four-byte pointers. The complete `ExCallback` also includes an operations table pointer, list links, and other fields.

A call to `bind()` fails to compile if the closure exceeds `ExCallback::capacity` or requires stricter alignment than `alignof(std::max_align_t)`. There is no heap fallback. The captured objects and the lambda body can still allocate memory themselves.

## 4. Core callback types

For a free function, the first argument `A*` is the data pointer supplied at registration. A member function accesses its receiver, and a capturing lambda accesses the state stored in its closure.

| Type and binding | Target signature | Use |
| --- | --- | --- |
| `ExCallback` with a free function | `uint32 (A*, B*, C*)` | Timers, `ExCallbackList`, and `ExListenerList` |
| `ExCallback` with a member function | `uint32 (B*, C*)` | Method on the receiver |
| `ExCallback::bind<S, C>()` | `R (S*, C*)` | Callback with state stored in a closure |
| `ExCallback` with a free function | `uint32 (A*, ExWatch*, const T*)` | Work posted with `ExWatch::post()` |
| `ExCallback` with a free function | `uint32 (A*, ExWatch*, const epoll_event*)` | File descriptor notifications from `ExWatch::ioAdd` |
| `ExHookProc` | `uint32 (A*, uint32)` | Watch thread startup, processing, and cleanup hooks |
| `ExThread::Proc` | `uint32 (A*, B*)` | Thread entry point |

The return type `R` of a lambda passed to `bind<S, C>()` can be `uint32`, `ExCallbackRet`, or `void`. The callback converts `ExCallbackRet` to `uint32` and treats `void` as `Ex_Continue`. Since `return 0;` deduces `int`, use `return Ex_Continue;` or specify the return type explicitly.

For a timer that passes itself as the sender, use `bind<ExTimer, ExCbInfo>()`. To pass a read-only `const T*` payload with `ExWatch::post()`, use `bind<ExWatch, const T>()`. [ExWatch](../../../../libex2/excu/exwatch.h) stores only the addresses of the posted callback and payload. Keep both objects alive until all queued calls finish.

The [timer dispatcher](../../../../libex2/excu/extimer.cpp) passes `ExCbInfo(Ex_CbTimer, 0, nullptr, timer)`. Even if you supply a custom sender, [`info->timer()`](../../../refdoc/en/api/ExCallback.md#excbinfo) returns the timer that fired. Copying `ExCbInfo` does not extend the timer’s lifetime.

`ExThread::Proc` stores the original typed function pointer separately in [exthread.h](../../../../libex2/excu/exthread.h). `ExCallback` and [ExHookProc](../../../../libex2/excu/exwatch.h) derive from `ExPolyFunc`. The GUI library defines `ExDrawFunc` and `ExFlushFunc` separately in [excbfunc.h](../../../../libex2/extk/excbfunc.h).

## 5. Return codes

`ExCallback` passes the result to the caller as a `uint32`. The following values control chain traversal and registration.

| Value | Meaning |
| --- | --- |
| `Ex_Continue` (0x00) | Continue to the next callback |
| `Ex_Remove` (0x01) | Remove this callback from the list (one-time callback) |
| `Ex_Break` (0x02) | Consume the event and skip the remaining callbacks |
| `Ex_End` (0x03) | `Ex_Remove \| Ex_Break` |
| `Ex_Halt` (0x80) | In a widget or timer callback, request that the owning watch stop. A standalone list ends the chain and returns to the caller. Check with `ExIsHalt(r)`. |

You can combine flags as in `return Ex_Break | Ex_Remove;`. In a timer callback, returning `Ex_Remove` or `Ex_Break` skips automatic rescheduling but preserves the timer object. When a [standalone callback list](../../../../libex2/excu/excallback.cpp) receives `Ex_Halt`, it adds the `Ex_End` bits to its return value and leaves stopping the watch to the caller.

## 6. Call order and priority

Use `ExCallbackList` for a standalone callback list and `ExListenerList` to group listeners by type. Both provide `add()`, `remove()`, `invoke()`, and `size()`. The following [callback list rules](../../../../libex2/excu/excallback.cpp) also apply to widget listeners and window filters.

- The last registration argument, `prio`, ranges from 0 to 255 and defaults to 5. **Lower values run first.**
- When priorities match, **the most recently registered callback runs first**.
- The list immediately skips entries marked for removal. During iteration, it detaches them when the outermost invocation returns.
- The list marks entries added during iteration with `fHoldOff`. Even nested calls skip these entries until the outermost invocation returns.

The following example invokes the list twice to check the order of equal-priority callbacks and verify that one callback removes itself.

![Callbacks registered in the order 2, 3, 1, 9 run first in the order 1, 3, 2, 9. After 9 removes itself, only 1, 3, and 2 run.](img/libec2-02-02-priority.svg)

```cpp
#include <excu2.h>
#include <cassert>

struct Step {
    int id;
    uint32 run(int* order, ExCbInfo*) {
        *order = *order * 10 + id;
        return id == 9 ? Ex_Remove : Ex_Continue;
    }
};

int main() {
    Step first{1}, old{2}, recent{3}, once{9};
    ExCallbackList list;
    list.add(&old, &Step::run);
    list.add(&recent, &Step::run);
    list.add(&first, &Step::run, 1U);
    list.add(&once, &Step::run, 9U);
    ExCbInfo ci(0U);
    int order = 0;
    list.invoke(&order, &ci);
    assert(order == 1329 && list.size() == 3);
    order = 0;
    list.invoke(&order, &ci);
    assert(order == 132);
}
```

On x86-64 Linux, save the code as `/tmp/priority.cpp` and run these commands from `extk-1.2/`. The program exits normally if both assertions pass.

```sh
make -j"$(nproc)" libec2
g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2/excu /tmp/priority.cpp \
    out/dbg/libec2_linux_x64.a -pthread -o /tmp/priority
/tmp/priority
```

## 7. Four ways to bind callbacks

Section 1 grouped callbacks by the three ways `ExCallback` stores its targets. Here we bind a member function, a static member function, a free function, and a lambda in turn. Static member functions and free functions use the same storage mechanism. How you bind a lambda depends on whether it captures state.

### Member functions, static functions, and free functions

This example copies the member function target with `tryCopyFrom()` and checks that all three callbacks update the same counter.

```cpp
#include <excu2.h>
#include <cassert>

struct CbTest {
    int calls = 0;
    uint32 onTest1(ExTimer*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
    static uint32 onTest2(CbTest* self, ExTimer*, ExCbInfo*) {
        ++self->calls;
        return Ex_Continue;
    }
};

static uint32 onTimer4(int* total, ExTimer*, ExCbInfo*) {
    ++*total;
    return Ex_Continue;
}

int main() {
    CbTest receiver;
    ExTimer timer;
    ExCbInfo info(Ex_CbTimer, 0U, nullptr, &timer);
    ExCallback member(&receiver, &CbTest::onTest1);
    ExCallback copy;
    if (!copy.tryCopyFrom(member)) return 1;
    ExCallback empty;
    assert(copy == member && !empty);

    ExCallbackList list;
    if (!list.add(copy, 9U)) return 1;
    list.add(&CbTest::onTest2, &receiver, 9U);
    list.add(&onTimer4, &receiver.calls, 9U);
    list.invoke(&timer, &info);
    assert(receiver.calls == 3);
}
```

The example passes `timer` as the target of the invocation. Calling `list.invoke()` runs all three callbacks immediately, even without scheduling the timer with `start()`.

### Noncapturing lambdas

First, pass the address of `total` separately. A noncapturing lambda converts to a function pointer. For `ExCallbackList::add()` and `ExCallback(func, data)`, assign it to a function pointer variable or use `+fn` as shown below. [`ExTimer::init()`](../../../../libex2/excu/extimer.h) has an overload for a function pointer whose first parameter is `void*`. It accepts a noncapturing lambda with that signature directly.

```cpp
#include <excu2.h>
#include <cassert>

int main() {
    int total = 0;
    ExTimer timer;
    ExCbInfo info(Ex_CbTimer, 0U, nullptr, &timer);
    ExCallbackList list;

    const auto fn = [](int* sum, ExTimer*, ExCbInfo*) -> uint32 {
        *sum += 2;
        return Ex_Continue;
    };
    list.add(+fn, &total);
    list.invoke(&timer, &info);
    assert(total == 2);
}
```

### Capturing by value and by reference

Now use `[&total, step = 2]` to capture the state. The closure refers to the original `total` and stores `step` by value. Calling `list.invoke()` twice prints `total = 4`.

```cpp
#include <excu2.h>
#include <cstdio>

int main() {
    int total = 0;
    ExTimer timer;
    ExCbInfo info(Ex_CbTimer, 0U, nullptr, &timer);
    ExCallback cb;
    ExCallbackList list;

    auto fn = [&total, step = 2](ExTimer*, ExCbInfo*) {
        total += step;
        return Ex_Continue;
    };
    static_assert(ExCallback::fits<ExTimer, ExCbInfo, decltype(fn)&>());
    if (!cb.bind<ExTimer, ExCbInfo>(fn)) return 1;
    if (!list.add(cb)) return 2;

    list.invoke(&timer, &info);
    list.invoke(&timer, &info);
    std::printf("total = %d\n", total);
    if (total != 4) return 3;

    if (!cb.unbind() || cb.registered() || !cb) return 4;
    if (!cb.reset() || cb) return 5;
}
```

- **At compile time**, `fits<ExTimer, ExCbInfo, decltype(fn)&>()` checks size, alignment, construction, destruction, and the call signature. Since we pass the named variable `fn`, using `decltype(fn)&` also checks whether the closure can be copied.
- **At registration**, check the results of `bind()` and `list.add(cb)` separately. A capturing lambda cannot convert to a function pointer, so `list.add(fn)` cannot register it directly. Use `bind()` to store the closure in an empty `cb`, then register `cb`.
- **At removal**, a successful `unbind()` leaves the closure in `cb`. Calling `reset()` then destroys the closure. The original `total` remains alive because it was captured by reference.

If `cb` already has a target, `bind()` returns `false`. Use [`rebind()`](../../../refdoc/en/api/ExCallback.md#rebind) to replace a target while preserving its registration. Replacement fails while the closure is running or a timer holds a reference to it. The [callback pool example](../../../refdoc/en/api/ExCallback.md#examples) registers a copyable closure in two lists.

### Move-only captures and timers

The next example transfers ownership of a counter to the lambda. Capturing a `std::unique_ptr` by value makes the closure move-only. The two `static_assert` checks cover moving and copying, respectively. `std::make_unique` allocates the counter on the heap. `ExCallback` stores the closure itself inline.

```cpp
#include <excu2.h>
#include <cstdio>
#include <memory>
#include <utility>

static ExWatch gMain("Main");

int main(int argc, char* argv[]) {
    ExCallback cb;
    auto tick = [count = std::make_unique<unsigned>(0U)](ExTimer*, ExCbInfo*) {
        std::printf("tick %u\n", ++*count);
        if (*count == 2U) gMain.setHalt();
    };
    static_assert(ExCallback::fits<ExTimer, ExCbInfo, decltype(tick)>());
    static_assert(!ExCallback::fits<ExTimer, ExCbInfo, decltype(tick)&>());
    if (!cb.bind<ExTimer, ExCbInfo>(std::move(tick))) return 1;

    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 2;
    if (!gMain.init(16U, 0U)) {
        ExModule::fini();
        return 3;
    }
    gMain.enter();
    ExTimer timer;
    timer.setup(&gMain, cb);
    timer.start(10U, 10U);
    gMain.process();
    timer.fini();
    const bool released = cb.reset();
    gMain.leave();
    gMain.fini();
    ExModule::fini();
    return released ? 0 : 4;
}
```

[`timer.setup(&gMain, cb)`](../../../../libex2/excu/extimer.h) borrows the closure stored in `cb`. `timer.start(10U, 10U)` sets both the initial delay and the period to 10 ms. Since `tick` returns `void`, the timer treats its first result as `Ex_Continue` and schedules the next call. The second call ends the loop with `gMain.setHalt()`. Since `timer.stop()` only cancels scheduling, use `timer.fini()` to release the reference before calling `cb.reset()` to destroy the closure and its counter.

### Building and running the capture examples

On x86-64 Linux, save the value and reference capture example as `/tmp/capture.cpp` and the move-only example as `/tmp/capture_timer.cpp`. Run these commands from `extk-1.2/`.

```sh
make -j"$(nproc)" libec2
for name in capture capture_timer; do
    g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2/excu "/tmp/$name.cpp" \
        out/dbg/libec2_linux_x64.a -pthread -o "/tmp/$name" || exit 1
    "/tmp/$name" || exit 1
done
```

The first program prints `total = 4`. The second prints `tick 1` and `tick 2` on separate lines and exits.

## Wrapping up

Priority and registration order determine which callback runs first. A function pointer binding stores a receiver or data address. For a capturing lambda, check the storage requirements with `fits()` and store the closure with `bind()`. After `unbind()` removes a list registration, the target remains available. You can register the callback again or clear it with `reset()`.

The next article explores how `ExWatch` runs these callbacks in sequence on one thread. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excu/excallback.h`, `excallback.cpp`)
- [[libex2-02] ExCallback design compared with Photon callbacks and Qt signals and slots](libex2-02.md)
- [ExCallback reference](../../../refdoc/en/api/ExCallback.md)
- License: MPL-2.0
