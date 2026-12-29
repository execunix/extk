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
    - [2.2. Investigate Where to Replace](#22-investigate-where-to-replace)
    - [2.3. Compare with Qt signal/slot](#23-compare-with-qt-signalslot)
    - [2.4. Name it ExGate](#24-name-it-exgate)
    - [2.5 Block and unblock](#25-block-and-unblock)
    - [2.6. Two things are clear in the transition to ExHost](#26-two-things-are-clear-in-the-transition-to-exhost)
    - [2.7. Lambda Connection Review and Complement](#27-lambda-connection-review-and-complement)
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

[ExGate](../../../libex2/excu/exlink.h#L73) treats the sender and argument as `const void*` in the same way as `ExCallback`, and the result as a `uint32` flag. Each gate has a different signature, but the repository and [invoke()](../../../libex2/excu/exlink.cpp#L180-L209) are one. On top of this, [ExGateOf](../../../libex2/excu/exlink.h#L216) adds only the connection function as a template.

- Verify that the **Test only when connecting.** member function receives `S*` (or base class) and `C*`, that Lambda can be called as `S*` and `C*`, and that the return type is `void` or `Ex_` code as `static_assert`.
- **Do not check when calling.** `ExGateOf::invoke(S*, C*)` is an inline function that passes to `ExGate::invoke()`. The lambda storage object believes this agreement when it returns `void*` to `S*` and `C*`.
- With the **There are limits to the scope of the test.** base class `ExGate`, you can still connect the `ExCallback` without type checking. The member function check ignores the `const` difference. That's why it's called a "weak" test.

The reason for this division is that one typed repository shares the call code for all gates. `ExGateOf<S, C>` does not increase storage, so `sizeof` is equal to `ExGate`, which is 64 B. The only code that increases with each sender type is the connection function and the small storage object that occurs with each lambda type. This method was first implemented in stream [link() and linkFramer()](15_ExStream_Design.md#12-embedded-performance-standards).

### 1.2. Embedded performance standards

| Criteria | Application Results |
| --- | --- |
| Heaps are only used when connecting. | Assign 2 member function connections and 3 lambda connections. The assignment is 0 on 1,000 calls. |
| No lock and atomic operations in the call path. | Because it is used only in the same thread, the reference count of the lambda storage object is also a normal integer. Use `ExPostMessage()` for other threads. |
| Build without RTTI. | `-fno-rtti` was built. Lambda storage objects use only virtual functions and not `typeid`. |
| I don't have a receiver list. | One callback to the gate. New connection will replace the old one. |
| Blocking requires no allocation. | `block()` changes a single `bool`. A call to a blocked gate returns in 2.2 ns. Disconnecting and reconnecting requires 2–3 allocations. |

At the time of the measurement, it was not possible to build from `exassert2()` to `throw` with `-fno-exceptions`. This constraint, recorded in [Chapter 5](#5-remaining-work), was later eliminated by removing `throw` from [exdebug.h](../../../libex2/excu/exdebug.h#L60-L70).

---
## 2. Design history

### 2.1. ExIoHandle to ExSlot

When creating the stream's [Fixed ring buffer and framer](15_ExStream_Design.md#24-fixed-ring-buffer-and-framer), we've organized `ExIoHandle::Slot` so that the receiver and framer can use it together. If you bind a callback to the receiver's `ExWeakLife`, return `Ex_Remove` to unlink, and the sender disappears in the callback, the stack's Guard will inform you. When we looked at exlink-based API candidates, we were ranked first in raising this structure to `exlink.h`. The timer, button group, and dialog completion callback can use the same implementation. When we asked for a Windows implementation, we didn't accept it, but we decided to move it to `exlink.h` during the same operation, and we added it under the name `ExSlot`.

### 2.2. Investigate Where to Replace

We looked at where to keep a single callback to actively write `ExSlot`. At that time, there were two constraints on `ExSlot`. The result of callback was only used for processing `Ex_Remove`, and the lambda that captured the variable could not be placed in `ExCallback`, which consists of function pointer and `data`.

| Target | Verdict | Rationale |
| --- | --- | --- |
| Six input callbacks in `ExHost` | Suitable | Each `std::function` holds one callback. In extkbldr, `editwin.cpp` registered six lambdas capturing `[&view]` but removed only two during cleanup. The remaining four still referred to the destroyed `view`. |
| `ExTimer` | Fit (extend required) | We're implementing callback, connection, and disappearance checks during calls. There are 24 `init()`s that connect without a lifetime, and the `Ex_Remove` of timer means "not repeating". |
| `ExButtonGroup::changed` | Fit | One callback, one use. The effect is API consistency. |
| `ExTextField::onCommit` and extkbldr internal callback | Conditional | As a result, the commit must be rejected, or the sender is owned by receiver, so there is no lifetime problem. |
| `ExBasic::on()`, drawing function, `ExThread`, lookup function | Inappropriate | The capturing lambda is 48 places, is often called on the drawing path, runs on a different thread, or returns a value, not an event. |

The conclusion of the investigation was that `ExSlot` would have to be able to deal with lambda and its results to change `ExHost`.

### 2.3. Compare with Qt signal/slot

The Qt's signal/slot is a universal device that covers multiple receivers, thread-to-thread transmissions, and name-based connections via meta-objects. `ExSlot` only covers one receiver, the same thread, and lifetime integration. If you hit Qt, it's close to a signal (`Qt::UniqueConnection`) that allows only one connection.

| Item | Qt signal/slot | ExSlot (comparatively) |
| --- | --- | --- |
| Number of receivers | Numerous | One. Replaces a new connection. |
| Declaration | Generate `Q_OBJECT` and moc code | General C++ Members |
| Connected to | member functions, lambda, functor | Member functions, `ExCallback` |
| Type Inspection | Check when connecting. | Nothing. Covered by `static_assert`. |
| Life-cycle integration | The receiver must be `QObject`. | All you need is a `ExLife` member in the receiver. |
| The sender in callback disappears | Depends on the `deleteLater()` convention. | `invoke()` returns `false`. |
| Blocked | `blockSignals()` | Nothing. |

The complementary order obtained from the comparison was lambda connection, type checking, and result delivery. The transfer between threads is decided not to be put in because `ExPostMessage()` is in charge, and several receivers are in charge of `ExListenerList`. This is because the advantages of being light disappear.

### 2.4. Name it ExGate

In Qt, slot is a receiving function, and `ExSlot` is a repository that the sender has as a member, so the direction of the name is read in reverse. We compared the candidates with the following:

| Name | Rating |
| --- | --- |
| `ExGate` | The direction of the sender is clear. I'm a little concerned about logic gates. Expect to open and close. |
| `ExDoor` | There are no conflicting terms, but they are rarely used as API terms, making it difficult to guess the role. |
| `ExRing` | The bell analogy is correct, but in programming ring stands for ring buffer. `tmemfifo` and stream input buffer have already been described as ring. This is not recommended. |
| `ExHook`, `ExDelegate` | Overlapping with `ExBasic::Hook`, or multiple receivers in C#. |

I think the idea of a logic gate is similar to what we do. This is how gates open, close and pass signals while the app is running. `ExSlot` has not yet committed, so we switched to `ExGate` without a compatible alias.

### 2.5. Block and unblock

We added [block()](../../../libex2/excu/exlink.h#L189-L195), `unblock()`, and `blocked()` to block calls while maintaining a connection to the name Gate. Qt's `blockSignals()`.

- `block()` returns the previous state. Overlapping and blocking can restore the original state.
- The blockage remains after disconnecting and reconnecting. This is to ensure that the intention of the block does not go to another connection operation.
- `linked()` is `true` even during clogging.
- `invoke()` is the first to check for blockages.

### 2.6. Two things are clear in the transition to ExHost

About 40 of `ExHost` callback’s callers were lambdas that captured mostly local variables. I did two things before switching.

| Decisions | Not adopted | Not Adopted |
| --- | --- | --- |
| How to connect to Lambda | Add `link(life, lambda)` to the gate. When the receiver's life is over, the connection is disconnected. | Allow member functions only. Each call will have a receiver structure with `lifetime()`, with the largest amount of change and code. |
| How to get results | Writes to the output field of the argument structure. Same way with `ExIoPacket`. | `invoke()` returns the callback's `uint32` and passes it to the same flag as `Ex_Consume`. Meaning hides in the flag. |

When I explained my options, I said I would also have a `link(lambda)` that connects without a lifetime, but I didn't implement it. Since the previous `editwin.cpp` problem was a registered lambda with no lifetime, the lambda connection must have a lifetime.

The conversion results are as follows.

- `onKey`, `onButton`, `onPointerDown`, `onCloseRequest`, `onFrame` and `onResize` became `ExGateOf<ExHost, 인자 구조체>`.
- The key is [ExHostKey](../../../libex2/exux/exhost.h#L42)'s `consumed`, and the close request is given as [ExHostClose](../../../libex2/exux/exhost.h#L55)'s `allow` (default `true`). The return value of the unused `onButton` has been removed.
- `ExHost`, `ExProjectView`, extkbldr, `lifetime()` added to `EditorView`. `EditorView::shutdown()` ends its life at first, eliminating the need for code to erase the gate one by one.
- The lookup function `textTarget` asking for values is not an event, so I left it as `std::function`.
- The `host.onResize = ...` format is no longer compiled. `_main.cpp` for previously created projects must also be changed to a new format.

### 2.7. Lambda Connection Review and Complement

The first implementation contained lambda in `std::function` and kept that object as a shared pointer. We fixed three problems in the review.

| Problem | Reproduction | Complement |
| --- | --- | --- |
| Lambda returns `bool` after the first call. | Since `Ex_Remove` is `0x01`, if you use `return true;` as the old `onKey` habit, it will be interpreted as disconnected. After one call, `linked()` was `false`. | Deny `bool` return to `static_assert`, and direct the error message to write the output field. Receive only `void`, integer `Ex_` code, `ExCallbackRet`. |
| Could not connect to lambda which can only be moved. | When you capture `unique_ptr`, you get the error "std::function target must be copy-constructible". | Instead of `std::function`, put a storage object [Hold](../../../libex2/excu/exlink.h#L222-L236) with virtual `call()`. The storage object was then managed as a shared pointer. |
| If you pass `ExLife`, you get a "no matching function" error. | Connection function received only `ExWeakLife`. | `ExWeakLife` added `ExLife` to [Implicit constructor](../../../libex2/excu/exlink.h#L45). It also applies to member function connections. |

We have a little fix together. The `ExCallback` direct pass wrapped without type checking is rejected, and the board function pointer maintains the current callback without connecting. The call goes through `std::invoke`, so the regular function is also connected.

Automatic conversion causes all functions receiving `ExWeakLife` to receive `ExLife` as well. There were no obscure calls in the existing code, and we decided to keep the automatic conversion because it was simpler than changing constructor to `explicit` and increasing the overload. Conversions can assign states like `weak()`, so they should be done in the owner's thread.

### 2.8. Reduce gate size

After the introduction of the storage object, the gate was 80 B, bringing together the `ExCallback` (32 B) for member functions and the shared pointer (16 B) for lambda. Since only one of the two is connected to one gate, we put the two into one common body and marked the type as 1 byte.

| Not Reviewed | Size | Judgment |
| --- | --- | --- |
| Show commons and types | 64 B | Adopted. The allocation and call path of the member function connection remains the same. |
| `std::variant` | 72 B | 8 B is reduced due to index and alignment. |
| Wrap member functions with storage objects | 48 B | For each member function connection, one allocation is increased and a call to the storage object is created and is not selected. |

- When you empty the lambda of the **Payment Terms:** common body, you first remove it and leave the gate blank, then it disappears at the end of the function. When the capture of lambda is destroyed, the gate is in a consistent state, even if it is re-unlocked or connected.
- The **X11 Macro:** type was initially named `None` and then crashed into the X11's `None` macro, and the X11 build failed. I switched to `Empty`, `Member` and `Object`.
- We added a test that connects the **Verification:** member function to the lambda, and a test to see if breaking the gate that connects the lambda will also kill lambda. There was no error in running the test 1,000 times if lambda connected another callback and lambda destroyed its own gate with AddressSanitizer and UndefinedBehaviorSanitizer.

The six gates of the `ExHost` range from 480 B to 384 B.

### 2.9. Non-atomic reference count

`invoke()` takes one more reference to the storage object so that lambda can stay alive until it returns when it connects another callback during execution. When we were managing it with shared pointers, this increase was atomic computation. libstdc++ omits atomic operations while there is only one thread in the process, but if any other thread occurs, it uses atomic operations. The EXTK app often uses watch thread together, so the actual app will cost you an atomic operation.

- **Structure:** [Thunk](../../../libex2/excu/exlink.h#L89-L96) has a regular integer count `refs`, which increases when the handle [Ref](../../../libex2/excu/exlink.h#L101-L120) inside the gate is copied and decreases when it is destroyed, and deletes when it becomes 0. The gate is only used in one thread, so no atomic computation is required.
- **Ownership:** `linkFunction()` takes ownership of the storage object and deletes it even if the connection fails after its lifetime has ended. Assign a connection node so that the exception does not leak to me, I wrap it in `Ref` as soon as I enter the function.
- The control block of the **Size:** shared pointer has been removed, and the storage object of the lambda that captured one reference has been reduced from 32 B to 24 B. The size of the gate is set by `ExCallback`, so it remains 64 B.
- **Effect:** After another thread, if you only compare the part of the call, the shared pointer method was 23 to 32 ns, and the normal count was 3 to 4 ns. When there was only one thread, they were both inside and outside 4 ns. We haven't measured the previous gate as it was, but from this difference, we estimate that the app with watch thread has received more than 20 ns of lambda calls at a time.
- If the **Verification:** connection fails, we have added a test to verify that lambda is gone and that the current connection is maintained. We passed the AddressSanitizer test, `-fno-rtti` build, and MinGW crosscompilation in the previous section again.

### 2.10. ExTimer Internal Cleanup

`ExTimer` had a callback (`ExCallback`), a receiver lifetime connection (`ExLink::Binding`), and a function that stopped timer at the end of its life. We re-implemented what the gate was doing, and we turned this into a gate. Because of the differences seen in [Section 2.2](#22-investigate-where-to-replace), the gate could not be used as it should, and we added three more to the gate:

| Timer's Request | Added to the gate |
| --- | --- |
| There are 24 `init()` calls that connect without a lifetime. | `linkUnbound()` does not associate callbacks without lifetime. The caller is responsible for keeping the receiver alive. |
| In timer, `Ex_Remove` is not "disconnected" but "not repeated", and `Ex_Break` and `Ex_Halt` should also be interpreted. | `dispatch()` returns the result of callback and does not interpret `Ex_Remove`. `invoke()` calls `dispatch()` and then processes `Ex_Remove`, and the compiler spreads `dispatch()` in-line, so that the call does not increase. |
| If the receiver expires, the timer must immediately exit the watch. Check the existing test. | `linkWithDrop()` calls the function given by the owner instead of unpacking the gate at the end of its life. `ExTimer::drop()` stops timer with `fini()` and unlocks the gate. |

- **Public API:** three functions are private and write only `ExTimer` friends. `ExLink` already has `ExTimer` as a friend. The gate's public API remains the same.
- Connections without **Confirm connection change:** lifetime do not have a connection node, so you cannot hide the connection from the node address within callback. Each time the target changes, we change it to `serial`, and then we enter the remaining alignment space, and the gate remains 64 B. `linked()` also determines the type of target instead of the node.
- **What's left:** left `Invocation` to find out if `stop()` or `start()` were in the callback. Because the gate guard only informs you of the disappearance.
- **Cost:** `ExTimer` increased from x86-64 to 16 B from 136 B to 152 B. This is because callback 32 B and connection 16 B have been changed to gate 64 B. `init()` is still not allocated without lifetime, and `initBound()` allocates two as before.
- The protected member `callback` from the **Compatibility:** derived class is missing. There is no code to use this member in the repository.
- The **Verification:** timer test passes. We added a test to check if callback returns `Ex_Remove`, whether it is called again in the next `start()`, or if the timer `initBound()` does not work with the expired receiver. We also found that this test fails if timer intentionally changes the gate to `Ex_Remove`.

---
## 3. Current architecture

### 3.1. ExGate and ExGateOf

| Layers | Taking Charge |
| --- | --- |
| `ExLife`, `ExWeakLife` | Life of receiver. When the lifetime is over, all connections tied to that lifetime are unlinked. |
| `ExGate` | Callback Stores and calls connections, Guard lists, and blocked states with one. This is the repository where type was deleted. |
| `ExGateOf<S, C>` | When connecting, examine the type and wrap lambda with a storage object. There are no data members. |
| `ExHost`, `ExIoHandle`, `ExStream`, etc. Transmitter | Call `invoke()` to create an argument structure with the gate as a member. |

**Who disconnects a gate depends on the registration method.**

| Registration | Lifetime and disconnection |
| --- | --- |
| [`ExIoHandle::link()`](../../../libex2/excu/exstream.h#L93-L116) and [`ExStream::linkFramer()`](../../../libex2/excu/exstream.h#L327-L353) | `ExLink` tracks the receiver’s lifetime. The connection closes when that lifetime ends. |
| `linkDirect()` and `linkFramerDirect()` | These calls copy only the member-function binding and allocate no connection node. The owner keeps the receiver alive through the last call and invokes `unlinkReceiver()` or `unlinkFramer()` before releasing it. |
| [`ExTimer::init()` and `initBound()`](../../../libex2/excu/extimer.h) | The caller manages lifetime with `init()`. With `initBound()`, expiration of the receiver cancels the schedule and disconnects the callback. In both cases, `Ex_Remove` stops automatic repetition and leaves the callback available for a new schedule. |

For a member function that expects a pointer to a base class of `S`, [`ExGateOf<S, C>`](../../../libex2/excu/exlink.h#L245-L256) first recovers `S*` and then converts it to the base pointer. With multiple inheritance, this conversion can adjust the address. The [connection test](../../../libex2/exux/tests/connection.cpp#L1021-L1038) covers a second base class.
| `ExTimer` | Call `dispatch()` with the gate as a member and interpret the result as timer. |

```cpp
// Bind the connection to the receiver's lifetime and return the result in an output field.
host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) {
    e->consumed = view.key(e->key);
});
```

### 3.2. Storage and invocation paths

Currently, [Common](../../../libex2/excu/exlink.h) in `ExGate` stores one of the function's call information, a reference to the capture of `ExCallback`, and a `Ref` of the lambda storage object. Specify the value and type to store when connecting. The order of [invoke()](../../../libex2/excu/exlink.cpp#L180-L209) is as follows.

1. Saves an increment of `serial` each time the connection changes prior to the call.
2. `dispatch()` returns `true` if the gate is blocked or has no callback. If there is a target to call, create `Guard` on the stack.
3. The lambda storage object copies `Ref` and keeps it until the end of the call. The borrowed capture is called as the original `ExCallback`, and the regular and member functions use the stored call information.
4. If the Guard records the disappearance of the gate, it returns `false`. No more access to the sender.
5. If the result is `Ex_Remove` and `serial` is still there, unlink it. If callback has a new connection, it will not touch the new one. `dispatch()` returns the result without this step.

### 3.3. Return value and output field

The result of the gate is used only with a connection control flag, such as `Ex_Remove`. The meaningful result returned to the sender is received as a field in the argument structure. The stream's framer is the same way that `ExIoPacket` fills `skip` and `length`. This ensures that the call path remains one, with no change in the result type for each gate, and the meaning is expressed by names such as `consumed` or `allow`. The reason for refusing to return `bool` is to ensure that the result and connection control flags do not mix.

### 3.4. Lifetime and reentrancy

- Lambda should be tied to the lifetime of the captured object. A mistake that captures `[this]` and binds to the life of other objects cannot be prevented by the compiler.
- At the end of its life, the gate immediately destroys lambda. If the connection resolves during a call, it will expire at the end of the call.
- It is safe to block, reconnect, or destroy the sender in callback. [Connection test](../../../libex2/exux/tests/connection.cpp#L894-L1043) and [Input test](../../../libex2/exux/tests/input.cpp#L40) inspect each.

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
| `ExBasic::on()` | There are a lot of capturing lambdas that haven't changed. The degree to which you add an overload that binds to the lifetime is worth a review. |
| Build without exception | The `exassert2()`'s `throw`, which blocked the `-fno-exceptions` build at the time of measurement, has since been removed. |
| Real Device Measurement | This is the x86-64 host value. The cost of atomic operations varies greatly from CPU to CPU, so you need to re-measure the size, allocation, and call times on your ARM device. |
