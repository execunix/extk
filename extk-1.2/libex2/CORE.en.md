# Using libec2 in console applications

[한국어](CORE.md) · [Source SDK and distribution checklist](SDK.en.md)

`libec2` is a static library for building console applications on Linux and Windows.
[appcore](../appcore/README.en.md) accepts commands, runs communication tests, and prints results
and statistics.
The same API supports device control programs that run without a terminal or display.

`libex2` routes user input to widgets and displays the results on screen.
For example, when [appdemo](../docs/refdoc/en/app/appdemo.md#appcore) connects to an appcore server,
the title widget in the main window shows transmit and receive counts and the round-trip time.
Both libraries share the source code and calling conventions for watches, timers, and streams.

In `libec2`, `ExModule::init()` registers the initial thread with `exWatchMain` and `exWatchLast`.
`exWatchDisp` is `nullptr`, and the library creates no GUI thread.
On Windows, the standard I/O loop uses `WaitForMultipleObjects()`.

## Building and linking

In the [top-level Makefile](../Makefile) under `extk-1.2/`, use the library name as the build
target.
Even when [libex2/Makefile](Makefile) builds both libraries, link each app with only one of them.
`appcore` uses `libec2`, and GUI apps use `libex2`.
Apps that need common widgets, such as `appdemo2` and `appcai`, also link against `libexux`.

| Linux command to run from `extk-1.2/` | What it builds |
| --- | --- |
| `make libec2` or `make -C libex2 libec2` | Static library for console apps |
| `make libex2` or `make -C libex2 libex2` | Shared library for UX |
| `make -C libex2` | Both configurations |

With `make -C libex2`, the `all`, `release`, `install`, and `clean` targets apply to both libraries.
`libex2` uses EXGL.
Only GUI builds use `CONF_X11`.

On Linux, run these commands from `extk-1.2/` to build and test only `libec2` in release mode.

```sh
make -j4 libec2 RELEASE_BUILD=y
make -j4 test-core RELEASE_BUILD=y
```

On Windows, run these commands from `extk-1.2/` in the MSYS2 MINGW64 shell.

```sh
make -j4 CONF_SDK=MSYS64 libec2 RELEASE_BUILD=y
make -j4 CONF_SDK=MSYS64 test-core RELEASE_BUILD=y
```

In the same shell, `make -C libex2 CONF_SDK=MSYS64` builds two static libraries,
`out/dbg/libec2_win32_x64.a` and `out/dbg/libex2_win32_x64.a`.

[core.mk](core.mk) builds the 15 shared sources in [excu](excu/).
On Linux the build adds [explat_posix.cpp](excu/explat_posix.cpp).
On Windows the build adds [explat_w32.cpp](excu/explat_w32.cpp) and
[exwatch_w32.cpp](excu/exwatch_w32.cpp).
The core build excludes renderers, widgets, windows, GUI messages, and modal loops.
Separate object directories allow both configurations to coexist in the same workspace.

| Configuration | x86-64 release output | Application compiler and linker options |
| --- | --- | --- |
| Linux, GCC | `out/rel/libec2_linux_x64.a` | `-std=c++17 -DEX_CORE_ONLY -Ilibex2/excu` and `-pthread` after the static library |
| Windows, MSVC 2022 | `build-vs2022/libec2/x64/Release/libec2.lib` | `/std:c++17 /MT /DWIN32 /DEX_CORE_ONLY` and `Ws2_32.lib` |
| Windows, MSVC 2026 | `build-vs2026/libec2/x64/Release/libec2.lib` | `/std:c++17 /MT /DWIN32 /DEX_CORE_ONLY` and `Ws2_32.lib` |
| Windows, MSYS2 MinGW-w64 POSIX | `out/rel/libec2_win32_x64.a` | `-std=c++17 -DWIN32 -DEX_CORE_ONLY -Ilibex2/excu` and `-pthread -lws2_32` after the static library |

Specify the toolchain when cross-compiling the core for Windows on Linux.

```sh
make -j4 libec2 RELEASE_BUILD=y ARCH=x86_64 \
    CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar
```

In the Visual Studio 2022 or 2026 solution, select the `libec2` project to build just the core.
Building [appcore](../appcore/README.en.md) also builds `libec2.lib` via a project reference.
The [shared project settings](../mkcore/msvc/core-project.props) use the same Windows sources as
[core.mk](core.mk) and define `LIBEX2` only when building the library.
Use the same runtime options for the app and the library.
Use `/MTd` for debug builds and `/MT` for release builds.
All platforms must support 64-bit atomic operations that are always lock-free.

In core-only source files, include [excu2.h](excu/excu2.h) as the first EXTK header.
Source files shared by GUI and core builds include [extk2.h](extk/extk2.h).
Define `EX_CORE_ONLY` in every translation unit of a core build so `extk2.h` includes `excu2.h`.
Linking both libraries into one executable duplicates classes and global state.
Changes to the memory layout of streams and watches require rebuilding libraries, apps, and plug-ins
together.

On Linux, set `CPPFLAGS=-DIOMUX_PPOLL` to select ppoll.
This option changes the size of `ExWatch`, so use the same setting for the app and the core.
Changes to the compiler or compiler options trigger a core rebuild even when the output directory
stays the same.

## Watch responsibilities and limits

The [design guide](../docs/devnote/en/22_Integrated_Design.md) compares console and GUI linking.
`ExEvCnt` in [exthread.h](excu/exthread.h) accumulates signals from multiple threads.
The watch wakes on `evWake` and takes work from the post queue.
A single wakeup can cover several posts, so the signal count does not measure pending work.
Use `ExMutex` for recursive locking and `ExAutoLock` to release the lock at scope exit.

Both operating systems support the same calls to [ExWatch](../docs/refdoc/en/api/ExWatch.md) methods
`init`, `fini`, `process`, `ioAdd`, `ioMod`, `ioDel`, `post`, and `postBatch`, as well as the same
`ExWatchGroup` API.
The [shared implementation](excu/exwatch.cpp) handles initialization, posting, timers, and shutdown.
In `libec2`, the `ExWatch` constructor takes only a name, and the watch stores no modal state.
`libex2` adds the [modal types](extk/exmodal.h) and the [GUI loop](extk/exmodal.cpp).
The two builds use different `ExWatch` layouts, so use the same `EX_CORE_ONLY` setting for the app
and its library.

| Item | Linux | Windows |
| --- | --- | --- |
| Default wait mechanism | epoll, with ppoll available as an option | `WaitForMultipleObjects` for the core, `MsgWaitForMultipleObjectsEx` for the GUI |
| Watch wakeup | Nonblocking `eventfd` | Manual-reset event protected by a mutex |
| I/O slots | epoll reserves two slots for the timer and wake event. ppoll reserves one for wakeup. | The core supports up to 64 slots. Watches that allow modal loops support up to 63. Both reserve one slot for the wake event. |
| Clock | `CLOCK_MONOTONIC` | `QueryPerformanceCounter` converted to microseconds. The handle wait rounds up to milliseconds. |

`init(16, 0)` uses the current thread.
This configuration leaves 14 I/O slots for the app with the default epoll backend and 15 on Windows.
Initialization fails if the capacity is zero or the watch is already initialized.
On Windows, removing a monitored handle may block until the current wait completes.
A worker watch can remove its own registrations in `hookCleanup` even after shutdown begins.
Close the handle after `ioDel()` succeeds.
Adding, replacing, or removing a registration wakes a waiting watch.

- The stream and its timer are owned by the same watch.
  Other threads send work to the owning watch with `post()`.
- Each watch has a FIFO queue of callback and data pointers.
  `postBatch()` accepts the entire batch if it fits or rejects it as a unit.
  `postOverflows()` counts submissions rejected for lack of space, once per failed batch.
  Report failed submissions to the caller.
  Retrying in a tight loop can delay the receiver.
- A successful `post()` means the work is queued.
  Wait until the callback finishes processing before reusing the data slot.
  Keep the callback and data alive until both the sender and receiver finish.
- Manage the `ExWatchGroup` cost table on a single thread.
  Return the same cost when registration fails or is removed.
  The group does not automatically migrate active connections.
- In a Windows GUI, forward display updates to the display watch.
  Release the display lock before parsing messages.

### Sizing the watch and scheduling work

Declare `ExWatch::Storage<32, 8> storage;` before the watch.
Call `watch.init(storage, 0)` on the registered main thread.
To start a worker, call `watch.init(storage)`.
This reserves 32 I/O slots including internal registrations and eight queue entries.
Keep the storage at the same address until `fini()` succeeds.
See the [allocation and contention tests](../appdemo/tests/watch_common.cpp).

| Setting | Default | Effect |
| --- | ---: | --- |
| `Storage<IoSlots, Posts>` | 64 posts | Choose a power of two from 1 to 64 for the queue capacity. |
| `setPostBudget(n)` | 64 | Dispatch at most `n` posts per turn. The queue size stays the same. |
| `setTimerCheckInterval(n)` | 8 | Check active timers after each group of `n` post callbacks. |

Call both setters before `init()` with values from 1 to 64.
The interval counts callbacks.
A long callback can still delay a timer.
For a consumer that already polls, `ExWatch::Latest<T>` keeps just the most recent snapshot.
`publish()` overwrites an unread value without waking the watch.
`take()` consumes the pending value and `replacements()` counts unread values overwritten.

## Separating initialization from execution

1. Call `ExModule::init()`, initialize watches, create workers, prepare callbacks and data slots,
   resolve names, and configure endpoints.
   The thread that calls `init(n, 0)` calls `enter()` on the watch, configures the streams, and runs
   `process()`.
2. Call `prepareBuffers` on each [ExStream](../docs/refdoc/en/api/ExStream.md#preparebuffers) and
   check the return value.
   Complete `open`, `adopt`, or `connect` and register the receiver and framer.
   If you created the worker first, wait until it is ready before allowing external input.
3. At runtime, use the prepared buffers for `read`, `peek`, `skip`, and `write`.
   For recurring tasks, use an `ExTimer` linked to the object.
   When changing receivers, [linkDirect](../docs/refdoc/en/api/ExIoHandle.md#link) and
   [linkFramerDirect](../docs/refdoc/en/api/ExStream.md#linkframer) connect member functions without
   heap allocation.
   The owner keeps the receiver alive until the last call returns.
   The owner then disconnects it with `unlinkReceiver()` and `unlinkFramer()`.
4. Stop accepting external input and posting new work.
   Confirm delivery of all required items before requesting shutdown.
   Clean up streams and timers on the owning watch.
   For a watch on the current thread, call `leave()` and then `fini()`.
   For a worker, verify that `fini()` succeeded before reclaiming storage the worker referenced.
   Finally, call `ExModule::fini()`.

## Creating streams without heap allocation

`ExStream::Buffers` holds only pointers and capacities.
The owner supplies the arrays as data members, in static storage, or from a preallocated memory
pool.
`prepareBuffers(const Buffers&)` borrows the arrays and retains them across close and reopen
operations.
Keep the arrays in place and dedicated to the stream until the stream is destroyed or new storage is
attached successfully.
Declare storage before the stream so reverse member destruction cleans up the stream first.

```cpp
#include <excu2.h>

struct Channel {
    ExDatagram::Storage<4096, 8192, 64> memory;
    ExDatagram udp;

    bool open(ExWatch& watch, const ExSockAddr& local) {
        return udp.prepareBuffers(memory.buffers()) && udp.open(&watch, local);
    }
};
```

- This example opens a UDP socket.
  To receive data, connect the framer and receiver with `linkFramerDirect()` and `linkDirect()`.
  The [runnable example](../appdemo/tests/stream_storage.cpp) demonstrates caller-provided arrays
  and destination retention.
- For byte streams, use `ExStream::Storage<4096, 8192>` or pass `uint8` arrays directly, as in
  `ExStream::Buffers b{rx, sizeof rx, tx, sizeof tx}`.
  For an unused direction, set the pointer to `nullptr` and the size to 0.
  Opening a UDP or TCP socket requires buffers for both directions.
-  For custom datagram storage, supply a `size_t` array for `lengths` and an `ExSockAddr` array for
  `destinations`.
  `recordCount` and `destinationCount` count elements.
  The remaining capacities are in bytes.
  `scratch` holds datagrams that span the ring buffer boundary during transmission.
- For overlapped I/O on Windows files, serial devices, and pipes, prepare one `ExStream::Async` per
  handle and set `b.async = &io`.
  Sockets do not require this object.
  With external storage, omitting the overlapped I/O state causes opening the handle to fail with
  `EINVAL`.
  See the [pipe example](../appdemo/tests/core_runtime.cpp).
- Use `usesExternalBuffers()` to check who owns the current storage.
  If the storage is too small or ranges overlap, `prepareBuffers()` fails with `EINVAL` and keeps
  the existing settings.
  The call fails with `EBUSY` while connecting or if unread input remains after closing.
  Switching from internal to external storage releases the previous allocation.
- `ExWatch::init(n)` allocates slots and a queue.
  Other allocations can come from lifetime tracking in `link()` and `linkFramer()`,
  the string returned by `readAll()`, name resolution, long device paths, FIFO names,
  user callbacks and logging.
  Servers should also prepare the sockets and buffers passed to `accept(ExSocket&)` before accepting
  connections.
  Measurements exclude operating system internals, dynamic libraries, drivers, and GUI rendering.

## Sizing stream buffers

If you skip buffer preparation, the stream allocates storage internally for the directions it first
opens.
The default and maximum input capacities are both 64 KiB.
Output limits vary with the write pattern.

| Type | Default output capacity | Purpose |
| --- | ---: | --- |
| `ExStream`, `ExSerial`, `ExIoFifo` | 64 KiB | Matches the limit for one send cycle. |
| `ExSocket` | 256 KiB | Allows large blocks of bytes to be queued immediately after connecting. |
| `ExDatagram` | 8 KiB, 64 slots | Holds 64 packets of 96 bytes each. |

For a larger queue, call a method such as `prepareBuffers(65536, 1048576, 256)` before opening the
stream.
`setBufferLimits()` adjusts logical limits within the existing allocation.
To change physical capacity, close the stream, consume any remaining input, and prepare the buffers
again.

- A byte stream requests the sum of its input and output capacities.
- With output enabled, [ExDatagram](../docs/refdoc/en/api/ExDatagram.md) adds
  `min(output capacity, 65536)` bytes and `slot count × (sizeof(size_t) + sizeof(ExSockAddr))`
  bytes.
  Each queued packet stores its destination, so `setPeer()` leaves queued packets unchanged.
- On x86-64 with an 8-byte length and a 136-byte address, the default UDP buffers occupy 91,136
  bytes.
  `prepareBuffers(4096, 8192, 64)` requests 29,696 bytes.
  If the owner supplies `Storage` of the same size, the arrays occupy the same space.
  Account separately for objects, connections, thread stacks, Windows overlapped I/O storage, and
  operating system socket buffers.
- With the default UDP settings and an empty queue, the stream attempts an immediate send even for
  datagrams larger than 8 KiB, up to 64 KiB.
  If the operating system cannot accept the datagram immediately, the call fails with `ENOBUFS`
  because the queue cannot hold it.
  Limits set explicitly with `prepareBuffers()` or `setBufferLimits()` also apply to immediate
  sends.
- Check the maximum incoming frame length and how many bytes can accumulate during processing
  delays.
  On the sending side, calculate the total queued bytes and packet count separately.
  For example, 64 packets of 96 bytes each require 6,144 bytes and 64 slots.
  Even an empty datagram occupies one slot.
  Check `pending()`, `pendingRecords()`, `peakPending()`, `peakRecords()`, and `outputOverflows()`
  together.
- If the capacity would be exceeded, `write()` preserves existing data and fails with `ENOBUFS`.
  `sendTo()` bypasses the queue.
  Each send cycle yields after 64 KiB or 64 write attempts, whichever comes first.
  On Linux, a voluntary yield schedules a retry after 1 ms.
  If the operating system returns `EAGAIN`, the stream waits for a writable notification.
  Windows uses an internal event to signal remaining work.
  Completing a send does not confirm that the peer received the data.

## Verification

On the same Linux host, compare two release builds with allocation tracking enabled.
Run the command from `extk-1.2/`.
The script discards one warm-up pair and alternates the order of subsequent runs.
The comparison fails if send or receive counts differ from the target, a queue overflows,
or the test reports errors, heap allocations, or frees.
Specify a new path for the CSV file.

```sh
python3 appcore/tests/compare.py earlier/appcore_linux_x64_a.bin out/rel/appcore_linux_x64_a.bin --csv samples.csv
```

- From `extk-1.2/`, run `make test-appcore` to start the [appcore](../appcore/README.en.md)
  self-tests.
  On a Linux host, `make test-appcore-full` also runs interprocess communication and stress tests.
-  On Linux, run `bash appdemo/tests/library_links.sh` from `extk-1.2/`.
  The [link check](../appdemo/tests/library_links.sh) uses `make -n` to inspect the build commands
  for both renderers and the libraries each app links against.
-  On Linux, run `bash appdemo/tests/core_build.sh` from `extk-1.2/`.
  The [build test](../appdemo/tests/core_build.sh) checks release settings, header dependencies, and
  switching from epoll to ppoll and back to epoll in the same output directory.
- [core_runtime.cpp](../appdemo/tests/core_runtime.cpp) checks FIFO reconnection, UDP reception, 512
  round trips between watches, and destination changes while a send is pending.
- [watch_common.cpp](../appdemo/tests/watch_common.cpp) checks concurrent posts, batches of 64
  posts, queue reuse, registration changes from other threads, and registration removal in the
  cleanup hook.
  With one- and four-entry queues it tests batch rejection, overflow counts, snapshot replacement
  and storage reuse after shutdown.
- [stream_fixed.cpp](../appdemo/tests/stream_fixed.cpp) checks ring buffer boundaries, empty
  packets, saturation, truncated datagrams, and resuming transmission.
  It also checks whether datagrams that exceed the input limit reset the idle timer.
  On Linux, it verifies that `flushAndClose()` sends all pending output after the peer shuts down
  only its sending side.
-  [stream_storage.cpp](../appdemo/tests/stream_storage.cpp) tests external storage on an
  initialized watch from before stream construction until destruction.
  It checks overlap rejection, reuse after failure, ring buffer boundaries, and direct receiver
  connections.
- `make test-core` fails if the [allocation tracker](../appdemo/tests/watch_alloc.h) detects any
  allocation or deallocation during a monitored interval.
  Use `CHECK_ALLOC=n` to run only functional tests if the GNU linker's `--wrap` option is
  unavailable or you use a separate checker.
-  On Linux, pass a baseline commit and an available CPU number to
  [stream_bench.sh](../appdemo/tests/stream_bench.sh).
  The script compares separate binaries for timing and allocation measurements.
  By default, it compares two EXGL builds.
  With `HEADLESS=y`, it compares the modified core against the original EXGL build.
  With `OWNER_BUFFERS=y`, tests that specify capacities use external storage in the modified build.
  The following command assumes an x86-64 Linux host with CPU 4 available.
  Verify latency bounds on the actual device.

```sh
HEADLESS=y OWNER_BUFFERS=y ROUNDS=12 bash appdemo/tests/stream_bench.sh 8f6c6bb 4
```
