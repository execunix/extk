# appcore 01 · The round trip of a TCP request

[appcore](appcore.md) · [App index](README.md) · [한국어](../../ko/app/appcore-01.md)

## Overview

Send one TCP request with `appcore` and trace the reported `tx=1 rx=1` and `samples=1` values in the source. The server and client run in one process, so the test requires no separate device or GUI.

**Key points**

- The self-test uses one Main Watch for both endpoints of the TCP connection. The counters include only the client side.
- The receiver reads the payload length from the 24-byte header and waits for the entire frame. The number of writes can differ from the number of frames received.
- The client records a round-trip sample only after validating the session, sequence number, timestamp, and payload of the reply.

## Read the test result

Run these commands from `extk-1.2/` on x86-64 Linux.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 1 --size 256
```

A successful run prints a line starting with `PASS tcp tx=1 rx=1 tx_bytes=280 rx_bytes=280`. The 256-byte payload and 24-byte header total 280 bytes. Check the same line for `samples=1`, `timeout=0`, and `errors=0`.

## Trace the connection and reply

The [entry point](../../../../appcore/src/appcore.cpp) registers the Main Watch with `ExInitProcess()`. The [runner](../../../../appcore/src/runner.cpp) initializes the watch on the current thread and calls [runNetwork()](../../../../appcore/src/test/network.cpp).

| Stage | Action |
| --- | --- |
| 1. Connect | `Network::listen()` starts listening on loopback port 0. `connect()` connects to the port assigned by the OS, and the server accepts the connection with `accept()`. |
| 2. Send | When the client receives `Opened`, `sendRequests()` sends only the first 12 bytes of the initial request header. |
| 3. Receive | When the server's `frame()` detects the incomplete header, a timer schedules the remaining bytes for transmission. Once the header is complete, the framer sets the frame length to 280. [ExStream](../api/ExStream.md) delivers `Readable` after receiving the full frame. |
| 4. Reply | `request()` checks the sequence number, and `drainReplies()` sends the reply. Only the message kind changes in the [frame format](../../../../appcore/src/protocol.h). |
| 5. Validate | `receiveReply()` compares the reply with the request, subtracts the request timestamp from the client's current time, and records the [round-trip time](../../../../appcore/src/stats.cpp). |

After validating the last reply, the client closes its socket. When the server receives `Closed`, `nextSession()` completes the self-test. The runner cleans up the watch and prints the result.

## Send two requests together

From `extk-1.2/` on the same x86-64 Linux host, increase the outstanding request limit to 2.

```sh
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 2 --size 256 --window 2
```

One `write()` sends the remaining 268 bytes of the first request and all 280 bytes of the second. The server must identify both frames regardless of how TCP segments the data. The counters `tx=2 rx=2` and `tx_bytes=560 rx_bytes=560` confirm that the client validated both replies.

## Wrapping up

This small self-test repeats frame splitting, coalescing, and reply validation under the same conditions. Next, use the [two-process example](appcore.md#examples) to see how a delayed reply affects round-trip time. Thank you for reading.

[App index](README.md) · [App contents](appcore.md) · [App index](README.md)
