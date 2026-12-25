# ExThread API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExThread.md)

Run computation or file access on a worker thread.

[libex2/exthread.h](../../../../libex2/exthread.h) · [libex2/exthread.cpp](../../../../libex2/exthread.cpp)

[`create`](#create) · [`join`](#join) · [`self`](#self)

## create

Run a procedure on a new thread.

**Synopsis**

```cpp
#include <ex.h>

explicit ExThread(const char* name) noexcept;
bool create(const Proc& proc, size_t stacksize = 1048576UL, bool joinable = true);
```

**Arguments**

- `name` — Name for diagnostics. The object stores the pointer, so use a string literal or other long-lived storage.
- `proc` — Procedure the thread will execute.
- `stacksize` — Stack size in bytes.
- `joinable` — Set to `true` to allow another thread to wait with `join()`.

**Library**

`libex2`

**Description**

Bind a receiver and member function with `Proc(this, &Loader::run)`. The thread passes its own object to the function and checks that it returns `0U`. Keep the object and receiver alive until the thread exits. The destructor does not wait. Use `ExWatch` for timers and descriptor monitoring. Linux leaves scheduling priority at the default.

**Returns**

`create()` returns `true` on successful creation or `false` on failure.

**Classification**

Linux and Windows. Do not restart an active object.

**See also**

[`join`](#join) · [`self`](#self) · [`ExWatch::init`](ExWatch.md#init) · [Examples](#examples)

## join

Wait for a started thread to finish.

**Synopsis**

```cpp
#include <ex.h>

bool join(uint wait = 4000U);
```

**Arguments**

- `wait` — Timeout in milliseconds on Windows. Ignored on Linux.

**Library**

`libex2`

**Description**

Call once on a thread created with `joinable` enabled. Linux calls `pthread_join()` and waits until completion. Windows closes the handle after waiting. The current implementation can return `true` after `WAIT_TIMEOUT`. Pass `INFINITE` on Windows when you must ensure completion before destroying the object.

**Returns**

Returns `false` for a nonjoinable thread, a wait error, or a handle close error. Debug builds also check assertions.

**Classification**

Linux and Windows. Call from another thread.

**See also**

[`create`](#create) · [`ExWatch::fini`](ExWatch.md#fini) · [Examples](#examples)

## self

Find the object registered for the calling thread.

**Synopsis**

```cpp
#include <ex.h>

static ExThread* self();
```

**Library**

`libex2`

**Description**

Read thread-local storage. This works on workers started by `create()` and the main thread registered by `ExInitProcess()`.

**Returns**

Returns the registered object, or `nullptr` on an unregistered thread.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`create`](#create) · [`ExApp::init`](ExApp.md#init) · [Examples](#examples)

## Examples

The worker compares its argument with the current thread. After `join()`, the program prints `same=1`.

```cpp
#include <ex.h>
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
    ExInitProcess(&mainWatch, "./loader");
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
