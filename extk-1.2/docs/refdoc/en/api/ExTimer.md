# ExTimer API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExTimer.md)

Schedule a one-shot or repeating callback on an event loop.

[libex2/extimer.h](../../../../libex2/extimer.h) · [libex2/extimer.cpp](../../../../libex2/extimer.cpp)

[`ExTimer`](#extimer) · [`setup`](#setup) · [`init`](#init) · [`initBound`](#initbound) · [`fini`](#fini) · [`start`](#start) · [`stop`](#stop) · [`isActive`](#isactive) · [`tick`](#tick) · [`operator uint64`](#operator-uint64)

## ExTimer

Construct a timer with no pending expiry or callback.

**Synopsis**

```cpp
#include <ex.h>

explicit ExTimer() noexcept;
```

**Library**

`libex2`

**Description**

The event loop and lifetime binding use the timer's address, so the timer cannot be copied or moved. Configure a callback with `init()`, `initBound()`, or `setup()`, then schedule the timer with `start()`. The destructor calls `fini()`.

**Returns**

None.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::fini`](ExTimer.md#fini) · [Examples](#examples)

## setup

Configure the timer with an existing `ExCallback` and event loop.

**Synopsis**

```cpp
#include <ex.h>

void setup(ExWatch* watch, const ExCallback& callback, const void* object = nullptr);
```

**Arguments**

- `watch` — The `ExWatch` that runs the timer. Pass `nullptr` to use the value of `exWatchLast` at setup time. Keep the watch alive as long as the timer references it.
- `callback` — Valid callback to copy and store. The caller manages the lifetime of objects the callback references.
- `object` — Address of the object to pass to the callback. Pass `nullptr` to supply the timer's own address. Ownership stays with the caller.

**Library**

`libex2`

**Description**

Calls `fini()` to clear the previous schedule and lifetime binding, then stores the new settings. The caller must track the receiver's lifetime. Call `start()` after setup to schedule the timer.

**Returns**

None.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [Examples](#examples)

## init

Set a function or member function as the timer callback.

**Synopsis**

```cpp
#include <ex.h>

void init(ExWatch* watch, uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, const ExWidget* widget);

void init(ExWatch* watch, uint32(*f)(void*, ExTimer*, ExCbInfo*), void* d);

template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d, B* obj = nullptr);

