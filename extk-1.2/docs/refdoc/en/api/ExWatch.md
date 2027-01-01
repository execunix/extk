# ExWatch class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExWatch.md)

On Linux and Windows, each watch runs timer and I/O callbacks one at a time on a single thread. The receiving watch also runs [work posted](#post) by other threads on its own thread.

[libex2/excu/exwatch.h](../../../../libex2/excu/exwatch.h) · [libex2/excu/exwatch.cpp](../../../../libex2/excu/exwatch.cpp) · [libex2/excu/exwatch_w32.cpp](../../../../libex2/excu/exwatch_w32.cpp) · [libex2/extk/exmodal.h](../../../../libex2/extk/exmodal.h) · [libex2/extk/exmodal.cpp](../../../../libex2/extk/exmodal.cpp) · [libex2/excu/extypes.h](../../../../libex2/excu/extypes.h)

For a console app, link `libec2` and include `<excu2.h>` before other EXTK headers. GUI apps link `libex2` and include `<extk2.h>`. The two builds use different `ExWatch` layouts, so use the same `EX_CORE_ONLY` setting for the app and its library. Only `libex2` provides the [modal loop API](#beginmodal).

[`init`](#init) · [`process`](#process) · [`ExHookProc`](#process) · [`fini`](#fini) · [`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [`ioDel`](#iodel) · [`post`](#post) · [`postBatch`](#post) · [`setPostBudget`](#post) · [`getPostBudget`](#post) · [`setTimerCheckInterval`](#post) · [`getTimerCheckInterval`](#post) · [`postOverflows`](#post) · [`Latest`](#post) · [`guiloop`](#beginmodal) · [`beginModal`](#beginmodal) · [`runModal`](#beginmodal) · [`endModal`](#beginmodal) · [`cancelModal`](#beginmodal) · [`modalDepth`](#beginmodal) · [`modalLimit`](#beginmodal) · [`modalPeak`](#beginmodal) · [`ExWatchGroup`](#exwatchgroup) · [`enter`](#enter) · [`leave`](#leave) · [`isOwner`](#isowner) · [`wakeup`](#wakeup) · [`setHalt`](#sethalt) · [`getHalt`](#sethalt) · [`getTick`](#gettick) · [`getTickMs`](#gettick) · [`ExGetTickCount`](#gettick)

## init

Prepare a watch to dispatch I/O and timer callbacks.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef EX_CORE_ONLY
explicit ExWatch(const char* name) noexcept;
#else
static constexpr size_t DefaultModalLimit = 8U;
explicit ExWatch(const char* name, size_t modalLimit = DefaultModalLimit) noexcept;
#endif
bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);
template <size_t IoSlots, size_t Posts = PostCapacity> class Storage;
template <size_t IoSlots, size_t Posts>
bool init(Storage<IoSlots, Posts>& store, size_t stacksize = 1048576UL);

ExHookProc hookStartup;
ExHookProc hookProcess;
ExHookProc hookCleanup;
void flushCallbackWarnings() noexcept;
```

**Arguments**

- `modalLimit` — Maximum depth of modal registration in a GUI build, including the main loop. The default is 8. Zero disables registration. The `libec2` constructor accepts only `name`, and the watch stores no modal state.
- `name` — Name for diagnostics. The object stores the pointer, so use a string literal or other long-lived storage.
- `store` — Storage supplied by the caller for exclusive use by this watch. `ExWatch::Storage<32, 8>` provides 32 I/O slots including internal entries, eight slots in the post queue, and the Linux wait array. `Posts` must be a power of two from 1 to 64. The default is 64. Keep the storage at the same address until `fini()` succeeds. A second watch cannot use it concurrently. Reinitialization discards the previous queue contents. The watch allocates no heap memory for this storage. Thread creation, OS handles, and user code may require additional memory.
- `max_iomux` — Maximum number of I/O registrations, including internal ones. The default Linux epoll backend needs two slots, one for the timer and one for wakeup. A value of 16 leaves 14 slots for the application. On Windows, `libec2` watches and `libex2` watches with `modalLimit` set to zero support up to `MAXIMUM_WAIT_OBJECTS` slots (64). A `libex2` watch that allows modal loops reserves one slot for the message queue, leaving up to 63 slots. Both limits include one slot for wakeup. Both systems reuse slots after removal. A Linux build with `IOMUX_PPOLL` reserves only one slot for wakeup. Windows caps larger requests at the applicable limit.
- `stacksize` — Stack size in bytes. Specify `0` for the already registered current thread.

**Library**

`libec2` / `libex2`

**Description**

The size-based `init()` reserves registration slots and a 64-entry inbox. Linux also allocates an array for wait results. The watch can then add and remove registrations, dispatch ready events, post work, and reschedule timers without further heap allocation. User callbacks and rendering may allocate memory.

The watch links each active [ExTimer](ExTimer.md#start) into an intrusive red-black tree. With n active timers, the earliest deadline is available in O(1) time. Insertion and removal each take O(log n) time in the worst case. The default loop runs up to 64 due timer callbacks per pass. If more timers are due, the watch checks I/O without blocking before the next pass.

`flushCallbackWarnings()` reports pending warnings from [callback pools](ExCallback.md#excallbackpool) attached to this watch. The default loop calls it before waiting.

GUI applications register the original thread with `ExApp::init()`, call `init(16U, 0U)` on the Main Watch, and pass a separate watch to [`ExApp::runGui()`](ExApp.md#rungui). On Windows, `process()` uses `WaitForMultipleObjects()` and the GUI loop waits for messages and handles with `MsgWaitForMultipleObjectsEx()`.

For a headless Main Watch, register the current thread with [`ExModule::init()`](ExModule.md#init), then call `init(16UL, 0UL)`, `enter()`, and `process()`. When `process()` returns after a stop request, call `leave()`, `fini()`, and [`ExModule::fini()`](ExModule.md#fini) in order. See [core_runtime.cpp](../../../../appdemo/tests/core_runtime.cpp) for a complete example.

With the default arguments, a worker thread takes the lock and calls `hookStartup`, `hookProcess`, and `hookCleanup` in order. The default value of `hookProcess` is `ExWatch::process`. Once `hookProcess` returns, the watch stops accepting posts and assignments from the watch group. The worker can still call [ioDel()](#iodel) in `hookCleanup`. Assign hooks for opening and closing devices before `init()`. Call `fini()` before initializing the same object again.

**Returns**

Returns `true` after setting up the requested resources and creating any requested thread. Returns `false` if the thread state is invalid, resource setup fails, or thread creation fails. Linux and Windows both reject a zero `max_iomux` and a second call to `init()` before `fini()`.

**Classification**

Linux and Windows. Call on the thread that configures the watch.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExMainLoop`](Global.md#exmainloop) · [`ExThread::create`](ExThread.md#create) · [`fini`](#fini) · [Examples](#examples)

## process

Dispatch timers, I/O, and posted work on a watch.

**Synopsis**

```cpp
#include <extk2.h>

struct ExHookProc : public ExPolyFunc<uint32(uint32)> {
    ExHookProc() noexcept = default;
    template <typename A>
    ExHookProc(A* d, uint32 (A::*f)(uint32)) noexcept;
    template <typename A>
    ExHookProc(uint32 (*f)(A*, uint32), A* d) noexcept;
    enum : uint32 { Startup, Process, Cleanup };
};

// ExWatch
uint32 process(uint32 hook = ExHookProc::Process);
```

**Arguments**

- `d`, `f` — Receiver and member function, or data and a free function. Keep the receiver or data alive until the final call returns.
- `hook` — Hook phase. `process()` ignores this argument.

**Library**

`libec2` / `libex2`

**Description**

When `init()` creates a thread, the watch acquires its lock and calls the hooks in the order below. Assign an `ExHookProc` before `init()` to replace a hook.

| Watch member | Argument | Action |
| --- | --- | --- |
| `hookStartup` | `ExHookProc::Startup` | Open devices and register callbacks. Empty by default. |
| `hookProcess` | `ExHookProc::Process` | Run `process()` by default. The watch marks itself halted when this hook returns. |
| `hookCleanup` | `ExHookProc::Cleanup` | Remove registrations and close devices. Empty by default. |

The watch ignores hook return values. Call [setHalt()](#sethalt) if setup fails in the startup hook. The process and cleanup hooks still run. The default `process()` returns immediately in this case. A custom process hook must check for a stop request itself.

Each pass of `process()` runs at most 64 due timers before checking I/O. The wake event callback drains posted work. Enter the loop with exactly one acquisition of the watch lock so that other threads can acquire it while the loop waits.

With `init(store, 0)` the current thread runs without automatic hook calls. On the Main Watch of a console app, call `enter()`, `process()`, and `leave()` in order. The [modal loop](#beginmodal) handles GUI messages and screen updates.

**Returns**

`process()` returns `0U` when a stop request ends the loop.

**Classification**

Linux and Windows. Call on the watch’s owning thread.

**See also**

[`init`](#init) · [`post`](#post) · [`fini`](#fini) · [Examples](#examples)

## fini

Stop a worker and release the watch resources.

**Synopsis**

```cpp
#include <extk2.h>

bool fini();
```

**Library**

`libec2` / `libex2`

**Description**

Request a stop, wait for the worker to finish its callbacks and cleanup hook, then clear the I/O set, scheduled timers, and wakeup event. The borrowed main thread is never joined. Exit the GUI loop with `ExQuitMainLoop()` before cleanup. The destructor also calls `fini()`. If a hook uses members of a derived class, call `fini()` explicitly before those members are destroyed.

When a worker calls `fini()` from its own callback, it requests a stop and returns `false`. Call `setHalt()` in the callback and let the owner call `fini()`. Waiting while holding a lock that the worker needs can cause a deadlock.

**Returns**

Returns `true` if no join was needed or the join succeeded, and `false` if the join failed.

**Classification**

Linux and Windows. Call on the thread that configures the watch.

**See also**

[`setHalt`](#sethalt) · [`ExThread::join`](ExThread.md#join) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [Examples](#examples)

## ioAdd

Register a callback for I/O readiness.

**Synopsis**

```cpp
#include <extk2.h>

bool ioAdd(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `callback` — A named [ExCallback](ExCallback.md#excallback) that accepts `ExWatch*` and `const epoll_event*`.
- `mux_fd` — An open Linux file descriptor or a waitable Windows handle.
- `events` — Event mask on Linux. Windows waits for the handle to become signaled.

**Library**

`libec2` / `libex2`

**Description**

The watch borrows `callback`. Keep the object at a stable address until the registration is replaced or removed and all active calls finish. A compatible [rebind](ExCallback.md#rebind) on the receiving watch takes effect on the next call. Empty targets are rejected.

On Linux, monitor sockets, serial ports, pipes, or an `ExEvCnt`. epoll rejects regular files. The watch thread passes the descriptor in `ev->data.fd` and the mask in `ev->events`. Windows supplies the handle in `ev->data` and reports `EPOLLIN`. Read the input or clear the signal to avoid repeated notifications.

`Ex_Halt` stops the watch. `Ex_Remove` drops the registration. If a callback calls `ioMod()` or removes and adds the handle again, its `Ex_Remove` leaves the new registration intact. Call `ioDel()` explicitly before closing the descriptor.

**Returns**

Returns `true` on success and `false` on capacity or registration failure. A duplicate leaves the existing callback intact and returns `false`. Use `ioMod()` to replace it.

**Classification**

Linux and Windows. Registration takes the watch lock and may wait for callbacks on another thread.

**See also**

[`ioMod`](#iomod) · [`ioDel`](#iodel) · [`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [Examples](#examples)

## ioMod

Update a callback and its readiness mask.

**Synopsis**

```cpp
#include <extk2.h>

bool ioMod(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `callback` — A named [ExCallback](ExCallback.md#excallback) that accepts `ExWatch*` and `const epoll_event*`.
- `mux_fd` — An open Linux file descriptor or a waitable Windows handle.
- `events` — Event mask on Linux. Windows waits for the handle to become signaled.

**Library**

`libec2` / `libex2`

**Description**

The watch borrows `callback`. Keep the object at a stable address until the registration is replaced or removed and all active calls finish. A compatible [rebind](ExCallback.md#rebind) on the receiving watch takes effect on the next call. Empty targets are rejected.

Supply the callback even for a mask-only change. On Linux, request `EPOLLOUT` while output is pending and clear it when the write completes. Windows updates only the callback.

**Returns**

Returns `true` on success or `false` if the registration is missing or the update fails.

**Classification**

Linux and Windows. Registration takes the watch lock and may wait for callbacks on another thread.

**See also**

[`ioAdd`](#ioadd) · [`ioDel`](#iodel) · [Examples](#examples)

## ioDel

Remove an I/O registration.

**Synopsis**

```cpp
#include <extk2.h>

bool ioDel(const ExIoFd mux_fd);
```

**Arguments**

- `mux_fd` — An open Linux file descriptor or a waitable Windows handle.

**Library**

`libec2` / `libex2`

**Description**

The caller retains ownership. Unregister before closing so a reused descriptor cannot collide with the old entry. Linux epoll checks the registration identity and skips stale events in the current batch. On Windows, removal wakes any native wait using the handle and waits for it to return. Close the handle after successful removal.

**Returns**

Returns `true` on removal or `false` if the entry is missing or the OS fails to remove it. After a stop request, only the owning thread can remove registrations before `fini()`.

**Classification**

Linux and Windows. Registration takes the watch lock and may wait for callbacks on another thread.

**See also**

[`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [Examples](#examples)

## post

Enqueue a callback on a watch using its preallocated inbox.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t PostCapacity = 64U;
bool setPostBudget(size_t limit) noexcept;
size_t getPostBudget() const noexcept;
bool setTimerCheckInterval(size_t count) noexcept;
size_t getTimerCheckInterval() const noexcept;
uint64 postOverflows() const noexcept;
template <typename T> class Latest {
public:
    void publish(const T& item) noexcept;
    bool take(T& item) noexcept;
    uint64 replacements() const noexcept;
};
bool post(ExCallback& callback, const void* payload = nullptr);
struct Post {
    Post() noexcept = default;
    Post(ExCallback& cb, const void* data = nullptr) noexcept;
};
bool postBatch(const Post* items, size_t count);
```

**Arguments**

- `callback`, `cb` — An `ExCallback` accepting the destination watch and payload.
- `payload`, `data` — A borrowed pointer matching the type accepted by the callback.
- `limit` — Maximum number of posted callbacks per drain, from 1 through `PostCapacity`.
- `items`, `count` — Array of `Post` descriptors for `postBatch()` and the number of items, from 1 through `PostCapacity`. The watch rejects the entire batch if fewer than `count` slots are free.
- `count` — In `setTimerCheckInterval()`, the number of posted callbacks between deadline checks. The default is 8. Valid values range from 1 to 64.
- `item` — Value for `Latest<T>` to copy or variable to receive the latest value. Use a default-constructible, trivially copyable, and trivially copy-assignable `T`.

**Library**

`libec2` / `libex2`

**Description**

`post(cb, payload)` and `Post{cb, payload}` store the address of a named `ExCallback`. The receiving watch calls `cb(this, payload)`. Bind the callback before producers post any work. Wait until all producers, queued work, and active calls have finished before calling `reset()` or destroying the callback. Never run the same capture concurrently on multiple watches. A [rebind](ExCallback.md#rebind) on the receiving watch with matching argument types also affects queued work. The watch rejects entries created from empty callbacks.

Multiple producers reserve slots atomically from the configured pool. They publish a batch to the fixed ring after writing its descriptors. A paused producer holds only its reserved slots. The single consumer returns one slot at a time and starts callbacks in publication order under the watch lock. The default limit is 64 entries per drain.
Call `setPostBudget(16)` before `init()` to process up to 16 entries per turn without changing the queue capacity.
With active timers, the watch checks for deadlines at the configured interval and returns to the loop when a timer is due. A shorter interval increases the number of clock reads.
If entries remain, the watch signals again without changing their order.
A running callback cannot be preempted. Nested calls can finish out of order.

On Linux and Windows, the queue requires 64-bit atomic operations that are always lock-free. Posting uses no queue mutex. Under contention, neither the retry count nor the delivery time has an upper bound. Linux wakes an idle watch with a nonblocking `eventfd`. Windows uses a manual-reset event protected by a mutex.

`postOverflows()` counts submissions rejected for insufficient slots since the last successful initialization. In the [four-slot queue test](../../../../appdemo/tests/watch_common.cpp), a two-item batch arrives with three slots occupied. The count increases by one, and the last slot remains free. Invalid input and shutdown rejections do not count.
For state sampled by a periodic consumer, `ExWatch::Latest<T>` provides one separate mutex-protected slot. `publish(value)` overwrites the pending value and `take(out)` consumes it, returning false when empty. `replacements()` counts overwritten unread snapshots. This channel does not post work or wake the receiver.

During shutdown, `fini()` waits for in-flight publishers to release the inbox. First ask the producer threads to stop and join them. Do not force a thread to terminate or cancel it asynchronously while it is posting. Wait for the receiving loop to exit before shutting down or reinitializing the watch.

`postBatch()` accepts a whole group for one watch. It rejects the entire batch if any callback is empty or the queue has insufficient space. Calls start in array order without intervening posts from other producers. Shutdown can still cancel the remaining entries. The descriptor array can be reused as soon as the function returns.

The watch releases each slot just before calling its target. A nested loop checks the remaining items in that batch first. In builds with exception support, a posted callback that throws causes the watch to signal another wakeup before propagating the exception. If the caller catches it and resumes [process()](#process), dispatch continues with the remaining items and skips the failed call. The default worker does not catch the exception and restart the loop automatically.

The queue copies only the descriptor and pointer. Keep the receiver, capture, referenced objects, and payload alive until the call finishes. Leave data unchanged while it is in use. During shutdown, stop the producers and wait for `fini()` on the receiving watch to succeed before reusing the storage. Pending calls are canceled.

**Returns**

`setPostBudget()` and `setTimerCheckInterval()` return `true` for a valid setting before initialization. Otherwise, they return `false` and leave the setting unchanged.
`getPostBudget()` returns the processing limit. `getTimerCheckInterval()` returns the interval between timer checks. Both settings persist across `fini()`.

`post()` and `postBatch()` return `true` when the watch accepts the work. They return `false` if the watch is uninitialized or stopped, the input is invalid, or the queue has insufficient space. If waking the watch fails irrecoverably after publication, the function requests a stop and still returns `true`. Do not post the accepted entries again. A callback that returns `Ex_Halt` also stops the watch.

**Classification**

Linux and Windows. Multiple threads may post to an initialized watch.

**See also**

[ExCallback](ExCallback.md#excallback) · [fini](#fini) · [appdemo](../app/appdemo.md#watch-pilot)

## beginModal

Register a modal loop on the watch responsible for the GUI and run it until a reply, cancellation, or stop request arrives.

**Synopsis**

```cpp
#include <extk2.h>

enum class ExModalEnd : uint8 {
    Pending, Answered, Cancelled, Halted, Invalid, DepthLimit
};
struct ExModalResult { ExModalEnd end; void* value; };

// ExModalHandle
ExModalHandle() noexcept = default;
explicit operator bool() const noexcept;

// ExModalCtrl
ExModalCtrl() noexcept = default;
~ExModalCtrl() noexcept;
ExModalEnd status() const noexcept;

// ExWatch

uint32 guiloop(uint32 hook = ExHookProc::Process);
[[nodiscard]] ExModalHandle beginModal(ExModalCtrl& ctrl);
[[nodiscard]] ExModalResult runModal(ExModalCtrl& ctrl);
[[nodiscard]] bool endModal(ExModalHandle handle, void* value = nullptr);
[[nodiscard]] bool cancelModal(ExModalHandle handle);
size_t modalDepth() const noexcept;
size_t modalLimit() const noexcept;
size_t modalPeak() const noexcept;
```

**Arguments**

- `hook` — Defaults to `ExHookProc::Process` in `guiloop()`. The current implementation ignores this argument.
- `ctrl` — A fresh, noncopyable, nonmovable `ExModalCtrl` on the caller's stack. Unwind controls in reverse order on the registering thread.
- `handle` — An `ExModalHandle` to copy to responders. An old handle cannot close a new control at the same address.
- `value` — Caller-owned result pointer. Keep its target alive until the caller reads the response.

**Library**

`libex2`

**Description**

Use the same `ExWatch` to register, run, answer, and cancel a modal loop. When `exWatchDisp` is set, only the watch it identifies can enter a modal loop. The Main Watch registers and runs the loop in a single-threaded GUI. During [`ExApp::runGui()`](ExApp.md#rungui), the watch on the GUI thread takes this role. Both configurations share the message queue `exMsgList` and `ExApp::mainWnd`, so a worker watch cannot consume GUI messages in its own loop. Other threads cannot run a modal loop even if they lock `exWatchDisp` with [`enter()`](#enter). Use [`post()`](#post) to ask the GUI thread to open a dialog. Read the current state with `ExModalCtrl::status()` and the response from `ExModalResult::value` after `runModal()` returns.

On another watch, `beginModal()` returns an empty handle and `guiloop()` returns `EXIT_FAILURE`. Pending messages, including `WM_QUIT`, stay in the queue. A fresh `ctrl` remains `Pending` in this case, so check the returned handle to confirm registration. If `exWatchDisp` points to a different watch after registration, `runModal()` on the previous watch returns `Invalid`. In a standalone environment without `exWatchDisp`, the caller must hold the watch lock and the watch must either belong to the calling thread or be `Idle`.

A copied handle still converts to `true` after the loop ends. This value indicates that it carries a registration number. Both `endModal()` and `cancelModal()` return `false` for a finished loop. Reusing the control’s address does not allow the old handle to answer a new loop.

On entry, `runModal()` checks for remaining posted work. Each pass processes at most 64 messages and 64 due timers. If a main window exists, the loop then calls [flush()](ExWindow.md#flush) and [ExApp::collect()](ExApp.md#collect). With messages still queued, it polls I/O without blocking. If the main window’s canvas reports a failed frame, the wait ends at the earlier of the next timer deadline and the next frame retry.

Call `beginModal()` before showing the widget, then call `runModal()` once. If a focus callback already answered, the call returns without waiting. The local control unregisters itself if the caller exits before running the loop.

`endModal()` and `cancelModal()` record only the first reply. A response from another thread wakes the watch when needed. Answering an outer frame leaves the inner loop running. Once its own answer arrives, the loop finishes the current callback and removes its frame on return. Undelivered posts, timers, and I/O remain pending for the next dispatch. A response searches at most `modalDepth()` entries.

`modalDepth()` counts registered frames that have yet to return. `modalLimit()` gives the limit, and `modalPeak()` gives the highest depth since construction. `ExMainLoop()` occupies one frame. The watch logs a warning the first time usage reaches 80% or more.

**Returns**

`guiloop()` returns `EXIT_FAILURE` if registration fails. Otherwise, it returns `wParam` when it handles `WM_QUIT` directly or `0` when the watch stops.

`beginModal()` returns a handle on success or an empty handle on failure. Check `ctrl.status()` for a depth limit (`DepthLimit`), a stopped watch (`Halted`), or registration while the previous frame is exiting (`Invalid`). `endModal()` and `cancelModal()` return `true` when they record the first reply. They return `false` if the watch has stopped, the handle is invalid, or a reply is already recorded. `runModal()` returns the reason in `end` and the response in `value`. With `Answered`, `nullptr` is a valid response. `Cancelled` means cancellation, `Halted` means the watch stopped, and `Invalid` means the run request was invalid.

**Classification**

GUI builds on Linux and Windows. Register, run, and inspect depth on the owning thread with the watch locked. Other threads can answer or cancel. Keep the watch alive until all senders finish.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`ExDialog::exec`](ExDialog.md#exec) · [Examples](#examples)

## ExWatchGroup

Select a worker with the smallest total assigned cost.

**Synopsis**

```cpp
#include <extk2.h>

struct Worker { ExWatch* watch; uint64 load = 0U; };
ExWatchGroup(Worker* workers, size_t count) noexcept;
ExWatch* acquire(uint32 cost) noexcept;
bool release(ExWatch* watch, uint32 cost) noexcept;
```

**Arguments**

- `workers`, `count` — Caller-owned array of `ExWatchGroup::Worker` entries and its length. List each initialized watch once. Keep the array and watches alive as long as the group exists.
- `watch` — The watch returned by `acquire()`. Pass it to `release()`.
- `cost` — A positive estimate of the work required. Use the same value for reservation and release.

**Library**

`libec2` / `libex2`

**Description**

One thread manages the cost totals. `acquire()` selects the watch with the lowest total and adds `cost` to it. Ties favor the first watch in array order. Call `release()` to subtract the cost if `ioAdd()` fails or if `ioDel()` or `Ex_Remove` removes the registration. The group neither moves active descriptors between watches nor measures CPU usage.

**Returns**

`acquire()` returns a pointer to the selected watch. It skips stopped watches and watches whose totals would exceed `UINT64_MAX`. If `cost` is zero or no watch qualifies, it returns `nullptr`. `release()` subtracts a positive `cost` from the specified worker’s total and returns `true` if the total covers that cost. Otherwise, it leaves the totals unchanged and returns `false`.

**Classification**

Linux and Windows. Manage the group on one thread.

**See also**

[ioAdd](#ioadd) · [ioDel](#iodel) · [appdemo](../app/appdemo.md#watch-pilot)

## enter

Acquire the recursive watch lock.

**Synopsis**

```cpp
#include <extk2.h>

bool enter() const;
```

**Library**

`libec2` / `libex2`

**Description**

The event loop releases one level of the lock before waiting for I/O and reacquires it when the wait ends. It holds the lock while running callbacks and processing Windows messages. Acquiring the same lock more than once before entering the loop can keep other threads from acquiring it during the wait.

To access shared data protected by the watch lock from another thread, check that `enter()` succeeds and release the lock with [`leave()`](#leave) afterwards. For widget updates, post work to `exWatchDisp`. Change the widget state and call [`damage()`](ExWidget.md#damage) in the GUI thread’s callback. Posting handles the necessary [wakeup](#wakeup).

Acquiring the lock leaves execution on the calling thread. Use [`post()`](#post) for work that must run on the GUI thread. When locking two watches, always acquire them in the same order. Waiting for another thread to respond while holding a watch lock can deadlock both threads.

**Returns**

Returns `true` on acquisition.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`leave`](#leave) · [`ExMutex::lock`](ExMutex.md#lock) · [`ExPostMessage`](Global.md#expostmessage) · [Examples](#examples)

## leave

Release one level of the watch lock.

**Synopsis**

```cpp
#include <extk2.h>

bool leave() const;
```

**Library**

`libec2` / `libex2`

**Description**

Balance each successful `enter()` on the owning thread. To request a redraw, call `wakeup()` after releasing the lock.

**Returns**

Returns `true` on release.

**Classification**

Linux and Windows. Call on the owning thread.

**See also**

[`enter`](#enter) · [`wakeup`](#wakeup) · [Examples](#examples)

## isOwner

Check whether the current thread holds the watch lock.

**Synopsis**

```cpp
#include <extk2.h>

bool isOwner() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

The query leaves the lock and its recursion count unchanged. Use [`ExThread::self()`](ExThread.md#self) to identify the registered thread object.

**Returns**

Returns `true` if the calling thread holds the lock.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`enter`](#enter) · [`leave`](#leave) · [`ExApp::runGui`](ExApp.md#rungui)

## wakeup

Signal a waiting watch.

**Synopsis**

```cpp
#include <extk2.h>

bool wakeup() const;
```

**Library**

`libec2` / `libex2`

**Description**

Signal the event created by `init()` so that the loop resumes. The GUI loop can process queued messages and redraws. Message posting and `start()` for a new earliest timer already signal the loop as needed.

**Returns**

Returns `true` if signaling succeeds.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`ExEvCnt::signal`](ExEvCnt.md#signal) · [`ExTimer::start`](ExTimer.md#start) · [`ExEmitMessage`](Global.md#exemitmessage) · [Examples](#examples)

## setHalt

Request a stop and read the stop flags.

**Synopsis**

```cpp
#include <extk2.h>

uint32 setHalt(uint32 r = Ex_Halt);
uint32 getHalt() const;
```

**Arguments**

- `r` — Stop code containing `Ex_Halt`.

**Library**

`libec2` / `libex2`

**Description**

`setHalt()` atomically records the halt flags and signals the watch on the first stop request, including a request with additional flags. I/O and timer callbacks can return `Ex_Halt`. `proc()` ignores hook return values, so call `setHalt()` directly from a startup hook. The current callback runs to completion.

**Returns**

Both return the current flags. Test `ExIsHalt(watch.getHalt())`. Zero means that no stop was requested.

**Classification**

Linux and Windows. Multiple threads may read and set the stop flags of an initialized watch.

**See also**

[`fini`](#fini) · [`wakeup`](#wakeup) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [Examples](#examples)

## getTick

Read the loop timestamp or sample the current clock.

**Synopsis**

```cpp
#include <extk2.h>

uint64 getTick() const;
uint32 getTickMs() const;
static uint64 tickAppLaunch;

uint64 ExGetTickCount();
```

**Library**

`libec2` / `libex2`

**Description**

`getTick()` reads a timestamp cached at initialization, before handling timers, and after I/O callbacks. An I/O callback can still see the time from before the wait. The watch uses the timestamp at the start of a timer pass to determine which timers are due. The watch compares deadlines directly to determine the [order of timer callbacks](ExTimer.md#start). `tickAppLaunch` records the timestamp at library startup. For elapsed time, call the global `ExGetTickCount()` before and after the operation. Linux uses `CLOCK_MONOTONIC`. Windows converts `QueryPerformanceCounter()` ticks to microseconds. A Windows handle wait rounds up to whole milliseconds.

**Returns**

Timestamps are in microseconds. `getTickMs()` returns a 32-bit millisecond value that wraps about every 49.7 days.

**Classification**

Linux and Windows. Read cached time on the owning loop.

**See also**

[`ExTimer::tick`](ExTimer.md#tick) · [`ExTimer::start`](ExTimer.md#start) · [Examples](#examples)

## Examples

**End a modal loop from a timer**

On the GUI thread, call `waitForTimer(*exWatchDisp)` while holding the lock on the watch that `exWatchDisp` points to. The timer callback replies with the watch and handle used to register the modal loop. The function calls `timer.fini()` to unbind the timer before the local objects go out of scope.

```cpp
#include <extk2.h>

struct TimedReply {
    ExWatch& watch;
    ExModalHandle handle;

    uint32 finish(ExTimer*, ExCbInfo*) {
        (void)watch.endModal(handle);
        return Ex_Remove;
    }
};

bool waitForTimer(ExWatch& watch) {
    ExModalCtrl ctrl;
    TimedReply reply{watch, watch.beginModal(ctrl)};
    if (!reply.handle) return false;
    ExTimer timer;
    timer.init(&watch, &reply, &TimedReply::finish);
    timer.start(10U);
    const auto result = watch.runModal(ctrl);
    timer.fini();
    return result.end == ExModalEnd::Answered;
}
```

**Post work on Linux and Windows**

Initialize `Reply` before starting producers. Keep `Reply` and its array alive until the Main Watch processes both entries or finishes shutdown. Only the Main Watch updates `total`.

```cpp
#include <extk2.h>

struct Reply {
    unsigned total = 0;
    const unsigned values[2] = {1, 2};
    ExCallback callback;

    bool init() {
        return callback.bind<ExWatch, const unsigned>(
            [this](ExWatch*, const unsigned* n) { total += *n; });
    }
    bool send(ExWatch& mainWatch) {
        const ExWatch::Post items[] = {{callback, values}, {callback, values + 1}};
        return mainWatch.postBatch(items, 2);
    }
};
```

The caller supplies eight I/O slots and four queue entries. Declare the storage before the worker so it outlives the watch. The worker registers an already signaled event at startup. The callback reads the count and returns `Ex_Halt`. After joining the thread, check for `count=3`.

```cpp
#include <extk2.h>
#include <cstdio>

struct DeviceWatch : ExWatch {
    ExEvCnt evcnt;
    ExCallback input{this, &DeviceWatch::readReady};
    uint64 count = 0;
    DeviceWatch() : ExWatch("device") {
        hookStartup = ExHookProc(this, &DeviceWatch::open);
        hookCleanup = ExHookProc(this, &DeviceWatch::close);
    }
    uint32 open(uint32) {
        if (!ioAdd(input, evcnt)) setHalt();
        return Ex_Continue;
    }
    uint32 readReady(ExWatch*, const epoll_event*) {
        evcnt.getEvent(&count);
        return Ex_Halt;
    }
    uint32 close(uint32) {
        ioDel(evcnt);
        evcnt.fini();
        return Ex_Continue;
    }
};

int main() {
    ExWatch mainWatch("main");
    if (!ExModule::init(&mainWatch, "./device")) return 1;
    ExWatch::Storage<8, 4> storage;
    DeviceWatch worker;
    const bool started = worker.evcnt.init() && worker.evcnt.setEvent(3) && worker.init(storage);
#ifdef WIN32
    const bool ok = started && worker.join(INFINITE);
#else
    const bool ok = started && worker.join();
#endif
    worker.fini();
    ExModule::fini();
    if (!ok) return 1;
    std::printf("count=%llu\n", static_cast<unsigned long long>(worker.count));
    return worker.count == 3 ? 0 : 1;
}
```

This Linux fragment monitors a nonblocking descriptor. Enable write notifications with `writePending()` and turn them off once output is drained. `detach()` unregisters the descriptor before closing it.

```cpp
#include <extk2.h>
#include <unistd.h>
#include <cerrno>

struct SerialPort {
    ExWatch& loop;
    int fd;
    ExCallback input{this, &SerialPort::onEvent};
    bool attach() { return loop.ioAdd(input, fd); }
    bool writePending(bool pending) {
        const uint32 events = pending ? (EPOLLIN | EPOLLOUT) : EPOLLIN;
        return loop.ioMod(input, fd, events);
    }
    uint32 onEvent(ExWatch*, const epoll_event* ev) {
        if (ev->events & (EPOLLIN | EPOLLHUP)) {
            char data[256];
            for (;;) {
                const ssize_t n = read(ev->data.fd, data, sizeof(data));
                if (n > 0) {
                    consume(data, n);
                    continue;
                }
                if (n < 0 && errno == EINTR) continue;
                if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
                return Ex_Remove;
            }
        }
        if (ev->events & (EPOLLERR | EPOLLHUP)) return Ex_Remove;
        if ((ev->events & EPOLLOUT) && drainOutput()) writePending(false);
        return Ex_Continue;
    }
    void consume(const char*, ssize_t);
    bool drainOutput();
    void detach() {
        if (fd < 0) return;
        loop.ioDel(fd);
        ::close(fd);
        fd = -1;
    }
};
```

Call the first function from a worker while the widget is guaranteed to live, and the second from the GUI thread. The first requests a redraw. The second measures rendering in microseconds.

```cpp
#include <extk2.h>

void requestRedraw(ExWidget& gauge, int32 value) {
    if (!exWatchDisp->enter()) return;
    gauge.value = value;
    gauge.damage();
    exWatchDisp->leave();
    exWatchDisp->wakeup();
}

uint64 measureRender(ExWindow& window) {
    const uint64 start = ExGetTickCount();
    window.render();
    return ExGetTickCount() - start;
}
```

[Build and run](README.md#run-standalone-examples) · [Top](#exwatch-class) · [API index](README.md)
