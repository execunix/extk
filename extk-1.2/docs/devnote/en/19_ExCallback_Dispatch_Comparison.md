# ExCallback and nine callback systems — dispatching 5,000 event types

[한국어](../19_ExCallback_Dispatch_Comparison.md)

[Development notes](README.md) · [ExCallback API](../../refdoc/en/api/ExCallback.md) · [ExLink API](../../refdoc/en/api/ExLink.md) · [Previous · Note 18](18_ExTimer_Intrusive_Red_Black_Tree.md) · [Behavior tests](../dispatch/compare.cpp) · [Benchmark](../dispatch/bench.cpp) · [Measurements](../dispatch/results/summary.csv)

2026-12-28 · Working tree based on `b64aeb92` · GCC 13.3.0 on a Linux x86-64 virtual machine.

If a screen has 5,000 buttons with one listener each, does pressing one button check all 5,000 listeners? The [pointer press handler](../../../libex2/extk/exwproc.cpp#L211-L254) identifies the target widget and invokes its `Ex_CbActivate` listeners. If a single widget handles 5,000 commands, it has to distinguish those commands locally. To compare the two layouts, we timed dispatch from the point where the sender widget was known until the handler returned.

**Conclusion** — With 5,000 consecutive IDs on one widget, the widget list took 3,092.84 ns per event. Selecting a bound callback with a `switch` took 31.47 ns. With one registration on each of 5,000 widgets, the times were 29.79 ns and 30.54 ns, respectively. Keep the current design for ordinary widgets. For a central dispatcher with thousands of registrations, check the ID distribution and whether each event needs multiple listeners before choosing a design.

---
## 1. Nine comparable callback systems

The [ExCallback design article](../../extk.api/intro/en/libex2-02.md) identifies QNX Photon and Qt as design references. We chose the other seven systems for comparison with the current implementation. We ran the behavior tests below with Wayland and GLib and reviewed public documentation and source code for the other projects. The 5,000-type benchmark compares only libex2 dispatch paths and C++ alternatives.

| System | Similarity to libex2 | Implementation and behavior |
| --- | --- | --- |
| [QNX Photon registration][ptadd] and [callback information][ptinfo] | Widgets register callbacks by type. The fields `reason`, `reason_subtype`, `event`, and `cbdata` correspond to `type`, `subtype`, `exmsg`, and `data` in [ExCbInfo](../../../libex2/excu/excallback.h#L22-L30). | [Pt_END][ptend] tells the caller to consume the event. Returning `Ex_End` from a list callback also removes the registration. |
| [Qt 6 Signals & Slots][qt] | Both can connect member functions and disconnect them when the receiver expires. | Qt invokes direct connections in connection order. libex2 uses priorities and tracks lifetimes with `link()`. |
| [Wayland server][wl] | A `wl_listener` holds a list link and a function pointer. One object can directly join one list at a time. | An ongoing `wl_signal_emit_mutable()` skips new listeners. Nested calls expose a difference. |
| [EFL Eo registration][eoadd] and [dispatch][eocall] | Lower numbers run first, with the newest registration first on ties. Eo marks deletions and keeps track of nested calls. | Eo walks a sorted array of pointers in reverse. Ordinary events compare the registration generation with the call generation. |
| [LVGL 9.3][lv] | LVGL filters by event code, skips entries marked for deletion, and cleans up after traversal. | Each pass reads the array length at the start. A callback can call `lv_event_stop_processing()` to stop processing. |
| [Linux notifier_block][nh] and [traversal][nc] | Nodes store a function, a link to the next node, and a priority. Return bits can stop dispatch. | Higher numbers run first. Ordinary registration preserves insertion order on ties. `NOTIFY_STOP_MASK` does not request removal. |
| [GLib GHookList][glib] | `g_hook_list_invoke_check()` removes a hook that returns `FALSE` and continues to the next hook. | The effect matches `Ex_Remove`. The boolean alone cannot independently control whether dispatch stops. |
| [Mbed OS 6.17 Callback][mbed] | Like [ExPolyFunc](../../../libex2/excu/excallback.h#L143-L172), it can store member functions and small function objects in fixed space. | A Mbed `Callback` holds one target. A priority list requires a separate structure. |
| [Boost.Signals2][boost] | Numeric groups and `at_front` can reproduce the order. `slot::track()` tracks lifetimes. | Boost retains shared ownership of tracked objects during a call. [ExWeakLife](../../../libex2/excu/exlink.h#L19-L45) does not extend the receiver's lifetime. |

### 1.1. Callback objects and registration lifetimes

[ExCallback](../../../libex2/excu/excallback.h#L316-L360) holds both the target and the list links. A list with links embedded in its objects is an intrusive list. Each object can join only one list directly. Registering the same behavior in multiple places requires storage for copies of the target.

| [Widget registration](../../../libex2/extk/exwidget.h#L322-L376) | Storage and lifetime | [Test results](../dispatch/compare.txt) or source evidence |
| --- | --- | --- |
| `addListener(cb, type)` | The owner supplies a callback with a stable address. | Registering the same object on another widget failed while it was still registered. |
| `tryAddListenerCopy(pool, cb, type)` | A [fixed pool](../../../libex2/excu/excallback.h#L489-L583) slot holds a copy of the target. | After slot reuse, the old handle could not remove the new registration. |
| `addListener(receiver, method, type)` | [The list allocates a node](../../../libex2/excu/excallback.h#L678-L682). | The caller manages the receiver's lifetime. We checked this in the source. |
| `link(life.weak(), receiver, method, type)` | The registration [tracks a lifetime token](../../../libex2/excu/exlink.cpp#L45-L73). | After `life.invalidate()`, the handle's `linked()` returned false and calls stopped. |

[Note 10](10_ExListenerList_Intrusive_List_Review.md) covers direct registration, pool copies, and replacing a target at runtime. The `connect()` measurements in [Note 14](14_ExCallback_Structure_and_Performance.md) predate the intrusive list. This benchmark registers prebound `ExCallback` objects directly.

---
## 2. Adding and removing listeners during dispatch

### 2.1. When a new listener first runs

The [behavior test](../dispatch/compare.cpp) connects A and B in that order. On its first call only, A removes B, adds C, and immediately invokes the same list again. After the outer call returns, the test invokes the list once more.

![After A removes B and adds C, C first runs in the next top-level call in libex2 and the nested call in Wayland 1.22.0.](img/19-01-nested-calls.svg)

[View Figure 1 at full size](img/19-01-nested-calls.svg)

In the [trace](../dispatch/compare.txt), parentheses identify the nested call and the slash separates the two top-level calls. Both implementations skipped B throughout the test.

- **libex2 `A(A)/AC`** — [Insertion](../../../libex2/excu/excallback.cpp#L189-L208) sets `fHoldOff` on C, and [removal](../../../libex2/excu/excallback.cpp#L230-L257) sets `fRemoved` on B. Traversal skips both entries. [When the outermost call returns](../../../libex2/excu/excallback.h#L630-L647), cleanup visits all buckets in the same list, detaches B, and makes C eligible.
- **Wayland 1.22.0 `A(AC)/AC`** — The [server API][wl] specifies that the current emission skips additions. We observed C in the nested emission in this version.

For [ordinary Eo events][eocall], a registration is skipped if its generation is at least that of the current call. A nested call increments the generation, so a recent addition can become eligible. This observation comes from the source and excludes restartable events.

### 2.2. Removing a registration and stopping dispatch

In a separate `ExListenerList`, we registered B and then A at priority 5, followed by C at priority 4. C runs first. A precedes B because it was registered later at the same priority. We changed only [A's return value](../../../libex2/excu/extypes.h#L58-L74) and invoked the list twice per case.

| A returns | First call | Second call | Effect |
| --- | --- | --- | --- |
| `Ex_Continue` | C → A → B | C → A → B | Keep A and continue. |
| `Ex_Remove` | C → A → B | C → B | Remove A and continue. |
| `Ex_Break` | C → A | C → A | Keep A and stop this pass. |
| `Ex_End` | C → A | C → B | Remove A and stop this pass. |

With just A and B registered in GLib 2.80.0 and only A returning `FALSE`, the first pass ran A → B and the next ran B. In libex2 the [list traversal](../../../libex2/excu/excallback.cpp#L259-L279) interprets the return values in the table. When [calling a callback directly](../../../libex2/excu/excallback.h#L330-L334), the caller interprets the result. The test excludes the separate `Ex_Halt` path that requests Watch shutdown.

---
## 3. Dispatching 5,000 event types

### 3.1. What the benchmark compares

The [main benchmark](../dispatch/bench.cpp) maps 5,000 event IDs to 5,000 receiver objects and 5,000 distinct [member functions](../dispatch/handlers.cpp), one of each per ID. Every path receives the same input and runs exactly one handler per event. The handler adds its function number and the input's `subtype` to the receiver's accumulator and returns `Ex_Continue`.

![Direct and bound switch cases and a widget list all select the same handler for offset 42.](img/19-02-dispatch-paths.svg)

[View Figure 2 at full size](img/19-02-dispatch-paths.svg)

| Path and recorded name | How the handler is selected and called |
| --- | --- |
| A · `switch` | One of [5,000 cases](../dispatch/switch.cpp) calls the specified receiver's method directly. |
| B · `switch_cb` | The same case selects a prebound `ExCallback` and invokes it with `callBound()`. |
| C · `widget` | Register with `addListener(cb, type)`, then invoke the widget’s listener list with `invokeListener(type, &info)`. |
| `index_cb` | Subtract the base ID, check the range, and index the array to invoke the same callback as B. |
| `wide` | Register the same nodes in one independent `ExCallback::List<8192>` outside the widget. |

Comparing B with C shows the cost of changing how the dispatcher finds an already bound target. C also tracks traversal state and checks for Watch shutdown. A provides a baseline when the method is known at compile time.

### 3.2. How many nodes does one call visit?

Each [widget list](../../../libex2/extk/exwidget.h#L322-L325) is an `ExCallback::List<4>`. [Bucket selection](../../../libex2/excu/excallback.h#L618-L628) uses the two low bits of the registration type, `type & 3`. Each bucket links nodes that share those bits. The traversal compares full types within the bucket.

![For offset 42, bucket 2 in the selected widget has 1,250, 12, or 1 node across layouts with 1, 100, or 5,000 widgets.](img/19-03-bucket-layout.svg)

[View Figure 3 at full size](img/19-03-bucket-layout.svg)

The ranges in the diagram use offsets from [`Ex_CbUser`](../../../libex2/excu/extypes.h#L185). With 50 consecutive IDs per widget and 100 widgets, the first widget has 13, 13, 12, and 12 nodes in its four buckets. Offset 42 selects bucket 2, which has 12 nodes.

With all 5,000 IDs on one widget, each bucket has 1,250 nodes. After a match returns `Ex_Continue`, traversal continues to the end in case other listeners match. Across 5,000 calls that means 6,250,000 node visits and 5,000 handler invocations. Stopping early with `Ex_Break` also changes which later listeners run.

For a real button, the [press, release, and activation paths](../../../libex2/extk/exwproc.cpp#L249-L318) select the list with `Ex_CbActivate` and distinguish input stages using `ExCbInfo::type`. The benchmark uses the same type for registration and delivery. Registering 5,000 commands under one type and varying only `subtype` leaves them in one bucket regardless of bucket count.

---
## 4. Dispatch time and memory

### 4.1. Registrations per widget

The table uses the `uniform`, `step=1` rows in the [measurements](../dispatch/results/summary.csv). Each widget received a consecutive ID range. We shuffled the IDs and called each equally often. Times are medians of nine per-run means under the [conditions in Section 6](#6-test-environment-and-reproduction).

![As registrations per widget rise from 1 to 5,000, the list goes from 29.79 to 3,092.84 ns. Both switch paths stay under 32 ns.](img/19-04-dispatch-time.svg)

[View Figure 4 at full size](img/19-04-dispatch-time.svg)

| Widgets | Entries per widget | A Direct (ns) | B Bound (ns) | C Widget list (ns) | C per 5,000 calls (ms) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 5,000 | 22.53 | 31.47 | 3,092.84 | 15.464 |
| 10 | 500 | 19.96 | 31.02 | 370.94 | 1.855 |
| 50 | 100 | 19.82 | 30.66 | 95.08 | 0.475 |
| 100 | 50 | 20.17 | 30.50 | 64.06 | 0.320 |
| 250 | 20 | 20.10 | 31.42 | 49.48 | 0.247 |
| 500 | 10 | 20.06 | 31.11 | 40.61 | 0.203 |
| 1,000 | 5 | 19.91 | 30.52 | 32.16 | 0.161 |
| 5,000 | 1 | 19.92 | 30.54 | 29.79 | 0.149 |

With all entries on one widget, C took about 98 times as long as B and 137 times as long as A. With one entry per widget, B and C differed by less than 1 ns. Their per-run means overlapped at 29.52–33.56 ns for B and 26.82–34.82 ns for C. There is no clear winner between the two in this layout.

### 4.2. ID spacing and registration order

We checked the machine code produced by the [build script](../dispatch/build.sh). GCC used a jump table and an indirect jump for strides 1 and 4 and a tree of comparisons and branches for stride 257. The two jump-table variants check the range and index the jump table by ID, so target selection takes O(1) time.

For N registrations on one widget distributed evenly across B buckets, each bucket holds about N/B nodes. With four fixed buckets, doubling N roughly doubles the average number of visits. If all nodes share one bucket, traversal visits all N nodes. These counts exclude work done by the handler.

| 5,000 entries on one widget | A Direct (ns) | C Widget list (ns) | Nodes per call |
| --- | ---: | ---: | ---: |
| Consecutive IDs, ordered registration | 22.53 | 3,092.84 | 1,250 |
| Consecutive IDs, shuffled registration | 19.80 | 6,104.49 | 1,250 |
| Stride 4 | 27.12 | 6,720.95 | 5,000 |
| Stride 257 | 51.41 | 3,096.58 | 1,250 |
| Consecutive IDs, 90% of calls to the first ID | 6.85 | 3,536.51 | 1,250 |

A stride of 4 gives all IDs the same two low bits, so all nodes share a bucket. Shuffling registration order changes how links traverse the contiguous node array. Times varied even with the same number of visits. We did not count cache misses or branch mispredictions.

### 4.3. Calls per second and calls per frame

The number of event types and the event rate are independent. At 5,000 calls per second with consecutive IDs on one widget, C would take 15.46 ms per second and B would take 0.157 ms. These estimates correspond to about 1.55% and 0.016% of one core's time budget.

If all 5,000 calls fall in one frame, 15.46 ms for C is about 93% of the 16.67 ms budget at 60 Hz. With one entry per widget across 5,000 widgets, the same number of calls would take 0.149 ms. These estimates exclude actual rendering.

### 4.4. Code and registration storage

| Item | Size (bytes) | Scope |
| --- | ---: | --- |
| Consecutive IDs, A | 59,990 + 20,000 | Dispatch code and read-only jump table. |
| Consecutive IDs, B | 60,036 + 20,000 | Dispatch code and jump table. B also needs a callback array. |
| Stride 257, A | 143,300 | Comparison and branch code. |
| `ExCallback` × 5,000 | 80 × 5,000 = 400,000 | About 390.6 KiB in both B and C. |
| `ExCallback::List<4>` | 56 | Included in each 672-byte widget. |

The [dispatch object sizes](../dispatch/results/sizes.txt) cover `.text` and `.rodata`. They exclude common handlers, benchmark initialization tables, and relocation records. The [object sizes](../dispatch/results/layout.txt) are host `sizeof` values. Code size and RAM for objects alone cannot establish the difference in executable size or resident memory.

Attaching all 5,000 consecutive IDs to one widget took 35.82 µs. All prebound callbacks had priority 5, so [insertion](../../../libex2/excu/excallback.cpp#L189-L208) placed each at the front. Mixed priorities may require a search for the insertion point. The measurement excludes dynamic allocations for ordinary and lifetime-tracked registration.

---
## 5. Choosing a dispatch strategy

### 5.1. Changing the central list's bucket count

For 5,000 consecutive IDs on one widget in the main benchmark, direct array indexing took 18.98 ns and the separate 8,192-bucket list took 24.28 ns. To explore the cost of keeping support for multiple listeners, a [separate benchmark](../dispatch/buckets.cpp) varied only the bucket count of the existing list template. Its input representation and executable differ from those of the main benchmark, so the timings differ slightly.

| Buckets | List size (bytes) | Mean visits per call | Time (ns/event) |
| ---: | ---: | ---: | ---: |
| 4 | 56 | 1,250.00 | 3,220.77 |
| 16 | 152 | 312.50 | 992.26 |
| 64 | 536 | 78.13 | 302.02 |
| 256 | 2,072 | 19.54 | 98.54 |
| 512 | 4,120 | 9.78 | 57.95 |
| 1,024 | 8,216 | 4.90 | 48.27 |
| 2,048 | 16,408 | 2.54 | 36.71 |
| 4,096 | 32,792 | 1.36 | 29.35 |
| 8,192 | 65,560 | 1.00 | 25.93 |

The [bucket summary](../dispatch/results/bucket_summary.csv) calculates mean visits by summing the squared node counts of all buckets and dividing by 5,000. Under uniform input, larger buckets receive proportionally more calls.

Increasing the bucket count from 4 to 1,024 added 8,160 bytes to the list and reduced dispatch time by a factor of about 67. Applying this change to every widget would increase memory use even for empty widgets. Changing registrations during dispatch also incurs the cost of [cleaning up all buckets](../../../libex2/excu/excallback.h#L630-L647). This benchmark kept registrations fixed during traversal.

### 5.2. Recommendations

| Conditions | Suggested design | What to check |
| --- | --- | --- |
| Ordinary widget with few listeners | Keep `ExCallback::List<4>`. | Count registrations on the selected widget and in the selected bucket. |
| Fixed commands and known handlers in a central dispatcher | Call methods directly from a `switch`. | Adding a command requires rebuilding the dispatcher. Code generation depends on the IDs. |
| One replaceable receiver per consecutive ID | Range-check the ID, index a callback array, and use `rebind()` for replacement. | Direct callers manage lifetimes and interpret return values. |
| Multiple listeners with priorities in a central dispatcher | Use a separate list there and choose a bucket count based on ID distribution and memory. | Increasing the bucket count cannot separate registrations of the same type. |

These tests inform the choice of dispatcher. The default bucket count and public API remain unchanged.

---
## 6. Test environment and reproduction

### 6.1. Measurement scope

- We pinned the benchmark to logical CPU 6 on Linux x86-64 under VMware. The guest reported an AMD Ryzen 7 5700G. We used GCC 13.3.0, C++17, `-O2`, no LTO, and a static fb0 EXGL release build.
- The [build script](../dispatch/build.sh) generates entries 0–4,999 in `ids.inc`. We compiled 5,000 distinct methods in a separate translation unit and disabled inlining for them. Paths shared the [input for each run](../dispatch/bench.cpp) and ran in shuffled order.
- We ran one warm-up and nine timed rounds. Each round processed 15,000–100,000 events in the main benchmark and 25,000 in the bucket benchmark. Each round checked all 5,000 accumulators and the return codes. Minimum and maximum times refer to the range of per-run means.
- We preselected the sender widget and supplied a Watch object. Timings exclude the event loop, input generation, widget lookup, rendering, cross-thread delivery, and input and display latency on an i.MX8 board.
- GCC issued a `-Wdangling-pointer` warning in [ExGate::Guard](../../../libex2/excu/exlink.h#L75-L85) during the build. These tests did not exercise the path flagged by the warning.

### 6.2. Running on the host

Run the commands from `extk-1.2/` on Linux x86-64. The build uses GNU Make, GCC, binutils, `taskset`, Python 3, and the project build environment. Only the [behavior tests](../dispatch/compare.sh) also need `pkg-config` and development files for the Wayland server and GLib.

```sh
bash docs/devnote/dispatch/compare.sh
results=$(mktemp -d)
bash docs/devnote/dispatch/run.sh 6 "$results/dispatch"
cat "$results/dispatch/summary.csv" "$results/dispatch/bucket_summary.csv"
```

The [benchmark script](../dispatch/run.sh) takes an available logical CPU number and a new output directory. Replace 6 with a CPU available on the host. The build uses a temporary directory.

The [behavior trace](../dispatch/compare.txt) shows nested calls and call order for each return value. The [summary script](../dispatch/summary.py) produces both tables from the [main samples](../dispatch/results/raw.csv) and [bucket samples](../dispatch/results/buckets.csv). A zero in `attach_us` means the benchmark did not time registration on that path. Check the start of the dispatch code in `dense.asm`, `skew.asm`, and `sparse.asm` in the new output directory to compare ID strides.

[wl]: https://wayland.freedesktop.org/docs/html/apc.html
[ptadd]: https://www.qnx.com/developers/docs/6.4.1/photon/lib_ref/pt/ptaddcallback.html
[ptinfo]: https://www.qnx.com/developers/docs/6.4.1/photon/widget_ref/ptcallbackinfo_t.html
[ptend]: https://www.qnx.com/developers/docs/6.4.0/photon/wid_build/libs/ptinvokecallbacktype.html
[eoadd]: https://github.com/Enlightenment/efl/blob/master/src/lib/eo/eo_base_class.c#L1390-L1428
[eocall]: https://github.com/Enlightenment/efl/blob/master/src/lib/eo/eo_base_class.c#L2007-L2170
[lv]: https://github.com/lvgl/lvgl/blob/v9.3.0/src/misc/lv_event.c#L67-L145
[nh]: https://codebrowser.dev/linux/linux/include/linux/notifier.h.html#54
[nc]: https://codebrowser.dev/linux/linux/kernel/notifier.c.html#17
[glib]: https://docs.gtk.org/glib/method.HookList.invoke_check.html
[mbed]: https://github.com/ARMmbed/mbed-os/blob/mbed-os-6.17.0/platform/include/platform/Callback.h#L325-L360
[qt]: https://doc.qt.io/qt-6/signalsandslots.html
[boost]: https://www.boost.org/doc/libs/latest/doc/html/signals2/tutorial.html
