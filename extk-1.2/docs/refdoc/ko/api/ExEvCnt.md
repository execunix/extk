# ExEvCnt 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExEvCnt.md)

`ExEvCnt`는 Linux와 Windows에서 사용하는 이벤트 카운터입니다. 신호를 보낼 때마다 지정한 값을 더하고, 읽을 때 누적값을 한 번에 가져와 카운터를 비웁니다.

콘솔 앱은 `<excu2.h>`를, GUI 앱은 `<extk2.h>`를 포함합니다. [ExThread](ExThread.md)와 [ExMutex](ExMutex.md)도 같은 헤더에서 제공합니다. [위젯 이벤트](ClassHierarchy.md#libextk)를 구분하는 `ExEvent`는 `<exux2.h>`에서 제공합니다.

Linux에서는 `eventfd`를, Windows에서는 수동 재설정 이벤트와 카운터를 사용합니다. Windows에서 `getEvent()`와 `setEvent()`는 같은 잠금을 사용하므로 다른 스레드가 동시에 보낸 신호는 이번 읽기에 포함되거나 다음 읽기까지 남습니다.

[libex2/excu/exthread.h](../../../../libex2/excu/exthread.h) · [libex2/excu/exthread.cpp](../../../../libex2/excu/exthread.cpp)

[`ExEvCnt`](#exevcnt) · [`init`](#init) · [`signal`](#signal) · [`setEvent`](#setevent) · [`isSignaled`](#issignaled) · [`getEvent`](#getevent) · [`reset`](#reset) · [`fini`](#fini) · [`operator int32`](#operator-int32) · [`operator HANDLE`](#operator-int32)

## ExEvCnt

초기화 전의 이벤트 객체를 생성합니다.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExEvCnt() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

생성자는 Linux에서 파일 디스크립터를 `-1`로, Windows에서 핸들을 `nullptr`로 설정합니다. 사용하기 전에 `init()`을 호출합니다. 열린 디스크립터를 중복으로 닫지 않도록 Linux에서는 객체를 값으로 복사하지 않습니다. Windows에서는 복사가 금지됩니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::init`](ExEvCnt.md#init) · [`ExEvCnt::fini`](ExEvCnt.md#fini) · [예제](#examples)

## init

카운터가 0인 이벤트를 생성합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool init() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

이벤트가 닫혀 있을 때 호출합니다. Linux에서는 `eventfd`를 `EFD_CLOEXEC`로 생성합니다. Windows에서는 신호가 없는 상태로 수동 재설정 이벤트를 만듭니다.

**Returns**

생성에 성공하면 `true`입니다. 실패 시 내부 단언을 검사하고 `false`를 반환합니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::signal`](ExEvCnt.md#signal) · [`ExEvCnt::isSignaled`](ExEvCnt.md#issignaled) · [`ExEvCnt::fini`](ExEvCnt.md#fini) · [예제](#examples)

## signal

이벤트 카운터를 1 늘립니다.

**Synopsis**

```cpp
#include <extk2.h>

bool signal() const;
```

**Library**

`libec2` / `libex2`

**Description**

초기화한 객체에서 `setEvent(1UL)`을 호출합니다. 다음에 카운터를 읽을 때까지 신호를 보낼 때마다 값이 1씩 늘어납니다.

**Returns**

카운터 쓰기에 성공하면 `true`, 실패하면 `false`입니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::setEvent`](ExEvCnt.md#setevent) · [`ExEvCnt::reset`](ExEvCnt.md#reset) · [예제](#examples)

## setEvent

이벤트 카운터에 지정한 값을 더합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool setEvent(uint64 u64 = 1UL) const;
```

**Arguments**

- `u64` — 누적할 값입니다. 기본값은 1입니다. Linux에서는 `UINT64_MAX`를 쓸 수 없습니다.

**Library**

`libec2` / `libex2`

**Description**

Linux의 `eventfd`가 증가량을 누적합니다. 값 0은 대기 중인 읽기를 깨우지 않습니다. 카운터 한도를 넘는 쓰기는 다른 쪽에서 읽을 때까지 대기할 수 있습니다. 인터럽트에 의한 중단은 재시도합니다. Windows에서는 `SetEvent()`에 성공하면 값을 더합니다. 0을 더해도 이벤트가 신호 상태가 됩니다.

**Returns**

Linux에서 8바이트를 모두 쓰거나 Windows에서 `SetEvent()`가 성공하면 `true`를 반환합니다. 실패하면 `false`를 반환합니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [`ExEvCnt::signal`](ExEvCnt.md#signal) · [예제](#examples)

## isSignaled

현재 이벤트를 읽을 수 있는지 대기 없이 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isSignaled() const;
```

**Library**

`libec2` / `libex2`

**Description**

Linux에서는 `poll()`을, Windows에서는 `WaitForSingleObject()`를 대기 시간 0으로 호출합니다. 카운터를 비우지 않습니다. 다른 소비자가 먼저 값을 읽으면 Linux의 다음 읽기는 대기할 수 있습니다.

**Returns**

읽을 수 있으면 `true`입니다. 대기 중이거나 검사에 실패하면 `false`입니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [`ExEvCnt::reset`](ExEvCnt.md#reset) · [예제](#examples)

## getEvent

누적된 카운터를 한 번에 읽고 비웁니다.

**Synopsis**

```cpp
#include <extk2.h>

bool getEvent(uint64* u64 = nullptr) const;
```

**Arguments**

- `u64` — 성공 시 누적값을 받을 주소입니다. `nullptr`이면 값을 버립니다.

**Library**

`libec2` / `libex2`

**Description**

Linux에서는 카운터가 0이면 신호가 들어올 때까지 대기합니다. 인터럽트로 읽기가 중단되면 재시도합니다. Windows에서는 신호를 기다리지 않고 `ResetEvent()`에 성공하면 누적값을 읽고 카운터를 비웁니다. 신호가 없으면 0을 읽을 수 있습니다.

**Returns**

전체 값을 읽으면 `true`, 읽기에 실패하면 `false`입니다. 실패할 경우 출력 인자를 변경하지 않습니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::isSignaled`](ExEvCnt.md#issignaled) · [`ExEvCnt::setEvent`](ExEvCnt.md#setevent) · [`ExEvCnt::reset`](ExEvCnt.md#reset) · [예제](#examples)

## reset

읽을 수 있는 이벤트를 소비하고 누적값을 버립니다.

**Synopsis**

```cpp
#include <extk2.h>

bool reset() const;
```

**Library**

`libec2` / `libex2`

**Description**

`getEvent()`를 출력 인자 없이 호출합니다. Linux에서 신호가 없는 상태로 호출하면 대기하므로 GUI 이벤트 루프에서는 읽기 준비가 확인된 시점에 사용합니다.

**Returns**

읽기에 성공하면 `true`, 실패하면 `false`입니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::isSignaled`](ExEvCnt.md#issignaled) · [`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [예제](#examples)

## fini

이벤트의 파일 디스크립터 또는 핸들을 닫습니다.

**Synopsis**

```cpp
#include <extk2.h>

void fini() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

생산자와 소비자가 이 이벤트의 사용을 마친 뒤 호출합니다. Linux에서는 파일 디스크립터를 닫고 `-1`로, Windows에서는 핸들을 닫고 `nullptr`로 바꿉니다. 소멸자에서도 호출하며 이미 닫혀 있으면 아무 작업도 하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::init`](ExEvCnt.md#init) · [`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [예제](#examples)

## operator int32

Linux의 파일 디스크립터 또는 Windows의 이벤트 핸들을 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
operator HANDLE () const;
#endif
#ifdef __linux__
operator int32 () const;
#endif
```

**Library**

`libec2` / `libex2`

**Description**

외부에서 읽기 가능 여부를 감시할 때 사용합니다. 파일 디스크립터의 소유권은 이벤트 객체에 있습니다.

Windows에서는 `operator HANDLE() const`로 수동 재설정 이벤트의 핸들을 얻습니다. 두 플랫폼 모두 [ExWatch::ioAdd](ExWatch.md#ioadd)에 이벤트를 직접 전달할 수 있습니다. 이벤트를 닫기 전에 [ioDel](ExWatch.md#iodel)로 감시를 해제해주세요.

**Returns**

Linux에서는 파일 디스크립터를, Windows에서는 이벤트 핸들을 반환합니다. 닫힌 상태에서는 각각 `-1`과 `nullptr`를 반환합니다.

**Classification**

Linux, Windows.

**See also**

[`ExEvCnt::init`](ExEvCnt.md#init) · [`ExEvCnt::fini`](ExEvCnt.md#fini) · [예제](#examples)

## Examples

![signal()과 setEvent(2)로 누적된 3을 getEvent()로 읽으면 카운터가 0이 됩니다.](img/ExEvCnt.svg)

한 스레드에서 알림을 두 번 보내고 누적된 값을 한 번에 읽습니다. `isSignaled()`로 읽기 전에 알림이 있는지 확인합니다.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    ExEvCnt evcnt;
    if (!evcnt.init() || !evcnt.signal() || !evcnt.setEvent(2)) return 1;

    uint64 count = 0;
    if (!evcnt.isSignaled() || !evcnt.getEvent(&count)) return 1;
    std::printf("count=%llu pending=%d\n",
                static_cast<unsigned long long>(count), evcnt.isSignaled());
}
```

`signal()`이 1을 더하고 `setEvent(2)`가 2를 더하므로 `count=3 pending=0`이 출력됩니다. `isSignaled()`는 값을 소비하지 않고 `getEvent()`가 누적값을 읽어 카운터를 비웁니다.

Linux에서는 카운터가 0일 때 `getEvent()`나 `reset()`을 호출하면 대기합니다. 여러 스레드가 같은 이벤트를 읽으면 상태 확인 직후 다른 스레드가 먼저 값을 가져갈 수 있습니다.

작업 스레드의 `post()`가 보낸 알림을 워치에서 받습니다. `evcnt`는 이 콜백 한 곳에서만 읽어주세요. `consume()`은 누적된 작업 수를 처리하는 앱 함수입니다. 생산자를 멈춘 뒤 `detach()`로 감시를 해제해주세요. 워치에서 알림을 받는 방법은 [실행 예제](ExWatch.md#examples)에서 확인하면 됩니다.

```cpp
#include <extk2.h>

struct Job {
    ExEvCnt evcnt;
    void consume(uint64 count);
    ExCallback input{this, &Job::onReady};
    uint32 onReady(ExWatch*, const epoll_event*) {
        uint64 count = 0;
        if (!evcnt.getEvent(&count)) return Ex_Remove;
        consume(count);
        return Ex_Continue;
    }
    bool attach(ExWatch& watch) {
        return evcnt.init() && watch.ioAdd(input, evcnt);
    }
    bool post() { return evcnt.signal(); }
    void detach(ExWatch& watch) { watch.ioDel(evcnt); }
};
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [호출 코드](../../../../libex2/excu/exwatch.cpp) · [페이지 처음](#exevcnt-클래스) · [API 색인](README.md)
