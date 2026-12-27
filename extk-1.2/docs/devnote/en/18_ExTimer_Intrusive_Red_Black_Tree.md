# How ExTimer schedules callbacks and why it uses an intrusive red-black tree

[한국어](../18_ExTimer_Intrusive_Red_Black_Tree.md)

[Development notes](README.md) · [ExTimer API](../../refdoc/en/api/ExTimer.md) · [ExWatch API](../../refdoc/en/api/ExWatch.md) · [Previous · Note 17](17_Embedded_GUI_Toolkit_Comparison.md) · [Measurement Code](../../../appdemo/tests/watch_bench.cpp) · [Measurement log](../timer/results.csv)

2026-12-27 · Performance measured on x86-64 Linux under WSL 2, with the timer queue changes applied to `8f6c6bb`.

We scheduled 512 timers to expire together every 10 ms. With the original circular list, invoking a callback and scheduling the next interval took 10.2 ns. Adding a single timer due 4,000 seconds after the first expiry raised that cost to 1,207.8 ns. Although the extra timer never expired during the benchmark, it changed where each repeating timer had to reenter the list.

**Design conclusions** — Each `ExTimer` holds its own tree links, and each watch tracks the earliest and latest deadlines. Insertion and removal take O(log n) time in the worst case. Looking up the next deadline takes O(1). The new implementation measured 23.7 ns and 71.1 ns in the two cases above. Appending timers with identical deadlines costs more, but one distant deadline no longer forces each insertion to scan a long list.

---
## 1. Design history

