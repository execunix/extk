# EXTK design changes and rationale

[한국어](DESIGN.md)

This document records design decisions for [extk-1.2/libex2/](extk-1.2/libex2/) and
[extk-1.2/appdemo/](extk-1.2/appdemo/) as of 2026-12-27.
Measurements began at `a4417c7`.
The description includes the default renderer and modal API changes in `8f6c6bb`.
The callback migration also covers `libextk` and the other applications in the current build.
[appcai](extk-1.2/appcai/README.en.md) was ported to `libex2` and `libextk` after the measurements.

| Item | Status | Decision and rationale |
| --- | --- | --- |
| Capturing lambdas | Implemented | The owner supplies fixed-size storage for the callable. |
| Fixed callback pool | Implemented | The GUI thread’s watch has one fixed pool. It warns when usage reaches 80%. |
| Callback list | Implemented | The owner links its `ExCallback` directly and removes it with `unbind()`. |
| Communication between watches | Implemented | Linux and Windows share a 64-entry work queue design. Each platform uses its own wake mechanism. |
| [libec2](extk-1.2/libex2/CORE.en.md) | Console | Handle I/O and timers without a display. Use appcore to verify communication. |
| [libex2](extk-1.2/libex2/ex2.h) | User experience (UX) | Add widgets, focus navigation, and rendering to common event handling to update the screen in response to user input. |
| I/O and timers | Implemented | Reserve I/O slots at initialization. Each timer stores its own links. |
| CPU renderer | EXGL by default | appdemo uses font and image packs. libextk separates its default Cairo configuration from its EXGL configuration for fixed text. |
| Image decoders | Implemented | Preserve PNG colors and alpha and use smaller temporary buffers for BMP and JPEG. |
| Bitmap operations | Implemented | Both renderers share pixel operations. `ExImage` cannot be copied or moved. |
| C++ RTTI and exceptions | Implemented | Both options default to `n` for EXGL and `y` for Cairo. |
| Windows Unicode | Implemented | Keep strings in UTF-8 and convert to UTF-16 at the Win32 API boundary. |
| Image file input | Implemented | All three decoders use `ExIoFd`. The caller that opens the file closes it. |

## 1. Initialization and ownership

After the embedded app enters the main loop, the goal is to process iterations without additional
memory allocation.
Allows image decoding, font bitmap loading, back buffer and watch storage during initialization.
If you run out of space, reject the new request or keep the last completed screen.
There is no way to increase the space in the heap to continue processing.

This condition is limited to the verified route.
[Menu popup](extk-1.2/appdemo/src/view/wgtmenu.cpp) registers callbacks in the fixed pool, but popup
objects and menu item arrays are dynamically assigned each time they are opened.
You should also check the lifetime connection, lambda internal code and the allocation of external
libraries separately.
When the app calls `ExImage::load()` again during execution, it can allocate new memory for decoding
and pixel storage.

## 2. Callbacks and ExWatch

### 2.1. Save callback and register a list

[ExCallback and ExDrawFunc](extk-1.2/libex2/excallback.h) creates captures directly in a fixed
repository and shares calls and death codes.
`ExCallback` binds function call information and pointer four-size capture storage to the public.
Confirm with `ExCallback::fits<S, C, F>()` and save with `cb.bind<S, C>(fn)`.
Compiling fails when the capacity and alignment limit are exceeded.
Use `ExCallback` for watch notifications and I/O capture.

[Callback list](extk-1.2/libex2/excallback.h) sets a separate instance for normal callback,
type-specific listener, widget listener, window filter and handler.
[List Templates](extk-1.2/libex2/excallback.h) shares
[Connections and Call Codes](extk-1.2/libex2/excallback.cpp) with only the head pointer for each
bucket.
`ExCallback::List<N>`'s default bucket count is 1, and it allows for 2 to the power greater than 0.

| List | Number of buckets | x64 roll size |
| --- | ---: | ---: |
| `ExCallbackList`, `ExWindow` filter and handler respectively | 1 | 32 B |
| `ExListenerList`, `ExWidget`, listener each | 4 | 56 B |

Your bucket will be selected as the `type & 3U` you specified when you registered and when you
called.
The `cbinfo->type` can deliver detailed gestures, such as pressing or moving.
In the same bucket, the total type is compared, so there is no effect on the number of event types
that can be registered.
If you call nested with another bucket, the pending changes clean up at the end of the outermost
call.
Complete removal and unlink management checks all buckets.

`ExCallback` keeps the registration list, the address of the pointer pointing to itself, the next
node, type, priority, and flag directly.
The pointer pointing to itself is the head of the bucket or the `next` of the front node.
`unbind()` unregisters without finding nodes in the bucket.
Prevent both copying and moving so that the address changes or the link doesn't replicate.
I don't have a `ExCallbackRef`.
When you register the same function in multiple places at the same time, you prepare a separate
object for each registration.
To share the same capture state in multiple lists, the owner prepares a separate state and
references it in each callback.
The owner retains the reference target until the end of the last call.

- The registration function that receives objects such as `add(cb)` rejects duplicate registration
  with empty objects.
  The compatible paths that receive function pointers and receivers, the list assigns nodes.
  To avoid additional assignments after initialization, use an object that is pre-prepared by the
  caller.
- `cb.unbind()` keeps functions and receivers and unregisters only lists of those objects.
  Existing `remove()`s looking for functions and receivers remove the first match from the call
  sequence.
  Since the function addresses can be the same, it also distinguishes between regular and member
  functions.
- If priority is available, call the registered item at a later time.
  Items removed during the tour are skipped immediately and new registrations are valid from the end
  of the outermost call.
  Objects that have been unregistered can also be re-registered from then on.
  If the object dies first, adjust the current and next entries in the nested call.
  The list itself and receiver, capture, keep until the end of the call.
- [ExGate](extk-1.2/libex2/exlink.cpp) and timer only store general and member function call
  information.
  The capturing lambda references the original object and places the referenced gate in a single
  linked list.
  Adding references takes a constant amount of time and may be proportional to the number of
  connections when you turn them off.
  Release references to `ExGate::unlink()` and `ExTimer::fini()`.
  `ExTimer::stop()` only cancels reservations.
  If the capture owner dies first, disconnect and clean up the timer.
- `reset()` succeeds only after the list registration and release wait, capture generation,
  call-out, and timer capture references have been completed.
  If you destroy the owner itself during the capture execution, the program stops.
  Owner destruction is postponed after the call is complete.
- `ExWatch`'s I/O and `post()` only accept `ExCallback&` with a name.
  Queues and I/O registrations borrow the owner-managed callback address.
  Unregister, complete any pending or pending calls, and reuse the repository.

The memory placement of public objects varies, so we rebuild libraries and apps together.
From [The callback test](extk-1.2/appdemo/tests/watch_lambda.cpp) to Linux x86-64 GCC, C++17,
`-O2 -fno-rtti -fno-exceptions`, we repeated capture creation, node registration, call, release, and
destruction 1,000 times, and normal `new` and `delete` calls were 0 times, respectively.
[Timer Test](extk-1.2/appdemo/tests/watch_timer.cpp) confirms the refusal to reset during capture
and cancellation of the reservation in the event of the owner's death.

| x64 object size | Linux GCC | Windows MSVC |
| --- | ---: | ---: |
| General `ExCallback` before integration | 64 B | 48 B |
| Integrated pre-registration node and 32 B capture owner total | 112 B | 96 B |
| `ExCallback` after list integration | 80 B | 80 B |
| Pre-standardization of call method `ExNotify` | 32 B | 16 B |

Normal callbacks grew and the total size of listing registrations, including captures, decreased.
`WndTest` and `WatchPilot` of `appdemo` directly register the timer that captured `this` only as a
member function, so they do not maintain a separate capture store.

#### 2.1.1. Call type and capture capacity

[ExPolyFunc](extk-1.2/libex2/excallback.h) receives `Signature` and `Bytes`.
The pointer values of regular and member functions are stored in bytes and restored in the
registered format.
Since the type-specific call function uses `std::invoke`, there is no need for a platform-specific
call protocol branch.
When comparing, check the pointer type and receiver, and compare the pointer value to the original
format.
The sender and argument of the event are forwarded to the format registered by the caller.

- `ExHookProc` and `ExFlushFunc`, with a capacity of 0, copy the call information.
  The watch queue and I/O slots refer to the capture owner and do not extend their life.
- `ExCallback` and `ExDrawFunc` limit capture to the four pointer sizes.
  `ExCallback`, which is linked to the list, fixes the address, and `ExDrawFunc` only allows
  movement.
  The drawing capture must be able to move without exception.
  [appdemo](extk-1.2/appdemo/src/view/wndmain.cpp)'s `toy.drawFunc` captures `this`.
- The first argument of watch is receive `ExWatch*` and the second argument is data or
  `const epoll_event*`.
  Only the second argument is passed to an existing argument function.

| x64 size after standardization | Linux GCC | Windows MSVC |
| --- | ---: | ---: |
| `ExCallback` | 80 B | 88 B |
| `ExDrawFunc` | 48 B | 48 B |
| `ExHookProc` and `ExFlushFunc` respectively | 32 B | 32 B |
| `ExWidget` | 592 B | 592 B |

For the same unallocated test on Linux x86-64, when the drawing capture was created, moved, invoked,
and decommissioned 1,000 times, the normal `new` and `delete` were 0 times, respectively.
The size and alignment change, so we build libraries and apps together without mixing the previous
objects.

