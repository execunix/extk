# appcore

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [한국어](../../ko/app/appcore.md)

`appcore` is a console app for testing watches, callbacks, timers, and communication in `libec2`. The server and client can run in the same process or in separate processes. Connecting [appdemo](appdemo.md#appcore) to the server displays the communication statistics on screen.

## Implementation walkthrough

| Chapter | Key functions |
| --- | --- |
| [01 · The round trip of a TCP request](appcore-01.md) | `Network::sendRequests()` · `frame()` · `drainReplies()` · `receiveReply()` |

## Synopsis

```text
appcore
appcore [--config FILE] --selftest [all|TEST] [OPTIONS]
appcore [--config FILE] --server [--test TEST] [OPTIONS]
appcore [--config FILE] --client [HOST:PORT] [--test TEST] [OPTIONS]
appcore --batch FILE
appcore --help
```

## Description

`--selftest` runs all tests and prints each verdict followed by a `SUMMARY`. Specify a name such as `--selftest tcp` to run a single test.
`--server` and `--client` default to `tcp`. Both roles support `tcp`, `udp`, `local`, `fifo`, and `serial`.

![appcore self-tests and communication modes](img/appcore.svg)

[View original](img/appcore.svg)

| Test | What the test checks |
| --- | --- |
| `watch` | Checks that the 64-slot queue rejects an entire batch when full. Also checks event accumulation and re-registration. |
| `callback` | Releases connections and timers when an object's lifetime ends and checks callback priority and automatic removal. |
| `timer` | Checks expiration order, invocation counts per timer, and lateness relative to scheduled deadlines. |
| `post`, `batch` | Posts individual items or batches to workers and checks processing order and release of the assigned load. |
| `stream` | Checks short writes and frame reconstruction after fragmented reads on a TCP loopback connection. |
| `memory` | Checks external buffer replacement, ring wrap, callback pool exhaustion, and reuse. The exhaustion test may produce one warning. |
| `tcp` | The TCP server handles up to 16 simultaneous connections on one port. |
| `local` | The Linux Unix domain socket server handles one connection at a time. |
| `udp` | Sends one frame per datagram. Tracks out-of-order replies by sequence number and waits for missing replies until the deadline. |
| `fifo` | Exchanges requests and replies over Linux FIFOs or Windows named pipes. |
| `serial` | Uses a pseudoterminal pair for the Linux self-test. Run the server and client separately on two connected ports to test an actual link. |

Windows skips `local` and the `serial` self-test. Use a connected pair of COM ports for the Windows `serial` server and client.

### Concurrent TCP connections

By default, [WatchNet](../../../../appcore/src/testcase.h) monitors the [TCP server](../../../../appcore/src/test/network.cpp) listener and the sockets returned by `accept()` with one `IoMux`. The 64 `IoMux` slots include the wake event and the listening socket. Only accepted sockets count toward the limit of 16 connections. At capacity, the server closes only the new connection. When an existing connection ends, the server can reuse its slot.

The [runner](../../../../appcore/src/runner.cpp) supplies separate [ExWatch::Storage](../api/ExWatch.md#init) instances for the Main Watch and the network worker. With `--workers 0` the Main Watch handles sockets directly. Each connection has separate stream buffers.

The server assembles frames and checks session and sequence numbers separately for each connection. The `--count` limit applies to the total requests across all connections. On the server, `reconnects` counts how often a new connection reuses a slot. A server without a request limit closes only the connection that sent a malformed frame.

## Options

| Option | Behavior and defaults |
| --- | --- |
| `--test TEST` | Select a test from the table above. Only self-tests accept `all`. |
| `--host IP`, `--port N` | The IP address defaults to `127.0.0.1`. TCP defaults to port 5000 and UDP to 5001. Set the server port to `0` to let the OS choose one. The client also accepts IPv6 endpoints such as `--client [::1]:5000`. |
| `--path NAME` | Specify the socket path, pipe base name, or serial port name for a `local`, `fifo`, or `serial` server or client. Omit the option for self-tests. |
| `--baud N` | Select a rate supported by the serial device. The default is 115200 baud. |
| `--count N` | Tests default to 100 iterations, or 10 per timer for `timer`. The server counts requests across all sessions. Its default of `0` sets no request limit. |
| `--size N` | Payload size excluding the header, from 1 to 4096 bytes. The default is 256 bytes. |
| `--window N` | Maximum outstanding requests or items per worker batch, from 1 to 64. Defaults to 64 for `batch` and 1 otherwise. `fifo` and `serial` support only 1. |
| `--workers N` | `post` and `batch` use 0 to 8 workers, with a default of 2. A value of 0 posts to the Main Watch. Communication tests use the Main Watch for I/O at 0 and a dedicated worker at 1. The TCP server defaults to 1. Other communication tests default to 0. |
| `--timers N` | Register 1 to 4096 timers for the `timer` test. The default is one timer. |
| `--interval MS` | Delay between requests in milliseconds. The default is 0 (no added delay). For `timer`, the repeat period defaults to 10 ms and must be positive. |
| `--timeout MS`, `--deadline MS` | The communication timeout defaults to 3000 ms. `--deadline` limits the entire test. By default, self-tests and clients calculate the limit from the test settings. Servers have no overall deadline. |
| `--reconnect N` | In `tcp` and `local` self-tests and clients, reconnect N times after successful sessions. Each session sends `--count` requests. |
| `--delay MS`, `--skip-every N` | Delay replies or skip every Nth reply on `tcp`, `udp`, and `local` servers. The server counts requests across sessions. |
| `--disconnect N` | Close each `tcp` or `local` connection before replying to its Nth request. All fault options default to 0, which disables them. |
| `--config FILE` | Put this option first. The program reads `key=value` defaults from the file and then applies the command-line options. |
| `--batch FILE`, `--help` | Run one command per line from a file or display help, respectively. |

The runner uses separate timers for console input and the test deadline.
It also checks the deadline just before writing each request or reply.
If the deadline has passed, the test stops sending and reports `FAIL` with `test deadline expired`.
Data already submitted to the stream can still arrive after the deadline.

## Controls

With no arguments, the program reads one command per line from standard input (a terminal or pipe) and writes replies to standard output. Examples include `selftest tcp`, `timer start 10 100`, and `post batch 16 1000`.
In a terminal, use `status` or `stats` to inspect live statistics or the last result. Use `stop` to interrupt the current test and `halt` or `quit` to exit the program.

When standard input comes from a pipe or file, [`checkConsole()`](../../../../appcore/src/appcore.cpp) processes control commands during a test only for a server with no request limit, such as `tcp listen 0`. For other tests, the program reads the next command after the test ends. For example, send `timer start 10 5`, `status`, and `stop` on separate lines. After the timer fires five times, `status` prints the test result again and `stop` prints `Idle`.

### TCP server control

Run `appcore` without arguments, then send `tcp listen <port>` to standard input. The TCP server accepts requests without a count limit. The [`set` command](../../../../appcore/src/command.cpp) is available only in this mode. Use `--server` and `--selftest` to run tests directly from the command line.

| Standard input | Action and standard output |
| --- | --- |
| `tcp listen 0` | Listen on `127.0.0.1` at a port assigned by the operating system and print `READY tcp <port>`. |
| `set <pps> <payload_bytes>` | Store the target packet rate (1–1,000 packets/s) and payload size (1–4,096 bytes, excluding the header), then print `SET tcp <pps> <payload_bytes>`. |
| `set <pps> <payload_bytes> <window>` | Store the TCP stress test rate (1–10,000 packets/s, or 0 for unlimited), payload size (1–65,536 bytes), and maximum outstanding requests (1–64), then print `SET tcp <pps> <payload_bytes> <window>`. |
| `status`, `stats` | Show the configured target rate (`pps`), payload size (`size`), and, in stress mode, `window` alongside the server statistics. |
| `stop`, `halt` | `stop` stops the server and waits for another command. `halt` exits the program. |

If a `set` command has invalid syntax or values outside the allowed ranges, the server prints `ERROR` and keeps the previous settings. The settings apply to all connections. If a request’s payload size differs from the configured size, the [server](../../../../appcore/src/test/network.cpp) closes only that connection. Each client controls the interval between requests and the number of outstanding requests. Send `set` with two arguments to return to normal mode. The command-line option `--size` still accepts up to 4,096 bytes.

A server started with `tcp listen 0` exits when it reaches the end of standard input. On Linux, if you [connect a FIFO to the server’s standard input](../../../../appcore/tests/network.sh), keep the write end open between commands. For a fixed port, send a shutdown command or stop the server manually.

[Connect 4](appdemo.md#connect-4) starts one `appcore` process without arguments and sends control commands over a private pipe. Test requests and replies travel over four TCP connections. [Run appcore](appdemo.md#run-appcore) sends a single `selftest` line to a separate process, closes standard input, and reads the verdicts and `SUMMARY` for all self-tests.

### Four-channel sequence

In this example, the operating system assigned port `45659` to the server started by [Connect 4](appdemo.md#connect-4). The port may change between runs. `READY tcp 45659` means the server is listening. `appdemo` sends the defaults and waits for `SET tcp 10 256` before connecting four sockets to that port.

![One server starts and confirms the settings. Four channels exchange TCP frames, change settings together, and shut down.](img/appdemo-appcore-sequence.svg)

[View original](img/appdemo-appcore-sequence.svg) · [Four-channel architecture](appdemo.md#four-channel-architecture)

Connect with the defaults, open `Setup` → `TCP`, and press `+` next to `Packet size` once. [appdemo](../../../../appdemo/src/view/wgtchannels.cpp) pauses new requests on all four channels. After all four have verified their pending replies, it sends a single `set 10 512` command. Once `SET tcp 10 512` arrives, all four channels resume transmission on the existing connections with a 512-byte payload.

Open `Setup` → [Stress Test](appdemo.md#stress-test), enable the test, and set `In flight per channel` to 64. On the `TCP` tab, set `Target rate` to `Unlimited` and `Packet size` to `65536`. The final command is `set 0 65536 64`. Once the server sends `SET tcp 0 65536 64`, each of the four channels can have up to 64 requests outstanding.

`appdemo` waits up to 10 seconds for `READY` and 3 seconds for `SET`. A timeout, an `ERROR` response, or a mismatch in the confirmed settings [stops all four channels](../../../../appdemo/src/coretest.cpp).

### Outstanding requests and deadlines

[RequestWindow](../../../../appcore/src/protocol.h) tracks up to 64 requests. The oldest unconfirmed request’s send time plus `--timeout` determines the deadline. The [network test](../../../../appcore/src/test/network.cpp) schedules the remaining delay with [startUs()](../api/ExTimer.md#startus) and checks the deadline again in the callback.

With `--window 2`, suppose the second reply arrives first. TCP and `local` tests fail on the sequence error. The UDP test increments `gaps` and records the second reply but retains both slots until the first reply arrives. The later reply cannot extend the first request’s deadline.

## Results

`tx` and `rx` count sends and receives. Round-trip self-tests count only the client side. `tx_bytes` and `rx_bytes` include the 24-byte [header](../../../../appcore/src/protocol.h).
The server’s `rx_MiB_s` measures average request throughput since the test started, including headers. The `RX MiB/s` display in `appdemo` counts only verified reply payloads across all four channels over the latest measurement interval.
`samples` counts measurements. Round-trip tests measure each request, while `post` and `batch` measure each group of messages. `min_us`, `avg_us`, and `max_us` give the minimum, mean, and maximum. `p99_upper_us` is the upper bound of the 99th-percentile bucket, capped at the observed maximum.
Check `timeout`, `errors`, `duplicates`, and `gaps` for timeouts, errors, duplicates, and sequence gaps. `alloc` and `free` count allocations and releases during the measurement period.
`post` and `batch` count allocations from the first post after all workers report ready.
The total `elapsed_us` includes worker startup.

## Environment

The program requires neither `DISPLAY` nor a renderer. Set `CHECK_ALLOC=n` in the [build configuration](../../../../appcore/Makefile) to disable allocation counting and display `alloc=unmeasured`.

On Windows, build the `appcore` project for x64 in the Visual Studio 2022 or 2026 solution. The project links `libec2.lib` and the C++ runtime statically. MSVC builds report `alloc=unmeasured` because they do not use the GNU linker's allocation counters.

## Files

In configuration files, omit the leading `--` from option names and assign values as in `count=100`. The program skips blank lines and comments starting with `#`. Specify `--config appcore/appcore.ini` to load the [sample settings](../../../../appcore/appcore.ini).
Batch files separate arguments with whitespace. `--batch FILE` runs the commands in a file in order. `--selftest batch` tests [postBatch()](../api/ExWatch.md#post).
`fifo` appends `.req` and `.rsp` to the base name for requests and replies. Linux places names without a directory under `/tmp/`. If the specified path already exists, the `local` server leaves it in place and fails to start.

## Exit status

| Code | Meaning |
| --- | --- |
| `0` | Success. The full self-test returns 0 if no test fails, even if some were skipped. |
| `1` | Initialization or a test failed. |
| `2` | Invalid command or options, or an unreadable input file. |
| `77` | The single requested test was skipped. |
| `130` | A command-line test was interrupted. |

## Examples

In Windows PowerShell, run the Visual Studio 2026 Release executable from `extk-1.2/` to start the self-tests. For Visual Studio 2022, replace `build-vs2026` with `build-vs2022` in the path.

```powershell
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

Run the examples from `extk-1.2/` on x86-64 Linux. The `appcore` target in the [top-level Makefile](../../../../Makefile) builds `libec2` first.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --selftest
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 100 --window 4 --reconnect 1
```

The last command checks 200 requests across two sessions. `make test-appcore` builds the program and runs all self-tests.

On Linux, `make test-appcore-full` runs the self-tests followed by communication fault, virtual serial port, and stress tests. Connecting two virtual serial ports requires `socat`. On Windows, the same target in MSYS2 MINGW64 runs the self-tests and connects two successive clients to a server over TCP, UDP, and named pipes. On both platforms, the [concurrent TCP test](../../../../appcore/tests/tcp_peers.py) uses Python 3 to open 16 connections to one server and then exchange 64 KiB payloads over four connections under load.

To compare two instrumented Linux executables, pass the baseline and candidate paths in that order to [compare.py](../../../../appcore/tests/compare.py) and specify a new file with `--csv`. After a warm-up, the script alternates the run order and compares median throughput and median `p99_upper_us`. It stops on a send or receive count mismatch, errors, queue overflows, allocations, or frees.

For a two-process test, start the server in the first terminal.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test tcp --port 5000 --count 20 --delay 10
```

When the server prints `READY tcp 5000`, run the following command in the second terminal. The server waits at least 10 ms after processing each request before replying. These delays can overlap across requests. After the server and client process 20 requests, both terminals show `PASS tcp tx=20 rx=20`.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5000 --count 20 --window 4
```

### Configure a TCP server through standard input

On x86-64 Linux, run the following command from `extk-1.2/`. Look for `READY tcp` with the port number, then `SET tcp 10 256` and a status line containing `pps=10 size=256`.

```sh
printf 'tcp listen 0\nset 10 256\nstatus\nhalt\n' | out/dbg/appcore_linux_x64_a.bin
```

In the same environment, send the stress test settings and return to normal mode. The first `status` shows `pps=0 size=65536 window=64`. The second shows `pps=10 size=256`.

```sh
printf '%s\n' 'tcp listen 0' 'set 0 65536 64' status 'set 10 256' status halt |
    out/dbg/appcore_linux_x64_a.bin
```

Both examples check the control commands. Use the [four-channel example](appdemo.md#connect-4) to exchange data.

To display round-trip times on screen, follow the server and demo startup sequence in the [appdemo connection example](appdemo.md#appcore).

## Classification

C++17 console test program for Linux and Windows. Links `libec2` statically.

## See also

[appcore design](../../../../appcore/SDD.en.md) · [Core build](../../../../libex2/CORE.en.md) · [Command processing](../../../../appcore/src/command.cpp) · [ExWatch](../api/ExWatch.md) · [ExStream](../api/ExStream.md) · [ExSocket](../api/ExSocket.md) · [ExDatagram](../api/ExDatagram.md) · [ExSerial](../api/ExSerial.md)
