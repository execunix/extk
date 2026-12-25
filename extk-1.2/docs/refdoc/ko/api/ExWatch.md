# ExWatch API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExWatch.md)

워치 하나가 타이머와 입출력 이벤트를 한 스레드에서 차례로 처리합니다.

[libex2/exwatch.h](../../../../libex2/exwatch.h) · [libex2/exwatch.cpp](../../../../libex2/exwatch.cpp) · [libex2/exwatch_w32.cpp](../../../../libex2/exwatch_w32.cpp) · [libex2/extypes.h](../../../../libex2/extypes.h)

[`init`](#init) · [`fini`](#fini) · [`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [`ioDel`](#iodel) · [`enter`](#enter) · [`leave`](#leave) · [`wakeup`](#wakeup) · [`setHalt`](#sethalt) · [`getTick`](#gettick)

## init

파일 디스크립터와 타이머를 처리할 워치를 준비합니다.

**Synopsis**

```cpp
#include <ex.h>

explicit ExWatch(const char* name) noexcept;
bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);

ExHookProc hookStartup;
ExHookProc hookProcess;
ExHookProc hookCleanup;
```

**Arguments**

- `name` — 디버그 로그에 쓰는 이름입니다. 포인터를 보관하므로 문자열 리터럴처럼 오래 유지되는 값을 넘겨주세요.
- `max_iomux` — 감시 항목 수입니다. Linux 기본 epoll 구성에서는 타이머와 깨우기에 두 자리를 사용합니다. Windows는 `MAXIMUM_WAIT_OBJECTS - 1`로 제한됩니다. 이벤트 루프를 실행하려면 양수를 지정해주세요.
- `stacksize` — 스레드 스택 크기(바이트)입니다. `0`은 이미 등록된 현재 스레드를 사용합니다.

**Library**

`libex2`

**Description**

GUI Watch는 `ExApp::init()`으로 현재 스레드에 연결한 뒤 `init(16UL, 0UL)`로 준비합니다. `enter()`로 잠그고 `ExMainLoop()`를 호출합니다. [타이머 예제](ExTimer.md#examples)는 윈도우를 만들지 않고 `ExInitProcess()`로 같은 스레드를 등록합니다.

별도 워치에 기본 인자를 사용하면 새 스레드가 잠금을 잡고 `hookStartup`, `hookProcess`, `hookCleanup`을 차례로 실행합니다. 기본 `hookProcess`는 `ExWatch::process`입니다. 장치 열기와 정리 등 필요한 훅은 `init()` 전에 지정해주세요. 같은 객체를 두 번 초기화하지 말아주세요.

**Returns**

깨우기 이벤트 준비와 요청한 스레드 생성에 성공하면 `true`입니다. 하나라도 실패하면 `false`입니다.

**Classification**

Linux, Windows. 워치를 구성하는 스레드에서 호출합니다.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExMainLoop`](Global.md#exmainloop) · [`ExThread::create`](ExThread.md#create) · [`fini`](#fini) · [예제](#examples)

## fini

워치의 스레드와 감시 자원을 정리합니다.

**Synopsis**

```cpp
#include <ex.h>

bool fini();
```

**Library**

`libex2`

**Description**

보조 워치에 정지를 요청하고 진행 중인 콜백과 정리 훅이 끝날 때까지 기다립니다. 감시 목록, 예약된 타이머와 깨우기 이벤트를 정리합니다. 메인 스레드는 빌려 쓰므로 기다리지 않습니다. GUI에서는 `ExQuitMainLoop()`로 루프를 빠져나온 다음 정리해주세요. 소멸자도 `fini()`를 호출합니다. 파생 클래스의 멤버를 훅에서 사용한다면 멤버가 소멸하기 전에 명시적으로 `fini()`를 호출해주세요.

워치 자신의 콜백에서 기다리거나 워치가 필요한 잠금을 잡은 채 기다리면 교착 상태가 됩니다. 보조 워치가 GUI 잠금을 기다릴 수 있다면 GUI 잠금을 먼저 풀고 종료를 기다려주세요.

**Returns**

기다릴 스레드가 없거나 대기에 성공하면 `true`, 대기에 실패하면 `false`입니다.

**Classification**

Linux, Windows. 워치를 구성하는 스레드에서 호출합니다.

**See also**

[`setHalt`](#sethalt) · [`ExThread::join`](ExThread.md#join) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [예제](#examples)

## ioAdd

입출력이 가능해지면 콜백을 실행하도록 등록합니다.

**Synopsis**

```cpp
#include <ex.h>

bool ioAdd(uint32 (*f)(void*, const epoll_event*), void* d,
           const ExIoFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
template <typename A, typename T>
bool ioAdd(A* d, uint32 (A::*f)(T*), const ExIoFd mux_fd,
           const uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `f, d` — 일반 함수와 데이터 또는 객체와 멤버 함수입니다. 콜백이 실행되는 동안 객체가 유효해야 합니다.
- `mux_fd` — Linux의 열린 파일 디스크립터 또는 Windows의 대기 가능한 핸들입니다.
- `events` — Linux에서 감시할 비트의 조합입니다. Windows에서는 핸들의 신호를 기다립니다.

**Library**

`libex2`

**Description**

Linux에서는 소켓, 시리얼 포트, 파이프나 `ExEvent`를 등록합니다. 일반 파일은 epoll로 감시할 수 없습니다. 워치 스레드가 `ev->data.fd`와 `ev->events`를 전달합니다. Windows에서는 `ev->data`에 핸들을 담고 `EPOLLIN`을 전달합니다. 입력을 읽거나 신호를 해제해야 같은 조건으로 계속 호출되는 일을 막을 수 있습니다.

`Ex_Halt`는 워치를 멈추며 `Ex_Remove`는 감시를 해제합니다. Linux에서는 콜백이 등록을 교체한 경우 새 등록을 유지합니다. 디스크립터를 닫을 때는 직접 `ioDel()`로 먼저 해제해주세요.

**Returns**

등록하면 `true`입니다. 용량 초과나 OS 등록 실패 시 `false`입니다. Linux에서는 중복 등록 시 기존 콜백을 유지하고 `false`를 반환합니다. Windows에서는 콜백을 교체하고 `true`를 반환합니다.

**Classification**

Linux, Windows. 등록 변경은 워치 잠금을 획득하므로 다른 스레드의 콜백이 끝날 때까지 대기할 수 있습니다.

**See also**

[`ioMod`](#iomod) · [`ioDel`](#iodel) · [`ExEvent::getEvent`](ExEvent.md#getevent) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [예제](#examples)

## ioMod

등록된 콜백과 감시 조건을 바꿉니다.

**Synopsis**

```cpp
#include <ex.h>

bool ioMod(uint32 (*f)(void*, const epoll_event*), void* d,
           const ExIoFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
template <typename A, typename T>
bool ioMod(A* d, uint32 (A::*f)(T*), const ExIoFd mux_fd,
           const uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `f, d` — 일반 함수와 데이터 또는 객체와 멤버 함수입니다. 콜백이 실행되는 동안 객체가 유효해야 합니다.
- `mux_fd` — Linux의 열린 파일 디스크립터 또는 Windows의 대기 가능한 핸들입니다.
- `events` — Linux에서 감시할 비트의 조합입니다. Windows에서는 핸들의 신호를 기다립니다.

**Library**

`libex2`

**Description**

이벤트만 바꿀 때도 콜백과 데이터를 함께 지정합니다. Linux에서는 보낼 데이터가 있을 때만 `EPOLLOUT`을 추가하고 전송이 끝나면 해제해주세요. Windows에서는 콜백만 바뀝니다.

**Returns**

변경에 성공하면 `true`, 등록되지 않았거나 변경에 실패하면 `false`입니다.

**Classification**

Linux, Windows. 등록 변경은 워치 잠금을 획득하므로 다른 스레드의 콜백이 끝날 때까지 대기할 수 있습니다.

**See also**

[`ioAdd`](#ioadd) · [`ioDel`](#iodel) · [예제](#examples)

## ioDel

감시 목록에서 한 항목을 제거합니다.

**Synopsis**

```cpp
#include <ex.h>

bool ioDel(const ExIoFd mux_fd);
```

**Arguments**

- `mux_fd` — Linux의 열린 파일 디스크립터 또는 Windows의 대기 가능한 핸들입니다.

**Library**

`libex2`

**Description**

디스크립터를 닫지 않습니다. 번호가 재사용되기 전에 감시를 해제한 뒤 직접 닫아주세요. Linux의 epoll 루프는 등록 번호를 확인해 이번 대기에서 받은 이전 등록의 이벤트를 건너뜁니다. Windows에서 다른 스레드가 핸들을 기다리고 있을 수 있습니다. 워치 스레드에서 등록을 해제하고 핸들을 닫거나 그 스레드가 종료된 뒤에 핸들을 닫아주세요.

**Returns**

해제하면 `true`입니다. 정지 상태, 미등록 항목 또는 OS 해제 실패 시 `false`입니다.

**Classification**

Linux, Windows. 등록 변경은 워치 잠금을 획득하므로 다른 스레드의 콜백이 끝날 때까지 대기할 수 있습니다.

**See also**

[`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [예제](#examples)

## enter

워치의 재귀 잠금을 획득합니다.

**Synopsis**

```cpp
#include <ex.h>

bool enter() const;
```

**Library**

`libex2`

**Description**

워치는 잠금을 잡은 채 콜백을 실행하고 입출력을 기다릴 때 잠금을 풉니다. 다른 스레드에서 GUI에 직접 접근할 때는 `exWatchDisp`를 잠그고 위젯의 수명도 보장해주세요. 여러 워치는 항상 같은 순서로 잠가주세요. 긴 작업은 잠금 밖에서 처리하고 값 전달에는 `ExPostMessage()`를 사용해주세요.

**Returns**

잠그면 `true`입니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`leave`](#leave) · [`ExMutex::lock`](ExMutex.md#lock) · [`ExPostMessage`](Global.md#expostmessage) · [예제](#examples)

## leave

워치 잠금을 한 단계 풉니다.

**Synopsis**

```cpp
#include <ex.h>

bool leave() const;
```

**Library**

`libex2`

**Description**

`enter()`에 성공한 횟수만큼 소유 스레드에서 호출합니다. 화면 갱신을 요청했다면 잠금을 푼 다음 `wakeup()`을 호출해주세요.

**Returns**

잠금을 풀면 `true`입니다.

**Classification**

Linux, Windows. 잠금 소유 스레드에서 호출합니다.

**See also**

[`enter`](#enter) · [`wakeup`](#wakeup) · [예제](#examples)

## wakeup

대기 중인 워치에 신호를 보냅니다.

**Synopsis**

```cpp
#include <ex.h>

bool wakeup() const;
```

**Library**

`libex2`

**Description**

`init()`으로 준비한 이벤트에 신호를 보내 루프를 다시 실행합니다. GUI 루프는 대기 중인 메시지와 화면 갱신을 처리합니다. 메시지 게시 함수와 가장 이른 타이머를 예약하는 `start()`는 필요한 신호를 직접 보냅니다.

**Returns**

신호 전송에 성공하면 `true`입니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`ExEvent::signal`](ExEvent.md#signal) · [`ExTimer::start`](ExTimer.md#start) · [`ExEmitMessage`](Global.md#exemitmessage) · [예제](#examples)

## setHalt

워치의 종료를 요청하고 상태를 읽습니다.

**Synopsis**

```cpp
#include <ex.h>

uint32 setHalt(uint32 r = Ex_Halt);
uint32 getHalt() const;
```

**Arguments**

- `r` — `Ex_Halt`를 포함하는 종료 코드입니다.

**Library**

`libex2`

**Description**

기본 인자로 `setHalt()`를 호출하면 종료 비트를 기록하고 대기 중인 워치를 깨웁니다. `r`에 다른 비트가 섞이면 직접 깨우지 않습니다. 입출력과 타이머 콜백은 `Ex_Halt`를 반환해 종료를 요청할 수 있습니다. `proc()`은 시작·처리·정리 훅의 반환값을 무시하므로 시작 훅에서 종료를 요청하려면 `setHalt()`를 직접 호출해주세요. 현재 콜백은 계속 실행됩니다. 종료 비트를 지우는 API는 없으므로 재시작하려면 새 워치를 만들어주세요.

**Returns**

두 함수 모두 현재 상태 비트를 반환합니다. `ExIsHalt(watch.getHalt())`로 검사합니다. `0`은 정지 요청이 없다는 뜻입니다.

**Classification**

Linux, Windows. 상태 조회와 변경은 워치 잠금으로 동기화해주세요.

**See also**

[`fini`](#fini) · [`wakeup`](#wakeup) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [예제](#examples)

## getTick

워치의 기준 시각과 현재 시각을 구분해 읽습니다.

**Synopsis**

```cpp
#include <ex.h>

uint64 getTick() const;
uint32 getTickMs() const;
static uint64 tickAppLaunch;

uint64 ExGetTickCount();
```

**Library**

`libex2`

**Description**

`getTick()`은 워치가 초기화되거나 입출력 콜백 처리를 마칠 때 기록한 시각입니다. 입출력 콜백 안에서는 대기 전 값일 수 있습니다. `tickAppLaunch`는 라이브러리 초기화 시점의 값입니다. 소요 시간은 작업 전후에 전역 함수 `ExGetTickCount()`를 호출해 구해주세요. Linux에서는 `CLOCK_MONOTONIC`을 읽고 Windows 기본 구성에서는 `GetTickCount64()`의 밀리초 값에 1,000을 곱합니다.

**Returns**

기본 단위는 마이크로초입니다. `getTickMs()`는 32비트 밀리초 값으로 약 49.7일마다 순환합니다.

**Classification**

Linux, Windows. 저장된 시각은 그 워치의 루프에서 읽어주세요.

**See also**

[`ExTimer::tick`](ExTimer.md#tick) · [`ExTimer::start`](ExTimer.md#start) · [예제](#examples)

## Examples

보조 워치가 시작할 때 미리 신호를 보낸 이벤트를 등록합니다. 콜백이 누적값을 읽고 `Ex_Halt`를 반환합니다. 스레드 종료를 기다린 뒤 `count=3`을 확인해주세요.

```cpp
#include <ex.h>
#include <cstdio>

struct DeviceWatch : ExWatch {
    ExEvent ready;
    uint64 count = 0;
    DeviceWatch() : ExWatch("device") {
        hookStartup = ExHookProc(this, &DeviceWatch::open);
        hookCleanup = ExHookProc(this, &DeviceWatch::close);
    }
    uint32 open(uint32) {
        if (!ioAdd(this, &DeviceWatch::readReady, ready)) setHalt();
        return Ex_Continue;
    }
    uint32 readReady(const epoll_event*) {
        ready.getEvent(&count);
        return Ex_Halt;
    }
    uint32 close(uint32) {
        ready.fini();
        return Ex_Continue;
    }
};

int main() {
    ExWatch mainWatch("main");
    ExInitProcess(&mainWatch, "./device");
    DeviceWatch worker;
    const bool started = worker.ready.init() && worker.ready.setEvent(3) && worker.init();
#ifdef WIN32
    const bool ok = started && worker.join(INFINITE);
#else
    const bool ok = started && worker.join();
#endif
    worker.fini();
    ExFiniProcess();
    if (!ok) return 1;
    std::printf("count=%llu\n", static_cast<unsigned long long>(worker.count));
    return worker.count == 3 ? 0 : 1;
}
```

Linux에서 다음 코드는 비차단 디스크립터를 감시합니다. `writePending()`으로 쓰기 알림을 켜고, 보낼 데이터를 처리하면 다시 끕니다. `detach()`는 감시를 해제한 뒤 디스크립터를 닫습니다.

```cpp
#include <ex.h>
#include <unistd.h>
#include <cerrno>

struct SerialPort {
    ExWatch& loop;
    int fd;
    bool attach() { return loop.ioAdd(this, &SerialPort::onEvent, fd); }
    bool writePending(bool pending) {
        return loop.ioMod(this, &SerialPort::onEvent, fd,
                          EPOLLIN | (pending ? EPOLLOUT : 0U));
    }
    uint32 onEvent(const epoll_event* ev) {
        if (ev->events & (EPOLLIN | EPOLLHUP)) {
            char data[256];
            for (;;) {
                const ssize_t n = read(ev->data.fd, data, sizeof(data));
                if (n > 0) {
                    consume(data, n);
                    continue;
                }
                if (n < 0 && errno == EINTR) continue;
                if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
                return Ex_Remove;
            }
        }
        if (ev->events & (EPOLLERR | EPOLLHUP)) return Ex_Remove;
        if ((ev->events & EPOLLOUT) && drainOutput()) writePending(false);
        return Ex_Continue;
    }
    void consume(const char*, ssize_t);
    bool drainOutput();
    void detach() {
        if (fd < 0) return;
        loop.ioDel(fd);
        ::close(fd);
        fd = -1;
    }
};
```

다음 두 함수는 각각 위젯 수명이 보장된 작업 스레드와 GUI 스레드에서 호출합니다. 첫 함수는 화면 갱신을 요청하고 두 번째 함수는 그리기에 걸린 시간을 마이크로초 단위로 측정합니다.

```cpp
#include <ex.h>

void requestRedraw(ExWidget& gauge, int32 value) {
    if (!exWatchDisp->enter()) return;
    gauge.value = value;
    gauge.damage();
    exWatchDisp->leave();
    exWatchDisp->wakeup();
}

uint64 measureRender(ExWindow& window) {
    const uint64 start = ExGetTickCount();
    window.render();
    return ExGetTickCount() - start;
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#exwatch-api) · [API 색인](README.md)
