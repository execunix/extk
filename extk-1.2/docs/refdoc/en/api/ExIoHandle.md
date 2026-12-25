# ExIoHandle API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExIoHandle.md)

Own one OS descriptor on an `ExWatch` and report its I/O events to one linked receiver.

[libex2/exstream.h](../../../../libex2/exstream.h) · [libex2/exstream.cpp](../../../../libex2/exstream.cpp)

[`ExIoEvent`](#exioevent) · [`link`](#link) · [`close`](#close) · [`isOpen`](#isopen) · [`getError`](#geterror) · [`getHandle`](#gethandle) · [`getWatch`](#getwatch) · [`lifetime`](#lifetime) · [`setWaitTimeout`](#setwaittimeout) · [`getModel`](#getmodel) · [Derived handles](#derived-handles)

## ExIoEvent

Describe an event reported to the receiver of a handle.

**Synopsis**

```cpp
#include <ex.h>

struct ExIoEvent {
    enum : uint32 {
        Opened   = 0x01U,
        Readable = 0x02U,
        Drained  = 0x04U,
        Closed   = 0x08U,
        Failed   = 0x10U,
        Timeout  = 0x20U,
        Dropped  = 0x40U,
    };
    uint32 type;
    int32 error;
    size_t size;
};
```

**Library**

`libex2`

**Description**

`type` holds one of the following values. `error` holds the `errno` value for `Failed`, the reason for `Dropped`, and `0` otherwise. `size` holds, for `Readable` on a stream, the number of bytes `read()` can return: all buffered input, or the packet size when a [framer](ExStream.md#linkframer) splits the input. For `Dropped` it holds the number of bytes discarded. It is `0` otherwise.

| Value | Reported when |
| --- | --- |
| `Opened` | A pending connect completed. Output written before this event is sent next. |
| `Readable` | A stream buffered new input or completed a packet, or a server has a waiting connection. |
| `Drained` | Output queued by `write()` has been written. A write that completes immediately reports nothing. |
| `Closed` | The peer closed the stream, or `flushAndClose()` finished. Buffered input stays readable. |
| `Failed` | An I/O error closed the handle. |
| `Timeout` | No event came from the watch for the [wait timeout](#setwaittimeout). Repeats while the handle stays idle. |
| `Dropped` | A stream discarded data it could not deliver or send: `EMSGSIZE` for a packet that can never complete, `EBADMSG` for the unframed rest of a datagram, `ENOMSG` for a datagram stream without a framer, or the `errno` value of a queued datagram the OS refused. The stream stays open. |

Events report only work that completes later. A call that fails immediately returns `false` and leaves the `errno` value in `getError()` without reporting `Failed`.

**Classification**

I/O. Read in the receiver during the callback.

**See also**

[`ExIoHandle::link`](#link) · [`ExStream::read`](ExStream.md#read) · [`ExServer::accept`](ExServer.md#accept) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [Examples](#examples)

## link

Link the receiver that handles the events of this handle.

**Synopsis**

```cpp
#include <ex.h>

template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));
```

**Arguments**

- `life` — Token that ends the link when it expires. The first form uses `receiver->lifetime()`.
- `receiver` — Object whose member function handles the events.
- `method` — Member function that receives the handle as `W*` and the event as `ExIoEvent*`. `W` must be the class of this handle or one of its bases.

**Library**

`libex2`

**Description**

A handle has one receiver. A new link replaces the previous one, and handles returned for the previous link report `false` from `linked()`. The link ends when the token expires, when `unlink()` is called on any copy of the handle, or when the receiver returns `Ex_Remove`. The receiver may close or destroy the handle during the callback. An object other than a widget can provide `lifetime()` with an [ExLife](ExLife.md) member, as in the [example](#examples).

**Returns**

An `ExLink` for the new link. Returns an empty handle if `receiver` or `method` is null or the token has already expired. The previous link remains in that case.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExLink::unlink`](ExLink.md#unlink) · [`ExWidget::link`](ExWidget.md#link) · [`ExIoEvent`](#exioevent) · [Examples](#examples)

## close

Release the descriptor at once.

**Synopsis**

```cpp
#include <ex.h>

virtual void close() noexcept;
```

**Library**

`libex2`

**Description**

Removes the descriptor from the watch and closes it. No event is reported. The receiver link stays, so the handle reports events again after it is opened. `ExStream` also drops pending output and keeps buffered input. Destroying the handle closes it in the same way. Destroy every handle before its watch.

**Returns**

None.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExStream::flushAndClose`](ExStream.md#flushandclose) · [`ExIoHandle::isOpen`](#isopen) · [Examples](#examples)

## isOpen

Check whether the handle owns a descriptor.

**Synopsis**

```cpp
#include <ex.h>

bool isOpen() const noexcept;
```

**Library**

`libex2`

**Description**

Becomes `false` after `close()`, after a `Closed` or `Failed` event, and after a failed open.

**Returns**

`true` if the handle owns a descriptor.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoHandle::close`](#close)

## getError

Return the `errno` value of the last failure.

**Synopsis**

```cpp
#include <ex.h>

int32 getError() const noexcept;
```

**Library**

`libex2`

**Description**

Read it after a call returns `false` or `-1`, or after a `Failed` event. A successful open clears it. Windows error codes are translated to the nearest `errno` value.

**Returns**

An `errno` value such as `ECONNREFUSED`, `ENOBUFS`, or `EAGAIN`, or `0`.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExIoEvent`](#exioevent) · [`ExStream::write`](ExStream.md#write)

## getHandle

Return the descriptor owned by the handle.

**Synopsis**

```cpp
#include <ex.h>

ExIoFd getHandle() const noexcept;
```

**Library**

`libex2`

**Description**

Use the value for OS calls that the class does not wrap, such as `ioctl()`. Do not close it or register it with `ExWatch::ioAdd()`; the handle manages both.

**Returns**

The descriptor, or `ExIoFdNone` if the handle is closed.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExIoHandle::isOpen`](#isopen)

## getWatch

Return the watch that dispatches the events of the handle.

**Synopsis**

```cpp
#include <ex.h>

ExWatch* getWatch() const noexcept;
```

**Library**

`libex2`

**Description**

Open functions take the watch as an argument. A null argument selects `exWatchLast`.

**Returns**

The watch of the last successful open, or `nullptr`.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExWatch`](ExWatch.md) · [`ExServer::accept`](ExServer.md#accept)

## lifetime

Return a token that expires when the handle is destroyed.

**Synopsis**

```cpp
#include <ex.h>

ExWeakLife lifetime() const;
```

**Library**

`libex2`

**Description**

Use the token when the handle itself receives events from another handle or widget.

**Returns**

An `ExWeakLife` for the handle.

**Classification**

Lifetime management. Call on the thread of the handle's watch.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExIoHandle::link`](#link)

## setWaitTimeout

Run the wait procedure when the handle stays idle.

**Synopsis**

```cpp
#include <ex.h>

void setWaitTimeout(uint32 ms);
uint32 getWaitTimeout() const noexcept;
```

**Arguments**

- `ms` — Idle time in milliseconds. `0` turns the timer off.

**Library**

`libex2`

**Description**

After `ms` milliseconds in which no data moved, the handle runs its wait procedure, and again every `ms` while it stays idle. Data read from or written to the OS, a completed connect, and an incoming connection restart the count, so steady traffic never reaches the timeout. A wakeup that moves nothing does not restart it, and neither does input the receiver leaves in a full buffer while the peer keeps sending. A transfer only records a new deadline; the timer that wakes before the deadline sleeps again for the rest, so traffic costs one clock read per transfer. The default wait procedure reports `Timeout` to the receiver, which may close or destroy the handle there. The setting survives `close()` and applies again when the handle is opened; the timer runs only while the handle is open. A [derived handle](#derived-handles) can replace the wait procedure.

**Returns**

`getWaitTimeout()` returns the setting in milliseconds, or `0`.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExIoEvent`](#exioevent) · [`ExTimer`](ExTimer.md) · [Derived handles](#derived-handles)

## getModel

Return how the watch reports the handle.

**Synopsis**

```cpp
#include <ex.h>

enum Model : uint8 {
    Readiness,
    Overlapped,
};

Model getModel() const noexcept;
```

**Library**

`libex2`

**Description**

`Readiness` handles are reported when they can be read or written: every descriptor on Linux and sockets on Windows, where the watch waits on an event set by `WSAEventSelect()`. `Overlapped` handles are reported when an operation finishes: files, pipes, and serial ports on Windows, opened with `FILE_FLAG_OVERLAPPED`. The model is set when the handle is opened and does not change the receiver's events.

**Returns**

The model of the last open. A handle that was never opened returns `Readiness`.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExStream::adopt`](ExStream.md#adopt) · [`ExSocket::adopt`](ExSocket.md#adopt) · [Derived handles](#derived-handles)

## Derived handles

A derived class installs the procedures the watch calls.

**Synopsis**

```cpp
#include <ex.h>

protected:
    using IoProc = uint32 (ExIoHandle::*)(uint32 events);
    using WaitProc = uint32 (ExIoHandle::*)();

    template <typename D> void setIoProc(uint32 (D::*proc)(uint32)) noexcept;
    template <typename D> void setWaitProc(uint32 (D::*proc)()) noexcept;
    uint32 onWait();
    void touch() noexcept;
    bool attach(ExWatch* watch, ExIoFd handle, uint32 events, Model model);
    bool watchEvents(uint32 events);
    uint32 watchedEvents() const noexcept;
    bool fail(int32 error);
    bool emit(uint32 type, int32 error = 0, size_t size = 0U);
```

**Library**

`libex2`

**Description**

The I/O procedure is a member function of the derived class that the watch calls for each event of the handle. Install it with `setIoProc()`, usually in the constructor; a later call swaps it at once. `events` holds `EPOLLIN`, `EPOLLOUT`, `EPOLLERR`, and `EPOLLHUP` bits for a `Readiness` handle; on Windows the handle translates the socket's network events into these bits first. For an `Overlapped` handle the bits only say that the shared event was set, and the procedure must find out what finished. [ExStream](ExStream.md#derived-streams) installs `onIo()`, and [ExServer](ExServer.md) installs `onAccept()`.

`setWaitProc()` replaces the procedure the [wait timer](#setwaittimeout) runs. The default `onWait()` reports `Timeout`. A derived handle that moves data outside the `ExStream` buffering calls `touch()` to restart the count. `attach()` takes ownership of an open handle and watches it for `events`; on failure it closes the handle. `watchEvents()` changes the events, `fail()` closes the handle and reports `Failed`, and `emit()` calls the receiver. `fail()` and `emit()` return `false` if the receiver destroyed the handle; return at once without touching members in that case.

**Classification**

I/O. Called on the thread of the handle's watch.

**See also**

[`ExStream` derived streams](ExStream.md#derived-streams) · [`ExIoHandle::setWaitTimeout`](#setwaittimeout) · [`ExWatch::ioAdd`](ExWatch.md#ioadd)

## Examples

Read from a pipe on the current thread. A plain object provides `lifetime()` with an `ExLife` member and receives `Readable` and then `Closed`.

```cpp
#include <ex.h>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

// A plain object receives events through its own lifetime token.
struct Printer {
    ExLife life;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onEvent(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            std::printf("read: %s\n", stream->readAll().c_str());
        } else if (event->type == ExIoEvent::Closed) {
            std::printf("closed\n");
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("io");
    ExInitProcess(&loop, "./io");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        int fds[2];
        ExStream reader, writer;
        Printer printer;
        if (pipe2(fds, O_CLOEXEC) == 0 &&
            reader.adopt(&loop, fds[0], ExStream::ReadOnly) &&
            writer.adopt(&loop, fds[1], ExStream::WriteOnly)) {
            const ExLink link = reader.link(&printer, &Printer::onEvent);
            writer.write("hello");
            writer.close(); // the reader sees EOF after the data
            result = link.linked() ? ExMainLoop() : 1;
        }
    }
    loop.leave();
    loop.fini();
    ExFiniProcess();
    return result;
}
```

The program prints `read: hello` and then `closed`. The handles live in an inner block so that they are destroyed before `loop.fini()`.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [Back to top](#exiohandle-api) · [API index](README.md)
