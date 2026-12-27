# ExMutex API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExMutex.md)

Protect shared data with a mutex. An `ExAutoLock` releases the lock when it goes out of scope.

[libex2/exevent.h](../../../../libex2/exevent.h) · [libex2/exevent.cpp](../../../../libex2/exevent.cpp)

[`lock`](#lock) · [`trylock`](#lock) · [`isowner`](#lock) · [`unlock`](#lock) · [`ExAutoLock`](#exautolock)

## lock

Lock a recursive mutex and query ownership.

**Synopsis**

```cpp
#include <ex2.h>

explicit ExMutex() noexcept;
~ExMutex() noexcept;
ExMutex(const ExMutex&) = delete;
ExMutex& operator=(const ExMutex&) = delete;
ExMutex(ExMutex&&) = delete;
ExMutex& operator=(ExMutex&&) = delete;
bool lock() const noexcept;
bool trylock() const noexcept;
bool isowner() const noexcept;
bool unlock() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

The mutex is ready for use after construction. A thread can lock it repeatedly. Each successful lock requires a matching `unlock()` before another thread can acquire the mutex. Use `ExAutoLock` when a function has branches or can throw.

`lock()` waits while another thread holds the mutex. `trylock()` attempts acquisition without waiting. Both functions increment the recursion count when called by the owner. `ExThread::Mutex` and `ExThreadMutex` are aliases for `ExMutex`.

The owner must release every acquisition before exiting. Destroy the mutex only after all users and waiters have finished. The mutex cannot be copied or moved.

**Returns**

`lock()` and `trylock()` return `true` on acquisition. If another thread owns the mutex, `trylock()` immediately returns `false`. `isowner()` returns `true` only for the calling owner. The query does not synchronize access to shared data.

`unlock()` returns `true` after releasing one acquisition. If the mutex is unlocked or belongs to another thread, `unlock()` leaves it unchanged, calls `exassert` for diagnostics, and returns `false`.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`ExAutoLock`](#exautolock) · [`ExWatch::enter`](ExWatch.md#enter) · [`ExEvent`](ExEvent.md) · [Examples](#examples)

## ExAutoLock

Hold a mutex for the duration of a scope.

**Synopsis**

```cpp
#include <ex2.h>

explicit ExAutoLock(const ExMutex& mutex) noexcept;
~ExAutoLock() noexcept;
ExAutoLock(const ExAutoLock&) = delete;
ExAutoLock& operator=(const ExAutoLock&) = delete;
ExAutoLock(ExAutoLock&&) = delete;
ExAutoLock& operator=(ExAutoLock&&) = delete;
```

**Arguments**

- `mutex` — Mutex that must outlive the guard.

**Library**

`libec2` / `libex2`

**Description**

Construction acquires the lock and destruction releases it, including on early return or exception. The guard cannot be copied or moved. If acquisition or release fails, `exassert2` stops the program even in release builds. Declare a named local variable because a temporary expires at the end of the statement.

**Returns**

There is no return value. Call `lock()` or `trylock()` directly if you need to check acquisition.

**Classification**

Linux and Windows. Construct and destroy on the same thread.

**See also**

[`lock`](#lock) · [`ExWatch::leave`](ExWatch.md#leave) · [Examples](#examples)

## Examples

The guard releases the lock even when `pop()` returns early on an empty queue. Push and retrieve one item to print `value=42`.

```cpp
#include <ex2.h>
#include <cstdio>
#include <list>

class Queue {
    ExMutex mutex;
    std::list<int32> items;
public:
    void push(int32 value) {
        ExAutoLock lock(mutex);
        items.push_back(value);
    }
    bool pop(int32& value) {
        ExAutoLock lock(mutex);
        if (items.empty()) return false;
        value = items.front();
        items.pop_front();
        return true;
    }
};

int main() {
    Queue queue;
    int32 value = 0;
    if (queue.pop(value)) return 1;
    queue.push(42);
    if (!queue.pop(value)) return 1;
    std::printf("value=%d\n", value);
    return value == 42 ? 0 : 1;
}
```

When trying to acquire the lock without waiting, update the value and release the lock only after successful acquisition.

```cpp
#include <ex2.h>

bool setValue(ExMutex& mutex, int32& shared, int32 value) {
    if (!mutex.trylock()) return false;
    shared = value;
    return mutex.unlock();
}
```

[Build and run](README.md#run-standalone-examples) · [Top](#exmutex-api) · [API index](README.md)
