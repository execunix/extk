# ExIoOverlap class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExIoOverlap.md)

Use completion-based I/O to keep one read and one write in progress without blocking the calling thread.

[libex2/excu/exoverlap.h](../../../../libex2/excu/exoverlap.h) · [libex2/excu/exoverlap.cpp](../../../../libex2/excu/exoverlap.cpp)

[`ExIoOverlap`](#exiooverlap) · [`Port`](#port) · [`wake`](#wake) · [`read`](#read) · [`write`](#write) · [`cancel`](#cancel) · [`isReading`](#isreading) · [`ExIoOverlapWin32`](#exiooverlapwin32)

## ExIoOverlap

Create an engine over a port.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExIoOverlap(Port& port) noexcept;
~ExIoOverlap() noexcept;

static constexpr size_t Chunk = 16U * 1024U;
static constexpr int32 EndOfStream = -1;
enum Op : uint8 { Read = 0, Write = 1 };
```

**Arguments**

- `port` — OS side that starts the operations. It must outlive the engine.

**Library**

`libec2` / `libex2`

**Description**

[ExStream](ExStream.md#adopt) uses this engine for Windows files, pipes, and serial ports. The engine exposes completion-based I/O as nonblocking `read()` and `write()` calls. One read and one write can run concurrently, each with a separate `Chunk`-byte staging buffer. The caller can move its own buffers while the OS uses the staging buffers. File offsets advance by the number of bytes transferred. Pipes and devices ignore offsets.

The engine holds no OS objects. A [Port](#port) starts the operations and reports how they ended, so the same logic runs over Win32 overlapped I/O in [ExIoOverlapWin32](#exiooverlapwin32) and over a fake port in tests on any platform. The two operations share one event, which the port sets when either finishes. The owner's watch waits on that event and calls [wake()](#wake).

The destructor does not stop the operations in flight. Call [cancel()](#cancel) before closing the handle. Use the engine on one thread.

**Returns**

No return value.

**Classification**

I/O. Use on the thread of the owner's watch.

**See also**

[`ExIoOverlap::Port`](#port) · [`ExStream`](ExStream.md) · [`ExIoHandle::getModel`](ExIoHandle.md#getmodel) · [Examples](#examples)

## Port

Implement the operating system’s I/O operations for the engine.

**Synopsis**

```cpp
#include <extk2.h>

class ExIoOverlap::Port {
public:
    virtual ~Port() noexcept;
    virtual int32 start(Op op, void* buffer, size_t size, uint64 offset) noexcept = 0;
    virtual bool finished(Op op) noexcept = 0;
    virtual int32 result(Op op, size_t& count) noexcept = 0;
    virtual void cancel() noexcept = 0;
    virtual void signal() noexcept = 0;
    virtual void unsignal() noexcept = 0;
    virtual void wait() noexcept = 0;
};
```

**Arguments**

- `op` — Operation to start or check, either `Read` or `Write`.
- `buffer` — Destination for a read or source for a write.
- `size` — Number of bytes requested in one operation.
- `offset` — Starting byte offset in the file.
- `count` — Output variable for the number of bytes transferred, set by `result()`.

**Library**

`libec2` / `libex2`

**Description**

An operation returns `0`, `EndOfStream`, or an `errno` value. On a read, `EndOfStream` indicates a closed pipe or the end of a file. On a write, the engine treats `EndOfStream` as `EPIPE`.

- `start()` starts the `op` operation on `buffer`. It returns `0` if the operation is pending or has already completed. Call `finished()` to distinguish these cases. If the operation fails immediately, `start()` returns the failure code. Starting an operation may reset the shared event, as `ReadFile()` and `WriteFile()` do.
- `finished()` is `true` once a started operation has finished.
- `result()` gives the result of a finished operation, with the bytes it moved in `count`.
- `cancel()` asks the OS to stop every operation in flight. The engine then calls `unsignal()` and `wait()` until both have finished.
- `signal()` and `unsignal()` set and reset the shared event. `wait()` blocks until the event is set or a short while passes.

**Returns**

`start()` and `result()` return an operation result. `finished()` returns `true` if the operation has completed and `false` if it is still pending. The other functions have no return value.

**Classification**

I/O. The engine calls these on its own thread.

**See also**

[`ExIoOverlapWin32`](#exiooverlapwin32) · [`ExIoOverlap::cancel`](#cancel) · [Examples](#examples)

## wake

Act on the shared event.

**Synopsis**

```cpp
#include <extk2.h>

int32 wake() noexcept;
void collect() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Call `wake()` when the watch reports the shared event. It resets the event, takes the results of the operations that finished, and posts the rest of a short write. Then act on everything ready: read while no read is in flight, and write while no write is in flight. [ExStream::onOverlapped()](ExStream.md#derived-streams) passes `EPOLLIN` and `EPOLLOUT` to `onReady()` for these.

`collect()` takes the results without touching the event; `read()` and `write()` call it. Results taken outside `wake()` set the event again when the next operation starts, so the owner still learns of input that waits or of a write that made room.

**Returns**

`wake()` returns `0`, or the `errno` value of a failed write. After a failed write the output cannot continue in order, so close the handle.

**Classification**

I/O. Use on the thread of the owner's watch.

**See also**

[`ExIoOverlap::read`](#read) · [`ExIoOverlap::write`](#write) · [`ExIoOverlap::isReading`](#isreading)

## read

Take input without blocking.

**Synopsis**

```cpp
#include <extk2.h>

int64 read(void* buffer, size_t size) noexcept;
void setZeroReadEof(bool on) noexcept;
```

**Arguments**

- `buffer` — Destination of at least `size` bytes.
- `size` — Most bytes to copy.

**Library**

`libec2` / `libex2`

**Description**

Returns data from the last read and starts the next read once the caller has taken all the data. By default, a zero-byte read ends the stream. For devices that return zero bytes on timeout, such as Windows serial ports, `setZeroReadEof(false)` lets the engine start another read. If several reads return zero in one call, the engine signals the event and returns `-EAGAIN`. The watch then invokes the callback again.

**Returns**

The byte count, `0` at the end of the stream, `-EAGAIN` while a read is in flight, or the negated `errno` value of a failed read. Reading goes on after an error.

**Classification**

I/O. Use on the thread of the owner's watch.

**See also**

[`ExIoOverlap::wake`](#wake) · [`ExStream::read`](ExStream.md#read)

## write

Post output without blocking.

**Synopsis**

```cpp
#include <extk2.h>

int64 write(const void* data, size_t size) noexcept;
```

**Arguments**

- `data` — Bytes to write.
- `size` — Byte count. Up to `Chunk` bytes are taken.

**Library**

`libec2` / `libex2`

**Description**

Copies up to `Chunk` bytes into the staging buffer and posts them. A short write keeps the rest, which the next `wake()` or `write()` posts before anything new. A write that completes with zero bytes counts as `EIO` to prevent endless retries when the device accepts no data.

**Returns**

The count taken, `0` for `size` 0, `-EAGAIN` while a write is in flight or its rest waits, or the negated `errno` value of an earlier or immediate failure. A later failure is reported by `wake()` or the next `write()`.

**Classification**

I/O. Use on the thread of the owner's watch.

**See also**

[`ExIoOverlap::hasOutput`](#isreading) · [`ExStream::write`](ExStream.md#write)

## cancel

Stop the operations in flight.

**Synopsis**

```cpp
#include <extk2.h>

void cancel() noexcept;
void reset() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

`cancel()` asks the port to stop the operations in flight, waits until the OS lets go of the staging buffers, and forgets all state, including the file offsets and the end of the stream. Call it before closing the handle. With nothing in flight, the OS is not asked.

`reset()` forgets all state without asking the OS. Use it only for a handle already closed or never used.

**Returns**

No return value.

**Classification**

I/O. May block briefly while the OS completes the cancellation.

**See also**

[`ExIoOverlap::Port`](#port) · [`ExStream::close`](ExStream.md#close)

## isReading

Check what is in flight.

**Synopsis**

```cpp
#include <extk2.h>

bool isReading() const noexcept;
bool isWriting() const noexcept;
bool hasOutput() const noexcept;
Port& getPort() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

`isReading()` and `isWriting()` tell whether a read or a write is in flight. `hasOutput()` is also `true` while the rest of a short write waits; [ExStream](ExStream.md#flushandclose) waits for it before `Drained` and before `flushAndClose()` closes.

**Returns**

The state, or the port the engine was created with.

**Classification**

I/O. Use on the thread of the owner's watch.

**See also**

[`ExIoOverlap::wake`](#wake)

## ExIoOverlapWin32

Run the engine over a Windows handle.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
class ExIoOverlapWin32 final : public ExIoOverlap::Port {
public:
    ExIoOverlapWin32() noexcept;
    void bind(ExIoFd handle, ExIoFd event) noexcept;
};
#endif
```

**Arguments**

- `handle` — File, pipe, or device handle opened with `FILE_FLAG_OVERLAPPED`.
- `event` — Manual-reset event that both `OVERLAPPED` structures signal.

**Library**

`libec2` / `libex2`, Windows only.

**Description**

Starts reads and writes with `ReadFile()` and `WriteFile()` and collects them with `GetOverlappedResult()`. `ERROR_HANDLE_EOF` and `ERROR_BROKEN_PIPE` on a read become `EndOfStream`; other errors become `errno` values. `cancel()` calls `CancelIoEx()` for the port's own two operations only, so a connect pending on the same named pipe is left alone. Call `bind()` with no operation in flight. ExStream binds its port after `attach()` creates the event.

**Returns**

No return value.

**Classification**

I/O. Windows only.

**See also**

[`ExIoOverlap::Port`](#port) · [`ExIoFifo`](ExIoFifo.md)

## Examples

The in-memory port in this example completes each operation immediately. The engine reads a string from the port eight bytes at a time and writes it back.

```cpp
#include <extk2.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

// Every operation finishes as it starts.
struct MemoryPort final : ExIoOverlap::Port {
    std::string source;  // what reads return
    std::string sink;    // what writes store
    size_t moved[2] = {};

    int32 start(ExIoOverlap::Op op, void* buffer, size_t size, uint64 offset) noexcept override {
        if (op == ExIoOverlap::Read) {
            if (offset >= source.size()) {
                return ExIoOverlap::EndOfStream;
            }
            moved[op] = std::min<size_t>(size, source.size() - offset);
            std::memcpy(buffer, source.data() + offset, moved[op]);
        } else {
            sink.append(static_cast<const char*>(buffer), size);
            moved[op] = size;
        }
        return 0;
    }
    bool finished(ExIoOverlap::Op) noexcept override { return true; }
    int32 result(ExIoOverlap::Op op, size_t& count) noexcept override {
        count = moved[op];
        return 0;
    }
    void cancel() noexcept override {}
    void signal() noexcept override {}
    void unsignal() noexcept override {}
    void wait() noexcept override {}
};

int main() {
    MemoryPort port;
    port.source = "hello, overlapped";
    ExIoOverlap io(port);
    std::string text;
    char buffer[8];
    for (;;) {
        const int64 n = io.read(buffer, sizeof(buffer));
        if (n > 0) {
            text.append(buffer, static_cast<size_t>(n));
        } else if (n == 0) {
            break; // end of stream
        } else if (n == -EAGAIN) {
            (void)io.wake(); // a watch would call this on the event
        } else {
            return 1;
        }
    }
    std::printf("read \"%s\"\n", text.c_str());
    (void)io.write(text.data(), text.size());
    const int32 error = io.wake();
    std::printf("wrote %zu bytes, error %d, output %d\n", port.sink.size(),
                static_cast<int>(error), io.hasOutput() ? 1 : 0);
    return 0;
}
```

The program prints `read "hello, overlapped"` and `wrote 17 bytes, error 0, output 0`.

[overlap.cpp](../../../../libex2/exux/tests/overlap.cpp) · [Back to top](#exiooverlap-class) · [API index](README.md)
