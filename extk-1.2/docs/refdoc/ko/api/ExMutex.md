# ExMutex API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExMutex.md)

뮤텍스로 공유 데이터를 보호합니다. `ExAutoLock`을 사용하면 범위를 벗어날 때 자동으로 잠금이 풀립니다.

[libex2/exevent.h](../../../../libex2/exevent.h) · [libex2/exevent.cpp](../../../../libex2/exevent.cpp)

[`lock`](#lock) · [`trylock`](#lock) · [`isowner`](#lock) · [`unlock`](#lock) · [`ExAutoLock`](#exautolock)

## lock

재귀 뮤텍스를 잠그고 소유 여부를 확인합니다.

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

뮤텍스는 생성 직후부터 사용할 수 있습니다. 같은 스레드가 여러 번 잠그면 그 횟수만큼 `unlock()`을 호출해야 다른 스레드가 잠금을 얻을 수 있습니다. 분기가 있거나 예외가 발생할 수 있는 함수에서는 `ExAutoLock`을 사용해주세요.

`lock()`은 다른 스레드가 소유한 동안 기다립니다. `trylock()`은 기다리지 않고 획득을 시도합니다. 두 함수 모두 현재 소유자가 다시 호출하면 잠금 횟수를 늘립니다. `ExThread::Mutex`와 `ExThreadMutex`는 `ExMutex`의 별칭입니다.

소유자는 스레드를 종료하기 전에 잠금을 모두 풀어야 합니다. 사용 중이거나 대기 중인 스레드가 없을 때 뮤텍스를 소멸해주세요. 복사와 이동은 금지합니다.

**Returns**

`lock()`과 `trylock()`은 잠금을 얻으면 `true`를 반환합니다. 다른 스레드가 소유하면 `trylock()`은 즉시 `false`를 반환합니다. `isowner()`는 호출한 스레드가 소유할 때만 `true`를 반환하며 공유 데이터 접근을 동기화하지 않습니다.

`unlock()`은 잠금 한 번을 해제하면 `true`를 반환합니다. 잠기지 않았거나 다른 스레드가 소유한 경우에는 잠금 상태를 유지하고 `exassert`로 진단한 뒤 `false`를 반환합니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`ExAutoLock`](#exautolock) · [`ExWatch::enter`](ExWatch.md#enter) · [`ExEvent`](ExEvent.md) · [예제](#examples)

## ExAutoLock

현재 범위에서 뮤텍스 잠금을 유지합니다.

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

- `mutex` — 가드보다 오래 유지되는 뮤텍스입니다.

**Library**

`libec2` / `libex2`

**Description**

생성자가 잠그고 소멸자가 잠금을 풉니다. 조기 반환이나 예외로 범위를 벗어나도 해제됩니다. 복사하거나 이동할 수 없습니다. 잠금이나 해제에 실패하면 릴리스 구성에서도 `exassert2`가 실행을 중단합니다. 이름 없는 임시 객체는 문장이 끝날 때 소멸하므로 지역 변수로 선언해주세요.

**Returns**

반환값이 없습니다. 잠금 성공 여부를 검사하려면 `lock()`이나 `trylock()`을 직접 호출해주세요.

**Classification**

Linux, Windows. 같은 스레드에서 생성하고 소멸합니다.

**See also**

[`lock`](#lock) · [`ExWatch::leave`](ExWatch.md#leave) · [예제](#examples)

## Examples

비어 있는 큐의 `pop()`이 일찍 반환해도 가드가 잠금을 풉니다. 이어서 값을 넣고 읽으면 `value=42`가 출력됩니다.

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

기다리지 않고 잠금을 시도할 때는 획득에 성공한 경로에서만 값을 변경하고 해제해주세요.

```cpp
#include <ex2.h>

bool setValue(ExMutex& mutex, int32& shared, int32 value) {
    if (!mutex.trylock()) return false;
    shared = value;
    return mutex.unlock();
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#exmutex-api) · [API 색인](README.md)
