# ExDatagram class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExDatagram.md)

Send and receive UDP or local datagrams without a connection.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

For a console app, link `libec2` and include `<excu2.h>` before other EXTK headers. The examples using `ExMainLoop()` below use `<extk2.h>` and `libex2`.

[`open`](#open) · [`setPeer`](#setpeer) · [`sendTo`](#sendto) · [`receiveFrom`](#receivefrom) · [`localAddress`](#localaddress)

`ExDatagram` derives from [ExStream](ExStream.md), so code written for `ExStream` can use it. Each [write](ExStream.md#write) sends one datagram to the peer set with `setPeer()`. Each received datagram is framed as soon as it arrives: the [framer](ExStream.md#linkframer) splits it into packets, every packet is delivered with `Readable`, and the rest of the datagram is discarded. Nothing stays buffered between events, so memory stays fixed however fast datagrams arrive. A socket without a framer drops its input, logs an assertion message, and reports [`Dropped`](ExIoHandle.md#exioevent) with `ENOMSG`. For one packet per datagram, the framer sets `length` to `available`.

## open

Bind a datagram socket to a local address.

**Synopsis**

```cpp
#include <extk2.h>

template <size_t In, size_t Out, size_t Records = DefaultRecordCapacity>
struct Storage {
    std::array<uint8, In> input;
    std::array<uint8, Out> output;
    std::array<size_t, Records> lengths;
    std::array<uint8, (Out < InputCapacity ? Out : InputCapacity)> scratch;
    std::array<ExSockAddr, Records> destinations;
    Buffers buffers() & noexcept;
};

bool open(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `address` — Local address. Port `0` lets the OS choose a free port. The family also selects IPv4, IPv6, or local datagrams.
- `In`, `Out`, `Records` — Input bytes, output bytes, and the maximum number of queued datagrams. All three must be positive. Input is limited to 64 KiB.

**Library**

`libec2` / `libex2`

**Description**

The socket discards buffered input, closes any previous socket, and binds a new one. On Windows, if an earlier send causes an ICMP error reported as `WSAECONNRESET`, the socket stays open and `getError()` reports `ECONNRESET`.

`open()` uses both directions. The defaults are 64 KiB of input, 8 KiB of output, and 64 datagram slots. To supply storage, declare a separate `ExDatagram::Storage<In, Out, Records>` before each socket and pass `storage.buffers()` to [prepareBuffers](ExStream.md#preparebuffers). If you construct `Buffers` directly, supply both rings, a length array, a scratch buffer, and a destination array. Windows sockets do not need `Async`.

The arrays occupy `In + Out + min(Out, 65536) + Records * (sizeof(size_t) + sizeof(ExSockAddr))` bytes. When the two types occupy 8 and 136 bytes respectively, the default requires 91,136 bytes and `Storage<4096, 8192, 64>` requires 29,696 bytes. Alignment padding, the socket object, callbacks, and OS buffers are separate.

The stream discards an incoming datagram that exceeds the input limit. Receiving the datagram from the OS still restarts the [idle timeout](ExIoHandle.md#setwaittimeout). `Dropped` carries `EMSGSIZE`. Its `size` is the original length on Linux and the buffer size supplied to Winsock on Windows. A smaller caller buffer in [receiveFrom](#receivefrom) can still truncate a packet already being delivered.

Each input pass attempts at most 64 receives before yielding. One datagram can contain several framed packets, so the number of `Readable` calls can differ from the receive count.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()`.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExDatagram::localAddress`](#localaddress) · [`ExSockAddr::loopback`](ExSockAddr.md#loopback) · [Examples](#examples)

## setPeer

Set the destination of `write()`.

**Synopsis**

```cpp
#include <extk2.h>

void setPeer(const ExSockAddr& address) noexcept;
const ExSockAddr& getPeer() const noexcept;
const ExSockAddr& getSender() const noexcept;
```

**Arguments**

- `address` — Default destination address for `write()`.

**Library**

`libec2` / `libex2`

**Description**

[ExStream::write](ExStream.md#write) sends each call as one datagram to this address, an empty datagram included. The socket delivers incoming datagrams from all senders. `getSender()` returns the sender’s address for the datagram being delivered. Without a peer address, `write()` works only if `adopt()` received an already connected socket. Otherwise, `write()` fails with `EDESTADDRREQ`. A datagram the OS refuses, such as one larger than the protocol allows (`EMSGSIZE`), is dropped with its error in `getError()`, and the socket stays open. A queued datagram refused later is reported with `Dropped`, whose `size` is the datagram size.

When a send is deferred, `write()` copies the destination into the record. After `setPeer()` changes the destination from A to B, datagrams already queued for A still go to A. Even an empty datagram occupies a slot. Check [pendingRecords](ExStream.md#pending) for the queued count. [sendTo](#sendto) attempts immediate delivery independently of the queue.

With the implicit defaults and an empty queue, `write()` also tries to send datagrams larger than 8 KiB and at most 64 KiB immediately. If the OS returns `EAGAIN`, the datagram cannot fit in the queue and the call fails with `ENOBUFS`. An output limit set with `prepareBuffers()` or `setBufferLimits()` applies even to an immediate send.

**Returns**

`getPeer()` returns the address, or an invalid address if none was set. `getSender()` returns the sender of the current or last received datagram.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExStream::write`](ExStream.md#write) · [`ExDatagram::sendTo`](#sendto) · [Examples](#examples)

## sendTo

Send one datagram.

**Synopsis**

```cpp
#include <extk2.h>

int64 sendTo(const void* data, size_t size, const ExSockAddr& to);
```

**Arguments**

- `data` — Datagram payload.
- `size` — Payload length in bytes.
- `to` — Destination address for this datagram.

**Library**

`libec2` / `libex2`

**Description**

Sends the entire datagram immediately or fails. The call bypasses the output queue of `write()`, so a full send buffer causes an `EAGAIN` error. An ICMP error from an earlier datagram, such as an unreachable port, may appear in `getError()` after a later event. The socket stays open.

**Returns**

The number of bytes sent, or `-1` with the `errno` value in `getError()`.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExDatagram::receiveFrom`](#receivefrom)

## receiveFrom

Take the packet being delivered.

**Synopsis**

```cpp
#include <extk2.h>

int64 receiveFrom(void* buffer, size_t size, ExSockAddr* from = nullptr);
```

**Arguments**

- `buffer`, `size` — Destination. A longer packet is truncated, and the rest is discarded.
- `from` — If not null, receives the sender's address.

**Library**

`libec2` / `libex2`

**Description**

Call `receiveFrom()` in the receiver when `Readable` arrives. The function reads the entire packet or, if `read()` has already consumed part of it, the remaining bytes. Any bytes that do not fit in `buffer` are discarded. No input remains buffered outside the packet event. The function never waits.

**Returns**

The number of bytes stored. Returns `-1` with `EAGAIN` in `getError()` outside a packet event or when the packet was taken, or with `EBADF` when the socket is also closed.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExDatagram::sendTo`](#sendto) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [Examples](#examples)

## localAddress

Return the address the socket is bound to.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr localAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

After `open()` with port `0`, the address includes the port chosen by the OS.

**Returns**

The address, or an invalid address if the socket is closed.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExSockAddr::getPort`](ExSockAddr.md#getport)

## Examples

Exchange one datagram between two loopback sockets and print the sender's address.

```cpp
#include <extk2.h>
#include <cstdio>

// Exchange one UDP datagram between two loopback sockets.
struct Listener {
    // One packet per datagram.
    uint32 onFrame(ExDatagram*, ExIoPacket* packet) {
        packet->length = packet->available;
        return Ex_Continue;
    }
    uint32 onDatagram(ExDatagram* socket, ExIoEvent* event) {
        if (event->type != ExIoEvent::Readable) return Ex_Continue;
        char buffer[64];
        ExSockAddr from;
        const int64 n = socket->receiveFrom(buffer, sizeof(buffer), &from);
        if (n >= 0) {
            std::printf("%.*s from %s\n", static_cast<int>(n), buffer, from.toString().c_str());
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("datagram");
    if (!ExModule::init(&loop, "./datagram")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Listener listener;
        ExDatagram::Storage<4096, 8192, 64> tx, rx;
        ExDatagram sender, receiver;
        if (sender.prepareBuffers(tx.buffers()) &&
            receiver.prepareBuffers(rx.buffers()) &&
            sender.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.linkFramerDirect(&listener, &Listener::onFrame) &&
            receiver.linkDirect(&listener, &Listener::onDatagram)) {
            if (sender.sendTo("status?", 7U, receiver.localAddress()) == 7) {
                result = ExMainLoop();
            }
        }
        receiver.unlinkFramer();
        receiver.unlinkReceiver();
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

The program prints `status? from 127.0.0.1:` followed by the sender's port.

The storage and listener outlive both sockets. Since `linkFramerDirect()` and `linkDirect()` skip lifetime checks, remove the links before releasing the listener. The address formatting call `toString()` can allocate a string.

The framer and receiver below take `ExStream*`, so they would serve an `ExSerial` or an `ExSocket` unchanged.

The following example uses managed links from `link()` and `linkFramer()` and a string returned by `readAll()`. These operations can allocate.

```cpp
#include <extk2.h>
#include <cstdio>
#include <string>

// Any ExStream: the same callbacks serve an ExSerial or an ExSocket.
struct Console {
    ExLife life;
    int lines = 0;
    ExWeakLife lifetime() const { return life.weak(); }

    // A packet is a line; a datagram may carry several.
    uint32 onFrame(ExStream* stream, ExIoPacket* packet) {
        char c = 0;
        for (size_t i = 0; stream->peek(&c, 1U, i) == 1U; ++i) {
            if (c == '\n') {
                packet->length = i + 1U;
                break;
            }
        }
        return Ex_Continue;
    }
    uint32 onStream(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            std::string line = stream->readAll();
            line.pop_back();
            std::printf("got: %s\n", line.c_str());
            if (++lines == 2) {
                ExQuitMainLoop();
            }
        }
        return Ex_Continue;
    }
};

// One write() is one datagram.
void send(ExStream& stream, const char* text) {
    if (!stream.write(text)) {
        std::printf("write failed: errno %d\n", stream.getError());
    }
}

int main() {
    ExWatch loop("datagram");
    if (!ExModule::init(&loop, "./datagram")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        ExDatagram sender, receiver;
        Console console;
        if (sender.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.open(&loop, ExSockAddr::loopback(0))) {
            sender.setPeer(receiver.localAddress());
            receiver.linkFramer(&console, &Console::onFrame);
            receiver.link(&console, &Console::onStream);
            send(sender, "hello\nworld\n");
            result = ExMainLoop();
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

The program prints `got: hello` and `got: world`: one datagram carried two packets.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exdatagram-class) · [API index](README.md)
