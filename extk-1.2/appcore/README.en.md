# appcore

[한국어](README.md)

appcore is a console application that tests event handling and communication in
[libec2](../libex2/CORE.en.md).
Self-tests run the server and client in one process.
Run them separately to test communication between processes or devices.
Connect [appdemo](../docs/refdoc/en/app/appdemo.md#appcore) to the server to see send and receive
counts and round-trip times in a `libex2` interface.

[Manual (Korean)](../docs/refdoc/ko/app/appcore.md) ·
[Manual (English)](../docs/refdoc/en/app/appcore.md) ·
[Detailed design](SDD.en.md) · [TCP round-trip walkthrough](../docs/refdoc/en/app/appcore-01.md)

## Building and running self-tests

### Running in a Windows console

Use Visual Studio 2022 or 2026 with the Desktop development with C++ workload and the Windows SDK.
From `extk-1.2/`, open the [VS2022 solution](../build-vs2022/extk-1.2-x64.sln) or the
[VS2026 solution](../build-vs2026/extk-1.2-vs2026.sln).
Set `appcore` as the startup project, select x64, and press Ctrl+F5.
Visual Studio builds `libec2` first, then the console displays `appcore>`.

```text
selftest tcp
timer start 10 100
stats
halt
```

The first two commands each print `PASS` and statistics.
Use `stats` to review the last result and `halt` to exit.

In Developer PowerShell for VS2026, run these commands from `extk-1.2/`.

```powershell
msbuild .\build-vs2026\extk-1.2-vs2026.sln /t:appcore /p:Configuration=Release /p:Platform=x64
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

For VS2022, build `build-vs2022\extk-1.2-x64.sln` and run the executable under `build-vs2022`.
In either version, replace `Release` with `Debug` for a debug build.
MSVC links the C++ runtime statically and reports `alloc=unmeasured` because it omits GNU linker
allocation tracking.

### Building with GNU Make

On x86-64 Linux, run the following command from `extk-1.2/`.
GCC must support C++17 and POSIX threads.
`make appcore` builds the application and the static core library.

```sh
make test-appcore
```

On Windows, run this command from `extk-1.2/` in an MSYS2 shell.
`CONF_SDK=MSYS64` selects GCC and the build tools in the MSYS2 `/mingw64/bin/` directory.

```sh
make CONF_SDK=MSYS64 test-appcore
```

If MSYS2 is installed in `C:\home\bin\msys64`, you can also run the self-tests and integration tests
from `extk-1.2/` in PowerShell.

```powershell
& C:\home\bin\msys64\usr\bin\make.exe CONF_SDK=MSYS64 test-appcore-full
```

### Test results and executables

`--selftest` prints a verdict and statistics for each test.
On Linux, the final line reads `SUMMARY pass=12 fail=0 skip=0` when all 12 tests pass.

| Tests | What they check |
| --- | --- |
| `watch`, `callback`, `timer` | Events, queue saturation, callback lifetimes, timer order, and latency |
| `post`, `batch` | Ordering of individual and batch posts, worker assignment, and completion |
| `stream`, `memory` | Fragmented input, fixed buffer boundaries, and callback pool exhaustion and reuse |
| `tcp`, `udp`, `local` | Frame and sequence validation, loss detection, and TCP and local socket reconnections |
| `fifo`, `serial` | Request and reply exchanges over pipes and serial ports |

The `memory` test may issue one warning when it exhausts the callback pool.
Windows skips `local` and the `serial` self-test that uses a pseudoterminal.
When all ten default tests pass on Windows, the summary reads `SUMMARY pass=10 fail=0 skip=2`.
You can also test serial communication on Windows with a pair of connected COM ports.
In MSYS2, `make CONF_SDK=MSYS64 test-appcore-full` runs the self-tests and then connects two clients
in succession over [TCP, UDP, and named pipes](tests/win32.sh).

| Environment | Executable |
| --- | --- |
| Linux x86-64 | `out/dbg/appcore_linux_x64_a.bin` |
| Windows MINGW64 | `out/dbg/appcore_win32_x64_a.exe` |
| Windows VS2022 | `build-vs2022/appcore/x64/Debug/appcore.exe` |
| Windows VS2026 | `build-vs2026/appcore/x64/Debug/appcore.exe` |
| i.MX8 Linux | `out/dbg/appcore_linux_a64_a.bin` |

To build for i.MX8, open a separate shell on the Linux host and run these commands from `extk-1.2/`.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 appcore
```

## Communication tests

Run these examples from `extk-1.2/` on x86-64 Linux.
Start the server in the first terminal.

```sh
out/dbg/appcore_linux_x64_a.bin --server --port 5000
```

When `READY tcp 5000` appears, run the client in a second terminal.
The client completes 100 round trips per session and reconnects once, for a total of 200 exchanges.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5000 --count 100 --reconnect 1
```

The server handles up to 16 simultaneous TCP connections on one port.
By default, one `WatchNet` thread monitors the connected sockets with `IoMux`.
When all 16 slots are in use, the server closes only the new connection.
It can accept another connection as soon as a slot becomes available.

Connect [appdemo](../docs/refdoc/en/app/appdemo.md#appcore) to the same server to see send and
receive counts and the round-trip time in the title widget.

```sh
make CONF_X11=y appdemo
(cd appdemo && APPDEMO_CORE=127.0.0.1:5000 ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

Press Ctrl+C to stop the server.
To connect from another device, specify the server's IP address in the server's `--host` option and
the client's destination address.

## Controlling a TCP server over standard input

When started without arguments, appcore reads one command per line from standard input and replies
on standard output.
On x86-64 Linux, try piping commands from `extk-1.2/`.

```sh
printf 'tcp listen 0\nset 10 256\nstatus\nhalt\n' | out/dbg/appcore_linux_x64_a.bin
```

1. `tcp listen 0` reports the port assigned by the operating system as `READY tcp <port>`.
2. `set 10 256` sets the target rate to 10 packets per second and the payload size to 256 bytes.
   `SET tcp 10 256` confirms that the server applied both values.
3. Use `status` or `stats` to check for `pps=10 size=256`.
4. Use `halt` to stop the server and exit.

Only servers started with `tcp listen <port>` in interactive mode without a request limit accept the
[`set` command](../docs/refdoc/en/app/appcore.md#controls).
The client controls the send interval and the number of outstanding requests.
The server verifies the payload size, excluding the header, and the byte pattern.

| Mode | Standard input | Target rate per channel | Payload size | Outstanding requests |
| --- | --- | --- | --- | --- |
| Normal | `set <pps> <payload_bytes>` | 1–1,000 pps | 1–4,096 bytes | 1 in `appdemo` |
| Stress test | `set <pps> <payload_bytes> <window>` | 1–10,000 pps or 0 (unlimited) | 1–65,536 bytes | 1–64 |

For example, sending `set 0 65536 64` produces `SET tcp 0 65536 64`.
Check for `pps=0 size=65536 window=64` in the `status` output.
Send `set 10 256` again to return to normal mode.
The command-line option `--size` accepts up to 4,096 bytes.

[Connect 4 in appdemo](../docs/refdoc/en/app/appdemo.md#connect-4) starts one `appcore` process,
sends settings over a dedicated pipe, and connects four TCP sockets to the same server port.
When you change the settings, `appdemo` sends a single `set` command after all four channels have
verified their outstanding replies.
All four channels resume transmission with the new settings once the server's `SET tcp` response
matches the request.
A settings change stops all four channels if any channel failed to initialize, is retrying,
or has unverified requests from a previous session.
Select `Disconnect` and then `Connect 4` to start again.
Enable [Stress Test](../docs/refdoc/en/app/appdemo.md#stress-test) to see the measured receive rate
and average round-trip time across all four channels.
`Run appcore` sends a single `selftest` line to the child process and closes its input.
Standalone runs still support `--server` and `--selftest`.
See [Four-channel communication](SDD.en.md#52-standard-input-and-four-tcp-channels) for the role of
each application and [Validating settings](SDD.en.md#53-validating-settings) for responses to
invalid settings and requests.

## Repeat runs and regression tests

On Windows, you can redirect standard input from a file or pipe.
A running server with no request limit accepts `status` and `stop`.
To test the MSVC executable, run the following command from `extk-1.2/` in an MSYS2 shell.
The script checks file and pipe input, TCP configuration commands, and successive connections from
two clients over TCP, UDP, and named pipes.

```sh
bash appcore/tests/win32.sh build-vs2026/appcore/x64/Release/appcore.exe
```

On x86-64 Linux, run these commands from `extk-1.2/`.
Command-line arguments can override values in the [configuration file](appcore.ini).
`--batch` reads one command per line.

```sh
out/dbg/appcore_linux_x64_a.bin --config appcore/appcore.ini --selftest tcp --count 20
printf 'timer start 10 100\npost batch 64 1000\n' | out/dbg/appcore_linux_x64_a.bin
make test-appcore-full
```

On Linux, `make test-appcore-full` runs the self-tests, then checks
[communication and fault handling](tests/network.sh),
[pipes and virtual serial ports](tests/device.sh), and
[stress tests and command processing](tests/stress.sh).
The [concurrent TCP test](tests/tcp_peers.py) uses Python 3 on both Linux and Windows.
It connects 16 clients to one server, then sends and receives 64 KiB payloads on four connections in
the stress test.
Linux also requires Bash and GNU coreutils.
Without `socat`, only the virtual serial port test that connects two processes is skipped.
With large UDP payloads and many outstanding requests, the kernel receive queue may drop packets.
Lower `--size` or `--window` and compare the results.

## Comparing throughput and latency across builds

The [comparison tool](tests/compare.py) tests single and batch posts across watches, local
batch posts, and the TCP and UDP self-tests.
Use two allocation-instrumented builds with the same options on x86-64 Linux.
From `extk-1.2/`, place the baseline executable in `out/baseline/` and run these commands.

```sh
make appcore RELEASE_BUILD=y OUTDIR="$PWD/out/candidate"
python3 appcore/tests/compare.py out/baseline/appcore_linux_x64_a.bin \
    out/candidate/appcore_linux_x64_a.bin --rounds 11 --csv out/pairs.csv
```

For each test, the tool warms up both builds once, then measures 11 pairs in alternating order.
It writes per-run data to a new CSV file and prints median throughput and the median p99 latency
upper bound to standard output.
The comparison stops if message counts differ from the target or a run reports errors, queue
overflows, allocations, or frees.
The tool rejects builds that report `alloc=unmeasured`.
