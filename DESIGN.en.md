# EXTK design changes and rationale

[한국어](DESIGN.md)

[Design and migration guide](extk-1.2/docs/devnote/en/22_Integrated_Design.md) ·
[Widget hierarchy](extk-1.2/docs/devnote/en/img/22-01-widget-hierarchy.svg)

[Branch history](#14-branch-history-and-implementation) ·
[Public interfaces](#142-public-interfaces-and-project-migration) ·
[Type sizes](#143-current-type-sizes-and-rebuild-scope) ·
[Verification](#144-verification-by-area)

Console and GUI builds each compile the [common sources](extk-1.2/libex2/excu/) with their own
settings.
`libex2` includes [graphics operations](extk-1.2/libex2/exgl/) and the
[GUI foundation](extk-1.2/libex2/extk/).
Apps using common widgets or the builder runtime add [libexux](extk-1.2/libex2/exux/README.en.md).
Rebuild libraries and apps together when public headers, type layouts, or generated code change.

Measurements start at `a4417c7` and reflect the build configuration listed in each section.
The default renderer and modal API changed in `8f6c6bb`.

The callback migration also covers `libexux` and the other applications in the current build.
[appcai](extk-1.2/appcai/README.en.md) was ported to `libex2` and `libexux` after the measurements.

| Item | Status | Decision and rationale |
| --- | --- | --- |
| Capturing lambdas | Implemented | The owner supplies fixed-size storage for the callable. |
| Fixed callback pool | Implemented | The GUI thread’s watch has one fixed pool. It warns when usage reaches 80%. |
| Callback list | Implemented | The owner links its `ExCallback` directly and removes it with `unbind()`. |
| Communication between watches | Implemented | The queue holds 64 posts by default. Caller storage accepts powers of two from 1 to 64. A separate slot can hold the latest state. |
| [libec2](extk-1.2/libex2/CORE.en.md) | Console | Handle I/O and timers without a display. Use appcore to verify communication. |
| [libex2](extk-1.2/libex2/extk/extk2.h) | User experience (UX) | Add widgets, focus navigation, and rendering to common event handling to update the screen in response to user input. |
| [libexux](extk-1.2/libex2/exux/Makefile) | Extended widgets | Use [`<exux2.h>`](extk-1.2/libex2/exux/exux2.h) for common widgets and [`<exbuilder.h>`](extk-1.2/libex2/exux/exbuilder.h) for XML and code generation. |
| I/O and timers | Implemented | The owner can supply I/O slots. Timers accept millisecond or microsecond delays and absolute deadlines. |
| GUI queue | `ExMsgFifo` | Copy messages under the lock and reclaim expired slots. A GUI message and a post to a watch use separate queues. |
| Modal loops | GUI only | Register the control before showing the widget. Record the first response and return from the innermost call first. |
| Widgets and XML | `ExBasic` | `ExLabel` draws an image and text. The C++ button inherits this behavior. XML has its own button class. |
| CPU renderer | EXGL by default | libex2 and libexux use EXGL. appdemo uses EXGL font and image packs or draws with Cairo. |
| Image decoders | Implemented | Preserve PNG colors and alpha, read the first GIF frame and TIFF page, and reuse output rows for BMP and JPEG. |
| Bitmap operations | Implemented | Both renderers share pixel operations. `ExImage` cannot be copied or moved. |
| C++ RTTI and exceptions | Implemented | Both options default to `y` regardless of the renderer. |
| Windows Unicode | Implemented | Keep strings in UTF-8 and convert to UTF-16 at the Win32 API boundary. |
| Image file input | Implemented | All five decoders use `ExIoFd`. The caller that opens the file closes it. |

## 1. Initialization and ownership

The goal is to run recurring work without allocating memory after startup.
Decode images, load bitmap fonts, and prepare back buffers and watch storage before the main loop.
Fixed queues and regions never grow on the heap.
On exhaustion, the application may have to reject work or retain the last complete frame.

Allocation counts apply only to the paths tested.
The [menu popup](extk-1.2/appdemo/src/view/wgtmenu.cpp) uses a fixed callback pool but allocates
the popup and its item array each time it opens.
Lifetime tracking, code inside lambdas, and third-party libraries may also allocate.
Calling `ExImage::load()` again can allocate decoder and pixel storage.

## 2. Callbacks and ExWatch

### 2.1. Callback storage and list registration

[ExCallback](extk-1.2/libex2/excu/excallback.h) and [ExDrawFunc](extk-1.2/libex2/extk/excbfunc.h)
construct captures in fixed storage and share the code that invokes and destroys them.
`ExCallback` uses a union to hold either function call metadata or a capture no larger than
four pointers.
Check the fit with `ExCallback::fits<S, C, F>()` and bind the target with `cb.bind<S, C>(fn)`.
Exceeding either the size or alignment limit causes a compile-time error.
Watch notifications and I/O callbacks also use `ExCallback` for captures.

Ordinary callbacks, typed listeners, widget listeners, window filters, and window handlers
each have a separate [callback list](extk-1.2/libex2/excu/excallback.h).
The [list template](extk-1.2/libex2/excu/excallback.h) stores only a head pointer per bucket.
All buckets share the [linking and dispatch code](extk-1.2/libex2/excu/excallback.cpp).
The bucket count in `ExCallback::List<N>` defaults to 1 and must be a positive power of two.

| List | Buckets | List size on x64 |
| --- | ---: | ---: |
| `ExCallbackList` and each `ExWindow` filter or handler list | 1 | 32 B |
| `ExListenerList` and each `ExWidget` listener list | 4 | 56 B |

With four buckets, both registration and dispatch select the bucket using `type & 3U`.
`cbinfo->type` can carry a more specific action, such as a press or a move.
Dispatch compares the full type within the bucket, so the number of buckets does not limit the
number of event types.
Pending changes take effect when the outermost call returns, even if nested calls use other buckets.
Clearing the list and disconnecting managed links both check every bucket.

Each `ExCallback` stores its list, the address of the pointer that refers to it, the next node,
the type, the priority, and the flags.
The incoming pointer is either the bucket head or the preceding node’s `next` field.
With that pointer, `unbind()` can remove the registration without searching the bucket.
Disabling both copy and move operations keeps addresses stable and prevents duplicate links.
There is no separate `ExCallbackRef`.
To register the same function in several places at once, provide one object per registration.
To share captured state across lists, store it separately and reference it from each callback.
The owner must keep that state alive until the last call returns.

- Registration functions that take objects, such as `add(cb)`, reject empty objects and duplicates.
  In the compatibility overloads that take a function pointer and a receiver, the list allocates
  a node.
  To avoid allocations after initialization, supply a callback object prepared in advance.
- `cb.unbind()` removes the list registration and preserves the function and receiver.
  The existing `remove()` overload that takes a function and receiver removes the first match in
  dispatch order.
  It distinguishes free functions from member functions even if their addresses
  coincide.
- At equal priority, the most recently registered item runs first.
  Dispatch skips removed items immediately.
  New registrations take effect only after the outermost
  call returns.
  Removed objects can then be registered again.
  If a node is destroyed earlier, the list adjusts the current and next positions of nested calls.
  Keep the list, receiver, and captures alive until dispatch completes.
-  [ExGate](extk-1.2/libex2/excu/exlink.cpp) and timers store only call metadata for free and member
  functions.
  For a capturing lambda, they refer to the original object, which tracks the gates that reference
  it in a singly linked list.
  Adding a reference takes constant time.
  Removing one may take time proportional to the number of connections.
  Release references with `ExGate::unlink()` and `ExTimer::fini()`.
  `ExTimer::stop()` only cancels the scheduled expiration.
  Destroying the capture owner first disconnects the gates and cleans up the timer.
- `reset()` requires the callback to be off the list with no pending removal, no capture under
  construction, invocation, or destruction, and no gate or timer references to the capture.
  Destroying the owner while its capture is running terminates the program.
  Defer destruction until the call returns.
- The `ExWatch` I/O and `post()` APIs take a named callback by `ExCallback&`.
  The queue and I/O registrations borrow the address of the owner’s callback.
  Unregister it and finish all running and pending calls before reusing its storage.

Rebuild the libraries and applications together because the public object layouts have changed.
The [callback test](extk-1.2/appdemo/tests/watch_lambda.cpp) ran on Linux x86-64 with GCC, C++17,
and `-O2 -fno-rtti -fno-exceptions`.
It repeated capture construction, registration, invocation, removal, and destruction 1,000 times
with zero calls to ordinary `new` or `delete`.
The [timer test](extk-1.2/appdemo/tests/watch_timer.cpp) verifies that resetting a capture in use
fails and that destroying its owner cancels the scheduled expiration.

| x64 object size | Linux GCC | Windows MSVC |
| --- | ---: | ---: |
| Ordinary `ExCallback` before integration | 64 B | 48 B |
| Registration node plus owner of a 32 B capture before integration | 112 B | 96 B |
| `ExCallback` after list integration | 80 B | 80 B |
| `ExNotify` before call standardization | 32 B | 16 B |

Ordinary callbacks grew, while the total size of a list registration with a capture decreased.
In `appdemo`, `WndTest` and `WatchPilot` now register member functions directly for timers that
previously captured only `this`.
The timers no longer need separate capture storage.

#### 2.1.1. Call signatures and capture capacity

[ExPolyFunc](extk-1.2/libex2/excu/excallback.h) takes `Signature` and `Bytes` as template arguments.
Function and member function pointers are stored as bytes.
Each call restores the pointer type used at registration.
Using `std::invoke` for each type eliminates branches for platform-specific calling conventions.
Comparison checks the pointer type and receiver, then compares the original typed pointers.
The sender and event argument are passed using the types specified at registration.

- `ExHookProc` and `ExFlushFunc` have zero capture capacity and copy the call metadata.
  Watch queues and I/O slots reference the capture owner without extending its lifetime.
- `ExCallback` and `ExDrawFunc` limit each capture to the size of four pointers.
  `ExCallback` has a stable address for list links.
  `ExDrawFunc` supports moves and can attempt a copy into an empty target with `tryCopyFrom()`.
  Drawing captures must support nonthrowing moves.
  In [appdemo](extk-1.2/appdemo/src/view/wndmain.cpp), `toy.drawFunc` captures `this`.
- A widget drawing callback (`ExDrawFunc`) must never modify any widget.
  Read widget state and draw only within the supplied region of the canvas.
  The renderer uses the widget tree and update region during this pass.
  Change state and call `damage()` in an input handler or timer callback.
- The first argument to a watch callback is the receiving `ExWatch*`.
  The second is the payload or a `const epoll_event*`.
  During migration, legacy single-argument functions received only the second argument.

| Historical x64 size after call standardization | Linux GCC | Windows MSVC |
| --- | ---: | ---: |
| `ExCallback` | 80 B | 88 B |
| `ExDrawFunc` | 48 B | 48 B |
| `ExHookProc` and `ExFlushFunc`, each | 32 B | 32 B |
| `ExWidget` | 592 B | 592 B |

See [current type sizes](#143-current-type-sizes-and-rebuild-scope) for a separate measurement
after adding embedded destruction and reclamation links.

The same allocation test on Linux x86-64 repeated drawing capture construction, movement,
invocation, and destruction 1,000 times with zero calls to ordinary `new` or `delete`.
Size and alignment changed, so rebuild libraries and applications together using fresh object files.

#### 2.1.2. Listener bucket comparison

Before call standardization, adding buckets on Linux x86-64 increased `ExWidget` from 552 B to 576
B.
`ExCallback` remained at 80 B.
The [fixed storage test](extk-1.2/appdemo/tests/watch_lambda.cpp) registered eight types in four
buckets, dispatched them, removed individual items, and cleared the list.
Across 1,000 iterations, the test recorded zero calls to ordinary `new` or `delete`.

The benchmark reproduced the [appdemo event mix](extk-1.2/appdemo/src/view/wndmain.cpp) in
`ExListenerList` and compared it with the previous single list.
It ran on one logical CPU of a Ryzen 7 5700G under WSL Linux x86-64 with GCC 13.3, C++17,
and `-O2 -fno-rtti -fno-exceptions`.
Each callback incremented a counter and returned `Ex_Continue`.
After 10,000 warm-up calls, each run measured thread CPU time over 1 million calls.
The table gives medians from 11 runs, alternating the order of the two versions.

| Registrations and event type | Single list (ns/call) | 4 buckets (ns/call) |
| --- | ---: | ---: |
| One registration, `Ex_CbActivate` | 5.56 | 5.52 |
| Panel, four registrations, `Ex_CbActivate` | 7.13 | 5.38 |
| Main window, seven registrations, `Ex_CbActivate` | 10.00 | 8.58 |
| Main window, seven registrations, `Ex_CbLayout` | 8.71 | 6.03 |
| Main window, seven registrations, `Ex_CbGotFocus` | 8.65 | 5.73 |
| Eight types in the same bucket | 9.34 | 9.33 |

Traversal cost fell when types were spread across buckets.
The difference was small with a single registration or when all types mapped to the same bucket.
Screen update time and performance on ARM boards require separate measurements.


#### 2.1.3. Evaluating fixed pools and callback copies

The following measurements come from a prototype built outside the repository using a copy of
the [callback code](extk-1.2/libex2/excu/excallback.h).
The next section reports size and performance for the actual implementation.

**Choosing storage**

| Target | Proposed storage | Rationale |
| --- | --- | --- |
| Fixed listeners and filters | Reuse the owner’s `ExCallback` | Direct registration needs no extra slot or copy. |
| Variable numbers of listeners and handlers | One `ExCallback` pool per watch, split by type only when necessary | A common node type supports sharing, with separate capacity for critical paths. |
| `ExDrawFunc` | Keep storage in the widget | Each widget already has one. |
| `ExFlushFunc`, `ExHookProc` | Continue copying by value | The window and watch already provide storage. |
| `ExCallback` captures for watches and timers | Keep ownership with the caller | Queues, I/O slots, gates, and timers can hold references that prevent reuse. |

The four listener buckets determine which list to search.
Dividing storage by bucket as well could cause registrations to fail while other buckets had room.
Only the owning watch modifies the pool.
Other threads send requests to that watch.
The pool must outlive the registration lists and all handles.

**Copying and reclaiming slots**

- Nodes still prohibit copy construction and assignment.
  The proposed `tryAddCopy()` API copied only the target into a free slot and assigned a new type
  and priority.
  It excluded link pointers, gates, registration state, and active-call flags.
- For free and member functions, the prototype copied the call metadata.
  A type-specific copy function accepted only trivially copy-constructible and trivially
  destructible captures.
  Each copy had its own state for values captured by value.
  Pointers and references continued
  to share the objects they referred to.
  Move-only captures required direct registration by the owner.
- A removal handle held a slot address and a 64-bit generation number.
  Removal required both pool and generation to match, so stale handles failed after slot reuse.
  Linking free slots with `next` kept acquisition and release at O(1).
- The [list implementation](extk-1.2/libex2/excu/excallback.cpp) returned slots in `detach()`.
  Explicit removal, `Ex_Remove`, clearing the list, and list destruction all used this path.
  Slots removed during nested calls counted as occupied until the outermost call returned and
  the nodes detached.
  Failed registrations returned their slots.
  Batch registration either acquired every slot or rolled back the entire batch.

**Capacity and warnings**

The [popup menu](extk-1.2/appdemo/src/view/wgtmenu.cpp) registers three listeners per item.
Displaying 7 `Edit` items and 4 `Find and Replace` items together requires 33 listeners.
The prototype reserved 48 slots for popups, excluding the menu bar and other widgets.
On Linux x86-64, each 96 B slot held an 80 B `ExCallback`, an 8 B pool pointer, and an 8 B
generation number.
With 32 B of pool metadata, the total was 4,640 B.
Each externally stored handle added 16 B.
These figures cover the popup pool alone.
Peak usage for the entire application can differ.

- Each pool records a warning when usage first reaches `N - N / 5`.
  Usage must fall to 70% or less to enable another warning.
  A 48-slot pool warns at 39 occupied slots and rearms at 33 or fewer.
- Registration updates only current and peak usage, the failure count, and usage at the warning.
  The watch writes the warning to a fixed-length buffer at a safe point.
  The test triggered two warnings by reaching 39 slots, dropping to 33 or fewer, and reaching
  39 again.
- A full pool rejects new registrations without falling back to the heap.
  It preserves existing registrations and increments the failure count.
  The existing `void` registration functions cannot report failure, so callers need a separate
  API that returns a result.

**Registration and removal costs**

The benchmark ran on one logical CPU of a Ryzen 7 5700G under WSL Linux x86-64 with GCC 13.3,
C++17, and `-O2 -fno-rtti -fno-exceptions`.
It registered items of equal type and priority in `ExCallback::List<4>` and removed them in
reverse order.
Each run measured 131,072 registration and removal pairs, singly or in groups of 32.
The table gives median elapsed times over 11 runs after warm-up, excluding log output.
Separate registration and removal timings for groups of 32 include timer overhead.

| Method | Single (ns/pair) | Add 32 (ns/item) | Remove 32 (ns/item) | Both, 32 (ns/pair) |
| --- | ---: | ---: | ---: | ---: |
| Reuse owner’s node | 6.53 | 3.17 | 3.69 | 6.13 |
| Existing `emplace()` and removal by priority | 19.80 | 8.18 | 11.83 | 19.40 |
| Copy member function into pool | 11.32 | 5.13 | 6.76 | 10.62 |
| Same pool with peak tracking and warning checks | 11.39 | 5.58 | 6.29 | 10.81 |
| Copy 16 B capture into pool with warning checks | 13.97 | 6.30 | 10.64 | 13.27 |

In groups of 32, copying a member function with warning checks took about 44% less time than
the existing allocation path and about 76% more time than reusing the owner’s node.
Separate allocation measurements recorded zero calls to ordinary `new` or `delete` during pool
registration and removal.
When insertion had to pass 64 higher-priority nodes in the same bucket, a single pool registration
and removal pair took 82.64 ns.
Priority insertion and cleanup after changes during dispatch still take linear time.

A second test used a 48-slot pool to register three types in each of 11 lists, then clear them all.
It ran 10,000 cycles per run for 11 runs.
Median times were 665 ns for the existing method and 387 ns for the pool.
The test excluded widget creation and rendering.
On that host, writing a [default log entry](extk-1.2/libex2/excu/exdebug.cpp) to `/dev/null`
took about 488 ns.
Output latency on the target device and performance on ARM boards require separate measurements.

Managed [ExLink](extk-1.2/libex2/excu/exlink.cpp) connection state and popup
widget arrays still require separate allocations.
Eliminating these allocations requires additional design work.

#### 2.1.4. Test results for the initial separate pools

[ExCallbackPool](extk-1.2/libex2/excu/excallback.h) preallocates slots inside the pool object.
[ExCallbackPoolBase](extk-1.2/libex2/excu/excallback.cpp) manages free slots and generation numbers.
`tryCopyFrom()` copies only the call target into an empty object.
Ordinary copy construction and assignment remain disabled.
`ExDrawFunc` also supports this form of copying.
The direct and compatibility registration APIs remain available.

The table shows the separate pools in [appdemo](extk-1.2/appdemo/src/watch.h) before integration.
Section 2.1.8 describes the current configuration.
Other watches do not automatically acquire pools.
On Linux x86-64 with GCC, each slot occupied 96 B.
Each pool needed 128 B for its name,
statistics, watch link, and other metadata.
The pools together occupied 20,992 B.
Each separately stored handle took 16 B.

| Type | Slots | Warn at | Rearm at or below | Linux x86-64 size |
| --- | ---: | ---: | ---: | ---: |
| Listener | 128 | 103 | 89 | 12,416 B |
| Popup-only listener | 48 | 39 | 33 | 4,736 B |
| Filter | 16 | 13 | 11 | 1,664 B |
| Handler | 16 | 13 | 11 | 1,664 B |
| Command callback, Linux only | 4 | 4 | 2 | 512 B |

A pool attached to a watch accumulates warnings and reports them in one line before the next wait.
A standalone pool reports warnings immediately.
Both format messages in a stack buffer.
If no slot is free or the target cannot be copied, registration returns an empty handle and
increments the failure count.
`ExCallbackBatch` rolls back all registrations if any step fails or the batch remains uncommitted.
Avoid dispatching events on the same watch during batch registration.

The [popup menu](extk-1.2/appdemo/src/view/wgtmenu.cpp) and
[settings widget](extk-1.2/appdemo/src/view/wgtsetup.cpp) use batch registration.
Under Xvfb, tests opened and closed the popup 20 times and the settings widget 3 times for each
renderer, Cairo and EXGL.
The initial listener count was 53.
Nested popups used 33 slots in a separate pool.
In both tests, closing the widgets restored the original usage.
With 30 popup slots already occupied, a batch of 21 triggered a warning at 39 and failed on the
next registration after reaching 48.
Rollback released all 18 new entries and preserved the
original 30.

The implementation was measured on the same Linux host under the conditions in the preceding
section.
Timings include warning checks and exclude deferred log output by the watch.

| Method | Single (ns/pair) | Add and remove 32 (ns/pair) | Dispatch 32 (ns/item) |
| --- | ---: | ---: | ---: |
| Reuse owner’s node | 6.85 | 6.32 | 2.81 |
| Existing `emplace()` and removal by priority | 25.17 | 20.98 | 2.91 |
| Copy member function into pool | 12.53 | 11.90 | 2.85 |
| Copy 16 B capture into pool | 14.40 | 13.60 | 2.95 |

The [allocation test](extk-1.2/appdemo/tests/watch_lambda.cpp) recorded zero calls to ordinary
`new` or `delete` over 1,000 registration and removal cycles.
Direct registration costs the least for an object registered once and used repeatedly.
The pool avoids allocations when copying, registering, and removing callbacks.
Legacy function-pointer registration, managed connections, and popup widgets can still allocate.

#### 2.1.5. Replacing call targets and deferring removal

Use `ExCallback::rebind()` to change the processing step while keeping the registration.
For registrations copied into a pool, use `ExCallbackHandle::rebind()`.
Replacing a free or member function during execution lets the original call run to completion.
The next call uses the replacement, even when nested inside the original call.
Registration order and pool generation stay unchanged.
`Ex_Remove` removes the same registration.

Replacement fails for a capture that is executing or referenced by a gate or timer.
Trying to reuse a node pending removal triggers one warning.
Reuse remains blocked until the
outermost call returns.
Check `registered()` and `pendingRemoval()` for the current state.
[Development Note 10][listener-review] describes replacement order and regression test results.

[listener-review]: extk-1.2/docs/devnote/en/10_ExListenerList_Intrusive_List_Review.md#34-replacing-the-callback-target-at-runtime

#### 2.1.6. Watch callbacks and direct calls

The I/O and posting APIs in [ExWatch](extk-1.2/libex2/excu/exwatch.h) now take `ExCallback&`.
Stage 1 removed `ExInlineNotify`.
Stage 2 removed `ExNotify` and single-argument registration.
Only tests comparing earlier versions still use the registration API from the old headers.
Rebuild libraries and applications together because public type sizes changed.

-  `ioAdd(cb, fd)` and `ioMod(cb, fd)` arrange for dispatch to call `cb(watch, &event)`.
  Several descriptors on one watch can share a callback.
  Linux and Windows both reject duplicate registrations.
  Use `ioMod()` to replace a registration.
  If the registration changes during dispatch, an `Ex_Remove` returned by the previous call leaves
  the new registration intact.
- `post(cb, payload)` and `Post{cb, payload}` copy only two pointers.
  The sender checks only the callback address and the separate `watchReady` byte.
  Calling `rebind()` on the receiving watch changes the target even for calls already queued.
  Never execute the same capture concurrently on multiple receiving threads.
- Before reusing storage, stop senders, unregister the callback, process or cancel queued work,
  and wait for running calls to return.
  `registered()` and `pendingRemoval()` describe only list membership.
  The queue does not track callback lifetime.
- When A calls B directly, B’s current target runs on the same thread.
  If A forwards B’s return value unchanged, the list dispatching A applies `Ex_Remove` to A.
  The owner must match argument types, manage lifetimes, and prevent call cycles.
  [Development Note 10](extk-1.2/docs/devnote/en/10_ExListenerList_Intrusive_List_Review.md)
  gives examples of delegation and target replacement.

These measurements used WSL Linux x86-64, GCC 13.3, C++17, and epoll during callback migration.
Both stages predate caller-supplied watch storage.

| Object | Stage 1 | Stage 2 |
| --- | ---: | ---: |
| `ExCallback` | 80 B | 80 B |
| `ExWatch::Post` | 40 B | 16 B |
| Entire `Inbox` | 1,696 B | 928 B |
| One I/O slot | 72 B | 48 B |
| `ExWatch` object | 456 B | 624 B |
| `ExIoHandle` | 320 B | 416 B |
| `WatchPilot` | 1,584 B | 1,392 B |

Dedicated callbacks handle wakeups and timerfd events.
The watch, queue, and 16 slots shrank from 3,304 B to 2,320 B, excluding the event array and
externally owned callbacks.
Each `ExIoHandle` grew by 96 B, so the extra space for 11 handles exceeds the 984 B saving.
Evaluate actual handle counts before considering a lighter internal call path.

On [Windows](extk-1.2/libex2/excu/exwatch_w32.cpp), core watches support up to 64 slots.
A watch that runs modal loops reserves one slot for native messages, leaving up to 63 slots.
In both cases, one slot holds the wake handle.
Each wait keeps handles, slot numbers, and generation numbers on the stack for nested calls.

The [watch tests](extk-1.2/appdemo/tests/watch_runtime.cpp) measured no allocations or releases
during single and batch posting with epoll, timerfd, or ppoll on Linux.
The [registration and delegation tests](extk-1.2/appdemo/tests/watch_lambda.cpp) ran on
Linux x86-64 and Windows x64 with MSVC.
Both platforms reported zero `new` and `delete` calls over 1,000 I/O registration, replacement,
and removal cycles.
Linux fb0 tests with Cairo and EXGL verified 512 replies and a load of 14 per watch for both
single and batch posting.

The [posting benchmark](extk-1.2/appdemo/tests/watch_post.sh) ran three times on WSL Linux x86-64
with GCC 13.3 and `-O2`, without CPU pinning.
Each run repeated posting and processing on the same thread 2,048 times.
The table gives median CPU time per post for single-argument functions in stage 1 and
`ExCallback` registrations in stage 2.

| Consecutive calls to `post()` | Stage 1 (ns/post) | Stage 2 (ns/post) |
| --- | ---: | ---: |
| 1 | 1,438 | 1,469 |
| 8 | 200 | 197 |
| 32 | 63 | 61 |

Single calls took slightly longer in stage 2, while consecutive calls took slightly less time.
The measurements show no consistent speedup.
Object size, alignment, actual load, and latency on 32-bit and ARM boards need separate checks.

#### 2.1.7. Callback ownership in other applications

In [appdemo2](extk-1.2/appdemo2/src/watch.h), `gWatchGui` uses one pool for listeners and filters.
Buttons sharing a target each use one slot.
Initialization reports registration failures to its caller.
A handle removes the temporary input
filter.
Input recording, pointer display, dragging, and the main handler use directly registered callbacks
stored in their owning objects.
A local command handler outlives the main loop.
The application checks for remaining registrations
at shutdown.

[appkodi](extk-1.2/appkodi/src/player.h) forwards playback changes and errors directly to member
callbacks.
Host input in [apptetris](extk-1.2/apptetris/src/gameview.cpp), the
[editor](extk-1.2/extkbldr/src/editwin.cpp), previews, and generated projects retains lifetime
tracking and checks whether each member function connects successfully.
[ExDoc](extk-1.2/libex2/exux/exdoc.h) disables copying because it owns
the root destruction listener.
Managed connections, widget creation, strings, and application data can still allocate separately.

#### 2.1.8. One callback pool per GUI thread

The watch classes in [appdemo](extk-1.2/appdemo/src/watch.h) and
[appdemo2](extk-1.2/appdemo2/src/watch.h) derive directly from `ExWatch`.
In both applications, `WndMain` owns the animation timer and the values shown on screen.
`WatchApp` handles common I/O and timers.
`WatchGui` handles widget callbacks and drawing.
See the [animation](extk-1.2/docs/devnote/en/11_Window_Message_Thread_Design.md#5-animation-updates)
section for details on passing updates between threads.
Set the capacity with the template argument of the `cbpool` member in `WatchGui`.
Omitting the capacity, as in `ExCallbackPool<ExCallback>`, selects 256 slots.
Worker watches do not automatically acquire pools.
I/O callbacks receive an `ExWatch*`.
The caller retains the `ExCallback` and registers it by reference.

- Only registrations copied into `gWatchGui` share pool slots.
  Each widget keeps its listener buckets, and each window keeps its own filter and handler lists.
  Directly registered members and callbacks borrowed by timers, I/O, and `post()` consume no slots.
- Initialization prepares the slots.
  At runtime, acquisition and return use the head of the free
  list.
  The search for an insertion point and the order of dispatch are unchanged.
  The tests did not measure changes in dispatch speed.
-  One pool tracks usage and warnings across all types.
  When the pool is full, copy registration fails for every type without a heap fallback.
  Each [popup menu](extk-1.2/appdemo/src/view/wgtmenu.cpp) item needs three registrations.
  The batch limit remains 16 items or 48 registrations, independent of pool capacity.
  On Linux x86-64 with GCC, `ExCallbackBatch<48>` occupies 784 B.
  A batch of 256 takes 4,112 B.
- The same thread manages the pool and its registration lists.
  Finish all calls and deferred removals and stop using handles before destroying the pool.
  On Linux, [appdemo](extk-1.2/appdemo/src/appdemo.cpp) uses `WatchGui::cbcmdline[4]`.
  Its four callbacks handle, in order, `halt`, the pair `dp` and `dprint`, the pair `enum` and
  `scrcap`, and finally `cov`.
  [watch.h](extk-1.2/appdemo/src/watch.h) defines the `WatchGui` constructor.
  The command handlers are `static` functions in `appdemo.cpp`.
  `run_window()` uses `tryCopyFrom()` to set each array element’s target and registers the
  element directly in the command list.
  The fourth callback, `cmdline_coverage`, uses a separate list to test dispatch order,
  target replacement, early termination of traversal, and removal.
  On registration failure or normal shutdown, `unbind()` removes each registration and
  `reset()` clears its target.
  Both applications check for occupied slots and remaining command registrations at shutdown.

The comparison used WSL Linux x86-64, GCC 13.3, C++17, `-O0`, Cairo, X11, and Xvfb.
Sizes are `sizeof` values for the watch that ran the GUI at the time, then named `WatchApp` and now
named `WatchGui`.
Peak usage comes from `stats().peak` on the shared pool.

| Application and test | Slots | Separate pools | Shared pool | Saving | Peak slots |
| --- | ---: | ---: | ---: | ---: | ---: |
| appdemo, `halt` after startup, 3 copied commands | 212 | 21,808 B | 21,296 B | 512 B | 62 |
| appdemo, `halt` after startup, 4 direct commands | 212 | 21,808 B | 21,616 B | 192 B | 59 |
| appdemo2, register filter and remove with Esc 24 times | 184 | 20,512 B | 20,256 B | 256 B | 121 |

Total slot counts matched the earlier Linux configuration.
Adding four command callbacks as members of `appdemo`’s `WatchGui` increased the total by 320 B.
The four direct registrations occupied zero shared slots, reducing peak usage by three in this test.
Each slot took 96 B.
Pool metadata, including alignment padding, took 128 B per pool.
Both applications ended the tests with zero occupied slots and zero registration failures.
The `appdemo` peak excludes nested popups.
Measure peak concurrent usage separately on the target board.

The default 256-slot pool occupied 24,704 B in this test.
The boundary test filled 205 slots to trigger the warning, reduced usage to 179 slots, and
verified that the warning could fire again.
A full pool rejects registrations even on a different list.
Returning a slot allows reuse, and an older handle cannot remove a new registration.

### 2.2. Communication and load balancing between watches

[ExWatch](extk-1.2/libex2/excu/exwatch.cpp) accepts callback and payload addresses from multiple
producers in a FIFO with a single consumer.
`init(n, stacksize)` allocates 64 slots internally.
With [caller storage](extk-1.2/docs/refdoc/en/api/ExWatch.md#init), choose the I/O and queue
capacities independently with `ExWatch::Storage<IoSlots, Posts>`.
`Posts` must be a power of two from 1 to 64 and defaults to 64.
Give each watch its own storage and keep its address stable until `fini()` succeeds.
A 64-bit mask tracks free slots and lets a producer reserve a whole batch in one operation.
The low seven bits of a ring entry distinguish an empty cell (0) from the first slot ID (1–64).

Shutdown rejects new posts and waits for active producers before releasing wake resources and
detaching the queue.
Linux signals an `eventfd`.
Windows uses a manual-reset event protected by a mutex.
Producers reserve slots without a mutex and coalesce wakeups.
The build requires always-lock-free 64-bit atomics.
Contention can still increase the number of retries and delivery latency without a fixed bound.

- Send one item with `post()` or an entire batch with `postBatch()`.
  The watch accepts or rejects the whole batch.
  `postOverflows()` counts submissions rejected for lack of space.
  The caller must handle rejected commands.
- `ExWatch::Latest<T>` protects one snapshot with a lock.
  Overwriting an unread value with `publish()` increments `replacements()`.
  A periodic consumer calls `take()` to retrieve a new value.
  Publishing a snapshot bypasses the FIFO and leaves the watch asleep.
- Before initialization, set the per-turn callback limit with `setPostBudget()` and the number
  of callbacks between timer checks with `setTimerCheckInterval()`.
  Both accept 1 to 64 callbacks and default to 64 and 8, respectively.
  Neither setting changes the queue capacity.
- The sender owns the callback and payload.
  At shutdown, stop sending and wait for the receiving watch's `fini()` to succeed before reuse.
- Manage [ExWatchGroup](extk-1.2/docs/refdoc/en/api/ExWatch.md#exwatchgroup) on one thread.
  Assign each new I/O registration to the watch with the lowest total cost.
  Return the cost after failed registration or removal.
  The group neither migrates existing descriptors nor rebalances them by CPU use.

### 2.3. I/O registration and timers

The watch reserves I/O slots and event buffers at initialization.
On Linux, epoll uses two slots for wakeup and timer events.
The ppoll backend uses one for wakeup.
A Windows watch also reserves one slot for wakeup.
[ExTimer](extk-1.2/libex2/excu/extimer.cpp) stores its own parent and child links.
An intrusive red-black tree orders timers by deadline and caches both ends.
Timers with equal deadlines fire in registration order.
Looking up the earliest deadline takes O(1).
Insertion and deletion each take O(log n) worst case.

| API | First deadline | Missed periods |
| --- | --- | --- |
| `start(ms, repeatMs)` | Round the current time down to milliseconds and add the delay. | Retry at the next tick. |
| `startUs(us, repeatUs)` | Add a microsecond delay to the current time. | Skip missed periods and keep the original phase. |
| `startAt(deadline, repeatUs)` | Use an absolute time on the `ExGetTickCount()` clock. | Same as `startUs()`. |

A zero repeat interval selects a one-shot timer.
The microsecond APIs return `false` on failure and preserve the current schedule.
Windows reads `QueryPerformanceCounter` and rounds handle waits up to milliseconds.
A microsecond deadline does not guarantee microsecond callback latency.
[Note 18](extk-1.2/docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md)
compares costs by insertion position and repeat period.

### 2.4. Headless builds and fixed buffers

The console app [appcore](extk-1.2/appcore/SDD.en.md) uses `libec2` to test communication.
The GUI example [appdemo](extk-1.2/appdemo/SDD.en.md) uses `libex2` for input and rendering.
Connect them over TCP to see transmit counts, receive counts, and round-trip times in appdemo.

[core.mk](extk-1.2/libex2/core.mk) selects the watch and I/O sources for `libec2`.
Since `libex2` compiles the same sources, link only one library into each executable.
On Linux, run `make -C libex2` from `extk-1.2/` to build both libraries.
Run `make libec2` or `make libex2` in that directory to build one.
`appcore` links against `libec2`, and GUI apps link against `libex2`.
Apps that use common widgets, including `appdemo2` and `appcai`, also link against `libexux`.
Run `make libexux` to build both `libex2` and `libexux`.

Both libraries share [ExStream](extk-1.2/docs/refdoc/en/api/ExStream.md#preparebuffers)
byte rings, packet metadata, and output limits.
The [stream tests](extk-1.2/appdemo/tests/stream_fixed.cpp) check that even an empty datagram
occupies a slot and that `ENOBUFS` leaves queued data intact.
UDP defaults to 8 KiB and 64 output slots, byte streams to 64 KiB, and TCP to 256 KiB.
The default datagram input capacity is 64 KiB.
Supply arrays in `ExStream::Buffers` to avoid heap allocation during buffer preparation.
The [storage tests](extk-1.2/appdemo/tests/stream_storage.cpp) check that overlapping or
undersized replacement buffers leave existing arrays and usage counts intact.
A send cycle yields after 64 KiB or 64 write attempts, whichever comes first.
Linux schedules a retry when a stream yields before the next write notification.
The [watch tests](extk-1.2/appdemo/tests/watch_common.cpp) check delivery after an exception and
exclude stopped workers from load balancing and posting.

Both apps use [`RequestWindow`](extk-1.2/appcore/src/protocol.h).
Record requests only after a successful send.
Match the session, sequence, size, and timestamp.
TCP replies must arrive in order.
For UDP, a later reply cannot extend the deadline of an
earlier unanswered request.
A response from a previous session cannot complete a new request after reconnecting.
The [integration tests](extk-1.2/appdemo/tests/coretest.cpp) cover deadline boundaries, missing
replies, and duplicates.

Windows sockets retain `WSA_FLAG_OVERLAPPED` and use `WSAEventSelect` for readiness.
[ExStream](extk-1.2/libex2/excu/exstream.cpp) rechecks selected directions after a mask change.
When a framer frees space in a full byte ring, reading resumes on the next turn.

Run `make sdk-core` from `extk-1.2/` to package the Linux and Windows core sources.
See the [source SDK guide](extk-1.2/libex2/SDK.en.md) for standalone builds and distribution checks.

### 2.5. Connection changes during a callback

One read can yield several frames, and the first callback can close and reopen the stream.
[ExGate](extk-1.2/docs/devnote/en/16_ExGate_Design.md) detects a target destroyed during a call.
[ExStream](extk-1.2/libex2/excu/exstream.cpp) compares `attachment` before and after the callback.
Processing of the old connection stops even if the new one uses the same object address.

The [stream tests](extk-1.2/libex2/exux/tests/stream.cpp) distinguish reopening at end of file
from closing inside a callback.
Each [datagram](extk-1.2/docs/devnote/en/15_ExStream_Design.md) retains the destination it had
when queued, so `setPeer()` affects subsequent packets.
The operation timeout error `EX_TIMEDOUT` is distinct from an idle notification.

## 3. Renderers and image decoders

### 3.1. Renderer selection

On Linux, `make appdemo` in `extk-1.2/` builds EXGL with the default `CONF_CAIRO=n`.
Run `make appdemo CONF_CAIRO=y` to build the Cairo version.
Run `make -C appdemo both` to build both configurations in sequence with the same `libex2`.
On Windows, appdemo always uses `libex2`.
In MSBuild, `/p:CONF_CAIRO=n` (the default) selects EXGL.
Passing `/p:CONF_CAIRO=y` adds Cairo to the app only.
The [EXGL build rules](extk-1.2/libex2/exgl.mk) rebuild affected files when SIMD
options change.

EXGL implements the drawing operations needed by the demo on the CPU.
It requires no OpenGL context.
The build generates bitmap glyphs and the app loads them at startup.
Generating the default image pack requires libpng on the build host.
Check the licenses of the libraries and fonts you ship for each configuration.
The [EXGL guide](extk-1.2/appdemo/EXGL.en.md) covers limits on shapes, glyphs and region storage.

### 3.2. Decoder behavior

| Format | Behavior | Rationale |
| --- | --- | --- |
| [PNG](extk-1.2/libex2/extk/exim-io-png.cpp) | Preserve the file’s color values and premultiply by alpha once. | Forcing display gamma to 1.0 darkens the background. The decoder also avoids forcing 2.2 on every image. |
| PNG transparency | Expand `tRNS` to alpha and skip compositing against `bKGD`. | The background is known only at draw time. |
| [BMP](extk-1.2/libex2/extk/exim-io-bmp.cpp) | Support uncompressed 8-, 16-, 24- and 32-bit images. Handle row order separately from height. | A size query and a full decode must agree even for a negative height. |
| [JPEG](extk-1.2/libex2/extk/exim-io-jpg.cpp) | Isolate error recovery per call and reject truncated files. | Concurrent loads cannot share a global recovery buffer. |
| [GIF](extk-1.2/libex2/extk/exim-io-gif.cpp) | Place the first GIF87a or GIF89a frame on the logical screen and handle transparency and interlacing. | Widgets and image packs need only a still image. |
| [TIFF](extk-1.2/libex2/extk/exim-io-tiff.cpp) | Read the first page of Classic TIFF. Handle uncompressed, PackBits, and LZW data, including horizontal differencing for 8-bit LZW. | EXGL and Cairo use the same pixels without an external decoder. |

The BMP and JPEG decoders expand rows to 32 bits per pixel, working backwards in place.
The PNG decoder reuses output rows for interlaced images.
JPEG retains half-size decoding in both dimensions and rejects progressive images.
The GIF decoder limits input from the start of the file through the end of the first image data
and the 32-bit output buffer to 64 MiB each.
A [metadata query](extk-1.2/docs/refdoc/en/api/ExImage.md#load) checks the logical screen size,
the first image rectangle, the active color table, and the minimum LZW code size.
The decoder checks pixels only on a full load and skips all later frames.
It does not play animations or write GIF files.

For Classic TIFF, the decoder checks the tags in the first image file directory (IFD) and the
byte ranges of the strips.
It supports 1-, 2-, 4-, and 8-bit grayscale and palette images and 8-bit channels for RGB and RGBA.
It reads single or multiple strips with contiguous channels per pixel and handles orientations 1–4.
It multiplies straight colors by alpha once and preserves premultiplied colors.
The input file and the 32-bit output buffer each have a 64 MiB limit.
Each uncompressed source row is limited to 1 MiB.
The decoder accepts up to 1,024 entries in the first IFD and 65,536 strips.
It does not support page selection or TIFF output.

We compared [S01051.PNG](extk-1.2/appdemo/res/img/S01051.PNG) with the image loaded directly by
Cairo 1.18.0 on WSL Linux x86-64 with libpng 1.6.43.
Out of 1024×640 pixels, the number of mismatches fell from 654,532 to zero.
This confirms color preservation for this test image.

### 3.3. EXGL image pack and optional decoders

The [host tool](extk-1.2/appdemo/tools/exgl_images.cpp) loads both backgrounds with `ExImage`
and writes premultiplied ARGB32 pixels to a single file.
On little-endian devices, the [reader](extk-1.2/libex2/exgl/exglpack.cpp) checks the `XGI1`
signature, image count, size and checksum of each entry, and end of file.
Pixel data is limited to 64 MiB in total.
At startup, the reader allocates one buffer per `ExImage` and reads directly into it.
If loading fails, it frees all buffers allocated for that load.

| Option | EXGL Default | Rationale |
| --- | --- | --- |
| `CONF_IMM_PACK` | `y` | Reads two backgrounds in `.images` next to the executable. |
| `CONF_IMM_BMP` | `y` | Can be used without external decoder. |
| `CONF_IMM_PNG` | `y` | When turned off, both PNG reading and saving will fail. |
| `CONF_IMM_JPEG` | `y` | You can disable this decoder because the default resources contain no JPEG images. |
| `CONF_IMM_GIF` | `y` | EXGL and Cairo use the same built-in GIF decoder. |
| `CONF_IMM_TIFF` | `y` | EXGL and Cairo read `.tif` and `.tiff` files with the built-in TIFF decoder. |

Build with `CONF_IMM_PACK=n` to load the original files.
In this mode appdemo requires both BMP and PNG decoders.
`CONF_IMM_GIF=n` and `CONF_IMM_TIFF=n` exclude their respective decoders on the target.
The host tool `exgl_bake` can store the first GIF frame and the first TIFF page in `XGI1`
regardless of these settings.
The default pack contains just the original BMP and PNG images.

In Visual Studio 2022 and 2026, [exgl_bake](extk-1.2/mkcore/msvc/exgl-project.props) and
libcairo ([VS2022](extk-1.2/build-vs2022/libcairo/libcairo.vcxproj) and
[VS2026](extk-1.2/build-vs2026/libcairo/libcairo.vcxproj)) reference the `libpng` project directly
so the PNG headers are ready before compilation.

The fb0 release build on WSL Linux x86-64 linked `libex2` statically.
Excluding the loader and virtual DSO, `ldd` listed four shared libraries for the default executable
at the time (`libstdc++`, `libm`, `libgcc_s`, and `libc`).
The two 1024×640 backgrounds occupied 5,242,920 bytes in the image pack.
The font pack occupied 31,557 bytes.
The image pack takes more space than the original BMP and PNG files but saves decoding
on the device.
With decoders enabled, the [pack test](extk-1.2/appdemo/tests/image_pack.cpp) compares every pixel
of both backgrounds, rejects a damaged pack, then reuses the same image objects.

### 3.4. Renderer support in libexux

[libexux](extk-1.2/libex2/exux/Makefile) now builds with EXGL regardless of `CONF_CAIRO`.
[ExBasic](extk-1.2/libex2/exux/exbasic.h) provides properties, events, and the drawing entry point.
`ExLabel` handles image placement and text, which [ExButton](extk-1.2/libex2/exux/exbutton.h)
inherits.
The XML `<Button>` tag uses `ExXmlButton`, a direct subclass of `ExBasic`.
The app uses [AppGl](extk-1.2/appcommon/appgl.h) in a Cairo build and uses `ExglCtx` directly
in an EXGL build.

[ExTextLayout](extk-1.2/libex2/exux/extextlayout.cpp) and
[appdemo2’s Cairo renderer](extk-1.2/appdemo2/src/view/drawing.cpp) use
[HanShape](extk-1.2/libex2/exux/exhanshape.cpp) inside `libexux` to lay out modern Hangul,
Latin letters, and digits from left to right.
[Paragraph layout](extk-1.2/libex2/exux/extextblock.cpp) uses ICU to identify break opportunities
and paragraph direction.
It maps the glyphs in each directional run to the original byte positions in visual line order.
Both map the NFC text used for display to the original grapheme boundaries that ICU identifies
when calculating caret and selection positions.
Supported FreeType fonts use glyph indices and positions.
EXGL font packs use Unicode code points to look up bitmaps.

The following design decisions and measurements date from the separate Cairo and EXGL builds.

In the initial EXGL build, 18 of 27 source files failed to compile.
Separate build rules and public headers allowed products with fixed labels to select EXGL.
The Cairo configuration retained FreeType and ICU for text input and editing.

| Component | Decision at the time |
| --- | --- |
| [Button](extk-1.2/libex2/exux/exbutton.cpp) | Each widget caches its most recent glyph layout in Cairo. |
| [List view](extk-1.2/libex2/exux/exlistview.cpp) | Use the model index modulo the visible row count as the cache slot. Scrolling one row replaces only the newly visible row. |
| [EXGL configuration](extk-1.2/libex2/exux/exux2.h) | Include only buttons, button groups, layouts and list views. Load bitmap fonts before the main loop. |
| Surfaces, input, XML and builder | Keep Cairo. appdemo2, apptetris, appkodi and extkbldr also link against Cairo. |

The former Cairo glyph layout cache compared UTF-8 text and font objects.
It skipped failed layouts and used temporary objects for text longer than 256 bytes.
The current [font helper](extk-1.2/libex2/exux/exlabel_p.h) uses EXGL and `ExRes`.

EXGL's `XGT1` pack stores regular glyphs at 14 and 15 px and bold glyphs at 16 px.
The same core distinguishes this format from appdemo's `XGF1`.
[Opaque fills](extk-1.2/libex2/exgl/exglblend.h) use SSE2 or NEON to write groups of 16
and 4 pixels, then handle the remaining pixels in scalar C++.
At the time, object layouts differed between renderers, so each program linked libraries
with matching configurations.

#### 3.4.1. Widget rendering measurements

The benchmark used one logical CPU on a Ryzen 7 5700G, WSL Linux x86-64, GCC 13.3 `-O2`,
and an 800×480 in-memory canvas.
After 130 warm-up frames, we measured 12 runs of 220 frames each, or 3,000 for the single button.
The table reports medians in µs per frame and excludes window presentation and input processing.

| Scene | Original Cairo | Cairo with caching | EXGL |
| --- | ---: | ---: | ---: |
| One button | 14.80 | 2.88 | 1.69 |
| 24 buttons | 361.18 | 72.40 | 41.01 |
| 10 rows of Korean text | 209.17 | 58.97 | 55.30 |
| Scroll 10 visible rows of 110 Korean text rows | 212.71 | 82.18 | 55.06 |
| 10 empty rows | 29.09 | 27.86 | 20.57 |
| 10 rows of ASCII text | 134.32 | 70.90 | 52.53 |

Cairo produced pixel-identical output before and after caching in all six scenes.
EXGL differs from Cairo in glyph placement and kerning.
In a separate run with glibc allocation counters, the Cairo allocation count for 24 buttons
fell from 1,344 to 48 per frame.
EXGL made no measured allocations over 100 redraws of each prepared scene.
These results exclude model changes, widget creation, arbitrary user callbacks and
board-level costs.

#### 3.4.2. Standard widgets and generated screen code

The [class hierarchy](extk-1.2/docs/refdoc/en/api/ClassHierarchy.md#libexux) describes inheritance.
Runtime parent links determine containment.
`ExContainer` lays out child widgets when its size changes.
Detaching a button from a panel preserves its image and text properties inherited from `ExLabel`.
`ExButton::id` is a numeric command ID, and `ExBasic::getId()` returns a string widget ID.

| Stage | Required behavior | Source |
| --- | --- | --- |
| XML loading | Screen tags use `ExLabel::createImage()` for `<Image>` and `ExLabel::create()` for `<Label>`. Image declarations in `<Resources>` register resources. | [Widget registry](extk-1.2/libex2/exux/exbasic.cpp) |
| Property assignment | Assign the radio group before setting the selected state. XML attribute order does not affect group membership. | [Document loader](extk-1.2/libex2/exux/exdoc.cpp) |
| Event binding | Select the factory from `ExClass::cppFactory`. Generated handlers take `ExBasic& sender, int32 value`. When merging existing user files, update `override` to match the active events. | [Code generator](extk-1.2/libex2/exux/excodegen.cpp) · [Generated code tests](extk-1.2/extkbldr/test/gen_main.cpp) |
| File replacement | Stage changed files and backups first. Replace files individually. If a later replacement fails, try to restore earlier files in reverse order and report any rollback errors. | [Project saves](extk-1.2/libex2/exux/exproject.cpp) |

Each file replacement is atomic.
A group of replacements can fail partway through.
[appkodi](extk-1.2/appkodi/src/settings.cpp) builds the full settings string before
calling [`exWriteTextFile()`](extk-1.2/libex2/exux/exproject.h) to replace one file.
The [builder tests](extk-1.2/extkbldr/test/run.sh) also check that a failed build of a generated
app does not launch an older executable.

### 3.5. Caller-owned GUI storage

Choose capacities and decide how to handle exhaustion before the main loop.
The caller retains ownership of all borrowed buffers.

| Resource | Setup | Runtime behavior |
| --- | --- | --- |
| [Widget name](extk-1.2/docs/refdoc/en/api/ExWidget.md#init) | Call `bindNameBuffer()` before assigning the first name. | A failed `setName()` preserves the previous name. |
| [Widget reclamation](extk-1.2/docs/refdoc/en/api/ExWidget.md#destroy) | Register a return function with `setReclaimer()`. | Reuse the slot when that function runs. Calling `destroy()` alone does not release it. |
| [Region](extk-1.2/docs/refdoc/en/api/ExRegion.md#exregion) | Bind `Storage<N>` to an empty region. | Check `overflowed()`. `getRects(out, capacity, required)` never exports a partial result. |
| [Image](extk-1.2/docs/refdoc/en/api/ExImage.md#init) and [canvas](extk-1.2/docs/refdoc/en/api/ExCanvas.md#init) | Supply the address, byte count, and stride in `ExImage::Buffer`. | Resizing stays within the initial canvas dimensions. |
| [EXGL fonts](extk-1.2/libex2/exgl/exglfont.h) | Bind a pack with `exglLoadFonts(data, bytes)` and check labels with `exglHasGlyphs()`. | Keep the pack intact until all drawing ends and `exglFreeFonts()` returns. |

[Destruction notifications](extk-1.2/libex2/extk/exwidget.cpp),
[window detachment, and deferred collection](extk-1.2/libex2/extk/exapp.cpp) use separate links
embedded in each object.
Reentrant collection during subtree destruction or an X11 close callback cannot reclaim the sender
before notification ends.
Objects created with `create()` still follow the original deletion rules.

`ExRegion::Storage<N>` holds two arrays of `N` rectangles each.
[Region operations](extk-1.2/libex2/extk/exregion.cpp) scan the Y boundaries
and X intervals in order.
Each sweep reads one array and writes to the other, then switches their roles.
XOR combines both inputs directly, and `shrink()` reads translated coordinates without a copy.
Even an intermediate overflow clears the destination and sets the error flag.
If caller-supplied storage for `canvas->update` overflows, the
[renderer](extk-1.2/libex2/extk/exrender.cpp) repaints the entire extent.
If fixed storage for `painted` overflows, the renderer returns the entire extent.
When the shared pool cannot supply an exact region, `ExWindow::render()` returns `1`.
Check the result [before presenting](extk-1.2/docs/refdoc/en/api/ExCanvas.md#framefailed).
Temporary allocations in Cairo require separate handling.

On Linux, `mbs2wcs()` and `wcs2mbs()` write directly into caller buffers for UTF-8 and `CP_ACP`.
Check other code pages and APIs returning string objects separately for allocations.

### 3.6. Matching drawing and input coordinates

`CONF_X11` selects the Linux output path, and `CONF_CAIRO` controls Cairo use in each app.
See [Cairo settings by app](README.en.md#cairo-settings-by-app) for defaults and scope.
Use `make -C appdemo both` from Section 3.1 to compare the two appdemo builds.
[appdemo2](extk-1.2/appdemo2/Makefile) draws with Cairo by default (`y`).
With `n`, EXGL draws the screen and `ExglPresenter` transfers updated regions on Linux.
Both apps update widget state outside drawing callbacks.

| Boundary | Behavior | Implementation or test |
| --- | --- | --- |
| Pixels and clipping | EXGL writes pixels synchronously. Invalidate cached alpha information after another drawing object modifies the same buffer. Read the current pixel address and stride again after a canvas change. | [Context](extk-1.2/libex2/exgl/exglctx.cpp) · [App adapter](extk-1.2/appcommon/appgl.cpp) |
| Stroke edges | Adding an off-canvas segment must preserve the pixels covered by the original stroke at the edge. | [Rasterizer](extk-1.2/libex2/exgl/exglraster.cpp) · [Pixel tests](extk-1.2/appdemo/tests/render_exgl.cpp) |
| fb0 rotation | In appdemo, rotations of 90 or 270 degrees swap the width and height. Rotated pixels and damage regions use the same output coordinates. | [Output](extk-1.2/appdemo/src/lcdout.cpp) · [Memory tests](extk-1.2/appdemo/tests/render_fb0.cpp) |
| Text input | The appdemo2 user editor shares `NameLayout` for drawing the name, hit testing, and positioning the input method cursor. The output stage updates the input method position. | [User editor](extk-1.2/appdemo2/src/view/wgtuseredit.cpp) · [Output stage](extk-1.2/appdemo2/src/lcdout.cpp) |
| X11 display and input | Check pending input even when the damage region is empty and no pixels need transfer. The editor tests resizing, presentation, and queued input separately. | [Editor X11 tests](extk-1.2/extkbldr/Makefile) · [Queued input tests](extk-1.2/extkbldr/test/x11_queued.cpp) |

## 4. ExImage and EXGL bitmap operations

### 4.1. Responsibilities and implementation

[ExImage](extk-1.2/libex2/extk/eximage.h) manages pixel buffers and file I/O.
EXGL uses the address of an `ExImage` as a surface.
[ExglSurface](extk-1.2/libex2/exgl/exglsurface.h) creates surfaces and manages references.
Use `ExImage::fill()` to initialize every pixel.
The [EXGL box and transfer functions](extk-1.2/libex2/exgl/exgl.h) take image references and
process pixels directly in [exglbitmap.cpp](extk-1.2/libex2/exgl/exglbitmap.cpp).
Disabling copy and move preserves buffer ownership and the image address.
[Bitmap views](extk-1.2/libex2/exgl/exglbitmap.h) distinguish read-only sources from writable
destinations.

A bitmap view provides the pixel address, width, height, and stride.
The view borrows the buffer for the duration of the call without taking ownership.
Always compute row addresses using `bpl`.
Shrinking an EXGL back buffer preserves its stride.
The [EXGL renderer](extk-1.2/libex2/exgl/exglraster.cpp) handles damage regions, origin shifts and
half-pixel interpolation.

| Operation | Implementation | Preserved behavior |
| --- | --- | --- |
| `exglBitmapBlit()` · `Copy` | Clip the transfer to both images and call `memcpy()` per row. | The default mode copies all four channels. All modes skip overlapping buffers. |
| `exglBitmapBlit()` · `Alpha` | Copy the alpha channel. | Preserve destination RGB. |
| `exglBitmapBlit()` · `Over` | Use [exglBlendComposite()](extk-1.2/libex2/exgl/exglblend.h) for general compositing. | Use premultiplied ARGB32 and handle transparent, opaque, and binary alpha separately. |
| `ExglCtx::drawImage()` | Use the `Over` row routine at integer coordinates and the original size. | Apply the canvas origin, clip, and damage region. Use nearest-neighbor sampling when scaling. |
| `exglBitmapFill()` | Clip the box to the destination. | `Replace` writes all four channels by default. `Rgb` preserves alpha, and `Alpha` preserves RGB. `AlphaOr` replaces RGB and combines the two alpha values with a bitwise OR. |
| `exglBitmapFill()` with two values | Write the inside and outside in one pass. | An empty box or one entirely outside the image applies the outside value to the entire image. |
| `exglBitmapDrawBox()` | Draw a one-pixel border inside the clipped box. | Replace all four channels. A 1×1 box draws one pixel. A single row or column draws a line. |
| `preMultiply()` | Scale RGB with [exglScale()](extk-1.2/libex2/exgl/exglpixel.h). | Restore the original alpha to avoid multiplying it by itself. |

An empty box selects the entire image for single-value fills and the image border for outlines.
A valid box entirely outside the image leaves the pixels unchanged in both cases.

`exglBitmapBlit()`, `ExglCtx::drawImage()`, and EXGL image compositing check both buffers.
They skip transfers when the buffers overlap, including row padding.
`Ex_IMAGE_DIRECT_555` and `Ex_IMAGE_DIRECT_444` use 16 bits per pixel for stride calculations.

Changing only alpha can leave color components larger than alpha.
In image compositing, capping each sum at 255 prevents carries between channels.
Use `applyOpacity()` to scale alpha and RGB together when reducing the opacity of an entire image.
The scalar path skips transparent pixels and copies opaque pixels directly.
Only read-only resources cache classifications for transparent, opaque or binary alpha.
Writes by `ExImage` and the EXGL functions invalidate this classification on the destination.
Keep images writable if external code modifies `bits` directly.

`ExglOperator::Clear` retains a fraction of the original pixel according to the global alpha.
Both `ExglCtx::paint()` and `ExglCtx::paintWithAlpha()` support linear gradients with up to eight stops.

For [gradients and glyphs](extk-1.2/libex2/exgl/exglraster.cpp), a source channel at most
equal to alpha A can receive at most 255−A from the destination.
`exglOverPremultiplied()` uses ordinary addition in this case.
EXGL premultiplies gradient table entries and checks solid text colors once per mask.
Images and text colors outside that range retain saturating addition.

### 4.2. Comparing prototype implementations

We pinned the benchmark to CPU 8 on a Ryzen 7 5700G running WSL Linux x86-64 and used
GCC 13.3 `-O2`.
Each of nine runs processed a 1024×640 ARGB32 buffer 20 times.
The table shows median time per operation, excluding buffer allocation and decoding.
Scalar builds used `-DEXGL_SCALAR -fno-tree-vectorize`.

| Implementation | Operation | Original ExImage (µs) | Shared prototype (µs) |
| --- | --- | ---: | ---: |
| Scalar C++ | Row copy | 234.8 | 88.2 |
| Scalar C++ | Random alpha blending | 2,296.7 | 1,251.9 |
| Scalar C++ | 90% transparent pixels | 1,020.0 | 1,221.1 |
| Scalar C++ | Opaque image, no prior classification | 261.6 | 1,226.2 |
| SSE2 | Random alpha blending | 2,221.3 | 257.2 |
| SSE2 | 90% transparent pixels | 893.9 | 261.9 |

Skipping transparent pixels reduced scalar time to 852.8 µs for the 90% transparent case.
The final implementation kept row copies and the scalar branches for transparent and opaque pixels.
When the source is opaque and the global alpha is 255, the renderer can use `memcpy()`.

These isolated operations were measured outside the repository.
[appdemo background rendering](extk-1.2/appdemo/src/view/wndmain.cpp) uses `exglBitmapBlit()` and
`ExglCtx::paintWithAlpha()`, so full-screen performance needs a separate measurement.

### 4.3. appdemo after the migration

We used GCC 13.3 and pinned both fb0 release builds to CPU 8 on a Ryzen 7 5700G running WSL Linux
x86-64.
Both EXGL configurations used the same decoder and `EXGL_SIMD=auto`.
The [benchmark](extk-1.2/appdemo/tests/render_bench.sh) drew each scene 96 times per run on an
800×480 in-memory canvas.
The table reports the median of the five run medians.

| Metric | EXGL before migration | EXGL after migration |
| --- | ---: | ---: |
| Full-screen rendering | 855.7 µs | 760.2 µs |
| Image scene rendering | 199.3 µs | 144.2 µs |
| Stripped statically linked executable | 351,224 bytes | 355,320 bytes |
| Allocations and frees over 64 full-screen redraws | 0 and 0 | 0 and 0 |

All pixels matched in the EXGL frames we compared.
The timings exclude transfer to a physical display and do not measure performance on the board.
Even if you build both configurations, deploy only the libraries and executable you need.

## 5. Verification and remaining work

Run the decoder, renderer and watch regression tests from `extk-1.2/` on Linux x86-64.

```bash
out="$PWD/out/rel"
make -j6 -C appdemo both CONF_X11=n RELEASE_BUILD=y OUTDIR="$out" \
    CONF_IMM_PNG=y CONF_IMM_JPEG=y
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
for mode in epoll ppoll timerfd; do
    bash appdemo/tests/watch_test.sh "$mode"
done
```

The [decoder test](extk-1.2/appdemo/tests/image_decode.cpp) uses real backgrounds and generated
samples.
The [renderer test](extk-1.2/appdemo/tests/render_test.sh) also checks EXGL image output.
Both configurations built for fb0 and X11 on WSL.
The decoder passed ASan and UBSan checks.

The [bitmap tests](extk-1.2/appdemo/tests/image_bitmap.cpp) check strides, boundary coordinates,
alpha preservation, and allocation counts during writes.
ASan and UBSan covered scalar C++, packed operations, and SSE2.
AArch64 NEON output was compared in QEMU.
Sections 12 and 13 cover Windows tests and outstanding checks.
Display, touch input, and performance still need testing on ARM hardware.

The [GUI storage tests](extk-1.2/appdemo/tests/gui_storage.cpp) cover overflow, full repaint,
renaming, type bucket collisions, and nested collection.
The [font tests](extk-1.2/appdemo/tests/render_font.cpp) cover borrowed packs and UTF-8 conversion.

Object layouts have changed for `ExWatch`, `ExTimer`, `ExModalCtrl`, `ExRegion`, `ExCanvas`,
`ExWidget`, and `ExWindow`.
Replacing a shared library alone can leave incompatible objects in the same process.
Rebuild the app, libraries, and plug-ins with matching headers and deploy them together.

## 6. C++ RTTI and exception handling

### 6.1. Build options and scope

The [common build settings](extk-1.2/libex2/profile.mk) apply to static and shared libraries
and applications.
Both options default to `y` regardless of the renderer.
Use the same settings for all libraries and applications that share a class hierarchy.
Changing either option recompiles the C++ objects even if you reuse the output directory.

Run this command from `extk-1.2/` on a Linux host.

```sh
make -j8 appdemo CONF_RTTI=n CONF_EXCEPTIONS=n RELEASE_BUILD=y
```

| Setting | GCC | MSVC |
| --- | --- | --- |
| `CONF_RTTI=n` | `-fno-rtti` | `/GR-` |
| `CONF_EXCEPTIONS=n` | `-fno-exceptions` | `/EHs-c-`, `_HAS_EXCEPTIONS=0` |

[ExObject](extk-1.2/libex2/excu/exobject.h) uses `ExTypeInfo` for `ExIsType()` and `ExIsBase()`,
so both functions work with C++ RTTI disabled.
In MSBuild, specify `/p:CONF_RTTI=n /p:CONF_EXCEPTIONS=n` for the `appdemo` project.
Before deploying with other libraries, rebuild with matching headers and compiler settings.

### 6.2. Error handling

- [exassert2()](extk-1.2/libex2/excu/exdebug.h) reports internal errors and terminates the process.
  It no longer throws a string.
- The [settings parser](extk-1.2/appdemo/src/env.cpp) ignores malformed numbers and values
  outside the allowed range.
  [Startup code](extk-1.2/appdemo/src/appdemo.cpp) checks that all required resources load
  and the workers start successfully.
  On failure, it releases the resources acquired so far and returns `EXIT_FAILURE`.
  The entry point includes a `catch` block only when exceptions are enabled.
- The `create()` functions of `ExImage`, `ExWindow`, and `ExWidget` return `nullptr` if they
  cannot allocate storage for the object.
  Strings, containers, and managed connections have their own internal allocation constraints.
  Disabling exceptions does not guarantee recovery from every allocation failure.
  Design callbacks that run in the main loop to avoid throwing exceptions.
- Error recovery in the libpng and libjpeg decoders works independently of C++ exceptions.

### 6.3. Linux test results

The fb0 release builds used GCC 13.3 with `-O2` on x86-64 Linux under WSL.
The table shows executable sizes after statically linking `libex2` and running GNU `strip -s`
on builds from the same source.

| RTTI | Exceptions | Cairo (bytes) | EXGL (bytes) |
| --- | --- | ---: | ---: |
| On | On | 416,760 | 359,416 |
| Off | On | 412,664 | 351,224 |
| On | Off | 400,296 | 342,952 |
| Off | Off | 392,104 | 334,760 |

The test cycled through all four configurations in one output directory, then restored the
first configuration and rechecked the sizes.
With either renderer, each configuration produced 512 replies in the single-post watch test
and 512 in the batch test.
With both options off, static and shared fb0 builds passed the checks for the `ExWindow`
type and its inheritance from `ExWidget`.
Both renderers returned exit code 1 when required resources were missing.
The shared X11 build also passed the watch tests with both options off.
These tests do not open an X11 display.

The epoll, ppoll, and timerfd configurations passed the watch, timer, and inline callback tests.
The single-post and batch tests each recorded zero allocations and zero frees during measurement.
These counts exclude work outside the measured intervals and do not cover external libraries.

## 7. Windows Unicode builds and UTF-8

The Visual Studio 2022 and 2026 projects for `libex2` and `appdemo` use `Unicode` and `/utf-8`.
The [entry point](extk-1.2/appdemo/src/appdemo.cpp) converts the `wWinMain` command line to UTF-8.
It preserves the public argument types of `ExApp::init()` and keeps the strings alive until exit.

The [module path code](extk-1.2/libex2/excu/exmodule.cpp) calls `GetModuleFileNameW()`.
The application does not truncate [resource](extk-1.2/appdemo/src/res.cpp) or configuration
file paths to a fixed length.
Conversions for GDI font names, shared memory names, and debug output use fixed buffers.
[Window titles](extk-1.2/libex2/extk/exwindow.cpp) shorter than 512 bytes use a fixed buffer.
Longer titles use the existing string conversion routine.

The [native character input handler](extk-1.2/libex2/extk/exwproc.cpp) saves a pending UTF-16 high
surrogate separately for each window.
When the pair is complete, it passes a single code point to the filter and handler.
Losing focus or destroying the window clears the pending surrogate.
An `ExMsg` posted directly carries the code point unchanged.

On Windows with code page 949, the default Debug build and a Release build with RTTI and
exceptions disabled both linked successfully in Visual Studio 2026 x64.
The [Unicode tests](extk-1.2/appdemo/tests/unicode_win32.cpp) covered Hangul, emoji, combining
characters, invalid UTF-8 and UTF-16, window titles, interleaved character input across windows,
fonts, and shared memory.
A separate test covered saving and reading INI files with Hangul and emoji, loading fonts,
and initializing the background image.
The tests did not cover execution under Visual Studio 2022, real IME composition, the target
display, or touch input.

## 8. Shared image file input

[ExImage::loadFd()](extk-1.2/docs/refdoc/en/api/ExImage.md#loadfd) accepts a Linux file
descriptor or a synchronous Windows file handle as an `ExIoFd`.
`load(path, query)` selects the format by extension, opens the file once, and calls `loadFd()`.
Separate function names avoid ambiguity on Windows when passing `nullptr` as a handle or path.

The caller owns the file.
`loadFd()` decodes from the beginning and attempts to restore the original file position,
even after a query or a failure.
Do not pass a pipe or use the file concurrently with another thread that shares its position.
The JPEG decoder reads from the same handle using `jpeg_source_mgr` and a 4,096-byte input buffer.
For GIF, pass `Ex_IMM_GIF`.
The decoder uses a 4,096-byte input buffer to read small data blocks together.
For TIFF, pass `Ex_IMM_TIFF`.
The decoder locates each strip relative to the beginning of the file.
Load images during initialization because pixel storage and external decoders allocate memory.

The [image tests](extk-1.2/appdemo/tests/image_decode.cpp) compared pixels loaded by path and
by handle on Linux with Cairo and EXGL and on Windows with Cairo.
They checked the file position after queries and failures and covered truncated input,
large JPEG comments, and invalid formats.
The Cairo decoder tests also passed under ASan and UBSan on Linux.
On Windows, both methods loaded a PNG from a path longer than 260 characters containing
Hangul and emoji.

## 9. Basic image operations and output

The [ExImage and EXGL notes](extk-1.2/docs/devnote/en/09_ExRender_With_ExImage_And_EXGL.md)
describe input, memory layout, compositing paths, and measurement conditions.
Both builds share the [basic operations](extk-1.2/libex2/exgl/exglbitmap.cpp).

- `getPixel()`, `setPixel()`, and `fill()` use premultiplied ARGB32 values as stored.
  Convert straight colors once with `ExImage::premultiplyArgb()`.
  `exglBitmapFill()` combines the existing and input alpha with a bitwise OR only in `AlphaOr` mode.
- `makeTrans()` accounts for the original alpha when comparing RGB color keys.
  `applyOpacity(128)` multiplies each of the four channels by 128/255.
  Grayscale conversion, color inversion, and flipping operate in place.
- `scaleFrom()` fills the destination using nearest-neighbor sampling of the source region.
  `rotateFrom()` rotates in multiples of 90 degrees.
  Both functions require the caller to supply a separate destination buffer.
- PNG output accepts a path or an open file.
  Keep PNG encoding outside the main loop because it requires a row buffer and libpng workspace.
  `savePngFd()` writes from the current file position and leaves the file open.

In the [benchmark](extk-1.2/docs/devnote/image/summary.csv), direct and surface compositing
produced identical output bytes for the same image with mixed alpha values.
Full scenes showed [pixel differences](extk-1.2/docs/devnote/image/quality.csv), so check
both text and shapes before deployment.

## 10. ExThread lifetime and module paths

In the two-thread
[model](extk-1.2/docs/devnote/en/11_Window_Message_Thread_Design.md#4-implemented-architecture),
the initial thread handles common I/O with `exWatchMain`.
`ExApp::runGui()` binds `exWatchDisp` and `exWatchLast` to a separate GUI thread.
The GUI thread manages window and widget lifetimes, modal loops, display updates, and GUI timers.
Neither loop holds the other loop's lock while waiting for it to finish.
Shutdown requests reach `setHalt()` even when the queue is full.
`libec2` has no GUI thread and sets `exWatchDisp` to `nullptr`.

The [ExThread interface](extk-1.2/libex2/excu/exthread.h) and
[implementation](extk-1.2/libex2/excu/exthread.cpp) leave the lifetimes of thread objects and
callback receivers to the caller.
For a joinable thread, the same owner creates the thread and later waits for it to exit.
The destructor does not wait automatically.

| State | Entry condition | Return to `Idle` |
| --- | --- | --- |
| `Borrowed` | `ExModule::init()` registers the Main Watch. | `ExModule::fini()` unregisters it. |
| `Joinable` | The owner creates a joinable worker thread. | The owner's `join()` succeeds. |
| `Detached` | The owner creates a detached thread. | The worker finishes its last access to the object. |

For a detached thread, `Idle` means the library has finished using the object.
Use `Joinable` if you must also wait for the operating system to finish thread cleanup.
`ExWatch::fini()` asks a secondary watch to stop and releases its resources after a successful join.
If the worker tries to join itself, `fini()` returns `false` and the owner must retry cleanup.

- The creating thread records the handle and thread ID.
  A startup mutex ensures that the worker function sees the initialized values.
  On Windows, the creator closes the handle for a detached thread.
  The Main Watch keeps a duplicate handle that refers to the same thread even when used from
  another thread.
- On Windows, `join()` returns `false` on timeout and retains the handle.
  Linux ignores `wait` and lets the owner retry if `pthread_join()` fails.
  A stack size of zero in `create()` selects the operating system default.
  Setting `stacksize`, the second argument of `ExWatch::init()`, to zero uses the current thread.
- `Proc` stores the function pointer in fixed storage and invokes it with its original type.
  If the function takes a pointer to a derived thread class, `Proc` checks that the thread object
  and the callback receiver are the same object.
  A `thread_local` pointer tracks registration without a separate TLS key.
- The system clock reports nanoseconds since the Unix epoch.
  `ExTimeVal` stores seconds in a 64-bit field.
  Use `ExGetTickCount()` to measure elapsed time.
  The library no longer provides `ExIsValidAddress()`, which always succeeded on Linux.

[ExModule](extk-1.2/libex2/excu/exmodule.h) stores the executable’s full path in a fixed buffer
on the first successful lookup.
`ExModule::max_path` sets the buffer size to 512 bytes including the terminating NUL.
The lookup fails if the original path on Linux or the UTF-8 path on Windows exceeds 511 bytes.
The cache stores no partial path.
The next call retries the lookup.
All threads share the same buffer.
`getName()`, `getPath()`, and `getFullPath()` return `std::string_view` values for the filename,
directory, and full path.
All three views remain valid after `fini()`.
The directory view has no terminating NUL.
All three functions return an empty view on failure.
Path joins use [ExPath::separator](extk-1.2/libex2/excu/explat.h).
After conversion to UTF-8,
[Windows paths](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file)
use backslashes and retain the separator at the drive root.
Linux treats only forward slashes as separators and preserves backslashes in filenames.
Registration and deregistration logs use the same path.
On Linux, `init()` rejects a `std::string_view` containing an embedded NUL.
It copies a nonempty path for logging and keeps the copy until `fini()`.
The `max_path` limit does not apply to this path.
On Linux with an empty view and on Windows, the logs use the executable’s full path.

`ExModule::init()` returns `false` on failure.
`ExApp::init()` has no return value and terminates the process if registration fails.
Rebuild the libraries and applications together because the thread and watch object layouts changed.
The [regression tests](extk-1.2/appdemo/tests/thread_runtime.cpp) check thread states, retries,
TLS, and log output on both operating systems.

### 10.1. A shared recursive mutex implementation

[exthread.h](extk-1.2/libex2/excu/exthread.h) provides threads, locks, and a signal counter.
`ExWatch` uses [ExEvCnt](extk-1.2/libex2/excu/exthread.cpp) for its `evWake` signal counter.
[ExEvent](extk-1.2/libex2/exux/excore.h) identifies the type of event emitted by a widget.
Thread startup, watches, and message queues use `ExMutex` for recursive locking.
Rebuild the libraries and applications together because object sizes and symbols changed.

- The [implementation](extk-1.2/libex2/excu/exthread.cpp) uses `PTHREAD_MUTEX_RECURSIVE` on Linux
  and `CRITICAL_SECTION` on Windows.
  Recursion requires no separate condition variable.
  The library neither allocates nor frees memory for individual lock operations.
- The address of a TLS variable identifies the owning thread even before `ExThread` registration.
  Ownership checks read an atomic variable.
  The recursion count changes only while the lock is held.
  The native mutex synchronizes access to shared data.
- `trylock()` returns without waiting.
  If a thread attempts to unlock a mutex it does not own, `exassert` reports the error and
  the unlock operation returns `false`.
  `ExAutoLock` terminates the process if locking or unlocking fails, even in release builds.
  Callers that need to recover from a failure must lock and unlock directly and check the results.
- The owner must release all locks before the thread exits.
  Destroy the mutex only when no thread is using it or waiting for it.
  [ExMsgFifo](extk-1.2/libex2/extk/exmessage.cpp) uses a scope guard and releases the queue lock
  before processing Windows messages.
-  [ExMsgFifo](extk-1.2/libex2/extk/exmessage.h) now copies messages.
  `post()`, `seekMessage()`, and `getMessage()` return a `bool` indicating success.
  A successful lookup or removal copies the message into the caller’s `ExMsg&` before unlocking.
  The `u64[2]` array holds 16 bytes of additional data.
  A full queue reclaims slots with expired receivers and preserves the order of remaining messages.
  `ExPostMessage()` coalesces wakeups while a wake request for the queue is pending.
  The copy survives slot reuse.
  The owner manages the lifetime of external pointers in the message.
  [Regression tests](extk-1.2/libex2/exux/tests/connection.cpp) cover wraparound and receiver
  expiry.

The benchmarks ran on a Ryzen 7 5700G with GCC 13.3 `-O2` on x86-64 Linux under WSL and
Visual Studio 2026 x64 Release `/O2` on Windows.
Each thread incremented a shared integer 200,000 times.
Each run reports elapsed nanoseconds divided by the total number of increments.
The table reports the median of seven runs.
In the recursive test, one thread locked twice and unlocked twice per increment.
In the contention test, two threads each acquired the same lock once per increment.

| Environment | Implementation | Object size (B) | Single thread | Recursive | Contended |
| --- | --- | ---: | ---: | ---: | ---: |
| Linux | Original `ExMutex` | 104 | 22.54 | 39.55 | 22.82 |
| Linux | Original mutex in `ExThread` | 40 | 12.10 | 19.57 | 34.91 |
| Linux | Integrated `ExMutex` | 56 | 13.09 | 23.04 | 43.01 |
| Windows | Original `ExMutex` | 16 | 614.72 | 1226.90 | 4196.79 |
| Windows | Original mutex in `ExThread` | 40 | 8.26 | 12.68 | 9.90 |
| Windows | Integrated `ExMutex` | 56 | 9.13 | 15.81 | 12.34 |

The original Windows object sizes exclude the resources used by the kernel mutex.
Tracking ownership and recursion adds 16 bytes compared with the original mutex in `ExThread`.
The new mutex reduced single-threaded locking costs on both platforms compared with the
original `ExMutex`.
On Linux, the cost rose when two threads competed continuously for a short critical section.
Thread scheduling also affects these results.
They do not measure watch response times or throughput on an embedded board.

## 11. Registering nested modal loops and handling responses

The GUI build includes [modal types](extk-1.2/libex2/extk/exmodal.h) and the
[nested loop](extk-1.2/libex2/extk/exmodal.cpp).
In the console library `libec2`, `ExWatch` holds no modal state.

**Only the watch responsible for the GUI may enter a modal loop**

When `exWatchDisp` is set, only that watch may enter `beginModal()` and `runModal()`.
The Main Watch handles the GUI unless a separate GUI thread takes over with its own watch.
An auxiliary watch cannot consume pending GUI messages.
A standalone loop without a designated watch still checks thread and lock ownership.

In GUI builds, [ExWatch](extk-1.2/libex2/excu/exwatch.h) registers each stack-allocated
`ExModalCtrl` only once.
Call `beginModal()` to register it, display the widget, then call `runModal()` to wait.
If the initial focus callback has already responded, `runModal()` returns immediately.
If an error causes an early return before the loop starts, the control object's destructor
removes the registration.

Give the responder a copy of the `ExModalHandle` identifying the watch and registration number.
Only the first response from `endModal()` or `cancelModal()` takes effect, even across threads.
The innermost call returns first, regardless of which call receives a response first.
Each call removes only its own registration.
Keep the watch alive until the responder finishes.
The caller manages the lifetime of the object referenced by the response pointer.
The global modal control functions and the compatibility API for responding with a control
object pointer have been removed.
Use the same watch to register, run, answer, and cancel a modal loop.
`ExWatch` contains the message handler and modal stack, and `ExModalEnd` records the exit state.
Read the final response from the `ExModalResult` returned by `runModal()`.
`ExMainLoop()` and `ExQuitMainLoop()` start and stop the application loop.

The default depth limit is eight levels, including the main loop.
The constructor lets you change the limit.
The watch warns the first time usage reaches 80% and rejects registrations beyond the limit.
Synchronous [ExDialog](extk-1.2/libex2/exux/exdialog.cpp) sessions use the caller's stack.
`exec(ExWatch&, ExWidget*)` fails before displaying the dialog if the watch differs from
`exWatchDisp`, which manages the input queue and display updates.
`accept()` and `reject()` respond using the watch and handle stored in the synchronous session.
Asynchronous sessions share eight slots per thread and release their slot before invoking
the completion callback.
`openInline()` stores small captures inline.
Constructing a `std::function` for `open()` and running user callbacks can allocate memory.

The [watch tests](extk-1.2/appdemo/tests/watch_runtime.cpp) and
[dialog tests](extk-1.2/libex2/exux/tests/dialog.cpp) check that nested loops return in the correct
order and that subsequent calls can reuse the available slots.
Rebuild the libraries and applications together because the layouts of `ExWatch` and
`ExModalCtrl` changed.

### 11.1. Dispatch and return from nested calls

[One GUI iteration](extk-1.2/docs/devnote/en/img/22-02-gui-dispatch.svg) processes up to
64 messages and invokes up to 64 due timers.
If messages remain, the loop checks I/O with a zero timeout.
Section 2.2 describes the separate dispatch limit for posted watch callbacks.

| Condition | State preserved | Related code |
| --- | --- | --- |
| The X11 message queue fills | appdemo2 retries pending input first. If one input method commit produces several characters, the remaining characters stay ahead of later input. | [Input handling](extk-1.2/appdemo2/src/watch.cpp) · [X11 tests](extk-1.2/libex2/exux/tests/appdemo2/x11.cpp) |
| A handler dispatches another message | On return, restore the previous `exmsg` if the receiver is still alive. Double-click detection uses input timestamps and accounts for rollover of 32-bit millisecond values. | [Window procedure](extk-1.2/libex2/extk/exwproc.cpp) |
| A focus listener changes or clears focus | A change to `focusRevision` stops the previous traversal and preserves the listener’s choice. | [Focus changes](extk-1.2/libex2/extk/exwindow.cpp) · [Tests](extk-1.2/libex2/exux/tests/focus.cpp) |
| An asynchronous completion callback opens the next dialog | Release the session slot first so the completion callback can reuse it. | [Asynchronous completion](extk-1.2/docs/devnote/en/13_Async_Popup_Completion.md) |

## 12. Build and runtime tests on Windows

Tests ran on 2026-12-26 on Windows 11 Pro x64 (build 26300.10253, code page 949).
The tests used a separate copy of the source at commit `ecb1dbd` plus working tree changes.
No output from earlier builds was reused.
The toolchain was Visual Studio Community 2026 with MSBuild 18.13.2 and MSVC 14.52.

### 12.1. Build configuration

The results for the 13 projects below predate the switch to EXGL as the default renderer.
Section 12.3 covers build and runtime tests after the switch.

In Developer PowerShell for Visual Studio 2026, use `extk-1.2/` as the working directory.
Run the build with RTTI and exceptions disabled in a separate source copy to keep its outputs
separate from those of the default configuration.

```powershell
$solution = 'build-vs2026\extk-1.2-vs2026.sln'
foreach ($config in 'Debug', 'Release') {
    MSBuild.exe $solution /m:6 /p:Configuration=$config /p:Platform=x64 /v:m
    if ($LASTEXITCODE -ne 0) { throw "Build failed for $config" }
}
```

```powershell
MSBuild.exe build-vs2026\extk-1.2-vs2026.sln /t:appdemo /m:6 /p:Platform=x64 `
    /p:Configuration=Release /p:CONF_RTTI=n /p:CONF_EXCEPTIONS=n /v:m
```

| Target | Configuration | Result |
| --- | --- | --- |
| [Full solution](extk-1.2/build-vs2026/extk-1.2-vs2026.sln) | x64 Debug and Release | Both configurations built all 13 projects. |
| appdemo and its dependencies | x64 Release, RTTI and exceptions disabled | The build linked successfully. The compiler logs for appdemo and libex2 showed `/GR-` and `/EHs-c-`. |

The default builds included appdemo, appdemo2, apptetris, and extkbldr.
Each configuration produced one C4244 warning and one C4996 warning in `libex2`.

### 12.2. Runtime coverage and results

The [appdemo2 runtime test](extk-1.2/libex2/exux/tests/appdemo2/win32.cpp) was built with MSVC
and run against the Debug and Release builds of appdemo2.
Both builds passed the following checks.

- Check that the command pipe belongs to the launched process, then resize the window
  from 800×480 to 736×416.
- Open the list view, send Shift+Tab, and check Hangul `WM_CHAR` input, accumulated wheel input,
  and mouse capture release.
- Save a screenshot and text to Unicode paths and verify that the process exits normally after
  a shutdown request.

The following tests were built and run separately with MSVC x64 Debug.

| Tests | Verified behavior and conditions |
| --- | --- |
| [Thread](extk-1.2/appdemo/tests/thread_runtime.cpp) and [timer](extk-1.2/appdemo/tests/watch_timer.cpp) | Thread lifetime, timers, and nested modal loops |
| [Callback](extk-1.2/appdemo/tests/watch_lambda.cpp) and [dialog](extk-1.2/libex2/exux/tests/dialog.cpp) | Lambda captures, registration after removal, the callback pool, and `testDialog()` invoked from a separate entry point |
| [Unicode](extk-1.2/appdemo/tests/unicode_win32.cpp) and [IME](extk-1.2/libex2/exux/tests/win32/ime.cpp) | Character conversion, simulated IME composition, and focus handling |
| [Text](extk-1.2/libex2/exux/tests/win32/text.cpp) | Events, UTF-8, Hangul input, and layout in `extk-1.2/appdemo2/` with `/Zc:lambda` enabled |
| [Bitmap](extk-1.2/appdemo/tests/image_bitmap.cpp) and [decoder](extk-1.2/appdemo/tests/image_decode.cpp) | Pixel operations, BMP, PNG, JPEG, and long Unicode paths in an empty working directory |

Items 02, 13, and 14 in Section 13 describe the issues found during watch load testing.
This test run did not cover Visual Studio 2022, MSYS2, real IME composition, touch devices,
or how the other three applications render their windows.

### 12.3. Retesting after EXGL became the default renderer

In Visual Studio 2026, the full solution, including `libex2_exgl` and `exgl_bake`, built
successfully in x64 Debug and Release.
The runtime test copied only `appdemo.exe`, `appdemo.fonts`, and `appdemo.images` into an
empty directory with Hangul in its name and launched the executable there.
In both configurations, the application created a window and exited with code 0 after a
close request.
Additional Debug builds covered the Cairo renderer and EXGL with the original image files.
The appdemo Release build of the Visual Studio 2022 solution used the v145 toolset from
Visual Studio 2026.
The v143 toolset from Visual Studio 2022 remains unverified.

## 13. Open issues for libex2

The original work items keep their numbers and priorities from the 2026-12-26 review.
These numbers identify open checks independently of the delivery order of the storage, timer,
and GUI changes.

### 13.1. P0 · Shutdown, event delivery, and resource exhaustion

- **01 · Nested shutdown on Linux**
  [ExQuitMainLoop()](extk-1.2/libex2/extk/exapp.cpp) stops the watch on the GUI thread.
  On the same thread, it calls `setHalt()` if posting `WM_QUIT` fails.
  The [split-thread test](extk-1.2/appdemo/tests/watch_gui.cpp) fills all 256 internal messages
  and all 64 post slots before requesting shutdown.
  The single-thread Linux fb0 test also destroys the main window with both queues full.
  The inner modal call exits first and the main loop then returns successfully.

- **02 · Registration changes on Windows**
  The [Windows backend](extk-1.2/libex2/excu/exwatch_w32.cpp) wakes on registration changes.
  Removal waits for the active wait to finish.
  On Windows hardware, measure add, replace, and remove latency and check for stale callbacks.

- **04 · Recover from exhaustion of the shared EXGL region pool**
  Intersecting 17 vertical and 16 horizontal strips exceeds the limit of 256 rectangles per
  block in the [shared pool](extk-1.2/libex2/extk/exregion.cpp).
  If capacity runs out during rendering, skip [presentation](extk-1.2/appdemo/src/lcdout.cpp)
  for that frame and rebuild visibility and private canvases on the next call.
  The main window retries even without new input.
  Consecutive failures double the idle wait limit from 16 ms up to one second.
  Check pixels outside the clip and input responsiveness on the target board after recovery.

- **13 · Native messages under continuous internal traffic**
  [dispatch()](extk-1.2/libex2/extk/exmodal.cpp) also checks the Windows
  queue during internal dispatch.
  Replenish 64 and 128 messages continuously in separate tests.
  Verify input, nested modal responses, and shutdown without a fallback timer.

### 13.2. P1 · Runtime allocation and latency

- **06 · Prepare lifetime tracking before the first focus change**
  The [focus path](extk-1.2/libex2/extk/exwindow.cpp) reserves 256 slots per thread.
  [Candidate selection](extk-1.2/libex2/extk/exfocus.cpp) traverses the tree twice.
  In the original test, the first pass over 32 widgets and the root allocated 1,320 bytes in
  33 calls.
  The second pass allocated nothing.
  Prepare [ExLife](extk-1.2/libex2/excu/exlink.cpp) state during initialization.
  Check allocation counts on both passes, including nested calls and target destruction.

- **07 · Bound work per ExStream send cycle**
  Each call has byte and write-attempt limits.
  Measure maximum I/O and timer latency on the device while multiple senders refill their queues.

- **14 · Watch capacity and reinitialization on Windows**
  Both platforms share initialization checks.
  On Windows hardware, repeat zero-capacity and
  duplicate initialization tests, recovery after failure, wakeup, shutdown, and reinitialization.

### 13.3. P2 · Platform parity and performance

- **10 · Posting between watches on Windows**
  [ExWatch](extk-1.2/libex2/excu/exwatch.h) shares `post()`, `postBatch()`, and `ExWatchGroup`.
  Repeat concurrent posting, ordering, batch rejection, slot reuse, and shutdown on
  Windows hardware.

- **11 · Load balancing**
  [ExWatchGroup](extk-1.2/libex2/excu/exwatch.cpp) selects the lowest total registration cost.
  Mix callbacks of different durations with equal registration counts.
  Compare timer latency and measurement overhead before basing new assignments on observed load.

- **12 · Timer latency on the board**
  The cost of middle insertions in [TimerSet](extk-1.2/libex2/excu/extimer.cpp) has decreased.
  [Tests](extk-1.2/docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md#4-performance-comparison)
  in development note 18 report the host measurements.
  Record the active timer count, fraction of middle insertions, and turns that process 64 timers.
  Compare the 99th percentile and maximum delay from deadline to callback entry under different
  display and I/O loads.

-  **16 · Repeatable Windows tests** In the [text test](extk-1.2/libex2/exux/tests/win32/text.cpp),
  MSVC reported C3493 for `iterations` inside a lambda with `/std:c++17`.
  Adding `/Zc:lambda` fixed that build.
  The [JPEG test](extk-1.2/appdemo/tests/image_decode.cpp) encountered Windows error 80 in
  `copy_file()` on a second run because `short.jpg` still existed.
  Specify the lambda setting and font directory, give each image test an empty directory, and run
  both tests twice to check reproducibility.

- **17 · Conversion and string duplication warnings on x64**
  [Region merging](extk-1.2/libex2/extk/exregion.cpp) produced C4244 when assigning a pointer
  difference to a 32-bit index.
  Check the range or widen the index, then test large regions.
  [Widget naming](extk-1.2/libex2/extk/exwidget.cpp) triggers C4996 for `strdup()`.
  The previous name is now freed only after a successful copy.
  Check `_strdup()` on Windows, renaming, and allocation failure in both build configurations.

## 14. Branch history and implementation

The 2026-12-29 review covers `dev-fix01` from its branch point at `2048839d`.
The table lists the commits since that point in application order.
Section 14.2 covers subsequent changes and the migration steps as of 2027-01-02.
Earlier names and measurements describe their respective revisions.
For migration, follow the
[design and migration guide](extk-1.2/docs/devnote/en/22_Integrated_Design.md).

### 14.1. Design decisions by commit

| Date | Commit | Reason and outcome | Implementation and verification |
| --- | --- | --- | --- |
| 12-28 | `5c92cde2` | Bounded dispatch lets the watch check expired timers under continuous posting. On Windows, reads resume when space becomes available in a full input ring. Channels distinguish I/O activity from validated responses and reject settings changes based on late or unverified replies. | [Watch](extk-1.2/libex2/excu/exwatch.cpp) · [Channels](extk-1.2/appdemo/SDD.en.md) |
| 12-28 | `c3d6a8f2` | Callers can supply I/O slots and a post queue. Timers accept relative delays and absolute deadlines in microseconds. Both apps share the same rules for bounding and validating outstanding requests. | [Timers](extk-1.2/docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md) · [Request tracking](extk-1.2/appcore/src/protocol.h) |
| 12-28 | `22b7f8b6` | Regions, names, images, and canvases accept caller storage. Apps can prepare fonts and conversion buffers in advance. Widget reclamation waits for destruction callbacks to finish. The console source SDK includes build rules and tests. | [GUI storage tests](extk-1.2/appdemo/tests/gui_storage.cpp) · [SDK contents](extk-1.2/libex2/core_sdk.py) |
| 12-28 | `b64aeb92` | Bilingual guides and API indexes document capacity, lifetime, and rejection rules for the core and GUI. Historical results identify the implementation measured. | [Core guide](extk-1.2/libex2/CORE.en.md) · [API index](extk-1.2/docs/refdoc/en/api/README.md) |
| 12-29 | `53c02304` | The queue copies messages under the lock, reclaims expired or filtered slots, and preserves the order of remaining messages. Consecutive posts share a wakeup. | [Queue](extk-1.2/libex2/extk/exmessage.cpp) · [Receiver tests](extk-1.2/libex2/exux/tests/connection.cpp) |
| 12-29 | `9d8a82d4` | Four directories separate the common core, graphics, GUI foundation, and common widgets. Region handling is shared, and GUI callbacks have a dedicated header. `ExMsg::u64` now has two elements. Widgets draw with EXGL. | [Library layout](extk-1.2/docs/devnote/en/21_ExTk_Library_Layout.md) · [GUI callbacks](extk-1.2/libex2/extk/excbfunc.h) |
| 12-29 | `f1619b2d` | `Exgl` groups drawing types. Context, path, and raster operations have separate implementations. The canvas borrows an app drawing object, and Cairo can draw into the same image pixels. | [EXGL](extk-1.2/libex2/exgl/) · [Canvas](extk-1.2/libex2/extk/excanvas.h) |
| 12-29 | `2472d359` | Modal types and the modal loop moved to the GUI. Console watches run without window messages or a modal stack. | [Modal loop](extk-1.2/libex2/extk/exmodal.cpp) · [Console tests](extk-1.2/appdemo/tests/core_runtime.cpp) |
| 12-29 | `cbb32ed3` | Drawing selection moved to the app, with `AppGl` and shared EXGL build rules. Widget changes moved outside draw callbacks. Fixes cover input, focus, stream reentry, rotation, strokes, resizing, file saves, and generated event bindings. | [Rendering tests](extk-1.2/appdemo/tests/render_test.sh) · [Builder tests](extk-1.2/extkbldr/test/run.sh) |

### 14.2. Public interfaces and project migration

On 2026-12-31, changes to generated projects protected existing files.
Input handling and partial redraws also changed.
Both reference editions include the common script on content and index pages only.
The [publication check](extk-1.2/docs/refdoc/web/check.py) verifies placement and uniqueness.

On 2027-01-02, drawing callbacks began reusing canvas contexts and the widget library took
the name `libexux`.
The table also covers the EXGL header and pixel conversion rules updated that day.

| Scope | Current design | Changes for consumers |
| --- | --- | --- |
| Headers and linking | Use [excu2.h](extk-1.2/libex2/excu/excu2.h) for the console, [extk2.h](extk-1.2/libex2/extk/extk2.h) for the GUI, [exux2.h](extk-1.2/libex2/exux/exux2.h) for common widgets, and [exbuilder.h](extk-1.2/libex2/exux/exbuilder.h) for the builder. | Link each executable with one core, either `libec2` or `libex2`. For a static GUI link, put `libexux` before `libex2` when needed. |
| Runtime | [ExModule](extk-1.2/libex2/excu/exmodule.h) registers the Main Watch. `ExThread::self()` returns the object registered for the calling thread. | Use [ExPath](extk-1.2/libex2/excu/explat.h) for file paths and [ExHost::init()](extk-1.2/libex2/exux/exhost.h) for GUI app initialization. |
| Drawing | [exgl.h](extk-1.2/libex2/exgl/exgl.h) is the public EXGL header. `ExCanvas` manages `fbo` and `ExglCtx`. | Compile the consolidated `exglctx.cpp` once. Include `<appgl.h>` and call `cairo_*` only in the Cairo branch of the app. |
| Text | [ExTextLayout::Block](extk-1.2/docs/refdoc/en/api/ExTextLayout.md#block) lays out paragraphs. | Use `ExLabel::setWrap()` to wrap text, `ExTextField::setMultiline()` for multiline input, and `ExTextEditor` to edit documents. |
| Sources and distribution | [exux](extk-1.2/libex2/exux/) contains the source files, build rules, tests, and guides for `libexux`. | Keep include paths, source lists, and dependencies consistent across GNU Make, MSYS2, Visual Studio, and the SDK. Deploy dynamically linked widget apps with the matching `libexux` and `libex2` shared libraries. |
| Synchronization and events | [exthread.h](extk-1.2/libex2/excu/exthread.h) groups `ExEvCnt`, `ExMutex`, and `ExAutoLock`. The separate thread mutex and nested mutex types were removed. | Use `ExEvCnt` to accumulate signals, [ExEvent](extk-1.2/libex2/exux/excore.h) for widget events, and [EX_TIMEDOUT](extk-1.2/libex2/excu/exstream.h) for stream timeout errors. |
| Names and external settings | Classes and types use `Ex`. Source files and standalone functions for common widgets use `ex`. The font path variable is `EX_FONT`. | Update apps, generated code, test tools, scripts, and calls to [platform functions](extk-1.2/libex2/excu/explat.h) together. |
| Widget hierarchy | `ExBasic` is the common base. Image support moved to `ExLabel`. `ExButton` derives from `ExLabel`, and `ExXmlButton` derives from `ExBasic`. | Compare the [widget hierarchy](extk-1.2/docs/devnote/en/img/22-01-widget-hierarchy.svg) with the [XML tags](extk-1.2/extkbldr/WIDGETS.md). Regenerate screen code and check user handler parameters. |
| Documentation and examples | Development notes, bilingual API and app walkthroughs, introductory articles, source links, diagrams, and screenshots track the same version. | Build examples from the [four console and six GUI articles](extk-1.2/docs/extk.api/intro/en/README.md) with the current headers. The [widget tree example](extk-1.2/docs/extk.api/intro/en/libex2-05.md#11-widget-inheritance) checks inheritance and runtime parent links separately. |

### 14.3. Current type sizes and rebuild scope

We measured `sizeof` after including `<exbuilder.h>` on x86-64 Linux with GCC 13.3 and C++17
in debug builds (`-O0 -g -D_DEBUG -DDPRINT`).
The fb0 and X11 builds yielded the same sizes.
Values are in bytes and exclude separate storage referenced by pointers.

| Use | Types and sizes |
| --- | --- |
| Callbacks | `ExCallback` 80, `ExDrawFunc` 48, `ExHookProc` 32, `ExFlushFunc` 32 |
| GUI messages and watch | `ExMsg` 96, `ExMsgFifo` 30,800, `ExWatch` 704, `ExModalCtrl` 40 |
| Widget foundation | `ExWgtRes` 528, `ExWidget` 688, `ExWindow` 992 |
| Common widgets | `ExBasic` 1,056, `ExLabel` 1,168, `ExButton` 1,184 |
| Drawing | `ExImage` 56, `ExglCtx` 7,096, `ExCanvas` 7,448 |

The 592 bytes in Section 2.1.1 describe `ExWidget` when callback invocation was standardized.
The [tree traversal benchmark](extk-1.2/docs/extk.api/intro/en/libex2-05.md#6-benchmark-setup)
used 536-byte nodes.
Neither set of timings predicts performance for the current layout.
Under the same conditions, a console-only build with `<excu2.h>` yields a 640-byte `ExWatch`.
The GUI version occupies 704 bytes, so the two configurations cannot share object files.
Use matching headers and rebuild generated code, static and shared libraries, and apps together.

### 14.4. Verification by area

The following checks ran on an x86-64 Linux host on 2026-12-29.
Run the [rendering and watch tests](#5-verification-and-remaining-work) and
[app tests](extk-1.2/docs/devnote/en/22_Integrated_Design.md#5-migrating-an-existing-project)
from `extk-1.2/`.

| Area | Checks and results |
| --- | --- |
| Core and communication | `make test-core` and `make test-appcore` passed. Watch regression tests passed with `epoll`, `ppoll`, and `timerfd`. |
| Source SDK | Generating the [SDK](extk-1.2/libex2/SDK.en.md) in two directories produced byte-identical ZIP files containing 53 files and `REVIEW.json`. The standalone release build and tests passed in the extracted `libec2/` directory. |
| Graphics and common widgets | Image and rendering tests passed for both fb0 release configurations of appdemo. The `libexux` widget tests, XML and generated code tests in extkbldr, and apptetris model and UI tests passed for fb0 and X11. |
| Input and output | The appdemo2 fb0 input test passed. X11 tests for appdemo2, common widgets, and the editor passed under Xvfb. The appcai environment and view tests and the appkodi snapshot, self-test, and command-line checks also passed. |
| Documentation | We built and ran 40 examples and checked the syntax of 40 snippets in the Korean and English `libec2` and `libex2` articles. All 20 previews displayed their diagrams and supported section navigation at browser widths of 390 and 1,240 px. |

The fb0 tests used memory canvases and simulated input.
X11 tests ran on virtual displays.
Rotated output, touch input, and timer latency on the board and native Windows behavior
still need separate verification.
[Section 12](#12-build-and-runtime-tests-on-windows) records earlier Windows tests.
[Section 13](#13-open-issues-for-libex2) retains the open issues and reproduction conditions.
