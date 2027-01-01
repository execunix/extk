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
| 2026-12-27 · Based on `8f6c6bb` | An [intrusive red-black tree](../../../libex2/excu/exwatch.h#L65-L84) stores scheduled timers. Sorting, expiry checks, and periodic rescheduling all use the same timestamp comparison. | Middle insertion has a bounded cost and needs no separate node allocation. Rebalancing adds work and the objects are larger. |

An intrusive queue stores its links in the timer itself. Both the circular list and the new tree do this. Only the data structure used to find timers changed. The [gate that manages receiver lifetime and invocation](../../../libex2/excu/exlink.cpp#L192-L209) stays the same.

---
## 2. How timers invoke callbacks

### 2.1. Initial and periodic scheduling

[Countdown Example](../../refdoc/en/api/ExTimer.md#examples) connects callbacks to `initBound(&loop, &counter, &Countdown::onTick)` and calls `start(100, 100)`. Outputs `2`, `1`, and `0` every 100 ms. On the last call, cancel the auto-repeat with `stop()` and exit the main loop.

[Input playback in appdemo2](../../../appdemo2/src/inputrecording.cpp#L188-L246) calls `start()` with the time remaining until the next input. If the queue is full, the callback schedules a retry with `start(1U)`. The [drop handler in apptetris](../../../apptetris/src/gameview.cpp#L185-L207) checks that `isActive()` is false on entry, then schedules the next drop at the current game speed.

![Timer initialization and first scheduling, then the choice between explicit restart, stop, and automatic repetition after expiry](img/18-01-timer-dispatch.svg)

[Figure 18-01 · View original](img/18-01-timer-dispatch.svg)

| Call | Watch and Timer. |
| --- | --- |
| `init()` · `setup()` | Select the watch and callback target. The caller manages the sender and receiver lifetimes. |
| `initBound()` | Bind the callback to the receiver’s lifetime. When that lifetime ends, [cancel the timer and disconnect the callback](../../../libex2/excu/extimer.cpp#L319-L345). |
| `start(50)` | Cancel any existing deadline. Round the monotonic time down to whole milliseconds and schedule a single expiry 50 ms later. |
| `start(50, 10)` | Wait 50 ms initially and repeat every 10 ms. Each automatic repeat adds the period to the previous deadline. |
| `startUs(500, 100)` | Wait 500 µs, then repeat every 100 µs. |
| `startAt(deadline, period)` | Use an absolute deadline on the `ExGetTickCount()` clock. Both arguments are in microseconds. |
| `stop()` · `fini()` | `stop()` cancels the pending deadline and prevents an active callback from rescheduling automatically. The connection remains active. `fini()` also disconnects it. |

[`start()`](../../../libex2/excu/extimer.cpp#L358-L395) reads the clock again even when the watch has just returned from waiting for I/O. A stale `tickCount` could subtract time already spent waiting from the initial delay. `start()` rounds the current time down to whole milliseconds before adding the delay. All three APIs store deadlines and periods in microseconds.

### 2.2. Changing the schedule inside a callback

[`TimerSet::invoke()`](../../../libex2/excu/extimer.cpp#L238-L278) removes one expired timer, marks it inactive and invokes its callback through `ExGate::dispatch()`. The default sender is the timer itself. Even with a widget as sender, `info->timer()` identifies the expired timer in an `Ex_CbTimer` callback.

| Callback action or outcome | Effect on the timer |
| --- | --- |
| Reschedule with `start()`, `startUs()` or `startAt()` | A successful call replaces the previous repeat schedule. |
| Call `stop()`, lose the tracked receiver or destroy the timer | Cancel the pending repeat. The loop never accesses a destroyed timer again. |
| Return `Ex_Break` or `Ex_Remove` | Stop automatic repeats. The callback stays connected for the next start. |
| Return `Ex_Continue` | A periodic timer repeats if the invocation is still valid. See the missed deadline rule below. |
| Return `Ex_Halt` | Request watch shutdown and stop processing timers. |

[`Invocation`](../../../libex2/excu/extimer.cpp#L9-L28) tracks running calls on the stack. Callback can also remove another timer or enter a nested modal loop, so it re-reads the earliest timer entry each time it returns. When the first callback finishes modal processing, any scheduled timers that have not yet been called remain in the queue.

The [default loop](../../../libex2/excu/exwatch.cpp#L684-L699) and [GUI thread modal loop](../../../libex2/extk/exmodal.cpp#L172-L195) call up to 64 timer callbacks at a time. This limit is set separately from the capacity of [the watch inbox](../../refdoc/en/api/ExWatch.md#post). If internal messages remain after rendering and cleanup, the GUI loop polls I/O without blocking. Otherwise it reads the monotonic clock again and computes the wait with [`waitAt()`](../../../libex2/excu/extimer.cpp#L226-L236). The loop polls I/O without blocking if any timers are due. It waits at most 60 seconds, even when no timers are scheduled.

A timer can expire while the watch [drains posted work](../../../libex2/excu/exwatch.cpp#L547-L600). Before `init()`, [`setPostBudget()` and `setTimerCheckInterval()`](../../../libex2/excu/exwatch.h#L225-L239) set the maximum callbacks per pass and the interval between deadline checks. Each accepts 1–64, with defaults of 64 and 8 callbacks, respectively. The [watch test](../../../appdemo/tests/watch_common.cpp#L138-L186) posts 64 items in one batch and calls `start(0)` in the first callback. The timer runs after eight callbacks by default or after three with the budget set to three. These limits bound the number of callbacks. The time spent inside each callback depends on the app.

In both demos, `WndMain` keeps the animation timer and `WatchApp` passes it to `init()` to run the expiry callback in MainThread. The path for GUI Thread to update the screen with a value can be checked in [The diagram of the development note 11](11_Window_Message_Thread_Design.md#51-recommended-structures).

---
## 3. Reducing the cost of insertion in the middle

### 3.1. How one distant deadline changes the search

Set the period of B expiring at 0 ms to 30 ms, and assume that A is already scheduled at the same 30 ms. If there is a 1,000 ms timer entry, then B will enter between A and the last timer entry.

![The old list traverses entries from 10 ms to A. The tree visits 22 ms, A, and 1000 ms before inserting B.](img/18-02-timer-queue.svg)

[Figure 18-02 · View original](img/18-02-timer-queue.svg)

The differences from the two ends of the circular list were 20 ms and 970 ms, so the search began at the front. Hundreds of entries can fall in even a short interval. Repeating this search while reinserting a batch of n timers with the same period takes O(n²) in the worst case.

In the diagram, the search moves right from root 22. The new deadline equals A’s, so the search moves right again. Since the deadline is less than 1,000, B goes on the left. During [insertion](../../../libex2/excu/extimer.cpp#L76-L129), moving right on equality places a new entry after the existing entries with the same deadline. A rotation can put equal values on the left, but an in-order traversal still visits A before B.

### 3.2. Why the tree caches both endpoints

- Search from `root` for an insertion point in the middle. `head` and `tail` point to the nodes with the earliest and latest deadlines. Insertion at either end skips the search from the root. Recoloring and rotations still take O(log n) time in the worst case.
- [`ExTimer`](../../../libex2/excu/extimer.h#L19-L39) keeps a distinction between the pointer of the parents and their two children, unregistered, red, and black. Root is active without parents.
- When [removing a node](../../../libex2/excu/extimer.cpp#L168-L211) with two children, the tree moves its in-order successor into place. Each timer retains its deadline and callback. After removing a black node, [recoloring and rotation](../../../libex2/excu/extimer.cpp#L132-L166) restore equal black height across paths.
- Wake the waiting watch [when a new timer has the earliest deadline](../../../libex2/excu/extimer.cpp#L213-L224). On Linux, registration by the watch’s own thread skips this wakeup because the thread rechecks the deadline immediately before waiting.

### 3.3. Preserving order across counter wraparound

[`exTimerBefore(a, b)`](../../../libex2/excu/extimer.cpp#L30-L37) calculates `a - b` with `uint64` and determines that a is first if the top bit is 1. Subtract the two values by a sign, and the subtraction itself can overflow. Checking the bit of difference does not rely on converting signed integers outside of the range in C++17.

| To be judged | How to compare |
| --- | --- |
| Position of a new entry | Compare the new deadline directly with existing deadlines without reading `tickCount`. |
| When to invoke a timer | Invoke the first timer once the reference time reaches or passes its deadline. |
| Next deadline at or before the reference time | `start()` schedules the next invocation 1 µs after the reference time. `startUs()` and `startAt()` skip missed periods and retain the original phase. |

For example, with `a = UINT64_MAX - 9` and `b = 10`, a precedes b by 20 µs. Equal times give a difference of 0, so neither comes first.

This comparison is valid when the current time and all deadlines, unwrapped across the counter boundary, span **less than 2⁶³ µs**. At exactly half the counter range, subtraction gives the same sign bit in both directions. An assertion checks for this case. The maximum delay for `start()` is `UINT32_MAX` ms, or about 49.71 days.

For `startUs()` and `startAt()`, both the distance from now to the first deadline and the repeat period must be **less than 2⁶² µs**. A rejected request returns `false` and preserves any existing schedule.

The [microsecond scheduling test](../../../appdemo/tests/watch_timer.cpp#L182-L216) calls `startAt(due, 101)` and processes the first callback at `due + 347` µs. The next deadline is `due + 404` µs. The timer skips three missed periods and returns to its original phase 57 µs later. The test supplies the reference time explicitly and checks deadline arithmetic. Actual OS dispatch latency can differ.

---
## 4. Performance comparison

### 4.1. Operation costs and memory

Here n is the number of scheduled timers, and k is the number sharing the specified timer’s deadline. The table covers queue operations only, excluding time spent waiting for the watch lock and running user callbacks.

The table reports object sizes from the original comparison. With the current headers on x86-64 Linux, GCC 13.3 in C++17 debug mode reports 176 bytes for `sizeof(ExTimer)`. The value of `sizeof(ExWatch)` is 640 bytes in the [console build](../../../libex2/excu/excu2.h) and 704 bytes in both fb0 and X11 [GUI builds](../../../libex2/extk/extk2.h). The console build omits [modal watch state](../../../libex2/excu/exwatch.h#L199-L210). Separately allocated queue and I/O slot storage falls outside `sizeof(ExWatch)`.

| Operation | `std::multiset` | Intrusive circular list | Intrusive red-black tree |
| --- | --- | --- | --- |
| First Expiration Time Lookup | O(1) | O(1) | O(1) |
| Insert at either end | O(log n) | O(1) | O(1) position check, O(log n) worst case including rebalancing |
| Insert in the middle | O(log n) | O(n) worst case | O(log n) worst case |
| Cancel a specific timer | O(log n + k) | O(1) | O(log n) worst case |
| External nodes per scheduled timer | Allocated on insertion | None | None |
| `sizeof(ExTimer)` | 152 bytes | 160 bytes | 176 bytes |
| `sizeof(ExWatch)` | 448 bytes | 656 bytes | 672 bytes |

On the host described below, we separately measured 32,000 insertion/stop pairs in the middle of the queue. `multiset` allocated and freed memory 32,000 times, requesting 1,280,000 bytes in total. Both intrusive implementations made 0 allocations and 0 deallocations in this interval. We excluded watch initialization and lifetime binding in `initBound()`.

Compared to the previous list, the `ExTimer` and `ExWatch` are 16 bytes larger, respectively. If you have a watch with 512 timer, the space required for the object, regardless of timer entry, is increased by 8,208 bytes. The difference in watch size from the version using `multiset` also includes changes in input and output and message processing structure.

### 4.2. Test conditions

| Item | Conditions |
| --- | --- |
| Host | AMD Ryzen 7 5700G, WSL 2 Linux x86-64, GCC 13.3.0, C++17 |
| Configuration | `CONF_X11=n`, Cairo build used at the time of measurement, `RELEASE_BUILD=y`, `-O2`, `libex2` static linking |
| Execution | Pin the benchmark thread to logical CPU 4. Alternate the order of the baseline and the new implementation over nine runs. |
| Unit | Divide thread CPU time from `CLOCK_THREAD_CPUTIME_ID` by the operation count in each run and take the median, in ns. |
| Baselines | We compared the new tree separately with the `multiset` in `3fa3ee9` and the circular list in `8f6c6bb`. |
| Measurement data | [Test code](../../../appdemo/tests/watch_bench.cpp) · [Compare Scripts](../../../appdemo/tests/watch_bench.sh) · [9 Measurements and Allocation Count](../timer/results.csv) |

In both tables below, the **Current Tree** column reports results from the runs that compared the tree with the circular list. The `multiset` figures come from a separate comparison and serve as a reference. Because the older version also differs in its callback and watch implementations, use the circular list and tree built from the same starting code to assess the queue change.

### 4.3. Insertion and cancellation in the middle of the queue

[`timerInsert()`](../../../appdemo/tests/watch_bench.cpp) reserve n every 10 seconds. After registering a case with `start()` between the two deadlines, count the canceling action as `stop()` as a pair. Change the interval to `(i * 37) % (n - 1)`. We measured 32,000 pairs, excluding the first 500.

| Timers already scheduled | `multiset` (ns/pair) | Circular list (ns/pair) | Current tree (ns/pair) | Runs in which the tree beat the list |
| ---: | ---: | ---: | ---: | ---: |
| 8 | 85.1 | 35.3 | 51.2 | 0/9 |
| 32 | 109.2 | 38.2 | 61.6 | 0/9 |
| 64 | 112.2 | 44.7 | 63.7 | 0/9 |
| 128 | 120.9 | 60.9 | 69.2 | 1/9 |
| 256 | 138.4 | 101.8 | 73.2 | 9/9 |
| 512 | 175.7 | 190.5 | 80.4 | 9/9 |
| 2,048 | 261.6 | 895.6 | 101.1 | 9/9 |

The median of the list was 128. From 256, the tree was faster in all measured rounds. This result is the timeout distribution written in the table and the value obtained from the host. You can't set a standard for switching data structures with only the active number.

### 4.4. Mixing periodic timers with a shared deadline and a distant one-shot timer

[`repeatBatch()`](../../../appdemo/tests/watch_bench.cpp) sets the same initial deadline for all timers and advances virtual time in 10 ms steps. `repeat_same` schedules only timers with the same period. `repeat_far` adds a single nonrepeating timer due 4,000 seconds after the first expiration. The timer counts below exclude this additional timer.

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

This test calls `TimerSet::invoke()` directly to process an entire batch. It excludes the event loop’s limit of 64 callbacks per turn, OS waits, and screen updates. On a device, measure both the delay from the scheduled time to the start of the callback and how often the loop handles all 64 callbacks in a single turn.

---
## 5. Reproduction and regression tests

### 5.1. Performance measurement

Run the commands from `extk-1.2/` in a repository containing both reference commits. Use an x86-64 Linux host with no SDK configured. Install Git, Bash, Python 3, GNU Make, a C++17 compiler, and the [development packages needed to build the apps](../../../../README.en.md#build-linux). The numbers below select logical CPUs for the measured thread and two worker threads, respectively. Choose CPU numbers available on your host.

```sh
ROUNDS=9 JOBS=6 bash appdemo/tests/watch_bench.sh 8f6c6bb 4 6 8
ROUNDS=9 JOBS=6 bash appdemo/tests/watch_bench.sh 3fa3ee9 4 6 8
```

The script builds `libex2` twice, once from the baseline commit and once from the working tree. In the directory printed at the end, `times.csv` lists timings per run, `alloc.csv` lists allocation and deallocation counts, and `summary.csv` reports medians. The percentage reduction in `summary.csv` is the median of the per-run reductions. It can differ slightly from the reduction calculated from the two median times.

In the [measurement log](../timer/results.csv), `baseline` identifies the comparison commit. The `queue` field identifies the implementation — `ring` for the circular list, `multiset` for the earlier standard container, or `rbtree` for the new tree. The columns `ns_1` through `ns_9` report time per operation for each run. The `repeat` case uses the [existing repeat test](../../../appdemo/tests/watch_bench.cpp), which calls the actual `start()` function for the initial schedule.

### 5.2. Checking behavior

On `extk-1.2/` on the same Linux host, run the following command: `sanitize` uses AddressSanitizer and UndefinedBehaviorSanitizer.

```sh
for mode in epoll timerfd ppoll sanitize; do
    bash appdemo/tests/watch_test.sh "$mode"
done
for mode in n y; do
    make -C libex2/exux CONF_X11="$mode" test
done
```

| Tests | Confirmed Results |
| --- | --- |
| [Timer ordering and wraparound](../../../appdemo/tests/watch_timer.cpp) | A timer rescheduled at `UINT64_MAX - 1` with a 2 µs period ran after the timer already scheduled for 0. |
| [Scheduling, stopping and expiring timers](../../../appdemo/tests/watch_timer.cpp) | The test ran 4,096 operations on 96 timers. Callback order, wait times and active states matched an array-based reference ordered by deadline and registration sequence. |
| [Nested modal loops](../../../appdemo/tests/watch_runtime.cpp) and [receiver lifetime](../../../libex2/exux/tests/connection.cpp) | Cancelling a modal loop from a callback preserved pending timers. The tests also covered restarting and destroying timers and handling expired receivers. |
| Linux host | The epoll, timerfd, ppoll, ASan and UBSan checks passed, as did the fb0 and X11 memory canvas tests. Window tests for `libexux`, `appdemo2` and `extkbldr` passed under Xvfb. |
| Windows x64 | We rebuilt `libex2` and `watch_timer.cpp` with MSVC 19.52 in Visual Studio 2026. All four runs on native Windows passed, including the modal event test. |

A separate test build executed 100,000 operations in each of three cases, covering ordinary timestamps, the sign boundary, and 64-bit counter wraparound. Each operation checked the root color, children of red nodes, black height of each path, parent links, in-order traversal, and both endpoint caches. All 300,000 operations matched the reference. This extra check is separate from the regression scripts above.

The public function signatures stayed the same, but the memory layouts of `ExTimer` and `ExWatch` changed. Before deployment, rebuild the library and all apps that use it with the same headers and settings. These host measurements exclude timer latency and touch response on the target board.
