# appcore detailed software design

[한국어](SDD.md)

[Integrated design](../docs/devnote/en/22_Integrated_Design.md) ·
[appdemo design](../appdemo/SDD.en.md) · [Regression tests](#7-regression-tests)

## 1. Purpose and components

appcore is a console application that tests event handling and communication in
[libec2](../libex2/CORE.en.md).
Self-tests run the server and client in one process.
When the server and client run separately, the same checks apply to frames exchanged between the two
processes.
Results include a verdict for each test, send and receive counts, latency, and error counts.

The [application Makefile](Makefile) links `libec2` statically using the archive built with the
[core build rules](../libex2/core.mk).
Visual Studio 2022 and 2026 use the [shared build settings](../mkcore/msvc/core-project.props)
to build `appcore.exe` as a console application and link `libec2.lib` and Winsock.
All modules define `EX_CORE_ONLY` and include [excu2.h](../libex2/excu/excu2.h).
Build options that affect the memory layout of `ExWatch` must match across the application and
library.

The app and [appdemo](../appdemo/src/coreclient.h) share `SelfTests`, the frame format, and
`RequestWindow` from [protocol.h](src/protocol.h).
`appdemo` uses [extk2.h](../libex2/extk/extk2.h) and `libex2`.
Each executable links one core and communicates with the other process over pipes and sockets.
Console tests require neither a GUI modal loop nor widgets.

## 2. Execution and ownership

The [entry point](src/appcore.cpp) registers the Main Watch for the process.
The [command parser](src/command.cpp) converts command-line arguments, interactive commands, and
batch file entries into [Options](src/testcase.h).
For each test, the [runner](src/runner.cpp) initializes the Main Watch and creates new `Run` and
`Stats` objects.
After the test, the runner stops the workers, releases the Main Watch resources, and prints the
results.

| Test | Where it runs and who owns the work |
| --- | --- |
| `watch` | A separate `ExThread` finishes posting before the Main Watch processes the queue and events. |
| `callback`, `timer`, `stream`, `memory` | The Main Watch runs the test. |
| `post`, `batch` | The Main Watch assigns work to 1–8 workers. The default is 2. With 0 workers, the Main Watch posts to itself. |
| TCP server | [WatchNet](src/testcase.h) monitors the listener and connected sockets on one thread. With `--workers 0` on the command line, the Main Watch handles I/O. |
| TCP self-test and client, `udp`, `local`, `fifo`, `serial` | The Main Watch runs the test by default. With `--workers 1`, a single worker handles all I/O for the test. |

The runner binds the Main Watch to a static
[`ExWatch::Storage<64>`](../docs/refdoc/en/api/ExWatch.md#init).
A separate network or device worker uses its own storage local to the runner.
Each store provides 64 I/O slots including internal events, plus 64 post slots.
Keep each store exclusive to its watch at a stable address until `fini()` succeeds.
Workers in `post` and `batch` call `init(8)` to allocate eight I/O slots and 64 post slots
before measurement.

Each watch uses its own I/O handles and timers and releases them before shutdown.
`post()` and `postBatch()` copy only the callback and data addresses.
Senders can reuse data only after confirming that the receiver has finished processing it.
Shutdown waits for the worker threads to finish.
Only the thread running the test updates its statistics.

When a network or device worker runs the test, [IoWorker::process()](src/runner.cpp) calls
`main.setHalt()` at the end of the test to stop the Main Watch loop.
The runner reads the statistics after the worker’s `fini()` returns.
A missing verdict or failure to shut down the worker or Main Watch fails the test even if the
exchange succeeded.

## 3. Core and storage tests

[watch.cpp](src/test/watch.cpp) checks message order, timer expiration, and callback lifetimes.
The producer thread calls `setEvent(2)` and `signal()` on an [ExEvCnt](../libex2/excu/exthread.h).
Main Watch reads the accumulated count of 3 with `getEvent(&n)` and checks that the signal cleared.
On subsequent iterations, the test checks that the registration installed by `ioMod()` survives
when the previous callback returns `Ex_Remove`.
[stream.cpp](src/test/stream.cpp) checks fixed-size storage and partial writes.

| Test | Checks | What one timing sample measures |
| --- | --- | --- |
| `watch` | Checks whole-batch rejection in a 64-slot queue, ordering, event accumulation, and re-registration. | Total elapsed time only, with no individual samples. |
| `callback` | Checks that lifetime expiration releases connections and timers, then repeatedly tests priorities and automatic removal. | One callback registration and one invocation of the list. |
| `timer` | Registers up to 4,096 timers and checks expiration order and the number of calls per timer. | Delay from scheduled expiration to callback entry. |
| `post`, `batch` | Checks the order of each worker’s tasks and the release of its assigned load. | Time from the start of a batch post to acknowledgment of the last item. |
| `stream` | On TCP loopback, pauses a write halfway through the header or just before the last byte. The sender writes the rest after the receiver confirms the first part. | Time from creating a one-way frame to validating it on receipt. |
| `memory` | Checks swapping two arrays, rejecting overlap, copying across ring buffer boundaries, and exhausting and reusing the callback pool. | One storage swap and ring buffer copy. |

For `watch`, `tx` counts events issued and `rx` counts events processed.
The queue saturation check runs separately.
The target number of `timer` calls is `--count` multiplied by `--timers`.
`post` submits items individually, and `batch` submits the entire batch at once.
Both tests send up to `--window` items per batch.
Each worker reports readiness to the Main Watch from `hookStartup`.
The Main Watch starts counting allocations and posting work once all workers report ready.
With `--workers 0`, the Main Watch posts to itself immediately.
Worker startup contributes to `elapsed_us` but does not affect batch round-trip samples.
[ExWatchGroup](../libex2/excu/exwatch.cpp) assigns a cost of 1 to each batch in progress.
Each worker handles one batch at a time.
`tx` and `rx` count items, and `samples` counts completed batches.

## 4. Frames and test coverage

A [frame](src/protocol.h) consists of a 24-byte header and a payload.
The normal payload range is 1–4,096 bytes.
The [TCP stress test](#54-tcp-stress-test) allows up to 65,536 bytes.
Multibyte integers travel most significant byte first.

| Offset | Length | Value |
| --- | --- | --- |
| 0 | 2 B | `EX` identifier |
| 2 | 1 B | Version 1 |
| 3 | 1 B | Request (1) or reply (2) |
| 4 | 4 B | Payload length, excluding the header |
| 8 | 4 B | Sequence number, starting at 1 in each session |
| 12 | 4 B | Session number |
| 16 | 8 B | Monotonic timestamp recorded by the requester (µs) |

The server verifies the byte pattern computed from the session number, sequence number, and byte
offset within the payload.
The reply keeps the request's sequence number, session number, and timestamp.
The client measures round-trip times with its own clock, so the two devices need no clock
synchronization.
A stream checks the header first and delivers a frame once the entire payload arrives.
Each UDP datagram must contain exactly one frame.

The network client and appdemo track replies with [RequestWindow](src/protocol.h).
Each client records send times, payload sizes, and reply flags in a fixed array of up to 64
slots per session.
After checking the payload, each client matches the session, sequence number, send time, and size.
Streams reject out-of-order replies.
UDP accepts them but retains their slots until all preceding replies arrive.
A reordered UDP reply increments `gaps`.
The test can still pass if the missing replies arrive and all replies validate.
A duplicate reply increments `duplicates` and fails the `appcore` test.
Later replies never extend the oldest outstanding request's deadline.
To change connections with replies outstanding, call `abandon()` to obtain the unverified count,
then call `begin()` to start a new session.

One watch owns the request records for each connection.
`record()` records the sequence number once the transport accepts the complete request.
`acknowledge()` returns `Expired` even for a reply that arrives exactly at the oldest outstanding
request’s deadline.
The [reply handler](src/test/network.cpp) calls `client.refresh()` only after validating the reply.
[ExStream](../libex2/excu/exstream.h) tracks I/O inactivity separately from the application’s wait
for a valid reply.

For example, after sending UDP requests 1–3 and receiving only reply 2, `occupied()` returns 3.
Switching connections at that point makes `abandon()` return 2 unanswered requests.
If the connection stays open and reply 1 arrives, `confirmed()` advances to 2 and only slot 3
remains occupied.
`begin()` rejects a new session if any slot is occupied or the timeout is zero.

| Module | Coverage and limits |
| --- | --- |
| [network.cpp](src/test/network.cpp) | A TCP server handles up to 16 simultaneous connections on one port. A Linux local socket server handles one at a time. For UDP, the client tracks the highest contiguous sequence number even if replies arrive out of order. |
| [device.cpp](src/test/device.cpp) | FIFO requests and replies use separate paths. FIFOs and serial ports send one request at a time. |

The [TCP server](src/test/network.cpp) listens with `ExServer`.
For each connection returned by `accept()`, the server registers one `ExSocket` with the same
`WatchNet` instance's `IoMux`.
[WatchNet::IoCapacity](src/testcase.h) provides 64 slots, including internal events and the
listening socket.
`WatchNet::MaxTcpPeers` limits only accepted connections and is currently 16.
When all slots are in use, the server closes only the new connection.
Closing an existing socket frees its slot for a new socket.
On the server, `reconnects` counts new connections that reuse a previously occupied slot.

Each socket has its own frame assembly state, session, sequence number, and reply queue.
Before listening, the server allocates one block and partitions it into per-connection rings.
A normal TCP server reserves two maximum frames (8,240 bytes) each for input and output.
A console server can enable stress mode and reserves 65,536 input and 65,560 output bytes.
Only the UDP responder needs a destination address for each delayed reply.
The server's `--count` applies to the total number of requests across all connections.
A TCP server with no request limit closes only the connection that sent an invalid frame and keeps
the others open.

Network servers can delay replies or periodically skip a reply.
TCP and local socket servers can also disconnect at a specified sequence number.
`--reconnect` sets the number of additional connections after a successful exchange.
`--timeout` limits individual communication waits, and `--deadline` limits the entire test.
Both use milliseconds.
Without `--deadline`, the [command parser](src/command.cpp) leaves server runtime unlimited.
For clients and self-tests, it computes a separate deadline for each test from the count,
reconnection count, interval, and timeout.
When a deadline applies, the runner sets a timer independent of the 20 ms console poll.
If the timer fires early, the runner checks the monotonic clock and rearms it for the time left.
The runner also checks the deadline before reconnecting or writing requests and replies.
When the deadline expires, new sends stop.
Data already handed to the stream can still arrive.

[Run::remaining()](src/runner.cpp) tracks the test budget in 64-bit milliseconds.
When the remaining time exceeds `UINT32_MAX` milliseconds, the runner schedules the timer in stages.
After the last reply, `Run::pass()` checks for interruption and deadline expiry before setting the
verdict.

The Linux serial port self-test uses a pseudoterminal pair.
Verify the actual data rate and wiring separately on the device.
Windows skips the local socket test and the serial port self-test.
[ExSocket](../libex2/excu/exsocket.cpp) calls `WSASocketW` to prevent handle inheritance while
retaining `WSA_FLAG_OVERLAPPED`.
[ExStream](../libex2/excu/exstream.cpp) monitors readiness with `WSAEventSelect`.
To test serial communication, run the server and client separately on a pair of COM ports.

## 5. Integration with appdemo

The [title widget](#51-tcp-connection-in-the-title-widget) shows the status of a server you started
manually.
[Four-channel communication](#52-standard-input-and-four-tcp-channels) describes how `appdemo`
starts and stops a server.
[Validating settings](#53-validating-settings) covers runtime changes and error checks.

### 5.1 TCP connection in the title widget

Run appcore as a TCP server and set `APPDEMO_CORE` in appdemo to the server's address and port.
The title widget in the main window shows connection status, send and receive counts, round-trip
time, and the error count.
Leaving the variable unset skips only the connection for the title widget.
See [Communication tests](README.en.md#communication-tests) for instructions on starting the server
and `appdemo` separately.

[WatchApp](../appdemo/src/watch.cpp) manages the socket and timers of
[CoreClient](../appdemo/src/coreclient.h) on the Main Watch.
When the connection opens, the client starts a new session, sends a 256-byte payload, verifies the
reply, and waits 100 ms before sending the next request.
If connecting or waiting for a reply takes more than three seconds, or if validation fails, the
client closes the socket and reconnects one second later.
On reconnection, the sequence restarts at 1 and the send, receive, and error counts carry over.

On the GUI thread, [WndMain::presentFrame()](../appdemo/src/view/wndmain.cpp) copies the animation
state and the latest communication status string under the same lock.
After releasing the lock, it requests a redraw of the title widget if the string changed.

### 5.2 Standard input and four TCP channels

[Two buttons in appdemo](../appdemo/SDD.en.md#55-appcore-self-tests) launch `appcore` without
arguments.
[CoreTest](../appdemo/src/coretest.cpp) opens dedicated pipes for each child process, sends one
command per line to its standard input, and reads results from its standard output.
`Run appcore` sends `selftest` and closes the write end.
`appcore` prints a verdict for each test and a `SUMMARY` line, then exits at end of input.

[Connect 4](../docs/refdoc/en/app/appdemo.md#connect-4) starts one server process.
The [WatchNet](../appdemo/src/watchnet.h) in `appdemo` connects four TCP sockets to the same port.
The [WatchNet](src/testcase.h) in `appcore` handles the four accepted sockets on one thread.
Each application registers its sockets with the `IoMux` in its own process.

![Shared control pipe and four TCP connections managed by WatchNet in each application](../docs/refdoc/en/app/img/appdemo-appcore.svg)

[View the original diagram](../docs/refdoc/en/app/img/appdemo-appcore.svg)

The server processes one command per line on standard input and writes the result to standard
output.
The TCP sockets exchange frames with a [24-byte header and a payload](#4-frames-and-test-coverage).
When controlling the server directly, use `status` or `stats` to inspect the current settings.

| Step | Standard input | Standard output and behavior |
| --- | --- | --- |
| Listen | `tcp listen 0` | Reports the port assigned by the operating system on `127.0.0.1` as `READY tcp <port>`. |
| Normal mode | `set <pps> <payload_bytes>` | Stores the target rate and payload size, then prints `SET tcp <pps> <payload_bytes>`. |
| Stress test | `set <pps> <payload_bytes> <window>` | Also stores the maximum number of outstanding requests and prints `SET tcp <pps> <payload_bytes> <window>`. |
| Query statistics | `status` or `stats` | Displays `pps` and `size` after configuration, plus `window` during a stress test. |
| Exit | `halt` | Stops the server and exits the process. |

![Sequence of settings changes for one server and four channels](../docs/refdoc/en/app/img/appdemo-appcore-sequence.svg)

[View the original sequence diagram](../docs/refdoc/en/app/img/appdemo-appcore-sequence.svg)

`READY tcp <port>` means the server can accept connections.
`appdemo` opens four connections to that port once every value in `SET tcp` matches the `set`
command.
When the settings change during transmission, all four channels keep their connections open and
pause new requests.

After all four [CoreClient](../appdemo/src/coreclient.h) instances have verified every outstanding
reply, [WgtChannels](../appdemo/src/view/wgtchannels.cpp) sends a single `set` command via
`CoreTest`.
When the acknowledgment matches, all four channels send requests with the new interval and size.
[WatchNet](../appdemo/src/watchnet.h) returns `Pending` while waiting for replies.
Only `Verified` on all four channels allows the change.
`WatchNet` returns `Aborted` if a channel failed to initialize, is retrying, or has unverified
requests from an earlier session.
In that case, `WgtChannels` stops all four channels without sending `set`.

A server started with `tcp listen 0` exits when the control pipe reaches EOF, even without `halt`.
A server on a fixed port continues running after standard input closes.

### 5.3 Validating settings

[checkConsole()](src/appcore.cpp) allows changes only on a TCP server started with
`tcp listen <port>` in interactive mode without a request limit.
In normal mode, [setTraffic()](src/command.cpp) checks the target rate (1–1,000 packets per second)
and payload size (1–4,096 bytes).
A third argument selects the stress test limits.
The function updates `Run::targetPps`, `Run::expectedSize`, and `Run::trafficWindow` together only
when every value is valid.
The server's `pps` shows the target rate.
In the [appdemo terminals](../appdemo/SDD.en.md#57-settings-and-channel-status), `pps` shows the
measured receive rate.

On x86-64 Linux, build with `make appcore` in `extk-1.2/` and run the following command.
It sends valid settings followed by a zero payload size so you can check the rejection and the
previous settings.

```sh
printf '%s\n' 'tcp listen 0' 'set 10 256' 'set 50 512' 'set 20 0' status halt |
    out/dbg/appcore_linux_x64_a.bin
```

| Case | Server output and behavior |
| --- | --- |
| Valid settings | Prints `SET tcp 10 256` and then `SET tcp 50 512`. Subsequent requests must have a 512-byte payload. |
| Invalid settings | Prints `ERROR` for `set 20 0`. The next `status` response still shows `pps=50 size=512`. |
| Mismatched TCP request size | The [server](src/test/network.cpp) checks the payload size and closes only the socket that sent a request with the wrong size. Other connections stay open. |

The command above checks control responses.
The communication test below uses a separate client to reproduce the TCP payload size mismatch.

The Linux [communication test](tests/network.sh) connects a FIFO created with `mkfifo` to the
server's standard input.
It keeps the write end open to test boundary values, invalid input, and a payload size mismatch
after the server confirms the settings.
The [Windows test](tests/win32.sh) checks control commands sent from files and pipes.
On both platforms, the [concurrent TCP test](tests/tcp_peers.py) opens 16 connections to one server
and checks sessions, sequence numbers, and delayed replies on each connection.
It replays a reply after the client reconnects and checks that the client rejects the old session
even when the sequence number matches.
It then checks fragmented 64 KiB payloads on four connections, isolation of a faulty connection, and
reconnection.

### 5.4 TCP stress test

In `appdemo`, [Stress Test](../docs/refdoc/en/app/appdemo.md#stress-test) lets you raise the target
rate to 10,000 packets per second per channel or remove the rate limit.
In `set 0 65536 64`, `0` removes the rate limit, `65536` specifies the payload size in bytes, and
`64` limits outstanding requests per channel.
The client enforces this limit, which ranges from 1 to 64.
When returning to normal mode, `appdemo` sends the two previous settings and the server resets
`Run::trafficWindow` to 0.

The largest frame occupies 65,560 bytes including the header, exceeding the 65,536-byte input buffer
of [ExStream](../libex2/excu/exstream.h).
[Network::frame()](src/test/network.cpp) saves the header separately and consumes it with
`packet->skip` so that the entire payload fits in the input buffer.
After validating the payload, the server writes only the reply header if it can immediately send the
same payload back.
When the output buffer lacks space, the server queues up to 64 headers per connection in request
order.
On `Drained`, `drainReplies()` reconstructs each payload from the session and sequence numbers in
the header and sends it.
If the frame exceeds the size of a single write, the server writes the header and payload
separately.

## 6. Interpreting results

The [runner](src/runner.cpp) reports `PASS`, `FAIL`, `SKIP`, or `STOP` for a successful, failed,
skipped, or interrupted test.
For one test, these verdicts map to exit codes 0, 1, 77, and 130, respectively.
An interrupted [self-test suite](src/appcore.cpp) returns 130 immediately.
A complete run prints one `SUMMARY` and returns 1 if any test failed or 0 otherwise.
[CoreReport](../appdemo/src/corereport.h) checks all 12 names for duplicates and omissions and
verifies the verdict totals and exit code.
It accepts `SKIP` only for `local` and `serial` on Windows.

The [statistics module](src/stats.cpp) collects samples in a fixed-size histogram.
appcore and appdemo measure communication times in microseconds with
[measurementTick()](src/protocol.h).
It uses `ExGetTickCount()` on Linux and `std::chrono::steady_clock` on Windows.
Timer latency uses the same `ExGetTickCount()` clock that sets the expiration time.
On Windows, this clock uses `QueryPerformanceCounter()`.
The two clocks can have different origins.
The [network test](src/test/network.cpp) subtracts the current measurement time from the reply
deadline and passes the remaining interval to
[ExTimer::startUs()](../docs/refdoc/en/api/ExTimer.md#startus).
Windows rounds watch waits up to whole milliseconds, so the callback can run late.

- In communication tests, `tx_bytes` and `rx_bytes` include headers.
  Round-trip self-tests count only the requester side.
  `rx_per_s` and `rx_MiB_s` report messages and MiB received per second over the elapsed test time.
  During a stress test, the server's `rx_MiB_s` includes request headers in the average receive
  rate.
  The `RX MiB/s` display in `appdemo` counts only the reply payloads verified across all four
  channels in the latest measurement interval.
- `min_us`, `avg_us`, and `max_us` give the minimum, mean, and maximum sample values.
  `p99_upper_us` gives the upper bound of the bin containing the 99th percentile, capped at the
  observed maximum.
- In posting tests, `peak_pending` is the highest number of unacknowledged items.
  In stream and socket tests, it is the maximum number of bytes in the output queue.
- `alloc` and `free` count allocation and deallocation calls from the executable and static library
  during the measurement interval.
  For network and device tests, `Run::process()` measures only the call to `watch.process()`.
  Setup of server buffers, connection lifetime objects, and timer arrays falls outside the
  respective measurement intervals.
  `alloc=0 free=0` covers neither the entire process nor allocations inside shared libraries.
  On error, the runner references a static diagnostic string and prints it after measurement.
  MSVC builds and GNU Make builds with `CHECK_ALLOC=n` report `alloc=unmeasured`.
- `memory` fills both slots in the callback pool and checks that the third registration fails.
  The warning `WARN ExCallbackPool appcore-memory` is expected during this exhaustion test.

## 7. Regression tests

On x86-64 Linux, run `make test-appcore-full` from `extk-1.2/`.
The self-tests run first, followed by [network](tests/network.sh), [device](tests/device.sh), and
[stress](tests/stress.sh) tests.

| Test condition | Expected result |
| --- | --- |
| TCP socket reuse | The client rejects an old session’s reply from [tcp_peers.py](tests/tcp_peers.py) even when the sequence number matches. |
| 12 ms send interval, 5 ms test deadline | `tcp`, `udp`, `stream`, `fifo`, and `serial` stop with `timeout=1 errors=1` before sending the second request. |
| `post` and `batch`, 0 and 2 workers, 20 ms test deadline | The deadline takes effect even with a busy queue. With allocation counting enabled, check for `alloc=0 free=0`. |

[compare.py](tests/compare.py) alternates the order of two builds on the same host and excludes
the first pair of measurements.
The comparison requires the target send and receive counts and zero errors, overflows,
allocations, and frees.
The summary reports median messages received per second and median `p99_upper_us`.