#### 2.1.2. Listener Bucket Comparison

In Linux x86-64, `ExWidget` increased from 552 B to 576 B, and `ExCallback` maintained 80 B.
[Fixed Storage Test](extk-1.2/appdemo/tests/watch_lambda.cpp) registers eight types in four buckets,
calls them, and then repeats the individual release and total removal 1,000 times.
In this section, the regular `new` and `delete` calls were 0 calls each.

[appdemo Registration Code](extk-1.2/appdemo/src/view/wndmain.cpp)'s event combination was
reproduced into `ExListenerList`, comparing it to a single list before the change.
Fixed on one logical CPU under WSL Linux x86-64, Ryzen 7 5700G, GCC 13.3, C++17,
`-O2 -fno-rtti -fno-exceptions` conditions.
Each callback increases the counter and returns `Ex_Continue`.
Measured 1 million thread CPU times after 10,000 prep calls and reordered the two versions 11 times.

| Registration Configuration and Call Type | ns/call before change | 4Bulk ns/call |
| --- | ---: | ---: |
| One of them is `Ex_CbActivate` | 5.56 | 5.52 |
| Panel four, `Ex_CbActivate` | 7.13 | 5.38 |
| Seven main windows, `Ex_CbActivate` | 10.00 | 8.58 |
| Seven main windows, `Ex_CbLayout` | 8.71 | 6.03 |
| Seven main windows, `Ex_CbGotFocus` | 8.65 | 5.73 |
| If eight types collide in one bucket | 9.34 | 9.33 |

The cost of touring was reduced when different types were distributed in different buckets.
The difference is small if only one thing is registered or if all types are conflicted.
Actual screen processing time and ARM board performance require separate measurements.

#### 2.1.3. Callback Type Fixed Pool and Copy Review

The numbers below are the results of a replica of [Callback code](extk-1.2/libex2/excallback.h)
outside the repository.
The difference in size and performance between the prototype and the actual implementation was
recorded in the next section.

**Criteria for storing**

| Target | Suggestions | Basis |
| --- | --- | --- |
| Fixed listener and filter | Reuse the `ExCallback` prepared by the owner | You can register without a separate slot or copy. |
| Change of listener and handler | `ExCallback` pool for every watch you own and separate only the type you need | You can share the same node type and get free space for important paths. |
| `ExDrawFunc` | Retain storage in widget | We already have one for every widget. |
| `ExFlushFunc`, `ExHookProc` | Keep copy of existing values | Windows and watch have a repository. |
| `ExCallback` capture of watch and timer | Maintenance of Ownership | Cannot be recycled while referenced by queue, I/O, gate and timer. |

Your listener bucket determines the list you want to search.
If you split each bucket to the store, certain types of registrations fail, even if you have room
for other buckets.
Only one watch changes the pool, and the other thread forwards the request to that watch.
The pool will stay longer than the registration list and all handles.

**Copy and Collect**

- Copy generation and substitution of nodes are still prohibited.
  Suggestion API `tryAddCopy()` copies only the call targets to the empty slot and re-prioritizes
  the type.
  The connection pointer, gate, registration status and flag during the call do not replicate.
- General and member functions copy the call information.
  The capture had a type-specific copy function and limited it to a format that allowed simple copy
  generation and simple extinction.
  The state captured by the value is shared by the pointer and the object referenced by each copy
  separately.
  A mobile-only capture rejects replication and is registered directly by the owner.
- The delete handle keeps the slot address and the 64-bit generation number.
  Delete the pool and generation must match, and reject the previous handle after slot reuse.
  Connect the `next` of the empty slot and treat the acquisition and return as O(1).
- Return to pool in [Clearing the list](extk-1.2/libex2/excallback.cpp)'s `detach()`.
  Direct deletion, `Ex_Remove`, full deletion and list extinction use the same path.
  The slots deleted during nested calls are aggregated in use until the outermost call is finished
  and actually separated.
  Return the slot in the event of a registration failure and secure all or cancel all group
  registrations.

**Capacity and Warning**

[Popup Menu](extk-1.2/appdemo/src/view/wgtmenu.cpp) registers three listeners for each item.
If you have 7 `Edit`s and 4 `Find and Replace`s, you need 33.
There are 48 test capacities for popup-only pools except for menu bars and other widgets.
On Linux x86-64, the slots are `ExCallback` 80 B, full pointer 8 B, and the generation number 8 B,
96 B.
The total management information 32 B is 4,640 B, and the handle that is stored outside is 16 B
each.
This is not the maximum concurrent usage of the entire app.

- Each pool uses a warning when it reaches the first `N - N / 5`.
  If your usage drops below 70%, you may be warned again.
  A pool with 48 slots will warn you when you write 39, and if you use less than 33, you will be
  allowed the following warning.
- The enrollment path only updates usage, maximum usage, number of failures, and usage at the time
  of warning.
  The output is handled by a fixed length buffer at a safe time for the watch.
  In the test, 39 hits, reductions to 33 or less, were warned twice in the re-doing order.
- If it is full, it will refuse new registration without switching to the heap.
  Preserves the registration being used and increases the number of failures.
  Existing `void` registration functions do not have a way to pass a failure, so a separate result
  return API is required.

**Add and remove costs**

Fixed on one logical CPU under WSL Linux x86-64, Ryzen 7 5700G, GCC 13.3, C++17,
`-O2 -fno-rtti -fno-exceptions` conditions.
I registered with `ExCallback::List<4>` with the same type and priority and deleted it in reverse
order.
They processed one or 32 at a time, measuring 131,072 pairs per session.
This is the median of 11 times the elapsed time after the prep run and excludes the actual log
output.
The individual hours of registration and deletion are divided into 32, which includes timer costs.

| Method | Dangun registration·Delete ns/pair | 32 registrations ns/pcs | 32 deletions ns/piece | 32 registration, deletion ns/pair |
| --- | ---: | ---: | ---: | ---: |
| Reuse Owner Nodes | 6.53 | 3.17 | 3.69 | 6.13 |
| Delete existing `emplace()` and prioritization | 19.80 | 8.18 | 11.83 | 19.40 |
| Copy member function from pool | 11.32 | 5.13 | 6.76 | 10.62 |
| Add maximum usage and warning judgments to the pool above | 11.39 | 5.58 | 6.29 | 10.81 |
| 16 B capture copy and warning judgment in the pool | 13.97 | 6.30 | 10.64 | 13.27 |

Copying member functions, including warning judgments, in 32 groups was about 44% faster than the
traditional allocation path and took about 76% longer than reusing the owner node.
During the registration and deletion of pools in separate allocation measurements, the regular `new`
and `delete` were 0 times each.
In the same bucket, inserting 64 nodes ahead of priority has increased the registration and deletion
of the pool to 82.64 ns.
After a change between prioritization and invocation, the cleanup is still linear.

In 48 pools, three types were registered one by one, and the total release behavior was measured 11
times 10,000 times per session.
The median was 665 ns, 387 ns.
Except for widgets and rendering.
Output of [Default Log](extk-1.2/libex2/exdebug.cpp) to `/dev/null` on the same host took about 488
ns per case.
The output delay and ARM board performance of the actual device should be checked separately.

The connection status and popup widget arrays of managed [ExLink](extk-1.2/libex2/exlink.cpp) are
allocated separately.
Additional design is required to make this route undisturbed.

#### 2.1.4. Test Results of Initial Detachable Fixed Pool

[ExCallbackPool](extk-1.2/libex2/excallback.h) pre-creates a slot inside the object.
[ExCallbackPoolBase](extk-1.2/libex2/excallback.cpp) manages empty slots and generation numbers.
`tryCopyFrom()` copies only the call targets to an empty object and prevents regular copy generation
and substitution.
`ExDrawFunc` can also be copied this way.
Direct registration and compatible registration APIs are maintained.

Below is a separate configuration of the [appdemo](extk-1.2/appdemo/src/watch.h) before integration.
You can check the current configuration in Section 2.1.8.
No other watch will automatically create a pool.
On Linux x86-64 GCC, the slot is 96 B and the administrative space, including the name, statistics
and watch connections, is 128 B per pool.
The total pool is 20,992 B and the handle is 16 B each.

| Type | Slot Count | Warning | Relicense | Linux x86-64 size |
| --- | ---: | ---: | ---: | ---: |
| Listener | 128 | 103 | 89 | 12,416 B |
| popup-only listener | 48 | 39 | 33 | 4,736 B |
| Filter | 16 | 13 | 11 | 1,664 B |
| Handler | 16 | 13 | 11 | 1,664 B |
| Command callback, Linux only | 4 | 4 | 2 | 512 B |

The pool associated with the watch accumulates the number of warnings and prints them in a line
before the next wait.
The independent pool prints out immediately when it exceeds the standard.
The warning message is written to the stack buffer.
Returns an empty handle and records the number of failures when the slot is low or uncopyable.
Handles registered to `ExCallbackBatch` are unpacked if they fail or are not confirmed in the
middle.
Do not call events during group registration on the same watch.

[Popup Menu](extk-1.2/appdemo/src/view/wgtmenu.cpp) and
[Setting the widget](extk-1.2/appdemo/src/view/wgtsetup.cpp) are registered in groups.
In Xvfb, we opened and closed Cairo and EXGL popup 20 times, and set widget 3 times each.
The initial listener was 53, and the nested popup used 33 in a separate pool.
In both cases, they were closed and returned to their existing usage.
In a test that added 21 with 30 slots in the popup pool, 39 warnings were recorded and 48 were
rejected for the next registration.
I have removed all 18 and saved 30.

