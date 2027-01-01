# ExIoFifo class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExIoFifo.md)

Connect two processes with a POSIX FIFO on Linux or a named pipe on Windows.

[libex2/excu/exstream.h](../../../../libex2/excu/exstream.h) · [libex2/excu/exstream.cpp](../../../../libex2/excu/exstream.cpp)

For a console app, link `libec2` and include `<excu2.h>` before other EXTK headers. The example using `ExMainLoop()` below uses `<extk2.h>` and `libex2`.

[`create`](#create) · [`open`](#open) · [`close`](#close) · [`path`](#path) · [Reference for derived streams](#reference-for-derived-streams)

Call [ExStream::prepareBuffers](ExStream.md#preparebuffers) for the required directions before `create()` or `open()`. Each direction defaults to 64 KiB. A read-only server can supply `ExStream::Storage<4096, 0>` and a write-only client `ExStream::Storage<0, 4096>` to reserve 4 KiB only in the direction each uses. On Windows, external storage requires a separate `ExStream::Async` in `Buffers::async` for each handle.

Reopening by the same name reuses the stored path. Prepare paths during initialization because building or changing a path and converting long paths on Windows can allocate.

## create

Create the FIFO and open its server end.

**Synopsis**

```cpp
#include <extk2.h>

bool create(ExWatch* watch, const char* name, uint32 mode = ReadOnly);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `name` — FIFO name, mapped by [path](#path).
- `mode` — `ReadOnly` receives what clients write, `WriteOnly` sends to them, and `ReadWrite` does both on Windows.

**Library**

`libec2` / `libex2`

**Description**

Closes the stream if it is open. On Linux the function makes the FIFO file with mode `0600` unless a FIFO already has the path, and opens it for reading and writing. Holding both ends keeps the stream open while writers come and go, so it never reports `Closed` for a writer that leaves, and a `WriteOnly` server can write before a reader arrives. Closing or destroying the stream removes the file. A path held by another kind of file fails with `EEXIST`.

On Windows the function creates one instance of the named pipe and waits for one client. The stream stays `Opening` until a client connects and then reports `Opened`; output written before is queued. When the client disconnects, the stream reports `Closed`. Call `create()` again for the next client. A second server with the same name fails with `EACCES`.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()` on failure.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExIoFifo::open`](#open) · [`ExStream::write`](ExStream.md#write) · [`ExIoHandle::link`](ExIoHandle.md#link) · [Examples](#examples)

## open

Open the client end of a FIFO that `create()` made.

**Synopsis**

```cpp
#include <extk2.h>

bool open(ExWatch* watch, const char* name, uint32 mode = WriteOnly);
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `name` — FIFO name, mapped by [path](#path).
- `mode` — `WriteOnly` for a `ReadOnly` server, `ReadOnly` for a `WriteOnly` server.

**Library**

`libec2` / `libex2`

**Description**

Opens the path as [ExStream::open](ExStream.md#open) does; this function hides that one. A missing FIFO fails with `ENOENT`. On Linux, `WriteOnly` fails with `ENXIO` while nobody reads the FIFO, which a server end from `create()` always does. On Windows the call fails with `EBUSY` while the pipe instance serves another client.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()` on failure.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExIoFifo::create`](#create) · [`ExStream::open`](ExStream.md#open) · [Examples](#examples)

## close

Close the stream and remove the FIFO file it created.

**Synopsis**

```cpp
#include <extk2.h>

void close() noexcept override;
```

**Library**

`libec2` / `libex2`

**Description**

Closes the stream as [ExStream::close](ExStream.md#close) does. On Windows, the server first cancels any pending wait for a client. On Linux, the stream removes only the FIFO file it created with `create()`. Closing the client end leaves the FIFO file in place. The destructor follows the same steps.

**Returns**

No return value.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExIoFifo::create`](#create) · [`ExStream::flushAndClose`](ExStream.md#flushandclose)

## path

Return the OS path for a FIFO name.

**Synopsis**

```cpp
#include <extk2.h>

static std::string path(const char* name);
const std::string& getPath() const noexcept;
```

**Arguments**

- `name` — FIFO name.

**Library**

`libec2` / `libex2`

**Description**

A name without `/` or `\` maps to `/tmp/<name>` on Linux and `\\.\pipe\<name>` on Windows, so the same name works on both. Other names are used as given. `getPath()` returns the path of the last `create()` or `open()`.

**Returns**

`path()` returns the FIFO path, or an empty string if `name` is `nullptr` or points to an empty string.

**Classification**

Any thread.

**See also**

[`ExIoFifo::create`](#create) · [`ExIoFifo::open`](#open)

## Reference for derived streams

How `ExIoFifo` uses the [hooks of ExStream](ExStream.md#derived-streams).

**Synopsis**

```cpp
#include <extk2.h>

protected:
    int32 completeOpen() override;
private:
    uint32 onFifo(uint32 events);
```

**Arguments**

- `events` — Bitmask of I/O events from the watch.

**Library**

`libec2` / `libex2`

**Description**

`create()` opens the OS handle itself and passes it to `begin()`. On Linux it passes `pending` as `false`, so the stream is `Open` at once. On Windows it passes `true` with the `Overlapped` model and starts `ConnectNamedPipe()` on the stream's shared event.

The constructor registers `onFifo()` with [`setIoProc()`](ExIoHandle.md#derived-handles). On Windows, `onFifo()` resets the event before checking whether the connection has completed. Once it has, `onFifo()` saves the result and calls `ExStream::onIo()`. With no write in progress, the stream treats the handle as writable and calls `completeOpen()` to check the result. On Linux, `onFifo()` only calls `onIo()`. The `ExIoFifo` destructor calls `close()` directly to finish cleaning up the FIFO.

**Returns**

`completeOpen()` returns `0` on success or an `errno` code on failure. The stream reports `Opened` or `Failed` accordingly. `onFifo()` returns `Ex_Continue` while the connection is pending and the result of `onIo()` otherwise.

**Classification**

I/O. Called on the thread of the stream's watch.

**See also**

[`ExStream` derived streams](ExStream.md#derived-streams) · [`ExIoHandle` derived handles](ExIoHandle.md#derived-handles)

## Examples

One process creates a FIFO, opens it as a client, and reads what the client writes. The same code runs on Windows with a named pipe.

The example gives each end separate storage. Calling `link()`, calling `readAll()`, and appending to a string can allocate.

```cpp
#include <extk2.h>
#include <cstdio>
#include <string>

// Collects what writers send to the FIFO.
struct Logger {
    ExLife life;
    std::string text;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onEvent(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            text += stream->readAll();
            if (text.find('\n') != std::string::npos) {
                std::printf("got: %s", text.c_str());
                ExQuitMainLoop();
            }
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("fifo");
    if (!ExModule::init(&loop, "./fifo")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        // Both ends live in one process here; normally they are two.
        ExStream::Storage<4096, 0> rx;
        ExStream::Storage<0, 4096> tx;
        auto input = rx.buffers();
        auto output = tx.buffers();
#ifdef WIN32
        ExStream::Async serverIo, clientIo;
        input.async = &serverIo;
        output.async = &clientIo;
#endif
        ExIoFifo server, client;
        Logger logger;
        if (server.prepareBuffers(input) && client.prepareBuffers(output) &&
            server.create(&loop, "extk-fifo-example") &&
            client.open(&loop, "extk-fifo-example")) {
            std::printf("path: %s\n", server.getPath().c_str());
            server.link(&logger, &Logger::onEvent);
            client.write("hello\n"); // on Windows queued until Opened
            result = ExMainLoop();
        }
    } // closing the server removes the FIFO file
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

The program prints `path: /tmp/extk-fifo-example` and then `got: hello`, and removes the FIFO file before it exits.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exiofifo-class) · [API index](README.md)
