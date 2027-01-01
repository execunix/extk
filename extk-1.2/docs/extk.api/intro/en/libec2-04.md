# [libec2-04] Connecting worker threads with ExTimer and ExEvCnt

[한국어](../libec2-04.md)

[All articles](README.md) · Article 04 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=4) · [Blog (Korean)](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) · [Previous article](libec2-03.md) · [Next article](appcore-01.md)

## Overview

The main thread sends 1, 2, and 3 at 100 ms intervals. A worker thread prints their squares, 1, 4, and 9. The main thread continues running and checks the count each time it receives a completion signal.

We'll examine the timers, signals, and locks that make this possible, then run the complete example. See [libec2-03](libec2-03.md) for the loop that invokes the callbacks.

**Key points**

- An `ExTimer` callback runs on the thread of the watch passed to `init()`. Registering a timer with `initBound()` cancels the timer when the receiver's lifetime ends.
- Other threads use `enter()` and `leave()` to protect shared data. They can wake a waiting watch with `ExEvCnt::signal()`, `post()`, or `wakeup()`.
- Two watches can deadlock if each waits for the other's lock. Make cross-watch calls to `enter()` in one direction only.

**Contents**

1. [Scheduling timers with ExTimer](#1-scheduling-timers-with-extimer)
2. [Timers and receiver lifetimes](#2-timers-and-receiver-lifetimes)
3. [ExEvCnt, ExMutex, and ExAutoLock](#3-exevcnt-exmutex-and-exautolock)
4. [Sending work to another watch](#4-sending-work-to-another-watch)
5. [Avoiding deadlocks](#5-avoiding-deadlocks)
6. [A worker thread example](#6-a-worker-thread-example)
7. [ExThread](#7-exthread)

## 1. Scheduling timers with ExTimer

`ExTimer` runs in the event loop of the specified watch. You can declare a timer as a local variable if it stays alive for as long as needed. Timers cannot be copied or moved. Clean up the timer before the watch.

| API | Description |
| --- | --- |
| `init(watch, f, data)` | Registers a function callback with the signature `uint32 f(void*, ExTimer*, ExCbInfo*)`. |
| `init(watch, obj, &Class::method [, object])` | Registers a member function as the callback. |
| `initBound(watch, receiver, &Class::method)` | Cancels the timer when the receiver's lifetime ends. The member function receives `ExTimer*` and `ExCbInfo*`. |
| `initBound(watch, life, receiver, &Class::method)` | Cancels the timer when the separate lifetime token expires. The receiver must live at least that long. |
| `start(initial, repeat = 0)` | Sets the initial delay and repeat interval in milliseconds. If `repeat` is 0, the timer fires once. |
| `startUs(initial, repeat = 0)` | Schedules a relative delay and optional period in µs. |
| `startAt(deadline, repeat = 0)` | Schedules an absolute deadline on the `ExGetTickCount()` clock and an optional period, both in µs. |
| `isActive()` | Checks whether the timer is scheduled. The loop removes the timer from the queue before calling the callback. |
| `stop()` / `fini()` | Cancel the current schedule and repeats. The latter also detaches the timer from the watch and the lifetime token. |
| `tick()` | Returns the last tick recorded by the watch (µs). |
| `object`, `u64[4]` / `u32[8]` / `ptr[4]` | Associated object and 32 bytes of user data |

If `watch` is `nullptr`, the timer uses `exWatchLast`. To calculate the first expiration time, `start()` rounds `ExGetTickCount()` down to whole milliseconds and adds `initial`. Calling `stop()` or returning `Ex_Remove` or `Ex_Break` from the callback stops automatic repeats. Calling `start()` in the callback replaces the schedule. For receivers registered with `initBound()`, run the callback and destroy the receiver on the same watch.

`startUs()` and `startAt()` return `false` if the timer is uninitialized, the receiver connection is missing, or the request is out of range. A rejected request preserves the existing schedule. Keep the period and the distance from now below 2⁶² µs.

When a repeating timer is late by at least one period, the [next deadline](../../../../libex2/excu/extimer.cpp) depends on the scheduling method. `startUs()` and `startAt()` skip missed periods and retain the original phase. With `start()`, the next deadline falls 1 µs after the watch checked for expired timers. The operating system and other callbacks affect the actual dispatch time.

### Running a timer on another watch

The timer runs on the watch passed to `init()`. `start()` locks that watch and inserts the timer. If another thread adds a timer that expires before all others, the call wakes the watch. Expiration is relative to the time of the call, so an old `getTick()` value from the loop does not affect the schedule.

In the [worker thread example](#6-a-worker-thread-example), a timer on the Main Watch sends jobs to the worker, which processes them when signaled.
For an example of registering a timer only when a device is present, see [The Linux watchdog in appdemo](appdemo-02.md#31-linux-watchdog-refresh-timer).

## 2. Timers and receiver lifetimes

If an object may be destroyed before its timer, give the object an `ExLife` member and pass its lifetime token to `initBound()`. This example calls `onTick()` every 20 ms and destroys the receiver after 110 ms. The call count then stops increasing.

```cpp
#include <excu2.h>
#include <cassert>
#include <memory>

struct Meter {
    ExLife life;
    static int calls;
    uint32 onTick(ExTimer*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
};
int Meter::calls = 0;

static ExWatch gMain("Main");
static std::unique_ptr<Meter> gMeter;

int main(int argc, char* argv[]) {
    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 1;
    if (!gMain.init(16U, 0U)) {
        ExModule::fini();
        return 2;
    }
    gMain.enter();
    gMeter = std::make_unique<Meter>();

    ExTimer repeat, remove, stop;
    repeat.initBound(&gMain, gMeter->life.weak(), gMeter.get(), &Meter::onTick);
    repeat.start(20U, 20U);
    remove.init(&gMain, [](void*, ExTimer*, ExCbInfo*) -> uint32 {
        assert(Meter::calls > 0);
        Meter::calls = 0;
        gMeter.reset();                       // Destroy the receiver first
        return Ex_Continue;
    }, nullptr);
    remove.start(110U);
    stop.init(&gMain, [](void*, ExTimer*, ExCbInfo*) -> uint32 {
        gMain.setHalt();
        return Ex_Continue;
    }, nullptr);
    stop.start(250U);

    gMain.process();
    assert(Meter::calls == 0);                // No calls after destruction

    repeat.fini();
    remove.fini();
    stop.fini();
    gMain.leave();
    gMain.fini();
    ExModule::fini();
}
```

Receivers with a `lifetime()` method, such as widgets, need no separate token. For an example, see [Widget and timer lifetimes](libex2-01.md#8-scheduling-timers-with-extimer).

## 3. ExEvCnt, ExMutex, and ExAutoLock

[`exthread.h`](../../../../libex2/excu/exthread.h) declares all three classes alongside `ExThread`. [`exthread.cpp`](../../../../libex2/excu/exthread.cpp) implements the platform-specific operations. `ExEvCnt` counts signals between threads. [ExEvent](../../../../libex2/exux/excore.h) in `libexux` identifies widget events such as `Click` and `Change`.

| Classes | API | Description |
| --- | --- | --- |
| `ExEvCnt` | `init()`, `signal()`, `setEvent(n)`, `getEvent(&count)`, `reset()`, `isSignaled()`, `fini()` | Uses eventfd on Linux or a manual-reset event and a counter on Windows. Register the event with `ioAdd`. |
| `ExMutex` | `lock()`, `trylock()`, `unlock()`, `isowner()` | Recursive mutex |
| `ExAutoLock` | Constructor / destructor | Scope-based locking. The lock guard cannot be copied. |

`signal()` adds one to the counter, and `setEvent(n)` adds `n`. `getEvent(&count)` reads the accumulated count as a `uint64` and clears it. `reset()` discards the count. When there is no signal, a read can block on Linux and returns immediately on Windows. The [worker thread example](#6-a-worker-thread-example) pairs a signal with a separate job queue.

`isowner()` reports whether the current thread holds the mutex. Acquire the lock before accessing shared data. `ExAutoLock` acquires the mutex once and releases it once when the guard leaves scope.

```cpp
#include <excu2.h>

void increment(ExMutex& sharedMutex, uint32& value) {
    ExAutoLock lock(sharedMutex);
    ++value;
}
```

## 4. Sending work to another watch

### Protecting data with enter and leave

In the [worker thread example](#6-a-worker-thread-example), the Main Watch calls `Worker::post()` to add a value to the worker's queue.
[`enter()` and `leave()`](../../../../libex2/excu/exwatch.h) lock and unlock the watch mutex.
Worker inherits from `ExWatch` and can access its own `mutex` directly, so this function uses [`ExAutoLock`](../../../../libex2/excu/exthread.h) to limit the scope of the lock.

![The Main Watch locks the worker's mutex and adds a job. It leaves the block, releases the lock, and calls evJob.signal().](img/libec2-04-01-queue-lock.svg)

After `jobs.push_back(j)` completes, `ExAutoLock` releases the worker's mutex as execution leaves the inner block.
The caller then calls `evJob.signal()`. When the worker wakes to check the queue, the caller has already released the lock.
Only the worker's mutex is released. The Main Watch keeps its own lock while it runs the timer callback.

### Waking a watch

| Method | When to use it |
| --- | --- |
| `ExEvCnt::signal()` + `ioAdd` | Run a specific callback when an event occurs. |
| `watch.post(callback, payload)` | Pass a callback and a data pointer to the watch for execution. |
| `watch.wakeup()` | Wake the waiting loop without registering a separate callback. |
| `setHalt()` | End the watch's event loop. |

Multiple calls to `signal()` can coalesce into a single callback. On the receiving side, declare `uint64 count = 0;` and call `getEvent(&count)` to read the accumulated count. If you maintain a separate job queue, use `reset()` to clear the signal. On Linux, `reset()` can block if no signal has arrived.

### Submitting work with post

Use `post()` to send work to another watch without implementing your own locks or queue. The watch receives only the **addresses** of the callback and data, so both must remain valid until processing finishes. The call returns `false` if the queue is full or the watch is shutting down.

```cpp
#include <excu2.h>
#include <cstdio>

static ExWatch gMain("Main");
static ExWatch gWorker("Worker");
static int gValues[] = {1, 2, 3};              // Keep alive until processing finishes

static uint32 onSquare(void*, ExWatch*, const int* value) {
    std::printf("[worker] %d -> %d\n", *value, *value * *value);
    if (value == &gValues[2]) gMain.setHalt();
    return Ex_Continue;
}

int main(int argc, char* argv[]) {
    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 1;
    ExCallback square(&onSquare, static_cast<void*>(nullptr));
    bool ok = gMain.init(16U, 0U) && gWorker.init(16U);

    for (int& value : gValues) {
        if (!ok) break;
        ok = gWorker.post(square, &value);
    }
    if (ok) {
        gMain.enter();
        gMain.process();
        gMain.leave();
    }

    gWorker.fini();                            // Request shutdown and join while square is alive
    gMain.fini();
    ExModule::fini();
    return ok ? 0 : 1;
}
```

The worker thread prints 1, 4, and 9 in order. The last job stops the main thread's event loop.
If a call to `post()` fails, the program skips the wait for the last job's termination signal. Previously queued jobs may still be using `square`, so `main()` returns only after `gWorker.fini()` has waited for the worker thread to exit.

## 5. Avoiding deadlocks

If a callback on watch A calls `B.enter()` while a callback on watch B calls `A.enter()`, the two threads deadlock. Follow these rules to prevent deadlocks.

- Call `enter()` between watches in **one direction only**, for example from the main thread to the worker thread.
- Send notifications in the opposite direction with `ExEvCnt` or `post()`. Let the receiver handle them in its own callback.
- [`ExMutex::lock()`](../../../../libex2/excu/exthread.cpp) waits until the other thread releases the lock. Use `trylock()` to attempt to acquire the lock without waiting.

## 6. A worker thread example

The main thread uses a timer registered with the **Main Watch** to send a job every 100 ms. When the worker thread receives the `evJob` signal, it processes queued jobs and signals completion with `evDone`. The example defines its own `Worker::post()` to store job values directly. This method is distinct from [`ExWatch::post()` discussed earlier](#submitting-work-with-post).

![Main queues a job and signals evJob. The worker computes the square and signals evDone. Main exits when the completion count reaches at least three.](img/libec2-04-02-worker.svg)

```cpp
#include <excu2.h>
#include <deque>
#include <cstdio>

static ExWatch gMain("Main");
static ExEvCnt evDone;                           // Worker → Main notification

// Worker thread with a job queue and a "work available" event
class Worker : public ExWatch {
public:
    ExEvCnt evJob;                               // Main → Worker notification
    std::deque<int> jobs;                        // Protected by the worker's mutex
    int done = 0;                                // Protected by the worker's mutex
    Worker() noexcept : ExWatch("Worker") {}
    bool init() {
        hookStartup = ExHookProc(this, &Worker::startup);
        return ExWatch::init(16UL);              // Start a new thread with a 1 MiB stack
    }
    uint32 startup(uint32) {                     // Runs on the worker thread
        if (!ioAdd(job, evJob)) {
            gMain.setHalt();                     // Tell Main to stop waiting for completion
            setHalt();
        }
        return 0U;
    }
    ExCallback job{this, &Worker::onJob};
    uint32 onJob(ExWatch*, const epoll_event*) {                 // Worker thread, mutex held
        evJob.reset();
        while (!jobs.empty()) {
            int j = jobs.front(); jobs.pop_front();
            printf("[worker] job %d -> %d\n", j, j * j);
            done++;
        }
        if (!evDone.signal()) gMain.setHalt();
        return Ex_Continue;
    }
    void post(int j) {                           // Called from another thread
        {
            ExAutoLock lock(mutex);              // Lock the worker's queue
            jobs.push_back(j);
        }
        if (!evJob.signal()) gMain.setHalt();
    }
};
static Worker gWorker;

static uint32 onDone(void*, ExWatch*, const epoll_event*) { // Main thread
    evDone.reset();
    gWorker.enter();                             // Call enter only from Main to Worker
    const int n = gWorker.done;
    gWorker.leave();
    printf("[main] done=%d\n", n);
    if (n >= 3) {
        gMain.setHalt();                         // Stop the main loop
    }
    return Ex_Continue;
}

int main(int argc, char* argv[]) {
    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 1;
    ExCallback doneHandler(&onDone, static_cast<void*>(nullptr));
    if (gMain.init(16U, 0U) && evDone.init() && gWorker.evJob.init()) {
        gMain.enter();
        if (gMain.ioAdd(doneHandler, evDone) && gWorker.init()) {
            static ExTimer tPost;
            tPost.init(&gMain, [](void*, ExTimer* t, ExCbInfo*) -> uint32 {
                gWorker.post(static_cast<int>(++t->u32[0]));
                return (t->u32[0] >= 3U) ? Ex_Remove : Ex_Continue;
            }, nullptr);
            tPost.start(100U, 100U);
            gMain.process();
            tPost.fini();
        }
        gMain.leave();
    }
    gWorker.fini();                              // Worker halt + join
    gMain.fini();
    evDone.fini();
    gWorker.evJob.fini();
    ExModule::fini();
    if (gWorker.done != 3) return 1;
    printf("[main] exit\n");
    return 0;
}
```

On x86-64 Linux, save the example as `/tmp/worker.cpp` and run these commands from `extk-1.2/`.

```sh
make -j"$(nproc)" libec2
g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2/excu /tmp/worker.cpp \
    out/dbg/libec2_linux_x64.a -pthread -o /tmp/worker
/tmp/worker
```

The following output omits the library's debug logs. The completion count may increase by more than one if the worker processes several jobs at once.

```text
[worker] job 1 -> 1
[main] done=1
[worker] job 2 -> 4
[main] done=2
[worker] job 3 -> 9
[main] done=3
[main] exit
```

> - `ExModule::init()` registers the main thread in the `Borrowed` state. Call `leave()` and then `fini()`. You can leave `tid` and `hThread` unchanged.
> - Once the termination flag is set, only the watch's owner thread can remove a registration with [`ioDel()`](../../../../libex2/excu/exwatch.h). The example closes the events after `fini()` has cleared both watches' registrations.
> - The output was verified on Linux. Windows uses the same public API and handles waits on HANDLEs in [`exwatch_w32.cpp`](../../../../libex2/excu/exwatch_w32.cpp).
> - Create `evJob` **before** starting the worker thread so a signal from an early call to `post()` survives until the worker starts.

## 7. ExThread

The base class of `ExWatch` can also serve as a regular thread. It provides `create(proc, stacksize, joinable)`, `join(wait)`, `id()`, and `ExThread::self()`. `ExMutex` provides `lock()`, `unlock()`, and `trylock()`.

## Wrapping up

In the example, `Worker::post()` queues a job, releases the lock, and wakes the worker thread with `evJob`. After draining the queue, the worker signals completion to the Main Watch with `evDone`. The same sequence handles requests and completions on Windows and Linux.

This concludes the libec2 series. In the next article, we use the [appcore](appcore-01.md) console app to test the communication features of `libec2`. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/libex2/excu/extimer.h`, `extimer.cpp`, `exthread.h`, `exthread.cpp`)
- [ExTimer reference](../../../refdoc/en/api/ExTimer.md) · [ExEvCnt reference](../../../refdoc/en/api/ExEvCnt.md)
- [[libec2-03] The ExWatch event loop and platform-specific waits](libec2-03.md)
- License: MPL-2.0
