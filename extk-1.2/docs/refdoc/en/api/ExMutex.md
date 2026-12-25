# ExMutex API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExMutex.md)

Protect shared data and release the lock on return.

[libex2/exevent.h](../../../../libex2/exevent.h) · [libex2/exevent.cpp](../../../../libex2/exevent.cpp)

[`lock`](#lock) · [`ExAutoLock`](#exautolock)

## lock

Lock a recursive mutex and query ownership.

**Synopsis**

```cpp
#include <ex.h>

explicit ExMutex() noexcept;
bool lock() const noexcept;
bool isowner() const noexcept;
bool unlock() const noexcept;
```

**Library**

`libex2`

**Description**

The constructor initializes the mutex. The owning thread can lock recursively. Each successful acquisition needs a matching `unlock()` before another thread can acquire it. Use `ExAutoLock` when a function has branches or can throw.

Releasing another thread’s lock can trigger diagnostics or assertions. On Linux, unlocking an unowned mutex may still return `true` from the internal unlock operation. Debug builds can report suspected deadlocks during prolonged acquisition.

**Returns**

`lock()` and `unlock()` return `true` on success. `isowner()` returns `true` for the calling owner. An ownership query does not synchronize access.

**Classification**

Linux and Windows. Callable from any thread.

**See also**

[`ExAutoLock`](#exautolock) · [`ExWatch::enter`](ExWatch.md#enter) · [`ExEvent`](ExEvent.md) · [Examples](#examples)

## ExAutoLock

Hold a mutex for the duration of a scope.

**Synopsis**

```cpp
#include <ex.h>

explicit ExAutoLock(const ExMutex& mutex) noexcept;
~ExAutoLock() noexcept;
ExAutoLock(const ExAutoLock&) = delete;
ExAutoLock& operator=(const ExAutoLock&) = delete;
```

**Arguments**

- `mutex` — Mutex that must outlive the guard.

**Library**

`libex2`

**Description**

Construction acquires the lock and destruction releases it, including on early return or exception. The guard cannot be copied. Declare a named local variable because a temporary expires at the end of the statement.

**Returns**

There is no return value. Call `lock()` directly if you need to check acquisition.

**Classification**

Linux and Windows. Construct and destroy on the same thread.

**See also**

[`lock`](#lock) · [`ExWatch::leave`](ExWatch.md#leave) · [Examples](#examples)

## Examples

The guard releases the lock even when `pop()` returns early on an empty queue. Push and retrieve one item to print `value=42`.

```cpp
#include <ex.h>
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

When managing the lock explicitly, update the value and release the lock only after successful acquisition.

```cpp
#include <ex.h>

bool setValue(ExMutex& mutex, int32& shared, int32 value) {
    if (!mutex.lock()) return false;
    shared = value;
    return mutex.unlock();
}
```

[Build and run](README.md#run-standalone-examples) · [Top](#exmutex-api) · [API index](README.md)
