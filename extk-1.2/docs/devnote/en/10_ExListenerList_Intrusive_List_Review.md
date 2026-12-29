# Intrusive lists and fixed pools in ExCallback

[한국어](../10_ExListenerList_Intrusive_List_Review.md)

[Development notes](README.md) · [ExCallback API](../../refdoc/en/api/ExCallback.md) · [Fixed pool API](../../refdoc/en/api/ExCallback.md#excallbackpool) · [Previous article · ExImage and EXGL](09_ExRender_With_ExImage_And_EXGL.md) · [Next article · Window message thread design](11_Window_Message_Thread_Design.md)

2026-12-26 · Based on [excallback.h](../../../libex2/excu/excallback.h) and [excallback.cpp](../../../libex2/excu/excallback.cpp). Measurements were taken on x86-64 Linux under WSL.

Open the **Edit** menu in `appdemo` and expand **Find and Replace**. Together the two menus show 11 items. Each item needs a listener for layout, activation, and focus acquisition. Registering three functions for each of 11 items gives 33 registrations. Closing the menus releases the storage for reuse. The design has to answer two questions. Where should we store the three functions, and how can we distinguish all 33 registrations?

**Design findings**

- To register a callback at a single site, the owner can supply an `ExCallback` at a stable address. To register the same function in multiple places, use [one fixed-pool slot](#4-fixed-pool-capacity-and-reclamation) per registration.
- Each widget and window owns its list. All lists share registration and removal code. Lists that accept multiple event types use [four buckets](#2-state-held-by-lists-and-entries) to limit traversal.
- Use `rebind()` to [replace a callback target at runtime](#34-replacing-the-callback-target-at-runtime). The node keeps its position and the new function runs on the next call.
- [Host measurements](#6-registration-and-invocation-costs) showed that registering and removing a member function took 6.85 ns with direct registration, 12.53 ns with a pool copy, and 25.17 ns with the former dynamic allocation method. Invocation costs were similar for all three.

[Section 7](#7-initial-experiments-and-rollback-history) documents an early experiment that replaced only the standalone `ExListenerList` and explains why we restored it. The experiment used `Node` and `attach()` under different conditions from the current measurements.

---
## 1. Single and multiple registrations

### 1.1. Who provides the storage?

`ExCallback` stores the call target and the links to its list. A directly registered object can belong to only one list at a time. Registering it again in another list returns `false`. To register the same behavior in several places, copy just the call target into a separate node for each registration.

| Registration method | Storage and return value | After removal |
| --- | --- | --- |
| `add(cb, …)` | Links the owner’s `ExCallback&` and reports whether registration succeeded. | Detach with `cb.unbind()` to reuse the same call target. |
| `tryAddCopy(pool, src, …)` | Copies the call target into a free slot and returns an `ExCallbackHandle`. | `handle.unbind()` removes that registration. Cleanup returns the slot to the pool. |
| Existing overloads such as `add(receiver, method, …)` | The list allocates a node with `new Owned` in `emplace()`. | The list deletes the node. |

Direct registration and pool copies require no heap allocation when adding or removing callback nodes. Account separately for lifetime tracking in [managed connections](../../refdoc/en/api/ExLink.md), popup widget creation, and resources used inside callbacks.

### 1.2. Call signatures and capture ownership

[`ExPolyFunc<Signature, Bytes>`](../../refdoc/en/api/ExCallback.md#expolyfunc) defines the call signature and capture capacity. Each type-specific wrapper restores the original function or member function pointer type and calls `std::invoke`. The sender and argument types in `bind<S, C>()` must match the actual call, including `const` qualifiers.

| Use | Storage and copying rules |
| --- | --- |
| `ExCallback` | Reserves capture space equal to the size of four pointers. List membership requires a stable node, so the class disallows copy construction, assignment, and moves. |
| `ExDrawFunc` | Has the same capacity and supports moves. Drawing captures must be movable without throwing. |
| `ExHookProc`, `ExFlushFunc` | `Bytes` is 0. Copies of the call information do not extend the lifetime of referenced objects. |

An empty `ExCallback` or `ExDrawFunc` can use `tryCopyFrom(src)` to copy **only the call target**. The source may belong to a list, but its capture must not be executing. A copyable lambda needs a trivial, nonthrowing copy constructor and a trivial destructor. Direct registration accepts move-only captures, but copying them into a pool fails.

Each copy can change its by-value captures independently. Pointers and references still share their targets, so the owner must keep those objects alive until the last call returns. `unbind()` preserves the callable of a directly registered callback. `reset()` succeeds only after the callback leaves the list, all invocations finish, and no `ExGate` or timer refers to it. For timers, `stop()` only cancels the scheduled call. Use `fini()` to release the reference.

### 1.3. Passing callbacks to a watch

[WatchPilot](../../../appdemo/src/watchpilot.h) keeps channel-specific inputs and Main Watch's completion notices as `ExCallback`. `worker->ioAdd(channel.input, channel.fd)` passes the task watch and event pointer when the input is ready. When the task watch calls `mainWatch.post(completion, &channel)`, Main Watch passes its address and channel pointer to `completion`. It uses `ExWatch::Post{completion, &channel}`.

On Linux, [watch Q](../../refdoc/en/api/ExWatch.md#post) only copies the address of callback and data. If you change a function in the incoming watch, the pending call also uses a new function. The I/O slot also holds the callback address. Both Linux and Windows fail when you pass the already registered I/O handle back to `ioAdd()`. Use `ioMod()` to replace registration. If you replace a registration in callback, `Ex_Remove` of the previous call will not release the new registration.

`registered()` and `pendingRemoval()` only check the list status. Objects borrowed from watch must stop sending and clean up all I/O registrations, pending operations, and running calls and then initialize or destroy them.

### 1.4. When you delegate processing to another callback

If A in the list calls B directly, you can only change the function of B without re-registering A. How to connect multiple implementations to the same input format. In the example below, the first call increases `subtype` by 1, and the second call increases by 2.

```cpp
#include <extk2.h>

struct Controller {
    ExCallback action{this, &Controller::step};
    ExCallback entry{this, &Controller::run};

    uint32 step(ExWidget*, ExCbInfo* info) {
        ++info->subtype;
        return Ex_Continue;
    }
    uint32 run(ExWidget* sender, ExCbInfo* info) {
        return action(sender, info);
    }
    bool changeStep() {
        return action.rebind<ExWidget, ExCbInfo>([](ExWidget*, ExCbInfo* info) {
            info->subtype += 2;
            return Ex_Continue;
        });
    }
};
```

At the top of the picture, A is `entry`, B is `action`. If `changeStep()` succeeds between the first call and the second call, `run()` executes a new lambda with the same `action(sender, info)` call.

Below the picture is the case where `testDelegation()` in [Test Commissioning](../../../appdemo/tests/watch_lambda.cpp) lists A and B in different lists. Call along the real line arrows and pass the return value along the dotted line arrows. The item executed by `outer` is A, so A's registration will be unregistered.

![A called from the list delegates processing to B. You can change the target of B from step to lambda. In a separate test, if A returns B's Ex_Remove, only A is removed from the outer and B is left on the inner.](img/10-01-callback-delegation.svg)

[Figure 10-01 · View original](img/10-01-callback-delegation.svg)

| Call | Execution and return value handling |
| --- | --- |
| A calls to `B(sender, info)` | Run only B in the current thread. If B is empty, return `Ex_Continue`. |
| A returns B's `Ex_Remove` | The list that called A removes A. B's registration is maintained. |
| A consumes the return value of B and returns `Ex_Continue` | Maintain both registrations. A determines whether A will deliver a break or an end request. |
| A calls to `watch.post(B, data)` | On Linux, the incoming watch will later run B. Sender receives only posting success. |

The [appkodi playback test](../../../appkodi/test/selftest.cpp) copies the call target of `onChanged` to `dispatch`, then uses `rebind()` to install a function that counts notifications. The function calls `dispatch(sender, data)` directly and returns the original result. The test restores the original target of `onChanged` when it finishes.

Direct calls do not check for type filters, priority, or delete queues in the list. The caller must ensure the actual format and lifetime of the two arguments. The running capture cannot be replaced, and if A and B call each other unconditionally, the stack is exhausted. The target to run on another thread is not called directly.

---
## 2. State held by lists and entries

[`ExCallback::List<BucketCount>`](../../../libex2/excu/excallback.h) is equal to bucket 1, 2, 4, 8 to the power of 2. Each list has a pointer pointing to the first node in each bucket. The number of registrations and nested call states are shared throughout the list.

| Where you own the list | Number of buckets | Direct registration | Paste Copy |
| --- | ---: | --- | --- |
| [ExCallbackList](../../refdoc/en/api/ExCallback.md#excallbacklist) | 1 | `add(cb, prio)` | `tryAddCopy(pool, src, prio)` |
| [ExListenerList](../../refdoc/en/api/ExCallback.md#exlistenerlist) | 4 | `add(cb, type, prio)` | `tryAddCopy(pool, src, type, prio)` |
| `ListenerList` of [ExWidget](../../../libex2/extk/exwidget.h) | 4 | `addListener(cb, type, prio)` | `tryAddListenerCopy(pool, src, type, prio)` |
| Filter List of [ExWindow](../../../libex2/extk/exwindow.h) | 1 | `addFilter(cb, prio)` | `tryAddFilterCopy(pool, src, prio)` |
| `ExWindow`, Handler Roll | 1 | `addHandler(cb, prio)` | `tryAddHandlerCopy(pool, src, prio)` |

The bucket number for the listener is `type & 3U`, which is passed to registration and calls. The same bucket to search for, even if you call `Ex_CbActivate` and it contains details such as pressing and placing in `cbinfo->type`. Your dog is the starting point of the list. You can also register more than five types.

![When you call Type 5, you skip Type 1 in Bucket 1 and run two nodes with Type 5 in priority order.](img/10-02-callback-buckets.svg)

[Figure 10-02 · View original](img/10-02-callback-buckets.svg)

Types 1 and 5 in the diagram share the same two low bits, so both go into bucket 1. Dispatch compares the full type. Nodes with smaller `prio` values run first. If priorities match, newer registrations run first. Registration searches the selected bucket for the insertion point, so its cost increases with the number of preceding nodes.

`owner` points to the list of nodes, and `next` points to the next node. `prevLink` is the address of the pointer that points to itself. The first node is the head pointer of the bucket, and the other is `next` of the front node. So if you specify a case with `unbind()` outside the call, it will separate it from O(1) without searching for the previous node.

---
## 3. Adding and removing callbacks during nested calls

### 3.1. A single cleanup pass across all buckets

`ExCallback::ListBase` reads two types of information from node `flags`. `fHoldOff` and `fRemoved` can run now, and `fOwned` and `fPooled` decide how to handle separate nodes.

| Show ownership of nodes | Treatment after separation with `detach()` |
| --- | --- |
| None of both | An object is left to the owner who registered it. |
| `fOwned` | The list deletes the `Owned` object. |
| `fPooled` | Empty the call target and return the slot to the original pool. |

When `invoke()` enters a bucket that is not empty, `Invocation` creates `Frame` on the stack and connects to `active` in the list. Each frame remembers the outer frame, the current node, and the next node. If you call another bucket in the same list, the frame is connected. The list of other widgets is handled independently.

| happened on the same list. | Status of new registration B | Results that can be observed |
| --- | --- | --- |
| Copy B to Type 2 while processing Type 1. | `fHoldOff` | `size()` and `used` of the pool each increase by 1. |
| Then call Type 2 nesting. | `fHoldOff` | Run the existing listener only and skip B. |
| Call `unbind()` with handle B from the inside. | `fHoldOff` and `fRemoved` | The handle is immediately invalid. Slot is still in use. |
| The inside call ends. | Keep two bits | The slot cannot be reused because an external call remains. |
| Ends the external call. | Separation and return complete | `size()` and `used` return to their original values. |

If no changes are made, only the frame is restored at the end of the call. If `changed` is set, `finish()` will scan once for **Uninvoked bucket** at the end of the outermost call. Remove the node with `fRemoved` and clear the remaining node's `fHoldOff`. Nodes that have registered themselves can also be reconnected after this cleanup is complete.

### 3.2. Return value and explicit removal

- Among the [return codes](../../../libex2/excu/extypes.h), `Ex_Remove` removes the registration just invoked, `Ex_Break` ends the current traversal, and `Ex_End` requests both actions. The dispatcher checks `Ex_Halt` first, so returning `Ex_Halt | Ex_Remove` does not remove the registration.
- `ExListenerList::remove()` is full, `remove(type)` removes one type of registration and returns the number of newly removed entries. `remove(type, prio)` and `remove(type, cb)` remove the first match in order. To select a specific case during duplicate registration, use `unbind()` on the node or handle.
- When the owner node disappears and is immediately disconnected, `detach()` compensates for the current and next position of all active frames. Do not destroy the currently running capture or the list being called.

### 3.3. Why copying the list is prohibited

In the old `std::list` implementation, copying the running list has been copied to the nested depth of `influx == 1`. After the original call, the depth of the copy did not decrease, so each subsequent call went from 1 to 2 and then returned to 1. The item to be deleted remains and the pending new registration has not been released.

The current list should also maintain addresses pointed to by nodes `owner` and `prevLink`. The list cannot be copied or moved, so it is passed as a reference to the function. If multiple registrations require the same action, only the caller is copied.

### 3.4. Replacing the callback target at runtime

When you have finished reading the header of the packet, you may have reached the body in the same input buffer. Suppose that the listener changes the processing function from `header()` to `body()` and immediately handles the remaining input. When you call `unbind()`, you can't register the same node directly because of the delay deletion. [`rebind()`](../../refdoc/en/api/ExCallback.md#rebind) leaves the node intact and replaces only the calling target.

![The header function replaces the call target with a body. The nested call runs the body and returns to the header. The next event will also run the body.](img/10-03-callback-rebind.svg)

[Figure 10-03 · View original](img/10-03-callback-rebind.svg)

The example below reproduces the situation where the input arrives next to the nested call in `Ex_CbUser`. In figure `trace`, 1 is the start of the header processing, 2 is the body processing, and 3 is the return to the header function.

```cpp
#include <extk2.h>

struct Reader {
    ExCallback receive{this, &Reader::header};
    unsigned trace = 0;

    uint32 header(ExWidget* sender, ExCbInfo* info) {
        trace = trace * 10 + 1;
        if (!receive.rebind(this, &Reader::body)) return Ex_Break;
        sender->invokeListener(Ex_CbUser, info);
        trace = trace * 10 + 3;
        return Ex_Continue;
    }

    uint32 body(ExWidget*, ExCbInfo*) {
        trace = trace * 10 + 2;
        return Ex_Continue;
    }
};

bool checkRebind() {
    Reader reader;
    ExWidget sender;
    ExCbInfo info(Ex_CbUser);
    if (!sender.addListener(reader.receive, Ex_CbUser)) return false;
    sender.invokeListener(Ex_CbUser, &info);
    sender.invokeListener(Ex_CbUser, &info);
    return reader.trace == 1232 && reader.receive.unbind();
}
```

`ExPolyFunc` reads the function or member function pointer and resolves the receiver before making the call. As a result, `header()` runs to completion on the original receiver even after a replacement. A nested call reads `body()` from the same node. When the outer call resumes, the node still targets `body()`. You can also replace the targets of other nodes before the same traversal reaches them.

| Replacement target | Processing Results |
| --- | --- |
| Directly Registered Nodes | Change to `cb.rebind(this, &Reader::body)`. It also maintains its position within the same ranking as its existing priorities. |
| One entry copied into the pool | Use `handle.rebind(this, &Reader::body)`. Copies of the same handle also point to the new target. The original and other slots remain unchanged. |
| New node with pending execution | The target will change, but `fHoldOff` will remain and will run after the outermost call is completed. |
| Nodes to be deleted | Direct replacement fails and warns. The pull handle is already invalid and returns `false`. |
| Capture in use | The callback rejects the replacement and logs a warning to protect the storage the running function still needs. |
| Passed to gate or timer | The normal and member functions copied are the same. The referenced capture is replaced with either `unlink()` or `fini()`. |

If the original function returns `Ex_Remove` or `Ex_End` after replacement, the new target on that node is also removed. The example returns `Ex_Continue`, so the next event calls `body()` again.

Use `cb.rebind<ExWidget, ExCbInfo>(fn)` for a new capture. The new capture must enter a fixed buffer and be able to create without exception. When replacing with a pull handle, the creation, copy generation, and destruction of the passed value must all be self-evident. If your running capture is a design that should overwrite itself, you can use the method of switching statuses in the owner's member function.

### 3.5. Warnings about reuse during deferred removal

`bound()` will tell you if the caller is left. Check whether `registered()` is separate from the list. The following table is the status of requests for `unbind()` during a call to a node that you have registered directly.

| When | `bound()` | `registered()` | `pendingRemoval()` | Possible Actions |
| --- | --- | --- | --- | --- |
| Immediately after registration | True | True | False | Replace page target |
| After requesting removal | True | True | True | Wait for the outermost call to finish |
| Ending the outermost call | True | False | False | Re-register or replace with the same target |
| After the success of `reset()` | False | False | False | Set a new destination with `bind()` |

Re-registering a node pending removal or trying to change its target with `bind()`, `reset()`, `rebind()`, or `tryCopyFrom()` returns `false`. The first attempt logs `WARN ExCallback pending-removal`, the operation name, the node and list addresses, the event type, and the priority. The `fWarned` bit suppresses further warnings while removal is pending. Repeated `unbind()` calls and reading the node as a copy source do not trigger this warning.

---
## 4. Fixed-pool capacity and reclamation

### 4.1. Detecting stale handles after slot reuse

`ExCallbackPool<ExCallback, N>` allocates `N` slots at construction and links the free slots via `next`. Registration removes the first free slot, copies the callable into it, and assigns a new generation number. Removal resets the generation number to zero and returns the slot to the front of the free list after cleanup. Taking a slot and returning it each cost O(1).

`ExCallbackHandle` keeps slot addresses and 64-bit generation numbers together. If you copy the handle, it points to the same registration, and if you discard the handle, the registration remains. In the following example, we register `c` in `a`'s place and call `unbind()` back with the old handle.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>

int main() {
    struct Sender : ExObject {} sender;
    ExCbInfo info(Ex_CbActivate);
    unsigned total = 0;
    ExCallbackPool<ExCallback, 4> pool("example");
    ExListenerList list;
    ExCallback source;
    if (!source.bind<Sender, ExCbInfo>(
            [&total, n = 0U](Sender*, ExCbInfo*) mutable { total += ++n; }))
        return 1;

    const auto a = list.tryAddCopy(pool, source, info.type);
    const auto b = list.tryAddCopy(pool, source, info.type);
    if (!a || !b) return 2;
    list.invoke(info.type, &sender, &info);
    if (total != 2 || !a.unbind()) return 3;

    const auto c = list.tryAddCopy(pool, source, info.type);
    if (!c || a.unbind() || !source.reset()) return 4;
    list.invoke(info.type, &sender, &info);
    return total == 5 && b.unbind() && c.unbind() && pool.available() == 4 ? 0 : 5;
}
```

On the first call, `a` and `b` each increase their magnetic `n` to 1, so `total` is 2. If you release `a` and put `c` in its place, the generation will change and `a.unbind()` will fail. Even after emptying the original, `c` adds 1, `b` adds 2, so after the second call, `total` is 5.

The list associated with the pool is managed by the same owned thread. The handle is borrowed from the pool, so if you destroy the pool with the **After the paste has dissipated, the handle can't be validated.** delay deletion remaining, the program will stop.

### 4.2. Main Watch pool capacity and warnings

[appdemo](../../../appdemo/src/watch.h) and [appdemo2](../../../appdemo2/src/watch.h) place `cbpool` one by one on `WatchGui`, which inherits `ExWatch` directly. Specifies the number of slots in the class definition, like `ExCallbackPool<ExCallback, 212> cbpool{*this, "cbpool"};`. `ExCallbackPool<ExCallback>` defaults to 256 spaces.

| Main Watch | Capacity | First Warning | Usage that can be warned again | Pool Size |
| --- | ---: | ---: | ---: | ---: |
| appdemo | 212 | 170 | 148 or less | 20,480 B |
| appdemo2 | 184 | 148 | 128 or less | 17,792 B |
| When the capacity is omitted | 256 | 205 | 179 or less | 24,704 B |

On WSL Linux x86-64, GCC 13.3, one slot is a total of 96 B with `ExCallback` 80 B, a full pointer 8 B, and a generation number 8 B. The management space, including sorting, is 128 B per pool. In keeping with the number of slots, the appdemo combined five pools into one, while the 512 B and appdemo2 combined three pools to save 256 B. The handle to keep separately is 16 B per one.

Copies of listeners, filters, and handlers registered on the same Main Watch draw slots from a shared pool. Each list tracks its priorities and traversal state independently. If one list exhausts the pool, copy registrations in other lists also fail. Directly registering member callbacks consumes no slots.

On Linux, [run_window()](../../../appdemo/src/appdemo.cpp) loops through `WatchGui`'s `ExCallback cbcmdline[4]`, setting the call target of the `static` function to `tryCopyFrom()` and registering directly to `cmdline_callback_list.add(command)`. `dp` and `dprint` deal with the second callback, and `enum` and `scrcap` deal with the third callback. The fourth `cmdline_coverage` enters `cov` to check for priority and `rebind()`, `Ex_Break | Ex_Remove`, and `unbind()` in the separate list. If you fail during registration or end the loop, call `unbind()` and `reset()` for each callback.

Pools record warnings from the first registration, where usage is over 80% of capacity. Below 70%, you must accept the following warning. The pool connected to the watch will display a full-by-full warning before or at the end of the [ExWatch](../../../libex2/excu/exwatch.cpp) wait. The independent pool is printed out immediately.

In `stats()`, you can read Capacity `capacity`, Current Usage `used`, Max Usage `peak`, Cumulative Failures `failures`, Cumulous Warnings `warnings`. If there is no empty slot or the original is empty or cannot be copied, `tryAddCopy()` increases the number of failures and returns an empty handle. No additional slots in the heap.

---
## 5. Popup registration and failure recovery

### 5.1. Opening and closing two menu levels

[WgtMenu::popup()](../../../appdemo/src/view/wgtmenu.cpp) registers `Ex_CbLayout`, `Ex_CbActivate`, and `Ex_CbGotFocus` listeners for each menu item. Put the results of each registration in `ExCallbackBatch`, confirm with `commit()`, and then connect the menu item with the widget.

The group will only keep 48 registrations of up to 16 items at a time. The table below only counts the slots occupied by the two menus in the shared pool.

| Controls | Slots added or returned | Slots in use for both menus |
| --- | ---: | ---: |
| **Edit** Open | 7 items × 3 cases | 21 |
| **Find and Replace** Open | 4 items × 3 cases | 33 |
| Close submenu | 12 to return. | 21 |
| **Edit** Close | 21 to return. | 0 |

`batch.add()` takes an empty handle or reverses registration for this group if the group capacity is exceeded. If the group disappears before `commit()`, the same process is done. Each registration is listed at the point of success, so you should not call events during registration.

If you open the **Edit** menu with only 18 spaces left in the shared pool, the 19th registration fails. Only 18 records have been returned and the original registration is maintained.

### 5.2. Registering 21 callbacks with only 18 slots left

The log below comes from a test with a dedicated 48-slot popup pool before integration. We occupied 30 slots and opened the **Edit** menu. After 9 more registrations, usage reached 39 slots and triggered a warning. All 48 slots were full after 18 additional registrations, so the 19th registration failed. The group returned its 18 slots, leaving 30 occupied. If the parent menu was still open, the user could continue working there.

```text
WARN ExCallbackPool popup used=39/48 peak=48 failures=1 warnings=1
```

`used=39` in the log is the use of the time when the warning was recorded. `peak=48` and `failures=1` are cumulative statistics to the point of output, and `stats().used` is 30 immediately after recovery. Three values in a log line are different.

In the split configuration, we opened and closed Cairo and EXGL popup 20 times and [Setting the widget](../../../appdemo/src/view/wgtsetup.cpp) 3 times, respectively. The average listener usage is 53, and popup listener usage has returned to 0. This test checks the number of callback slots. `WgtMenu::popup()` still dynamically assigns popup objects and item widget arrays.

---
## 6. Registration and invocation costs

### 6.1. Differences according to the registration method

We pinned the benchmark to one logical CPU on a Ryzen 7 5700G running WSL Linux x86-64. We built it with GCC 13.3, C++17, and `-O2 -fno-rtti -fno-exceptions`. The table reports medians from 11 runs timed with `steady_clock` after one warm-up. In each run we registered 131,072 entries with the same type and priority in `ExCallback::List<4>`, individually or in batches of 32, then removed them in reverse order. The timings include warning checks and exclude watch log output.

| Method | Register and remove a single entry (ns/pair) | Register and remove 32 entries (ns/pair) | Invoke during a 32-entry traversal (ns/entry) |
| --- | ---: | ---: | ---: |
| Reuse Owner Nodes | 6.85 | 6.32 | 2.81 |
| Delete existing `emplace()` and priority search | 25.17 | 20.98 | 2.91 |
| Copy member function to pool | 12.53 | 11.90 | 2.85 |
| Copy 16 B capture to the pool | 14.40 | 13.60 | 2.95 |

A pair of registration and release is a task of adding and removing one. The 32 measurements repeated the process of de-registering after registration and did not include the cost of `ExCallbackBatch`. The call column is divided by the number of callbacks that ran the time that `invoke()` repeated while 32 were registered.

Copying member functions into the pool reduces registration and release time by about 50% from a single item and about 43% from 32 cases compared to the existing `emplace()` method. Direct registration was the fastest since you didn't have to copy the call target or manage the slot. In the condition of inserting 64 cases in the same bucket, the registration and release of the glue increased to 87.65 ns. When you set the capacity, you should look at the number of concurrent registrations and the type distribution and priority when reducing the registration delay.

### 6.2. How four buckets reduce traversal

Before standardizing on `ExPolyFunc`, we reproduced the [main window’s registrations](../../../appdemo/src/view/wndmain.cpp) in a standalone `ExListenerList`. On the same host with the same compiler options, we compared a single list and four buckets over 11 runs, alternating their order. The figures are median thread CPU times for 1,000,000 calls after 10,000 warm-up calls per configuration. Each callback incremented a counter and returned `Ex_Continue`.

| Registration Configuration and Call Type | Single list (ns/call) | Your bucket (ns/call) |
| --- | ---: | ---: |
| One of them is `Ex_CbActivate` | 5.56 | 5.52 |
| Panel four, `Ex_CbActivate` | 7.13 | 5.38 |
| Seven main windows, `Ex_CbActivate` | 10.00 | 8.58 |
| Seven main windows, `Ex_CbLayout` | 8.71 | 6.03 |
| Seven main windows, `Ex_CbGotFocus` | 8.65 | 5.73 |
| Eight types collide in one bucket | 9.34 | 9.33 |

This table shows the total time it took `invoke()` to process a single event. If the type is split evenly, there are fewer nodes to inspect, and if they all collide, the difference between a single list is small. The two tables differ in time of implementation and in units of measurement, and should be compared within each table. The running time and actual screen response time of the ARM board should be measured separately.

### 6.3. Regression checking

[watch_lambda.cpp](../../../appdemo/tests/watch_lambda.cpp)'s `testCallbackPools()` checks slot reuse, previous handle rejection, warning re-enablement and depletion. In the 1,000 iterations of registration and release, the regular `new` and `delete` calls were 0 calls each. [connection.cpp](../../../libex2/exux/tests/connection.cpp)'s `testPoolRegistration()`, `testListenerBuckets()` and `testCrossBucketDispatch()` check widgets and window registration, bucket crashes and nested calls.

The `testRebind()` test repeated direct and pool registrations 1,000 times each. In the WSL Linux x86-64 C++17 build, this section made 0 calls each to ordinary `new` and `delete`, including target replacement, nested invocation, and removal via `Ex_Remove`. The `testListenerRebind()` test checks that replacing the next listener of equal priority and the pool handle preserves call order.

Run the following functional checks in `extk-1.2/` on a Linux host. The timings above come from a separate host experiment.

```sh
CONF_EXCEPTIONS=n CONF_RTTI=n bash appdemo/tests/watch_test.sh epoll
make -C libex2/exux CONF_X11=n test
```

---
## 7. Initial experiments and rollback history

The nested call management and intrusive list experiments from 2026-12-21 were combined into 2026-12-26. The existing implementation of this chapter is the version that stored the callback value in `std::list`, and the experimental version that only connected external nodes to independent `ExListenerList`. At the time, we tested a counter that registered one or two cases at initialization. This time, we re-reviewed the design based on the use it retrieves when it registers and closes dozens of times every time it opens a popup.

### 7.1. Scope tested in independent list

Manual registrant `ExWidget::addListener()` also assigned one node when inserting an item into the internal `std::list`. To reduce this cost, we looked at the callback value, the registration item, and where to put the connection information.

- **Callback Value** — At the time, a single `ExCallback` value could be registered in multiple lists or duplicated in the same list. Each registration requires a different connection location. If you put a link in the public callback value, it will also be used outside the list, so the link will be placed in the registration field.
- **How to save a list** — Reviewed `ExCallbackList` and `ExListenerList`. If you add `next` to the registration and connect it directly, the list creates an item each time, the assignment remains. An independent `ExListenerList` experimented with how the caller provided a registration-specific storage space.
- **Application Boundaries** — The widget's `ListenerList`, `ExWindow`'s list of filters and handlers, `ExCallbackList`, remains the same. Therefore, the experiment did not reduce the cost of `addListener()` or `connect()` of the existing widget.

### 7.2. From application to restoration

| Commit | Decisions and confirmations |
| --- | --- |
| `81fe94e` | Compare to the `develop`. The list owns the registration, and during the call, it displays the deletion and cleans up at the end of the outermost call. |
| `0fdb789` | The implementation retained `add()` and introduced `tryAdd()` for caller-owned `Node` objects. Tracking the iteration position allowed nodes to detach even during nested calls. The `appdemo2` counter used this approach. |
| `4dd2e4c` | In line with the meaning of connecting nodes that are already ready, we have unified `tryAdd()`, `disconnect()`, and `inUse()` into `attach()`, `detach()`, and `attached()`, respectively. Enhanced redundancy connection, node reuse, and delay deletion checks. |
| `1cd683d` | At the time, usage and measurement results were recorded in `extk.api/intro/listener.md`. We compared the code at this point with `develop` and analyzed the reason for the increased cost of calling. |
| `36224a9` | We've brought back the previous three commits. The Git tree, including libraries, counters, tests, and documents, matches `81fe94e`. |

`add()` in the experimental version was released directly when the list was created and removed with `new Listener`. `attach()` connected the `Node` of the caller whose address is fixed. Both methods can be used together on the same list. Duplicate registration with the same function and priority could only separate one that was specified as `node.detach()`. Automatic separation of nodes does not manage the lifetime of the receiving object, so the receiver had to be valid until the end of the call.

#### 7.2.1. What's different about appdemo2

Button input received from the existing `addListener()`. The experimental version called separately list `counterEvents` only when the counter value changed, running screen updates and log records with priority 1 and 5 respectively. If you press increments, initializations, and decreases at the initial value of 40, the value is 41 → 0 → 0. In the last input, both listeners were executed because the value was the same.

Page has kept two nodes as members. If the second registration failed, we had to separate the first and clean up the two registrations at the end of the widget. After restoration, the [Counter handling function](../../../appdemo2/src/view/wgtpages.cpp#L197) will directly request the screen update.

### 7.3. Registration and Call Costs for Initial Experiments

#### 7.3.1. Allocations and object sizes during registration

Linux x86-64, GCC 14.2.0, C++17, X11 `-O2` compared `81fe94e` to `4dd2e4c`. Only regular `operator new(size_t)` calls turned on while registering member functions with priority 1 and 5 for the same type. The node for `attach()` was prepared before the measurement. When we organized the initial experimental record, we checked the results again with two commits of the source.

| Implementation | Both are assigned during registration | Roll Size | Nodes prepared by the caller |
| --- | ---: | ---: | ---: |
| Original `std::list` `add()` | 2 times | 32 B | None |
| Experimental version `add()` | 2 times | 32 B | None |
| Experimental version `attach()` | 0 views | 32 B | 56 B × 2 |

The counter updated the original value directly, so the experiment added a list and two new nodes. `WgtPageWidgets` grew from 5,840 B to 5,984 B, while `WndMain`, including this page, grew from 66,488 B to 66,632 B. The space in the window is **Total 144 B**. Assignment 0 is limited to two new registrations and the existing button remains.

#### 7.3.2. Time to register, remove, and dispatch one event

We recomputed medians from the raw data for `81fe94e` and `1cd683d`. The host used an Intel Xeon Gold 5420+, x86-64 Linux, GCC 14.2.0, C++17, and a static fb0 build with `-O2`. We pinned the process to one CPU and varied the order across nine runs. Each interval included 10,000 warm-up iterations, 750,000 registration/removal pairs, and 3,000,000 `invoke()` calls.

| Registration method | Register two entries and remove both | Invoke one | Invoke both | Invoke both again in a second measurement |
| --- | ---: | ---: | ---: | ---: |
| Original `add()` | 68.00 ns | 8.20 ns | 13.24 ns | 13.88 ns |
| Experimental version `add()` | 56.73 ns | 11.39 ns | 17.92 ns | 18.75 ns |
| Experimental version `attach()` | 34.17 ns | 10.84 ns | 17.30 ns | 18.00 ns |

The previous three values are the initial assessment, and the last column is the same measure again when the cause was analyzed. The execution time is `invoke()` **Time to run all matching callbacks once** from the list where the registration was completed. Each callback only increased the counter and returned `Ex_Continue`.

Repeating the two registrations and disabling them, the benefits of `attach()` were greater. On the other hand, it took about 4 ns more at one time than it used to do both. We've also seen an increase in `add()` in the experimental version, so we've looked at the call codes that the two registrations share. In empty lists and some type mismatch conditions, the trial version was faster. This alone makes it difficult to determine the screen response time of the actual board or the performance of the integral list general.

### 7.4. Why Initial Experiments Increased Call Costs

Existing call loops have the next iterator and run with the current item reference. During a call, `remove()` or `Ex_Remove` will only leave a delete mark, so the next iterator will continue to be valid.

The experimental version also deferred ordinary removal, but an external node could lose its storage as soon as `detach()` returned or the node was destroyed. For example, suppose the outer call runs A and records B as the next entry. A nested call can destroy B, detach A, and register a new callback in the same storage.

1. **Trough position correction** — Each call recorded the current and next entries in `Frame`. When immediately separated, the next position of the active frame is replaced by the subsequent entry in B, and the current position pointing to the separated A is empty. That way, after the return, `Ex_Remove` of the old A does not remove the new registration without reading B.
2. **Copy the callback value** — Each invocation copied the 32-byte `ExCallback` value into a local variable. The call information survived removal of the original node without copying the receiver or allocating heap storage.

Even when no node was detached, the implementation saved the traversal position and reread the next position when the callback returned. It scanned all active frames only when removing a node. With n registrations and nesting depth d, `detach()` takes O(n + d) time in the worst case for a singly linked list. In both implementations, `invoke()` takes O(n) time to traverse the list and check each type.

To isolate the cause, we measured the case in which both list-owned entries ran. On the same fb0 host, we pinned runs to CPUs 7 and 16 in turn, starting 23 fresh processes per configuration. Each run used 10,000 warm-up calls followed by 750,000 measured calls. We computed the median percentage change relative to the mean timing of the experimental build before and after each test.

| Diagnostic changes | Call Time Change | Reasons Not to Adopt |
| --- | ---: | --- |
| Keep the traversal position in a local pointer only | −16.5% | Changes made by nested invocations are lost on return. |
| Refer to the callback instead of copying it | −4.8% | If the node disappears, the value that the custom invoker rereads on return may no longer be valid. |
| Record the traversal position only for entries that run | −2.7% | With both entries running, the interquartile range was −6.0% to +0.5%. This did not establish a consistent improvement. |

Under these conditions, tracking the traversal position had the greatest impact. Each experiment also generated different machine code, so the percentages cannot be added or used to apportion the roughly 4 ns difference.

### 7.5. Reasons for canceling the initial experiment

The initial conformity assessment reviewed the merger positively with the condition that the app and library were re-built together, distributed and reinforced for regression testing. At the time, the library and app test of fb0 and X11 were passed. Since then, we have reassessed the following burden with call cost analysis.

- **Deployment Compatibility** — The list size is the same, but the internal layout and inline `size()` are different. When Linux x86-64 loaded experimental `libex2_fb0_x64.so` into an existing header-built app, `size()` was 0 immediately after its first enrollment. In both combinations, the header and the library were set to the same version, both were 1.
- **Maintenance and validation** — The list ownership and caller ownership, delay deletion and immediate separation, nested calls and node reuse had to be verified. At the time, the regular test passed even if one of the current and next position corrections was omitted. Two errors were detected in the separate nesting test separately. The experimental version required external registration when copying the list to be replicated in the heap and renewed on the move.
- **Real Demand** — C++ code that writes an independent list directly from the reference version was in the regression test. The counter was a new use case for the experiment. There was insufficient evidence to maintain instant segregation support for all calls for one or two things that were registered during initialization in a normal app.

After restoring `std::list`, we considered three other options. A `Registration` handle could identify individual registrations, `splice()` could move preallocated nodes, and `std::pmr::list` could use a caller-supplied buffer. These options would require managing handle lifetimes, deciding when to reuse nodes, or handling pool capacity and exhaustion, respectively. We kept the simpler implementation.

After restoration, `ExListenerList` was changed to register as `add()` and remove all registrations as `remove()` and `remove(type)` or all registrations in `type`, the first matches as `remove(type, prio)` and `remove(type, cb)`. This removal method and [Can not open message](#33-why-copying-the-list-is-prohibited) are separate changes after restoration. The experimental public APIs `Node`, `attach()`, `detach()`, and `attached()` are not currently available.

**When to reconsider the design** — Revisit the decision if the board requires a ban on runtime heap allocation, frequent registration and removal cause measurable delays, or a specific duplicate registration must be removed. Count registrations, removals, and calls separately. Define the node lifetime rules for nested calls first.

### 7.6. Recreating List Copy Errors After Restore

The restored list in `36224a9` was managed by `influx` and `change`, respectively, for the call depth and cleanup. This structure can also be seen in `a4417c7`.

Copies of the list being called do not clear the items removed from the copy in time. After reproducing this problem, we banned copying and moving the list.

#### 7.6.1. Pre-Change Reproduction Results

In Linux x86-64, GCC 14.2, and C++17, the results of the implementation of only the default commits `36224a9` and `remove()` were the same. After removing the only registration from the copy, we added a new callback and called it once.

| Copy Point | `size()` of the copy immediately after removal | Number of new callbacks |
| --- | ---: | ---: |
| Out of page | 0 | 1 |
| Running original callback | 1 | 0 |

#### 7.6.2. How to check before and after changes

Save the following code as `copy.cpp` in an empty temporary directory. With headers that prohibit copying the list, both occurrences of `saved = original` must fail to compile.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <excallback.h>
#include <exobject.h>
#include <cstdio>

struct Sender : ExObject {};

struct Probe {
    ExListenerList original, saved;
    int calls = 0;

    uint32 copyList(Sender*, ExCbInfo*) {
        saved = original;
        return Ex_Continue;
    }
    uint32 count(Sender*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
    void run(bool active) {
        Sender sender;
        ExCbInfo info(Ex_CbActivate);
        original.add(this, &Probe::copyList, info.type);
        if (active) {
            original.invoke(info.type, &sender, &info);
        } else {
            saved = original;
        }
        saved.remove(info.type, 5U);
        const auto remaining = saved.size();
        saved.add(this, &Probe::count, info.type);
        saved.invoke(info.type, &sender, &info);
        std::printf("%s size=%zu calls=%d\n", active ? "active" : "idle", remaining, calls);
    }
};

int main() {
    Probe{}.run(false);
    Probe{}.run(true);
}
```

Specify the directory path from `extk-1.2/` to `demo` on the Linux host. Checking with the current header throws an error that the substitution operator has been removed from both statements.

```sh
demo=/path/to/example
g++ -std=c++17 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -fsyntax-only "$demo/copy.cpp"
```

To reproduce the behavior before the change in the table above, `36224a9` must remain in the initial experimental history. Only the repository that has the history can resolve the current source to a temporary directory with the following command:

```sh
demo=/path/to/example
git archive 36224a9 libex2 | tar -x -C "$demo"
g++ -std=c++17 -O2 -I"$demo/libex2" -ffunction-sections -fdata-sections \
    "$demo/copy.cpp" "$demo/libex2/excallback.cpp" -Wl,--gc-sections -o "$demo/copy.bin"
"$demo/copy.bin"
```

### 7.7. Check the evidence and history

The commit shows the range of changes and restore results. The reason for the cancellation was the design discussion at the time and the review material below were compiled together. The measurement files were stored outside the storage.

| Resources | Confirmed content |
| --- | --- |
| `extk-intrusive-listener-81fe94e.md`, `extk-listener-app-81fe94e.md` | Compare storage methods and apply counters |
| `extk-dev-test-review-1cd683d.md`, ZIP of the same name Inner `results/abi.log`, `results/perf.csv` | Initial Conformity Assessment, Binary Mix Test, First Measurement |
| `extk-invoke-cost-1cd683d.md`, ZIP of the same name Inner `results/baseline.csv`, `results/median.csv` | Call Time Recalibration and Cause-by-Case Comparison |
| `extk-listener-registration-36224a9.md` | Alternative for caller registration after the rollback |

The rollback removed the experimental guide. The hashes below identify commits from the original experiment. On Linux, in a repository that still contains the commits from `81fe94e` to `36224a9`, run these commands from `extk-1.2/` to inspect the guide without changing your working files. If the two commits have identical trees, the last command exits with status 0 and prints nothing.

```sh
git log --reverse --oneline 81fe94e..36224a9
git show 1cd683d:extk-1.2/extk.api/intro/listener.md
git diff 81fe94e 4dd2e4c -- libex2/excu/excallback.h libex2/excu/excallback.cpp
git diff --exit-code 81fe94e 36224a9
```

[Development notes](README.md) · [Previous article](09_ExRender_With_ExImage_And_EXGL.md) · [Next article](11_Window_Message_Thread_Design.md) · [Previous callback structure and performance evaluation](14_ExCallback_Structure_and_Performance.md)
