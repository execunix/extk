# ExGate design, lambda binding with limited type checks, and embedded performance

[한국어](../16_ExGate_Design.md)

[Development notes](README.md) · [ExGate API](../../refdoc/en/api/ExGate.md) · [ExHost Input Gate](../../refdoc/en/api/ExHost.md#input-gates) · [Previous · exstream design](15_ExStream_Design.md) · [Measurement Code](../gate/probe.cpp) · [Measurement log](../gate/results.txt)

2026-12-24 · Measured on an x86-64 Linux host with uncommitted changes on top of `0767241` on `dev-test`.

> **Current API** · The sizes and allocations below describe the revision measured. For caller-managed receivers, [ExStream](../../refdoc/en/api/ExStream.md) offers `linkDirect()` and `linkFramerDirect()`. With [ExTimer](../../refdoc/en/api/ExTimer.md), choose `init()` for a direct timer callback or `initBound()` to track a receiver’s lifetime.

The single-receiver storage introduced in [exstream](15_ExStream_Design.md) evolved into `ExSlot` and then `ExGate`. Connecting lambdas allowed us to replace the input callbacks in `ExHost`. The compiler checks types at connection time. Storage and invocation share a type-erased implementation. To keep calls inexpensive on embedded systems, heap allocation happens only when a connection is made. Invocation requires no locks, atomic operations, or RTTI.

**Design conclusions** — A single `ExGate` supplies storage and dispatch. The template `ExGateOf<S, C>` has the same size as `ExGate` and handles type checking and lambda binding. Every lambda requires a lifetime token and writes results to output fields in the argument structure. Member functions and lambdas share storage. The gate measured 64 B and the lambda storage used a non-atomic reference count. In a [benchmark](#43-invocation-time) with other threads in the process, a lambda call took 7.73 ns and a member function call took 7.68 ns. Neither allocated memory during invocation. Under the same conditions, the previous shared-pointer implementation spent 23–32 ns on invocation alone. `ExTimer` also uses a gate to manage the callback and its lifetime connection.

---
## Contents

- [1. Design goals](#1-design-goals)
    - [1.1. Weak type inspection](#11-weak-type-inspection)
    - [1.2. Embedded performance standards](#12-embedded-performance-standards)
- [2. Design history](#2-design-history)
    - [2.1. ExIoHandle to ExSlot](#21-exiohandle-to-exslot)
    - [2.2. Identifying callbacks to migrate](#22-identifying-callbacks-to-migrate)
    - [2.3. Compare with Qt signal/slot](#23-compare-with-qt-signalslot)
    - [2.4. Name it ExGate](#24-name-it-exgate)
    - [2.5 Block and unblock](#25-block-and-unblock)
    - [2.6. Two decisions for the ExHost migration](#26-two-decisions-for-the-exhost-migration)
    - [2.7. Reviewing and improving lambda connections](#27-reviewing-and-improving-lambda-connections)
    - [2.8. Reduce gate size](#28-reduce-gate-size)
    - [2.9. Non-atomic reference count](#29-non-atomic-reference-count)
    - [2.10. ExTimer Internal Cleanup](#210-extimer-internal-cleanup)
- [3. Current architecture](#3-current-architecture)
    - [3.1. ExGate and ExGateOf](#31-exgate-and-exgateof)
    - [3.2. Storage and invocation paths](#32-storage-and-invocation-paths)
    - [3.3. Return value and output field](#33-return-value-and-output-field)
    - [3.4. Lifetime and reentrancy](#34-lifetime-and-reentrancy)
- [4. Measuring costs](#4-measuring-costs)
    - [4.1. Test conditions](#41-test-conditions)
    - [4.2. Size and allocations](#42-size-and-allocations)
    - [4.3. Invocation time](#43-invocation-time)
- [5. Remaining work](#5-remaining-work)

---
## 1. Design goals

### 1.1. Weak type inspection

Like `ExCallback`, [ExGate](../../../libex2/excu/exlink.h#L73) handles the sender and argument as `const void*` and returns `uint32` flags. All signatures share the same storage layout and [invoke()](../../../libex2/excu/exlink.cpp#L180-L209) implementation. [ExGateOf](../../../libex2/excu/exlink.h#L216) adds a template wrapper for registration only.

- **Check types at registration.** `static_assert` verifies that a member function accepts `S*` (or a base pointer) and `C*`, that a lambda is callable with `S*` and `C*`, and that the result is `void` or an `Ex_` code.
- **No checks at call time.** The inline function `ExGateOf::invoke(S*, C*)` forwards its arguments to `ExGate::invoke()`. The lambda holder relies on the type checks made at connection time when casting `void*` back to `S*` and `C*`.
- **Type checking has limits.** The base class `ExGate` still accepts an `ExCallback` without checking its types. The member function check ignores differences in `const` qualification. This is why the note calls the checks weak.

Type-erased storage lets all gates share the dispatch code. `ExGateOf<S, C>` needs no extra storage, so its `sizeof` is 64 B, the same as `ExGate`. Each sender type adds a connection function, and each lambda type adds a small holder. The stream’s [link() and linkFramer()](15_ExStream_Design.md#12-embedded-performance-standards) used this approach first.

### 1.2. Embedded performance standards

| Criteria | Application Results |
| --- | --- |
| Allocate only when connecting | A member function connection required 2 allocations, and a lambda connection required 3. The test recorded 0 allocations over 1,000 calls. |
| No locks or atomic operations on the call path | Calls stay on one thread, so the lambda holder uses a plain integer for its reference count. Use `ExPostMessage()` to send from another thread. |
| Build without RTTI | We built and ran the code with `-fno-rtti`. Lambda holders rely on virtual functions and do not use `typeid`. |
| No receiver list | Each gate holds one callback. A new connection replaces the previous one. |
| Blocking requires no allocation. | `block()` changes a single `bool`. A call to a blocked gate returns in 2.2 ns. Disconnecting and reconnecting requires 2–3 allocations. |

At the time of the measurement, it was not possible to build from `exassert2()` to `throw` with `-fno-exceptions`. This constraint, recorded in [Chapter 5](#5-remaining-work), was later eliminated by removing `throw` from [exdebug.h](../../../libex2/excu/exdebug.h#L61-L71).

---
## 2. Design history

### 2.1. ExIoHandle to ExSlot

When implementing the stream’s [fixed ring buffer and framer](15_ExStream_Design.md#24-fixed-ring-buffer-and-framer), we adapted `ExIoHandle::Slot` for both the receiver and the framer. It binds one callback to the receiver’s `ExWeakLife` and disconnects it if it returns `Ex_Remove`. A guard on the stack detects when a callback destroys the sender. Moving this mechanism into `exlink.h` was our first choice among the exlink API proposals because timers, button groups, and dialog completion callbacks could share the implementation. We initially set the proposal aside when planning the Windows implementation. During that work, we decided to move it into `exlink.h` under the name `ExSlot`.

### 2.2. Identifying callbacks to migrate

We looked at where to keep a single callback to actively write `ExSlot`. At that time, there were two constraints on `ExSlot`. The result of callback was only used for processing `Ex_Remove`, and the lambda that captured the variable could not be placed in `ExCallback`, which consists of function pointer and `data`.

| Target | Verdict | Rationale |
| --- | --- | --- |
| Six input callbacks in `ExHost` | Suitable | Each `std::function` holds one callback. In extkbldr, `editwin.cpp` registered six lambdas capturing `[&view]` but removed only two during cleanup. The remaining four still referred to the destroyed `view`. |
| `ExTimer` | Suitable with extensions | The timer implements its own callback, connection, and destruction checks during invocation. There are 24 calls to `init()` without lifetime tracking. For timers, `Ex_Remove` means “do not repeat.” |
| `ExButtonGroup::changed` | Fit | One callback, one use. The effect is API consistency. |
| `ExTextField::onCommit` and internal extkbldr callbacks | Conditional | Some callbacks need to reject a commit via their return value. In other cases, the receiver owns the sender, so their lifetimes already align. |
| `ExBasic::on()`, drawing function, `ExThread`, lookup function | Inappropriate | The capturing lambda is 48 places, is often called on the drawing path, runs on a different thread, or returns a value, not an event. |

To migrate `ExHost`, `ExSlot` needed to support lambdas and their results.

### 2.3. Compare with Qt signal/slot

Qt signals and slots support multiple receivers, cross-thread delivery, and name-based connections using meta-objects. `ExSlot` tracks the lifetime of a single receiver on the same thread. In Qt, `Qt::UniqueConnection` prevents duplicate connections between the same signal and member slot on the same pair of objects. Other receivers can still connect.

| Feature | Qt signals and slots | ExSlot at the time of comparison |
| --- | --- | --- |
| Receivers | Multiple | One. A new connection replaces the previous one. |
| Declaration | `Q_OBJECT` and code generated by moc | Ordinary C++ members |
| Targets | Member functions, lambdas, and functors | Member functions and `ExCallback` |
| Type checks | At connection time | None in the slot itself. Wrappers added `static_assert` checks. |
| Lifetime tracking | The receiver must be a `QObject`. | The receiver needs only an `ExLife` member. |
| Sender destroyed during a callback | Relies on the `deleteLater()` convention. | `invoke()` returns `false`. |
| Blocked | `blockSignals()` | Nothing. |

The comparison suggested adding lambda support first, followed by type checks and result handling. To keep the gate lightweight, we left cross-thread delivery to `ExPostMessage()` and multiple receivers to `ExListenerList`.

### 2.4. Name it ExGate

:In Qt, a slot is a function on the receiving end. In our implementation, the sender stores `ExSlot` as a member, so the name suggested the opposite direction. We compared the following alternatives.

| Name | Rating |
| --- | --- |
| `ExGate` | Clearly indicates an outlet on the sender’s side. The name may suggest a logic gate or imply that callers can open and close it. |
| `ExDoor` | There are no conflicting terms, but they are rarely used as API terms, making it difficult to guess the role. |
| `ExRing` | The bell analogy fits, but “ring” also suggests a ring buffer. We ruled out this name because we already use “ring” to describe `tmemfifo` and the stream input buffer. |
| `ExHook`, `ExDelegate` | The first name overlaps with `ExBasic::Hook`. The second suggests a C# delegate, which can have multiple recipients. |

A logic gate seemed a good analogy because the gates open and close as the app runs, controlling which signals pass. We had yet to commit `ExSlot`, so we renamed it `ExGate` without adding a compatibility alias.

### 2.5. Block and unblock

We added [block()](../../../libex2/excu/exlink.h#L189-L195), `unblock()`, and `blocked()` to block calls while maintaining a connection to the name Gate. Qt's `blockSignals()`.

- `block()` returns the previous state. Overlapping and blocking can restore the original state.
- The gate stays blocked across disconnection and reconnection. Changing a connection does not undo a block requested elsewhere.
- `linked()` is `true` even during clogging.
- `invoke()` is the first to check for blockages.

### 2.6. Two decisions for the ExHost migration

Most of the roughly 40 `ExHost` callback sites used lambdas that captured local variables. We made two decisions before the migration.

| Decisions | Not adopted | Not Adopted |
| --- | --- | --- |
| Connecting a lambda | Add `link(life, lambda)` to the gate. The connection ends when the receiver expires. | Allow member functions only. Each call site would need a receiver structure with `lifetime()`, requiring the most code and changes. |
| Returning a result | Write to an output field in the argument structure, as with `ExIoPacket`. | Return the callback’s `uint32` from `invoke()` and use a flag such as `Ex_Consume` to indicate whether the callback handled the event. The flag obscures the meaning of the result. |

The initial proposal included `link(lambda)` for connecting without a lifetime token. We omitted it because registering a lambda without lifetime tracking had caused the earlier problem in `editwin.cpp`. All lambda connections therefore require a lifetime token.

The conversion results are as follows.

- `onKey`, `onButton`, `onPointerDown`, `onCloseRequest`, `onFrame`, and `onResize` use `ExGateOf<ExHost, C>`. The argument structure `C` depends on the event. For example, `onKey` uses `ExHostKey`.
- Key handlers report the result in the `consumed` field of [ExHostKey](../../../libex2/exux/exhost.h#L42). Close handlers use the `allow` field of [ExHostClose](../../../libex2/exux/exhost.h#L55), which defaults to `true`. We removed the unused return value from `onButton`.
- We added `lifetime()` to `ExHost`, `ExProjectView`, and the editor’s `EditorView` in extkbldr. `EditorView::shutdown()` ends that lifetime first, so it no longer needs to disconnect each gate individually.
- `textTarget` queries a value, so it remains a `std::function`.
- Assignments such as `host.onResize = ...` no longer compile. Update `_main.cpp` in previously generated projects to use the new syntax.

### 2.7. Reviewing and improving lambda connections

The first implementation contained lambda in `std::function` and kept that object as a shared pointer. We fixed three problems in the review.

| Problem | Reproduction | Complement |
| --- | --- | --- |
| A lambda returning `bool` disconnected after its first call. | The old `onKey` convention used `return true;`. Its value matched `Ex_Remove` (`0x01`), so `linked()` was `false` after one call. | A `static_assert` now rejects `bool` and directs the caller to use an output field. The accepted return types are `void`, integer `Ex_` codes, and `ExCallbackRet`. |
| Connecting a move-only lambda failed. | Capturing a `unique_ptr` produced the error “std::function target must be copy-constructible”. | We replaced `std::function` with a [Hold](../../../libex2/excu/exlink.h#L222-L236) object with a virtual `call()` method. At the time, a shared pointer managed the object’s lifetime. |
| Passing `ExLife` produced a “no matching function” error. | The connection function accepted only `ExWeakLife`. | We added an [implicit constructor](../../../libex2/excu/exlink.h#L45) to `ExWeakLife` that accepts `ExLife`. The change also applies to member function connections. |

We have a little fix together. The `ExCallback` direct pass wrapped without type checking is rejected, and the board function pointer maintains the current callback without connecting. The call goes through `std::invoke`, so the regular function is also connected.

Automatic conversion causes all functions receiving `ExWeakLife` to receive `ExLife` as well. There were no obscure calls in the existing code, and we decided to keep the automatic conversion because it was simpler than changing constructor to `explicit` and increasing the overload. Conversions can assign states like `weak()`, so they should be done in the owner's thread.

### 2.8. Reduce gate size

After the introduction of the storage object, the gate was 80 B, bringing together the `ExCallback` (32 B) for member functions and the shared pointer (16 B) for lambda. Since only one of the two is connected to one gate, we put the two into one common body and marked the type as 1 byte.

| Not Reviewed | Size | Judgment |
| --- | --- | --- |
| Show commons and types | 64 B | Adopted. The allocation and call path of the member function connection remains the same. |
| `std::variant` | 72 B | 8 B is reduced due to index and alignment. |
| Wrap member functions with storage objects | 48 B | For each member function connection, one allocation is increased and a call to the storage object is created and is not selected. |

- **Destruction order** — To clear the lambda in the union, move it out first and mark the gate empty. The lambda is destroyed when the function returns. The gate stays consistent even if a capture’s destructor disconnects or reconnects the gate.
- **X11 macros** — Our initial name `None` conflicted with the X11 `None` macro and broke the X11 build. We renamed the alternatives `Empty`, `Member`, and `Object`.
- **Verification** — We added tests that switch between member functions and lambdas and confirm that destroying the gate destroys its lambda. We also ran 1,000 iterations of two cases under AddressSanitizer and UndefinedBehaviorSanitizer. One lambda connected a different callback and the other destroyed its own gate. Neither test reported errors.

The six gates of the `ExHost` range from 480 B to 384 B.

### 2.9. Non-atomic reference count

`invoke()` takes one more reference to the storage object so that lambda can stay alive until it returns when it connects another callback during execution. When we were managing it with shared pointers, this increase was atomic computation. libstdc++ omits atomic operations while there is only one thread in the process, but if any other thread occurs, it uses atomic operations. The EXTK app often uses watch thread together, so the actual app will cost you an atomic operation.

- **Structure:** [Thunk](../../../libex2/excu/exlink.h#L89-L96) has a regular integer count `refs`, which increases when the handle [Ref](../../../libex2/excu/exlink.h#L101-L120) inside the gate is copied and decreases when it is destroyed, and deletes when it becomes 0. The gate is only used in one thread, so no atomic computation is required.
- **Ownership** — `linkFunction()` takes ownership of the holder and deletes it even if the connection fails because the lifetime has already ended. The function immediately wraps the holder in a `Ref` to prevent a leak if allocating the connection node throws.
- **Size** — Removing the shared pointer control block reduced the size of a holder for a lambda capturing one reference from 32 B to 24 B. `ExCallback` determines the gate size, which remained 64 B.
- **Effect:** After another thread, if you only compare the part of the call, the shared pointer method was 23 to 32 ns, and the normal count was 3 to 4 ns. When there was only one thread, they were both inside and outside 4 ns. We haven't measured the previous gate as it was, but from this difference, we estimate that the app with watch thread has received more than 20 ns of lambda calls at a time.
- **Verification** — We added a test to confirm that failed registration destroys the new lambda and preserves the existing connection. The earlier AddressSanitizer test, the `-fno-rtti` build, and the MinGW cross-build all passed again.

### 2.10. ExTimer Internal Cleanup

`ExTimer` used to store its own callback (`ExCallback`), receiver lifetime binding (`ExLink::Binding`), and function to stop the timer when the receiver expired. A single gate replaced this duplicated logic. The differences identified in [section 2.2](#22-identifying-callbacks-to-migrate) required three additions to the gate.

| Timer's Request | Added to the gate |
| --- | --- |
| The 24 existing `init()` calls supplied no lifetime token. | `linkUnbound()` registers the callback without tracking its lifetime. The caller keeps the receiver alive. |
| For a timer, `Ex_Remove` stops automatic repetition and leaves the callback connected. The timer also handles `Ex_Break` and `Ex_Halt`. | `dispatch()` returns the callback result unchanged. `invoke()` calls `dispatch()` and then handles `Ex_Remove`. The compiler inlines `dispatch()`, so the call count stays the same. |
| The existing test requires the watch to remove the timer as soon as the receiver expires. | When the receiver expires, `linkWithDrop()` calls a function supplied by the owner. `ExTimer::drop()` stops the timer with `fini()` and disconnects the gate. |

- **Public API** — All three functions are private. Only `ExTimer` accesses them as a friend. `ExLink` already declares `ExTimer` as a friend. The public gate API stays the same.
- **Detecting a new connection** — A connection without lifetime tracking has no node whose address could reveal a change during a callback. We use `serial`, which increments each time the target changes. The counter fits in the existing padding, so the gate remains 64 B. `linked()` also checks the target type instead of looking for a node.
- **Retained logic** — `Invocation` still tracks calls to `stop()` and `start()` inside the callback. The gate guard detects only destruction.
- **Cost** — On x86-64, `ExTimer` grew by 16 B, from 136 B to 152 B. A 64 B gate replaced a 32 B callback and a 16 B connection. Unbound `init()` still makes no allocations, and `initBound()` still makes two.
- **Compatibility** — Derived classes no longer see the protected `callback` member. No code in the repository used it.
- **Verification** — The existing timer tests passed unchanged. New tests verified that the next `start()` invokes the callback again after `Ex_Remove`, with or without lifetime tracking, and that a timer bound to an expired receiver with `initBound()` stays inactive. A deliberate change to disconnect the gate on `Ex_Remove` made the test fail as expected.

---
## 3. Current architecture

### 3.1. ExGate and ExGateOf

| Layer | Responsibility |
| --- | --- |
| `ExLife`, `ExWeakLife` | Track the receiver’s lifetime. All connections bound to that lifetime disconnect when it ends. |
| `ExGate` | Stores and invokes one callback. It uses type-erased storage for the target and tracks the connection, the list of `Guard` objects, and the blocked state. |
| `ExGateOf<S, C>` | Checks types at registration and wraps a lambda in a holder. It adds no data members. |
| Senders such as `ExHost`, `ExIoHandle`, and `ExStream` | Store a gate as a member, build the argument structure, and call `invoke()`. |
| `ExTimer` | Stores a gate as a member, calls `dispatch()`, and interprets the result according to the timer rules. |

**Who disconnects a gate depends on the registration method.**

| Registration | Lifetime and disconnection |
| --- | --- |
| [`ExIoHandle::link()`](../../../libex2/excu/exstream.h#L93-L105) and [`ExStream::linkFramer()`](../../../libex2/excu/exstream.h#L328-L342) | `ExLink` tracks the receiver’s lifetime. The connection closes when that lifetime ends. |
| `linkDirect()` and `linkFramerDirect()` | These calls copy only the member-function binding and allocate no connection node. The owner keeps the receiver alive through the last call and invokes `unlinkReceiver()` or `unlinkFramer()` before releasing it. |
| [`ExTimer::init()` and `initBound()`](../../../libex2/excu/extimer.h) | The caller manages lifetime with `init()`. With `initBound()`, expiration of the receiver cancels the schedule and disconnects the callback. In both cases, `Ex_Remove` stops automatic repetition and leaves the callback available for a new schedule. |

For a member function that expects a pointer to a base class of `S`, [`ExGateOf<S, C>`](../../../libex2/excu/exlink.h#L243-L256) first recovers `S*` and then converts it to the base pointer. With multiple inheritance, this conversion can adjust the address. The [connection test](../../../libex2/exux/tests/connection.cpp#L1020-L1035) covers a second base class.

```cpp
// Bind the connection to the receiver's lifetime and return the result in an output field.
host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) {
    e->consumed = view.key(e->key);
});
```

### 3.2. Storage and invocation paths

The [union](../../../libex2/excu/exlink.h) in `ExGate` stores one of three alternatives — a function binding, a reference to an `ExCallback` capture, or a `Ref` to a lambda holder. Registration sets the value and its type. [invoke()](../../../libex2/excu/exlink.cpp#L180-L209) proceeds as follows.

1. Before the call, the gate saves the current value of `serial`. The counter increments whenever the connection changes.
2. `dispatch()` returns `true` if the gate is blocked or has no callback. Otherwise, it creates a `Guard` on the stack.
3. For a lambda, the gate copies the `Ref` to keep the holder alive until the call returns. For a borrowed capture, it calls the original `ExCallback`. For a free or member function, it uses the stored binding.
4. If the guard records that the gate was destroyed, return `false`. Do not access the sender again.
5. If the result is `Ex_Remove` and `serial` is still there, unlink it. If callback has a new connection, it will not touch the new one. `dispatch()` returns the result without this step.

### 3.3. Return value and output field

A gate uses its return value only for connection control flags such as `Ex_Remove`. The sender reads the operation’s result from fields in the argument structure. For example, a stream framer fills the `skip` and `length` fields of `ExIoPacket`. Keeping one return type gives all gates a common call path, and field names such as `consumed` and `allow` make the result explicit. Rejecting `bool` returns also keeps application results separate from connection control flags.

### 3.4. Lifetime and reentrancy

- Bind each lambda to the lifetime of the object it captures. The compiler cannot detect a lambda that captures `[this]` but uses another object’s lifetime.
- The gate destroys the lambda when the tracked lifetime ends. If the connection closes during a call, destruction waits until the call returns.
- A callback can safely block the gate, reconnect it, or destroy the sender. The [connection tests](../../../libex2/exux/tests/connection.cpp#L941-L1105) and [input tests](../../../libex2/exux/tests/input.cpp#L40) cover these cases.

A [gate borrowing a capture from `ExCallback`](../../../libex2/excu/exlink.cpp#L104-L121) registers with the original callback. While a gate borrows the capture, [rebinding or calling `reset()`](../../../libex2/excu/excallback.cpp#L145-L187) on the original fails. Destroying the original after the call disconnects the gate. If a timer borrowed the capture, `fini()` also cancels the schedule. Destroying the capture while it executes aborts the program, so release it after the callback returns.

---
## 4. Measuring costs

### 4.1. Test conditions

| Item | Value |
| --- | --- |
| Host | Intel Xeon Gold 5420+, Linux x86-64 |
| Compiler | g++ 14.2.0, `-std=c++17 -O2 -pthread`. Build [probe.cpp](../gate/probe.cpp) and `extk-1.2/libex2/excu/exlink.cpp` together. |
| Timing | Report the mean time per call in nanoseconds for the fastest of seven batches of 10,000,000 identical calls. Measure once with a single thread and again after running a second thread. Run the same executable three more times to check variability. |
| Assignment | Change the global `operator new` to count allocation count and request byte. The receiver token was pre-made. |
| Run | The original [results](../gate/results.txt) were collected with `sh docs/devnote/gate/run.sh` from `extk-1.2/`. The script now links `probe.cpp` with the `libec2` static library to include callback and timer support. |

### 4.2. Size and allocations

The table records the original allocation test. With the current headers on x86-64 Linux, `sizeof` reports 64 B for `ExGate`, 80 B for `ExCallback`, and 16 B each for `ExLink`, `ExWeakLife`, and `ExLife`. GCC 13.3 with C++17 in debug mode gave the same sizes for the [console](../../../libex2/excu/excu2.h) and both fb0 and X11 [GUI](../../../libex2/extk/extk2.h) builds.

| Target | Size or allocation at the time of measurement |
| --- | --- |
| `ExGate`, `ExGateOf<S, C>` | 64 B each at the time of measurement (80 B before switching to common) |
| `ExCallback` / `ExLink` / `ExWeakLife` / `ExLife` | 32 B / 16 B / 16 B / 16 B |
| Member Function Connection | 2 results, 88 B (listed items for linked nodes and receivers) |
| Lambda connection, see one capture | 3 cases, 112 B (including storage object 24 B) |
| Lambda connection, 24 B capture | 3 cases, 128 B (including storage object 40 B) |
| The first `std::function` archive, see one capture | 1 in storage only, 48 B |
| First `std::function` Archive, 24 B capture | 2 cases of storage only, 72 B |
| 1,000 calls to lambda | 0 results |

During the review, we expected that changing `std::function` to a storage object would give the assignment from two to one. By measuring it, the projection was only correct when the capture exceeded 16 B and the `std::function` in libstdc++ could not use internal storage. If the capture is small, the allocation count is the same, and the current storage object is 24 B smaller.

### 4.3. Invocation time

| Call Path | thread one(ns) | After the second thread (ns) | 3 additional executions (ns after the second thread) |
| --- | --- | --- | --- |
| Blocked Gate | 2.23 | 2.19 | — |
| Empty Gate | 2.44 | 2.45 | — |
| Member Functions | 7.74 | 7.68 | 7.69~7.71 |
| Lambda | 7.79 | 7.73 | 6.31~7.75 |
| Call part only: General count (current) | 4.00 | 3.96 | 2.92~3.98 |
| Only part of the call: Shared pointer storage object (previous) | 3.84 | 23.48 | 23.35~31.78 |
| Call only: Shared `std::function` (first) | 3.74 | 23.46 | — |
| Note: `ExHost`'s `std::function` direct call before switching | 3.61 | 2.53 | — |

The difference between lambda and member function calls fell within measurement noise both before and after starting the second thread. Only the two shared-pointer variants slowed down by a factor of six or more. Calling through a gate cost about 4–5 ns more than a direct `std::function` call without lifetime tracking. That cost covers the guard, connection checks, `Ex_Remove` handling, and a call across translation units. It is negligible for a single input event.

---
## 5. Remaining work

| Tasks | Description |
| --- | --- |
| `ExTimer` Lambda Connection | The timer callback goes through the gate, so you can add lifetime and lambda to `initBound()`. |
| `ExButtonGroup::changed` | You can change the `{id, checked}` argument structure. The effect is API-consistent. |
| `ExBasic::on()` | We left this method unchanged because many callers use capturing lambdas. A lifetime-bound overload is worth considering. |
| Builds without exceptions | At the time of measurement, a `throw` in `exassert2()` prevented builds with `-fno-exceptions`. We have since removed it. |
| Measurements on the target device | These figures come from an x86-64 host. The cost of atomic operations varies widely by CPU, so repeat the size, allocation, and call timing measurements on the ARM device. |