We measured the actual implementation again with a Linux host, such as the preceding paragraph, and
in the measurement conditions.
Contains a warning judgment and excludes watch's delay output.

| Method | Dangun registration·Delete ns/pair | 32 groups registered/deleted ns/pair | 32 bundle calls ns/pcs |
| --- | ---: | ---: | ---: |
| Reuse Owner Nodes | 6.85 | 6.32 | 2.81 |
| Delete existing `emplace()` and prioritization | 25.17 | 20.98 | 2.91 |
| Copy member function from pool | 12.53 | 11.90 | 2.85 |
| Copy 16 B capture from the pool | 14.40 | 13.60 | 2.95 |

When the registration and release were repeated 1,000 times in
[Unpaid Tests](extk-1.2/appdemo/tests/watch_lambda.cpp), the normal `new` and `delete` were 0 times,
respectively.
The path to repeatedly writing a once-registered object is the cheapest to register directly.
The undiscounted range of the new pool is copy, register, and release callback.
Registration of existing function pointers, administrative connections, and allocation of popup
widgets themselves are separate.

#### 2.1.5. Replace the target call and delete the delay

Use `ExCallback::rebind()` to change the processing steps while maintaining registration.
Registrations copied to the pool will be replaced by `ExCallbackHandle::rebind()`.
General and member functions are replaced during execution, but the original function is executed to
the end.
Since we use a new function from the next call, it is also immediately reflected in nested calls.
Registration order and full generation remain and `Ex_Remove` removes the same registration.

Captures that are running or referenced by the gate and timer will refuse replacement.
Reuse of the node that is scheduled to be deleted is warned once and refuses until the outermost
call is completed.
Check the status with `registered()` and `pendingRemoval()`.
[Development Note No. 10][listener-review] lists replacement order and regression test results.

[listener-review]: extk-1.2/docs/devnote/en/10_ExListenerList_Intrusive_List_Review.md#34-replacing-the-callback-target-at-runtime

#### 2.1.6. Direct call with watch callback

[ExWatch](extk-1.2/libex2/exwatch.h)'s I/O and publishing API are unified with `ExCallback&`.
In the first step, we removed `ExInlineNotify` and in the second step we removed `ExNotify` and one
argument registration.
Only tests compared to the previous version use the old header's registration method.
The public type changes in size, so we rebuild libraries and apps together.

- `ioAdd(cb, fd)` and `ioMod(cb, fd)` call `cb(watch, &event)` when running.
  Multiple fds on the same watch can share the same callback.
  Both Linux and Windows reject duplicate enrollment and use `ioMod()` for replacement.
  If you replace registration during execution, `Ex_Remove` of the previous call will not apply to
  new registration.
- `post(cb, payload)` and `Post{cb, payload}` only copy two pointers.
  The sender only checks `watchReady`, which is an address and separate byte.
  The `rebind()` of the incoming watch also applies to calls that are already waiting.
  Do not run the same capture on multiple incoming threads at the same time.
- Stopping, unregistering, or reusing storage after processing or canceling and executing standby
  tasks.
  `registered()` and `pendingRemoval()` show only list status.
  Queues do not track lifetime.
- If A calls B directly, it executes the current function of B in the same thread.
  If A passes the return value as it is, the list where A is executed applies `Ex_Remove` to A.
  The argument format, lifetime, and anti-circulation calls are the responsibility of the owner.
  In [Development Note 10](extk-1.2/docs/devnote/en/10_ExListenerList_Intrusive_List_Review.md), you
  can check for delegations and function replacements.

We compared object sizes in WSL Linux x86-64, GCC 13.3, C++17, and epoll.

| Object | Level 1 | Level 2 |
| --- | ---: | ---: |
| `ExCallback` | 80 B | 80 B |
| `ExWatch::Post` | 40 B | 16 B |
| `Inbox` All | 1,696 B | 928 B |
| One I/O slot | 72 B | 48 B |
| `ExWatch` Body | 456 B | 624 B |
| `ExIoHandle` | 320 B | 416 B |
| `WatchPilot` | 1,584 B | 1,392 B |

Wake up and leave a dedicated callback in timerfd.
The sum of the watch body, the cue and the 16 slots was reduced from 3,304 B to 2,320 B.
This sum misses the event array and the external owner's callback.
From 11 to 96 B's per `ExIoHandle`, the increase alone has saved more than 984 B's.
The internal-only lightweight call path checks and reviews the usage of the actual configuration.

[Windows](extk-1.2/libex2/exwatch_w32.cpp) secures a maximum of `MAXIMUM_WAIT_OBJECTS - 1` slots at
initialization.
Waking up takes a place.
Keeps the handle, slot number, and registration generation in the stack to distinguish nested calls
per standby.

[watch test](extk-1.2/appdemo/tests/watch_runtime.cpp)'s Linux epoll, timerfd, and popoll assigned
and unassigned a single and batch measurement intervals 0 times each.
[Registration Replacement and Commissioning Tests](extk-1.2/appdemo/tests/watch_lambda.cpp) was
checked on Linux x86-64 and Windows x64 MSVC.
In both environments, `new` and `delete` each repeated I/O registration, replacement and deletion
1,000 times.
In both Cairo and EXGL on Linux fb0, we have identified 512 responses and 14 loads per watch.

WSL Linux x86-64, GCC 13.3, `-O2` ran [Transmission Test](extk-1.2/appdemo/tests/watch_post.sh)
three times without fixing the CPU.
This is the median of the CPU time for each repeat transfer and processing on the same thread 2,048
times.
We compared the registration of the argument function in step 1 with the `ExCallback` registration
in step 2.

| Number of times to call a single `post()` at a time | Level 1 | Level 2 |
| --- | ---: | ---: |
| 1 time | 1,438 ns/gun | 1,469 ns/gun |
| 8 times | 200 ns/case | 197 ns/case |
| 32nd | 63 ns/gun | 61 ns/gun |

We haven't seen a consistent speed improvement that differs in the direction of change in simple and
continuous calls.
The size, alignment, actual load and latency of the 32-bit and ARM boards need to be checked
separately.

#### 2.1.7. Callback ownership of other apps

`gWatchGui` in [appdemo2](extk-1.2/appdemo2/src/watch.h) registers the listener and filter in the
same pool.
When multiple buttons share a call target, they use one slot for each button.
Enrollment failure is passed to the initializer, and the temporary input filter is released by the
handle.
Input recording, pointer marking, drag and main handlers register the callback of the owned object
directly.
The command handler places the main loop wrapped in a local variable and checks the remaining
registrations at the end.

[appkodi](extk-1.2/appkodi/src/player.h) passes playback changes and errors directly to the member
callback.
Host input for [apptetris](extk-1.2/apptetris/src/gameview.cpp) and
[Editor](extk-1.2/extkbldr/src/editwin.cpp), preview, and create projects maintains existing
lifetime tracking and checks for the success of member function connections.
[EtDoc](extk-1.2/libextk/etdoc.h) prohibits copying because it owns the root destruction listener
directly.
Existing managed connections, widget creation, and dynamic allocation of string and app data remain
separate.

#### 2.1.8. GUI thread's single callback pool

