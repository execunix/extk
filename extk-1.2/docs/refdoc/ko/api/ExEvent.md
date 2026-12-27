# ExEvent API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExEvent.md)

Linux와 Windows에서 신호를 보낼 때마다 지정한 값을 카운터에 더하고 누적값을 읽습니다.

아래 함수별 대기 동작과 파일 디스크립터 변환은 Linux 기준입니다. Windows에서는 수동 재설정 이벤트와 카운터를 사용합니다. `getEvent()`는 대기하지 않고 누적값을 읽은 뒤 신호를 해제합니다. `setEvent()`와 같은 잠금을 사용하므로 다른 스레드가 동시에 보낸 신호는 이번 읽기에 포함되거나 다음 읽기까지 남습니다. 이벤트를 사용하는 스레드가 모두 종료된 뒤 `fini()`를 호출해주세요.

[libex2/exevent.h](../../../../libex2/exevent.h) · [libex2/exevent.cpp](../../../../libex2/exevent.cpp)

[`ExEvent`](#exevent) · [`init`](#init) · [`signal`](#signal) · [`setEvent`](#setevent) · [`isSignaled`](#issignaled) · [`getEvent`](#getevent) · [`reset`](#reset) · [`fini`](#fini) · [`operator int32`](#operator-int32)

## ExEvent

초기화 전의 이벤트 객체를 생성합니다.

**Synopsis**

```cpp
#include <ex2.h>

explicit ExEvent() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Linux에서는 파일 디스크립터를 `-1`로 설정합니다. 사용하기 전에 `init()`을 호출합니다. 열린 핸들을 중복으로 닫지 않도록 이벤트 객체를 값으로 복사하지 않습니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::init`](ExEvent.md#init) · [`ExEvent::fini`](ExEvent.md#fini) · [예제](#examples)

## init

카운터가 0인 Linux 이벤트를 생성합니다.

**Synopsis**

```cpp
#include <ex2.h>

bool init() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

열려 있는 이벤트에 중복 호출하지 않습니다. `eventfd`를 `EFD_CLOEXEC`로 생성합니다. 읽을 값이 없으면 읽기 호출이 대기하므로 사용 시점을 정해야 합니다.

**Returns**

생성에 성공하면 `true`입니다. 실패 시 내부 단언을 검사하고 `false`를 반환합니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::signal`](ExEvent.md#signal) · [`ExEvent::isSignaled`](ExEvent.md#issignaled) · [`ExEvent::fini`](ExEvent.md#fini) · [예제](#examples)

## signal

이벤트 카운터를 1 늘립니다.

**Synopsis**

```cpp
#include <ex2.h>

bool signal() const;
```

**Library**

`libec2` / `libex2`

**Description**

초기화한 객체에서 `setEvent(1UL)`을 호출합니다. 다음에 카운터를 읽을 때까지 신호를 보낼 때마다 값이 1씩 늘어납니다.

**Returns**

카운터 쓰기에 성공하면 `true`, 실패하면 `false`입니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::setEvent`](ExEvent.md#setevent) · [`ExEvent::reset`](ExEvent.md#reset) · [예제](#examples)

## setEvent

이벤트 카운터에 지정한 값을 더합니다.

**Synopsis**

```cpp
#include <ex2.h>

bool setEvent(uint64 u64 = 1UL) const;
```

**Arguments**

- `u64` — 누적할 값입니다. 기본값은 1이며 최댓값 `UINT64_MAX`는 쓸 수 없습니다.

**Library**

`libec2` / `libex2`

**Description**

Linux의 `eventfd`가 증가량을 누적합니다. 값 0은 대기 중인 읽기를 깨우지 않습니다. 카운터 한도를 넘는 쓰기는 다른 쪽에서 읽을 때까지 대기할 수 있습니다. 인터럽트에 의한 중단은 재시도합니다.

**Returns**

8바이트를 모두 쓰면 `true`, 그 외에는 `false`입니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::getEvent`](ExEvent.md#getevent) · [`ExEvent::signal`](ExEvent.md#signal) · [예제](#examples)

## isSignaled

현재 이벤트를 읽을 수 있는지 대기 없이 확인합니다.

**Synopsis**

```cpp
#include <ex2.h>

bool isSignaled() const;
```

**Library**

`libec2` / `libex2`

**Description**

Linux에서 대기 시간 0으로 `poll()`을 호출합니다. 값을 소비하지 않습니다. 다른 소비자가 먼저 값을 읽을 수 있으므로 이 결과만으로 다음 읽기가 대기하지 않는다고 보장할 수 없습니다.

**Returns**

읽을 수 있으면 `true`입니다. 대기 중이거나 검사에 실패하면 `false`입니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::getEvent`](ExEvent.md#getevent) · [`ExEvent::reset`](ExEvent.md#reset) · [예제](#examples)

## getEvent

누적된 카운터를 한 번에 읽고 비웁니다.

**Synopsis**

```cpp
#include <ex2.h>

bool getEvent(uint64* u64 = nullptr) const;
```

**Arguments**

- `u64` — 성공 시 누적값을 받을 주소입니다. `nullptr`이면 값을 버립니다.

**Library**

`libec2` / `libex2`

**Description**

카운터가 0이면 신호가 들어올 때까지 대기합니다. 인터럽트로 읽기가 중단되면 재시도합니다. 읽은 값은 먼저 함수 안의 지역 변수에 받습니다.

**Returns**

전체 값을 읽으면 `true`, 읽기에 실패하면 `false`입니다. 실패할 경우 출력 인자를 변경하지 않습니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::isSignaled`](ExEvent.md#issignaled) · [`ExEvent::setEvent`](ExEvent.md#setevent) · [`ExEvent::reset`](ExEvent.md#reset) · [예제](#examples)

## reset

읽을 수 있는 이벤트를 소비하고 누적값을 버립니다.

**Synopsis**

```cpp
#include <ex2.h>

bool reset() const;
```

**Library**

`libec2` / `libex2`

**Description**

`getEvent()`를 출력 인자 없이 호출합니다. Linux에서 신호가 없는 상태로 호출하면 대기하므로 GUI 이벤트 루프에서는 읽기 준비가 확인된 시점에 사용합니다.

**Returns**

읽기에 성공하면 `true`, 실패하면 `false`입니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::isSignaled`](ExEvent.md#issignaled) · [`ExEvent::getEvent`](ExEvent.md#getevent) · [예제](#examples)

## fini

이벤트 파일 디스크립터를 닫습니다.

**Synopsis**

```cpp
#include <ex2.h>

void fini() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

먼저 생산자와 소비자가 더 이상 이 이벤트에 접근하지 않도록 합니다. 열려 있으면 닫고 `-1`로 바꿉니다. 소멸자에서도 호출하며 이미 닫혀 있으면 아무 작업도 하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::init`](ExEvent.md#init) · [`ExEvent::getEvent`](ExEvent.md#getevent) · [예제](#examples)

## operator int32

Linux 이벤트의 파일 디스크립터를 읽습니다.

**Synopsis**

```cpp
#include <ex2.h>

operator int32 () const;
```

**Library**

`libec2` / `libex2`

**Description**

외부에서 읽기 가능 여부를 감시할 때 사용합니다. 파일 디스크립터의 소유권은 이벤트 객체에 있습니다.

Windows에서는 `operator HANDLE() const`로 수동 재설정 이벤트의 핸들을 얻습니다. 두 플랫폼 모두 [ExWatch::ioAdd](ExWatch.md#ioadd)에 이벤트를 직접 전달할 수 있습니다. 이벤트를 닫기 전에 [ioDel](ExWatch.md#iodel)로 감시를 해제해주세요.

**Returns**

초기화한 디스크립터 또는 닫힌 상태의 `-1`입니다.

**Classification**

Linux 이벤트. 읽기와 쓰기는 대기할 수 있습니다.

**See also**

[`ExEvent::init`](ExEvent.md#init) · [`ExEvent::fini`](ExEvent.md#fini) · [예제](#examples)

## Examples

![signal()과 setEvent(2)로 누적된 3을 getEvent()로 읽으면 카운터가 0이 됩니다.](img/ExEvent.svg)

한 스레드에서 알림을 두 번 보내고 누적된 값을 한 번에 읽습니다. `isSignaled()`로 읽기 전에 알림이 있는지 확인합니다.

```cpp
#include <ex2.h>
#include <cstdio>

int main() {
    ExEvent ready;
    if (!ready.init() || !ready.signal() || !ready.setEvent(2)) return 1;

    uint64 count = 0;
    if (!ready.isSignaled() || !ready.getEvent(&count)) return 1;
    std::printf("count=%llu pending=%d\n",
                static_cast<unsigned long long>(count), ready.isSignaled());
}
```

`signal()`이 1을 더하고 `setEvent(2)`가 2를 더하므로 `count=3 pending=0`이 출력됩니다. `isSignaled()`는 값을 소비하지 않고 `getEvent()`가 누적값을 읽어 카운터를 비웁니다.

Linux에서는 카운터가 0일 때 `getEvent()`나 `reset()`을 호출하면 대기합니다. 여러 스레드가 같은 이벤트를 읽으면 상태 확인 직후 다른 스레드가 먼저 값을 가져갈 수 있습니다.

작업 스레드의 `post()`가 보낸 알림을 워치에서 받습니다. `ready`는 이 콜백 한 곳에서만 읽어주세요. `consume()`은 누적된 작업 수를 처리하는 앱 함수입니다. 생산자를 멈춘 뒤 `detach()`로 감시를 해제해주세요. 워치에서 알림을 받는 방법은 [실행 예제](ExWatch.md#examples)에서 확인하면 됩니다.

```cpp
#include <ex2.h>

struct Job {
    ExEvent ready;
    void consume(uint64 count);
    ExCallback input{this, &Job::onReady};
    uint32 onReady(ExWatch*, const epoll_event*) {
        uint64 count = 0;
        if (!ready.getEvent(&count)) return Ex_Remove;
        consume(count);
        return Ex_Continue;
    }
    bool attach(ExWatch& watch) {
        return ready.init() && watch.ioAdd(input, ready);
    }
    bool post() { return ready.signal(); }
    void detach(ExWatch& watch) { watch.ioDel(ready); }
};
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [호출 코드](../../../../libex2/exwatch.cpp) · [페이지 처음](#exevent-api) · [API 색인](README.md)