template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*), B* obj = nullptr);
```

**Arguments**

- `watch` — The `ExWatch` that runs the timer. Pass `nullptr` to use the value of `exWatchLast` at setup time. Keep the watch alive as long as the timer references it.
- `f` — Function or member function to call. The callback information includes `Ex_CbTimer` and the timer's address.
- `d` — First argument to the function or receiver of the member function. The caller manages its lifetime.
- `widget` — Valid address of the widget to pass to a callback that takes a widget argument. The timer does not own the widget.
- `obj` — Object to pass to the callback as a `B*`. If omitted or set to `nullptr`, the callback receives the timer's own address. Choose a compatible type.

**Library**

`libex2`

**Description**

Clears the previous schedule and lifetime binding, then stores the new callback with `setup()`. When the timer fires, it creates an `ExCbInfo` whose `data` points to the timer. The caller manages objects used by the callback. Call `start()` separately after initialization.

Each timer provides 32 bytes of user storage. `u64[4]`, `u32[8]`, and `ptr[4]` share the same memory. Callbacks run on the [watch](ExWatch.md#init) thread. Bind timers that update widgets to the GUI watch.

**Returns**

None.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::start`](ExTimer.md#start) · [Examples](#examples)

## initBound

Configure a timer that stops automatically when its receiver's lifetime ends.

**Synopsis**

```cpp
#include <ex.h>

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

`libex2`

**Description**

Initialize the timer and invalidate the receiver's lifetime on the same event loop that runs the callback. The function cancels the previous schedule and binds to the new lifetime. If `receiver` or `method` is null or the token has expired, it calls `fini()` and returns. Call `start()` to schedule a valid timer. Token expiry cancels pending callbacks and repetitions after the current callback. Subsequent calls to `start()` have no effect until reinitialization.

**Returns**

None.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [Examples](#examples)

## fini

Cancel the schedule, release the lifetime binding, and clear the timer's reference to the event loop.

**Synopsis**

```cpp
#include <ex.h>

void fini();
```

**Library**

`libex2`

**Description**

Removes the pending timer and cancels any automatic repetition of the current callback. The receiver and event loop remain alive. The destructor calls this function automatically. Repeated calls are safe. Reinitialize the timer before using `start()` or `tick()` again.

**Returns**

None.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::initBound`](ExTimer.md#initbound) · [Examples](#examples)

## start

Schedule a timer with an initial delay and repeat interval.

**Synopsis**

```cpp
#include <ex.h>

void start(uint32 initial, uint32 repeat = 0U);
```

**Arguments**

- `initial` — Delay in milliseconds before the first callback. With `0`, the timer becomes eligible as soon as the event loop processes timers.
- `repeat` — Repeat interval in milliseconds. The default of `0` schedules a single callback.

**Library**

`libex2`

**Description**

At scheduling time, the timer reads the current monotonic time with `ExGetTickCount()`, rounds it down to a whole millisecond, and adds `initial` to determine the first expiry. Time spent waiting for I/O leaves the delay intact even when `tick()` in an I/O callback still reflects the time before the wait. Rounding may place the expiry less than one millisecond before the requested time. Long-running callbacks can delay actual execution.

If `start(20)` reads 12,345,678 µs, the first expiry is `(12345 + 20) × 1000 = 12365000 µs`. Counting 20 ms from the previous [tick()](#tick) could include time already spent waiting for I/O. See the [timer tutorial (Korean)](../../../extk.api/intro/appdemo2-07.md) for periodic updates.

The new schedule replaces any existing one and remains in effect when set from a callback. Scheduling has no effect before initialization or after the timer releases its event loop because the bound lifetime expired. Returning `Ex_Break`, `Ex_Remove`, or `Ex_Halt` from the callback stops automatic repetition for that invocation.

Return `Ex_Continue` to keep the configured interval. If the next expiry is already past, the watch reschedules it one microsecond after its cached time instead of replaying every missed interval. `Ex_Halt` also requests shutdown of the owning watch. See [callback return codes](ExCallback.md#excallbackret).

**Returns**

None.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::isActive`](ExTimer.md#isactive) · [Examples](#examples)

## stop

Cancel a pending timer and stop automatic repetition.

**Synopsis**

```cpp
#include <ex.h>

void stop();
```

**Library**

`libex2`

**Description**

A callback already running continues to completion. Calling this function inside a callback cancels its next automatic repetition. The configuration and lifetime binding remain in place, so `start()` can reschedule the timer while the receiver is alive. This function is safe to call with no pending timer.

`start()` and `stop()` take the watch lock, so another thread may wait for a callback to finish. Cancel the timer before releasing objects used by the callback. Manage bindings and call `fini()` on the watch thread.

**Returns**

None.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [`ExTimer::isActive`](ExTimer.md#isactive) · [Examples](#examples)

## isActive

Check whether the event loop has a pending entry for the timer.

**Synopsis**

```cpp
#include <ex.h>

bool isActive() const noexcept;
```

**Library**

`libex2`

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
#include <ex.h>

uint64 tick() const;
```

**Library**

`libex2`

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
#include <ex.h>

operator uint64 () const;
```

**Library**

`libex2`

**Description**

Returns the `value` set by `start()` or by automatic rescheduling. The value is `0` immediately after construction and may retain its last setting after the timer stops or expires. Use `isActive()` to check whether the timer is still scheduled.

**Returns**

The absolute expiry time in microseconds, measured on the same clock as `tick()`.

**Classification**

Timers. Operations bound to a receiver run on the associated watch's event loop.

**See also**

[`ExTimer::tick`](ExTimer.md#tick) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::isActive`](ExTimer.md#isactive) · [Examples](#examples)

## Examples

![The first tick is due after 100 ms. Subsequent 100 ms ticks complete the countdown from 2 to 0.](img/ExTimer.svg)

Run the event loop on the current thread and count down three ticks with a timer bound to a widget. In `start(100, 100)`, the first argument sets the initial delay and the second sets the repeat interval. Both values are in milliseconds.

```cpp
#include <ex.h>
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
    ExInitProcess(&loop, "./countdown");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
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
    ExFiniProcess();
    return result;
}
```

The program prints `2`, `1`, and `0` in order. The last callback calls `stop()` to cancel the next repeat. Calling `destroy()` on the receiver earlier also stops the timer bound by `initBound()`.

This program calls `ExQuitMainLoop()` to exit its own event loop. In a running GUI, bind the timer to the existing watch and call only `stop()` when the countdown ends.

In a running GUI, initialize the following widget and call `begin()` to toggle visibility every 500 ms. Use `pause()` and `resume()` to suspend and restart it. The tenth callback returns `Ex_Remove` to end the sequence.

```cpp
#include <ex.h>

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

[Build and run this example](README.md#run-standalone-examples) · [connection.cpp](../../../../libextk/tests/connection.cpp) · [Back to top](#extimer-api) · [API index](README.md)
