# appcore

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [한국어](../../ko/app/appcore.md)

`appcore` is a console app that tests watches, callbacks, timers, and communication in `libec2`. Run the server and client separately or use one process for both endpoints. Connect [appdemo](appdemo.md#appcore) to the server to see communication statistics on screen.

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
| `tcp`, `local` | Checks requests and replies over TCP or Linux Unix domain sockets. The server handles one connection at a time. |
| `udp` | Sends one frame per datagram. Tracks out-of-order replies by sequence number and waits for missing replies until the deadline. |
| `fifo` | Exchanges requests and replies over Linux FIFOs or Windows named pipes. |
| `serial` | Uses a pseudoterminal pair for the Linux self-test. Run the server and client separately on two connected ports to test an actual link. |

Windows skips `local` and the `serial` self-test. Use a connected pair of COM ports for the Windows `serial` server and client.

## Options

| Option | Behavior and defaults |
| --- | --- |
| `--test TEST` | Select a test from the table above. Only self-tests accept `all`. |
| `--host IP`, `--port N` | The numeric address defaults to `127.0.0.1`. TCP defaults to port 5000 and UDP to 5001. Set the server port to `0` to let the OS choose one. The client also accepts IPv6 endpoints such as `--client [::1]:5000`. |
| `--path NAME` | Specify the socket path, pipe base name, or serial port name for a `local`, `fifo`, or `serial` server or client. Omit the option for self-tests. |
| `--baud N` | Select a rate supported by the serial device. The default is 115200 baud. |
| `--count N` | Defaults to 100 iterations or 10 per timer for `timer`. The server counts incoming requests across sessions. The default of `0` keeps the server running. |
| `--size N` | Payload size excluding the header, from 1 to 4096 bytes. Defaults to 256. |
| `--window N` | Maximum outstanding requests or items per worker batch, from 1 to 64. Defaults to 64 for `batch` and 1 otherwise. `fifo` and `serial` support only 1. |
| `--workers N` | `post` and `batch` use 0 to 8 workers, with a default of 2. A value of 0 posts to the Main Watch. Communication tests use the Main Watch by default or a single I/O worker with 1. |
| `--timers N` | Register 1 to 4096 timers for `timer`. Defaults to 1. |
| `--interval MS` | Delay between requests. The default of 0 sends as soon as possible. For `timer`, the repeat period defaults to 10 ms and must be positive. |
| `--timeout MS`, `--deadline MS` | The communication timeout defaults to 3000 ms. `--deadline` limits the entire test. By default, self-tests and clients calculate the limit from the test settings, and servers have no overall deadline. |
| `--reconnect N` | Add N connections after successful sessions in a `tcp` or `local` self-test or client. Each session sends `--count` requests. |
| `--delay MS`, `--skip-every N` | Delay replies or suppress every Nth reply on `tcp`, `udp`, and `local` servers. The server counts requests across sessions. |
| `--disconnect N` | Close each `tcp` or `local` connection before replying to its Nth request. All fault options default to 0, which disables them. |
| `--config FILE` | Put this option first. The program reads `key=value` defaults from the file and then applies the command-line options. |
| `--batch FILE`, `--help` | Run one command per line from a file or display help, respectively. |

## Controls

With no arguments, the program reads commands from standard input. Examples include `selftest tcp`, `timer start 10 100`, and `post batch 16 1000`.
In an interactive terminal, use `status` or `stats` to inspect live statistics or the last result. Use `stop` to interrupt the current test and `halt` or `quit` to exit the program.

## Results

`tx` and `rx` count sends and receives. Round-trip self-tests count only the client side. `tx_bytes` and `rx_bytes` include the 24-byte [header](../../../../appcore/src/protocol.h).
`samples` counts measurements. Round-trip tests measure each request, while `post` and `batch` measure each group of messages. `min_us`, `avg_us`, and `max_us` give the minimum, mean, and maximum. `p99_upper_us` is the upper bound of the 99th-percentile bucket, capped at the observed maximum.
Check `timeout`, `errors`, `duplicates`, and `gaps` for timeouts, errors, duplicates, and sequence gaps. `alloc` and `free` count allocations and releases during the measurement period.

## Environment

The program requires neither `DISPLAY` nor a renderer. Set `CHECK_ALLOC=n` in the [build configuration](../../../../appcore/Makefile) to disable allocation counting and display `alloc=unmeasured`.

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

Run the examples from `extk-1.2/` on x86-64 Linux. The `appcore` target in the [top-level Makefile](../../../../Makefile) builds `libec2` first.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --selftest
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 100 --window 4 --reconnect 1
```

The last command checks 200 requests across two sessions. `make test-appcore` builds the program and runs all self-tests.
On Linux, `make test-appcore-full` runs the self-tests followed by communication fault, virtual serial port, and stress tests. Connecting two virtual serial ports requires `socat`. On Windows, the same target in MSYS2 MINGW64 runs the self-tests and connects two successive clients to a server over TCP, UDP, and named pipes.

For a two-process test, start the server in the first terminal.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test tcp --port 5000 --count 20 --delay 10
```

When the server prints `READY tcp 5000`, run the following command in the second terminal. The server delays each reply by 10 ms. After processing 20 requests, both terminals show `PASS tcp tx=20 rx=20`.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5000 --count 20 --window 4
```

To display round-trip times on screen, follow the server and demo startup sequence in the [appdemo connection example](appdemo.md#appcore).

## Classification

C++17 console test program for Linux and Windows. Links `libec2` statically.

## See also

[appcore design (Korean)](../../../../appcore/SDD.md) · [Core build (Korean)](../../../../libex2/CORE.md) · [Command processing](../../../../appcore/src/command.cpp) · [ExWatch](../api/ExWatch.md) · [ExStream](../api/ExStream.md) · [ExSocket](../api/ExSocket.md) · [ExDatagram](../api/ExDatagram.md) · [ExSerial](../api/ExSerial.md)
