# Designing and adding the ExStream communication layer

[한국어](../15_ExStream_Design.md)

[Development notes](README.md) · [ExStream API](../../refdoc/en/api/ExStream.md) · [ExIoHandle API](../../refdoc/en/api/ExIoHandle.md) · [ExIoOverlap API](../../refdoc/en/api/ExIoOverlap.md) · [Next · ExGate design](16_ExGate_Design.md) · [Note 22 · Integrated design](22_Integrated_Design.md)

2026-12-24 · Tested on an x86-64 Linux host with uncommitted changes on top of `0767241` on `dev-test`.

> **Current API** · This note describes the implementation and constraints as each feature was added. Today [prepareBuffers()](../../refdoc/en/api/ExStream.md#preparebuffers) lets you set the capacities of the input and output ring buffers or provide your own arrays. See the [ExStream API](../../refdoc/en/api/ExStream.md) for call signatures and error handling.
>
> `setWaitTimeout()` monitors transport inactivity. `setExpireTime()` sets a separate expiration interval. The app calls `refresh()` to restart the interval only after validating input. Without a call to `refresh()`, the `Expired` event repeats even while the stream sends or receives data. Set the interval to zero to disable this check. On Windows, socket notifications follow the enabled I/O directions. Reading from a full input ring frees space and allows reception to resume.

> [exstream.h](../../../libex2/excu/exstream.h) defines the timeout error `EX_TIMEDOUT`. [exstream.cpp](../../../libex2/excu/exstream.cpp) maps `ERROR_SEM_TIMEOUT` and `WSAETIMEDOUT` to this value. The `ExIoEvent::Expired` event reports the end of the validity interval set by the app.

This note traces the addition of `ExStream`, `ExSocket`, `ExSerial`, and `ExIoOverlap` to libex2. After the initial Linux implementation we standardized the names and common interface and added a fixed-size ring buffer and a framer. That same day we completed the Windows implementation, added data loss notifications, reentrancy guards, and idle timers, and separated the Overlapped engine. The single-receiver design led to [ExGate](16_ExGate_Design.md).

**Original design conclusions** — The communication layer uses the existing `ExWatch` and lifetime tracking facilities (`ExLife` and `ExLink`). Opening a stream for the first time allocates a 64 KiB ring buffer. The OS writes input directly into that buffer and a framer callback identifies packet boundaries. `Dropped` reports discarded data. An idle timer records a new deadline only when a transfer takes place. Windows code is guarded by `#ifdef WIN32`. Keeping the overlapped state machine separate from OS calls lets us test it on Linux with a simulated port.

---
## Contents

- [1. Design goals](#1-design-goals)
    - [1.1. Telecommunication Layer Review](#11-telecommunication-layer-review)
    - [1.2. Embedded performance standards](#12-embedded-performance-standards)
- [2. Implementation history](#2-implementation-history)
    - [2.1. First implementation: ExStream and ExSocket](#21-first-implementation-exstream-and-exsocket)
    - [2.2. Naming and type changes](#22-naming-and-type-changes)
    - [2.3. ExSerial isolation and ExStream common interface](#23-exserial-isolation-and-exstream-common-interface)
    - [2.4. Fixed ring buffer and framer](#24-fixed-ring-buffer-and-framer)
    - [2.5. Windows implementations and replaceable procedures](#25-windows-implementations-and-replaceable-procedures)
    - [2.6. Data loss notification and framer reentry protection](#26-data-loss-notification-and-framer-reentry-protection)
    - [2.7. An idle timer based on data transfers](#27-an-idle-timer-based-on-data-transfers)
    - [2.8. Overlapped engine separation](#28-overlapped-engine-separation)
- [3. Current architecture](#3-current-architecture)
    - [3.1. Storage and output limits](#31-storage-and-output-limits)
    - [3.2. Resuming reads and checking lifetimes after callbacks](#32-resuming-reads-and-checking-lifetimes-after-callbacks)
- [4. Remaining work](#4-remaining-work)

---
## 1. Design goals

### 1.1. Telecommunication Layer Review

We have reviewed how to combine network and other communication functions into the `ExBind` family. We decided to take advantage of the existing `ExWatch` and life management features, but first set the name and thread specific responsibilities.

- **Naming** — To avoid a conflict with the socket API’s `bind(2)`, we chose `ExStream` and `ExSocket` over `ExBind`. For the same reason, we kept `exlink.h` as the filename for the lifetime management class `ExLink`.
- **Existing facilities** — The toolkit already provided I/O readiness notifications (`ExWatch::ioAdd()`), `ExWatch` for running a dedicated thread, `ExPostMessage()` for posting to the GUI thread with a lifetime token, `ExTimer` for timeouts, and `ExLink` for subscribing and unsubscribing.
- **Design issues** — We had to account for thread boundaries, Linux readiness versus Windows overlapped completion, the 64-handle limit of `WaitForMultipleObjects`, write buffer limits, backpressure, and blocking calls to `getaddrinfo`.
- **Layering** — `ExIoHandle` owns the file descriptor and ties watch registration to its lifetime. `ExStream` provides a common byte stream interface. A higher layer identifies message boundaries. For devices such as i.MX, the design prioritized serial communication and IPC ahead of TCP.
- **External libraries** — We ruled out asio and libuv because integrating their event loops with `ExWatch` would have been costly.

### 1.2. Embedded performance standards

| Criteria | Application Results |
| --- | --- |
| Allocate on open | The stream receives input in a 64 KiB ring buffer allocated once on first open. The original implementation grew the buffer for each datagram. |
| Reduce copying on the data path | `tmemfifo::tail_span()` exposes a free span of the ring buffer so the OS can write directly into it. |
| Reduce the cost per event | Each transfer only updates the idle timer’s deadline. The stream avoids reinserting the timer into the list and locking the watch on every event. |
| Bound memory use | The stream stops reading when input reaches the limit and rejects writes that would exceed the output limit with `ENOBUFS`. |
| Use a single thread without locks | Each handle belongs to one watch. Only that watch’s thread may open, write to, close, or destroy the handle. |
| Check types only at connection time | [ExIoHandle::link()](../../../libex2/excu/exstream.h#L96) and `linkFramer()` store type-erased callbacks and check the first callback argument with `static_assert` when connecting. This approach led to [limited type checking in ExGate](16_ExGate_Design.md#11-weak-type-inspection). |

---
## 2. Implementation history

| Step | Decisions and changes |
| --- | --- |
| First implementation | We implemented `ExStream` and its related types (`ExIoHandle` and `ExSerial`) and `ExSocket` and its related types (`ExSockAddr`, `ExServer`, and `ExDatagram`) on Linux. |
| Naming changes | `ExOsFd` → `ExIoFd`, `ExLifetime` → `ExLife`, and `ExWeakLifetime` → `ExWeakLife`. |
| Common interface | We moved `ExSerial` to `exserial.h` and made `ExDatagram` inherit from `ExStream` as well. One receiver can now handle all three classes. |
| Buffer and framer | We switched to a fixed input ring buffer and let the framer callback determine packet boundaries. |
| Windows | Under `#ifdef WIN32`, we implemented overlapped I/O and `WSAEventSelect` and made the I/O and idle handlers replaceable. |
| Error handling | We added `Dropped` notifications for discarded data, blocked reads inside the framer, and added `ExIoFifo` as a reference implementation. |
| Idle timer | We based the timeout on actual transfers and deferred timer restarts. |
| Separate the engine | We moved the Windows overlapped I/O state machine into `ExIoOverlap` and tested it on Linux with a mock port. |

### 2.1. First implementation: ExStream and ExSocket

We added [exstream.h](../../../libex2/excu/exstream.h) and [exsocket.h](../../../libex2/excu/exsocket.h) to libex2. A single receiver connects with `link()` and receives [ExIoEvent](../../../libex2/excu/exstream.h#L28) notifications for `Opened`, `Readable`, `Drained`, `Closed`, and `Failed`.

- **Design rules** — Each handle belongs to one watch. Only that watch’s thread may open, write to, close, or destroy the handle. Only operations that complete later generate events. Calls that fail immediately report the error with `false` and `getError()`. The receiver can safely delete the handle inside the callback.
- **Backpressure** — The stream stops reading when input reaches the limit and rejects writes that would exceed the output limit with `ENOBUFS`. `flushAndClose()` sends any remaining output before closing the stream.
- **Sockets** — `ExSockAddr::parse()` accepts only numeric addresses. A comment warns that `resolve()` blocks. The implementation uses `send(MSG_NOSIGNAL)` to suppress SIGPIPE and rejects connections the receiver leaves pending, since they would repeatedly wake the watch.
- **Issues caught by tests** — The initial registration set the event mask to 0. On a tty with `VMIN=0`, a nonblocking read could return 0, which the code misinterpreted as EOF. We fixed both problems.
- **Loose type checking** — `link()` checked only whether the first callback argument pointed to a type derived from `ExIoHandle`. The compiler even accepted an `ExServer` connected to a method that took `ExStream*`. We made this mistake while writing a test, which prompted stricter type checks when connecting callbacks in `ExGateOf`.

### 2.2. Naming and type changes

| Change | Rationale |
| --- | --- |
| `ExOsFd` → `ExIoFd`, `ExIoFdNone` added | The API that receives this type is `ioAdd()`, `ioMod()`, `ioDel()` and `ExIoHandle`, so the I/O family name is correct. The value "No Handle" (Linux `-1`, Windows `nullptr`) was defined only once in [excompat.h](../../../libex2/excu/excompat.h#L42-L49). |
| `ExIoHandle` does not inherit from `ExIoFd` but is a member of it. | `ExIoFd` is not owned and `ExIoHandle` owns and closes fd. If you inherit, fd will exit with slicing, and the handle will unregister without knowing it. |
| It does not have an implicit `operator ExIoFd()`. | `::close(stream)`, `watch->ioDel(stream)`, and `if (stream)` are compiled to break the immutable conditions of watch enrollment and closure. Remove explicitly with `getHandle()`. |
| `ExLifetime` → `ExLife`, `ExWeakLifetime` → `ExWeakLife` | Weak names were written 53 times in the public API parameter. Like `shared_ptr`/`weak_ptr`, it was prefixed with the same root. `Lifespan` does not take the length of a period. |

### 2.3. ExSerial isolation and ExStream common interface

We moved `ExSerial` to [exserial.h](../../../libex2/excu/exserial.h) and left `exstream.h` with `ExIoHandle`, `ExIoEvent` and `ExStream`. `ExDatagram` also inherits `ExStream`, allowing `ExSerial`, `ExSocket`, and `ExDatagram` to be processed with a single receiver that receives `ExStream*`.

A review exposed two issues with datagrams. The input limit counted only bytes, so 10,000 empty datagrams could accumulate in the buffer. Even single-byte datagrams took about 9 MB at a 64 KiB payload limit because each record included an address and a deque entry. The implementation also zeroed 64 KiB for every datagram received. The fixed ring buffer in the next section solved both problems.

### 2.4. Fixed ring buffer and framer

- **Input buffer** — The stream allocates a fixed `tmemfifo<uint8, 64 KiB>` ring buffer once on first open. We removed the record deque and sender queue. With `tail_span()` and `commit()`, the OS can write directly into a free span of the ring buffer.
- **Framer** — The callback registered with [linkFramer()](../../../libex2/excu/exstream.h#L333) checks `available` in [ExIoPacket](../../../libex2/excu/exstream.h#L46) and inspects the buffer with `peek()`. It sets `skip` to the number of leading noise bytes to discard and `length` to the packet size. A `length` of 0 requests more input. Each complete packet generates a `Readable` event. Reads inside its handler stop at the end of that packet.
- **Datagrams** — The stream immediately splits each incoming datagram into packets, delivers them, and discards any remainder. No data stays in the buffer between events. Without a framer, it discards the input and reports an `exassert` diagnostic.
- **Single receiver** — We introduced `ExIoHandle::Slot` so the receiver and framer could share lifetime checks and `Ex_Remove` handling. This design evolved into [ExSlot and ExGate](16_ExGate_Design.md#21-exiohandle-to-exslot).

The main design concern at the time was the Windows backend. `readSome()` and `writeSome()` use readiness notifications, whereas Windows serial ports and pipes typically report completion of submitted operations. The review also flagged the cost of rescanning the entire buffer on every input and the lack of notifications for errors that leave the stream open.

### 2.5. Windows implementations and replaceable procedures

We separated the Windows-only code into `#ifdef WIN32` to support Windows as well, while maintaining Linux's behavior.

- **Files, pipes, and serial ports** — Overlapped I/O allows one read and one write in flight, each with a 16 KiB staging buffer. `ExSerial` configures DCB and COMMTIMEOUTS.
- **Sockets** — The Windows backend maps network events from `WSAEventSelect` to EPOLL bits so they follow the same path as on Linux. It translates Winsock errors to errno values.
- **Replaceable handlers** — A derived class can change its I/O handler with [setIoProc()](../../../libex2/excu/exstream.h#L148) and its idle handler with [setWaitProc()](../../../libex2/excu/exstream.h#L153) at any time without overriding the virtual `onIo()` function. `ExStream` provides `onReady()` for readiness notifications and `onOverlapped()` for completions. Derived handlers can call these functions to reuse the buffering logic.
- **Idle timer** — If no event arrives within the interval set by [setWaitTimeout()](../../../libex2/excu/exstream.h#L123), the idle handler sends `ExIoEvent::Timeout`.
- **ExSlot** — We renamed `ExIoHandle::Slot` to `ExSlot` and moved it to `exlink.h`.

### 2.6. Data loss notification and framer reentry protection

There were three risks in the review after Windows implementation. A quiet loss that the receiver does not know of, a Windows code that accounts for about half of the `exstream.cpp` 1,171 line, and a Windows path that has not been executed. First, correct the loss and reentry.

| Change | Description |
| --- | --- |
| `ExIoEvent::Dropped` | When the stream discards data, `size` reports the byte count and `error` reports the cause. Oversized packets produce `EMSGSIZE`, unframed bytes at the end of a datagram produce `EBADMSG`, and datagrams without a framer produce `ENOMSG`. For a queued datagram that the OS rejects, the error is the OS errno value. |
| Framer reentrancy | Inside the framer, `read()`, `readAll()`, and `skip()` consume no bytes and set `EBUSY`. The stream defers `close()` until the framer returns. Previously, `read()` inside the framer consumed bytes and invalidated the subsequent `skip` calculation. |
| [ExIoFifo](../../../libex2/excu/exstream.h#L530) | We added it just after `ExStream` for hands-on use and code reference. Use `/tmp/<name>` FIFO for Linux and `\\.\pipe\<name>` named pipes for Windows. This is an example of a derived stream that uses its own procedure while opening the handle directly to the `begin()` and waiting for a connection. |

### 2.7. An idle timer based on data transfers

The original idle timer restarted on every watch event. On Windows, even a wakeup triggered by the stream itself restarted the countdown. On Linux, `EPOLLOUT` alone had the same effect. Each call to `ExTimer::start()` also locked the watch and removed and reinserted the timer in the list, costing O(log n) per event for high-speed serial or UDP traffic.

- **Activity** — Only OS reads and writes that transfer data, completed connections, incoming server connections, and successful `sendTo()` calls count as activity. Even if the peer keeps sending data, the stream reports `Timeout` if the receiver leaves the input buffer full.
- **Deferred restart** — On each transfer, [touch()](../../../libex2/excu/exstream.h#L161) records only the deadline. This costs one clock read when the timeout is enabled and nothing when it is disabled. If the timer fires early, it waits for the remaining interval. Once the deadline passes, it schedules the next interval before invoking the idle handler, so the handler can safely destroy the stream.
- **Verification** — The test counted timer firings over 330 ms of idle time with a 30 ms interval. Each of the 5 runs produced the expected 11 calls. The test accepts 3–12 calls.

### 2.8. Overlapped engine separation

The Windows code was embedded in `ExStream` and could not be tested on Linux. We extracted the overlapped I/O state machine into [exoverlap.h](../../../libex2/excu/exoverlap.h).

- **[ExIoOverlap](../../../libex2/excu/exoverlap.h#L24)** tracks staging buffers, offsets, data left after short writes, retries after 0-byte reads, and pending cancellation. It uses no OS objects, so it compiles on every platform.
- **Port Interface:** Defines startup, completion confirmation, results, cancellation, event settings and resets, and waits. The implementation for Windows is [ExIoOverlapWin32](../../../libex2/excu/exoverlap.h#L116), and Linux test uses a fake port.
- **Missed wakeup** — When the app called `write()` outside a callback, `WriteFile` reset the shared event just after the engine collected a completed read. The watch never woke up. The engine now remembers the result and signals the event again when it starts the next operation. Reverting the fix caused the [overlapped I/O test](../../../libex2/exux/tests/overlap.cpp) to fail.
- **tmemfifo cleanup** — We added per-function comments and an `is_trivially_copyable` check to the ring buffer. For speed, single-element `push` and `pull` operations use assertions only. The documentation makes callers responsible for checking the buffer state.

---
## 3. Current architecture

| Layer | Responsibility | Extension point |
| --- | --- | --- |
| [ExIoHandle](../../../libex2/excu/exstream.h#L72) | Watch registration, idle timer, and receiver gate | `setIoProc()`, `setWaitProc()`, and `touch()` |
| [ExStream](../../../libex2/excu/exstream.h#L256) | Input ring buffer, output queue, framer, and `Dropped` notifications | Handlers that call `onReady()` and `onOverlapped()`, or overrides of `readSome()` and `writeSome()` |
| `ExSerial`, `ExSocket`, `ExDatagram`, `ExIoFifo` | Open and configure devices, sockets, and pipes | Derive from `ExStream`. `ExServer` derives directly from `ExIoHandle`. |
| `ExIoOverlap`, `ExIoOverlapWin32` | Windows completion state machine and OS calls | Substitute a test port. |

The receiver and framer were initially `ExIoHandle::Slot`, then `ExSlot`, and now [ExGate](16_ExGate_Design.md).

### 3.1. Storage and output limits

Both `libec2` and `libex2` build the [same stream implementation](../../../libex2/excu/exstream.cpp). Call [`prepareBuffers()`](../../../libex2/excu/exstream.h#L360-L370) on an idle stream with no unread input. Passing capacities allocates storage in the stream. Passing `Buffers` borrows the caller’s arrays. Borrowed storage survives closing and reopening and must remain valid until replacement or destruction. Failed preparation preserves the previous buffers and counters.

| Situation | Behavior |
| --- | --- |
| Output backlog | If a write exceeds the configured queue limit, [`write()`](../../../libex2/excu/exstream.cpp#L853-L914) returns `false`, sets `ENOBUFS`, and increments `outputOverflows()`. `peakPending()` counts peak queued bytes, and `peakRecords()` counts peak queued datagrams. |
| Work per flush | Each [output pass](../../../libex2/excu/exstream.cpp#L1060-L1135) allows up to 64 KiB and 64 write attempts. A datagram that exceeds the remaining byte budget waits for the next pass. |
| UDP destination change | [`ExDatagram`](../../../libex2/excu/exsocket.h#L94-L130) saves the length and destination at enqueue time. `setPeer()` affects subsequent `write()` calls. `sendTo()` bypasses the queue. Check `pendingRecords()` because even a zero-length datagram occupies a slot. |

### 3.2. Resuming reads and checking lifetimes after callbacks

When read or write interest changes, the [Windows socket path](../../../libex2/excu/exstream.cpp#L263-L298) updates `WSAEventSelect` and rechecks the enabled directions. The [overlapped path](../../../libex2/excu/exstream.cpp#L1235-L1250) for files, pipes, and serial ports stops issuing reads when the input ring fills. It signals the event to resume reading even when a later `read()` or `skip()` frees space.

After a callback, [`ExIoHandle::emit()`](../../../libex2/excu/exstream.cpp#L337-L341) checks that the gate survived and the handle’s registration number still matches. If the callback closes and reopens the stream with the same descriptor number, the old EOF cannot close the new connection. When a callback throws during [packet delivery](../../../libex2/excu/exstream.cpp#L1148-L1221), cleanup applies the framer’s deferred close or discards the unread part of the current packet only if the stream survived.

The [fixed-buffer tests](../../../appdemo/tests/stream_fixed.cpp) check per-datagram destinations and output limits. The [stream tests](../../../libex2/exux/tests/stream.cpp#L171-L245) cover descriptor reuse and callback exceptions.

---
## 4. Remaining work

| Tasks | Description |
| --- | --- |
| Built-in framer | Lines, length prefixes, `0x02` and `0x03` start and end markers, and SLIP framer are left as candidates because they will repeat the same code for each user. The cost of rescanning the buffer from the beginning for each input by the framer is still the same. |
| Stream Features | `shutdownWrite()` (half-close), `pauseInput()`/`resumeInput()`, read span without copy is a candidate. |
| Datagram input | `setPeer()` leaves input unfiltered. To accept packets from a specific sender, check the address with `getSender()`. |
| Higher-level features | Apps use a [shared protocol](../../../appcore/src/protocol.h) to match requests and responses. Automatic reconnection, asynchronous name resolution, and cross-thread writes remain candidates for the stream layer. |
| Tests on Windows hardware | At the time, testing of the Windows code stopped at cross-compilation with MinGW. On Windows, check whether registering `WSAEventSelect` again produces level-triggered behavior. Also check named pipes in `ExIoFifo` and the handle limit per watch. The [current implementation](../../refdoc/en/api/ExWatch.md#init) provides up to 64 slots in the core and up to 63 on a watch that allows modal loops. Both reserve one slot for wakeups. Consider an IOCP backend for larger numbers of streams. |
