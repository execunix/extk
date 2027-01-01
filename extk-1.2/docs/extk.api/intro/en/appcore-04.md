# [appcore-04] Building libec2 and appcore on Linux and Windows

[한국어](../appcore-04.md)

[All articles](README.md) · Article 08 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=8) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-guide.html) · [Previous article](appcore-03.md) · [Next article](libex2-01.md)

## Overview

On Linux, run `appcore_linux_x64_a.bin`. In the Windows console, run `appcore.exe` built with Visual Studio or `appcore_win32_x64_a.exe` built with MSYS2. Each executable links the target platform's `libec2` statically, so the self-tests can run without a display.

This article covers building the core library and test application, then linking the [UDP client from Part 03](appcore-03.md#2-complete-example-for-a-single-request) yourself. Finally, verify communication between two processes and check the round-trip time in the `appdemo` title widget.

**Key points**

- When you run `make appcore`, the [top-level Makefile](../../../../Makefile) builds the static core library first.
- On Windows, build the `appcore` project in Visual Studio or set `CONF_SDK=MSYS64` in MSYS2 to select the 64-bit MinGW-w64 GCC toolchain.
- `test-core` runs the library regression tests. `test-appcore-full` runs the application's self-tests followed by platform-specific communication tests.

**Contents**

1. [Building on Linux](#1-building-on-linux)
2. [Building on Windows](#2-building-on-windows)
3. [Compiling and linking the UDP example](#3-compiling-and-linking-the-udp-example)
4. [Checking the test results](#4-checking-the-test-results)
5. [Release builds and cross-compilation](#5-release-builds-and-cross-compilation)
6. [Checking the round-trip time in appdemo](#6-checking-the-round-trip-time-in-appdemo)

## 1. Building on Linux

On an x86-64 Linux host, install GCC with C++17 and POSIX thread support, GNU Make, and standard shell tools. Run all build commands in this article from the project root, `extk-1.2/`. On the Linux host, omit `CONF_SDK`.

By default, the build uses [watch_alloc.h](../../../../appdemo/tests/watch_alloc.h) to count memory allocations. If you copy only part of the source tree, include that header in the same location or disable measurement with `make -j4 CHECK_ALLOC=n appcore`. The build does not require the `appdemo` executable.

```sh
make -j4 appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --size 8 --count 1 --window 1
```

After building, check loopback communication with one request. The 8-byte payload and 24-byte [header](../../../../appcore/src/protocol.h) make both the request and the reply 32 bytes long.
Look for `PASS tcp tx=1 rx=1 tx_bytes=32 rx_bytes=32` at the start of the result. See [Part 01](appcore-01.md#1-sending-two-16-byte-payloads) for a test that sends two requests in succession. To build only the core, run `make -j4 libec2`.

| Build step | Makefile | Debug output on x86-64 Linux |
| --- | --- | --- |
| Select tools and output paths | [mkcore/config.mk](../../../../mkcore/config.mk) | Output directory `out/dbg/`, architecture suffix `_x64` |
| Compile and archive the core sources | [libex2/core.mk](../../../../libex2/core.mk) | `out/dbg/libec2_linux_x64.a` |
| Compile and link the test program | [appcore/Makefile](../../../../appcore/Makefile) | `out/dbg/appcore_linux_x64_a.bin` |

![On Linux and Windows, appcore and the UDP example link against the static core library for their platform. Windows also links against Winsock.](img/appcore-04-01-build.svg)

The `make appcore` target builds the executables shown in blue. [Section 3](#3-compiling-and-linking-the-udp-example) builds `udp_once` and `udp_once.exe` separately with the same core library.

Both `libec2` and `appcore` define `EX_CORE_ONLY`. This configuration needs no display selection with `CONF_X11`. The console library `libec2` and the UX library `libex2` share classes and global state, so link each executable with only one of them.

## 2. Building on Windows

### 2.1. MSYS2 shell

On Windows, use GNU Make and the MINGW64 versions of GCC and Binutils in MSYS2. Run these commands from `extk-1.2/` to check the installed compiler's target and threading model.

```sh
/mingw64/bin/g++ -dumpmachine
/mingw64/bin/g++ -v 2>&1 | grep 'Thread model'
make -j4 CONF_SDK=MSYS64
```

Check that the first two commands report `x86_64-w64-mingw32` and `Thread model: posix`. With `CONF_SDK=MSYS64`, the default build target is `appcore`. Running `make CONF_SDK=MSYS64 appcore` has the same effect. To build only the core, run `make CONF_SDK=MSYS64 libec2`.

| File | Path |
| --- | --- |
| Static core library | `out/dbg/libec2_win32_x64.a` |
| Test executable | `out/dbg/appcore_win32_x64_a.exe` |

`/mingw64/bin/` corresponds to `mingw64\bin\` under the MSYS2 installation directory. Run the executable from the MINGW64 shell so it can find the MinGW runtime DLLs.

### 2.2. PowerShell

If MSYS2 is installed in `C:\home\bin\msys64`, change to `extk-1.2/` in PowerShell and run the following commands.

```powershell
$make = 'C:\home\bin\msys64\usr\bin\make.exe'
& $make -j4 CONF_SDK=MSYS64 appcore
& $make CONF_SDK=MSYS64 test-appcore-full
```

If MSYS2 is installed elsewhere, adjust the path on the first line. The [build configuration](../../../../mkcore/config.mk) searches `/mingw64/bin` and `/usr/bin` first for build and test commands. The PowerShell session's `PATH` stays unchanged.

### 2.3. Visual Studio 2022 and 2026

From `extk-1.2/`, open the [VS2022 solution](../../../../build-vs2022/extk-1.2-vs2022.sln) or [VS2026 solution](../../../../build-vs2026/extk-1.2-vs2026.sln). Set `appcore` as the startup project, select `Release | x64`, and press Ctrl+F5. Visual Studio builds `libec2.lib` and `appcore.exe` and opens the console.

At the `appcore>` prompt, enter `selftest tcp` to run the TCP test. Enter `stats` to review the result and `halt` to exit. After building with VS2026, run the full self-test suite from `extk-1.2/` in PowerShell.

```powershell
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

The VS2022 output path is `build-vs2022/appcore/x64/Release/appcore.exe`. Both projects report `alloc=unmeasured` because they omit the GNU linker's allocation instrumentation.

## 3. Compiling and linking the UDP example

Save the [complete example from Part 03](appcore-03.md#2-complete-example-for-a-single-request) as `extk-1.2/out/udp_once.cpp`. The following commands use the static library from the default debug build.

### 3.1. Linux x86-64

On Linux, run these commands from `extk-1.2/`.

```sh
g++ -std=c++17 -Wall -Wextra -DEX_CORE_ONLY -Ilibex2/excu -Iappcore/src \
    out/udp_once.cpp out/dbg/libec2_linux_x64.a -pthread -o out/udp_once
```

### 3.2. Windows x86-64

In the MSYS2 MINGW64 shell, run these commands from `extk-1.2/`.

```sh
g++ -std=c++17 -Wall -Wextra -DWIN32 -DEX_CORE_ONLY -Ilibex2/excu -Iappcore/src \
    out/udp_once.cpp out/dbg/libec2_win32_x64.a -pthread -lws2_32 -o out/udp_once.exe
```

The compiler uses `-Ilibex2/excu` to find `<excu2.h>` and `-Iappcore/src` to find the test header `protocol.h`. Place the static library after the example source that references it. On Windows, follow it with the Winsock library, `-lws2_32`.

### 3.3. Running the client and server in separate terminals

On either platform, open two terminals in `extk-1.2/` and use the commands in the same row. Wait for `READY udp 5001` in the first terminal before running the second command.

| Environment | First terminal | Second terminal |
| --- | --- | --- |
| Linux | `out/dbg/appcore_linux_x64_a.bin --server --test udp --count 1` | `out/udp_once` |
| Windows MINGW64 | `out/dbg/appcore_win32_x64_a.exe --server --test udp --count 1` | `out/udp_once.exe` |

The server prints `PASS udp tx=1 rx=1 tx_bytes=40 rx_bytes=40` and the client prints `PASS UDP reply (16-byte payload)`. In the [test that skips replies](appcore-03.md#4-comparing-normal-replies-with-skipped-replies), the client's exit status changes to 2.

## 4. Checking the test results

Choose one of the following three targets to automate the tests.

| Target | Tests included |
| --- | --- |
| `test-core` | Runs the [core regression tests](../../../../libex2/CORE.en.md#verification) for watches, streams, fixed-size buffers, and reuse. |
| `test-appcore` | Runs the [twelve tests](appcore-01.md#4-the-twelve-self-tests) with `appcore --selftest`. |
| `test-appcore-full` | Runs the self-tests followed by platform-specific shell scripts. |

On x86-64 Linux, run the following command from `extk-1.2/`.

```sh
make -j4 test-core test-appcore-full
```

On Windows, change to `extk-1.2/` in the MSYS2 shell and run the following command for the same coverage.

```sh
make -j4 CONF_SDK=MSYS64 test-core test-appcore-full
```

| Platform | Expected self-test summary | Subsequent integration tests |
| --- | --- | --- |
| Linux | `SUMMARY pass=12 fail=0 skip=0` | [Disconnects and missing replies](../../../../appcore/tests/network.sh), [FIFOs and virtual serial ports](../../../../appcore/tests/device.sh), and [load and command handling](../../../../appcore/tests/stress.sh) |
| Windows | `SUMMARY pass=10 fail=0 skip=2` | The [TCP, UDP, and named pipe tests](../../../../appcore/tests/win32.sh) connect two clients in succession. |

`SUMMARY` counts only the self-tests. Integration tests run afterward, so monitor the output until `make` finishes. On both platforms, the [concurrent TCP connection test](../../../../appcore/tests/tcp_peers.py) requires Python 3. The test connects 16 clients to one server simultaneously. The stress test sends and receives 64 KiB at a time on each of four connections.

Linux requires Bash and GNU coreutils. Without `socat`, the integration test that connects two virtual serial ports is skipped. The `serial` self-test still runs using a pseudoterminal pair within a single process.

Windows skips the `local` and `serial` self-tests. For connected ports on physical devices, see the [serial port path and baud rate options](../../../refdoc/en/app/appcore.md#options).

## 5. Release builds and cross-compilation

To build just `appcore` in release mode on a Linux host, set `RELEASE_BUILD=y` in `extk-1.2/`.

```sh
make -j4 RELEASE_BUILD=y appcore
out/rel/appcore_linux_x64_a.bin --selftest
```

On Windows, run the following command from `extk-1.2/` in the MSYS2 shell.

```sh
make -j4 CONF_SDK=MSYS64 release
```

The default output directory changes from `out/dbg/` for debug builds to `out/rel/` for release builds. Filenames stay the same. If you set `OUTDIR`, the build uses that path as given. Use separate directories to keep both configurations.

On Linux, changing the I/O wait mechanism with `CPPFLAGS=-DIOMUX_PPOLL` also changes the memory layout of `ExWatch`. The top-level Makefile can build `appcore` and the core together. When compiling the example from Part 03 manually, pass the same `-DIOMUX_PPOLL` flag used for the core.

### Building an executable for i.MX8

On a Linux host with the i.MX8 SDK installed, open a separate shell and change to `extk-1.2/`. Load the SDK environment and build for AArch64.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make -j4 CONF_SDK=MX8 appcore
```

The debug executable is `out/dbg/appcore_linux_a64_a.bin`. Copy it to the target board and run `./appcore_linux_a64_a.bin --selftest tcp` from its directory to verify loopback communication. Record the virtual serial port test on the host and the physical port test on the board separately.

## 6. Checking the round-trip time in appdemo

On x86-64 Linux with X11, open two terminals in `extk-1.2/`. Start the TCP server in the first terminal. Omitting `--count` keeps the server listening for new connections.

```sh
out/dbg/appcore_linux_x64_a.bin --server --port 5000
```

Wait for `READY tcp 5000`, then set up the [appdemo build environment](../../../../appdemo/README) and run the demo in the second terminal.

```sh
make -j4 CONF_X11=y appdemo
(cd appdemo && APPDEMO_CORE=127.0.0.1:5000 ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

The title widget in the main window displays `appcore TCP`, and the transmit (`TX`) and receive (`RX`) counts increase. `RTT` shows the round-trip time in milliseconds for the last verified reply. `ERR` shows the cumulative error count. Press Ctrl+C in the first terminal to stop the server. The connection state changes to `retry`. When you restart the server, [CoreClient](../../../../appdemo/src/coreclient.h) sends requests on a new connection.

### 6.1. How connection status reaches the title widget

On the Main Watch in `appdemo`, `CoreClient::describe()` stores the latest status as a string. When [WndMain::updateFrame()](../../../../appdemo/src/view/wndmain.cpp) updates the animation, `postFrame()` asks the GUI thread to display the frame. If a notification is already pending or presentation is in progress, the next notification is deferred. Several replies may therefore appear in a single update.

![The Main Watch sends a frame notification without taking the GUI lock. The GUI thread holds the GUI lock, briefly locks the Main Watch to copy the status, then releases the Main Watch lock before updating the title widget.](img/appcore-04-02-gui-locks.svg)

The [main window](../../../../appdemo/src/view/wndmain.cpp) uses `frameSession` in the notification to discard late requests from a previous display session. This session ID is independent of the TCP session ID. The GUI thread copies the communication status string at presentation time.

1. The GUI thread enters `presentFrame()` with the GUI mutex held. It also acquires the Main Watch mutex with `frameWatch->guard()`, checks the session, and copies the frame and status string.
2. The Main Watch lock is released once the copy is complete. The GUI thread calls `setTitle()` and `damage()` only if the title has changed. The Main Watch can now process the next reply.
3. If the main window still exists, `finishFrame()` briefly locks the Main Watch again, clears the presentation flag, and sends another notification if the frame changed in the meantime.

The same lock order matters during shutdown. The GUI thread may need to reacquire the Main Watch lock to finish displaying the frame. [ExApp::runGui()](../../../../libex2/extk/exapp.cpp) releases the Main Watch lock before waiting for the GUI thread to exit in `gui.fini()`.

### 6.2. Connecting four channels and changing their settings

[Build both apps with the same configuration](../../../refdoc/en/app/appdemo.md#connecting-to-appcore), then select `Right Panel` → `Connect 4` in `appdemo`. This mode requires neither `APPDEMO_CORE` nor a separately launched server. All four translucent terminals on the right show the same server port, and each channel's `RX` count increases.

`appdemo` starts a single `appcore` process without arguments. It sends `tcp listen 0` on standard input and reads the port from `READY tcp <port>` on standard output. With the default settings, it sends `set 10 256` once and checks for `SET tcp 10 256`. The `WatchNet` instance in `appdemo` then connects four sockets to the same port. The `WatchNet` instance in `appcore` registers all four accepted sockets with `IoMux`. The [four-channel architecture diagram](../../../refdoc/en/app/appdemo.md#four-channel-architecture) shows the pipe that carries control commands and the TCP connections that carry test data.

On the first tab of `Setup`, `TCP`, click `+` once next to `Packet size`. `appdemo` pauses new requests on all four channels, verifies all outstanding replies, and sends one line to the server, `set 10 512`. After receiving `SET tcp 10 512`, all four connections resume sending with the new payload size.

![The four channels keep their TCP connections and share a single settings acknowledgment. If the settings match, all four resume sending 512-byte payloads. If the check fails, all four stop.](img/appcore-04-03-settings.svg)

[Figure 04-03 · View original](img/appcore-04-03-settings.svg)

The `512 B` shown in each terminal is the payload size. Each TCP test frame totals 536 bytes including the 24-byte [header](../../../../appcore/src/protocol.h). The `Target rate` stays at 10 packets per second per channel. The `pps` value at the bottom of each terminal shows the actual replies received per second. See the [four-channel sequence](../../../refdoc/en/app/appcore.md#four-channel-sequence) for the steps from connection to shutdown after clicking `Disconnect`.

## Wrapping up

The self-tests, the custom UDP client, and the GUI app that displays TCP status all use the same frame format. When connecting a new device, keeping a known working server or client at one end helps isolate problems.

This concludes the appcore console series. The next series explores how to build a user experience (UX) with [libex2](libex2-01.md). The first example draws a rectangle in a window and connects a callback to handle clicks. Thank you for reading.

## References

- [The mkcore build system and configuration](libex2-06.md)
- [Running appcore](../../../../appcore/README.en.md) · [appcore detailed design](../../../../appcore/SDD.en.md)
- [Title widget TCP connection](../../../refdoc/en/app/appdemo.md#appcore) · [Four-channel communication](../../../refdoc/en/app/appdemo.md#connect-4)