[appdemo](extk-1.2/appdemo/src/watch.h) and [appdemo2](extk-1.2/appdemo2/src/watch.h) directly
inherit `ExWatch`.
The animation timer and display values are placed in `WndMain` on both apps.
`WatchApp` has a common input output and timer execution, and `WatchGui` has widget callback and
drawing.
The method of transfer between threads can be seen in
[Renew Path](extk-1.2/docs/devnote/en/11_Window_Message_Thread_Design.md#5-animation-updates).
In the `WatchGui` class definition, set the capacity with the template argument of the `cbpool`
member.
If you omit the capacity like `ExCallbackPool<ExCallback>`, it's 256 spaces.
The task watch does not automatically add pools.
I/O callbacks receive `ExWatch*`.
When registering, forward the `ExCallback` that the caller keeps as a reference.

- Only items that are copied and registered in `gWatchGui` share slots.
  Keeps the list of filters and handlers in the widget-specific listener bucket and window
  respectively.
  Callbacks borrowed from registered members, timer, I/O and `post()` are not included in the pool
  capacity.
- Prepare the slot at initialization and pull it out or back in front of the empty list during
  execution.
  The order of the calls is the same as the route of finding the registration location.
  We didn't measure whether the call speed improved.
- Usage and warnings are aggregated in one pool.
  If you use all the pools, other types of copy registration will also fail and will not be replaced
  with heaps.
  [Popup](extk-1.2/appdemo/src/view/wgtmenu.cpp) registers three entries per entry.
  The group limit was kept at 16 items and 48 at a time, separating the total pool size.
  On Linux x86-64 GCC, `ExCallbackBatch<48>` is 784 B and 256 is 4,112 B.
- Pools and registration lists are managed by the same thread.
  Ends all calls and delay deletions, ends use of the handle, and destroys the pool.
  [appdemo](extk-1.2/appdemo/src/appdemo.cpp) on Linux registers four callbacks to
  `WatchGui::cbcmdline[4]` in order: `halt`, `dp` and `dprint`, `enum` and `scrcap` and `cov`.
  [watch.h](extk-1.2/appdemo/src/watch.h) has a `WatchGui` constructor and the command handler
  defines it as a `static` function in `appdemo.cpp`.
  Set the call target for each array element from `run_window()` to `tryCopyFrom()`, then register
  directly to the command list.
  The fourth `cmdline_coverage` is a separate list, which checks the order of calls, function
  replacement, circuit interruptions and release.
  If you fail or exit during registration, you will unregister with `unbind()` and empty the
  destination of the call with `reset()`.
  Both apps check for remaining slots and command registration at the end.

Compared to WSL Linux x86-64, GCC 13.3, C++17, `-O0`, Cairo, X11 and Xvfb.
The size is the `sizeof` value of the `WatchApp` (currently `WatchGui`), which was the GUI at the
time of the measurement, and the maximum usage is `stats().peak` of the integrated pool.

| App and test conditions | Capacity | Split Size | Integrated size | Reduced | Max Usage |
| --- | ---: | ---: | ---: | ---: | ---: |
| `halt` after starting appdemo, 3 copies of the command when registered | 212 cans | 21,808 B | 21,296 B | 512 B | 62 cans |
| appdemo After starting `halt`, register 4 commands directly | 212 cans | 21,808 B | 21,616 B | 192 B | 59 cans |
| appdemo2 Temporary filter registration and Esc release 24 times | 184 cans | 20,512 B | 20,256 B | 256 B | 121 rooms |

The number of slots in an existing Linux configuration has been maintained.
At the time, we added four command callbacks to `appdemo`'s `WatchGui` as members, which increased
the integrated size to 320 B.
Immediately after registering the four commands, the public pool usage is zero, and the maximum
usage for the above tests has been reduced by three.
96 B per slot, management space including sorting is 128 B per pool.
Both apps had zero usage and cumulative enrollment failures at the end of the test.
The maximum usage of `appdemo` does not include nested popup.
The maximum simultaneous use of the actual board must be checked separately.

The base 256-car pool itself is 24,704 B in size.
A separate boundary test alerted 205 spaces, returned 179 spaces, and checked for rewarning.
If you fill in 256 spaces, you will not be able to register on another list, and you can re-register
if you return one.
Can not delete re-registered items with the handle of previous generations.

### 2.2. Communication and load balancing between watch

[ExWatch](extk-1.2/libex2/exwatch.cpp) puts the address of the callback and data into the 64 fixed
queue used by multiple senders and one receiver.
The blanks are managed with a 64-bit mask and the spaces needed for a group are reserved at once.
Each item in the ring has a lower seven-bit distinction between an empty state(0) and the first slot
number in the group (1-64).
The number of active senders is managed separately.
Stops new postings when exiting, and releases queue and wake resources when all senders exit.
The way you wake up a pending watch depends on the operating system.
Linux uses a manual reset event that protects `eventfd` and Windows with mutex.
Removed mutex from the send-side queue.
If you already have notifications, you won't wake up the incoming watch again.
It is used by Linux and Windows build, where 64-bit atomic operations are always lock-free.
We do not guarantee the number of retrys and delivery times during competitions.

- The group that goes to `post()`, the same watch, uses `postBatch()`.
  If you can't accept all the groups, reject them altogether.
- The sender manages the call target and data.
  Stops sending when exiting and reuses the repositories after receiving watch's `fini()` succeeds.
- [ExWatchGroup](extk-1.2/docs/refdoc/en/api/ExWatch.md#exwatchgroup) assigns a new I/O to the watch
  with the lowest cumulative cost on a thread.
  Failure to register and release will cost the owner back.
  Excluded movement of running file descriptors and CPU utilization-based relocation.

### 2.3. I/O registration and timer

I/O registration slots and event arrays are secured at watch initialization.
Internal descriptors for wake and timer are also included in the registration limit.
[ExTimer](extk-1.2/libex2/extimer.cpp) keeps the parent/child link directly.
watch aligns expiry times with the intrusive red-black tree and stores both end nodes separately.
Set the order by the difference between the two expiration times and call them in the scheduled
order at the same time.
The minimum time limit is O(1), and the insertion and deletion are the worst O(log n).
[Development Note 18](extk-1.2/docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md) compares the
registration location and the cost of the iteration cycle.

### 2.4. GUI-less build and fixed buffer

Console app [appcore](extk-1.2/appcore/SDD.en.md) tests communication with `libec2` and outputs
results.
The UX example [appdemo](extk-1.2/appdemo/SDD.en.md) processes the input with `libex2` and draws the
screen.
By connecting the two apps via TCP, you can see the number of incoming and return times in the title
widget of appdemo.

[core.mk](extk-1.2/libex2/core.mk) selects the source required for watch and input output and
creates `libec2`.
`libex2` also builds this source directly, so it links one of two libraries to each executable.
On Linux, go to `extk-1.2/` and run `make -C libex2` to build the two libraries together.
When you run `make libec2` or `make libex2` in the same location, only the specified library is
built.
`appcore` only links to `libec2`, and the rest of the apps link to `libex2`.
Apps that require a shared widget, such as `appdemo2` and `appcai`, also link to `libextk`.

[ExStream](extk-1.2/docs/refdoc/en/api/ExStream.md#preparebuffers)'s byte ring, packet length and
destination storage and transmission limits are applied to both configurations in the same way.
In [Stream Test](extk-1.2/appdemo/tests/stream_fixed.cpp), use a single space for empty packets, and
when you reach either byte or slot limits, make sure that you retain your existing data and reject
it with `ENOBUFS`.
The default UDP output is 8 KiB and 64 bytes streams are 64 KiB and TCP is 256 KiB.
Datagram inputs use the default 64 KiB to maintain maximum reception size.
If the owner connects an array to `ExStream::Buffers`, it will not use the heap when preparing the
buffer.
In [External Storage Testing](extk-1.2/appdemo/tests/stream_storage.cpp), make sure that the
existing array and usage are maintained even if the buffer is overlapping or fails to replace due to
insufficient capacity.
One transmission is limited to up to 64 KiB and 64 write attempts.
In Linux, the retry timer is used for each stream if the write opportunity has yielded processing
before coming back.
In [watch test](extk-1.2/appdemo/tests/watch_common.cpp), handle the remaining post-exceptions and
ensure that the finished worker is excluded from the load balancing and posting target.

## 3. Renderers and image decoders

### 3.1. Renderer Selection

`make libex2` and `make appdemo` on Linux build EXGL by default.
Select Cairo as `RENDERER=cairo` and build two configurations as `RENDERER=both`.
On Windows, appdemo uses `libex2_exgl` by default.
When you specify `/p:RENDERER=cairo` in MSBuild, you use an existing `libex2` project.
[Common Settings](extk-1.2/libex2/renderer.mk) will rebuild the relevant source when you change the
SIMD option.
The `RENDERER=exgl` handles the drawing functions required for the demo on the CPU.
The OpenGL context is not used.
Glyphs are created as bitmaps during build and read during app initialization.
Use libpng on the build host when creating the default image pack.
If you change the renderer, the usage conditions for external libraries and fonts included in the
deployment are checked separately.
The limits for supported shapes, glyphs and area storage are outlined in
[EXGL Guide](extk-1.2/appdemo/EXGL.en.md).

### 3.2. Selected Actions in Decoder

| Type | Applied Processing | Rationale |
| --- | --- | --- |
| [PNG](extk-1.2/libex2/exim-io-png.cpp) | Keep the color value of the file and pre-multiply the alpha only once. | Fixing the screen gamma to 1.0 darkens the background image. We haven’t even adopted the 2.2. |
| PNG background and transparency | Expand `tRNS` to Alpha and do not pre-synthesize with `bKGD`. | The actual background is set at the drawing point. |
| [BMP](extk-1.2/libex2/exim-io-bmp.cpp) | Supports 8·16·24·32-bit uncompressed image and distinguishes the line direction and height. | Images of negative height must also return the same size in the lookup and decoding. |
| [JPEG](extk-1.2/libex2/exim-io-jpg.cpp) | If the error recovery status is separated from each call and the end of the file is cut, it is treated as a failure. | You cannot share global recovery buffers for simultaneous loading of different images. |

BMP and JPEG extend the pixel read from the output line to 32-bit from the back.
PNG also reuses the output row for interlacing.
JPEG maintains the traditional landscape and portrait 1/2 reduction and progressive type rejection
policies.
GIF support was not added.

Compare [S01051.PNG](extk-1.2/appdemo/res/img/S01051.PNG) to Cairo 1.18.0 and libpng 1.6.43 on WSL
Linux x86-64.
Among 1024×640 pixels, Cairo's direct loading and other pixels were reduced from 654,532 to 0.
This result shows that the color of the resource used in the test has been preserved.

### 3.3. EXGL image pack and optional decoder

[Host Generator](extk-1.2/appdemo/tools/exgl_images.cpp) reads both backgrounds with `ExImage` and
writes the pre-alpha multiplied ARGB32 into one file.
[Reading Path](extk-1.2/libex2/exglpack.cpp) checks the number of `XGI1` marks, checksums, and end
of files on the Little Endian device.
The upper limit for the entire pixel data is 64 MiB.
At startup, assign one buffer for each `ExImage` and read the pixel right away.
If it fails, release the image buffer that you have prepared this time.

| Option | EXGL Default | Rationale |
| --- | --- | --- |
| `CONF_IMAGE_PACK` | `y` | Reads two backgrounds in `.images` next to the executable. |
| `CONF_IMAGE_BMP` | `y` | Can be used without external decoder. |
| `CONF_IMAGE_PNG` | `n` | When turned off, both PNG reading and saving will fail. |
| `CONF_IMAGE_JPEG` | `n` | The default resource does not contain JPEG. |

To use the original build with `CONF_IMAGE_PACK=n`.
appdemo requires both BMP and PNG, and the PNG defaults to `y`.
I have a [Function to return failure](extk-1.2/libex2/exim-io-gif.cpp).
TIFF only has [Type Constants](extk-1.2/libex2/eximage.h).
Both formats do not decode in [loadFd()](extk-1.2/libex2/eximage.cpp).
The libtiff project in Windows remained external build dependencies.

Fixed statically linking `libex2` to fb0 Release on WSL Linux x86-64.
The shared library displayed by `ldd` in the default executable file is four, except for loaders and
virtual DSOs: `libstdc++`, `libm`, `libgcc_s`, and `libc`.
The pack of two 1024×640 backgrounds is 5,242,920 bytes and the font pack is 31,557 bytes.
The disk usage is higher than the original BMP and PNG, but there is no need to decode the two
images on the device.
[Pack Test](extk-1.2/appdemo/tests/image_pack.cpp) contrasts all pixels in both backgrounds in the
configuration on which the decoder is turned on, rejects the damaged pack, and then reuses the same
image object.

### 3.4. libextk Transition Range

The basic configuration of [libextk](extk-1.2/libextk/Makefile) is Cairo.
18 out of 27 failed in the initial survey, compiling the entire source as EXGL.
We have separated build from public header so that you can select EXGL only for products that
maintain the FreeType, HarfBuzz, and ICU paths for input and editing and draw fixed phrases.

| Target | Decision |
| --- | --- |
| [Button](extk-1.2/libextk/etbutton.cpp) | In Cairo, each widget reuses one recent glyph placement. |
| [The list view](extk-1.2/libextk/etlistview.cpp) | Sets the slot to the rest of the model index divided by the number of rows displayed. When you move one row, you replace only one new line that looks like it. |
| [EXGL Configuration](extk-1.2/libextk/extk.h) | Includes buttons, button group, layout, and list view only. font bitmap reads before entering the loop. |
| Surface, Input, XML and Builder | Keep up the Cairo. appdemo2, apptetris, appkodi and extkbldr also link to Cairo. |

[Glyph Batch Cache](extk-1.2/libextk/etlabel_p.h) compares the UTF-8 content with the Cairo font
object that reflects the size and options.
Replace the font and rewrite the same address to keep references from the font object so that you
can distinguish between the two.
Placement failure results are not saved, and phrases over 256 bytes are drawn as temporary objects.
Cairo can have dynamic allocations in the drawing process, even if it has a cache.

EXGL's `XGT1` pack stores regular 14·15px and thick 16px.
Reads from the same core, distinguishing it from the existing `XGF1` pack of appdemo.
[Opaque Solid Color Fill](extk-1.2/libex2/exglblend.h) is written in SSE2 and NEON in 16 pixels and
4 pixels increments and the rest is treated as normal C++.
Because the object layout of the two renderers is different, one program links between libraries of
the same configuration.

#### 3.4.1. Widget drawing measurement

Measured on WSL Linux x86-64, Ryzen 7 5700G, GCC 13.3 `-O2`, single logical CPU, 800×480 memory
canvas.
The median value measured 12 times per 220 frames after drawing 130 frames first, and the unit is
s/frame.
A single button is 3,000 frames per session.
Excluded window output and input processing.

| Scene | Cairo International Airport | Apply Cache Cairo | EXGL |
| --- | ---: | ---: | ---: |
| One button | 14.80 | 2.88 | 1.69 |
| 24 Buttons | 361.18 | 72.40 | 41.01 |
| Hangul 10 | 209.17 | 58.97 | 55.30 |
| Scroll 10 of 110 Hangul | 212.71 | 82.18 | 55.06 |
| Binh 10 | 29.09 | 27.86 | 20.57 |
| ASCII Line 10 | 134.32 | 70.90 | 52.53 |

The Cairo result of the six scenes matched the pixel units before the change.
EXGL differs in glyph placement and kerning between Cairo and pixel.
By measuring the glibc allocation function in separate executions, the allocation count per 24
frames of buttons was reduced from 1,344 to 48 in Cairo.
EXGL did not have an assignment during each of the six pre-arranged scenes 100 times.
It does not include model changes, widget creation, random user callback and the cost of the actual
board.

## 4. Moving bitmap operations to ExImage

### 4.1. Implementation and scope of responsibility

Maintain image ownership, file loading, surface management, and existing call formats in
[ExImage](extk-1.2/libex2/eximage.h).
The operation of the existing `exim-draw.cpp` was moved to
[exglbitmap.cpp](extk-1.2/libex2/exglbitmap.cpp).
Copying and moving of the `ExImage` to prevent buffer and deduplication of the surface is
prohibited.
[bitmap See](extk-1.2/libex2/exglbitmap.h) distinguishes between the original and the target write
permission.

The bitmap reference leaves only the pixel address, width, height, and line spacing.
Lend source only during invocation and retain the size and ownership of the `ExImage` object.
The EXGL back buffer keeps row spacing even if you shrink it, so the row address is always
calculated as `bpl`.
The damage region, the origin shift and the half pixel interpolation remain in
[EXGL Renderer](extk-1.2/libex2/exgl.cpp).

| Operation | Implemented | Actions to Keep |
| --- | --- | --- |
| `Blit()`, `BlitRgb()` | After the meeting, `memcpy()` | Both existing functions are copied up to alpha, and the original and target are different images. |
| `BlitAlpha()` | Copy only alpha channels | Preserves the target RGB. |
| `fillBox*()`, `drawBox()` | Share coordinate cropping and separate write rules by operation | `fillBox()` OR computes the existing alpha and input colors. It is different from `solid()`. |
| `fillBox*Ex()` | Handles dividing of internal and external areas | If a valid box is outside the image, fill it with an external color. |
| `preMultiply()` | Convert RGB to [exglScale()](extk-1.2/libex2/exglpixel.h) | Restores the original alpha so that the alpha itself does not multiply again. |
| `BlitAlphaOver()` | Share common C++ branches with [ExGlBlend::composite()](extk-1.2/libex2/exglblend.h) | Maintain rounding and transparent pixel processing results on pre-multiplied ARGB32. |

If you change only alpha, you may have a pixel whose color content is greater than alpha.
Limit the addition result by color to 255 as usual.
In normal C++, skip the transparent pixel and copy the opaque pixel directly.
Only the read-only resource is fully transparent, opaque, or binary alpha.
`ExImage`'s write operation clears the record.
Images written directly to `bits` from the outside are not read-only.

`CR_OPERATOR_CLEAR` leaves the remaining portion of the existing pixel according to the entire
alpha.
Apply two-color linear gradients to `cr_paint()` and `cr_paint_with_alpha()`.

### 4.2. Temporary implementation measurement and selection

Measured on WSL Linux x86-64, Ryzen 7 5700G, CPU 8 fixed, GCC 13.3, `-O2`.
The 1024×640 ARGB32 buffer was processed nine times in a row, and the median of the hour was
obtained.
For general C++ candidates, we applied `-DEXGL_SCALAR -fno-tree-vectorize`.
Except for the pixel buffer allocation and decoding.

| Test configuration | Operation | Conventional ExImage (  s) | Common Operational Candidates (  s) |
| --- | --- | ---: | ---: |
| General C++ | Copy Row Units | 234.8 | 88.2 |
| General C++ | Random alpha synthesis | 2,296.7 | 1,251.9 |
| General C++ | Transparent pixel 90% | 1,020.0 | 1,221.1 |
| General C++ | opaque image, no pre-determined | 261.6 | 1,226.2 |
| SSE2 | Random alpha synthesis | 2,221.3 | 257.2 |
| SSE2 | Transparent pixel 90% | 893.9 | 261.9 |

Maintaining a branch that skips transparent pixels in normal C++ reduces the processing time of
transparent pixels by 90% to 852.8   s.
Thus, we maintained a transparent, opaque pixel branch of regular C++ with a copy of the row units.
If the original is opaque and the full alpha is 255, you can copy it to `memcpy()`.

This is the result of the computation units tested outside the repository.
[appdemo Background drawing](extk-1.2/appdemo/src/view/wndmain.cpp) uses `blitRgb()` and
`cr_paint_with_alpha()`, so full screen performance must be measured separately.

### 4.3. appdemo Measurement after Transfer

On the Ryzen 7 5700G on WSL Linux x86-64, CPU 8 was fixed and measured at GCC 13.3.
Both EXGL configurations are fb0 release build using the same decoder and `EXGL_SIMD=auto`.
In the 800×480 memory canvas with [Measurement tool](extk-1.2/appdemo/tests/render_bench.sh), each
scene was taken five times, 96 times, and the median of each turn was retrieved again.

| Item | Formerly EXGL | EXGL after the transfer |
| --- | ---: | ---: |
| Full Screen Drawing | 855.7 µs | 760.2 µs |
| Image Scene Drawing | 199.3 µs | 144.2 µs |
| static linking executable that removes symbols | 351,224 bytes | 355,320 bytes |
| Full screen Allotment/unrelease of 64 times drawing | 0th·0th | 0th·0th |

The pixel of the EXGL screen compared matched.
This figure does not include the time to transfer to a real device and the performance of the board.
If you build both libraries and executables, you can select only the configuration to use when
deploying them.

## 5. Verification and remaining work

Linux x86-64 uses `extk-1.2/` as the working directory.
Regression checks for decoders, renderer, and watch run with the following command:

```bash
out="$PWD/out/rel"
make -j6 appdemo CONF_X11=n RELEASE_BUILD=y OUTDIR="$out" \
    RENDERER=both CONF_IMAGE_PNG=y CONF_IMAGE_JPEG=y
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
for mode in epoll ppoll timerfd; do
    bash appdemo/tests/watch_test.sh "$mode"
done
```

[Scan Image](extk-1.2/appdemo/tests/image_decode.cpp) uses real background and generated samples.
[Renderer Scan](extk-1.2/appdemo/tests/render_test.sh) also performs image inspection of EXGL.
WSL has passed the ASAN/UBSan test of fb0 and X11 build and decoder of two configurations.
[Bitmap Scan](extk-1.2/appdemo/tests/image_bitmap.cpp) checks for different line spacings and
boundary coordinates, alpha retention, and allocation count during write operations.
I checked for general C++, packed and SSE2 with ASan·UBSan.
The NEON operation, which was cross-build with AArch64, contrasted the results in QEMU.
Windows build and execution results are outlined in Section 12, and unresolved tasks and validation
conditions in Section 13.
The ARM board's screen, touch, and performance verification remains.

`ExWatch`, `ExTimer`, and `ExModalCtrl` memory placements have changed.
Replacing only shared libraries with existing apps is incompatible with new memory deployments.
You need to build the app and its related libraries back into the same header and distribute them
together.

## 6. C++ RTTI and exception handling

### 6.1. Scope of application and selection methods

[Common build settings](extk-1.2/libex2/profile.mk) is applied to static/shared libraries and apps.
The default values for both options are EXGL to `n` and `y` to Cairo.
Libraries and apps that use the same class hierarchy build with the same settings.
Reusing the output directory recompiles the C++ object when the options change.

Run on `extk-1.2/` on a Linux host.

```sh
make -j8 appdemo CONF_RTTI=n CONF_EXCEPTIONS=n RELEASE_BUILD=y
```

| Settings | GCC | MSVC |
| --- | --- | --- |
| `CONF_RTTI=n` | `-fno-rtti` | `/GR-` |
| `CONF_EXCEPTIONS=n` | `-fno-exceptions` | `/EHs-c-`, `_HAS_EXCEPTIONS=0` |

`ExIsType()` and `ExIsBase()` in [ExObject](extk-1.2/libex2/exobject.h) use `ExTypeInfo`, so you can
also use C++ RTTI off.
In MSBuild, specify `/p:CONF_RTTI=n /p:CONF_EXCEPTIONS=n` for the `appdemo` project.
When deploying with other libraries, build again by matching the header and compilation settings.

### 6.2. Failed handling

- [exassert2()](extk-1.2/libex2/exdebug.h) diagnoses and terminates internal errors.
  Removed the code that threw string as an exception.
- [Settings](extk-1.2/appdemo/src/env.cpp) ignores values that are outside the wrong number and
  range.
  [Initialization](extk-1.2/appdemo/src/appdemo.cpp) checks for mandatory resource loading and
  worker startup results.
  If it fails, clean up the resources you have prepared and return `EXIT_FAILURE`.
  Use `catch` of the entry point only in the configuration with the exception turned on.
- `ExImage`, `ExWindow`, `ExWidget`, and `create()` return `nullptr` if they do not get the object
  storage space.
  String, the internal allocation of containers and managed connections remains a separate
  constraint.
  Turning off exceptions does not mean that you can recover from all memory shortages.
  Callbacks called from the main loop are designed to avoid throwing exceptions.
- Decoding error recovery in libpng and libjpeg keeps it independent of the C++ exception.

### 6.3. Linux Test Results

Built with fb0 release and `-O2` in GCC 13.3 on WSL Linux x86-64.
Below is a static link to `libex2` from the same source and the size applied to GNU `strip -s`.

| RTTI | Exceptions | Cairo (byte) | EXGL (byte) |
| --- | --- | ---: | ---: |
| Shh! | Shh! | 416,760 | 359,416 |
| Off | Shh! | 412,664 | 351,224 |
| Shh! | Off | 400,296 | 342,952 |
| Off | Off | 392,104 | 334,760 |

We changed your settings on the same output path, returned to the first setting, and re-checked the
size.
Both renderers responded to 512 tests for watch guns and bundles in each setting.
Both functions are checked for the type of `ExWindow` and the inheritance of `ExWidget` in the
string fb0 static and shared links.
Both renderer returned exit code 1 if there were no required resources.
Both functions have passed the watch test even on the trailing X11 shared link.
This test does not open the X11 screen.

In the epoll, popol, and timerfd configurations, we passed the watch, timer, and inline callback
tests.
The assignment and release of the measurement intervals of the guns and bundles were zero,
respectively.
This does not mean an allocation count for the entire app or an external library.

## 7. Windows Unicode builds and UTF-8

Visual Studio 2022·2026 `libex2` and `appdemo` `Unicode` and `/utf-8` were applied.
Replace command line [Entry point](extk-1.2/appdemo/src/appdemo.cpp) to UTF-8 in `wWinMain`
Maintains the public argument format of `ExApp::init()` and keeps string until exit.

[Module Paths](extk-1.2/libex2/exthread.cpp) reads to `GetModuleFileNameW()`.
The path to [Resources](extk-1.2/appdemo/src/res.cpp) and the configuration file is not cut to a
fixed length.
GDI font, shared memory name and debug output are converted from fixed buffer.
[Window Title](extk-1.2/libex2/exwindow.cpp) uses a fixed buffer when less than 512 bytes and a long
title uses the existing string transformation path.

[Enter Native Character](extk-1.2/libex2/exwproc.cpp) keeps the top gate for each window.
When the pair is complete, it passes one code point to the filter and handler.
If you lose focus or destroy a window, it clears the standby state.
The self-published `ExMsg` uses code points as they are.

On Windows, code page 949, we linked the Debug default configuration of Visual Studio 2026 x64 and
the Release configuration that turned off RTTI and exceptions.
With [Unicode Test](extk-1.2/appdemo/tests/unicode_win32.cpp), we have identified Hangul, Imoji,
Combined characters, invalid UTF-8 and UTF-16, cross character input with window title, and shared
memory with font.
In a separate test, we saw how to save and read the INI file, initialize the font and background
image.
Visual Studio 2022 runs and the actual IME combination, device screen and touch verification remain.

## 8. Sharing the image file input code

[ExImage::loadFd()](extk-1.2/docs/refdoc/en/api/ExImage.md#loadfd) receives the file descriptor on
Linux and the sync file handle on Windows as `ExIoFd`.
`load(path, query)` selects the format as an extension and calls `loadFd()` by opening the file
once.
In Windows, we distinguished function names so that they are not obscured when passing `nullptr` to
handles and paths.

The file is owned by the caller.
Decodes from scratch and attempts to restore file location even from lookup and failure paths.
Do not use or pass pipes at the same time as other threads that share the file location.
JPEG reads the same handle as 4,096 bytes input buffer and `jpeg_source_mgr`.
The pixel storage and external decoder allocate memory, so it is read at the initialization stage.

[Image Test](extk-1.2/appdemo/tests/image_decode.cpp) contrasted Linux's Cairo·EXGL with Windows'
Cairo's pixel read by path and handle, lookup and location of the file after failure.
Checked for truncated input, large JPEG annotations and invalid formats.
I also passed the Cairo decoder test with ASan and UBSan on Linux.
On Windows, PNGs of more than 260 characters in the Hangul and Imoji paths were also read in two
ways.

## 9. Basic image operations and output

[ExImage and EXGL development notes](extk-1.2/docs/devnote/en/09_ExRender_With_ExImage_And_EXGL.md)
recorded input, memory placement, synthesis paths and measurement conditions.
[Default operation](extk-1.2/libex2/exglbitmap.cpp) is shared in two builds.

- Pixel read/write and `fill()` use the pre-multiplied 32-bit ARGB storage values.
  Maintains alpha-binding rules for existing `fillBox()`.
- `makeTrans()` compares RGB keys that reflect the original alpha.
  `makeGhost()` is defined as `applyOpacity(128)`.
  Grayscale, invert and invert are handled in place.
- `scaleFrom()` fills the target in the original area in a recent fashion.
  The `rotateFrom()` rotates at a 90 degree multiple.
  Both functions are called separately by the caller to prepare the target buffer.
- PNG storage supports paths and open files.
  You need a row of conversion space and libpng workspace to exclude it from looping in the main
  loop.
  `savePngFd()` does not record and close from the current location.

The direct and surface synthesis of [Results](extk-1.2/docs/devnote/image/summary.csv) uses the same
mixed alpha image and the output byte was matched.
In the entire scene, [Pixel Differences](extk-1.2/docs/devnote/image/quality.csv) is used to check
the pre-deployment letters and shapes together.

## 10. ExThread lifetime and module paths

In
[Run two threads](extk-1.2/docs/devnote/en/11_Window_Message_Thread_Design.md#4-implemented-architecture),
the first thread handles the common input and output with `exWatchMain`.
`ExApp::runGui()` connects `exWatchDisp` and `exWatchLast` to a separate GUI thread.
Manage the lifetime, modal, display and GUI timer of windows and widgets in this thread.
The two loops hold each other’s locks and don’t wait to finish.
Exit requests are forwarded to `setHalt()` even if the queue is full.
`libec2` does not have a GUI thread, and `exWatchDisp` is `nullptr`.

[ExThread](extk-1.2/libex2/exthread.h) and [Implementation](extk-1.2/libex2/exthread.cpp) maintain
the life of thread objects and callback receivers as they are managed by the caller.
The creation and exit waits are handled by one owner in order.
The detector does not automatically wait.

| Status | Entry Point | Now back to `Idle`. |
| --- | --- | --- |
| `Borrowed` | `ExInitProcess()` registers Main Watch. | `ExFiniProcess()` unregisters. |
| `Joinable` | Create a worker thread to wait for the end. | The owner of the `join()` succeeds. |
| `Detached` | Creates a thread to run separately. | worker thread is the last to use the object. |

`Idle` means that the library has finished using the object.
The task of waiting for the operating system to close is using `Joinable`.
`ExWatch::fini()` requests a stop on the secondary watch and cleans up the resources after
successful shutdown.
If you wait for self-exit, it returns `false`, so the owner cleans it up again.

- Record handles and IDs on the side of the thread.
  Use mutex only at startup to see the initialized value of the task function.
  The Windows handle on the Run Separate closes on the creation side.
  The Main Watch holds a cloning handle pointing to the same object in another thread.
- After a wait time on Windows, the `join()` returns the `false` and maintains the handle.
  Linux ignores `wait` as it is, and you can wait for `pthread_join()` to fail again.
  If the stack size is `create()` to 0, the operating system defaults.
  If the second argument `stacksize` in `ExWatch::init()` is 0, use the current thread.
- `Proc` stores the function pointer in a fixed space and calls it as its original type.
  When you receive a derived thread pointer, it checks if the object you want to run with is the
  same as the receiver.
  `thread_local` pointer manages your registration information, so you don't create TLS keys
  separately.
- The system time is read in nanoseconds from the Unix reference time, and the seconds in
  `ExTimeVal` are stored in 64-bits.
  The elapsed time uses `ExGetTickCount()`.
  `ExIsValidAddress()`, which has always been successful on Linux, has been removed.

The module path writes
[preferred_separator](https://en.cppreference.com/cpp/filesystem/path/make_preferred) in C++17.
[Windows Path](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file) converts to
UTF-8 and uses a backslash to keep the delimiter of the drive root.
Linux interprets only slash separators and preserves backslash in filenames.
Registration and release logs link paths and filenames in the same function.

`ExInitProcess()` returns `false` when it fails.
`ExApp::init()` without return value will stop when registration fails.
The memory placement of thread and watch changes, so we rebuild the libraries and apps we use
together.
[Regression tests](extk-1.2/appdemo/tests/thread_runtime.cpp) checks the thread state, retry, and
log output of both TLS and the operating system.

### 10.1. Recursion mutex integration

Write [ExMutex](extk-1.2/libex2/exevent.h) as a common lock for thread start, watch, and message
queues.
`ExThread::Mutex` and `ExThreadMutex` are aliases for existing callers.
The object size and symbol change, so we rebuild the library and apps together.

- [Lock implementation](extk-1.2/libex2/exevent.cpp) uses `PTHREAD_MUTEX_RECURSIVE` on Linux and
  `CRITICAL_SECTION` on Windows.
  There are no special conditions for recursion processing.
  Each lock does not allocate or release memory from the library.
- Own thread identifies with the address of the TLS variable so that it can be distinguished even
  before `ExThread` registration.
  The owner lookup uses an atomic variable and the number of recursion updates only within the lock.
  Synchronization of shared data is handled by native mutex.
- `trylock()` is not waiting.
  If you unpack a mutex that you don't own, diagnose it with `exassert` and return `false`.
  `ExAutoLock` will also stop running when acquisition or release fails.
  The caller that has to deal with failure and keep running locks itself and checks the return
  value.
- The owner must release all locks before the thread is finished.
  Mutex will only expire when there is no thread waiting or using it.
  [ExMsgFifo](extk-1.2/libex2/exmessage.cpp) uses a range guard and unlocks the queue before
  handling Windows messages.

On Ryzen 7 5700G, Linux compared WSL x86-64 to GCC 13.3 `-O2` and Windows to Visual Studio 2026 x64
Release `/O2`.
Each thread increased the shared integer 200,000 times and recorded the median measured seven times.
Units are ns/times divided by the total number of increments.
The recursion test is closed twice by one thread, and the competition test is unlocked once by two
threads.

| Environment | Implementation | Object Size (B) | Single | Recursion | Competitions |
| --- | --- | ---: | ---: | ---: | ---: |
| Linux | Original `ExMutex` | 104 | 22.54 | 39.55 | 22.82 |
| Linux | Original `ExThread::Mutex` | 40 | 12.10 | 19.57 | 34.91 |
| Linux | Integrated `ExMutex` | 56 | 13.09 | 23.04 | 43.01 |
| Windows | Original `ExMutex` | 16 | 614.72 | 1226.90 | 4196.79 |
| Windows | Original `ExThread::Mutex` | 40 | 8.26 | 12.68 | 9.90 |
| Windows | Integrated `ExMutex` | 56 | 9.13 | 15.81 | 12.34 |

Existing Windows object sizes do not include the cost of resources for the kernel mutex.
Compared to the existing `ExThread::Mutex`, the number of owners and recursion management has
increased by 16 bytes.
Compared to the existing `ExMutex`, both environments have reduced the lock cost of a single thread.
On Linux, if two threads continue to compete over a short threshold, costs have increased.
This test is affected by thread scheduling in addition to lock competitions and does not show watch
response times or actual embedded board throughput.

## 11. Registering nested modal loops and handling responses

[ExWatch](extk-1.2/libex2/exwatch.h) only registers `ExModalCtrl` once the caller has placed it on
the stack.
After registering with `beginModal()`, display the widget and wait with `runModal()`.
If you have already responded to the initial focus callback, return immediately.
If an error is returned before execution, the destructor of the control object cleans up the
registration.

Copies the `ExModalHandle` identifying the watch and the registration number to the respondent.
Only the first response of `endModal()` and `cancelModal()` can be recorded in other threads.
When an external call receives a response first, it returns from the inside call, and each call
releases only its own registration.
Keep watch until the respondent completes the task, and the life of the response pointer is managed
by the caller.
Removed a compatible API that responded with a modal control global function and a control object
pointer.
Use the same watch for registration, execution, response and cancellation.
The message handling function and modal stack are placed inside `ExWatch` and the exit state is
managed by `ExModalEnd`.
The final response is read from `ExModalResult`, which is returned by `runModal()`.
`ExMainLoop()` and `ExQuitMainLoop()` are responsible for running and exiting apps.

The default depth is 8 steps including the main loop and is adjusted by the constructor.
When you reach the first 80%, you will output a warning and reject registrations that exceed the
limit.
[EtDialog](extk-1.2/libextk/etdialog.cpp)'s synchronous session uses the caller's stack.
`exec(ExWatch&, ExWidget*)` fails before the display if the watch received as argument is different
from `exWatchDisp`.
This is because `exWatchDisp` manages input queues and screen updates.
`accept()` and `reject()` respond with the watch and handle stored by the sync session.
Asynchronous sessions share 8 slots per thread and return the slot before calling the completion
function.
The small capture is stored in `openInline()`.
Within the `open()`'s creation of `std::function` and the user callback, separate assignments can
occur.

Check for nesting recursion and reuse in [watch test](extk-1.2/appdemo/tests/watch_runtime.cpp) and
[The Dialog Test](extk-1.2/libextk/tests/dialog.cpp).
`ExWatch` and `ExModalCtrl` change their memory placement, so we build libraries and apps together
again.

## 12. Build and runtime tests on Windows

Tested on Windows 11 Pro x64 on 2026-12-26 (build 26300.10253, code page 949).
The base commit `ecb1dbd` copied the source to a separate directory, including changes to the
workspace.
No previous build outputs were used.
I used MSBuild 18.13.2 and MSVC 14.52 in Visual Studio Community 2026.

### 12.1. Build Configuration

The 13 project results below are the record before the EXGL default transition.
After the conversion, build and execution can be found in Section 12.3.

Visual Studio 2026 developer uses `extk-1.2/` as working directory in PowerShell.
Tests that turn off RTTI and exceptions run on separate copies to avoid mixing the base
configuration with the output.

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
| [Solutions](extk-1.2/build-vs2026/extk-1.2-vs2026.sln) All | x64 Debug·Release | Both have built 13 projects. |
| appdemo and Dependency Project | x64 Release, RTTI·Exception off | We passed the link and we checked `/GR-` and `/EHs-c-` in the compilation records of appdemo and libex2. |

In the default configuration, we built appdemo, appdemo2, apptetris and extkbldr.
In `libex2`, both configurations had one C4244 and C4996 warnings, respectively.

### 12.2. Scope of execution and results

Build [appdemo2 Execution Test](extk-1.2/libextk/tests/appdemo2/win32.cpp) with MSVC and run it in
Debug and Release in appdemo2 respectively.
Both components passed the next test.

- Verify the ID of the process executed by the command pipe and resize it from 800×480 to 736×416.
- Open list view to send Shift+Tab and check Hangul `WM_CHAR`, wheel input accumulation and mouse
  capture release.
- Save the screen and text with the Unicode path and check that the process exits normally after the
  exit request.

The following tests were run separately with MSVC x64 Debug.

| Tests | Passed Scope and Conditions |
| --- | --- |
| [thread](extk-1.2/appdemo/tests/thread_runtime.cpp) and [timer](extk-1.2/appdemo/tests/watch_timer.cpp) | thread life, timer and nested modal processing |
| [Callback](extk-1.2/appdemo/tests/watch_lambda.cpp) and [The Dialog](extk-1.2/libextk/tests/dialog.cpp) | Capture, re-registration, callback pool and `testDialog()` called from a separate entry point |
| [Unicode](extk-1.2/appdemo/tests/unicode_win32.cpp) and [IME](extk-1.2/libextk/tests/win32/ime.cpp) | Character conversion and mock combination input, focus processing |
| [Text](extk-1.2/libextk/tests/win32/text.cpp) | I turned on `/Zc:lambda` and checked the event, UTF-8, Hangul input and placement in `extk-1.2/appdemo2/`. |
| [Bitmap](extk-1.2/appdemo/tests/image_bitmap.cpp) and [Decoder](extk-1.2/appdemo/tests/image_decode.cpp) | In the empty working directory, we checked the pixel operation, BMP·PNG·JPEG, and the long Unicode path. |

The test results were recorded at 02·13·14 in verse 13.
The screen behavior of Visual Studio 2022 and MSYS2, the actual IME combination, touch devices and
three other apps was not checked at this time.

### 12.3. EXGL Retest after Basic Conversion

Visual Studio 2026 identified x64 Debug and Release build of solutions, including `libex2_exgl` and
`exgl_bake`.
Only `appdemo.exe`, `appdemo.fonts` and `appdemo.images` were copied to an empty directory
containing Hangul.
Both configurations created a window and returned exit code 0 after the close request.
In Debug, we also built the Cairo transition and the original image configuration of EXGL.
The solution for Visual Studio 2022 was to check the appdemo Release build with the v145 tool in
2026.
It was not verified by the v143 tool of 2022.

## 13. Open issues for libex2

Unresolved items investigated at 2026-12-26.
If you resolve each item and verify with fewer conditions below, remove it from this list.
If only part is resolved, only the remaining tasks and validation conditions are reduced and the
item number is retained.
Items that decide to maintain the current design after the measurement leave the basis in the text
and remove it.

When introducing a fixed repository, it records its capacity, current and maximum usage, and number
of failures, like the callback pool.
80% usage warning and slot reuse are also checked.

Linux tests were run on WSL x86-64 with GCC 13.3 and fb0 static linking configurations.
The allocation count and cumulative request amount are measured by the test program and static
library.
The Windows watch test was run in the x64 Debug configuration in verse 12.

### 13.1. P0 · End and event delivery, resource depletion

- **01 · Linux Shutdown Request Guarantee** [ExQuitMainLoop()](extk-1.2/libex2/exapp.cpp) and
  [Main Window Destruction](extk-1.2/libex2/exwindow.cpp) publish `WM_QUIT` in the general message
  queue.
  The queue ended with 255, but the spare timer stopped watching after 50 ms with 256.
  Separate from the queue, keep the exit request and exit code and wake the pending watch.
  With a queue full, make sure both paths exit the nested loop and the main loop.

- **02 · Reflect Windows I/O registration changes**
  [Windows implementations](extk-1.2/libex2/exwatch_w32.cpp) wakes up when registration changes.
  Wait for the pending queue to finish before deleting your registration.
  Measure add, replace, and delete delays in Windows Live and check if previous callbacks are not
  running.

- In **04 · Recover Screen after EXGL Area Storage Depletion**
  [Fixed Storage](extk-1.2/libex2/exglregion.cpp), crossing 17 vertical and 16 horizontal zones will
  exceed 256 limits per block.
  Returning all blocks will keep [Display](extk-1.2/appdemo/src/lcdout.cpp) from stopping.
  The update region can be zoomed in to the full screen, but discards the frame that failed to clip
  correctly.
  Exceed block size and number limits respectively, and make sure that the next normal frame is
  displayed without restarting, and that the pixels outside of the clipping do not change.

- **13 · Handle exit requests when an internal message is pushed on Windows**
  [dispatch()](extk-1.2/libex2/exwatch.cpp) checks the OS queue even during internal queue
  processing.
  In Windows GUI build, continue to replenish 64 internal messages and 128 internal messages to see
  if you can exit without a spare timer and handle input and nested modal responses.

### 13.2. P1 · Runtime allocation and processing delays

- In the **05 · widget Destruction and delay collection list**
  [The widget is destroyed](extk-1.2/libex2/exwidget.cpp) test, 792 bytes were assigned to destroy
  the root and 32 children, 33 times.
  Use a separate intrusive list in [Delayed collection](extk-1.2/libex2/exapp.cpp) with destruction
  notices.
  Keep notification sequences in the nested destruction and ensure that each is collected only once
  and that no list assignments are available.

- **06 · Prepare for the first focus movement and life state**
  [The focus path](extk-1.2/libex2/exwindow.cpp) has 256 spaces per thread, and
  [Browse Candidates](extk-1.2/libex2/exfocus.cpp) will circle the tree twice.
  In this state, we allocated 1,320 bytes across 33 tours, including the root, for the first 32
  widgets, and there was no assignment in the second tour.
  Prepare the lifetime status of the [ExLife](extk-1.2/libex2/exlink.cpp) in the initialization
  step.
  Make sure that both initial and recurring moves are unallocated and that the action is maintained
  during nested calls and target destruction.

- **07 · ExStream's Reciprocal Transmission Limit** Limits the number of bytes and write attempts
  per call.
  When multiple senders continue to fill the queue, the maximum delay of different I/Os and timer is
  measured by equipment.

- In **08 · Area Storage Policy of Cairo and EXGL** [ExRegion](extk-1.2/libex2/exregion.cpp), after
  100 repetitions of combining 16 squares, the Cairo configuration allocated 768,000 bytes over
  1,500 times, and the EXGL configuration was unallocated.
  Allows you to select fixed storage independently of renderer.
  If the two configurations have the same area operation results and you select a fixed storage,
  make sure that you don't allocate memory during the operation.

- **09 · message Queue inner pointer return cleanup** [ExMsgFifo](extk-1.2/libex2/exmessage.h)'s
  search, withdrawal and posting results can point to the queue slot.
  Toggles the caller with message copy and success or not.
  If the queue is rotated one turn, the copied value is retained and the receiver expiration and
  merge of the movement message are checked to make sure it is normal.
  The life of the external pointer in the message is managed by the owner.

- **14 · Check I/O capacity and duplicate initialization of Windows watch** Linux and Windows use
  the same initialization check.
  Test capacity 0 and redundancy wipe rejection, normal wipe after failure, wake and shut down, and
  restart over and over again in Windows Live.

### 13.3. P2 · Platform Commons and Performance Review

- **10 · Communication between Windows watch** [ExWatch](extk-1.2/libex2/exwatch.h)'s `post()`,
  `postBatch()` and `ExWatchGroup` are common.
  Test multiple senders' posting order, batch registration failure, reuse after queue saturation,
  and repeat posting during shutdown.

- **11 · watch Load Distribution Standard** [ExWatchGroup](extk-1.2/libex2/exwatch.cpp) selects
  watch as the sum of registration costs.
  Mix different I/O processing times with the same number of registrations to measure callback run
  times and timer delays.
  Determine how the new registration reflects the actual load and compares the current delay and
  measurement costs.

- Reduced the interim insertion cost of the **12 · Timer expiration delay measurement on board**
  [TimerSet](extk-1.2/libex2/extimer.cpp) and measured the
  [Reservation Fee](extk-1.2/docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md#4-performance-comparison)
  on the host.
  The board records the number of active timer, the percentage of intermediate insertions, and the
  number of times it has processed 64 at a time.
  Change the screen update and input/output load and compare the maximum value with the 99th
  percentile of the delay from the scheduled time to callback entry.

- The default setting for `/std:c++17` in MSVC in lambda in **16 · Windows Repeat Test Environment**
  [Text Test](extk-1.2/libextk/tests/win32/text.cpp) was C3493 when referring to `iterations`.
  When you add `/Zc:lambda`, it passes through the same source.
  [JPEG Test](extk-1.2/appdemo/tests/image_decode.cpp) had an exception from `copy_file()` to
  Windows Error 80 when `short.jpg` was still running the second time in the same directory.
  The test command for MSVC specifies lambda options and font reference paths, and prepares an empty
  directory for each image test.
  Run two tests in a row to see if you get the same result.

- In **17 · Type conversion and string replication warning in x64 build**
  [Merge regions](extk-1.2/libex2/exregion.cpp), C4244 occurs when the pointer difference is applied
  to a 32-bit index.
  Check the range, convert it, expand the index format, and see the result of merging large areas.
  C4996 occurs when [Set widget name](extk-1.2/libex2/exwidget.cpp) calls `strdup()`.
  Use `_strdup()` on Windows and review it to release an existing name after successful replication.
  Test the name reset and allocation failures and see if the warning is gone in both build
  configurations.
