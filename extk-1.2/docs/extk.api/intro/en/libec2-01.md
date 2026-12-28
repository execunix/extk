# [libec2-01] Getting started with libec2 and its core API

[한국어](../libec2-01.md)

[All articles](README.md) · Article 01 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=1) · [Blog (Korean)](https://www.execunix.net/2026/12/libex2-api-extk-12.html) · [Next article](libec2-02.md)

## Overview

**libec2** is a static library for building console applications on Linux and Windows. Use it to read device data, check whether a reply arrived within a deadline, or print test results one line at a time. These programs can run without a display.

In this article, you'll write a program that prints `tick 1` through `tick 3` at 100 ms intervals and then exits. The same callbacks, event loop, and timers also drive widget behavior in [libex2](libex2-01.md).

**Key points**

- `ec2.h` exposes the entire public core API. You can use it without X11, Cairo, or font libraries.
- Register the Main Watch with `ExInitProcess()` and initialize it with `init(n, 0)` to run the loop on the current thread without creating another thread.
- The console library `libec2` omits `ExMsg`, widgets, windows, and modal loops. Use `post()` or `ExEvent` to notify another watch of pending work.

**Contents**

1. [Core features](#1-core-features)
2. [Build and run your first program](#2-build-and-run-your-first-program)
3. [Process startup and shutdown](#3-process-startup-and-shutdown)
4. [Basic types and utilities](#4-basic-types-and-utilities)
5. [Checking types without RTTI](#5-checking-types-without-rtti)

## 1. Core features

[appcore](appcore-01.md) prints communication test results to the console. Connect [appdemo](appcore-04.md#6-checking-the-round-trip-time-in-appdemo) to the appcore server to see send and receive counts and round-trip times in the title widget. Both applications communicate over sockets. `appdemo` uses `libex2` to process input and redraw widgets.

![The same sources build separate libraries for console applications (libec2) and user interfaces (libex2). appcore prints results, and appdemo exchanges data with the server and updates the title widget.](img/libec2-01-01-console-ux.svg)

[core.mk](../../../../libex2/core.mk) builds `libec2` from the files in `extk-1.2/libex2/` that have no display dependencies. Both libraries provide the features in the table below.

| Feature | Classes and functions | Where to look |
| --- | --- | --- |
| Callbacks and lifetimes | `ExCallback`, `ExCallbackList`, `ExListenerList`, `ExLink`, `ExLife` | [libec2-02](libec2-02.md) |
| Event loop | `ExWatch`, `ExWatchGroup` | [libec2-03](libec2-03.md) · [ExWatchGroup reference](../../../refdoc/en/api/ExWatch.md#exwatchgroup) |
| Time, signals, and threads | `ExTimer`, `ExEvent`, `ExMutex`, `ExAutoLock`, `ExThread` | [libec2-04](libec2-04.md) |
| Streams and communication | `ExStream`, `ExIoFifo`, `ExSerial`, `ExSocket`, `ExDatagram`, `ExServer` | [ExStream reference](../../../refdoc/en/api/ExStream.md) |
| Type checks | `ExObject`, `ExIsBase()`, `ExIsType()` | [Section 5](#5-checking-types-without-rtti) |

The following features are only available in `libex2`.

- Widgets, windows, canvases, renderers, and images
- `ExApp`, `ExMainLoop()`, and modal loops
- `ExMsg`, `ExPostMessage()`, `ExEmitMessage()`, and `WM_*` message handling

For details on sizing buffers and opening streams without heap allocation, see [Using libec2 in console applications](../../../../libex2/CORE.en.md).

## 2. Build and run your first program

The following program prints three lines at 100 ms intervals and then exits.

```cpp
#include <ec2.h>
#include <cstdio>

static ExWatch gMain("Main");

int main(int argc, char* argv[]) {
    if (!ExInitProcess(&gMain, argv[0]) || !gMain.init(16U, 0U)) return 1;
    gMain.enter();

    ExTimer tick;
    tick.init(&gMain, [](void*, ExTimer* timer, ExCbInfo*) -> uint32 {
        const uint32 count = ++timer->u32[0];
        std::printf("tick %u\n", count);
        if (count == 3U) gMain.setHalt();     // Request loop shutdown
        return Ex_Continue;
    }, nullptr);
    tick.start(100U, 100U);                   // Start after 100 ms and repeat every 100 ms

    gMain.process();                          // Run until setHalt()

    tick.fini();
    gMain.leave();
    gMain.fini();
    ExFiniProcess();
}
```

On x86-64 Linux, install GCC with C++17 support and GNU Make. Save the example as `/tmp/first.cpp` and run these commands from `extk-1.2/`.

```sh
make -j"$(nproc)" libec2
g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2 /tmp/first.cpp \
    out/dbg/libec2_linux_x64.a -pthread -o /tmp/first
/tmp/first
```

The program prints the following lines in addition to any debug output.

```text
tick 1
tick 2
tick 3
```

Including [ec2.h](../../../../libex2/ec2.h) as your first EXTK header defines `EX_CORE_ONLY` automatically. If your program spans multiple source files, compile all of them with `-DEX_CORE_ONLY` as shown above. Even `#include <ex2.h>` in code shared with a GUI application will then expose only the core API. Link each executable with just one library, either `libex2` or `libec2`.

## 3. Process startup and shutdown

The core program starts with [ExInitProcess()](../../../../libex2/exthread.cpp) instead of `ExApp::init()`.

```text
ExInitProcess(&gMain, argv[0])   // Register the current thread as the Main Watch
gMain.init(16U, 0U)              // Prepare the watch list and wake event on the current thread
gMain.enter()                    // Lock before running the loop
gMain.process()                  // Handle timers and I/O until setHalt()
gMain.leave()
gMain.fini()                     // Release the watch list and post queue
ExFiniProcess()                  // Unregister the process
```

On the main thread initialized with `init(n, 0)`, call `leave()` and then `fini()`. If you started a worker thread, call `fini()` on its watch before cleaning up the Main Watch. `fini()` waits for the worker to exit.

| Global pointer | Value in the core |
| --- | --- |
| `exWatchMain` | The Main Watch passed to `ExInitProcess()` |
| `exWatchLast` | The same Main Watch, which is the default target for `ExTimer::init(nullptr, …)` |
| `exWatchDisp` | `nullptr` because the core has no watch for GUI messages |

## 4. Basic types and utilities

The integer types are `int32`, `uint32`, `int64`, and `uint64`. The floating-point types are `float32` and `float64`.

| Function | Description |
| --- | --- |
| `ExGetTickCount()` | Returns elapsed time since system startup in µs. Timers and watches use this clock. |
| `ExGetCurrentTime(ExTimeVal*)` | Reads the current date and time. |
| `exmsleep(ms)`, `exusleep(us)` | Suspend the calling thread briefly. |

Calling `exmsleep()` inside a callback blocks other timers and I/O on that watch. Schedule delayed work with [ExTimer](libec2-04.md#1-scheduling-timers-with-extimer).

## 5. Checking types without RTTI

[ExObject](../../../../libex2/exobject.h) provides its own type information so that type checks work even when RTTI is disabled. `ExWatch` and `ExThread` use the same mechanism.

```cpp
#include <ec2.h>
#include <cassert>

class Sensor : public ExWatch {
public:
    Sensor() : ExWatch("Sensor") {}
    Ex_DECLARE_TYPEINFO(Sensor, ExWatch);
};

int main() {
    Sensor sensor;
    ExWatch* watch = &sensor;
    assert(ExIsBase<ExWatch>(watch));
    assert(ExIsType<Sensor>(watch));
    assert(!ExIsType<ExWatch>(watch));
}
```

`ExIsBase<T>()` checks whether the object is of type `T` or a type derived from `T`. `ExIsType<T>()` checks for an exact match with `T`. See the [libex2 API reference](libex2-01.md#14-runtime-type-checks-with-exobject) for a widget example.

## Wrapping up

The timer and event loop in `first.cpp` work without a graphics library. Writing communication and control code with the API shared by `libec2` and `libex2` lets a device program and its monitoring interface reuse the same source.

The next article examines `ExCallback`, the callback type shared by timers and I/O. Thank you for reading.

## References

- Source code on [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/core.mk`, `ec2.h`, `exthread.cpp`, `exobject.h`)
- [Using libec2 in console applications](../../../../libex2/CORE.en.md)
- [API reference](../../../refdoc/en/api/README.md)
- License: GPL-2.0+
