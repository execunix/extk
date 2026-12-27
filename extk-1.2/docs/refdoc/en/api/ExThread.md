# ExThread API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExThread.md)

Run computations or read files on a worker thread.

[libex2/exthread.h](../../../../libex2/exthread.h) · [libex2/exthread.cpp](../../../../libex2/exthread.cpp)

[`create`](#create) · [`join`](#join) · [`self`](#self) · [`getState`](#getstate) · [`ExInitProcess`](#exinitprocess) · [`ExFiniProcess`](#exfiniprocess) · [`ExGetCurrentTime`](#exgetcurrenttime) · [`ExThreadGetTime`](#exthreadgettime)

## create

Run a procedure on a new thread.

**Synopsis**

```cpp
#include <ex2.h>

explicit ExThread(const char* name) noexcept;
bool create(const Proc& proc, size_t stacksize = 1048576UL, bool joinable = true);
```

**Arguments**

- `name` — Name for diagnostics. The object stores the pointer, so use a string literal or other long-lived storage.
- `proc` — Procedure the thread will execute.
- `stacksize` — Stack size in bytes. Zero selects the OS default.
- `joinable` — Set to `true` to allow another thread to wait with `join()`.

**Library**

`libec2` / `libex2`

**Description**

Bind a member function with `Proc(this, &Loader::run)` or a free function with `Proc(&run, data)`. `Proc` stores the original function pointer inline and invokes it with its original type. Use `ExThread*` or `const ExThread*` for the thread argument. A derived argument requires the receiver and the thread to be the same object. The function returns `0U`.

`ExThread::Mutex` and `ExThreadMutex` are aliases for [ExMutex](ExMutex.md#lock). Neither `ExThread` nor `ExMutex` can be copied or moved. The `ExThread` destructor does not wait for the thread to finish. The owner keeps the thread object and receiver alive and prevents concurrent calls to `create()` and `join()`. For a detached worker, keep both objects alive until `getState()` returns `Idle` again. On Linux, `create()` leaves scheduling priority at its default. Use [ExWatch](ExWatch.md) for timers and I/O.

**Returns**

Returns `true` on success. An empty callback, a receiver mismatch, a busy object, an attribute error, or a creation failure returns `false` and preserves the previous state.

**Classification**

Linux and Windows. Do not restart an active object.

**See also**

[`join`](#join) · [`self`](#self) · [`getState`](#getstate) · [`ExInitProcess`](#exinitprocess) · [`ExFiniProcess`](#exfiniprocess) · [`ExGetCurrentTime`](#exgetcurrenttime) · [`ExThreadGetTime`](#exthreadgettime) · [`ExWatch::init`](ExWatch.md#init) · [Examples](#examples)

## join

Wait for a started thread to finish.

**Synopsis**

```cpp
#include <ex2.h>

bool join(uint wait = 4000U);
```

**Arguments**

- `wait` — Timeout in milliseconds on Windows. Ignored on Linux.

**Library**

`libec2` / `libex2`

**Description**

Linux ignores `wait` and waits for completion with `pthread_join()`. Windows waits four seconds by default. Pass `INFINITE` to wait indefinitely. A timeout preserves the handle. Keep the object and receiver alive and retry `join()` on the same thread.

**Returns**

Returns `true` after termination and cleanup. Returns `false` for a self-join, a nonjoinable object, a timeout, a wait error, or a handle close error.

**Classification**

Linux and Windows. Call from another thread.

**See also**

[`create`](#create) · [`ExWatch::fini`](ExWatch.md#fini) · [Examples](#examples)

## self

Find the object registered for the calling thread.

**Synopsis**

```cpp
#include <ex2.h>

static ExThread* self() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Read thread-local storage. The function works on workers started by `create()` and the main thread registered by `ExInitProcess()`.

**Returns**

Returns the registered object, or `nullptr` on an unregistered thread.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`create`](#create) · [`ExApp::init`](ExApp.md#init) · [Examples](#examples)

## getState

**Synopsis**

```cpp
#include <ex2.h>

enum class State : uint8 { Idle, Borrowed, Joinable, Detached };
State getState() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Reads the object state atomically. `Joinable` persists until a successful `join()`, even if the callback has returned. `Detached` returns to `Idle` after the callback and the library finish accessing the object. Use `Joinable` to wait for OS thread termination.

**Returns**

`Idle` means available, `Borrowed` identifies the Main Watch, `Joinable` allows joining, and `Detached` identifies a detached worker.

**Classification**

Linux, Windows.

**See also**

[`create`](#create) · [`join`](#join) · [Examples](#examples)

## ExInitProcess

**Synopsis**

```cpp
#include <ex2.h>

bool ExInitProcess(ExWatch* self, const char* pathname = nullptr);
```

**Arguments**

- `self` — Main Watch, or `nullptr` for the default watch.
- `pathname` — Executable path on Linux. If omitted or empty, the function reads `/proc/self/exe`. Windows ignores this argument.

**Library**

`libec2` / `libex2`

**Description**

Registers the main thread before workers start. Windows duplicates the thread handle and converts the executable path to UTF-8. `exModulePath` and `exModuleName` hold the directory and file name. Logs use backslashes on Windows and slashes on Linux. With `libec2`, `exWatchMain` and `exWatchLast` point to the registered watch and `exWatchDisp` is `nullptr`. In the GUI library, `exWatchDisp` and `exWatchLast` point to the GUI thread’s watch during [`ExApp::runGui()`](ExApp.md#rungui).

**Returns**

Returns `true` on success. Returns `false` for duplicate registration, a watch outside the `Idle` state, an empty filename, or failure to retrieve or convert the path, copy the strings, or duplicate the handle.

**Classification**

Linux, Windows.

**See also**

[`ExFiniProcess`](#exfiniprocess) · [Examples](#examples)

## ExFiniProcess

**Synopsis**

```cpp
#include <ex2.h>

void ExFiniProcess();
```

**Library**

`libec2` / `libex2`

**Description**

Call on the registered main thread after stopping the workers. Releases the path strings and the duplicated Windows handle, clears thread registration, and restores the default watch pointers. The process can then register again.

**Returns**

No return value.

**Classification**

Linux, Windows.

**See also**

[`ExInitProcess`](#exinitprocess) · [Examples](#examples)

## ExGetCurrentTime

**Synopsis**

```cpp
#include <ex2.h>

void ExGetCurrentTime(ExTimeVal* result) noexcept;
```

**Arguments**

- `result` — Receives seconds and microseconds. Passing `nullptr` has no effect.

**Library**

`libec2` / `libex2`

**Description**

Writes seconds since the Unix epoch to `int64 tv_sec` and the remaining microseconds to `long tv_usec`.

**Returns**

No return value. A clock error sets both fields to zero.

**Classification**

Linux, Windows.

**See also**

[`ExThreadGetTime`](#exthreadgettime) · [Examples](#examples)

## ExThreadGetTime

**Synopsis**

```cpp
#include <ex2.h>

uint64 ExThreadGetTime() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Reads wall time. The value does not measure CPU time or elapsed time. Use [ExGetTickCount](ExWatch.md#gettick) for intervals.

**Returns**

Nanoseconds since the Unix epoch, or zero on failure.

**Classification**

Linux, Windows.

**See also**

[`ExGetCurrentTime`](#exgetcurrenttime) · [Examples](#examples)

## Examples

The worker compares its argument with the current thread. After `join()`, the program prints `same=1`.

```cpp
#include <ex2.h>
#include <cstdio>

struct Loader : ExThread {
    bool same = false;
    Loader() : ExThread("loader") {}
    uint32 run(ExThread* thread) {
        same = (self() == thread);
        return 0U;
    }
};

int main() {
    ExWatch mainWatch("main");
    if (!ExInitProcess(&mainWatch, "./loader")) return 1;
    Loader loader;
    const bool started = loader.create(ExThread::Proc(&loader, &Loader::run));
#ifdef WIN32
    const bool ok = started && loader.join(INFINITE);
#else
    const bool ok = started && loader.join();
#endif
    ExFiniProcess();
    if (!ok) return 1;
    std::printf("same=%d\n", loader.same);
    return loader.same ? 0 : 1;
}
```

To notify a GUI application immediately, call `ExEmitMessage(WM_APP + 2, 0U)` before returning from `run()`. Use [ExPostMessage](Global.md#expostmessage) to check whether the message was queued.

[Build and run](README.md#run-standalone-examples) · [Top](#exthread-api) · [API index](README.md)
