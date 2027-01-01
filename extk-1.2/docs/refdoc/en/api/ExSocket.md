# ExSocket class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSocket.md)

Connect a nonblocking TCP or local stream socket, then exchange data with the `ExStream` read and write functions.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

For a console app, link `libec2` and include `<excu2.h>` before other EXTK headers. The example using `ExMainLoop()` below uses `<extk2.h>` and `libex2`.

[`connect`](#connect) · [`adopt`](#adopt) · [`localAddress`](#localaddress) · [`peerAddress`](#peeraddress) · [`setNoDelay`](#setnodelay) · [`setKeepAlive`](#setkeepalive)

`ExSocket` derives from [ExStream](ExStream.md). Read, write, and close it with the functions of that class. A socket accepted by [ExServer::accept](ExServer.md#accept) is already open. Writes use `MSG_NOSIGNAL`, so a closed peer reports `EPIPE` instead of raising `SIGPIPE`.

## connect

Start connecting to an address.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t DefaultSocketOutputCapacity = 256U * 1024U;

bool connect(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `address` — IPv4, IPv6, or local address of the server.

**Library**

`libec2` / `libex2`

**Description**

Closes any open socket and starts a nonblocking connection. The socket enters `Opening`. Even if the connection completes immediately, the watch reports `Opened` later. If the pending connection fails, the watch reports `Failed` with an error such as `ECONNREFUSED` or [`EX_TIMEDOUT`](ExIoHandle.md#exioevent). The socket queues data written before `Opened` and sends it once connected. To limit the wait, start an [ExTimer](ExTimer.md) and call `close()` when it expires. On Windows, the socket selects events before connecting and checks the result on `FD_CONNECT`.

The default input and output rings share one 320 KiB allocation, with 64 KiB for input and 256 KiB for output. To choose capacities, prepare both directions with [prepareBuffers](ExStream.md#preparebuffers) before `connect()`, [adopt](#adopt), or [ExServer::accept](ExServer.md#accept). When supplying `ExStream::Storage<In, Out>`, dedicate one instance to each socket and keep it alive until socket destruction. Windows sockets do not need `Async`.

On Windows, `connect()` creates the socket with both `WSA_FLAG_OVERLAPPED` and `WSA_FLAG_NO_HANDLE_INHERIT`. The watch still uses `WSAEventSelect()` and the [Readiness model](ExIoHandle.md#getmodel). After `FD_CONNECT` completes the connection, a change to the event mask triggers one retry for each selected direction.

**Returns**

Returns `true` when the connection attempt starts. Returns `false` if the address is invalid or the OS immediately rejects the connection. In that case, no `Failed` event follows, so check `getError()` for the `errno` value.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [`ExSockAddr::parse`](ExSockAddr.md#parse) · [Examples](#examples)

## adopt

Take ownership of a connected socket.

**Synopsis**

```cpp
#include <extk2.h>

bool adopt(ExWatch* watch, ExIoFd socket);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `socket` — Connected stream socket, such as one end of `socketpair()`. On Windows, a `SOCKET` cast to `ExIoFd`.

**Library**

`libec2` / `libex2`

**Description**

Closes any open socket and registers `socket` as an `Open` stream. No `Opened` event follows. The stream takes ownership of the socket and closes it even if registration fails. [ExServer::accept](ExServer.md#accept) calls this function. This overload hides [ExStream::adopt](ExStream.md#adopt), which accepts overlapped file and pipe handles on Windows. On Windows, the socket uses the [`Readiness` model](ExIoHandle.md#getmodel) with `WSAEventSelect()`, which also switches it to nonblocking mode.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()` on failure.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExServer::accept`](ExServer.md#accept) · [`ExSocket::connect`](#connect)

## localAddress

Return the local address of the socket.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr localAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

After a connect starts, the address includes the port chosen by the OS.

**Returns**

The address, or an invalid address if the socket is closed.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExSocket::peerAddress`](#peeraddress)

## peerAddress

Return the address of the connected peer.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr peerAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

Valid after `Opened`, and at once for a socket returned by `ExServer::accept()`.

**Returns**

The address, or an invalid address if the socket is not connected.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExSockAddr::toString`](ExSockAddr.md#tostring) · [Examples](#examples)

## setNoDelay

Turn off Nagle's algorithm for a TCP socket.

**Synopsis**

```cpp
#include <extk2.h>

bool setNoDelay(bool enable);
```

**Arguments**

- `enable` — Set to `true` to enable `TCP_NODELAY` or `false` to disable it.

**Library**

`libec2` / `libex2`

**Description**

With `enable` set, small writes are sent at once instead of being combined. Use it for request and response protocols with short messages.

**Returns**

`true` on success. Returns `false` with `EBADF` for a closed socket or the error from the OS, for example for a local socket.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExSocket::setKeepAlive`](#setkeepalive)

## setKeepAlive

Send TCP keepalive probes on an idle connection.

**Synopsis**

```cpp
#include <extk2.h>

bool setKeepAlive(bool enable);
```

**Arguments**

- `enable` — Set to `true` to enable `SO_KEEPALIVE` or `false` to disable it.

**Library**

`libec2` / `libex2`

**Description**

A peer that disappears without closing the connection is then reported as `Failed` after the system keepalive timeout.

**Returns**

`true` on success. Returns `false` with `EBADF` for a closed socket or the error from the OS.

**Classification**

I/O. Call on the thread of the socket's watch.

**See also**

[`ExSocket::setNoDelay`](#setnodelay)

## Examples

Run a loopback echo server and a client on the same watch. The client writes `ping` before the connection opens; the data is sent after `Opened`.

Each socket has 4 KiB of caller storage in each direction. The example uses `link()`, `readAll()`, and `toString()`, which can allocate.

```cpp
#include <extk2.h>
#include <cstdio>

// Connect to a loopback echo server and print the reply.
struct Echo {
    ExLife life;
    ExServer server;
    ExStream::Storage<4096, 4096> peerStorage, clientStorage;
    ExSocket peer, client;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onServer(ExServer* source, ExIoEvent*) {
        if (source->accept(peer)) {
            peer.link(this, &Echo::onPeer);
        }
        return Ex_Continue;
    }
    uint32 onPeer(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            stream->write(stream->readAll()); // echo
        }
        return Ex_Continue;
    }
    uint32 onClient(ExStream* stream, ExIoEvent* event) {
        switch (event->type) {
        case ExIoEvent::Opened:
            std::printf("connected to %s\n", client.peerAddress().toString().c_str());
            break;
        case ExIoEvent::Readable:
            std::printf("reply: %s\n", stream->readAll().c_str());
            ExQuitMainLoop();
            break;
        case ExIoEvent::Failed:
            std::printf("failed: errno %d\n", event->error);
            ExQuitMainLoop();
            break;
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("socket");
    if (!ExModule::init(&loop, "./socket")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Echo echo;
        if (echo.peer.prepareBuffers(echo.peerStorage.buffers()) &&
            echo.client.prepareBuffers(echo.clientStorage.buffers()) &&
            echo.server.listen(&loop, ExSockAddr::loopback(0))) {
            echo.server.link(&echo, &Echo::onServer);
            echo.client.link(&echo, &Echo::onClient);
            if (echo.client.connect(&loop, echo.server.localAddress())) {
                echo.client.write("ping"); // queued until Opened
                result = ExMainLoop();
            }
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

The program prints `connected to 127.0.0.1:` followed by the server port, and then `reply: ping`. To connect to another host, replace the server with an address from [ExSockAddr::parse](ExSockAddr.md#parse).

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exsocket-class) · [API index](README.md)
