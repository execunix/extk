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
    - [2.2. Name and type theorem](#22-name-and-type-theorem)
    - [2.3. ExSerial isolation and ExStream common interface](#23-exserial-isolation-and-exstream-common-interface)
    - [2.4. Fixed ring buffer and framer](#24-fixed-ring-buffer-and-framer)
    - [2.5. Windows implementations and replaceable procedures](#25-windows-implementations-and-replaceable-procedures)
    - [2.6. Data loss notification and framer reentry protection](#26-data-loss-notification-and-framer-reentry-protection)
    - [2.7. Transmission standard standby timer](#27-transmission-standard-standby-timer)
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
- **Current Base:** I/O ready notification (`ExWatch::ioAdd()`), `ExWatch` that can be written as a dedicated thread, `ExPostMessage()` that can be sent to GUI thread, `ExTimer` for time limit, and `ExLink` for subscription and release.
- **Issue:** thread boundary, Linux readiness and Windows overlapped difference, `WaitForMultipleObjects`'s 64 limit, write buffer's upper limit, reverse pressure, and blocking function `getaddrinfo`.
- **Layering** — `ExIoHandle` owns the file descriptor and ties watch registration to its lifetime. `ExStream` provides a common byte stream interface. A higher layer identifies message boundaries. For devices such as i.MX, the design prioritized serial communication and IPC ahead of TCP.
- **External library:** asio or libuv took its own event loop and did not spend much money to merge it with `ExWatch`.

### 1.2. Embedded performance standards

| Criteria | Application Results |
| --- | --- |
| Heaps are used only when open. | The input is received by the 64 KiB ring buffer that was assigned once the first ten. We changed the first implementation to increase buffers for each datagram. |
| Decrease the copy of the data path. | `tmemfifo::tail_span()` passes an empty section of the ring buffer to the OS and receives it directly. |
| Reduce the cost of each event. | The wait timer records only the deadline when sending, and does not reinsert the timer list and watch locks per event. |
| Leave a memory limit. | When the input reaches the limit, it stops reading, and when the output exceeds the limit, `ENOBUFS` is rejected. |
| I use it in a thread. | One handle belongs to one watch and opens, writes, closes, and extinguishes only the thread of that watch. |
| Type tests are only done when connected. | [ExIoHandle::link()](../../../libex2/excu/exstream.h#L96) and `linkFramer()` store callbacks that have erased the type, and check the first argument of callback with `static_assert` when connecting. This method was followed by [ExGate, Weak Type Inspection](16_ExGate_Design.md#11-weak-type-inspection). |

---
## 2. Implementation history

| Step | Decisions and changes |
| --- | --- |
| First implementation | We implemented `ExStream` and its related types (`ExIoHandle` and `ExSerial`) and `ExSocket` and its related types (`ExSockAddr`, `ExServer`, and `ExDatagram`) on Linux. |
| Sort by Name | `ExOsFd` → `ExIoFd`, `ExLifetime` → `ExLife`, `ExWeakLifetime` → `ExWeakLife`. |
| Common Interface | We moved `ExSerial` to `exserial.h`, and `ExDatagram` also inherited `ExStream`, so that one receiver would receive all three classes. |
| Buffer and Framer | We changed the input to a fixed ring buffer and fixed the packet boundary with framer callback. |
| Windows | `#ifdef WIN32` enables I/O and `WSAEventSelect` to be overlapped and I/O/Standby procedures to be replaced. |
| Defense | We've announced the discarded data as `Dropped`, blocked the read in the framer, and added reference `ExIoFifo`. |
| Standby timer | Time was counted based on the actual transfer and timer restart was delayed. |
| Engine Separation | I isolated the Windows overlapped state machine to `ExIoOverlap` and tested it with a fake port on Linux. |

### 2.1. First implementation: ExStream and ExSocket

[exstream.h](../../../libex2/excu/exstream.h) and [exsocket.h](../../../libex2/excu/exsocket.h) added to libex2. The receiver connects only one `link()` and receives [ExIoEvent](../../../libex2/excu/exstream.h#L28) with `Opened`, `Readable`, `Drained`, `Closed`, and `Failed`.

- One **Design rules:** handle belongs to one watch and opens, writes, closes, and extinguishes in the thread of that watch. The event is sent only to a later end, and the failed calls are known as `false` and `getError()`. It is safe for the receiver to remove the handle from the callback.
- When the **Back Pressure:** input reaches the limit, it stops reading, and when the output exceeds the limit, `ENOBUFS` is rejected. `flushAndClose()` sends the remaining output and closes it.
- **socket:** `ExSockAddr::parse()` receives only the numeric address, and the blocking `resolve()` is annotated. `send(MSG_NOSIGNAL)` blocks SIGPIPE and rejects connections that are not received by receiver. Because the watch keeps waking up.
- **Problems found in the test:** At the first time registration, the event to be monitored was registered as 0, and non-blocking reading from tty to `VMIN=0` returned 0 and misidentified as EOF. Both are repaired.
- **Loose type checking** — `link()` checked only whether the first callback argument pointed to a type derived from `ExIoHandle`. The compiler even accepted an `ExServer` connected to a method that took `ExStream*`. We made this mistake while writing a test, which prompted stricter type checks when connecting callbacks in `ExGateOf`.

### 2.2. Name and type theorem

| Change | Rationale |
| --- | --- |
| `ExOsFd` → `ExIoFd`, `ExIoFdNone` added | The API that receives this type is `ioAdd()`, `ioMod()`, `ioDel()` and `ExIoHandle`, so the I/O family name is correct. The value "No Handle" (Linux `-1`, Windows `nullptr`) was defined only once in [excompat.h](../../../libex2/excu/excompat.h#L42-L49). |
| `ExIoHandle` does not inherit from `ExIoFd` but is a member of it. | `ExIoFd` is not owned and `ExIoHandle` owns and closes fd. If you inherit, fd will exit with slicing, and the handle will unregister without knowing it. |
| It does not have an implicit `operator ExIoFd()`. | `::close(stream)`, `watch->ioDel(stream)`, and `if (stream)` are compiled to break the immutable conditions of watch enrollment and closure. Remove explicitly with `getHandle()`. |
| `ExLifetime` → `ExLife`, `ExWeakLifetime` → `ExWeakLife` | Weak names were written 53 times in the public API parameter. Like `shared_ptr`/`weak_ptr`, it was prefixed with the same root. `Lifespan` does not take the length of a period. |

### 2.3. ExSerial isolation and ExStream common interface

We moved `ExSerial` to [exserial.h](../../../libex2/excu/exserial.h) and left `exstream.h` with `ExIoHandle`, `ExIoEvent` and `ExStream`. `ExDatagram` also inherits `ExStream`, allowing `ExSerial`, `ExSocket`, and `ExDatagram` to be processed with a single receiver that receives `ExStream*`.

Reviewing the changes, we found a datagram side issue. All 10,000 empty datagrams were stored in buffers, and each byte datagram contained an address and a deque for each record, and about 9 MB at 64 KiB limit. There was also a cost of filling in 64 KiBs for each datagram. These two problems were solved together with a fixed ring buffer in the following section.

### 2.4. Fixed ring buffer and framer

- Keep **Input buffer:** input in a `tmemfifo<uint8, 64 KiB>` fixed ring buffer and assign it to the stream once the first time it is opened. Removed record deque and sender queue. `tail_span()` and `commit()` let the OS write directly to the empty section of the ring buffer.
- The callback connected to **framer:** [linkFramer()](../../../libex2/excu/exstream.h#L333) looks at [ExIoPacket](../../../libex2/excu/exstream.h#L46)'s `available`, looks at the buffer to `peek()`, then sets the `skip` and the packet length `length` to skip the noise. If `length` is 0, wait for more input. Each completed packet comes with a `Readable`, in which the read only works until the end of the packet.
- When you receive one **Datagram:** datagram, it is immediately sent in packets and discards the remaining data, so there is no data left in the buffer between events. If framer is missing, discard the input and output `exassert`.
- **Single Receiver Structure:** receiver and framer have compiled into `ExIoHandle::Slot` to share life testing and `Ex_Remove` processing. This is the starting point for [ExSlot and ExGate](16_ExGate_Design.md#21-exiohandle-to-exslot).

The biggest risk in the design review at the same time was the Windows back-end model. `readSome()` and `writeSome()` are read when they are ready, and the serial ports and pipes in Windows are the default for requesting and receiving completion. The framer also pointed to the cost of scanning the buffer from scratch for each input and the non-notifying of non-closing errors.

### 2.5. Windows implementations and replaceable procedures

We separated the Windows-only code into `#ifdef WIN32` to support Windows as well, while maintaining Linux's behavior.

- **File/pipe/serial port:** overlapped I/O. Continue reading and writing one by one and leave a 16 KiB staging buffer each. `ExSerial` sets DCB and COMMTIMEOUTS.
- Convert network events in **socket:** `WSAEventSelect` to EPOLL bits and treat them as Linux-like paths. Replace Winsock errors with errno values.
- **Replaceable procedures** — A derived class can replace the I/O procedure with [setIoProc()](../../../libex2/excu/exstream.h#L148) and the wait procedure with [setWaitProc()](../../../libex2/excu/exstream.h#L153) at any time without overriding the virtual function `onIo()`. `ExStream` provides `onReady()` for readiness events and `onOverlapped()` for completion events. Derived classes can call them from their own procedures to reuse the buffering logic.
- **Wait timer** — When no event arrives within the interval set by [setWaitTimeout()](../../../libex2/excu/exstream.h#L123), the wait procedure sends `ExIoEvent::Timeout`.
- **ExSlot:** In this operation, we changed `ExIoHandle::Slot` to `ExSlot` and moved it to `exlink.h`.

### 2.6. Data loss notification and framer reentry protection

There were three risks in the review after Windows implementation. A quiet loss that the receiver does not know of, a Windows code that accounts for about half of the `exstream.cpp` 1,171 line, and a Windows path that has not been executed. First, correct the loss and reentry.

| Change | Description |
| --- | --- |
| `ExIoEvent::Dropped` | When the stream discards the data, it informs `size` with the byte number and `error` with the reason. Longer packets than the limit are `EMSGSIZE`, the rest of the datagrams not split by the framer are `EBADMSG`, the datagram without the framer is `ENOMSG`, and the datagram that is denied is the errno of the OS. |
| Framer Reentry | If you call `read()`, `readAll()`, and `skip()` from within the framer, you leave `EBUSY` without taking anything out. `close()` is processed after the framer returns. Previously, the `read()` in the framer consumed the buffer, which was immediately followed by the `skip` calculation. |
| [ExIoFifo](../../../libex2/excu/exstream.h#L530) | We added it just after `ExStream` for hands-on use and code reference. Use `/tmp/<name>` FIFO for Linux and `\\.\pipe\<name>` named pipes for Windows. This is an example of a derived stream that uses its own procedure while opening the handle directly to the `begin()` and waiting for a connection. |

### 2.7. Transmission standard standby timer

The first wait timer restarts every watch event. So on Windows, the stream could wake up events on its own, and on Linux, the time was counted again with `EPOLLOUT`. The `ExTimer::start()` also holds the watch lock, deletes it from the timer list, and puts it back in, so it costs O(log n) per event for high-speed serials or UDP.

- **Standard:** Now only the data read or written by the OS, the completed connection, the connection to the server, and the `sendTo()` success count as the activity. If the receiver does not empty the buffer full even if the opponent continues to send, it will send `Timeout` as a stop.
- When a **Restart delay:** transfer occurs, the [touch()](../../../libex2/excu/exstream.h#L161) will only record the deadline. There is only one cost to read the clock when timeout is turned on, and there is no cost if it is turned off. When timer wakes up before closing, it will fall asleep again for the remaining time, and when the deadline is over, it will be safe to destroy the stream within it, as it will call the wait procedure after the next cycle.
- **Verification:** Idle for 330 ms at 30 ms and output the number of times I run 5 times, each time I get 11 ideal values. Tests range from 3 to 12.

### 2.8. Overlapped engine separation

Windows code was mixed with `ExStream`, so there was no way to test it on Linux. Overlapped state machine separated by [exoverlap.h](../../../libex2/excu/exoverlap.h).

- **[ExIoOverlap](../../../libex2/excu/exoverlap.h#L24):** State machine containing staging buffer, offset, rest of short write, 0 bytes read retry, and cancel queue. There is no OS object and it compiles on all platforms.
- **Port Interface:** Defines startup, completion confirmation, results, cancellation, event settings and resets, and waits. The implementation for Windows is [ExIoOverlapWin32](../../../libex2/excu/exoverlap.h#L116), and Linux test uses a fake port.
- **Missed wakeup** — When the app called `write()` outside a callback, `WriteFile` reset the shared event just after the engine collected a completed read. The watch never woke up. The engine now remembers the result and signals the event again when it starts the next operation. Reverting the fix caused the [overlapped I/O test](../../../libex2/exux/tests/overlap.cpp) to fail.
- The ring buffer, which we reviewed together with **tmemfifo theorem:**, contained function-specific annotations and `is_trivially_copyable` tests. The single elements `push` and `pull` only assert for performance, and buffer status checks have been documented as the caller's duty.

---
## 3. Current architecture

| Layers | Taking Charge | How to Extend |
| --- | --- | --- |
| [ExIoHandle](../../../libex2/excu/exstream.h#L72) | watch registration, wait timer, receiver gate | `setIoProc()`, `setWaitProc()`, `touch()` |
| [ExStream](../../../libex2/excu/exstream.h#L256) | Round input buffer, output queue, framer, `Dropped` notification | `onReady()`, `onOverlapped()`, `readSome()`, and `writeSome()` |
| `ExSerial`, `ExSocket`, `ExDatagram`, `ExIoFifo` | Open and set by device, socket, pipe | inherit `ExStream`. `ExServer` inherits `ExIoHandle` directly. |
| `ExIoOverlap`, `ExIoOverlapWin32` | Windows complete state machine and OS calls | Test the port. |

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
