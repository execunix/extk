# ExIoHandle class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExIoHandle.md)

`ExIoHandle` owns one OS descriptor registered with an `ExWatch`. It forwards the descriptor’s I/O events to a single receiver.

[libex2/excu/exstream.h](../../../../libex2/excu/exstream.h) · [libex2/excu/exstream.cpp](../../../../libex2/excu/exstream.cpp)

For a console app, link `libec2` and include `<excu2.h>` before other EXTK headers. The examples using `ExMainLoop()` below use `<extk2.h>` and `libex2`.

[`ExIoEvent`](#exioevent) · [`link`](#link) · [`linkDirect`](#link) · [`unlinkReceiver`](#link) · [`close`](#close) · [`isOpen`](#isopen) · [`getError`](#geterror) · [`exErrnoFromWin32`](#exerrnofromwin32) · [`exErrnoFromWinsock`](#exerrnofromwin32) · [`exWinsockStartup`](#exerrnofromwin32) · [`getHandle`](#gethandle) · [`getWatch`](#getwatch) · [`lifetime`](#lifetime) · [`setWaitTimeout`](#setwaittimeout) · [`getWaitTimeout`](#setwaittimeout) · [`setExpireTime`](#setexpiretime) · [`getExpireTime`](#setexpiretime) · [`refresh`](#setexpiretime) · [`getModel`](#getmodel) · [Derived handles](#derived-handles)

## ExIoEvent

Describe an event reported to the receiver of a handle.

**Synopsis**

```cpp
#include <extk2.h>

inline constexpr int32 EX_TIMEDOUT = static_cast<int32>(std::errc::timed_out);

struct ExIoEvent {
    enum : uint32 {
        Opened   = 0x01U,
        Readable = 0x02U,
        Drained  = 0x04U,
        Closed   = 0x08U,
        Failed   = 0x10U,
        Timeout  = 0x20U,
        Dropped  = 0x40U,
        Expired  = 0x80U,
    };
    uint32 type;
    int32 error;
    size_t size;
};
```

**Library**

`libec2` / `libex2`

**Description**

Events report only work that completes later. A call that fails immediately returns `false` and leaves the `errno` value in `getError()` without reporting `Failed`.

**Value**

`type` holds one of the following values. `error` holds the `errno` value for `Failed`, the reason for `Dropped`, and `0` otherwise. `size` holds, for `Readable` on a stream, the number of bytes `read()` can return: all buffered input, or the packet size when a [framer](ExStream.md#linkframer) splits the input. For `Dropped`, it holds the number of bytes discarded. When Windows discards a [datagram over the input limit](ExDatagram.md#open), Winsock does not report the original length, so `size` holds the supplied receive buffer size. For other events it is `0`.

When a pending operation fails because it timed out, `type` is `ExIoEvent::Failed` and `error` is `EX_TIMEDOUT`, the platform error code for `std::errc::timed_out`. An idle handle reports `ExIoEvent::Timeout` with `error` set to `0`.

| Value | Reported when |
| --- | --- |
| `Opened` | A pending connect completed. Output written before this event is sent next. |
| `Readable` | A stream buffered new input or completed a packet, or a server has a waiting connection. |
| `Drained` | The local output queue emptied. The peer may still have to receive or process the data. An immediate write reports nothing. |
| `Closed` | The peer closed the stream, or `flushAndClose()` finished. Buffered input stays readable. |
| `Failed` | An I/O error closed the handle. |
| `Timeout` | The handle stayed idle for the [wait timeout](#setwaittimeout). The event repeats while idle. |
| `Dropped` | A stream discarded data it could not deliver or send: `EMSGSIZE` for an incomplete packet that can never fit or an oversized datagram, `EBADMSG` for the unframed rest of a datagram, `ENOMSG` for a datagram stream without a framer, or the `errno` value of a queued datagram the OS refused. The stream stays open. |
| `Expired` | The app did not call `refresh()` within the [expiration interval](#setexpiretime). The event repeats at the same interval until the app calls `refresh()`. |

**Classification**

I/O. Read in the receiver during the callback.

**See also**

[`ExIoHandle::link`](#link) · [`ExStream::read`](ExStream.md#read) · [`ExServer::accept`](ExServer.md#accept) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [Examples](#examples)

## link

Link the receiver that handles the events of this handle.

**Synopsis**

```cpp
#include <extk2.h>

template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
bool linkDirect(A* receiver, uint32 (A::*method)(W*, C*));
void unlinkReceiver() noexcept;
```

**Arguments**

- `life` — Token that ends the link when it expires. The first form uses `receiver->lifetime()`.
- `receiver` — Object whose member function handles the events.
- `method` — Member function that receives the handle as `W*` and the event as `ExIoEvent*`. `W` must be the class of this handle or one of its bases.

**Library**

`libec2` / `libex2`

**Description**

A handle has one receiver. A new link replaces the previous one, and handles returned for the previous link report `false` from `linked()`. The link ends when the token expires, when `unlink()` is called on any copy of the handle, or when the receiver returns `Ex_Remove`. The receiver may close or destroy the handle during the callback. An object other than a widget can provide `lifetime()` with an [ExLife](ExLife.md) member, as in the [example](#examples).

`link()` allocates a link node. `linkDirect()` stores only the receiver address and member function, so it needs neither a `lifetime()` token nor a link node. Both forms use the same receiver slot and keep the link after `close()`. For a direct link, the owner keeps the receiver alive until the last call returns and calls `unlinkReceiver()` before releasing the receiver. Both forms support disconnection with `Ex_Remove`. The [direct link example](ExDatagram.md#examples) shows how to connect the receiver.

**Returns**

An `ExLink` for the new link. Returns an empty handle if `receiver` or `method` is null or the token has already expired. The previous link remains in that case.

`linkDirect()` returns `true` on success. A null receiver or method leaves the existing link intact and returns `false`. `unlinkReceiver()` removes the current link and returns no value.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExLink::unlink`](ExLink.md#unlink) · [`ExWidget::link`](ExWidget.md#link) · [`ExIoEvent`](#exioevent) · [Examples](#examples)

## close

Release the descriptor at once.

**Synopsis**

```cpp
#include <extk2.h>

virtual void close() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Removes the descriptor from the watch and closes it. No event is reported. The receiver link stays, so the handle reports events again after it is opened. `ExStream` also drops pending output and keeps buffered input. Destroying the handle closes it in the same way. Destroy every handle before its watch.

**Returns**

No return value.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExStream::flushAndClose`](ExStream.md#flushandclose) · [`ExIoHandle::isOpen`](#isopen) · [Examples](#examples)

## isOpen

Check whether the handle owns a descriptor.

**Synopsis**

```cpp
#include <extk2.h>

bool isOpen() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Becomes `false` after `close()`, after a `Closed` or `Failed` event, and after a failed open.

**Returns**

`true` if the handle owns a descriptor.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoHandle::close`](#close)

## getError

Return the `errno` value from the last failed operation.

**Synopsis**

```cpp
#include <extk2.h>

int32 getError() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Read the error code after a call returns `false` or `-1`, or after a `Failed` event. A successful open resets the code to `0`. Windows error codes are translated to the nearest `errno` value.

**Returns**

An `errno` value such as `ECONNREFUSED`, `ENOBUFS`, or `EAGAIN`, or `0`.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExIoEvent`](#exioevent) · [`ExStream::write`](ExStream.md#write)

## exErrnoFromWin32

Translate Windows I/O errors to common error numbers and initialize Winsock.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
int32 exErrnoFromWin32(uint32 error) noexcept;
int32 exErrnoFromWinsock(int32 error) noexcept;
int32 exWinsockStartup() noexcept;
#endif
```

**Arguments**

- `error` — Pass the result of `GetLastError()` to `exErrnoFromWin32()` or the result of `WSAGetLastError()` to `exErrnoFromWinsock()`.

**Library**

`libec2` / `libex2`

**Description**

Files, pipes, and serial ports use Win32 errors. Sockets use Winsock errors. `ERROR_IO_PENDING` and `WSAEWOULDBLOCK` both map to `EAGAIN`. `ERROR_SEM_TIMEOUT` and `WSAETIMEDOUT` map to `EX_TIMEDOUT`. [ExIoEvent::Timeout](#exioevent) reports idle time independently of these errors.

During socket initialization, `exWinsockStartup()` calls `WSAStartup()` once to request Winsock 2.2. It caches even a failed startup, so later calls return the stored result without retrying.

**Returns**

The converters return `0` for success, the corresponding error number for a recognized error, or `EIO` otherwise. `exWinsockStartup()` returns `0` on success or the translated error number on failure.

**Classification**

Free functions on Windows only.

**See also**

[`getError`](#geterror) · [`ExSocket::connect`](ExSocket.md#connect) · [Examples](#examples)

## getHandle

Return the descriptor owned by the handle.

**Synopsis**

```cpp
#include <extk2.h>

ExIoFd getHandle() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Use the value for OS calls that the class does not wrap, such as `ioctl()`. The handle manages both closing and registration. Do not close the descriptor or register it with `ExWatch::ioAdd()` yourself.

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
#include <extk2.h>

ExWatch* getWatch() const noexcept;
```

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

ExWeakLife lifetime() const;
```

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

void setWaitTimeout(uint32 ms);
uint32 getWaitTimeout() const noexcept;
```

**Arguments**

- `ms` — Idle time in milliseconds. `0` turns the timer off.

**Library**

`libec2` / `libex2`

**Description**

After `ms` milliseconds without a transfer, the handle runs its wait procedure. It repeats the call every `ms` milliseconds while idle. Idle time resets when the OS reads or writes data, a connection completes, or the handle accepts a new connection. Receiving a [datagram](ExDatagram.md#open) resets idle time even if the stream discards it for exceeding the input limit. A wakeup without a transfer leaves the timer running. If the receiver leaves its input buffer full, the timer keeps counting even if the peer keeps sending. Each transfer reads the clock once to record a new deadline. With millisecond scheduling, the wait procedure can run up to 1 ms before the idle deadline. If more time remains, the timer waits again. The default wait procedure sends `Timeout` to the receiver, which can close or destroy the handle during the callback. The setting survives `close()` and applies again when the handle reopens. The timer runs only while the handle is open. A [derived handle](#derived-handles) can replace the wait procedure.

Successful sends and empty incoming datagrams also restart the timeout. Use [setExpireTime()](#setexpiretime) to detect a lack of valid input.

**Returns**

`getWaitTimeout()` returns the setting in milliseconds, or `0`.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExIoEvent`](#exioevent) · [`ExTimer`](ExTimer.md) · [Derived handles](#derived-handles)

## setExpireTime

Set the expiration interval that the app restarts with `refresh()` after validating input.

**Synopsis**

```cpp
#include <extk2.h>

void setExpireTime(uint32 ms);
uint32 getExpireTime() const noexcept;
void refresh() noexcept;
```

**Arguments**

- `ms` — Expiration interval in milliseconds. The default is `0`, which disables this check.

**Library**

`libec2` / `libex2`

**Description**

The interval starts when the handle opens or the app calls `setExpireTime(ms)` on an open handle. If the app does not call `refresh()` within the interval, the receiver gets an `Expired` event. The event repeats at the same interval until the app calls `refresh()`. The receiver may close or destroy the handle during the callback.

In `Readable`, call `refresh()` only after validating the sender, session, message format, and sequence as appropriate. When monitoring heartbeats, call `refresh()` only after verifying one. Sending data, connecting, dropping a datagram, and reporting `Readable` do not restart the expiration interval. If multiple peers share a socket, track the time separately for each peer in the app.

Calling `refresh()` restarts the expiration interval from the time of the call. The idle deadline set with [setWaitTimeout()](#setwaittimeout) stays unchanged. Both deadlines share one timer embedded in the handle. `refresh()` only records a new expiration deadline. `close()` stops the expiration check and keeps the setting. Reopening starts a fresh interval. Calling `refresh()` while the handle is closed or the check is disabled has no effect.

Each timer callback dispatches at most one event. If the two deadlines coincide and have passed, `Expired` takes precedence. The timer schedules its next check before notifying the receiver, which can then close the handle or change the interval.

**Returns**

`getExpireTime()` returns the configured interval in milliseconds, or `0` if expiration is disabled. The other two functions return no value.

**Classification**

I/O. Call on the thread of the handle's watch.

**See also**

[`ExIoEvent`](#exioevent) · [`ExIoHandle::setWaitTimeout`](#setwaittimeout) · [`ExStream::read`](ExStream.md#read) · [stream_fixed.cpp](../../../../appdemo/tests/stream_fixed.cpp)

## getModel

Return how the watch reports the handle.

**Synopsis**

```cpp
#include <extk2.h>

enum Model : uint8 {
    Readiness,
    Overlapped,
};

Model getModel() const noexcept;
```

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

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
    void setError(int32 error) noexcept;
    void release() noexcept;
#ifdef WIN32
    ExIoFd getEvent() const noexcept;
    int32 getEventError() const noexcept;
    void resumeOutput() noexcept;
    void resumeInput() noexcept;
#endif
    bool fail(int32 error);
    bool emit(uint32 type, int32 error = 0, size_t size = 0U);
```

**Arguments**

- `D`, `proc` — Derived handle class and its I/O or wait procedure.
- `watch`, `handle`, `model` — Dispatching watch, open handle to transfer, and [notification model](#getmodel). A null `watch` selects `exWatchLast`.
- `events` — Mask of I/O events to monitor.
- `type`, `error`, `size` — [ExIoEvent](#exioevent) type, error number, and byte count.

**Library**

`libec2` / `libex2`

**Description**

For each event on the handle, the watch calls a member function of the derived class. Register the function with `setIoProc()`, usually in the constructor. A later call replaces it immediately. For a `Readiness` handle, `events` combines the `EPOLLIN`, `EPOLLOUT`, `EPOLLERR`, and `EPOLLHUP` bits. On Windows, the handle first converts socket events to these bits. An `Overlapped` handle only signals the shared event, so the registered function must check which operations finished. [ExStream](ExStream.md#derived-streams) registers `onIo()`, and [ExServer](ExServer.md) registers `onAccept()`.

`setWaitProc()` replaces the function called by the [wait timer](#setwaittimeout). The default `onWait()` reports `Timeout`. A derived handle that moves data outside the `ExStream` buffer calls `touch()` to restart the timeout. `attach()` takes ownership of an open handle, watches it for `events`, and closes it on failure. `watchEvents()` changes the monitored events. `emit()` calls the receiver. `fail()` closes the handle and reports `Failed`.

`setError()` records the error number for [getError()](#geterror). `release()` stops the wait timer, removes the registration, and closes the OS handle. The derived class cleans up its own buffers and asynchronous operations in `close()`.

On Windows, `getEvent()` returns the event handle the watch waits on, and `getEventError()` returns the last socket event error as a common error number. Use `resumeInput()` or `resumeOutput()` to wake the watch when a read or write should continue on the next turn.

**Returns**

`attach()` and `watchEvents()` return `true` on success. `watchedEvents()` returns the current event mask and `onWait()` returns `Ex_Continue`. If the receiver destroys the object or attaches a new handle to it, `emit()` and `fail()` return `false`. Return immediately in that case. A receiver that simply closes the handle can leave the result `true`, so also check [isOpen()](#isopen) before continuing I/O.

**Classification**

I/O. Called on the thread of the handle's watch.

**See also**

[`ExStream` derived streams](ExStream.md#derived-streams) · [`ExIoHandle::setWaitTimeout`](#setwaittimeout) · [`ExWatch::ioAdd`](ExWatch.md#ioadd)

## Examples

Read from a pipe on the current thread. A plain object provides `lifetime()` with an `ExLife` member and receives `Readable` and then `Closed`.

```cpp
#include <extk2.h>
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
    if (!ExModule::init(&loop, "./io")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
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
    ExModule::fini();
    return result;
}
```

The program prints `read: hello` and then `closed`. The handles live in an inner block so that they are destroyed before `loop.fini()`.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exiohandle-class) · [API index](README.md)
