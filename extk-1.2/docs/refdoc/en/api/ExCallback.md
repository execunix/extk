# ExCallback struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCallback.md)

Register listeners and inspect input data in the callback arguments. The callback’s return code determines whether the next listener receives the input.

[libex2/excu/excallback.h](../../../../libex2/excu/excallback.h) · [libex2/extk/excbfunc.h](../../../../libex2/extk/excbfunc.h) · [libex2/excu/extypes.h](../../../../libex2/excu/extypes.h) · [libex2/excu/excallback.cpp](../../../../libex2/excu/excallback.cpp) · [libex2/extk/exwproc.cpp](../../../../libex2/extk/exwproc.cpp) · [libex2/extk/exapp.h](../../../../libex2/extk/exapp.h)

[`ExCallback`](#excallback) · [`ExPolyFunc`](#expolyfunc) · [`ExCallbackPool`](#excallbackpool) · [`ExCallbackHandle`](#excallbackpool) · [`ExCallbackBatch`](#excallbackpool) · [`bind`](#bind) · [`rebind`](#rebind) · [`ExCallbackList`](#excallbacklist) · [`ExListenerList`](#exlistenerlist) · [`ExDrawFunc`](#exdrawfunc) · [`ExFlushFunc`](#exflushfunc) · [`ExCbInfo`](#excbinfo) · [`ExCallbackType`](#excallbacktype) · [`ExCallbackRet`](#excallbackret) · [`Ex_CbActivate`](#ex_cbactivate)

Console apps use [ExCallback](#excallback) and [ExCbInfo](#excbinfo) from `<excu2.h>`. GUI apps include `<extk2.h>` for the same callbacks plus [ExDrawFunc](#exdrawfunc) and [ExFlushFunc](#exflushfunc). To connect [named widget events](ClassHierarchy.md#libexux), include `<exux2.h>` and call [`ExBasic::on()`](ExBasic.md#on).

## ExCallback

Wrap a filter, handler, timer, or tree traversal callback.

**Synopsis**

```cpp
#include <extk2.h>

ExCallback() noexcept;
ExCallback(const ExCallback&) = delete;
ExCallback& operator=(const ExCallback&) = delete;
ExCallback(ExCallback&&) = delete;
ExCallback& operator=(ExCallback&&) = delete;
bool unbind() noexcept;
bool registered() const noexcept;
bool pendingRemoval() const noexcept;
[[nodiscard]] bool tryCopyFrom(const ExCallback& src) noexcept;
bool bound() const noexcept;
bool reset() noexcept;
uint32 operator()(const void* source, const void* info) const;
template <typename A, typename B, typename C>
ExCallback(uint32 (*f)(A*, B*, C*), A* d) noexcept;
template <typename A, typename B, typename C>
ExCallback(A* d, uint32 (A::*f)(B*, C*)) noexcept;
```

**Arguments**

- `source`, `info` — Sender and argument passed to the callable.

- `src` — Source for a [target copy](#excallbackpool). Its list registration stays in place.
- `f` — Free function, static member function, or pointer to a member function.
- `d` — First argument of a free function or the receiver for a member function.

**Library**

`libec2` / `libex2`

**Description**

The wrapper stores the target and function pointer without allocating memory or extending the receiver lifetime. Use `link()` for lifetime-bound listeners and `initBound()` for timers.

Pass a mutable receiver pointer. With no data, declare a `void*` first argument and pass `static_cast<void*>(nullptr)` for template deduction. Unary `+` converts a captureless lambda to a function pointer. Pass additional state in `d`.
Use [bind](#bind) to store a capturing lambda in the same object.

An `ExCallback` cannot be copied or moved. Register a named, mutable object. Each object can occupy one entry in one list at a time. Use a separate object for each simultaneous registration of the same function.

Pass an `ExCallback&` directly to [post](ExWatch.md#post), [ioAdd](ExWatch.md#ioadd), or [ioMod](ExWatch.md#iomod). The first argument is the executing `ExWatch*`. The second is the payload or a `const epoll_event*`. The watch borrows the address. Neither `registered()` nor `pendingRemoval()` tracks watch use.

Calling `action(sender, info)` from another callback runs the current target synchronously on the calling thread. Both arguments must match the target types. The caller can return the result or pass on selected flags. If a list invokes A and A forwards `Ex_Remove` from B, the list removes A. B keeps its registration.

`cb.unbind()` removes only that object's list registration. It preserves the callable and leaves gate and timer settings intact. Nested calls skip the entry immediately. Wait for the outermost call to return before registering the same object again. Destroying either the object or its list detaches the entry. Keep the receiver and captures alive until the last call returns.

**Returns**

`registered()` reports list membership. `pendingRemoval()` reports a deferred removal. Both are `true` while removal is pending and `false` after the outermost call returns. Attempts to register the pending node directly, call `bind()`, [rebind](#rebind), or `reset()` on it, or use it as a copy destination produce one warning per pending removal.

`unbind()` returns `true` for a new removal and `false` if the object is unregistered or already pending removal.

`bound()` returns `true` if a callable is present, regardless of list membership.
`reset()` returns `true` if it clears the callable or the object is already empty. The call returns `false` while the node is registered or pending removal, during capture construction, invocation, or destruction, or while a gate or timer borrows the capture.
`operator()` returns the call result or `Ex_Continue` for an empty object.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExCbInfo`](#excbinfo) · [`ExCallbackRet`](#excallbackret) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [Examples](#examples)

## ExPolyFunc

Select the call signature and capture capacity at compile time.

**Synopsis**

```cpp
#include <extk2.h>

template <typename Signature, size_t Bytes = 0>
class ExPolyFunc;
```

**Arguments**

- `Signature` — Call signature excluding the receiver or user data. A watch hook uses `uint32(uint32)`.
- `Bytes` — Maximum size of a capture in bytes.

**Library**

`libec2` / `libex2`

**Description**

Free and member functions are called and compared using their original pointer types. The owner manages the receiver and user data. Erased event and I/O arguments must match the actual object types and constness.

When `Bytes` is zero, copies contain only call information. `ExFlushFunc` and `ExHookProc` use this form. When `Bytes` is positive, use `fits<F>()`, `bind(fn)`, and `reset()` to manage fixed storage. The compiler rejects oversized or over-aligned captures. Keep the owner alive and at the same address while a capture runs.

**Returns**

An empty target returns `Ex_Continue` for `uint32` and does nothing for `void`. `bind()` returns `true` on installation in empty storage. `reset()` returns `true` outside construction, invocation, and destruction.

**Classification**

Linux, Windows. C++17.

**See also**

[`ExCallback::bind`](#bind) · [`ExDrawFunc`](#exdrawfunc) · [Examples](#examples)

## ExCallbackPool

Reserve a fixed number of slots and copy a target into multiple lists.

**Synopsis**

```cpp
#include <extk2.h>

template <typename T, size_t Capacity = 256> class ExCallbackPool;
template <size_t Capacity> class ExCallbackBatch;
using ExCallbackHandle = ExCallbackPoolBase::Handle;

// ExCallbackPoolBase
struct Stats {
    size_t capacity;
    size_t used;
    size_t peak;
    uint64 failures;
    uint64 warnings;
};

// ExCallbackPool<ExCallback, Capacity>
static constexpr size_t capacity = Capacity;
explicit ExCallbackPool(const char* name = "callback") noexcept;
explicit ExCallbackPool(ExWatch& owner, const char* name = "callback") noexcept;
ExCallbackPoolBase::Stats stats() const noexcept;
size_t available() const noexcept;
void flushWarnings() noexcept;

// ExCallbackPoolBase::Handle (ExCallbackHandle)
Handle() noexcept = default;
explicit operator bool() const noexcept;
bool unbind() const noexcept;

// ExCallbackBatch<Capacity>
ExCallbackBatch() noexcept = default;
~ExCallbackBatch() noexcept;
[[nodiscard]] bool add(ExCallbackHandle handle) noexcept;
[[nodiscard]] bool commit() noexcept;
```

**Arguments**

- `T`, `Capacity` — The supported node type is `ExCallback`. Specify a positive slot count or batch limit. `ExCallbackPool` defaults to 256 slots. Specify the limit for `ExCallbackBatch` separately.
- `owner`, `name` — Watch that reports warnings and a diagnostic name. The pool copies up to 31 bytes of the name.
- `handle` — Handle for a new registration.

**Library**

`libec2` / `libex2`

**Description**

Manage a pool and its lists on one thread. Attach it before starting the watch or on the owning thread. Handle copies refer to the same registration. Keep the pool alive until all handle uses and invocations finish. Destroying a pool with deferred removals still pending terminates the program.

`tryCopyFrom(src)` copies only the target into an empty object. It accepts free functions, member functions, and captures with trivial, nonthrowing copy construction and trivial destruction. Free and member function targets can be copied during invocation. Running closures and move-only closures cannot be copied. List links are never copied. The owner manages the lifetime of objects that captured pointers and references refer to.

`tryAddCopy()` and the widget and window copy functions use a separate slot for each registration. Individual removal, bulk removal, `Ex_Remove`, and list destruction return slots. Removing a registration during dispatch invalidates its handle immediately and returns the slot after the outermost call. Reuse never revives handles from a previous generation.

Collect each new handle with `add()`, then call `commit()`. If a handle is empty or the batch is full, `add()` removes the incoming registration and all registrations already collected. A failed batch removes registrations passed to subsequent calls to `add()` and rejects `commit()`. Start a new batch to retry.

The registrations enter their lists before `commit()`. Avoid dispatching events while assembling the batch. A successful `commit()` clears the handles from the batch and keeps the registrations. Destroying an uncommitted batch removes them in reverse order.

A warning is recorded at 80% occupancy and enabled again at or below 70%. An attached watch coalesces warnings before waiting. Standalone pools report immediately. Call `flushWarnings()` to report pending warnings explicitly.

**Returns**

`stats()` returns the slot count (`capacity`), current occupancy (`used`), high-water mark (`peak`), failed registrations (`failures`), and warning crossings (`warnings`). `available()` counts immediately reusable slots. Copy registration returns an empty handle if the pool is full or the target cannot be copied. There is no heap fallback. A handle tests `true` only while registered. `unbind()`, `tryCopyFrom()`, `add()`, and `commit()` return `true` on success.

**Classification**

Linux, Windows. C++17.

**See also**

[`ExWidget::tryAddListenerCopy`](ExWidget.md#addlistener) · [`ExWindow::tryAddFilterCopy`](ExWindow.md#addfilter) · [`ExWindow::tryAddHandlerCopy`](ExWindow.md#addhandler) · [Examples](#examples)

## bind

Construct a capturing lambda directly in an `ExCallback`.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t capacity = 4 * sizeof(void*);
template <typename S, typename C, typename F>
static constexpr bool fits() noexcept;
template <typename S, typename C, typename F>
[[nodiscard]] bool bind(F&& next) &;
```

**Arguments**

- `S`, `C` — Actual sender and argument types. Include `const` for read-only access.
- `F`, `next` — Type and value of a callable accepting `S*` and `C*`. Move-only lambdas are supported.

**Library**

`libec2` / `libex2`

**Description**

Create an empty `ExCallback cb;`, call `cb.bind<S, C>(fn)`, and register `cb` directly. `ExCallback::List<N>` retains the object's address. Remove the registration with `cb.unbind()` and destroy the capture with `cb.reset()`. Release gate and timer borrows with `unlink()` and `fini()`, respectively.

The buffer holds four pointer widths. Size, alignment, and signature mismatches fail at compile time. There is no heap fallback. Capture constructors, destructors, and the lambda body may allocate independently.

Keep objects captured by reference alive until the last call returns. Defer destruction of the owner until after the call. Destroying the owner during capture construction, invocation, or destruction aborts the program. Match `S` and `C` to the actual arguments. Dispatch does not check their types at runtime.

**Returns**

- `fits<S, C, F>()` returns `true` for a compatible callable that fits, can be constructed from `F`, and has a nonthrowing destructor. The alignment limit is `alignof(std::max_align_t)`.
- `bind()` returns `true` on success. It returns `false` for an occupied slot, ongoing construction or destruction, or a null function pointer.
- The lambda returns `void`, `uint32`, or `ExCallbackRet`. A `void` return counts as `Ex_Continue`.

**Classification**

Linux and Windows. Register, invoke, remove, and destroy an object on the same thread.

**See also**

[`ExCallback`](#excallback) · [`ExTimer::setup`](ExTimer.md#setup) · [Examples](#examples)

## rebind

Replace an existing target while keeping its position in the list.

**Synopsis**

```cpp
#include <extk2.h>

// ExCallback
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(A* d, uint32 (A::*f)(B*, C*)) noexcept;
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(uint32 (*f)(A*, B*, C*), A* d) noexcept;
template <typename S, typename C, typename F>
[[nodiscard]] bool rebind(F&& next) & noexcept;

// ExCallbackHandle
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(A* d, uint32 (A::*f)(B*, C*)) const noexcept;
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(uint32 (*f)(A*, B*, C*), A* d) const noexcept;
template <typename S, typename C, typename F>
[[nodiscard]] bool rebind(F&& next) const noexcept;
```

**Arguments**

- `d`, `f` — The new receiver and member function, or the first argument and function pointer for a free function.
- `S`, `C`, `F`, `next` — The sender type, argument type, callable type, and value used by [bind](#bind). Match the event's actual pointer types, including `const`.

**Library**

`libec2` / `libex2`

**Description**

Call `cb.rebind(this, &Reader::body)` on the owner thread. A running free or member function finishes with its original receiver and arguments. The next call uses the new function, including a nested call or a call to an entry later in the same traversal. The type, priority, hold status, and list order stay the same. If the original function returns `Ex_Remove`, dispatch removes the registration with its new target.

Use `rebind()` on the [handle](#excallbackpool) to change a pooled registration. The slot and generation stay the same, so copies of the handle remain valid. The source and other slots keep their targets. Gates and timers also keep their copies of free and member functions.

A replacement capture must fit the inline storage and support nonthrowing construction from the supplied value. A handle also requires trivial construction from that value, trivial copy construction, and trivial destruction. The compiler rejects incompatible types. If a gate or timer borrows the old capture, release it with `unlink()` or `fini()` first.

**Returns**

Returns `true` on success. Returns `false` without changing the target for an empty object, an invalid handle, a null function pointer, a null member function receiver, a pending removal, or a capture that is borrowed or undergoing construction, invocation, or destruction. A free function may accept a null data pointer.

**Classification**

Linux and Windows. Call on the owner thread.

**See also**

[`ExCallback`](#excallback) · [`ExCallbackPool`](#excallbackpool) · [`bind`](#bind) · [Examples](#examples)

## ExCallbackList

Invoke callbacks in priority order without filtering by event type.

**Synopsis**

```cpp
#include <extk2.h>

ExCallbackList() noexcept;
ExCallbackList(const ExCallbackList&) = delete;
ExCallbackList& operator=(const ExCallbackList&) = delete;

bool add(ExCallback& cb, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint8 prio = 5U) noexcept;
bool add(ExCallback&&, uint8 prio = 5U) = delete;
template <typename A, typename B, typename C>
void add(uint32 (*f)(A*, B*, C*), A* d, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(A* d, uint32 (A::*f)(B*, C*), uint8 prio = 5U);
void remove(const ExCallback& cb);
template <typename B, typename C>
uint32 invoke(B* object, C* cbinfo);
size_t size() const;
```

**Arguments**

- `pool`, `src` — [Fixed pool](#excallbackpool) and source callback for copy registration. Keep the pool alive until all calls and handle uses finish.
- `cb`, `f`, `d` — An [ExCallback](#excallback) value or a function with its receiver or data pointer.
- `prio` — Priority. The default is 5.
- `object`, `cbinfo` — The two arguments passed to each callback.

**Library**

`libec2` / `libex2`

**Description**

The general callback list and the filter and handler lists in `ExWindow` each use a separate `ExCallback::List<1>` with a single bucket.

`ExCallbackList` cannot be copied or moved. Pass it by reference as `ExCallbackList&`. Passing `cb` links the object directly without allocating a node. Overloads taking a function and a receiver or data pointer allocate a node at registration. Call `cb.unbind()` to remove that exact object. The caller manages the receiver’s lifetime.

`invoke()` calls callbacks synchronously, starting with the lowest priority number. Ties favor the newest registration. In this order, `remove(cb)` removes the first entry matching the function and receiver or data pointer. Additions and removals during dispatch follow the same deferral rules as [ExListenerList](#exlistenerlist).

**Returns**

The `ExCallback&` overload returns `true` on success and `false` if the callback is empty, already registered, or pending removal. The function-pointer overloads return no value. [`tryAddCopy()`](#excallbackpool) copies the target of `src` into `pool` and returns a registration handle, or an empty handle on failure. `remove()` returns no value. `size()` counts all registrations, including pending changes. `invoke()` returns the last callback’s result, or `Ex_Continue` if no callback ran. If the result has the `Ex_Halt` bit, `invoke()` also sets the `Ex_End` bits.

**Classification**

Linux and Windows. Register, invoke, and remove callbacks on the same thread for each list.

**See also**

[`ExCallback`](#excallback) · [`ExListenerList`](#exlistenerlist) · [`ExCallbackRet`](#excallbackret)

## ExListenerList

Register and invoke callbacks by event type. Remove one registration, all registrations of a type, or the entire contents of the list.

**Synopsis**

```cpp
#include <extk2.h>

ExListenerList() noexcept;
ExListenerList(const ExListenerList&) = delete;
ExListenerList& operator=(const ExListenerList&) = delete;

bool add(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint32 type, uint8 prio = 5U) noexcept;
bool add(ExCallback&&, uint32 type, uint8 prio = 5U) = delete;
template <typename A, typename B, typename C>
void add(uint32 (*f)(A*, B*, C*), A* d, uint32 type, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(A* d, uint32 (A::*f)(B*, C*), uint32 type, uint8 prio = 5U);

size_t remove();
size_t remove(uint32 type);
bool remove(uint32 type, uint8 prio);
bool remove(uint32 type, const ExCallback& cb);

template <typename B, typename C>
uint32 invoke(uint32 type, B* object, C* cbinfo);
size_t size() const;
```

**Arguments**

- `pool`, `src` — [Fixed pool](#excallbackpool) and source callback for copy registration. Keep the pool alive until all calls and handle uses finish.
- `type`, `prio` — Event type and priority. The default priority for registration is 5.
- `cb`, `f`, `d` — An [ExCallback](#excallback) value or a function with its receiver or data pointer.
- `object`, `cbinfo` — Sender and callback information. Use an `ExObject` type for `B` and an `ExCbInfo` type for `C`.

**Library**

`libec2` / `libex2`

**Description**

`ExListenerList` and each widget listener list use `ExCallback::List<4>` with four preallocated buckets. Registration, dispatch, and removal by type select a bucket with `type & 3U` and compare the full type. For example, `Ex_CbUser` and `Ex_CbUser + 4` share a bucket but remain distinct events. The number of event types can exceed four.

All buckets share the same deferred additions and removals, including when dispatch recurses into another type on the same list. `remove()` and `size()` cover all buckets.

`ExListenerList` cannot be copied or moved. Pass it by reference as `ExListenerList&`.

Passing `cb` links the object directly without allocating a node. Overloads taking a function and a receiver or data pointer allocate a node at registration. Call `cb.unbind()` to remove that exact object. The caller manages the receiver’s lifetime. `invoke()` calls callbacks of the specified type synchronously. Lower priority numbers come first. Ties favor the newest registration. `remove()` searches in the same order.

**Migration** — Previously, `remove(type)` removed one registration at priority 5. Use `remove(type, 5U)` to keep that behavior. Now `remove(type)` removes all registrations of that type.

Entries added during dispatch (`fHoldOff`) can be marked for removal even though they cannot run until the outermost `invoke()` returns. Dispatch and removal both skip entries marked for removal (`fRemoved`). The list erases them when the outermost call ends.

Use a separate object per registration of the same function. An explicit `remove(…)` call and a callback’s `Ex_Remove` return value act independently. If both target the same registration, only one entry is removed. If a callback removes another registration and returns `Ex_Remove`, its own registration is removed too.

**Returns**

The `ExCallback&` overload returns `true` on success and `false` if the callback is empty, already registered, or pending removal. The function-pointer overloads return no value. [`tryAddCopy()`](#excallbackpool) copies the target of `src` into `pool` and returns a registration handle, or an empty handle on failure.

| Call | Registrations removed | Return value |
| --- | --- | --- |
| `remove()` | All registrations of all types | Number removed |
| `remove(type)` | All registrations of this type | Number removed |
| `remove(type, prio)` | First match by type and priority | `true` on removal, otherwise `false` |
| `remove(type, cb)` | First match by type, function, and receiver or data pointer | `true` on removal, otherwise `false` |

During dispatch, the result counts only entries newly marked for removal by this call. `size()` includes entries awaiting activation or deletion. `invoke()` returns the last callback’s result, or `Ex_Continue` if no callback ran. If the result has the `Ex_Halt` bit, `invoke()` also sets the `Ex_End` bits.

**Classification**

Linux and Windows. Register, invoke, and remove callbacks on the same thread for each list.

**See also**

[`ExCallbackList`](#excallbacklist) · [`ExCallbackRet`](#excallbackret) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [Examples](#examples)

## ExDrawFunc

Bind a drawing function to a widget’s `drawFunc`.

**Synopsis**

```cpp
#include <extk2.h>

ExDrawFunc() noexcept;
ExDrawFunc(ExDrawFunc&& src) noexcept;
ExDrawFunc& operator=(ExDrawFunc&& src) noexcept;
static constexpr size_t capacity = 4 * sizeof(void*);
template <typename F> static constexpr bool fits() noexcept;
template <typename F> [[nodiscard]] bool bind(F&& next) &;
[[nodiscard]] bool tryCopyFrom(const ExDrawFunc& src) noexcept;
bool bound() const noexcept;
[[nodiscard]] bool reset() noexcept;
void operator()(ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) const;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(void (*f)(A*, B*, C*, D*), A* d) noexcept;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(A* d, void (A::*f)(B*, C*, D*)) noexcept;
```

**Arguments**

- `src`, `next` — Move source and callable to store.
- `f` — Free function, static member function, or pointer to a member function.
- `d` — First argument of a free function or the receiver for a member function.
- `damage` — The caller supplies a valid, nonempty region in window coordinates and keeps it alive until the callback returns. This also applies to direct and nested calls. The callback uses the region without checking it again.

**Library**

`libex2` · [excbfunc.h](../../../../libex2/extk/excbfunc.h)

**Description**

`operator()` passes the canvas, widget resources, and region to the callback. The callback borrows a [context](ExCanvas.md#gc), calls `saveDraw()`, resets the transform with `identityMatrix()` for EXGL or `cairo_identity_matrix(gl)` for Cairo, applies `gl.clip(damage)`, and calls `restoreDraw()` after drawing.

Use `ExCanvas*` for the canvas and `const ExWgtRes*` and `const ExRegion*` for the widget and damage region. Clip drawing to the supplied region.

A drawing callback must never modify any widget, including the one being drawn. This rule also applies to captured pointers and member functions. Do not create or destroy widgets or change their state, geometry, visibility, or focus. Read widget state and draw only within the supplied region. Change state and call [`damage()`](ExWidget.md#damage) outside the drawing callback, for example in an input handler or timer callback.

`ExDrawFunc` is move-only. Moving empties the source. A capture must fit in four pointer widths and support nonthrowing movement. To replace an installed drawing function, call `reset()` after the current invocation returns.

**Returns**

`fits<F>()` reports whether the target can be stored and moved. `bound()` reports whether a target is present. `bind()` and `reset()` return `true` on success. Move assignment returns a reference to the destination.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`AppGl::AppGl`](AppGl.md#appgl) · [`ExRender::render`](ExRender.md#render) · [`ExFlushFunc`](#exflushfunc) · [Examples](#examples)

## ExFlushFunc

Bind the window’s `flushFunc` and `paintFunc`.

**Synopsis**

```cpp
#include <extk2.h>

ExFlushFunc() noexcept;
template <typename A, typename W>
ExFlushFunc(void (*f)(A*, W*, const ExRegion*), A* d) noexcept;
template <typename A, typename W>
ExFlushFunc(A* d, void (A::*f)(W*, const ExRegion*)) noexcept;
```

**Arguments**

- `f` — Free function, static member function, or pointer to a member function.
- `d` — First argument of a free function or the receiver for a member function.

**Library**

`libex2` · [excbfunc.h](../../../../libex2/extk/excbfunc.h)

**Description**

The callback receives an `ExWindow` followed by an update region. The caller manages the lifetime of both objects. See [ExWindow::flush](ExWindow.md#flush) for the presentation sequence.

**Returns**

Constructors have no return value.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExDrawFunc`](#exdrawfunc) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::paint`](ExWindow.md#paint) · [Examples](#examples)

## ExCbInfo

Describe the event that triggered a callback.

**Synopsis**

```cpp
#include <extk2.h>

uint32 type;
uint32 subtype;
ExMsg* exmsg;
void* data;

ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr) noexcept;
ExTimer* timer() const noexcept;
```

**Arguments**

- `t, s` — Event `type` and more specific `subtype`.
- `e, d` — Source message `exmsg` and optional payload `data`. Either pointer can be null.

**Library**

`libec2` / `libex2`

**Description**

Listeners, filters, handlers, and timers receive this as their last argument. Copy needed values before returning. Copying the structure does not copy the objects its pointers refer to.

| `type` | `subtype` and `data` |
| --- | --- |
| `Ex_CbLayout` | `Ex_LayoutInit` and an `ExRect*` to the new area. |
| `Ex_CbGotFocus`, `Ex_CbLostFocus` | `1` for the direct target, `0` for ancestors. `data` is the new focus widget or `nullptr`. |
| `Ex_CbTimer` | `data` is the expired `ExTimer*`. |
| Application-defined type | Set by the caller of `invokeListener()`. |

**Returns**

Constructors have no return value.

`timer()` returns the `ExTimer*` stored in `data` when `type` is `Ex_CbTimer`. For other events or null `data`, the result is `nullptr`. When constructing an `Ex_CbTimer` event, supply a valid timer pointer or `nullptr` in `data`. The owner manages the timer’s lifetime.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExCallbackType`](#excallbacktype) · [`ExMsg`](ExMsg.md) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [Examples](#examples)

## ExCallbackType

Use these constants to register listeners and identify events.

**Synopsis**

```cpp
#include <extk2.h>

enum class ExCallbackType : uint32;
const uint32 Ex_CbActivate = static_cast<uint32>(ExCallbackType::Ex_CbActivate);
const uint32 Ex_CbUser = static_cast<uint32>(ExCallbackType::Ex_CbUser);
```

**Library**

`libec2` / `libex2`

**Description**

| Category | Registration and delivery |
| --- | --- |
| `Ex_CbActivate` | Register once with `addListener()` for pointer movement, press, repeat, release, and click. Inspect `type` to distinguish them. |
| `Ex_CbGotFocus`, `Ex_CbLostFocus` | A widget enters or leaves the focus path. |
| `Ex_CbLayout`, `Ex_CbDestroyed` | Layout and destruction notifications. |
| `Ex_CbKeyPress`, `Ex_CbKeyRepeat`, `Ex_CbKeyRelease` | A window calling `ExFocusScope::dispatchKey()` sends these from the focused widget toward the root. |
| `Ex_CbFilter`, `Ex_CbHandler` | Register with the window’s `addFilter()` and `addHandler()`. |
| `Ex_CbTimer` | Configure with `init()`, `initBound()`, or `setup()` on the timer. |
| `Ex_CbEnumEnter`, `Ex_CbEnumLeave` | `enumBackToFront()` and `enumFrontToBack()` report entering and leaving each node. |

`Ex_CbRealized` and `Ex_CbUnrealized` belong to the deprecated realization path. The default dispatcher does not automatically send `Ex_CbBlocked`, `Ex_CbHotkey`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbDND`, `Ex_CbException`, or `Ex_CbInput`.

**Value**

Allocate custom events starting at `Ex_CbUser` (`0x100U`).

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExCbInfo`](#excbinfo) · [`Ex_CbActivate`](#ex_cbactivate) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [Examples](#examples)

## ExCallbackRet

Use return flags to control further processing.

**Synopsis**

```cpp
#include <extk2.h>

enum class ExCallbackRet : uint32;
inline bool ExIsHalt(const uint32 r);
```

**Arguments**

- `r` — Return code or watch flags.

**Library**

`libec2` / `libex2`

**Description**

| Code | Listener, filter, or handler | Timer |
| --- | --- | --- |
| `Ex_Continue` (`0x00`) | Call the next callback. | Continue if a repeat interval is set. |
| `Ex_Remove` (`0x01`) | Remove this registration and continue. | Stop automatic repeats. |
| `Ex_Break` (`0x02`) | Skip remaining callbacks. | Stop automatic repeats. |
| `Ex_End` (`0x03`) | Remove this registration and skip the rest. | Stop automatic repeats. |
| `Ex_Halt` (`0x80`) | Request shutdown of the associated watch. | Stop the timer’s watch. |

A filter returning the `Ex_Break` bit also skips default processing and handlers. On tree entry, `Ex_Discard` (`0x01`) skips the subtree and the node’s leave callback. I/O dispatch checks `Ex_Halt` first, followed by `Ex_Remove`.

For [posted calls](ExWatch.md#post), the watch acts only on `Ex_Halt`. A [gate](ExGate.md#invoke) uses `Ex_Remove` to unlink only the connection it invoked. The watch ignores [hook](ExWatch.md#process) return values, so call `setHalt()` to request a stop from a hook.

**Returns**

`ExIsHalt(r)` returns `true` if the `Ex_Halt` bit is set. Test for a break with `(r & Ex_Break) != 0U`.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExTimer::start`](ExTimer.md#start) · [`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [Examples](#examples)

## Ex_CbActivate

Track input from pointer press through release.

**Synopsis**

```cpp
#include <extk2.h>

// ExApp
static uint32 double_click_time;
static uint32 double_click_distance;

// exapp.h
extern uint32 ex_but_timer_default_initial;
extern uint32 ex_but_timer_default_repeat;
```

**Library**

`libex2`

**Description**

Dispatch proceeds through filters, default processing, and handlers. Pointer listeners run during default processing. An `Ex_CbActivate` listener on an `Ex_Selectable` widget receives the following `ExCbInfo::type` values.

| Input | Event sequence |
| --- | --- |
| `WM_MOUSEMOVE` | A target change produces `Ex_CbPtrLeave` and `Ex_CbPtrEnter` before `Ex_CbPtrMove`. |
| `WM_LBUTTONDOWN` | Call `setCapture()` during `Ex_CbButPress` to drag the widget. |
| Held button | `Ex_CbButRepeat` fires while the pressed and entered widgets match. `subtype` counts repeats and `exmsg` points to a copy of the press message. |
| `WM_LBUTTONUP` | `Ex_CbButRelease` precedes `Ex_CbActivate` when released over the pressed widget. The activation subtype is the total repeat count. |

Releasing elsewhere or canceling with `Ex_PtrCancelled`, for instance on focus loss, suppresses the final click. Copy any needed fields from the repeat message during the callback.

**Value**

Repeats default to 250 ms initially and 100 ms thereafter. Both double-click thresholds default to zero. For two presses on the same window and widget, the second message becomes `WM_LBUTTONDBLCLK` when the elapsed time is below `double_click_time` (microseconds, `300000U` for 0.3 seconds) and the sum of horizontal and vertical distances is below `double_click_distance` in pixels. The elapsed time uses the `ExMsg::time` timestamps in milliseconds. For a zero timestamp, the handler reads `ExGetTickCount()` when it processes the message.

**Classification**

Linux and Windows. Dispatch input on the GUI thread.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExWindow::onRepeatBut`](ExWindow.md#onrepeatbut) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [`ExMsg`](ExMsg.md) · [Examples](#examples)

## Examples

Switch a registered listener from `header()` to `body()`. The nested call and the next event produce the trace `1232`.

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

Use `fits()` to check whether the closure fits in the callback’s storage, then register a copy of the callback in each of two lists. Even after you reset the original, both copies refer to the same `calls` variable. Keep `calls` alive until the last call in both lists has returned.

```cpp
#include <extk2.h>

bool checkPool() {
    ExCallbackPool<ExCallback, 4> pool("events");
    ExCallbackList first, second;
    unsigned calls = 0;
    ExCallback src;
    const auto fn = [&calls](void*, void*) { ++calls; };
    static_assert(ExCallback::fits<void, void, decltype(fn)&>());
    if (!src.bind<void, void>(fn)) return false;
    ExCallbackBatch<2> batch;
    const auto one = first.tryAddCopy(pool, src);
    if (!batch.add(one) || !batch.add(second.tryAddCopy(pool, src)) ||
        !batch.commit() || !src.reset()) return false;
    first.invoke<void, void>(nullptr, nullptr);
    second.invoke<void, void>(nullptr, nullptr);
    return calls == 2 && one.unbind() && pool.stats().used == 1;
}
```

Specify the call signature and store the increment in one pointer width.

```cpp
#include <extk2.h>

bool checkIncrement() {
    ExPolyFunc<uint32(uint32), sizeof(void*)> add;
    if (!add.bind([step = uint32{2}](uint32 value) { return value + step; })) return false;
    return add(3) == 5 && add.reset();
}
```

The listener forwards the sending widget and event subtype to another `ExCallback`.
After removing the registration, reset both owners. The program returns 0 if the total is 3.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>

int main() {
    uint32 total = 0U;
    ExCallback add;
    if (!add.bind<ExWidget, const uint32>([&total](ExWidget*, const uint32* n) { total += *n; })) {
        return 1;
    }
    ExCallback cb;
    if (!cb.bind<ExWidget, ExCbInfo>([&add](ExWidget* sender, ExCbInfo* info) {
        return add(sender, &info->subtype);
    })) {
        return 2;
    }
    ExWidget widget;
    ExCbInfo info(Ex_CbUser, 3U);
    ExListenerList events;
    if (!events.add(cb, Ex_CbUser)) return 3;
    (void)events.invoke(Ex_CbUser, &widget, &info);
    if (!cb.unbind()) {
        return 3;
    }
    return cb.reset() && add.reset() && total == 3U ? 0 : 4;
}
```

First remove the priority 1 registration for `a`. At priority 5, the more recent registration for `b` is removed first. Invoke the two remaining registrations for `a`, then remove both entries of that type and the one entry of the other type. The program returns 0 on success.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>

struct Observer {
    int calls = 0;
    uint32 onEvent(ExWidget*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
};

int main() {
    Observer a, b;
    ExCallback cb(&a, &Observer::onEvent);
    ExCallback middle(&a, &Observer::onEvent);
    ExCallback last(&a, &Observer::onEvent);
    constexpr uint32 type = Ex_CbUser;
    ExListenerList list;
    list.add(cb, type, 1U);
    list.add(middle, type);
    list.add(&b, &Observer::onEvent, type);
    list.add(last, type, 7U);
    list.add(&b, &Observer::onEvent, type + 1U);

    if (!list.remove(type, cb)) return 1;
    if (!list.remove(type, 5U)) return 2;
    ExWidget sender;
    ExCbInfo info(type);
    list.invoke(type, &sender, &info);
    if (a.calls != 2 || b.calls != 0) return 3;
    if (list.remove(type) != 2U) return 4;
    return list.remove() == 1U ? 0 : 5;
}
```

Change the widget state only on the first click. Dispatch `Ex_CbActivate` twice to verify that the listener unregisters itself. Expect `first=1 second=0`.

```cpp
#include <extk2.h>
#include <cstdio>

static uint32 onFirstClick(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue;
    }
    wgt->setFlags(Ex_Set);
    wgt->damage();
    return Ex_Remove;
}

void listenOnce(ExWidget* wgt) {
    wgt->addListener(onFirstClick, static_cast<void*>(nullptr), Ex_CbActivate);
}

int main() {
    ExWidget item;
    item.init(nullptr, "item");
    listenOnce(&item);
    ExCbInfo click(Ex_CbActivate);
    item.invokeListener(Ex_CbActivate, &click);
    const bool first = item.getFlags(Ex_Set) != 0;
    item.setFlags(Ex_Set, 0U);
    item.invokeListener(Ex_CbActivate, &click);
    const bool second = item.getFlags(Ex_Set) != 0;
    std::printf("first=%d second=%d\n", first, second);
    item.destroy();
    return first && !second ? 0 : 1;
}
```

Use these fragments on the GUI thread. Attach `trackFocus()` to a leaf input widget. When focus moves to a child, the parent can stay on the focus path without receiving `Ex_CbLostFocus`. Check `window->getFocused()` for the direct target. `notifySelection()` synchronously passes an application-defined selection index.

```cpp
#include <extk2.h>

static uint32 onFocus(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->subtype == 1U) {
        const bool got = (cbinfo->type == Ex_CbGotFocus);
        wgt->setFlags(Ex_Highlighted, got ? Ex_BitTrue : 0U);
        wgt->damage();
    }
    return Ex_Continue;
}

void trackFocus(ExWidget* wgt) {
    wgt->addListener(onFocus, static_cast<void*>(nullptr), Ex_CbGotFocus);
    wgt->addListener(onFocus, static_cast<void*>(nullptr), Ex_CbLostFocus);
}

constexpr uint32 Ex_CbSelectionChanged = Ex_CbUser + 10U;

void notifySelection(ExWidget* list, int32* index) {
    ExCbInfo cbinfo(Ex_CbSelectionChanged, 0U, nullptr, index);
    (void)list->invokeListener(Ex_CbSelectionChanged, &cbinfo);
}
```

Call `Draggable::attach()` on one widget. Keeping the offset from the widget origin prevents a jump at the start of a drag. `link()` removes the listener if the receiver expires first.

```cpp
#include <extk2.h>

struct Draggable {
    ExLife life;
    ExPoint grab = ExPoint(0);

    uint32 onEvent(ExWidget* wgt, ExCbInfo* cbinfo) {
        ExWindow* wnd = wgt->getWindow();
        if (!wnd || !cbinfo->exmsg) return Ex_Continue;
        const ExPoint pt = cbinfo->exmsg->pt;
        if (cbinfo->type == Ex_CbButPress) {
            grab = pt - wgt->area.u.pt;
            wnd->setCapture(wgt);
        } else if ((cbinfo->type == Ex_CbPtrMove) && (wnd->getPressed() == wgt)) {
            wgt->setPos(pt - grab);
        } else if (cbinfo->type == Ex_CbButRelease) {
            wnd->setCapture(nullptr);
        }
        return Ex_Continue;
    }
    void attach(ExWidget* wgt) {
        wgt->setFlags(Ex_Selectable);
        wgt->link(life.weak(), this, &Draggable::onEvent, Ex_CbActivate);
    }
};
```

Attach a `Chart` as a drawing callback. Call `detach()` before destroying it because `drawFunc` does not track its receiver.

```cpp
#include <extk2.h>

class Chart {
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        if (!canvas->isReady()) return;
        ExglCtx& gl = canvas->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(ExglRect(wgt->calcRect()), ExglColor(.1, .1, .1));
        gl.restoreDraw();
    }
public:
    void attach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc(this, &Chart::onDraw);
    }
    static void detach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc();
    }
};
```

Capture the shade by value and move the drawing function into the widget.

```cpp
#include <extk2.h>
#include <utility>

bool setShade(ExWidget& widget, double shade) {
    ExDrawFunc draw;
    if (!draw.bind([shade](ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        if (!canvas->isReady()) return;
        ExglCtx& gl = canvas->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(ExglRect(wgt->calcRect()), ExglColor(shade, shade, shade));
        gl.restoreDraw();
    })) return false;
    widget.drawFunc = std::move(draw);
    return true;
}
```

[Build and run](README.md#run-standalone-examples) · [Top](#excallback-struct) · [API index](README.md)
