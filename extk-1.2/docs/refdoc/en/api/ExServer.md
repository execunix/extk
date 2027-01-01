# ExServer class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExServer.md)

Listen on a TCP or local socket address. After accepting a connection, use an `ExSocket` to exchange data.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

[`listen`](#listen) · [`accept`](#accept) · [`localAddress`](#localaddress)

`ExServer` derives from [ExIoHandle](ExIoHandle.md). Its receiver gets `Readable` for each waiting connection and `Failed` if the listening socket fails.

## listen

Bind a listening socket to an address.

**Synopsis**

```cpp
#include <extk2.h>

bool listen(ExWatch* watch, const ExSockAddr& address, int32 backlog = 16);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `address` — Address to listen on. Port `0` lets the OS choose a free port.
- `backlog` — Number of connections the OS keeps waiting before `accept()`.

**Library**

`libec2` / `libex2`

**Description**

Closes the server if it is open. On Linux, TCP addresses use `SO_REUSEADDR` so that a restarted server can bind again at once; Windows skips it, because there it would let another socket take the port. For a local address, remove a stale socket file first; the function does not delete files. The server installs `onAccept()` as its [I/O procedure](ExIoHandle.md#derived-handles), which reports `Readable` for each waiting connection.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()`, for example `EADDRINUSE`.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExServer::accept`](#accept) · [`ExSockAddr::anyIPv4`](ExSockAddr.md#anyipv4) · [Examples](#examples)

## accept

Hand one waiting connection to a socket.

**Synopsis**

```cpp
#include <extk2.h>

bool accept(ExSocket& socket, ExWatch* watch = nullptr);
```

**Arguments**

- `socket` — Socket that receives the connection. If it is open, it is closed first.
- `watch` — Watch for the new socket. `nullptr` selects the server's watch.

**Library**

`libec2` / `libex2`

**Description**

Call `accept()` in the callback that receives `Readable`. On success the socket is already open, so no `Opened` event follows. Link the socket’s receiver immediately to catch the first data. If the callback returns without accepting the connection, the server accepts and closes it to prevent repeated wakeups.

**Returns**

`true` on success. Returns `false` with `EAGAIN` when no connection is waiting, or the `errno` value of the failure. The value is available from the server's `getError()`.

**Classification**

I/O. Call on the thread of the server's watch.

**See also**

[`ExSocket`](ExSocket.md) · [`ExIoHandle::link`](ExIoHandle.md#link) · [Examples](#examples)

## localAddress

Return the address the server listens on.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr localAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

After `listen()` with port `0`, the address includes the port chosen by the OS.

**Returns**

The address, or an invalid address if the server is closed.

**Classification**

I/O. Call on the thread of the server's watch.

**See also**

[`ExSockAddr::getPort`](ExSockAddr.md#getport)

## Examples

Greet each client and close its connection after the greeting is sent. The server keeps accepted sockets in a vector; `flushAndClose()` closes each one once its output is written.

```cpp
#include <extk2.h>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

// Greet every client, then close its connection after the greeting is sent.
struct Greeter {
    ExLife life;
    ExServer server;
    std::vector<std::unique_ptr<ExSocket>> clients;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onServer(ExServer* source, ExIoEvent*) {
        auto client = std::make_unique<ExSocket>();
        if (source->accept(*client)) {
            client->write("hello " + client->peerAddress().toString() + "\n");
            client->flushAndClose();
            clients.push_back(std::move(client));
        }
        return Ex_Continue;
    }
};

struct Visitor {
    ExLife life;
    ExSocket socket;
    std::string text;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onSocket(ExStream* stream, ExIoEvent* event) {
        text += stream->readAll();
        if (event->type == ExIoEvent::Closed || event->type == ExIoEvent::Failed) {
            std::printf("%s", text.c_str());
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("server");
    if (!ExModule::init(&loop, "./server")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Greeter greeter;
        Visitor visitor;
        if (greeter.server.listen(&loop, ExSockAddr::loopback(0))) {
            greeter.server.link(&greeter, &Greeter::onServer);
            visitor.socket.link(&visitor, &Visitor::onSocket);
            if (visitor.socket.connect(&loop, greeter.server.localAddress())) {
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

The program prints `hello 127.0.0.1:` followed by the client port. A long-running server should also remove closed sockets from the vector, for example in a receiver linked to each one.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exserver-class) · [API index](README.md)
