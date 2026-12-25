# ExStream API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExStream.md)

Read and write a nonblocking byte stream with bounded input and output buffers, optionally split into packets.

[libex2/exstream.h](../../../../libex2/exstream.h) · [libex2/exstream.cpp](../../../../libex2/exstream.cpp)

[`adopt`](#adopt) · [`open`](#open) · [`write`](#write) · [`linkFramer`](#linkframer) · [`read`](#read) · [`readAll`](#readall) · [`skip`](#skip) · [`peek`](#peek) · [`available`](#available) · [`pending`](#pending) · [`flushAndClose`](#flushandclose) · [`close`](#close) · [`getState`](#getstate) · [`isPacket`](#ispacket) · [`setBufferLimits`](#setbufferlimits) · [Derived streams](#derived-streams)

`ExStream` derives from [ExIoHandle](ExIoHandle.md). Link a receiver with [link](ExIoHandle.md#link) to get `Readable`, `Drained`, `Closed`, and `Failed` events. [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), and [ExDatagram](ExDatagram.md) derive from this class, so one receiver and one [framer](#linkframer) that take `ExStream*` serve all of them. Input is kept in a fixed 64 KiB ring buffer. The usage comment at the end of [exserial.h](../../../../libex2/exserial.h) shows the three side by side.

## adopt

Take ownership of an open descriptor.

**Synopsis**

```cpp
#include <ex.h>

enum : uint32 {
    ReadOnly  = 0x1U,
    WriteOnly = 0x2U,
    ReadWrite = ReadOnly | WriteOnly,
};

bool adopt(ExWatch* watch, ExIoFd handle, uint32 mode = ReadWrite);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `handle` — Open descriptor such as a pipe end, FIFO, or `socketpair()` end. On Windows, a file, pipe, or device handle opened with `FILE_FLAG_OVERLAPPED`.
- `mode` — Directions the stream uses. Pass `WriteOnly` for the write end of a pipe.

**Library**

`libex2`

**Description**

Closes the stream if it is open, switches the descriptor to nonblocking mode, and registers it with the watch. The stream owns the descriptor afterwards and closes it on failure as well. On Linux, regular files cannot be watched and fail with `EPERM`.

On Windows the handle uses the [`Overlapped` model](ExIoHandle.md#getmodel): the stream keeps one read and one write in flight through the [ExIoOverlap](ExIoOverlap.md) engine, each with its own 16 KiB staging buffer, and reports the same events as on Linux. A handle opened without `FILE_FLAG_OVERLAPPED` does not work. Pass a socket to [ExSocket::adopt](ExSocket.md#adopt) instead.

Writing to a pipe or FIFO whose reader closed raises `SIGPIPE` unless the application ignores the signal. [ExSocket](ExSocket.md) avoids the signal.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()` on failure.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExStream::open`](#open) · [`ExIoHandle::link`](ExIoHandle.md#link) · [Examples](#examples)

## open

Open a device node or FIFO.

**Synopsis**

```cpp
#include <ex.h>

bool open(ExWatch* watch, const char* path, uint32 mode = ReadWrite);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `path` — Path of a character device or FIFO. On Windows, a device or named pipe path in UTF-8, such as `\\.\pipe\name`.
- `mode` — `ReadOnly`, `WriteOnly`, or `ReadWrite`.

**Library**

`libex2`

**Description**

Opens the path in nonblocking mode with `O_CLOEXEC` and `O_NOCTTY`, then registers it as `adopt()` does. Opening a FIFO with `WriteOnly` fails with `ENXIO` while no reader has it open. On Windows the path is opened with `CreateFileW()`, `OPEN_EXISTING`, no sharing, and `FILE_FLAG_OVERLAPPED`. Use [ExSerial::open](ExSerial.md#open) for a serial port.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()` on failure.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExStream::adopt`](#adopt) · [`ExSerial::open`](ExSerial.md#open)

## write

Write data, queuing what the OS does not accept at once.

**Synopsis**

```cpp
#include <ex.h>

bool write(const void* data, size_t size);
bool write(const std::string& data);
```

**Library**

`libex2`

**Description**

With an empty queue the stream writes directly. The remainder is queued and written as the descriptor becomes writable, followed by `Drained`. While a connect is pending, all data is queued and sent after `Opened`. If the queue would exceed the output limit, the call accepts nothing and fails with `ENOBUFS`; wait for `Drained` and write again. A write error closes the stream without reporting `Failed`.

On a [datagram stream](#ispacket), each call sends one datagram, an empty one included, and queued datagrams keep their boundaries. A datagram the OS refuses at once makes `write()` return `false` with its error; one refused later from the queue is reported with `Dropped`. The stream stays open in both cases.

**Returns**

`true` if all data was written or queued. Returns `false` with `ENOTCONN` for a closed stream, `EPIPE` during `flushAndClose()`, `EBADF` for a read-only stream, `ENOBUFS` for a full queue, or the error that closed the stream. On a datagram stream, it is the error of the refused datagram instead.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::pending`](#pending) · [`ExStream::setBufferLimits`](#setbufferlimits) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [Examples](#examples)

## linkFramer

Link the callback that finds where packets end.

**Synopsis**

```cpp
#include <ex.h>

struct ExIoPacket {
    size_t available;
    size_t skip;
    size_t length;
};

template <typename A, typename W, typename C>
ExLink linkFramer(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink linkFramer(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));
```

**Arguments**

- `life` — Token whose expiry ends the link. The first form uses `receiver->lifetime()`.
- `receiver` — Object whose member function computes packet lengths.
- `method` — Member function that takes the stream as `W*` and an `ExIoPacket*`. `W` must be the stream's class or one of its bases.

**Library**

`libex2`

**Description**

The framer runs whenever input arrives. `available` holds the number of buffered bytes. Inspect them with [peek](#peek), set `skip` to discard leading bytes, such as noise before a start mark, and set `length` to the size of the complete packet that follows. Leave `length` at `0` to wait for more input. The stream delivers each complete packet as one `Readable` whose `size` is the packet size, then calls the framer again. During that event [read](#read) stops at the packet's end, and what the receiver leaves of the packet is discarded. A packet longer than the input limit can never complete; the stream drops its input and reports [`Dropped`](ExIoHandle.md#exioevent) with `EMSGSIZE`. Bytes the framer skips are not reported.

The framer only inspects the input. `read()`, `readAll()`, and `skip()` return nothing there and leave `EBUSY` in `getError()`, with an assertion message. `close()` takes effect after the framer returns, and no packet is delivered afterwards. The framer may destroy the stream, and may write to it.

Without a framer, a byte stream reports all buffered input with `Readable`. A [datagram stream](#ispacket) frames each datagram on its own and discards its unframed rest, so it needs a framer: without one, its input is dropped, an assertion message is logged, and `Dropped` reports `ENOMSG`. The unframed rest of a datagram is reported with `EBADMSG`, and a packet longer than its datagram with `EMSGSIZE`.

A stream has one framer. A new link replaces the previous one, and a framer returning `Ex_Remove` unlinks itself.

**Returns**

The `ExLink` of the new link, or an empty handle if `receiver` or `method` is null or the token has already expired.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::peek`](#peek) · [`ExIoHandle::link`](ExIoHandle.md#link) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [Examples](#examples)

## read

Copy buffered input.

**Synopsis**

```cpp
#include <ex.h>

size_t read(void* buffer, size_t size);
```

**Library**

`libex2`

**Description**

Takes up to `size` bytes from the input buffer. The function never waits for the OS. A full input buffer stops reading from the descriptor; reading from the buffer resumes it. Input left in the buffer after `Closed` or `Failed` stays readable. During a packet event the call stops at the packet's end; see [linkFramer](#linkframer). Inside a framer it returns `0` with `EBUSY`.

**Returns**

The number of bytes copied, or `0` if the buffer is empty.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::readAll`](#readall) · [`ExStream::available`](#available)

## readAll

Take all readable input.

**Synopsis**

```cpp
#include <ex.h>

std::string readAll();
```

**Library**

`libex2`

**Description**

Takes everything `read()` could return: the whole buffer, or the rest of the packet during a packet event.

**Returns**

The bytes taken, which may be empty.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::read`](#read) · [Examples](#examples)

## skip

Discard readable input.

**Synopsis**

```cpp
#include <ex.h>

size_t skip(size_t size);
```

**Library**

`libex2`

**Description**

Discards up to `size` of the bytes `read()` would take. During a packet event it stays within the packet.

**Returns**

The number of bytes discarded.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::read`](#read) · [`ExStream::peek`](#peek)

## peek

Copy readable input without taking it.

**Synopsis**

```cpp
#include <ex.h>

size_t peek(void* buffer, size_t size, size_t offset = 0) const;
```

**Library**

`libex2`

**Description**

Copies up to `size` bytes, starting `offset` bytes after the oldest. A framer uses it to read a header. During a packet event it stops at the packet's end.

**Returns**

The number of bytes copied, or `0` if `offset` is not less than `available()`.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::linkFramer`](#linkframer) · [`ExStream::available`](#available)

## available

Return the number of bytes `read()` can return now.

**Synopsis**

```cpp
#include <ex.h>

size_t available() const noexcept;
```

**Library**

`libex2`

**Description**

Outside a packet event, the number of buffered bytes, which does not exceed the input limit except after a hangup. During a packet event, the unread rest of the packet.

**Returns**

The number of bytes that `read()` can return.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::setBufferLimits`](#setbufferlimits)

## pending

Return the number of queued output bytes.

**Synopsis**

```cpp
#include <ex.h>

size_t pending() const noexcept;
```

**Library**

`libex2`

**Description**

The value becomes `0` before `Drained` is reported.

**Returns**

The number of bytes waiting to be written.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::write`](#write)

## flushAndClose

Close after the queued output has been written.

**Synopsis**

```cpp
#include <ex.h>

void flushAndClose();
```

**Library**

`libex2`

**Description**

Stops reading, enters `Closing`, and rejects further writes. The stream reports `Closed` once the queue is written, or `Failed` if writing fails. Without queued output, or while a connect is pending, the stream closes at once and reports nothing.

**Returns**

None.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::close`](#close) · [`ExStream::getState`](#getstate) · [Examples](#examples)

## close

Drop the queued output and close at once.

**Synopsis**

```cpp
#include <ex.h>

void close() noexcept override;
```

**Library**

`libex2`

**Description**

Releases the descriptor as [ExIoHandle::close](ExIoHandle.md#close) does and returns to `Idle`. No event is reported. Buffered input stays readable until the next open.

**Returns**

None.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::flushAndClose`](#flushandclose)

## getState

Return the state of the stream.

**Synopsis**

```cpp
#include <ex.h>

enum State : uint8 {
    Idle,
    Opening,
    Open,
    Closing,
};

State getState() const noexcept;
```

**Library**

`libex2`

**Description**

| State | Meaning |
| --- | --- |
| `Idle` | No descriptor. |
| `Opening` | A connect is pending. Writes are queued. |
| `Open` | Reading and writing. |
| `Closing` | `flushAndClose()` is writing the queued output. |

**Returns**

The current state.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExSocket::connect`](ExSocket.md#connect) · [`ExIoHandle::isOpen`](ExIoHandle.md#isopen)

## isPacket

Check whether the stream carries datagrams.

**Synopsis**

```cpp
#include <ex.h>

bool isPacket() const noexcept;
```

**Library**

`libex2`

**Description**

A datagram stream, such as [ExDatagram](ExDatagram.md), sends each `write()` as one datagram. Each received datagram of up to 64 KiB is framed as soon as it arrives: the [framer](#linkframer) splits it into packets, each packet is delivered, and the rest of the datagram is discarded, so nothing stays buffered between events. Without a framer the input is dropped. What is discarded is reported with [`Dropped`](ExIoHandle.md#exioevent). Empty datagrams are ignored. It never reports `Closed` for end of input, and a refused datagram does not close it.

**Returns**

`true` for a datagram stream.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExDatagram::setPeer`](ExDatagram.md#setpeer) · [`ExStream::write`](#write)

## setBufferLimits

Set the sizes of the input and output buffers.

**Synopsis**

```cpp
#include <ex.h>

void setBufferLimits(size_t inputLimit, size_t outputLimit);
```

**Library**

`libex2`

**Description**

The defaults are 64 KiB for input and 1 MiB for output. The input limit is clamped to 1 byte .. `InputCapacity` (64 KiB), the size of the ring buffer. A full input buffer stops reading from the descriptor, so the peer eventually blocks instead of the process growing without bound. After a hangup the rest of the peer's data is still read; if the receiver leaves the buffer full, the stream fails with `ENOBUFS`. The output limit bounds the queue that `write()` accepts.

**Returns**

None.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::write`](#write) · [`ExStream::available`](#available) · [Examples](#examples)

## Derived streams

A derived class can replace the OS calls and the I/O procedure of the stream.

**Synopsis**

```cpp
#include <ex.h>

protected:
    explicit ExStream(bool packets) noexcept;
    virtual int64 readSome(void* buffer, size_t size);
    virtual int64 writeSome(const void* data, size_t size);
    virtual int32 completeOpen();
    bool begin(ExWatch* watch, ExIoFd handle, uint32 mode, bool pending, Model model);
    bool isPacketEvent() const noexcept;
    void setZeroReadEof(bool eof) noexcept;

    uint32 onIo(uint32 events);
    uint32 onReady(uint32 events);
    uint32 onOverlapped(uint32 events);
```

**Library**

`libex2`

**Description**

`readSome()` and `writeSome()` return the byte count, or the negated `errno` value such as `-EAGAIN`. `readSome()` returns `0` at end of file. On Windows the default hooks of an `Overlapped` stream copy from and to the staging buffers and return `-EAGAIN` while an operation is in flight. `setZeroReadEof(false)` makes a completed read of 0 bytes post the next read instead of ending the stream, for a device whose reads time out; [ExSerial](ExSerial.md) uses it on Windows. `begin()` registers an open descriptor with the given [model](ExIoHandle.md#getmodel); with `pending` set, the stream starts in `Opening` and calls `completeOpen()` when the descriptor becomes writable. Return `0` from `completeOpen()` to report `Opened`, or an `errno` value to report `Failed`. [ExSocket](ExSocket.md) uses these hooks for `recv()`, `send()`, and the result of a nonblocking connect.

The constructor with `packets` set creates a [datagram stream](#ispacket). There every `readSome()` and `writeSome()` call carries one datagram, and `readSome()` returning `0` means an empty datagram, not end of file. Each datagram is framed and delivered before the next `readSome()`, so a derived class can keep per-datagram data, such as [ExDatagram](ExDatagram.md)'s sender address, in a member set by `readSome()`. `isPacketEvent()` is `true` while a framed packet is delivered.

The constructor installs `onIo()` as the [I/O procedure](ExIoHandle.md#derived-handles). It calls `onOverlapped()` for an `Overlapped` handle and `onReady()` otherwise. `onReady()` does the buffering from readiness bits: it writes queued output on `EPOLLOUT`, fills the input on `EPOLLIN`, and closes on `EPOLLHUP` or `EPOLLERR`. `onOverlapped()` collects the finished read and write through [ExIoOverlap::wake()](ExIoOverlap.md#wake) without waiting, passes `EPOLLIN` when no read is in flight and `EPOLLOUT` when no write is in flight to `onReady()`, and reports a failed write with `Failed`; outside Windows it is the same as `onReady()`. A derived stream can install its own procedure with `setIoProc()` and call these to keep the buffering.

**Classification**

I/O. Called on the thread of the stream's watch.

**See also**

[`ExSocket::connect`](ExSocket.md#connect) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [`ExIoEvent`](ExIoHandle.md#exioevent)

## Examples

Send 1 MiB through a socket pair with a 256 KiB output limit. `write()` refuses data when the queue is full, and `Drained` resumes the transfer. `flushAndClose()` reports `Closed` to the sender after the last byte, and the receiver sees `Closed` at end of file.

```cpp
#include <ex.h>
#include <algorithm>
#include <cstdio>
#include <string>
#include <sys/socket.h>

// Send 1 MiB through a small queue limit and count what arrives.
struct Transfer {
    ExLife life;
    ExSocket sender, receiver;
    std::string payload = std::string(1024U * 1024U, 'x');
    size_t sent = 0;
    size_t received = 0;
    ExWeakLife lifetime() const { return life.weak(); }

    void pump() {
        while (sent < payload.size()) {
            const size_t chunk = std::min<size_t>(64U * 1024U, payload.size() - sent);
            if (!sender.write(payload.data() + sent, chunk)) {
                return; // ENOBUFS: wait for Drained
            }
            sent += chunk;
        }
        sender.flushAndClose();
    }
    uint32 onSender(ExStream*, ExIoEvent* event) {
        if (event->type == ExIoEvent::Drained) {
            pump();
        }
        return Ex_Continue;
    }
    uint32 onReceiver(ExStream* stream, ExIoEvent* event) {
        received += stream->readAll().size();
        if (event->type == ExIoEvent::Closed) {
            std::printf("received %zu bytes\n", received);
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("stream");
    ExInitProcess(&loop, "./stream");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Transfer transfer;
        int fds[2];
        if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, fds) == 0 &&
            transfer.sender.adopt(&loop, fds[0]) && transfer.receiver.adopt(&loop, fds[1])) {
            transfer.sender.setBufferLimits(64U * 1024U, 256U * 1024U);
            transfer.sender.link(&transfer, &Transfer::onSender);
            transfer.receiver.link(&transfer, &Transfer::onReceiver);
            transfer.pump();
            result = ExMainLoop();
        }
    }
    loop.leave();
    loop.fini();
    ExFiniProcess();
    return result;
}
```

The program prints `received 1048576 bytes`. The socket pair uses `ExSocket` so that a closed peer reports `EPIPE` instead of raising `SIGPIPE`.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [Back to top](#exstream-api) · [API index](README.md)