| Date and revision | Scheduling and invocation | Issue addressed in the next design |
| --- | --- | --- |
| 2026-10-21 · `d13df2b` | A `std::multiset` stored timer pointers. Before comparing two deadlines, `TickCompare` subtracted the watch’s `tickCount` from each. | Reinserting a timer allocated a new container node. |
| 2026-12-25 · `595c5b0` | [ExGate unified callback dispatch](16_ExGate_Design.md#210-extimer-internal-cleanup). `Invocation` tracked stops, restarts, and destruction during a callback. The expiry queue still used `multiset`. | Cancellation required finding the range for a deadline and searching it for the matching timer pointer. |
| 2026-12-26 · `a4417c7` | Each `ExTimer` gained links to the next and previous nodes in a circular doubly linked list. Deadlines were compared directly. The default loop processed up to 64 events per iteration. | Insertion at either end and removal of a known node took O(1), but insertion in the middle could take O(n). |
| 2026-12-27 · Based on `8f6c6bb` | An [intrusive red-black tree](../../../libex2/exwatch.h#L107-L127) stores scheduled timers. Sorting, expiry checks, and periodic rescheduling all use the same timestamp comparison. | Middle insertion has a bounded cost and needs no separate node allocation. Rebalancing adds work and the objects are larger. |

An intrusive queue stores its links in the timer itself. Both the circular list and the new tree do this. Only the data structure used to find timers changed. The [gate that manages receiver lifetime and invocation](../../../libex2/exlink.cpp#L209-L225) stays the same.

---
## 2. How timers invoke callbacks

### 2.1. Initial and periodic scheduling

[Countdown Example](../../refdoc/en/api/ExTimer.md#examples) connects callbacks to `initBound(&loop, &counter, &Countdown::onTick)` and calls `start(100, 100)`. Outputs `2`, `1`, and `0` every 100 ms. On the last call, cancel the auto-repeat with `stop()` and exit the main loop.

[appdemo2's input playback](../../../appdemo2/src/inputrecording.cpp#L186-L243) calls `start()` with the remaining time until the next input. If the queue is full, retry `start(1U)` in callback. When [apptetris, drop treatment](../../../apptetris/src/gameview.cpp#L185-L207) enters callback, it checks that `isActive()` is false and schedules the next drop at the current game speed.

![timer Initialization and the order in which you decide to restart, stop, and auto-repeat directly after expiration from the first timer entry](img/18-01-timer-dispatch.svg)

[Figure 18-01 · View original](img/18-01-timer-dispatch.svg)

| Call | Watch and Timer. |
| --- | --- |
| `init()` · `setup()` | Select the watch and callback target. The caller manages the sender and receiver lifetimes. |
| `initBound()` | Bind the callback to the receiver’s lifetime. When that lifetime ends, [cancel the timer and disconnect the callback](../../../libex2/extimer.cpp#L315-L341). |
| `start(50)` | Cancel any existing deadline. Round the monotonic time down to whole milliseconds and schedule a single expiry 50 ms later. |
| `start(50, 10)` | Wait 50 ms initially and repeat every 10 ms. Each automatic repeat adds the period to the previous deadline. |
| `stop()` · `fini()` | `stop()` cancels the pending deadline and prevents an active callback from rescheduling automatically. The connection remains active. `fini()` also disconnects it. |

[`start()`](../../../libex2/extimer.cpp#L354-L369) reads the clock again even when the watch has just returned from waiting for I/O. A stale `tickCount` could subtract time already spent waiting from the initial delay. Delay and period arguments use milliseconds. Internal deadlines and periods use microseconds.

### 2.2. Changing the schedule inside a callback

[`TimerSet::invoke()`](../../../libex2/extimer.cpp#L238-L274) takes only one expired timer and turns it into inactive, then calls it `ExGate::dispatch()`. If no caller is specified, the timer passes itself. If you specify widget as the caller, you can see the timer that expired this time in `Ex_CbTimer`'s `info->timer()`.

| What happened in callback? | Processing after returning |
| --- | --- |
| Reserve again with `start()` | Keep a new timer entry. Auto-repeat of previous calls is canceled. |
| `stop()`, receiver lifetime expires or timer expires | The previous call does not schedule the next cycle. Do not access the expired timer again. |
| Return to `Ex_Break` or `Ex_Remove` | Stop this auto-repeat. The callback connection remains, so you can start again. |
| Return `Ex_Continue` | A periodic timer automatically repeats if the current invocation is still valid. If the next expiry would fall at or before the current reference time, move it to 1 µs after that time. |
| Return to `Ex_Halt` | Request an end to that watch and end timer processing. |

[`Invocation`](../../../libex2/extimer.cpp#L9-L28) tracks running calls on the stack. Callback can also remove another timer or enter a nested modal loop, so it re-reads the earliest timer entry each time it returns. When the first callback finishes modal processing, any scheduled timers that have not yet been called remain in the queue.

[Default Loop](../../../libex2/exwatch.cpp#L626-L641) and [GUI thread modal loop](../../../libex2/exwatch.cpp#L802-L818) call up to 64 timer callbacks at a time. This limit is set separately from the capacity of [Communication between watch queues](../../refdoc/en/api/ExWatch.md#post). The GUI will update and clean the screen, then re-read the forging time to find the wait time with [`waitAt()`](../../../libex2/extimer.cpp#L226-L236). If you have an expired timer entry, check the input and output with zero, and if you have no scheduled timers or more than 60 seconds left, put 60 seconds at the standby limit.

In both demos, `WndMain` keeps the animation timer and `WatchApp` passes it to `init()` to run the expiry callback in MainThread. The path for GUI Thread to update the screen with a value can be checked in [The diagram of the development note 11](11_Window_Message_Thread_Design.md#51-recommended-structures).

---
## 3. Reducing the cost of insertion in the middle

### 3.1. How one distant deadline changes the search

Set the period of B expiring at 0 ms to 30 ms, and assume that A is already scheduled at the same 30 ms. If there is a 1,000 ms timer entry, then B will enter between A and the last timer entry.

![Conventional roll circuits from 10 ms to A and tree inserts B by 22 ms, A, 1000 ms](img/18-02-timer-queue.svg)

[Figure 18-02 · View original](img/18-02-timer-queue.svg)

The differences from the two ends of the circular list were 20 ms and 970 ms, so the search began at the front. Hundreds of entries can fall in even a short interval. Repeating this search while reinserting a batch of n timers with the same period takes O(n²) in the worst case.

In the picture tree, first go to the right at square 22. A and expiry time are the same, go back to the right and put B on the left, because it is less than 1,000. If you go to the right at the same value as [When inserting](../../../libex2/extimer.cpp#L76-L129), it is placed behind the existing equivalent node. After the rotation, the same value can also come to the left, but it doesn't change the fact that A comes before B in the mid-range circuit.

### 3.2. Why the tree caches both endpoints

- Find the middle insertion position in `root`. `head` points to the first expiration time, and `tail` points to the node with the last expiration time. When a new deadline enters both ends, it skips the navigation from the root. Color changes and rotations still have the worst O(log n).
- [`ExTimer`](../../../libex2/extimer.h#L19-L36) keeps a distinction between the pointer of the parents and their two children, unregistered, red, and black. Root is active without parents.
- When [Delete](../../../libex2/extimer.cpp#L168-L211) has two children, it moves the next node in the order of lieutenants. Keeps the deadlines and callbacks of each object intact. If the number of black nodes per path changes by removing the black node, it will be aligned with [Color change and rotation](../../../libex2/extimer.cpp#L132-L166).
- [When your new timer entry comes in front of you](../../../libex2/extimer.cpp#L213-L224) Wakes the waiting watch. On Linux, if your watch's own thread registers, it will check the deadline again just before waiting, thus omitting the wake.

### 3.3. Preserving order across counter wraparound

[`exTimerBefore(a, b)`](../../../libex2/extimer.cpp#L30-L37) calculates `a - b` with `uint64` and determines that a is first if the top bit is 1. Subtract the two values by a sign, and the subtraction itself can overflow. Checking the bit of difference does not rely on converting signed integers outside of the range in C++17.

| To be judged | How to compare |
| --- | --- |
| Location of new timer entry | Compare new and existing expiry times directly. I have not read `tickCount`. |
| Whether to page this time | Call if the reference time is no earlier than the first expiration time. |
| Adjusting the next expiry | If the reference time is at or after the next deadline, reschedule for 1 µs after the reference time. |

For example, with `a = UINT64_MAX - 9` and `b = 10`, a precedes b by 20 µs. Equal times give a difference of 0, so neither comes first.

This comparison is valid when the current time and all deadlines, unwrapped across the counter boundary, span **less than 2⁶³ µs**. At exactly half the counter range, subtraction gives the same sign bit in both directions. An assertion checks for this case. The maximum delay for `start()` is `UINT32_MAX` ms, or about 49.71 days.

---
## 4. Performance comparison

### 4.1. Operation costs and memory

n is the scheduled timer number and k is the number of scheduled timers with the specified timer and expiration time. The time complexity of a table is based on the queue operations except for watch lock waits and user callback.

| Item | `std::multiset` | Intrusive Round Roll | Intrusive Red-black tree |
| --- | --- | --- | --- |
| First Expiration Time Lookup | O(1) | O(1) | O(1) |
| Insert the front and back | O(log n) | O(1) | Check location O(1), balance recovery including worst O(log n) |
| Middle Insert | O(log n) | The worst o(n) | The worst o(log n) |
| Cancel the specified timer | O(log n + k) | O(1) | The worst o(log n) |
| External Nodes by Reservation | Assign when inserting | None | None |
| `sizeof(ExTimer)` | 152 bytes | 160 bytes | 176 bytes |
| `sizeof(ExWatch)` | 448 bytes | 656 bytes | 672 bytes |

On the host described below, we separately measured 32,000 insertion/stop pairs in the middle of the queue. `multiset` allocated and freed memory 32,000 times, requesting 1,280,000 bytes in total. Both intrusive implementations made 0 allocations and 0 deallocations in this interval. We excluded watch initialization and lifetime binding in `initBound()`.

Compared to the previous list, the `ExTimer` and `ExWatch` are 16 bytes larger, respectively. If you have a watch with 512 timer, the space required for the object, regardless of timer entry, is increased by 8,208 bytes. The difference in watch size from the version using `multiset` also includes changes in input and output and message processing structure.

### 4.2. Test conditions

| Item | Conditions |
| --- | --- |
| Host | AMD Ryzen 7 5700G, WSL 2 Linux x86-64, GCC 13.3.0, C++17 |
| Configuration | `CONF_X11=n`, `RENDERER=cairo`, `RELEASE_BUILD=y`, `-O2`, `libex2` static linking |
| Execution | Pin the benchmark thread to logical CPU 4. Alternate the order of the baseline and the new implementation over nine runs. |
| Unit | The median of the number of operations divided by the number of threads CPU time measured by `CLOCK_THREAD_CPUTIME_ID`. Table units are ns. |
| Standard version | `3fa3ee9`'s `multiset` and `8f6c6bb`'s circular list were compared to the new tree, respectively. |
| Measurement data | [Test code](../../../appdemo/tests/watch_bench.cpp) · [Compare Scripts](../../../appdemo/tests/watch_bench.sh) · [9 Measurements and Allocation Count](../timer/results.csv) |

In the **Current Tree** column in the two tables below, we write the number of rounds compared to the circular list. `multiset` is a reference obtained from a separately executed comparison. The old version also differs from callback and watch, so the effect of changing the queue is determined by the current tree and the circular list that originates from the same source.

### 4.3. Insertion and cancellation in the middle of the queue

[`timerInsert()`](../../../appdemo/tests/watch_bench.cpp) reserve n every 10 seconds. After registering a case with `start()` between the two deadlines, count the canceling action as `stop()` as a pair. Change the interval to `(i * 37) % (n - 1)`. We measured 32,000 pairs, excluding the first 500.

| Original Reservation Number | `multiset`(ns/pair) | Circle Roll (ns/pair) | Current Tree (ns/pair) | The rounds were faster than the list |
| ---: | ---: | ---: | ---: | ---: |
| 8 | 85.1 | 35.3 | 51.2 | 0/9 |
| 32 | 109.2 | 38.2 | 61.6 | 0/9 |
| 64 | 112.2 | 44.7 | 63.7 | 0/9 |
| 128 | 120.9 | 60.9 | 69.2 | 1/9 |
| 256 | 138.4 | 101.8 | 73.2 | 9/9 |
| 512 | 175.7 | 190.5 | 80.4 | 9/9 |
| 2,048 | 261.6 | 895.6 | 101.1 | 9/9 |

The median of the list was 128. From 256, the tree was faster in all measured rounds. This result is the timeout distribution written in the table and the value obtained from the host. You can't set a standard for switching data structures with only the active number.

### 4.4. A mix of repeat timer entries of the same time and long-term timer entries

[`repeatBatch()`](../../../appdemo/tests/watch_bench.cpp) equals all first expiry times and advances the virtual time by 10 ms. `repeat_same` only schedules a timer of the same period, and `repeat_far` schedules a one-time timer that will run 4,000 seconds after the first expiration. The timer number below does not include this one.

| Repeat timer number | Load | `multiset`(ns/gun) | Round Roll (ns/gun) | Current tree (ns/gun) |
| ---: | --- | ---: | ---: | ---: |
| 8 | Repetition | 33.6 | 9.6 | 17.4 |
| 8 | Add long-term timer entry | 33.6 | 15.3 | 30.1 |
| 64 | Repetition | 55.6 | 9.2 | 21.7 |
| 64 | Add long-term timer entry | 58.9 | 68.1 | 50.7 |
| 512 | Repetition | 81.1 | 10.2 | 23.7 |
| 512 | Add long-term timer entry | 80.9 | 1,207.8 | 71.1 |
| 2,048 | Repetition | 101.4 | 9.5 | 25.7 |
| 2,048 | Add long-term timer entry | 99.4 | 4,894.6 | 83.0 |

One operation consists of a callback and automatic rescheduling. We discarded the first eight cycles and measured 131,072 operations. With a distant deadline and at least 512 repeating timers, we measured 32,768 operations. With 512 repeating timers and one distant deadline, the median processing time fell by about 94.1%. With only the 512 identical periodic timers, it increased by about 13.5 ns per operation.

In this test, we will call `TimerSet::invoke()` directly to process one batch to the end. 64 limitations of actual loops, OS standby and screen update not included. On a physical device, you should check the delay from the scheduled time to the start of the callback and the number of times you've handled all 64 at once.

---
## 5. Reproduction and regression tests

### 5.1. Performance measurement

Run in `extk-1.2/` on a repository with two base commits. Get Git, Bash, Python 3, GNU Make, C++17 compiler and [Development package required for app build](../../../../README.en.md#build-linux) on a Linux x86-64 host that doesn't have the SDK configured. The numbers below are the logical CPUs of the measured thread and the two worker threads, respectively. You can also change the number that the host can use.

```sh
ROUNDS=9 JOBS=6 bash appdemo/tests/watch_bench.sh 8f6c6bb 4 6 8
ROUNDS=9 JOBS=6 bash appdemo/tests/watch_bench.sh 3fa3ee9 4 6 8
```

The script builds `libex2` from the base commit and the source you are working on, respectively. In the last folder, you can check the time of the `times.csv` recursion, the number of allocations and releases of `alloc.csv`, and the central value of `summary.csv`. The reduction rate of `summary.csv` is the median of the reduction rate of graying, so it may be slightly different from the ratio calculated by the two-hour median.

[Measurement log](../timer/results.csv)'s `baseline` is the commit used for the comparison. If `queue` is `ring`, the circular list, if `multiset` is the previous standard container, and if `rbtree` is this tree. `ns_1` to `ns_9` are the hours per operation in each round. `repeat` writes the actual `start()` on the first timer entry with [Existing Repeat Test](../../../appdemo/tests/watch_bench.cpp).

### 5.2. Checking behavior

On `extk-1.2/` on the same Linux host, run the following command: `sanitize` uses AddressSanitizer and UndefinedBehaviorSanitizer.

```sh
for mode in epoll timerfd ppoll sanitize; do
    bash appdemo/tests/watch_test.sh "$mode"
done
for mode in n y; do
    make -C libextk CONF_X11="$mode" test
done
```

| Tests | Confirmed Results |
| --- | --- |
| [Timer ordering and wraparound](../../../appdemo/tests/watch_timer.cpp) | A timer rescheduled at `UINT64_MAX - 1` with a 2 µs period ran after the timer already scheduled for 0. |
| [Reservation·Stop·Expiration Mixed](../../../appdemo/tests/watch_timer.cpp) | 4,096 times for 96 timers. Both the expiration time and registration order found directly in the array and the callback order, wait time, and active state were matched. |
| [Overlay Modal Handling](../../../appdemo/tests/watch_runtime.cpp) and [Connect with Life](../../../libextk/tests/connection.cpp) | The remaining scheduled timers were pscheduled when you cancelled modal in callback. I also checked the timer's restart and expiration, and the receiver's lifetime expiration. |
| Linux Host | Passed epoll·timerfd·popoll and ASan·UBSan scan, fb0·X11 memory canvas test. Xvfb also passed the window test of `libextk`, `appdemo2`, `extkbldr`. |
| Windows x64 | We rebuilt `libex2` and `watch_timer.cpp` with MSVC 19.52 in Visual Studio 2026. All four runs on native Windows passed, including the modal event test. |

A separate test build executed 100,000 operations in each of three cases, covering ordinary timestamps, the sign boundary, and 64-bit counter wraparound. Each operation checked the root color, children of red nodes, black height of each path, parent links, in-order traversal, and both endpoint caches. All 300,000 operations matched the reference. This extra check is separate from the regression scripts above.

The public function's signature was retained, but the memory layout of `ExTimer` and `ExWatch` was different. When you deploy, rebuild the library and the apps you use with the same header and settings. The timer delay and touch response of the actual board were not included in this host measurement.
