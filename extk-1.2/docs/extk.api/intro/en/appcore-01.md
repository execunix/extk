# [appcore-01] Developing libec2 and appcore

[한국어](../appcore-01.md)

[All articles](README.md) · Article 05 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=5) · [Blog (Korean)](https://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) · [Previous article](libec2-04.md) · [Next article](appcore-02.md)

## Overview

You sent two 16-byte payloads over TCP, but the test reported `tx_bytes=80`. Did each request carry its own header? Did the total include the server's replies?

`appcore` is a console application that tests event handling and communication in `libec2`. The requester counts the requests it sends and the replies it verifies. This article uses a short test to explain the results, then shows how to connect `appdemo` using the same communication API.

**Key points**

- Programs linked with `libec2` can use `ExWatch` to handle timers and I/O without a display.
- The `appcore` self-test runs both endpoints in one process. To send the same requests to another device, run the server and client separately.
- In the TCP self-test, `tx_bytes` includes request headers and payloads. Verified replies count separately toward `rx_bytes`.

**Contents**

1. [Sending two 16-byte payloads](#1-sending-two-16-byte-payloads)
2. [The core library and test application](#2-the-core-library-and-test-application)
3. [Choosing the other endpoint](#3-choosing-the-other-endpoint)
4. [The twelve self-tests](#4-the-twelve-self-tests)
5. [What happens when the server skips a reply?](#5-what-happens-when-the-server-skips-a-reply)

## 1. Sending two 16-byte payloads

On x86-64 Linux, run this command from `extk-1.2/`. If you need to build the executable first, follow the [build instructions in Part 04](appcore-04.md#1-building-on-linux).

```sh
out/dbg/appcore_linux_x64_a.bin --selftest tcp --size 16 --count 2 --window 2
```

The start of a successful result shows the message and byte counts.

```text
PASS tcp tx=2 rx=2 tx_bytes=80 rx_bytes=80
```

`--size 16` specifies only the payload. Each [test frame](../../../../appcore/src/protocol.h) also carries a 24-byte header with the request type, sequence number, and other fields. Two requests therefore occupy (24 + 16) × 2 = 80 bytes. Replies have the same header and payload sizes, so `rx_bytes` is also 80. These counts exclude TCP and IP headers added by the operating system.

With `--window 2`, the client can send a second request before receiving the first reply. This test deliberately splits the first request across writes. The receiver must distinguish the two requests correctly to report `rx=2`. [Part 02](appcore-02.md#3-separating-two-frames-in-a-tcp-stream) follows the bytes as they arrive.

## 2. The core library and test application

Reading device data and checking response deadlines continue even when the application has nothing to draw. A development PC might show round-trip times in a window while a device reads the same data and logs it. Both can share the same event handling and communication code.

[libex2/core.mk](../../../../libex2/core.mk) selects sources for watches, timers, callbacks, streams, sockets, and related features from `libex2/` to build the static `libec2` library. [excu2.h](../../../../libex2/excu/excu2.h) gathers the public headers for this configuration. The build excludes widgets, windows, renderers, and the GUI message loop.

| Component | Responsibility | Source |
| --- | --- | --- |
| `libec2` | Invokes registered callbacks when events arrive and handles timers and I/O. | [ExWatch](../../../../libex2/excu/exwatch.cpp) · [ExStream](../../../../libex2/excu/exstream.cpp) |
| `appcore` | Reads test options, builds requests, verifies replies, and prints results. | [Command parser](../../../../appcore/src/command.cpp) · [Runner](../../../../appcore/src/runner.cpp) |
| `appdemo` | Creates the main window with the `libex2` UX library. The title widget shows the status of the server specified by `APPDEMO_CORE`. Four terminals show replies from the server started with `Connect 4`. | [CoreClient](../../../../appdemo/src/coreclient.h) · [WndMain](../../../../appdemo/src/view/wndmain.cpp) |

For example, `ExStream` tracks the number of bytes available in the receive buffer. `appcore` identifies request boundaries, checks sequence numbers, and verifies payload contents. When implementing a protocol for another device, start with the framing and validation logic in `appcore`.

## 3. Choosing the other endpoint

![A self-test verifies requests and replies in one process. Either appcore or appdemo can connect to a separate server. Connect 4 controls one server over a pipe and exchanges data on four TCP connections.](img/appcore-01-01-peers.svg)

Start with `--selftest tcp`. The operating system assigns a free loopback port, so you can run the test without starting a server or choosing a port beforehand. Once requests and replies match, try the same test with separate processes.

| What to check | Setup | Expected result |
| --- | --- | --- |
| Sending, receiving, and assembling frames in one program | `appcore --selftest tcp` | One result line shows the client's send and receive counts. |
| Communication between processes or devices | `appcore --server` and `appcore --client` | The server reports requests received, and the client reports replies verified. |
| Connection status in the GUI | TCP server and `appdemo` with `APPDEMO_CORE` set | The title widget displays `TX`, `RX`, `RTT`, and `ERR`. |
| Four channels and runtime settings | In `appdemo`, select `Right Panel` → [Connect 4](../../../refdoc/en/app/appdemo.md#connect-4) | Settings go to one server over standard input. Four terminals display replies over connections to the same port. |

The server and client default to `127.0.0.1`. To connect from another device, pass the server's IP address to `--host` on the server and the same address and port to `--client` on the client. For example, if the server address is `192.168.1.20`, use `--client 192.168.1.20:5000`. Set the same `--count` on both sides to see results for a single session immediately.

`appdemo` draws the interface with [libex2](../../../../libex2/extk/extk2.h). It shares the [frame encoding and validation code](../../../../appcore/src/protocol.h) with `appcore`. The two programs exchange test data over TCP, so each executable needs only one of the libraries.

## 4. The twelve self-tests

![runner.cpp uses the options parsed by command.cpp to run one of four test modules. Each module uses the public libec2 API, and summary() formats the results.](img/appcore-01-02-modules.svg)

Each test starts in its own module. For example, `batch` starts in [watch.cpp](../../../../appcore/src/test/watch.cpp), `memory` in [stream.cpp](../../../../appcore/src/test/stream.cpp), `tcp` in [network.cpp](../../../../appcore/src/test/network.cpp), and `serial` in [device.cpp](../../../../appcore/src/test/device.cpp). [execute()](../../../../appcore/src/runner.cpp) passes each test fresh `Run` and `Stats` objects, then calls `summary()` to format the result on one line.

From `extk-1.2/` on x86-64 Linux, run `out/dbg/appcore_linux_x64_a.bin --selftest` to see each verdict and the final `SUMMARY`. To rerun a failed test, specify its name from the table after `--selftest`.

| Test name | What it checks |
| --- | --- |
| `watch` | Rejects an entire batch when the post queue lacks enough slots and checks event re-registration. |
| `callback` | Checks priorities, automatic removal, and cleanup of connections and timers when an object's lifetime ends. |
| `timer` | Checks call counts and expiration order and records delay from the scheduled time. |
| `post` | Posts items one at a time and checks the order on each worker. |
| `batch` | Posts multiple items together and checks that the worker completed the last one. |
| `stream` | Pauses a write, sends the remaining bytes, and checks that the receiver reconstructs the frame. |
| `memory` | Checks external buffer replacement, ring buffer boundaries, and rejection and reuse when the callback pool fills. |
| `tcp` | Identifies requests and replies in a byte stream. `--reconnect` also tests reconnection. |
| `udp` | Checks each datagram's reply sequence number and waits for missing replies until the timeout. |
| `local` | Communicates on the same Linux host over a Unix domain socket. |
| `fifo` | Uses separate paths for requests and replies, with FIFOs on Linux and named pipes on Windows. |
| `serial` | Checks serial port transmission and reception over a Linux pseudoterminal pair. |

The `memory` test deliberately fills the callback pool. If `WARN ExCallbackPool appcore-memory` appears once and `PASS memory` follows, the test has verified both rejection and reuse.

On Windows, `appcore` skips the `local` and `serial` self-tests. To test serial communication, connect two COM ports and assign one to the server and the other to the client. A pseudoterminal test cannot verify physical wiring or the device's actual data rate.

## 5. What happens when the server skips a reply?

A client can fail even when the server receives all requests. On x86-64 Linux, open two terminals and change to `extk-1.2/` in both. In the first, configure the server to receive three UDP requests and skip the third reply.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test udp --port 5101 --count 3 --skip-every 3
```

When `READY udp 5101` appears, send three requests from the second terminal. The reply timeout is 500 ms.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5101 --test udp --count 3 --timeout 500
```

| Endpoint | Expected result | Meaning |
| --- | --- | --- |
| Server | `PASS udp tx=2 rx=3` | Received three requests and replied to two as configured. |
| Client | `FAIL udp tx=3 rx=2`, `timeout=1` | The third reply never arrived. The client exited with status 1. |

![Even when the third UDP request gets no reply, the Main Watch checks timers again after the I/O wait. After 500 ms, it records a failure and ends the event loop.](img/appcore-01-03-event-loop.svg)

How can the test end without a reply? [ExWatch::process()](../../../../libex2/excu/exwatch.cpp) runs expired timers and limits the I/O wait to the time remaining until the next timer expires. The loop checks timers again when the wait ends, even if the socket receives no data.

The client's [checkDeadline()](../../../../appcore/src/test/network.cpp) calculates the remaining time from the request timestamp. If time remains, it restarts the timer. Once the deadline passes, `timeout()` calls [Run::fail()](../../../../appcore/src/runner.cpp) to record the failure and `setHalt()` ends the loop.

The client timeout is the expected outcome in this example. If you see the same result on a real device, compare the counts at both endpoints, then check the server's reply suppression settings and the transmission path.

## Wrapping up

TCP transmit byte counts include request headers. Comparing the number of requests sent with the number of verified replies tells you how many round trips completed. You can use the same criteria for self-tests and exchanges between devices.

The next article follows the Main Watch as it starts a test and separates two frames from 80 bytes of data. Thank you for reading.

## References

- [Getting started with libec2 and its core API](libec2-01.md)
- [Using libec2 in console applications](../../../../libex2/CORE.en.md)
- [Running appcore](../../../../appcore/README.en.md) · [Test options and exit status](../../../refdoc/en/app/appcore.md)
- [How appdemo displays communication status](../../../refdoc/en/app/appdemo.md#appcore)
