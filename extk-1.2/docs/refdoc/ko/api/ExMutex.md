# ExMutex API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExMutex.md)

공유 데이터를 보호하고 함수에서 돌아갈 때 잠금을 해제합니다.

[libex2/exevent.h](../../../../libex2/exevent.h) · [libex2/exevent.cpp](../../../../libex2/exevent.cpp)

[`lock`](#lock) · [`ExAutoLock`](#exautolock)

## lock

재귀 뮤텍스를 잠그고 소유 여부를 확인합니다.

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

생성 직후부터 사용할 수 있습니다. 소유 스레드는 여러 번 잠글 수 있습니다. 같은 횟수만큼 `unlock()`을 호출해야 다른 스레드가 잠금을 얻을 수 있습니다. 분기나 예외가 있는 함수에서는 `ExAutoLock`을 사용해주세요.

다른 스레드의 잠금을 풀면 진단 메시지나 단언 검사가 발생할 수 있습니다. Linux에서는 잠기지 않은 뮤텍스를 풀어도 내부 잠금 해제 결과가 `true`일 수 있습니다. 디버그 구성에서는 잠금 대기가 길어지면 교착 상태 진단을 남길 수 있습니다.

**Returns**

`lock()`과 `unlock()`은 성공 시 `true`입니다. `isowner()`는 현재 스레드가 소유하면 `true`입니다. 조회만으로 다른 스레드의 접근을 막을 수 없습니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`ExAutoLock`](#exautolock) · [`ExWatch::enter`](ExWatch.md#enter) · [`ExEvent`](ExEvent.md) · [예제](#examples)

## ExAutoLock

현재 범위에서 뮤텍스 잠금을 유지합니다.

**Synopsis**

```cpp
#include <ex.h>

explicit ExAutoLock(const ExMutex& mutex) noexcept;
~ExAutoLock() noexcept;
ExAutoLock(const ExAutoLock&) = delete;
ExAutoLock& operator=(const ExAutoLock&) = delete;
```

**Arguments**

- `mutex` — 가드보다 오래 유지되는 뮤텍스입니다.

**Library**

`libex2`

**Description**

생성자가 잠그고 소멸자가 잠금을 풉니다. 조기 반환이나 예외로 범위를 벗어나도 해제됩니다. 복사할 수 없습니다. 이름 없는 임시 객체는 문장이 끝날 때 소멸하므로 지역 변수로 선언해주세요.

**Returns**

반환값이 없습니다. 잠금 성공 여부를 검사하려면 `lock()`을 직접 호출해주세요.

**Classification**

Linux, Windows. 같은 스레드에서 생성하고 소멸합니다.

**See also**

[`lock`](#lock) · [`ExWatch::leave`](ExWatch.md#leave) · [예제](#examples)

## Examples

비어 있는 큐의 `pop()`이 일찍 반환해도 가드가 잠금을 풉니다. 이어서 값을 넣고 읽으면 `value=42`가 출력됩니다.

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

잠금을 직접 관리할 때는 획득에 성공한 경로에서만 값을 변경하고 해제해주세요.

```cpp
#include <ex.h>

bool setValue(ExMutex& mutex, int32& shared, int32 value) {
    if (!mutex.lock()) return false;
    shared = value;
    return mutex.unlock();
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#exmutex-api) · [API 색인](README.md)
