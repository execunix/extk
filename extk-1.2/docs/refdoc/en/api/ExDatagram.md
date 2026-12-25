# ExDatagram API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExDatagram.md)

Send and receive UDP or local datagrams without a connection.

[libex2/exsocket.h](../../../../libex2/exsocket.h) · [libex2/exsocket.cpp](../../../../libex2/exsocket.cpp)

[`open`](#open) · [`setPeer`](#setpeer) · [`sendTo`](#sendto) · [`receiveFrom`](#receivefrom) · [`localAddress`](#localaddress)

`ExDatagram` derives from [ExStream](ExStream.md), so code written for `ExStream` can use it. Each [write](ExStream.md#write) sends one datagram to the peer set with `setPeer()`. Each received datagram is framed as soon as it arrives: the [framer](ExStream.md#linkframer) splits it into packets, every packet is delivered with `Readable`, and the rest of the datagram is discarded. Nothing stays buffered between events, so memory stays fixed however fast datagrams arrive. A socket without a framer drops its input, logs an assertion message, and reports [`Dropped`](ExIoHandle.md#exioevent) with `ENOMSG`. For one packet per datagram, the framer sets `length` to `available`.

## open

Bind a datagram socket to a local address.

**Synopsis**

```cpp
#include <ex.h>

bool open(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `address` — Local address. Port `0` lets the OS choose a free port. The family also selects IPv4, IPv6, or local datagrams.

**Library**

`libex2`

**Description**

Closes the socket if it is open, then creates and binds a new one. Input buffered before is discarded. On Windows a datagram longer than the buffer is truncated as on Linux, and the `WSAECONNRESET` that an earlier send's ICMP error causes is reported in `getError()` without closing the socket.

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
#include <ex.h>

void setPeer(const ExSockAddr& address) noexcept;
const ExSockAddr& getPeer() const noexcept;
const ExSockAddr& getSender() const noexcept;
```

**Library**

`libex2`

**Description**

[ExStream::write](ExStream.md#write) sends each call as one datagram to this address, an empty datagram included. Incoming datagrams are not filtered: any sender's datagram is delivered, and `getSender()` returns the sender of the datagram being delivered. Without a peer, `write()` works only on an adopted socket that is already connected and otherwise fails with `EDESTADDRREQ`. A datagram the OS refuses, such as one larger than the protocol allows (`EMSGSIZE`), is dropped with its error in `getError()`, and the socket stays open. A queued datagram refused later is reported with `Dropped`, whose `size` is the datagram size.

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
#include <ex.h>

int64 sendTo(const void* data, size_t size, const ExSockAddr& to);
```

**Library**

`libex2`

**Description**

The datagram is sent at once or not at all; it bypasses the output queue of `write()`. A full send buffer fails with `EAGAIN`. An ICMP error caused by an earlier datagram, such as an unreachable port, can appear in `getError()` after a later event; the socket stays open.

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
#include <ex.h>

int64 receiveFrom(void* buffer, size_t size, ExSockAddr* from = nullptr);
```

**Arguments**

- `buffer`, `size` — Destination. A longer packet is truncated, and the rest is discarded.
- `from` — If not null, receives the sender's address.

**Library**

`libex2`

**Description**

Call it in the receiver when `Readable` arrives. It takes the whole packet, or its rest if `read()` already took the front part, and discards what does not fit in `buffer`. Outside a packet event nothing is buffered. The function never waits.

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
#include <ex.h>

ExSockAddr localAddress() const;
```

**Library**

`libex2`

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
#include <ex.h>
#include <cstdio>

// Exchange one UDP datagram between two loopback sockets.
struct Listener {
    ExLife life;
    ExWeakLife lifetime() const { return life.weak(); }

    // One packet per datagram.
    uint32 onFrame(ExDatagram*, ExIoPacket* packet) {
        packet->length = packet->available;
        return Ex_Continue;
    }
    uint32 onDatagram(ExDatagram* socket, ExIoEvent*) {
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
    ExInitProcess(&loop, "./datagram");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        ExDatagram sender, receiver;
        Listener listener;
        if (sender.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.open(&loop, ExSockAddr::loopback(0))) {
            receiver.linkFramer(&listener, &Listener::onFrame);
            receiver.link(&listener, &Listener::onDatagram);
            if (sender.sendTo("status?", 7U, receiver.localAddress()) == 7) {
                result = ExMainLoop();
            }
        }
    }
    loop.leave();
    loop.fini();
    ExFiniProcess();
    return result;
}
```

The program prints `status? from 127.0.0.1:` followed by the sender's port.

The framer and receiver below take `ExStream*`, so they would serve an `ExSerial` or an `ExSocket` unchanged.

```cpp
#include <ex.h>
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
    ExInitProcess(&loop, "./datagram");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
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
    ExFiniProcess();
    return result;
}
```

The program prints `got: hello` and `got: world`: one datagram carried two packets.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [Back to top](#exdatagram-api) · [API index](README.md)
