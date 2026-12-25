# ExSocket API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSocket.md)

Connect a nonblocking TCP or local stream socket and exchange data as an `ExStream`.

[libex2/exsocket.h](../../../../libex2/exsocket.h) · [libex2/exsocket.cpp](../../../../libex2/exsocket.cpp)

[`connect`](#connect) · [`adopt`](#adopt) · [`localAddress`](#localaddress) · [`peerAddress`](#peeraddress) · [`setNoDelay`](#setnodelay) · [`setKeepAlive`](#setkeepalive)

`ExSocket` derives from [ExStream](ExStream.md). Read, write, and close it with the functions of that class. A socket accepted by [ExServer::accept](ExServer.md#accept) is already open. Writes use `MSG_NOSIGNAL`, so a closed peer reports `EPIPE` instead of raising `SIGPIPE`.

## connect

Start connecting to an address.

**Synopsis**

```cpp
#include <ex.h>

bool connect(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `address` — IPv4, IPv6, or local address of the server.

**Library**

`libex2`

**Description**

Closes the socket if it is open and starts a nonblocking connect. The socket enters `Opening`; the result arrives later as `Opened` or as `Failed` with an error such as `ECONNREFUSED` or `ETIMEDOUT`. Even a connect that completes at once reports `Opened` from the watch, never from inside this call. Data written before `Opened` is queued and sent after it. To bound the wait, start an [ExTimer](ExTimer.md) and call `close()` when it fires. On Windows the socket selects its events before connecting, and `FD_CONNECT` completes the connect.

**Returns**

`true` if the connect started. Returns `false` with the `errno` value in `getError()` if the address is invalid or the OS rejects the connect at once.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [`ExSockAddr::parse`](ExSockAddr.md#parse) · [Examples](#examples)

## adopt

Take ownership of a connected socket.

**Synopsis**

```cpp
#include <ex.h>

bool adopt(ExWatch* watch, ExIoFd socket);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `socket` — Connected stream socket, such as one end of `socketpair()`. On Windows, a `SOCKET` cast to `ExIoFd`.

**Library**

`libex2`

**Description**

Closes the socket if it is open and registers `socket` as an `Open` stream; no `Opened` event follows. The stream owns the socket afterwards and closes it on failure as well. [ExServer::accept](ExServer.md#accept) uses this function. It hides [ExStream::adopt](ExStream.md#adopt), which on Windows takes overlapped file and pipe handles. On Windows the socket uses the [`Readiness` model](ExIoHandle.md#getmodel) through `WSAEventSelect()`, which also makes it nonblocking.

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
#include <ex.h>

ExSockAddr localAddress() const;
```

**Library**

`libex2`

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
#include <ex.h>

ExSockAddr peerAddress() const;
```

**Library**

`libex2`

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
#include <ex.h>

bool setNoDelay(bool enable);
```

**Library**

`libex2`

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
#include <ex.h>

bool setKeepAlive(bool enable);
```

**Library**

`libex2`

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

```cpp
#include <ex.h>
#include <cstdio>

// Connect to a loopback echo server and print the reply.
struct Echo {
    ExLife life;
    ExServer server;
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
    ExInitProcess(&loop, "./socket");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Echo echo;
        if (echo.server.listen(&loop, ExSockAddr::loopback(0))) {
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
    ExFiniProcess();
    return result;
}
```

The program prints `connected to 127.0.0.1:` followed by the server port, and then `reply: ping`. To connect to another host, replace the server with an address from [ExSockAddr::parse](ExSockAddr.md#parse).

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [Back to top](#exsocket-api) · [API index](README.md)
