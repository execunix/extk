# [appcore-02] Main Watch and the communication test architecture

[한국어](../appcore-02.md)

[All articles](README.md) · Article 06 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=6) · [Blog (Korean)](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) · [Previous article](appcore-01.md) · [Next article](appcore-03.md)

## Overview

In the TCP self-test from [Part 01](appcore-01.md), the client initially writes just 12 bytes, half the header. While the server waits for the rest, the client prepares its next write on the same thread. How does one thread handle both sides?

Follow a command as it becomes a set of test options. We'll see which thread runs each callback and when the runner determines the result.

**Key points**

- The Main Watch attaches to the main thread already running `main()`. Each worker watch, such as `WatchNet`, creates its own thread during initialization.
- The TCP receiver reads the frame length from the header. Even if two requests arrive in a single read, it can verify each payload separately.
- The meaning of `samples` depends on the test. Each TCP reply counts as one sample. For batch posting, each completed batch counts as one sample.

**Contents**

1. [How a command starts a test](#1-how-a-command-starts-a-test)
2. [The thread that handles sockets and timers](#2-the-thread-that-handles-sockets-and-timers)
3. [Separating two frames in a TCP stream](#3-separating-two-frames-in-a-tcp-stream)
4. [How the worker signals completion](#4-how-the-worker-signals-completion)
5. [Recording timings and errors](#5-recording-timings-and-errors)

## 1. How a command starts a test

On x86-64 Linux, run these two commands in sequence with the [executable you built](appcore-04.md#1-building-on-linux) from `extk-1.2/`.

```sh
printf 'selftest tcp --size 16 --count 2 --window 2\npost batch 64 129\nhalt\n' |
    out/dbg/appcore_linux_x64_a.bin
```

The program prints one `PASS tcp` line and one `PASS batch` line. Even in the same process, the second test starts with `tx` and `rx` at zero again.

| Step | Source and function | State and lifetime |
| --- | --- | --- |
| Startup | [main() in appcore.cpp](../../../../appcore/src/appcore.cpp) | Creates `ExWatch mainWatch` and registers it with `ExInitProcess()`. The object lives until the process exits. |
| Parse commands | [parse() in command.cpp](../../../../appcore/src/command.cpp) | Stores arguments and defaults in [Options](../../../../appcore/src/testcase.h). A full self-test creates one set of options per test. |
| Start test | [execute() in runner.cpp](../../../../appcore/src/runner.cpp) | Calls `main.init(mainStorage, 0)` and `main.enter()`, then creates fresh `Stats` and `Run` objects. |
| Process events | [network.cpp](../../../../appcore/src/test/network.cpp) · [watch.cpp](../../../../appcore/src/test/watch.cpp) | Each test prepares sockets, timers, or storage for posted work. The default TCP self-test runs `Run::process()` on the Main Watch. The `tcp listen` command runs it on `WatchNet`. |
| Report results | [execute() and summary() in runner.cpp](../../../../appcore/src/runner.cpp) | Waits for any workers to exit. After `leave()` and `fini()` on the Main Watch, prints the verdict and statistics. |
| Shutdown | [main() in appcore.cpp](../../../../appcore/src/appcore.cpp) | The `halt` command ends input. `ExFiniProcess()` releases the process registration. |

Command-line arguments, interactive input, and `--batch FILE` use the same parser. For example, `post batch 64 129` expands to `--selftest batch --window 64 --count 129`. The word `batch` in `--batch FILE` describes how the program reads commands in sequence. In `--selftest batch`, `batch` names the test that checks `postBatch()`.

Start `appcore` without arguments, then start a server with `tcp listen <port>` to change its settings over standard input. Try this command in the same directory.

```sh
printf 'tcp listen 0\nset 10 256\nstats\nhalt\n' | out/dbg/appcore_linux_x64_a.bin
```

The first line shows `READY tcp` followed by the port assigned by the operating system. When [checkConsole()](../../../../appcore/src/appcore.cpp) reads `set 10 256`, [setTraffic()](../../../../appcore/src/command.cpp) validates and stores the target packet rate and payload size. After `SET tcp 10 256`, the `stats` response shows `pps=10 size=256`. In [four-channel mode](../../../refdoc/en/app/appdemo.md#connect-4), `appdemo` applies the request interval and payload size once both values in `SET tcp` match the command. Use `stats` to check the settings directly in the console.

## 2. The thread that handles sockets and timers

### 2.1. How the Main Watch differs from worker watches

When `appcore` starts, the main thread is already running `main()`. [ExInitProcess()](../../../../libex2/excu/exthread.cpp) records the thread ID in `mainWatch` and stores the address of `mainWatch` in thread-local storage. From then on, `ExThread::self()` on the main thread points to the Main Watch.

The second argument to [ExWatch::init()](../../../../libex2/excu/exwatch.cpp) specifies the stack size for a new thread. The table compares how `appcore` initializes the Main Watch and the worker watches it creates later.

| Step | Main Watch | Network worker `WatchNet` |
| --- | --- | --- |
| Thread association | `ExInitProcess(&mainWatch, …)` attaches the watch to the existing main thread. | [execute()](../../../../appcore/src/runner.cpp) creates a [WatchNet](../../../../appcore/src/testcase.h) instance. |
| Initialization | `main.init(mainStorage, 0)` prepares I/O and timers on the main thread. | `worker->init(workerStorage, 4U * 1024U * 1024U)` starts a new thread with a 4 MiB stack. |
| Execution | The main thread takes the lock with `main.enter()` and runs the event loop. | The new thread enters `ExWatch::proc()`, takes the lock, and calls `IoWorker::process()`. |
| Shutdown | `leave()` and `fini()` clean up after each test. `ExFiniProcess()` detaches the watch from the main thread. | `worker->fini()` waits for the thread to exit before releasing I/O resources. |

`mainStorage` and `workerStorage` are separate `ExWatch::Storage<WatchNet::IoCapacity>` objects. The main thread reuses its static storage between tests. The worker releases its storage before `execute()` returns.

Constructing an `ExWatch` and starting its thread are separate steps. In the [batch posting test](../../../../appcore/src/test/watch.cpp), `lane.worker.init(8)` uses the [default stack size](../../../../libex2/excu/exwatch.h) for its second argument, so each worker starts its own thread.

### 2.2. The thread that handles sockets

Selecting [Connect 4](../../../refdoc/en/app/appdemo.md#connect-4) starts one `appcore` process from `appdemo` and sends `tcp listen 0` once on standard input. The [WatchNet](../../../../appdemo/src/watchnet.h) in `appdemo` connects four sockets to the same port reported in `READY tcp`.

In `appcore`, [Network::accept()](../../../../appcore/src/test/network.cpp) selects a free `Peer` for each connection and calls [ExServer::accept()](../../../../libex2/excu/exsocket.cpp). All four accepted sockets register with the `IoMux` of the server's `WatchNet`. That one thread runs callbacks for ready sockets in sequence. Each socket tracks its own incoming header, session number, sequence number, and reply queue. The listener stays open separately.

[WatchNet defines two separate limits](../../../../appcore/src/testcase.h). `IoCapacity` reserves 64 slots for monitored events, including the wake event and the listening socket. `MaxTcpPeers` limits the number of accepted TCP connections open at once. The current limit is 16, and `Connect 4` uses four of those slots.

### 2.3. Thread assignments by test

In the default TCP self-test, the Main Watch monitors the listening socket, client socket, accepted server socket, and timers.

A callback processes the available bytes and returns to the event loop. If it waited for the rest of a partial header, the same thread could not run the client's send timer. Until the frame is complete, the [framing callback](../../../refdoc/en/api/ExStream.md#linkframer) returns control so the loop can wait for more input.

| Test configuration | Main Watch | Workers |
| --- | --- | --- |
| `--selftest tcp` | Handles connection setup, requests, replies, and validation. | None. |
| `--selftest tcp --workers 1` | Runs the event loop until the worker signals completion. | One worker owns the sockets and timers on both sides. |
| `tcp listen 0` | Runs the event loop until `WatchNet` signals shutdown. | One `WatchNet` handles the listener and every connected socket. |
| `--selftest batch --workers 2` | Assigns work and receives completion notifications. | Two workers each process their batches in order. |

The `--server --test tcp` command also defaults to one worker. With `--workers 0`, the Main Watch owns the server sockets. With `--selftest tcp --workers 1`, the client and server share one worker. To run them in separate processes, use the [server and client setup from Part 01](appcore-01.md#3-choosing-the-other-endpoint).

## 3. Separating two frames in a TCP stream

In the TCP self-test, [Network::sendRequests()](../../../../appcore/src/test/network.cpp) initially writes only the first 12 bytes of the first request's 24-byte header. It schedules the rest only after the server sees the incomplete header. Otherwise, the operating system could combine two consecutive writes into one delivery.

![The first write sends the first 12 header bytes. The second sends the remaining 28 bytes of the first request and all 40 bytes of the second request. The server extracts two 40-byte frames.](img/appcore-02-01-tcp-frames.svg)

### 3.1. Reading the length from the header

In [protocol.h](../../../../appcore/src/protocol.h), `encode()` and `decode()` write and read integers most significant byte first. Offsets start at 0 for the first byte of the frame.

| Offset | Size | Purpose |
| --- | --- | --- |
| 0–1 | 2 bytes | `EX` identifier |
| 2 | 1 byte | Version 1 |
| 3 | 1 byte | Request (1) or reply (2) |
| 4–7 | 4 bytes | Payload length of 1–4,096 bytes, or up to 65,536 bytes during a [TCP stress test](../../../refdoc/en/app/appdemo.md#stress-test) |
| 8–11 | 4 bytes | Sequence number starting at 1 in each session |
| 12–15 | 4 bytes | Session number |
| 16–23 | 8 bytes | Monotonic timestamp recorded by the requester (µs) |


The console load test allows a 64 KiB body, enough to fill an entire input ring. In this mode the server consumes the 24-byte header first and remembers its fields while waiting for the payload.
When the entire header arrives, `Network::frame()` uses `peek()` to inspect it without advancing the read position. For a valid header, the function writes the combined header and payload length to `packet->length`. With a 16-byte payload, `ExStream` reports `Readable` once it has collected 40 bytes.

### 3.2. Splitting a header and combining two frames

The first request still needs 12 header bytes and 16 payload bytes, or 28 bytes in total. With `--window 2` and a zero request interval, the client appends the 40-byte second request and writes all 68 bytes at once.

If the receive buffer contains all 80 bytes, `Network::read()` reads the first 40 and leaves the second header at the front. If only part of the second request has arrived, the buffer retains it until the remaining bytes arrive. Either way, the first request ends at byte 40.

### 3.3. Verifying replies and reconnecting

`Network::request()` checks the request, changes the frame type to a reply, and queues it. `drainReplies()` encodes and sends replies when they are due. The payload pattern depends on the session number, sequence number, and byte offset. Both endpoints check it, so they can detect corrupted data even when the frame length is correct.

The client and `appdemo` share [`RequestWindow`](../../../../appcore/src/protocol.h). Each accepted request occupies one of 64 slots. `acknowledge()` checks the session, sequence number, body length, timestamp, and deadline. TCP requires replies in order. UDP records an early reply but keeps its slot until the gap closes. Later replies cannot postpone the oldest request’s deadline. Reconnecting starts a new session, so a late reply cannot satisfy a new request with the same sequence number.

![A request and reply with 16-byte payloads each occupy 40 bytes. The client compares the request timestamp in the reply against its Ticket and records the elapsed time as a sample.](img/appcore-02-02-tcp-roundtrip.svg)

The two columns represent the client and server sockets. In the default self-test the Main Watch runs callbacks for both. The server echoes the request timestamp, so the client measures round-trip time with its own clock. When [receiveReply()](../../../../appcore/src/test/network.cpp) verifies a reply before the deadline, it increments `rx` and passes the elapsed time in microseconds to [Stats::sample()](../../../../appcore/src/stats.cpp).

Run one more session from `extk-1.2/` on x86-64 Linux.

```sh
out/dbg/appcore_linux_x64_a.bin --selftest tcp --size 16 --count 2 --window 2 --reconnect 1
```

The new connection starts at sequence number 1. The totals are `tx=4 rx=4`, `tx_bytes=160 rx_bytes=160`, and `reconnects=1`. The test splits the first header only on the initial connection.

## 4. How the worker signals completion

The batch posting result in the first section shows both `tx=129 rx=129` and `samples=3`. [Exchange::send()](../../../../appcore/src/test/watch.cpp) divides the 129 items into three batches of 64, 64, and 1.

### 4.1. When to reuse the task array

![Workers A and B each receive 64 items. B reports completion first and receives the final item. Together the workers process 129 items in three batches.](img/appcore-02-03-batch.svg)

The `post` and `batch` tests default to two workers. The diagram labels them A and B in the order in which they received the first two batches. If the Main Watch handles A's completion notification first, it writes the final value, 128, to A's array.

1. The Main Watch selects a worker with [ExWatchGroup::acquire()](../../../refdoc/en/api/ExWatch.md#exwatchgroup) and increases the worker's assigned cost by 1.
2. It fills the worker's array and posts the callback and data addresses with [postBatch()](../../../refdoc/en/api/ExWatch.md#post). If the queue lacks enough free slots, it rejects the entire batch.
3. The worker checks the values in sequence. After checking the final item, it posts one completion notification to the Main Watch.
4. On receiving the notification, `onReceipt()` releases the assigned cost and records one sample. The next batch can now reuse that worker's array.

If the sender overwrites the array immediately after `postBatch()` succeeds, the receiver may read the new values. This is why `appcore` keeps a separate array for each worker and waits for completion.

### 4.2. Mutex lock order for the Main Watch and workers

The Main Watch and each worker have their own [ExMutex](../../../../libex2/excu/exwatch.h). The diagram shows the Main Watch posting a batch while a worker waits. Read each thread's actions from top to bottom. Horizontal arrows show work and completion notifications passing through queues. See [Part 03 on I/O waits](appcore-03.md#33-lock-order-during-io-waits) for the platform-specific steps between `leave()` and `enter()`.

![The Main Watch keeps its lock while posting to the worker queue. The worker reacquires its lock, checks the work, and posts a completion notification. The Main Watch reacquires its lock to handle the notification.](img/appcore-02-04-lock-order.svg)

[postBatch() and post()](../../../../libex2/excu/exwatch.cpp) use atomic operations to reserve queue slots without locking the receiving watch's mutex. They store the callback and data addresses, then notify the receiver. If the receiving thread is already running, it can begin the callback before the posting function returns.

[drainPosts()](../../../../libex2/excu/exwatch.cpp) copies the queue entry and **releases its slot before invoking the callback**. The worker uses the copied address to read `Lane::values`. The array can be reused only after [onReceipt()](../../../../appcore/src/test/watch.cpp) confirms that the final item has been processed. At that point, `group.release()` reduces the workload assigned to the worker.

Even if a test stops before the completion notification arrives, `Exchange::run()` waits for the worker thread to finish with `fini()` before releasing the array. The worker can exit without acquiring the Main Watch mutex. When changing shutdown logic, ensure that the caller of `join()` holds no lock the worker needs to exit.

## 5. Recording timings and errors

[Stats::sample()](../../../../appcore/src/stats.cpp) updates the minimum, cumulative time, maximum, and histogram counts for each sample. `p99_upper_us` is the upper bound of the bin containing the 99th percentile, capped at the observed maximum. This lets you inspect the latency distribution of long tests without storing every sample.

| Test | One timing sample | How to compare counts |
| --- | --- | --- |
| `tcp` and `udp` clients | Time from request creation to reply validation | `samples` equals `rx` when every reply has been verified. |
| `post`, `batch` | Time from the start of posting a batch to receipt of the completion notification | `rx` counts items, and `samples` counts batches. |
| `timer` | Delay from scheduled expiration to callback entry | `--timers 3 --count 5` produces 15 samples. |

`--timeout` limits individual waits, such as connecting or awaiting a reply. `--deadline` applies to the entire test. Both use milliseconds. A timeout can increment both `timeout` and `errors`, so adding those counters can count the same failure twice.

## Wrapping up

TCP needs all the bytes specified by the header to reconstruct a request. In batch posting, the sender must wait for the worker's acknowledgment before reusing the batch storage. Both tests illustrate why data must remain available after a single I/O or posting operation returns.

In the next article, you'll build a client with `ExWatch`, `ExDatagram`, and `ExTimer` and verify replies from an `appcore` server. Thank you for reading.

## References

- [appcore detailed design](../../../../appcore/SDD.en.md)
- [Code walkthrough of one TCP request and reply](../../../refdoc/en/app/appcore-01.md)
- [The ExWatch event loop and platform-specific waits](libec2-03.md) · [Connecting worker threads with ExTimer and ExEvCnt](libec2-04.md)
