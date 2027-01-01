# ExStream class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExStream.md)

`ExStream` reads and writes a byte stream using bounded input and output buffers. Reads and writes are nonblocking. You can also receive input one packet at a time.

[libex2/excu/exstream.h](../../../../libex2/excu/exstream.h) · [libex2/excu/exstream.cpp](../../../../libex2/excu/exstream.cpp)

For a console app, link `libec2` and include `<excu2.h>` before other EXTK headers. The examples using `ExMainLoop()` below use `<extk2.h>` and `libex2`.

[`prepareBuffers`](#preparebuffers) · [`usesExternalBuffers`](#preparebuffers) · [`inputCapacity`](#preparebuffers) · [`outputCapacity`](#preparebuffers) · [`recordCapacity`](#preparebuffers) · [`adopt`](#adopt) · [`open`](#open) · [`write`](#write) · [`linkFramer`](#linkframer) · [`linkFramerDirect`](#linkframer) · [`unlinkFramer`](#linkframer) · [`read`](#read) · [`readAll`](#readall) · [`skip`](#skip) · [`peek`](#peek) · [`available`](#available) · [`pending`](#pending) · [`pendingRecords`](#pending) · [`peakPending`](#pending) · [`peakRecords`](#pending) · [`outputOverflows`](#pending) · [`flushAndClose`](#flushandclose) · [`close`](#close) · [`getState`](#getstate) · [`isPacket`](#ispacket) · [`setBufferLimits`](#setbufferlimits) · [Derived streams](#derived-streams)

`ExStream` derives from [ExIoHandle](ExIoHandle.md). Link a receiver with [link](ExIoHandle.md#link) to get `Readable`, `Drained`, `Closed`, and `Failed` events. [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), and [ExDatagram](ExDatagram.md) derive from this class, so one receiver and one [framer](#linkframer) that take `ExStream*` serve all of them. Use [prepareBuffers](#preparebuffers) to reserve fixed input and output rings. The usage comment at the end of [exserial.h](../../../../libex2/excu/exserial.h) shows the three side by side. If a `Readable` receiver reopens the stream, EOF or an error on the previous connection leaves the new connection open.

## prepareBuffers

Prepare the I/O rings and datagram queue in advance. The stream can allocate storage or borrow it from the owner.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t InputCapacity = 64U * 1024U;
static constexpr size_t DefaultOutputCapacity = 64U * 1024U;
static constexpr size_t DefaultPacketOutputCapacity = 8U * 1024U;
static constexpr size_t DefaultRecordCapacity = 64U;
static constexpr size_t FlushBytes = 64U * 1024U;
static constexpr size_t FlushRecords = 64U;

#ifdef WIN32
struct Async {
    ExIoOverlapWin32 port;
    ExIoOverlap engine;
    Async() noexcept;
};
#endif

struct Buffers {
    uint8* input = nullptr;
    size_t inputBytes = 0U;
    uint8* output = nullptr;
    size_t outputBytes = 0U;
    size_t* lengths = nullptr;
    size_t recordCount = 0U;
    uint8* scratch = nullptr;
    size_t scratchBytes = 0U;
    ExSockAddr* destinations = nullptr;
    size_t destinationCount = 0U;
#ifdef WIN32
    Async* async = nullptr;
#endif
};

template <size_t In, size_t Out>
struct Storage {
    std::array<uint8, In> input;
    std::array<uint8, Out> output;
    Buffers buffers() & noexcept;
};

bool prepareBuffers(size_t inputBytes, size_t outputBytes,
                    size_t recordCount = DefaultRecordCapacity) noexcept;
bool prepareBuffers(const Buffers& buffers) noexcept;
bool usesExternalBuffers() const noexcept;
size_t inputCapacity() const noexcept;
size_t outputCapacity() const noexcept;
size_t recordCapacity() const noexcept;
```

**Arguments**

- `inputBytes`, `outputBytes` — Sizes of the two rings in bytes. Input is limited to 64 KiB. Zero disables that direction.
- `recordCount` — Maximum number of queued datagrams. Datagram output needs at least one slot. Byte streams ignore this argument.
- `buffers` — Writable arrays supplied by the owner, with their sizes. Align each array for its element type and keep the arrays disjoint. For an unused array, set the pointer to `nullptr` and the size to `0`.
- `lengths`, `scratch` — Datagram output needs `recordCount` length entries and a scratch buffer. To send a datagram split at the end of the ring in one operation, `scratchBytes` must be at least `min(outputBytes, InputCapacity)`.
- `destinations` — [ExDatagram](ExDatagram.md#open) saves a destination per queued datagram, so `destinationCount` must be at least `recordCount`. Both count elements.
- `async` — On Windows, supply a separate `Async` object for each file, pipe, or serial handle using external buffers. Sockets do not need one.

**Library**

`libec2` / `libex2`

**Description**

Call while `Idle` with no unread input, outside packet delivery and the framer. Success sets the limits to the new capacities and resets the usage statistics. Failure preserves the previous buffers and counters. [setBufferLimits](#setbufferlimits) adjusts logical limits within the prepared storage.

Passing sizes allocates both rings and any datagram scratch space in one block. The length array and the `ExDatagram` destination array each have a separate allocation. Without preparation, the stream allocates buffers when each direction first opens. Reopening the same directions reuses the buffers. Input defaults to 64 KiB.

| Type | Default output | Default storage for both directions |
| --- | ---: | ---: |
| `ExStream`, [ExSerial](ExSerial.md#open), [ExIoFifo](ExIoFifo.md#create) | 64 KiB | 128 KiB |
| [ExSocket](ExSocket.md#connect) | 256 KiB | 320 KiB |
| [ExDatagram](ExDatagram.md#open) | 8 KiB, 64 slots | 89 KiB |

The datagram total includes scratch space and both arrays with `sizeof(size_t) == 8` and `sizeof(ExSockAddr) == 136`. The object, links, Windows `Async`, and OS buffers are separate. Opening only one direction by default reserves storage for that direction alone.

Passing `Buffers` stores the pointers and sizes without allocating memory. Byte streams use the first four fields, which `ExStream::Storage<In, Out>::buffers()` fills in. For datagrams, use [ExDatagram::Storage](ExDatagram.md#open). Dedicate storage to one stream and keep it alive at a stable address across `close()` until successful replacement or stream destruction. Declaring storage before the stream ensures the correct destruction order.

Open handles and register receivers and framers during initialization. On Windows, opening an overlapped handle with external buffers but no `async` fails with `EINVAL`. With managed storage, the first such open allocates `Async` separately. Converting long Windows paths and storing FIFO paths can also allocate. During processing, use [read](#read) with a fixed array. Use [linkDirect](ExIoHandle.md#link) and [linkFramerDirect](#linkframer) for callbacks whose lifetime the owner manages. Check application callbacks and OS allocations separately.

**Returns**

`prepareBuffers()` returns `true` on success. It returns `false` with `EBUSY` while in use, `EINVAL` for invalid sizes or storage, or `ENOMEM` for a failed internal allocation. `usesExternalBuffers()` is `true` when the stream borrows storage. Capacity queries return the reserved byte or record counts, or `0` for unprepared storage.

**Classification**

I/O. Call on the thread of the owning watch.

**See also**

[`ExStream::pending`](#pending) · [`ExStream::setBufferLimits`](#setbufferlimits) · [`ExDatagram`](ExDatagram.md#examples)

## adopt

Take ownership of an open descriptor.

**Synopsis**

```cpp
#include <extk2.h>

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

`libec2` / `libex2`

**Description**

Closes any open stream before registering the descriptor with the watch. The stream takes ownership of the descriptor and closes it even if registration fails. On Linux, `adopt()` switches the descriptor to nonblocking mode before registration. The default epoll backend cannot monitor regular files, so registration fails with `EPERM`.

Windows uses the [`Overlapped` model](ExIoHandle.md#getmodel). The [ExIoOverlap](ExIoOverlap.md) engine supports one concurrent read and one write, each with a separate 16 KiB staging buffer. The stream reports the same events as on Linux. Use handles opened with `FILE_FLAG_OVERLAPPED`. Pass sockets to [ExSocket::adopt](ExSocket.md#adopt).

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
#include <extk2.h>

bool open(ExWatch* watch, const char* path, uint32 mode = ReadWrite);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `path` — Path of a character device or FIFO. On Windows, a device or named pipe path in UTF-8, such as `\\.\pipe\name`.
- `mode` — `ReadOnly`, `WriteOnly`, or `ReadWrite`.

**Library**

`libec2` / `libex2`

**Description**

On Linux, opens the path in nonblocking mode with `O_CLOEXEC` and `O_NOCTTY`, then registers the descriptor as `adopt()` does. Opening a FIFO with `WriteOnly` fails with `ENXIO` if no reader has opened it. On Windows, calls `CreateFileW()` with `OPEN_EXISTING`, `FILE_FLAG_OVERLAPPED`, and no sharing. Use [ExSerial::open](ExSerial.md#open) for a serial port.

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
#include <extk2.h>

bool write(const void* data, size_t size);
bool write(const std::string& data);
```

**Arguments**

- `data` — Buffer or string to send.
- `size` — Number of bytes to send from the buffer. The string overload uses `data.size()`.

**Library**

`libec2` / `libex2`

**Description**

With an empty queue, the stream writes immediately and queues any remaining data. If a connection is pending, the stream sends queued data after `Opened`. Each immediate write or flush can transfer at most `FlushBytes` (64 KiB) and call `writeSome()` at most `FlushRecords` times (64 calls). On Linux, reaching either limit schedules a retry in 1 ms with a built-in timer so a delayed write notification cannot stall the transfer. The stream sends the remaining data when it can write again and reports `Drained` once the queue is empty. An immediate write error on a byte stream closes the stream without reporting `Failed`.

On Windows, the stream signals its event again when it yields at the write limit. When a [TCP socket](ExSocket.md#connect) fills its input ring and the receiver frees space during delivery, the stream retries the read on the next turn without waiting for another `FD_READ` notification.

On a [datagram stream](#ispacket), each call sends one datagram, an empty one included, and queued datagrams keep their boundaries. A datagram the OS refuses at once makes `write()` return `false` with its error; one refused later from the queue is reported with `Dropped`. The stream stays open in both cases.

A request that exceeds the queue byte budget or runs out of datagram slots fails in full with `ENOBUFS`. Even an empty queued datagram takes one slot. An explicit limit from `prepareBuffers()` or `setBufferLimits()` applies even to an empty queue.

With the implicit datagram default, an `Open` stream with an empty queue also attempts an immediate send for datagrams larger than 8 KiB and at most 64 KiB. If the OS returns `EAGAIN`, the datagram cannot fit in the queue and `write()` fails with `ENOBUFS`. This path rejects datagrams over 64 KiB with `EMSGSIZE`. The transport may impose a lower limit. Neither a successful `write()` nor `Drained` confirms receipt by the peer.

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
#include <extk2.h>

struct ExIoPacket {
    size_t available;
    size_t skip;
    size_t length;
};

template <typename A, typename W, typename C>
ExLink linkFramer(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink linkFramer(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
bool linkFramerDirect(A* receiver, uint32 (A::*method)(W*, C*));
void unlinkFramer() noexcept;
```

**Arguments**

- `life` — Token whose expiry ends the link. The first form uses `receiver->lifetime()`.
- `receiver` — Object whose member function computes packet lengths.
- `method` — Member function that takes the stream as `W*` and an `ExIoPacket*`. `W` must be the stream's class or one of its bases.

**Library**

`libec2` / `libex2`

**Description**

The stream calls the framer whenever input arrives. `available` holds the number of buffered bytes. Inspect them with [peek](#peek) and set `skip` to the number of leading bytes to discard, such as noise before a start marker. Set `length` to the size of the complete packet that follows. Leave `length` at `0` to wait for more input. For each complete packet, the stream sets `size` to the packet size, sends one `Readable` event, and calls the framer again. During the event, [read](#read) stops at the packet boundary. The stream discards any part of the packet the receiver leaves unread. On a byte stream, if `length` exceeds both the number of bytes left after `skip` and the input limit, the stream discards the input and reports [`Dropped`](ExIoHandle.md#exioevent) with `EMSGSIZE`. The stream does not report bytes skipped with `skip`.

The framer inspects input without consuming it. Calling `read()`, `readAll()`, or `skip()` inside the framer consumes no input, leaves `EBUSY` in `getError()`, and prints an assertion message. A call to `close()` takes effect after the framer returns and stops further packet delivery. The framer may destroy the stream or write to it, but it cannot attach a new handle. A pending `close()` takes effect even if the framer throws. If the packet receiver throws, the stream discards the rest of the current packet and propagates the exception.

Without a framer, a byte stream reports all buffered input with `Readable`. A [datagram stream](#ispacket) frames each datagram on its own and discards its unframed rest, so it needs a framer: without one, its input is dropped, an assertion message is logged, and `Dropped` reports `ENOMSG`. The unframed rest of a datagram is reported with `EBADMSG`, and a packet longer than its datagram with `EMSGSIZE`.

A stream has one framer. A new link replaces the previous one, and a framer returning `Ex_Remove` unlinks itself.

`linkFramer()` uses a lifetime token and allocates a link node. `linkFramerDirect()` stores only the receiver address and member function. For a direct link, the owner keeps the receiver alive until the last call returns. The link survives `close()`, so call `unlinkFramer()` before releasing the receiver.

**Returns**

The `ExLink` of the new link, or an empty handle if `receiver` or `method` is null or the token has already expired.

`linkFramerDirect()` returns `true` on success or `false` for a null receiver or method. `unlinkFramer()` removes the current framer and returns no value.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::peek`](#peek) · [`ExIoHandle::link`](ExIoHandle.md#link) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [Examples](#examples)

## read

Copy buffered input.

**Synopsis**

```cpp
#include <extk2.h>

size_t read(void* buffer, size_t size);
```

**Arguments**

- `buffer` — Destination buffer for the input bytes.
- `size` — Maximum number of bytes to copy.

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

std::string readAll();
```

**Library**

`libec2` / `libex2`

**Description**

Takes everything `read()` could return: the whole buffer, or the rest of the packet during a packet event. Creating the returned `std::string` may allocate memory. Use [read](#read) with a fixed buffer to avoid this allocation.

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
#include <extk2.h>

size_t skip(size_t size);
```

**Arguments**

- `size` — Maximum number of bytes to skip in the input buffer.

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

size_t peek(void* buffer, size_t size, size_t offset = 0U) const;
```

**Arguments**

- `buffer` — Destination buffer for the input bytes.
- `size` — Maximum number of bytes to copy.
- `offset` — Byte offset from the first unread byte.

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

size_t available() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Outside a packet event, the function returns the number of buffered bytes. The count can exceed the input limit after [`setBufferLimits()`](#setbufferlimits) lowers it or when the stream reads remaining data after a hangup. During a packet event, the function returns the number of unread bytes in the packet.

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
#include <extk2.h>

size_t pending() const noexcept;
size_t pendingRecords() const noexcept;
size_t peakPending() const noexcept;
size_t peakRecords() const noexcept;
uint64 outputOverflows() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

With only empty datagrams queued, `pending()` returns `0` while `pendingRecords()` is positive. Reopening with the same storage preserves peaks and rejection counts.

**Returns**

`pending()` and `pendingRecords()` return queued bytes and datagrams. `peakPending()` and `peakRecords()` report their high water marks. `outputOverflows()` counts writes rejected with `ENOBUFS` by the byte or record limit.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::write`](#write)

## flushAndClose

Close after the queued output has been written.

**Synopsis**

```cpp
#include <extk2.h>

void flushAndClose();
```

**Library**

`libec2` / `libex2`

**Description**

Stops reading, enters `Closing`, and rejects further writes. If the peer has shut down its sending side and the stream is already in `Closing`, `flushAndClose()` preserves the pending output. The stream reports `Closed` once the queue is written, or `Failed` if writing fails. Without queued output, or while a connect is pending, the stream closes at once and reports nothing.

**Returns**

No return value.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::close`](#close) · [`ExStream::getState`](#getstate) · [Examples](#examples)

## close

Drop the queued output and close at once.

**Synopsis**

```cpp
#include <extk2.h>

void close() noexcept override;
```

**Library**

`libec2` / `libex2`

**Description**

Releases the descriptor as [ExIoHandle::close](ExIoHandle.md#close) does and returns to `Idle`. No event is reported. Buffered input stays readable until the next open.

**Returns**

No return value.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::flushAndClose`](#flushandclose)

## getState

Return the state of the stream.

**Synopsis**

```cpp
#include <extk2.h>

enum State : uint8 {
    Idle,
    Opening,
    Open,
    Closing,
};

State getState() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

| State | Meaning |
| --- | --- |
| `Idle` | No descriptor. |
| `Opening` | A connect is pending. Writes are queued. |
| `Open` | Reading and writing. |
| `Closing` | After `flushAndClose()` or a peer shutdown of the sending direction, the stream finishes writing queued output and rejects new writes. |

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
#include <extk2.h>

bool isPacket() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

A datagram stream, such as [ExDatagram](ExDatagram.md), sends each `write()` as one datagram. Each received datagram of up to 64 KiB is framed as soon as it arrives: the [framer](#linkframer) splits it into packets, each packet is delivered, and the rest of the datagram is discarded, so nothing stays buffered between events. Without a framer the input is dropped. What is discarded is reported with [`Dropped`](ExIoHandle.md#exioevent). Empty datagrams are ignored. It never reports `Closed` for end of input, and a refused datagram does not close it.

**Returns**

`true` for a datagram stream.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExDatagram::setPeer`](ExDatagram.md#setpeer) · [`ExStream::write`](#write)

## setBufferLimits

Set the logical input and output limits.

**Synopsis**

```cpp
#include <extk2.h>

void setBufferLimits(size_t inputLimit, size_t outputLimit);
```

**Arguments**

- `inputLimit` — Requested maximum number of bytes to hold in the input buffer.
- `outputLimit` — Requested maximum number of bytes to hold in the output queue.

**Library**

`libec2` / `libex2`

**Description**

Before the first open, these limits guide automatic sizing in place of the [defaults](#preparebuffers). The input limit ranges from 1 byte to `InputCapacity` (64 KiB). The call never reallocates prepared storage. For prepared buffers, the enabled input limit ranges from 1 byte to the input capacity and the output limit from zero to the output capacity. The number of datagram slots stays fixed.

Lowering the input limit preserves buffered data. A byte stream stops reading from the descriptor while the number of buffered bytes meets or exceeds the input limit, which may stall the sender. After a hangup, the stream continues to read any remaining data even beyond the input limit. If the receiver leaves the ring full at that point, the stream fails with `ENOBUFS`. The stream discards datagrams over the input limit in full.

The output limit bounds the number of bytes [write()](#write) can queue. After this call, an oversized datagram fails with `ENOBUFS` without an immediate send attempt, even when the queue is empty.

**Returns**

No return value.

**Classification**

I/O. Call on the thread of the stream's watch.

**See also**

[`ExStream::write`](#write) · [`ExStream::available`](#available) · [Examples](#examples)

## Derived streams

A derived class can replace the OS calls and the I/O procedure of the stream.

**Synopsis**

```cpp
#include <extk2.h>

protected:
    explicit ExStream(bool packets) noexcept;
    virtual int64 readSome(void* buffer, size_t size);
    virtual int64 writeSome(const void* data, size_t size);
    virtual int32 completeOpen();
    virtual bool prepareRecords(size_t count) noexcept;
    virtual bool borrowRecords(ExSockAddr* addresses, size_t count) noexcept;
    virtual void rememberRecord(size_t index) noexcept;
    size_t frontRecord() const noexcept;
    bool begin(ExWatch* watch, ExIoFd handle, uint32 mode, bool pending, Model model);
    bool isPacketEvent() const noexcept;
    void setZeroReadEof(bool eof) noexcept;

    uint32 onIo(uint32 events);
    uint32 onReady(uint32 events);
    uint32 onOverlapped(uint32 events);
```

**Arguments**

- `packets` — Set to `true` to preserve datagram boundaries.
- `buffer`, `data`, `size` — Read destination, write source, and maximum byte count per operation.
- `addresses`, `count` — External destination address array and number of record slots to prepare.
- `index` — Slot for the queued datagram’s metadata.
- `watch`, `handle`, `mode` — Watch that monitors I/O, open handle, and access mode.
- `pending` — Set to `true` if the connection is still pending.
- `model` — I/O model, either `Readiness` or `Overlapped`.
- `eof` — Set to `true` to treat a zero-byte read as end of file.
- `events` — Bitmask of I/O events from the watch.

**Library**

`libec2` / `libex2`

**Description**

`begin()` registers an open descriptor with the specified [model](ExIoHandle.md#getmodel). If `pending` is `true`, the stream starts in `Opening`. When the descriptor becomes writable or signals an error or hangup, the stream calls `completeOpen()` to check the connection. [ExSocket](ExSocket.md) uses these hooks and `readSome()` and `writeSome()` to check nonblocking connections and exchange data with `recv()` and `send()`.

With `packets` set to `true`, the constructor creates a [datagram stream](#ispacket). Each call to `readSome()` or `writeSome()` handles one datagram. The stream frames and delivers the datagram before the next `readSome()` call. A derived class can therefore store per-datagram information, such as the sender address in [ExDatagram](ExDatagram.md), in one member and update it on each read.

Use `prepareRecords()` to reserve per-record memory for managed storage. For external storage, `borrowRecords()` receives the destination array and record count after all other checks pass. If the array is unsuitable, preserve the previous storage and return `false`. Use `rememberRecord()` to copy metadata into a queued datagram slot.

The constructor registers `onIo()` as the [I/O handler](ExIoHandle.md#derived-handles). `onIo()` calls `onOverlapped()` for an `Overlapped` handle and `onReady()` otherwise. `onReady()` writes queued data on `EPOLLOUT` and fills the input buffer on `EPOLLIN`. On `EPOLLHUP` or `EPOLLERR`, the stream handles pending I/O before closing. On Windows, `onOverlapped()` checks completed operations with [ExIoOverlap::wake()](ExIoOverlap.md#wake) and tells `onReady()` which monitored reads and writes can start. The stream reports a write error as `Failed`. On Linux, `onOverlapped()` calls `onReady()`. On Windows, [ExSerial](ExSerial.md) calls `setZeroReadEof(false)` to start another read after a timeout returns zero bytes. A derived stream can use `setIoProc()` to replace the handler and call the existing handlers to retain buffering.

**Returns**

`begin()` returns `true` on success or `false` on failure. If `completeOpen()` returns `0`, the stream reports `Opened`. An `errno` code triggers `Failed`. `readSome()` and `writeSome()` return the byte count or a negated `errno` code such as `-EAGAIN`. On Windows, `Overlapped` streams use staging buffers and return `-EAGAIN` while an operation is in progress. A `readSome()` result of `0` means end of file for a byte stream or an empty datagram for a datagram stream. `isPacketEvent()` returns `true` while delivering a packet. `onIo()`, `onReady()`, and `onOverlapped()` return `Ex_Continue`.

`prepareRecords()` and `borrowRecords()` return `true` on success or `false` on failure. `frontRecord()` returns the slot index of the first record awaiting transmission.

**Classification**

I/O. Called on the thread of the stream's watch.

**See also**

[`ExSocket::connect`](ExSocket.md#connect) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [`ExIoEvent`](ExIoHandle.md#exioevent)

## Examples

Set the sender’s output limit to 256 KiB and send 1 MiB over a socket pair. If `write()` fails because the queue is full, the sender waits for `Drained` before resuming. Calling `flushAndClose()` closes the sending socket after it writes any remaining data. At end of file, the receiver gets a `Closed` event and prints the total number of bytes received.

```cpp
#include <extk2.h>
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
        received += stream->skip(stream->available());
        if (event->type == ExIoEvent::Closed) {
            std::printf("received %zu bytes\n", received);
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("stream");
    if (!ExModule::init(&loop, "./stream")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Transfer transfer;
        int fds[2];
        if (transfer.sender.prepareBuffers(64U * 1024U, 256U * 1024U) &&
            transfer.receiver.prepareBuffers(64U * 1024U, 4096U) &&
            socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, fds) == 0 &&
            transfer.sender.adopt(&loop, fds[0]) && transfer.receiver.adopt(&loop, fds[1])) {
            transfer.sender.link(&transfer, &Transfer::onSender);
            transfer.receiver.link(&transfer, &Transfer::onReceiver);
            transfer.pump();
            result = ExMainLoop();
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

The program prints `received 1048576 bytes`. The socket pair uses `ExSocket` so that a closed peer reports `EPIPE` instead of raising `SIGPIPE`.

This standalone `libec2` example supplies 4 KiB of input and 8 KiB of output storage. On Windows it also supplies `Async` for a file or pipe. The program returns `0` on success.

```cpp
#include <excu2.h>

int main() {
    ExStream::Storage<4096, 8192> storage;
    auto buffers = storage.buffers();
#ifdef WIN32
    ExStream::Async io;
    buffers.async = &io;
#endif
    ExStream stream;
    return stream.prepareBuffers(buffers) && stream.usesExternalBuffers() ? 0 : 1;
}
```

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exstream-class) · [API index](README.md)
