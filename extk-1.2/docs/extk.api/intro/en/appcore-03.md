# [appcore-03] Building a UDP client with the libec2 API

[한국어](../appcore-03.md)

[All articles](README.md) · Article 07 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=7) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) · [Previous article](appcore-02.md) · [Next article](appcore-04.md)

## Overview

This time you'll write a client that uses `appcore` as its server. The program sends one request with a 16-byte payload. It prints `PASS UDP reply (16-byte payload)` if a valid reply arrives within one second or `UDP timeout` if no reply arrives, then exits.

[libec2](../../../../libex2/CORE.en.md) handles communication and timing. To create a request the server recognizes, the example also uses [protocol.h](../../../../appcore/src/protocol.h) from `appcore`. Set the test header fields in `core::Header` and build the outgoing frame with `core::encode()`.

**Key points**

- `ExWatch::init(8, 0)` lets the current thread handle both UDP input and timer expiration.
- Check the length returned by `sendTo()` to determine whether the send succeeded. In the `Readable` callback, verify the source address and contents of the reply from `receiveFrom()`.
- The reply and timer callbacks check the same deadline, so a late reply cannot count as a success.

**Contents**

1. [API call sequence](#1-api-call-sequence)
2. [Complete example for a single request](#2-complete-example-for-a-single-request)
3. [Receiving replies and checking timeouts](#3-receiving-replies-and-checking-timeouts)
4. [Comparing normal replies with skipped replies](#4-comparing-normal-replies-with-skipped-replies)
5. [Applying the same approach to other transports](#5-applying-the-same-approach-to-other-transports)

## 1. API call sequence

Set up the receiver and timer before sending the request. When you call `watch.process()`, the Main Watch handles input reported by the operating system and fires expired timers. The application can wait for the reply without repeatedly reading the socket.

| Step | Calls | What to check |
| --- | --- | --- |
| Register the process | `ExInitProcess()` | Register the `ExWatch` created in `main()` as the Main Watch. |
| Initialize the Main Watch | [init()](../../../refdoc/en/api/ExWatch.md#init) · [enter()](../../../refdoc/en/api/ExWatch.md#enter) | The first argument, 8, sets the I/O monitoring capacity, including internal registrations. A second argument of 0 selects the current thread. |
| Prepare to receive | [linkFramerDirect()](../../../refdoc/en/api/ExStream.md#linkframer) · [linkDirect()](../../../refdoc/en/api/ExIoHandle.md#link) · [open()](../../../refdoc/en/api/ExDatagram.md#open) | Connect the framing function and event handler, then bind to a local address. |
| Send | [ExTimer::start()](../../../refdoc/en/api/ExTimer.md#start) · [sendTo()](../../../refdoc/en/api/ExDatagram.md#sendto) | Record the deadline and start the timer. The request must be 40 bytes including the header. |
| Finish | [receiveFrom()](../../../refdoc/en/api/ExDatagram.md#receivefrom) · [setHalt()](../../../refdoc/en/api/ExWatch.md#sethalt) | Once a reply or timeout determines the result, close the socket and request that the loop stop. |
| Clean up | [leave()](../../../refdoc/en/api/ExWatch.md#leave) · [fini()](../../../refdoc/en/api/ExWatch.md#fini) · `ExFiniProcess()` | Clean up objects registered with the Main Watch first. Remove the process registration last. |

## 2. Complete example for a single request

After building `appcore` as described in [Part 04](appcore-04.md), save this code as `extk-1.2/out/udp_once.cpp`. Include `<excu2.h>` as the first EXTK header. The compiler uses `-Iappcore/src` to find `protocol.h`.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <excu2.h>
#include "protocol.h"
#include <cstdio>
#include <cstring>

struct UdpOnce {
    ExWatch& watch;
    ExDatagram udp;
    ExTimer timer;
    const ExSockAddr server = ExSockAddr::loopback(5001);
    core::Header request{core::Kind::Request, 16, 1, 1, 0};
    uint64 deadline = 0;
    int status = 1;

    explicit UdpOnce(ExWatch& owner) : watch(owner) {}

    uint32 finish(int code, const char* message) {
        status = code;
        std::puts(message);
        udp.close();
        watch.setHalt();
        return Ex_Continue;
    }

    uint32 frame(ExStream*, ExIoPacket* packet) {
        packet->length = packet->available; // One frame per datagram.
        return Ex_Continue;
    }

    uint32 onIo(ExDatagram*, const ExIoEvent* event) {
        if (event->type != ExIoEvent::Readable) return finish(1, "UDP error");
        if (core::measurementTick() >= deadline) return finish(2, "UDP timeout");
        uint8_t data[core::MaxFrame];
        core::Header reply{};
        ExSockAddr from;
        const size_t n = event->size;
        if (n != core::HeaderSize + request.size ||
            udp.receiveFrom(data, sizeof data, &from) != static_cast<int64>(n) ||
            from.size() != server.size() || std::memcmp(from.data(), server.data(), from.size()) ||
            !core::decode(data, n, reply) || !core::verify(data, n, reply) ||
            reply.kind != core::Kind::Reply || reply.size != request.size ||
            reply.seq != request.seq || reply.session != request.session ||
            reply.stamp != request.stamp)
            return finish(1, "Invalid UDP reply");
        return finish(0, "PASS UDP reply (16-byte payload)");
    }

    uint32 onTimer(ExTimer*, ExCbInfo*) {
        const uint32 left = core::remainingMs(deadline, core::measurementTick());
        if (!left) return finish(2, "UDP timeout");
        timer.start(left); // ExTimer can wake before the exact deadline.
        return Ex_Continue;
    }

    int run() {
        if (!udp.linkFramerDirect(this, &UdpOnce::frame) ||
            !udp.linkDirect(this, &UdpOnce::onIo) ||
            !udp.open(&watch, ExSockAddr::loopback(0))) return 1;
        timer.init(&watch, this, &UdpOnce::onTimer);
        request.stamp = core::measurementTick();
        deadline = request.stamp + 1000000;
        timer.start(1000);
        uint8_t data[core::MaxFrame];
        const size_t n = core::encode(data, request);
        if (!timer.isActive() || !n || udp.sendTo(data, n, server) != static_cast<int64>(n))
            return 1;
        watch.process();
        return status;
    }
};

int main(int, char** argv) {
    ExWatch watch("Main");
    if (!ExInitProcess(&watch, argv[0])) return 1;
    int result = 1;
    if (watch.init(8, 0) && watch.enter()) {
        result = UdpOnce(watch).run(); // Destroy the timer and socket before leave().
        if (!watch.leave()) result = 1;
    }
    if (!watch.fini()) result = 1;
    ExFiniProcess();
    return result;
}
```

The server listens on `ExSockAddr::loopback(5001)`. Passing `loopback(0)` to `udp.open()` lets the operating system choose the client's local port. The two programs use separate ports even on the same computer.

The object referenced by `this` in `linkDirect()` and `linkFramerDirect()` must remain valid until the callbacks finish. The temporary `UdpOnce(watch)` object is destroyed at the end of the statement in which `run()` returns. Its timer and socket are cleaned up before `watch.leave()`. If you move this code to a worker thread, keep the callback receiver and its storage alive until the worker exits.

## 3. Receiving replies and checking timeouts

![The Readable and timer callbacks check the same deadline after sending a request. A valid reply returns 0, an invalid reply returns 1, and a timeout returns 2.](img/appcore-03-01-udp-callbacks.svg)

### 3.1. Checking the source and contents of a reply

UDP preserves datagram boundaries. `frame()` treats all the bytes in the current datagram as one frame. For a `Readable` event, `onIo()` runs the following checks.

1. Check that `event->size` is exactly 40 bytes.
2. Read the data with `receiveFrom()` and compare the sender's address and port with the server's.
3. Read the header with `decode()` and check the length and payload pattern with `verify()`.
4. Check that the message type is `Reply` and that the payload size, sequence number, session ID, and request timestamp match the values sent.

`receiveFrom()` retrieves the current datagram. Any bytes that do not fit in the receive buffer are discarded. The example uses an array large enough for the [maximum frame size](../../../../appcore/src/protocol.h). A simple echo server sends the original `Request` back unchanged, so the `Reply` check in step 4 fails with `Invalid UDP reply`.

### 3.2. Why both callbacks check the same deadline

`core::measurementTick()` measures time in µs, while `timer.start()` takes milliseconds. For a one-second timeout, add 1,000,000 to the request timestamp to set `deadline` and pass 1,000 to the timer.

If the timer fires slightly early, `remainingMs()` rounds the remaining interval up to the next millisecond. `onTimer()` waits that much longer. The socket callback can also run first after the deadline has passed. Since `onIo()` checks the same `deadline`, it prints `UDP timeout` and sets the exit status to 2 in that case.

The callback returns the `Ex_Continue` value from `finish()` to the Main Watch. The program stores the process exit status in `status` and passes it back via `run()` to `main()`.

### 3.3. Lock order during I/O waits

In `main()`, call `watch.enter()` once to acquire the lock, then call `watch.process()`. If no I/O events are ready, the Main Watch releases the mutex and calls the operating system's wait function. When the wait returns, the Main Watch reacquires the mutex and runs the callbacks.

![Linux releases the Main Watch lock before waiting and reacquires it afterward. Windows first locks the snapshot and releases the Main Watch lock. After the wait, Windows unlocks the snapshot before locking the Main Watch again.](img/appcore-03-02-io-locks.svg)

On Linux, [invoke()](../../../../libex2/excu/exwatch.cpp) checks whether the registration is still valid after the wait returns. On Windows, [waitReady()](../../../../libex2/excu/exwatch_w32.cpp) uses a separate `snapshot` lock (`SRWLOCK`) to protect the list of handles during the wait.

On Windows, the order of lock release matters when one thread calls `ioDel()` while another is waiting. The thread calling `ioDel()` holds the Main Watch mutex, wakes the waiting thread, and waits for `snapshot` to be released. To avoid deadlock, the waiting thread must **release `snapshot` before reacquiring the Main Watch mutex**. If a different handle takes the same slot in the meantime, the registration generation number changes and the old event is skipped.

In this example, both `onIo()` and `onTimer()` run with the Main Watch mutex held. Waiting inside one callback for another to finish would prevent the same thread from processing subsequent events.

## 4. Comparing normal replies with skipped replies

On x86-64 Linux, open two terminals and change to `extk-1.2/` in both. After [building the example in Part 04](appcore-04.md#3-compiling-and-linking-the-udp-example), start the server in the first terminal.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test udp --port 5001 --count 1
```

When `READY udp 5001` appears, run the client in the second terminal. The command `echo $?` displays the exit status of the preceding program.

```sh
out/udp_once
echo $?
```

Both programs exit once the server processes one request. Repeat the test, this time adding `--skip-every 1` to the server command in the first terminal.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test udp --port 5001 --count 1 --skip-every 1
```

Wait for `READY` again, then run `out/udp_once` and `echo $?` in the second terminal.

| Server behavior | Server counts | Example client output | Exit status |
| --- | --- | --- | --- |
| Normal reply | `tx=1 rx=1` | `PASS UDP reply (16-byte payload)` | 0 |
| Skip all replies | `tx=0 rx=1` | `UDP timeout` | 2 |

These exit codes belong to the `udp_once` example. In [appcore's exit codes](../../../refdoc/en/app/appcore.md#exit-status), 2 indicates a command or input file error. When automating both tests in a shell, interpret each program's exit codes separately.

## 5. Applying the same approach to other transports

`sendTo()` sends the datagram immediately and returns the byte count on success. The example fails if the call returns `-1` because the datagram could not be sent. For queued output, follow [appcore's network tests](../../../../appcore/src/test/network.cpp) and set the destination with `setPeer()` before requesting transmission with `write()`. Handle both a full output queue and the `Drained` notification.

On a TCP stream or serial port, the number of bytes received alone cannot identify message boundaries. As in [frame reassembly in Part 02](appcore-02.md#3-separating-two-frames-in-a-tcp-stream), wait for the full header, check the payload length, then specify the total frame size. The [serial communication example](../../../../appcore/src/test/device.cpp) uses the same header.

## Wrapping up

After sending a UDP request, validate the reply and check whether it arrived on time. Using the same deadline in the socket and timer callbacks identifies late replies regardless of which callback runs first. The same approach works for devices with a timeout for each request.

In the next article, we build the core and the test program on Linux and Windows and link this example against the same static library. Thank you for reading.

## References

- [ExDatagram](../../../refdoc/en/api/ExDatagram.md) · [ExStream](../../../refdoc/en/api/ExStream.md) · [ExTimer](../../../refdoc/en/api/ExTimer.md)
- [ExCallback structure and invocation order](libec2-02.md)
- [Main Watch initialization and execution](../../../../libex2/CORE.en.md#separating-initialization-from-execution)
- [appcore communication frames](../../../../appcore/src/protocol.h)
