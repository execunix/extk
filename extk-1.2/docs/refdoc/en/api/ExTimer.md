# ExTimer class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTimer.md)

Schedule a one-shot or repeating callback on an event loop.

[libex2/excu/extimer.h](../../../../libex2/excu/extimer.h) · [libex2/excu/extimer.cpp](../../../../libex2/excu/extimer.cpp)

[`ExTimer`](#extimer) · [`userdata_of`](#userdata_of) · [`setup`](#setup) · [`init`](#init) · [`initBound`](#initbound) · [`fini`](#fini) · [`start`](#start) · [`startUs`](#startus) · [`startAt`](#startat) · [`stop`](#stop) · [`isActive`](#isactive) · [`tick`](#tick) · [`operator uint64`](#operator-uint64)

## ExTimer

Construct a timer with no pending expiry or callback.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExTimer() noexcept;
~ExTimer() noexcept override;
```

**Library**

`libec2` / `libex2`

**Description**

The event loop and lifetime binding use the timer's address, so the timer cannot be copied or moved. Configure a callback with `init()`, `initBound()`, or `setup()`, then schedule the timer with `start()`. The destructor calls `fini()`.

**Returns**

No return value.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::fini`](ExTimer.md#fini) · [Examples](#examples)

## userdata_of

Read and write application data stored in the timer.

**Synopsis**

```cpp
#include <extk2.h>

union {
    mutable uint64 u64[4];
    mutable uint32 u32[8];
    mutable void* ptr[4];
};
template <typename T> T& userdata_of() const;
```

**Arguments**

- `T` — Type of an object already present in the storage. The caller checks its size, alignment, and lifetime.

**Library**

`libec2` / `libex2`

**Description**

All three arrays share 32 bytes. The constructor initializes the four `u64` elements to zero. For example, set `timer.u64[0] = 3U` and decrement `source->u64[0]` in the callback. Neither `stop()` nor `fini()` clears this value, so set the starting value before reusing the timer. Storing a pointer does not transfer ownership of its target to the timer.

**Returns**

`userdata_of<T>()` returns a `T&` at the start of the storage. It does not check size or type or construct an object. Use an array element directly for a simple counter.

**Classification**

Access the data on the timer’s watch thread.

**See also**

[`init`](#init) · [`start`](#start) · [`fini`](#fini) · [Examples](#examples)

## setup

Configure the timer with an existing `ExCallback` and event loop.

**Synopsis**

```cpp
#include <extk2.h>

const void* object;
void setup(ExWatch* watch, const ExCallback& callback, const void* object = nullptr);
```

**Arguments**

- `watch` — The `ExWatch` that runs the timer. Pass `nullptr` to use the value of `exWatchLast` at setup time. Keep the watch alive as long as the timer references it.
- `callback` — Valid callback to install. The caller manages the lifetime of objects the callback references.
- `object` — Address of the object to pass to the callback. Pass `nullptr` to supply the timer's own address. Ownership stays with the caller.

**Library**

`libec2` / `libex2`

**Description**

Calls `fini()` to clear the previous schedule and lifetime binding, then stores the new settings. The caller must track the receiver's lifetime. Call `start()` after setup to schedule the timer.

The timer stores only the call information for free and member functions. For [inline captures](ExCallback.md#bind), the timer borrows the original object. `stop()` cancels scheduling only. Call `fini()` before reusing the capture. Destroying the capture owner cancels and clears the timer.

**Returns**

No return value.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [Examples](#examples)

## init

Set a function or member function as the timer callback.

**Synopsis**

```cpp
#include <extk2.h>

void init(ExWatch* watch, uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, ExWidget* widget);

void init(ExWatch* watch, uint32(*f)(void*, ExTimer*, ExCbInfo*), void* d);

template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d);

template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*));

template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d, B* obj);

template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*), B* obj);
```

**Arguments**

- `watch` — The `ExWatch` that runs the timer. Pass `nullptr` to use the value of `exWatchLast` at setup time. Keep the watch alive as long as the timer references it.
- `f` — Function or member function to call. The callback information includes `Ex_CbTimer` and the timer's address.
- `d` — First argument to the function or receiver of the member function. The caller manages its lifetime.
- `widget` — Valid address of the widget to pass to a callback that takes a widget argument. The timer does not own the widget.
- `obj` — Pointer implicitly convertible to the callback's `B*`. Call `fini()` before releasing the object.

Omitting the object passes the timer itself. Only `ExTimer` and `ExObject` qualify as `B` in this case. A callback taking `ExWidget*` requires a widget argument at compile time. All overloads use `ExCbInfo` for `C`. Both `B` and `C` may be `const`.

Passing `nullptr` explicitly for `widget` or `obj` calls `fini()` to clear the previous schedule and binding. Calls to `start()` have no effect until reinitialization. Even when the callback receives a widget, [`ExCbInfo::timer()`](ExCallback.md#excbinfo) returns the firing timer. [appdemo part 05](../app/appdemo-05.md) shows a widget and a timer sharing one function.

**Library**

`libec2` / `libex2`

**Description**

Clears the previous schedule and lifetime binding, then stores the new callback with `setup()`. When the timer fires, it creates an `ExCbInfo` whose `data` points to the timer. The caller manages objects used by the callback. Call `start()` separately after initialization.

The [watch](ExWatch.md#init) runs the callback on its thread. Use `exWatchDisp` for widget updates and the watch that owns the I/O handle for communication timeouts and reconnection. Keep counters in the timer’s [user storage](#userdata_of).

**Returns**

No return value.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::start`](ExTimer.md#start) · [Examples](#examples)

## initBound

Configure a timer that stops automatically when its receiver's lifetime ends.

**Synopsis**

```cpp
#include <extk2.h>

template <typename A, typename B, typename C>
void initBound(ExWatch* watch, A* receiver, uint32(A::*method)(B*, C*));

template <typename A, typename B, typename C>
void initBound(ExWatch* watch, const ExWeakLife& life, A* receiver, uint32(A::*method)(B*, C*));
```

**Arguments**

- `watch` — The `ExWatch` that runs the timer. Pass `nullptr` to use the value of `exWatchLast` at setup time. Keep the watch alive as long as the timer references it.
- `receiver` — Object on which to invoke the member function. The caller retains ownership. Omitting the token selects `receiver->lifetime()`.
- `method` — Member function of the receiver. Use `ExTimer` or `const ExTimer` for `B` and `ExCbInfo` for the event information.
- `life` — Token that identifies the receiver's lifetime. A regular object supplies a token from its own `ExLife`.

**Library**

`libec2` / `libex2`

**Description**

Initialize the timer and invalidate the receiver's lifetime on the same event loop that runs the callback. The function cancels the previous schedule and binds to the new lifetime. If `receiver` or `method` is null or the token has expired, it calls `fini()` and returns. Call `start()` to schedule a valid timer. Token expiry cancels pending callbacks and repetitions after the current callback. Subsequent calls to `start()` have no effect until reinitialization.

`initBound()` can allocate memory for the [lifetime token](ExLife.md#weak) and connection node. When scheduling the same timer again, the watch links the timer itself in deadline order without allocating a separate node. If the caller manages the receiver’s lifetime, use [init()](#init) and call [fini()](#fini) before releasing the receiver.

**Returns**

No return value.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [Examples](#examples)

## fini

Cancel the schedule, release the lifetime binding, and clear the timer's reference to the event loop.

**Synopsis**

```cpp
#include <extk2.h>

void fini();
```

**Library**

`libec2` / `libex2`

**Description**

Removes the pending timer and cancels any automatic repetition of the current callback. The receiver and event loop remain alive. The destructor calls this function automatically. Repeated calls are safe. Reinitialize the timer before using `start()` or `tick()` again.

**Returns**

No return value.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::initBound`](ExTimer.md#initbound) · [Examples](#examples)

## start

Schedule a timer with an initial delay and repeat interval.

**Synopsis**

```cpp
#include <extk2.h>

void start(uint32 initial, uint32 repeat = 0U);
```

**Arguments**

- `initial` — Delay in milliseconds before the first callback. With `0`, the timer becomes eligible as soon as the event loop processes timers.
- `repeat` — Repeat interval in milliseconds. The default of `0` schedules a single callback.

**Library**

`libec2` / `libex2`

**Description**

At scheduling time, the timer reads the current monotonic time with `ExGetTickCount()`, rounds it down to a whole millisecond, and adds `initial` to determine the first expiry. Time spent waiting for I/O leaves the delay intact even when `tick()` in an I/O callback still reflects the time before the wait. Rounding may place the expiry less than one millisecond before the requested time. Long-running callbacks can delay actual execution.

If `start(20)` reads 12,345,678 µs, the first expiry is `(12345 + 20) × 1000 = 12365000 µs`. Counting 20 ms from the previous [tick()](#tick) could include time already spent waiting for I/O. The [timer tutorial](../../../extk.api/intro/en/appdemo2-07.md) shows how to schedule repeated callbacks and update the display.

The new schedule replaces any existing one and remains in effect when set from a callback. Scheduling has no effect before initialization or after the timer releases its event loop because the bound lifetime expired. Returning `Ex_Break`, `Ex_Remove`, or `Ex_Halt` from the callback stops automatic repetition for that invocation.

The watch invokes callbacks in scheduling order when timers have the same deadline. Rescheduling a timer for the same deadline places it after the timers already scheduled for that time. The watch builds an intrusive red-black tree using links in each `ExTimer`. Scheduling, canceling, and automatically rescheduling a timer allocate no separate nodes. With n active timers, looking up the earliest deadline takes O(1) time. Insertion and removal each take O(log n) time in the worst case.

On Linux and Windows, the default watch loops run up to 64 due timer callbacks per pass. If any timers are still due, the watch checks I/O without blocking before the next pass.

When the callback of a repeating timer scheduled with `start()` returns `Ex_Continue`, the watch calculates the next deadline by adding the interval to the previous deadline. If the result is at or before the timestamp for the current timer pass, the watch sets the next deadline one microsecond after that timestamp. It skips missed periods. `Ex_Halt` also requests shutdown of the owning watch. See [callback return codes](ExCallback.md#excallbackret) for the meaning of each code.

**Returns**

No return value.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::isActive`](ExTimer.md#isactive) · [Examples](#examples)

## startUs

Specify the first delay and repeat interval in microseconds.

**Synopsis**

```cpp
#include <extk2.h>

bool startUs(uint64 initial, uint64 repeat = 0U);
```

**Arguments**

- `initial` — Delay from the time of scheduling. A zero delay makes the timer due immediately.
- `repeat` — Repeat interval in microseconds. Zero schedules one callback.

**Library**

`libec2` / `libex2`

**Description**

The timer adds `initial` to a fresh `ExGetTickCount()` reading without rounding to
a millisecond. If the reading is 12,345,678 µs, `startUs(125)` sets a deadline of
12,345,803 µs. Both arguments must be less than `2^62` µs.

The watch checks the deadline before invoking the callback. Clock resolution, OS wakeup latency, and other callbacks can delay execution. On Windows, the [watch clock](ExWatch.md#gettick) reports microseconds, but handle waits round up to whole milliseconds.
When the callback returns `Ex_Continue`, the watch skips missed periods while
preserving the original phase as described under [startAt()](#startat).
The same intrusive timer, callback return codes and restart rules apply as for
[start()](#start). Rescheduling allocates no new timer node.

**Returns**

Returns `true` when scheduled. A missing watch or callback, an out-of-range argument, or failure to acquire the watch lock
returns `false` and leaves any previous schedule intact.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::startAt`](ExTimer.md#startat) · [`ExTimer::stop`](ExTimer.md#stop) · [Examples](#examples)

## startAt

Schedule a callback at an absolute monotonic deadline in microseconds.

**Synopsis**

```cpp
#include <extk2.h>

bool startAt(uint64 deadline, uint64 repeat = 0U);
```

**Arguments**

- `deadline` — Absolute timestamp on the `ExGetTickCount()` clock. A past timestamp is due on the next timer pass.
- `repeat` — Repeat interval in microseconds. Zero schedules one callback.

**Library**

`libec2` / `libex2`

**Description**

Pass a timestamp from the same monotonic clock as [tick()](#tick).
For example, `startAt(12345678, 500)` sets the first deadline to 12,345,678 µs.
If the watch processes the callback at 12,346,900 µs, it skips the missed periods and
sets the next deadline to 12,347,178 µs.
The watch uses the timestamp at the start of the timer pass for this calculation.

The deadline must be less than `2^62` µs from now in either direction, accounting for
unsigned wraparound. The repeat interval must also be less than `2^62` µs.
The scheduling, cancellation, and wakeup rules of [startUs()](#startus) apply.

**Returns**

Returns `true` when scheduled. A missing watch or callback, an out-of-range argument, or failure to acquire the watch lock
returns `false` and leaves any previous schedule intact.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::startUs`](ExTimer.md#startus) · [`ExTimer::stop`](ExTimer.md#stop) · [Examples](#examples)

## stop

Cancel a pending timer and stop automatic repetition.

**Synopsis**

```cpp
#include <extk2.h>

void stop();
```

**Library**

`libec2` / `libex2`

**Description**

A callback already running continues to completion. Calling this function inside a callback cancels its next automatic repetition. The configuration and lifetime binding remain in place, so `start()` can reschedule the timer while the receiver is alive. This function is safe to call with no pending timer.

`start()` and `stop()` take the watch lock, so another thread may wait for a callback to finish. Cancel the timer before releasing objects used by the callback. Manage bindings and call `fini()` on the watch thread.

**Returns**

No return value.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [`ExTimer::isActive`](ExTimer.md#isactive) · [Examples](#examples)

## isActive

Check whether the event loop has a pending entry for the timer.

**Synopsis**

```cpp
#include <extk2.h>

bool isActive() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Query the timer from its owning event loop. At expiry, the loop removes the timer before calling the callback. Even a repeating timer therefore reports `false` during the callback unless explicitly rescheduled. Automatic rescheduling occurs after the callback returns.

**Returns**

Returns `true` if the timer is in the event loop's timer set or `false` otherwise.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::operator uint64`](ExTimer.md#operator-uint64) · [Examples](#examples)

## tick

Read the last timestamp recorded by the associated event loop.

**Synopsis**

```cpp
#include <extk2.h>

uint64 tick() const;
```

**Library**

`libec2` / `libex2`

**Description**

Reads the stored value from `watch->getTick()`, which can remain unchanged within one loop iteration as time passes. Call only while attached to a valid `ExWatch`. The `watch` pointer may be null before initialization, after `fini()`, or once the bound receiver's token expires.

**Returns**

The event loop's reference timestamp in microseconds.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::operator uint64`](ExTimer.md#operator-uint64) · [`ExTimer::fini`](ExTimer.md#fini) · [Examples](#examples)

## operator uint64

Read the timer's stored absolute expiry time as an integer.

**Synopsis**

```cpp
#include <extk2.h>

operator uint64 () const;
```

**Library**

`libec2` / `libex2`

**Description**

Returns the `value` set by `start()`, `startUs()`, `startAt()`, or automatic rescheduling. The value is `0` immediately after construction and may retain its last setting after the timer stops or expires. Use `isActive()` to check whether the timer is still scheduled. The watch compares deadlines using the high bit of their `uint64` difference. The order remains valid across counter wraparound as long as the current time and all scheduled deadlines span less than `2^63` microseconds.

**Returns**

The absolute expiry time in microseconds, measured on the same clock as `tick()`.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::tick`](ExTimer.md#tick) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::isActive`](ExTimer.md#isactive) · [Examples](#examples)

## Examples

![The first tick is due after 100 ms. Subsequent 100 ms ticks complete the countdown from 2 to 0.](img/ExTimer.svg)

Run the event loop on the current thread. The timer bound to the widget prints 2, 1, and 0 at 100-millisecond intervals and then stops. In `start(100, 100)`, the first argument sets the initial delay and the second sets the repeat interval. Both values are in milliseconds.

```cpp
#include <extk2.h>
#include <cstdio>

struct Countdown : ExWidget {
    ExTimer timer;
    int remaining = 3;

    uint32 onTick(ExTimer* source, ExCbInfo*) {
        std::printf("%d\n", --remaining);
        if (remaining == 0) {
            source->stop();
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("countdown");
    if (!ExModule::init(&loop, "./countdown")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    Countdown counter;
    counter.init(nullptr, "counter");
    counter.timer.initBound(&loop, &counter, &Countdown::onTick);
    counter.timer.start(100, 100);
    const int result = ExMainLoop();
    counter.destroy();
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

The program prints `2`, `1`, and `0` in order. The last callback calls `stop()` to cancel the next repeat. Calling `destroy()` on the receiver earlier also stops the timer bound by `initBound()`.

This program calls `ExQuitMainLoop()` to exit its own event loop. In a running GUI, bind the timer to the existing watch and call only `stop()` when the countdown ends.

In a running GUI, initialize the following widget and call `begin()` to toggle visibility every 500 ms. Use `pause()` and `resume()` to suspend and restart it. The tenth callback returns `Ex_Remove` to end the sequence.

```cpp
#include <extk2.h>

struct Blinker : ExWidget {
    ExTimer timer;
    int remaining = 0;
    uint32 onTimer(ExTimer*, ExCbInfo*) {
        setVisible(!isFlagVisible());
        return --remaining > 0 ? Ex_Continue : Ex_Remove;
    }
    void begin() {
        remaining = 10;
        timer.initBound(exWatchDisp, this, &Blinker::onTimer);
        resume();
    }
    void pause() { timer.stop(); }
    void resume() { if (remaining > 0) timer.start(500, 500); }
};
```

[Build and run this example](README.md#run-standalone-examples) · [connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [Back to top](#extimer-class) · [API index](README.md)
