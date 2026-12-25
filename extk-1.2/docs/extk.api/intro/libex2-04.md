# [libex2-04] ExWatch의 Windows와 Linux 이벤트 루프 및 동기화

[전체 목록](README.md) · [게시글 04](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=4) · [이전 글](libex2-03.md) · [다음 글](libex2-05.md)

## 개요

**ExWatch**는 libex2에서 스레드 사이의 동기화를 맡는 클래스입니다. 스레드 하나에 이벤트 루프 하나와 뮤텍스 하나를 묶어, 타이머, 파일/핸들 감시, 메시지 처리를 그 스레드 안에서 차례로 실행합니다. 같은 API가 Windows와 Linux에서 거의 그대로 동작하므로, 장치 입력, 통신, 백그라운드 작업 스레드를 두 환경에서 같은 코드로 만들 수 있습니다.

6절의 예제를 실행하면 메인 스레드가 100ms 간격으로 1, 2, 3을 보내고 작업 스레드가 제곱한 값 1, 4, 9를 출력합니다. 완료 신호를 보낼 때 어느 스레드가 어떤 잠금을 잡는지 살펴보고, [appdemo](../../../appdemo/src/appdemo.cpp)가 화면 입력과 보조 작업을 어떻게 나누는지 확인해 보겠습니다.

**핵심 요약**

- `ExWatch`는 스레드 하나에 이벤트 루프와 뮤텍스를 하나씩 묶은 모니터 구조로, 한 Watch의 콜백은 한 스레드에서 순차 실행됩니다.
- 다른 스레드는 `enter()`와 `leave()`로 데이터를 보호하고, `wakeup()`, `ExEvent::signal()`, 메시지 발행으로 대기 중인 Watch를 깨웁니다.
- Watch 사이의 `enter()`는 한 방향으로만 호출해야 교착 상태를 피할 수 있습니다. Windows와 Linux는 같은 API와 루프 구조를 사용합니다.

**목차**

1. [ExWatch의 동기화 모델](#1-exwatch의-동기화-모델)
2. [구성 요소와 루프 구조](#2-구성-요소와-루프-구조)
3. [API 정리](#3-api-정리)
4. [Windows와 Linux 비교](#4-windows와-linux-비교)
5. [동기화 규칙과 패턴](#5-동기화-규칙과-패턴)
6. [예제 1: 작업 스레드 (Windows/Linux 공용)](#6-예제-1-작업-스레드-windowslinux-공용)
7. [예제 2: appdemo의 Watch 구성](#7-예제-2-appdemo의-watch-구성)
8. [예제 3: 플랫폼별 감시 대상 등록](#8-예제-3-플랫폼별-감시-대상-등록)
9. [주의할 점과 알려진 문제](#9-주의할-점과-알려진-문제)

## 1. ExWatch의 동기화 모델

`ExWatch`의 기본 루프는 타이머와 I/O 콜백을 실행할 때 그 Watch의 뮤텍스를 잡고, 운영체제에 대기를 요청할 때 잠금을 풉니다.

- 한 Watch의 콜백은 한 스레드에서 순차 실행됩니다. 모달 루프처럼 콜백 안에서 다시 이벤트를 처리하면 첫 콜백이 끝나기 전에 다른 콜백이 들어올 수 있습니다.
- 다른 스레드가 `enter()`에 성공하면 `leave()`까지 같은 뮤텍스로 보호하는 데이터를 독점합니다. 잠금 획득만으로 상대 스레드가 대기 함수 안에 있는지는 알 수 없습니다.
- 대기 중인 Watch에 일을 시키려면 깨워야 합니다. `wakeup()`, `ExEvent::signal()`, 메시지 발행이 그 역할을 합니다.

객체 하나가 자기 스레드와 잠금을 함께 가지는 모니터(monitor) 구조와 같습니다. 데이터마다 뮤텍스를 따로 두지 않고 "그 데이터를 가진 Watch"의 잠금 하나로 보호합니다.

## 2. 구성 요소와 루프 구조

[`ExWatch`](../../../libex2/exwatch.h)는 `ExThread`를 상속하며 다음을 가집니다.

| 구성 요소 | 역할 |
| --- | --- |
| `mutex` (`ExMutex`) | 재귀 잠금 뮤텍스. `enter()` / `leave()` |
| `iomuxmap` | 감시 대상(fd 또는 HANDLE)과 알림 콜백(`ExNotify`) 목록. 대기 함수가 여기 있습니다. |
| `timerset` | 만료 시각 순으로 정렬된 타이머 목록 |
| `evWake` (`ExEvent`) | 대기 중인 루프를 깨우는 이벤트. `init()` 때 자동 등록 |
| `halt` | 종료 표시. `Ex_Halt`가 들어가면 루프를 빠져나옴 |
| `hookStartup` / `hookProcess` / `hookCleanup` | 스레드 시작, 루프, 종료 단계에서 부를 함수 (`ExHookProc`) |
| `mclist` | 중첩된 모달 루프 목록 (`modalBlock`) |

### 루프 구조

![기본 루프는 타이머부터, GUI 루프는 메시지부터 처리하고, 두 루프 모두 대기할 때 잠금을 풀고 I/O 콜백 전에 다시 잠급니다.](img/libex2-04-01-watch-loop.svg)

새 스레드로 만든 Watch는 [`proc()`](../../../libex2/exwatch.cpp)에서 다음 순서로 동작합니다. 훅의 반환값은 루프를 중단하는 조건으로 사용하지 않습니다.

```text
proc()
  enter()                                // 이후 대기 구간을 빼고 계속 잠금 유지
  hookStartup(Startup)                   // 스레드 안에서 초기화 (ioAdd 등)
  hookProcess(Process)                   // 기본값: process()
     while (!ExIsHalt(getHalt())) {
        waittick = timerset.invoke(tickCount)  // 만료된 타이머를 호출하고 대기 시간 계산
        if (ExIsHalt(getHalt())) break
        waittick = max(1, waittick - (ExGetTickCount() - tickCount))  // µs
        waittick = iomuxmap.invoke(waittick)
            leave()                      // ← 여기서만 잠금이 풀림
            epoll_wait / MsgWaitForMultipleObjectsEx (최대 waittick)
            enter()
            신호가 온 fd/HANDLE의 콜백 실행
     }
  hookCleanup(Cleanup)                   // 스레드 안에서 종료 처리
  leave()
```

[GUI 루프](../../../libex2/exwatch.cpp)는 `ExMainLoop()` → `guiloop()` → `modalBlock()` 순으로 진입합니다. 매 주기에는 **메시지 처리**(`dispatch()`) → **타이머 실행** → **화면 갱신과 정리**(`mainWnd->flush()`, `ExApp::collect()`) → **대기와 I/O 처리** 순으로 진행합니다. 윈도우가 없으면 화면 갱신 단계를 건너뜁니다.

[`TimerSet::invoke()`](../../../libex2/extimer.cpp)는 다음 만료까지 남은 시간을 마이크로초로 반환합니다. 타이머가 없거나 다음 만료가 60초보다 뒤에 있으면 60초를 반환합니다. 루프는 이미 지난 시간을 빼고 최소 1µs를 대기 시간으로 넘깁니다. 실제로 깨어나는 시각은 운영체제와 콜백 실행 시간에 따라 달라집니다.

## 3. API 정리

| API | 설명 |
| --- | --- |
| `ExWatch(const char* name)` | 생성자. `name`은 로그에 쓰임 |
| `bool init(max_iomux = 256, stacksize = 1MB)` | 감시 목록, 깨우기 이벤트 준비 후 스레드 시작. `stacksize`가 0이면 스레드를 만들지 않고 **호출한 스레드**에서 씀 (메인 스레드용) |
| `bool fini()` | 직접 생성한 join 가능한 스레드만 종료 요청 후 join하고 감시 자원을 정리 |
| `bool enter()` / `bool leave()` | Watch 뮤텍스 잠금 / 해제 (재귀 가능) |
| `bool wakeup()` | 대기 중인 루프를 깨움 (`evWake` 신호) |
| `uint32 setHalt(r = Ex_Halt)` / `getHalt()` | 종료 표시 설정 / 조회. 인자 없이 `setHalt()`를 호출하면 대기 중인 Watch도 깨웁니다. |
| `uint64 getTick()` / `uint32 getTickMs()` | 루프가 마지막으로 갱신한 시각 (µs / ms) |
| `ioAdd(f, data, fd, events)` | 감시 대상 등록. 콜백 `uint32 f(void*, const epoll_event*)` |
| `ioAdd(obj, &C::method, fd, events)` | 멤버 함수로 등록. 콜백 `uint32 C::method(epoll_event*)` |
| `ioMod(...)` / `ioDel(fd)` | 콜백이나 이벤트 변경 / 등록 해제 |
| `uint32 process(hook)` | 기본 루프 (2절). 호출 전 `enter()` 상태여야 함 |
| `uint32 guiloop(hook)` | GUI 루프. `ExMainLoop()`가 디스패치 Watch에서 호출 |
| `modalBlock(ctrl)` / `modalUnblock(ctrl, result)` | 중첩 모달 루프 (`ExModalBlock`의 실체) |
| `hookStartup`, `hookProcess`, `hookCleanup` | 단계별 훅 (`ExHookProc(this, &C::f)`, `uint32 f(uint32 hook)`) |
| `static uint64 tickAppLaunch` | 프로그램 시작 시각 (µs) |

### 전역 포인터

| 이름 | 값 |
| --- | --- |
| `exWatchMain` | `ExApp::init()` / `ExInitProcess()`에 넘긴 메인 Watch |
| `exWatchDisp` | 메시지를 처리하는 Watch. 메시지를 발행하면 이 Watch가 깨어남. 현재는 메인 Watch와 같음 |
| `exWatchLast` | 현재 구현에서는 `ExInitProcess()`에서만 설정되므로 **메인 Watch와 같음**. `ExTimer::init(nullptr, ...)`처럼 Watch를 생략하면 이 값이 쓰입니다. |

### 함께 쓰는 동기화 도구

| 클래스 | API | 용도 |
| --- | --- | --- |
| `ExEvent` | `init()`, `signal()`, `getEvent(&count)`, `reset()`, `fini()` | 누적 신호를 읽어 비우거나 횟수를 버리고 비움. `ioAdd`에 직접 전달 가능 |
| `ExMutex` | `lock()`, `unlock()`, `isowner()` | 재귀 뮤텍스 (Watch 내부에도 쓰임) |
| `ExAutoLock` | 생성자 / 소멸자 | 범위 잠금 |
| `ExTimer` | `init(watch, …)`, `initBound(…)`, `start()`, `stop()`, `fini()` | 지정한 Watch 스레드에서 콜백 실행 |
| 메시지 | `ExPostMessage()`, `ExEmitMessage()`, `ExEmitPtrMsg()` | GUI Watch(`exWatchDisp`)에 전달 |

## 4. Windows와 Linux 비교

### 공통점

- **API가 같습니다.** `init`, `fini`, `enter`, `leave`, `wakeup`, `setHalt`, `ioAdd`, `ioMod`, `ioDel`, 훅, 타이머, 모달 루프를 같은 이름과 인자로 씁니다.
- **루프 구조가 같습니다.** 타이머 실행 → 대기 시간 계산 → 잠금 풀고 대기 → 잠금 잡고 콜백 실행 순서입니다.
- **콜백 형태가 같습니다.** I/O 콜백은 두 환경 모두 `epoll_event*`를 받습니다. Windows에는 libex2가 같은 이름의 호환 구조체를 정의해 둡니다(`excompat.h`).
- **감시 대상 타입을 감춥니다.** `ExIoFd`가 Linux에서는 `int`(fd), Windows에서는 `HANDLE`입니다. `ExEvent`는 양쪽 모두 `ExIoFd`로 변환되므로 `ioAdd(this, &C::onEv, myEvent)`가 그대로 컴파일됩니다.
- **잠금과 깨우기 모델이 같습니다.** 재귀 뮤텍스, 대기 중에 풀리는 잠금, 깨우기 이벤트를 씁니다.
- **메시지 큐가 같습니다.** `ExEmitMessage`는 양쪽 모두 libex2 내부 큐(`exMsgList`)에 넣고 `exWatchDisp`를 깨웁니다.

### 차이점

![Linux는 일반 fd와 내부 timerfd·evWake를, Windows는 HANDLE과 메시지를 기다립니다. 등록한 I/O 콜백은 ExNotify 형식을 사용합니다.](img/libex2-04-02-wait-sources.svg)

| 항목 | Linux | Windows |
| --- | --- | --- |
| I/O 대기 구현 | [exwatch.cpp](../../../libex2/exwatch.cpp) | [exwatch_w32.cpp](../../../libex2/exwatch_w32.cpp) |
| 대기 함수 | `epoll_wait()` + `timerfd`로 대기 시간 지정 (ppoll, epoll_pwait2 방식도 컴파일 옵션으로 있음) | `MsgWaitForMultipleObjectsEx()` (Win32 윈도우 메시지가 와도 깨어남) |
| 감시 대상 | fd: 장치, 소켓, 파이프, FIFO, eventfd, X 서버 연결 등 | 대기 가능한 HANDLE: Event, 변경 알림, 프로세스, 스레드 등 |
| 등록 수 | 기본 epoll 구성에서는 `max_iomux` 256개 중 `timerfd`와 `evWake`를 제외한 254개를 앱에서 사용 | `max_iomux` 대신 `MAXIMUM_WAIT_OBJECTS - 1` 적용. 일반적으로 `evWake`를 포함해 63개 |
| `events` 인자 | `EPOLLIN`, `EPOLLET` 등을 그대로 epoll에 전달 | 무시됨 (HANDLE이 신호 상태인지만 봄. 콜백에는 항상 `EPOLLIN`) |
| 콜백의 `ev->data` | `ev->data.fd` (int) | `ev->data` (HANDLE) |
| I/O 콜백의 `Ex_Remove` | 그 fd 등록을 자동 해제 | 그 HANDLE 등록을 자동 해제 |
| 이미 등록한 대상에 `ioAdd()` | 중복 등록을 거부하고 `false` 반환 | 기존 HANDLE의 콜백을 교체하고 `true` 반환 |
| 다른 스레드에서 `ioAdd` | epoll에 즉시 반영 | 대기 중인 HANDLE 배열은 다음 대기부터 반영되므로 `wakeup()` 필요 |
| 시간 (`ExGetTickCount`) | `CLOCK_MONOTONIC` 기반, µs 단위 | `GetTickCount64()` × 1000, 실제 해상도는 시스템 틱에 따름 |
| 깨우기 이벤트 (`ExEvent`) | `eventfd` 카운터. 신호가 없으면 읽을 때 대기 | 수동 리셋 Event와 잠금으로 보호한 카운터. 읽을 때 신호를 기다리지 않음 |
| 뮤텍스 (`ExMutex`) | `pthread_mutex` + 조건 변수로 재귀 구현 | Win32 Mutex 객체 (커널 재귀) |
| 스레드 (`ExThread`) | `pthread_create` (스택 크기 지정, 우선순위는 미구현) | `CreateThread`, `getPriority()` / `setPriority()` |
| 메시지 꺼내기 (`ExPeekMessage`) | libex2 내부 큐만 확인 | 내부 큐를 먼저 보고, 비었으면 Win32 메시지 큐(`PeekMessage`) |
| `PostMessage` | libex2가 제공하는 호환 함수 (내부 큐에 넣고 깨움) | Win32 API 그대로 (윈도우의 Win32 메시지 큐) |
| GUI 입력 경로 | X 연결 fd나 `/dev/input` fd를 `ioAdd`로 감시 → 메시지로 변환 | Win32 윈도우 프로시저로 들어옴 |

> 공통 코드에서 이미 등록한 대상의 콜백을 바꿀 때는 [`ioMod()`](../../refdoc/ko/api/ExWatch.md#iomod)를 써주세요. Windows의 [`dispatch()`](../../../libex2/exwatch.cpp)는 내부 큐에서 좌표와 취소 표시를 포함한 `ExMsg`를 먼저 꺼냅니다. 내부 큐가 비었을 때만 `PeekMessageW()`로 Win32 메시지를 확인합니다.

## 5. 동기화 규칙과 패턴

### 5.1 다른 Watch의 데이터 다루기: enter / leave

```cpp
void Worker::post(int job) {   // 어느 스레드에서든 호출 가능
    {
        ExAutoLock lock(mutex);  // Worker의 Watch 잠금
        jobs.push_back(job);
    }                            // 범위를 벗어나면 잠금 해제
    evJob.signal();            // Worker 깨우기
}
```

[`ExAutoLock`](../../../libex2/exevent.h)은 생성할 때 `lock()`, 소멸할 때 `unlock()`을 호출합니다. `ExWatch`를 상속한 Worker 내부에서는 `mutex`에 직접 접근할 수 있습니다. 잠금 구간은 짧게 유지해주세요. 다른 스레드에서 이 잠금을 보유하는 동안 Worker는 새 콜백을 시작할 수 없습니다.

### 5.2 깨우기: ExEvent, wakeup, 메시지

| 방법 | 쓰는 경우 |
| --- | --- |
| `ExEvent::signal()` + `ioAdd` | "이 일이 생겼다"를 특정 콜백으로 받고 싶을 때 |
| `watch.wakeup()` | 특정 콜백 없이 루프를 한 번 돌게 하고 싶을 때 (Windows에서 다른 스레드가 `ioAdd`한 뒤 등) |
| `ExPostMessage()`, `ExEmitMessage()` | GUI 스레드에 알릴 때. 대상의 수명을 확인하려면 `ExPostMessage(msg, life)` 사용 |
| `setHalt()` | 그 Watch의 루프를 끝낼 때 |

`signal()`을 여러 번 호출해도 콜백 한 번에 신호가 합쳐질 수 있습니다. 신호를 받은 쪽에서 `uint64 count = 0;`을 준비하고 `getEvent(&count)`로 누적 횟수를 읽거나, 작업 큐를 따로 관리하면 `reset()`으로 신호만 비워주세요. Linux에서 아직 신호가 없을 때 `reset()`을 호출하면 대기할 수 있습니다.

### 5.3 다른 Watch에서 실행되는 타이머

타이머는 `init()`에 지정한 Watch에서 실행됩니다. `start()`는 그 Watch의 잠금을 잡고 타이머를 넣으며, 가장 먼저 만료되는 타이머를 추가하면 Watch를 깨웁니다. 만료 시각은 호출 시점의 `ExGetTickCount()`를 밀리초 단위로 내림한 뒤 `initial`을 더해 정합니다. 루프가 마지막으로 저장한 `getTick()` 값이 오래됐더라도 영향을 받지 않습니다.

콜백 안에서 `stop()`을 부르면 다음 반복 예약도 취소됩니다. `initBound()`로 수신자의 수명을 연결한 경우 콜백과 수신자의 파기 처리는 같은 Watch에서 실행해주세요.

```cpp
wdtimer.init(&gWatchDev, this, &Watchdog::on_alive);   // gWatchDev 스레드에서 실행
wdtimer.start(1000U, 1000U);
```

### 5.4 교착 상태 피하기

A Watch의 콜백 안에서 `B.enter()`를 하고, 동시에 B Watch의 콜백 안에서 `A.enter()`를 하면 서로 기다리며 멈춥니다. 다음 원칙을 지켜주세요.

- Watch 사이의 `enter()`는 **한 방향으로만** 합니다. 예를 들어 GUI → 작업 스레드 방향만 허용합니다.
- 반대 방향 알림은 `ExEvent`나 메시지로 보내고, 받는 쪽이 자기 콜백에서 처리하게 합니다.
- 디버그 빌드(`DEBUG`)의 [`ExMutex::lock()`](../../../libex2/exevent.cpp)은 잠금 획득을 반복해서 시도한 뒤 실패하면 로그를 남깁니다. Linux에서 이미 다른 스레드가 소유한 Watch를 기다리는 `pthread_cond_wait()`에는 시간 제한이 없습니다.

## 6. 예제 1: 작업 스레드 (Windows/Linux 공용)

메인 스레드가 100ms마다 작업을 보내고, 작업 스레드가 처리한 뒤 결과를 알리는 예제입니다. 타이머는 **메인 Watch**에 등록합니다. Worker는 `evJob` 신호를 받아 자기 큐를 비우고 `evDone`을 보냅니다. GUI 없이 동작하므로 메인 루프로 `process()`를 씁니다.

![Main이 Worker 큐에 작업을 넣고 evJob으로 깨우면 Worker가 제곱을 계산하고 evDone을 보냅니다. Main은 완료 횟수가 3 이상이면 종료합니다.](img/libex2-04-03-worker.svg)

```cpp
#include "ex.h"
#include <deque>
#include <cstdio>

static ExWatch gMain("Main");
static ExEvent evDone;                           // Worker → Main 알림

// 작업 스레드: 작업 큐 + "작업 있음" 이벤트
class Worker : public ExWatch {
public:
    ExEvent evJob;                               // Main → Worker 알림
    std::deque<int> jobs;                        // Worker의 mutex로 보호
    int done = 0;                                // Worker의 mutex로 보호
    Worker() noexcept : ExWatch("Worker") {}
    bool init() {
        hookStartup = ExHookProc(this, &Worker::startup);
        return ExWatch::init(16UL);              // 새 스레드 시작 (스택 1MB)
    }
    uint32 startup(uint32) {                     // Worker 스레드에서 실행
        ioAdd(this, &Worker::onJob, evJob);
        return 0U;
    }
    uint32 onJob(epoll_event*) {                 // Worker 스레드, mutex를 잡은 상태
        evJob.reset();
        while (!jobs.empty()) {
            int j = jobs.front(); jobs.pop_front();
            printf("[worker] job %d -> %d\n", j, j * j);
            done++;
        }
        evDone.signal();                         // Main 깨우기
        return Ex_Continue;
    }
    void post(int j) {                           // 다른 스레드에서 호출
        {
            ExAutoLock lock(mutex);              // Worker의 큐 잠금
            jobs.push_back(j);
        }
        evJob.signal();                          // Worker 깨우기
    }
};
static Worker gWorker;

static uint32 onDone(void*, const epoll_event*) { // Main 스레드
    evDone.reset();
    gWorker.enter();                             // Main → Worker 방향으로만 enter
    const int n = gWorker.done;
    gWorker.leave();
    printf("[main] done=%d\n", n);
    if (n >= 3) {
        gMain.setHalt();                         // Main 루프 종료
    }
    return Ex_Continue;
}

int main(int argc, char* argv[]) {
    ExInitProcess(&gMain, argv[0]);              // GUI 앱이면 ExApp::init()
    gMain.init(16UL, 0UL);                       // 스택 0: 현재 스레드에서 감시 목록만 준비
    gMain.enter();

    evDone.init();
    gWorker.evJob.init();                        // Worker 시작 전에 만들어 둠
    gMain.ioAdd(&onDone, nullptr, evDone);
    gWorker.init();

    static ExTimer tPost;                        // Main 타이머: 100ms마다 작업 전송
    tPost.init(&gMain, [](void*, ExTimer* t, ExCbInfo*)->uint32 {
        gWorker.post(static_cast<int>(++t->u32[0]));
        return (t->u32[0] >= 3U) ? Ex_Remove : Ex_Continue;   // 3번 보내고 정지
    }, nullptr);
    tPost.start(100U, 100U);

    gMain.process();                             // setHalt()까지 루프 (GUI 앱이면 ExMainLoop())

    gWorker.fini();                              // Worker halt + join
    tPost.fini();
    gMain.leave();
    gMain.fini();
    evDone.fini();
    gWorker.evJob.fini();
    ExFiniProcess();
    printf("[main] exit\n");
    return 0;
}
```

Linux x86-64에서 위 예제를 `/tmp/worker.cpp`로 저장하고 X11용 디버그 정적 라이브러리가 있는 `extk-1.2`에서 실행해주세요. 이 예제는 윈도우를 열지 않습니다.

```sh
g++ -std=c++17 -DCONF_X11 -Ilibex2 /tmp/worker.cpp out/dbg/libex2_x11_x64.a \
    $(pkg-config --cflags --libs cairo x11 libpng libjpeg freetype2) -pthread -o /tmp/worker
/tmp/worker
```

다음은 라이브러리의 디버그 로그를 제외한 실행 결과입니다. Worker가 한 번에 여러 작업을 처리하면 누적 완료 수가 한 번에 늘 수 있습니다.

```text
[worker] job 1 -> 1
[main] done=1
[worker] job 2 -> 4
[main] done=2
[worker] job 3 -> 9
[main] done=3
[main] exit
```

> - `ExInitProcess()`로 등록한 메인 스레드의 `joinable`은 거짓입니다. `leave()`와 `fini()`를 차례로 호출하면 됩니다. `tid`나 `hThread`를 직접 수정할 필요가 없습니다.
> - [`ioDel()`](../../../libex2/exwatch.h)은 종료 표시가 설정된 뒤에는 `false`를 반환합니다. 예제에서는 두 Watch의 `fini()`가 감시 목록을 정리한 뒤 이벤트를 닫습니다.
> - 실행 결과는 Linux에서 확인했습니다. Windows에서도 같은 공개 API를 사용하며, HANDLE 대기는 [`exwatch_w32.cpp`](../../../libex2/exwatch_w32.cpp)에서 처리합니다.
> - `evJob`은 Worker 스레드를 시작하기 **전에** 만들어 둡니다. 그래야 Worker가 시작되기 전에 `post()`가 불려도 신호가 사라지지 않습니다.

## 7. 예제 2: appdemo의 Watch 구성

[appdemo의 헤더](../../../appdemo/src/watch.h)에 선언된 네 종류 가운데 [시작 코드](../../../appdemo/src/appdemo.cpp)가 실행하는 Watch는 **Gui, Dev, Map 세 개**입니다.

| Watch | 만드는 법 | 하는 일 |
| --- | --- | --- |
| `WatchApp` ("Gui") | `ExWatch::init(16, 0)`, 메인 스레드 | GUI 메시지와 그리기. Linux에서는 표준 입력과 명령 FIFO, X11 연결 또는 fb0 터치 장치도 감시 |
| `WatchDev` ("Dev") | 훅 3개와 `ExWatch::init(16, 32MB)` | 보조 루프. Linux에서 [워치독 장치 설정](../../../appdemo/src/wdmgr.cpp)에 성공하면 1초 주기 타이머 실행 |
| `WatchMap` ("Map") | 기본 `init()` | [`timerTest`](../../../appdemo/src/view/wndmain.cpp)를 1ms 뒤 처음 호출하고 1초마다 반복 |
| `WatchNet` ("Net") | Linux에서 객체만 생성 | `init()`을 호출하지 않아 스레드가 시작되지 않음 |

### 메인 Watch: 스레드 없이 초기화하고 잠가 두기

Linux의 [`WatchApp::startup()`](../../../appdemo/src/watch.cpp)은 감시 목록을 초기화하고 표준 입력을 등록한 뒤 `open_fifo()`를 부릅니다. X11 빌드에서는 다음과 같이 **GUI 스레드**에 X 연결을 등록합니다.

```cpp
#ifdef CONF_X11
if (!ExApp::initX11(this) ||
    !ioAdd(&onXeventSample, this, ConnectionNumber(ExApp::x11.display))) {
    return false;
}
#endif
```

Xlib가 이미 읽어 둔 이벤트는 연결 fd에 새 신호가 없어도 남아 있을 수 있습니다. `LcdOut::onFlush()`에서는 갱신 영역이 비었을 때도 `onXeventSample(exWatchDisp, nullptr)`을 호출해 버퍼를 확인합니다. fb0 빌드에서는 GUI Watch에 입력 장치 fd를 등록합니다.

### 보조 Watch의 훅

`WatchDev::init()`은 `hookStartup`, `hookProcess`, `hookCleanup`을 설정하고 보조 스레드를 시작합니다. `process()`는 기본 `ExWatch::process()`를 사용합니다. X 연결의 등록과 해제는 모두 `WatchApp`이 맡습니다.

### 종료 순서

```text
ExMainLoop() 반환
→ mainWnd가 남아 있으면 destroy(), ExApp::collect()
→ gWndMain 객체 정리
→ stopTouchRecord()     // Linux에서 터치 녹화 중지
→ gWatchdog.fini()       // Linux에서 Dev 스레드의 워치독 타이머 정지
→ gLcdOut.fini()         // Linux에서 화면 출력 자원 해제
→ gWatchMap.fini()       // halt + join
→ gWatchDev.fini()       // 보조 스레드 종료 대기
→ gWatchApp.cleanup()    // 입력 감시 해제, Linux에서는 X11 또는 장치와 FIFO 정리
→ finiRes(), saveEnv()
```

보조 Watch의 `fini()`는 `setHalt(Ex_Halt)`로 깨운 뒤 스레드가 끝나기를 기다립니다. Linux에서 `LOG_BACKTRACE`를 켠 빌드는 종료 신호(`SIGTERM`)를 받으면 `gWatchApp.setHalt()`를 불러 같은 순서로 정리합니다.

## 8. 예제 3: 플랫폼별 감시 대상 등록

감시 대상을 여는 코드만 플랫폼별로 나누고, 등록과 콜백 형태는 같게 둡니다.

### Linux: fd

```cpp
// 터치 장치 (appdemo watch.cpp)
ev2dev_fd = open(EV2DEV_NAME, O_RDONLY | O_NONBLOCK);  // /dev/input/event2
// 장치 열기와 좌표축 검사에 성공한 뒤 등록
if (!ioAdd(this, &WatchApp::on_ev2dev, ev2dev_fd)) return false;

// WatchApp::open_fifo()에서 FIFO를 만든 후 등록하는 부분
app_fifo = open(APP_FIFO, O_RDWR | O_NONBLOCK | O_NOFOLLOW);
if (app_fifo >= 0 && !ioAdd(this, &WatchApp::on_cmdline, app_fifo, EPOLLIN))
    fini_fifo();

uint32 WatchApp::on_cmdline(const epoll_event* const ev) {
    if (ev->data.fd == app_fifo) { /* FIFO 읽기 */ }
    else { /* 표준 입력 읽기 */ }
    // 명령 분석 및 콜백 목록 호출 생략
    return Ex_Continue;
}
```

### Windows: HANDLE

```cpp
// appdemo wndmain.cpp initIomux()
hWakeupNoti = CreateEventW(nullptr, FALSE, FALSE, L"AppDemo");
exWatchLast->ioAdd([](void* d, const epoll_event* ev)->uint32 {
    dprint("hWakeupNoti signaled...\n");
    return 0U; }, (void*)NULL, hWakeupNoti);

hStorageNoti = FindFirstChangeNotificationW(L"\\", TRUE, FILE_NOTIFY_CHANGE_DIR_NAME);
exWatchLast->ioAdd([](void* d, const epoll_event* ev)->uint32 {
    dprint("hStorageNoti root fs changed...\n");
    FindNextChangeNotification(hStorageNoti);      // 다음 알림 다시 요청
    return 0U; }, (void*)NULL, hStorageNoti);
```

[`WndMain::initIomux()`](../../../appdemo/src/view/wndmain.cpp)는 `CreateEvent`와 `FindFirstChangeNotification`을 사용합니다. 위 코드는 유니코드용 `W` 함수를 명시한 형태입니다. appdemo는 1초 주기 타이머를 다섯 번 호출할 때마다 `SetEvent(hWakeupNoti)`로 외부 신호를 흉내 냅니다.

### 공용으로 쓰려면

- 콜백 안에서 `ev->data`를 읽지 말고, **감시 대상마다 콜백을 따로** 등록해주세요. 어느 대상인지 콜백 자체가 알게 됩니다.
- Watch끼리 신호를 주고받을 때는 `ExEvent`를 써주세요. 양쪽에서 같은 코드로 `ioAdd`할 수 있습니다.
- Windows에서는 HANDLE 상태를 직접 되돌려야 하는 경우가 있습니다. 수동 리셋 Event라면 `ResetEvent`, 변경 알림이라면 `FindNextChangeNotification`을 불러주세요. 그러지 않으면 콜백이 계속 호출됩니다. `ExEvent`는 `reset()`이 이 일을 합니다.

## 9. 주의할 점과 알려진 문제

![fd 7을 해제하고 다시 등록하면 이전 일련번호 41의 이벤트는 새 일련번호 42와 일치하지 않아 건너뜁니다.](img/libex2-04-04-fd-reuse.svg)

[Linux의 epoll 경로](../../../libex2/exwatch.cpp)는 한 번에 여러 이벤트를 받을 수 있습니다. 첫 콜백이 다른 fd를 닫고 같은 번호로 새 대상을 등록하면 아직 처리하지 않은 이벤트가 이전 등록에 속할 수 있습니다. `makeWatchEvent()`는 일련번호와 fd를 묶어 저장합니다. 콜백 호출 전과 `Ex_Remove` 처리 직전에 이 값을 현재 등록과 비교합니다.

| 항목 | 내용 |
| --- | --- |
| 메인 Watch 종료 | `init(…, 0)`으로 준비한 Watch도 `fini()`로 정리해주세요. 보조 스레드를 종료할 때는 그 스레드에 필요한 잠금을 먼저 해제해주세요. |
| `process()` 전 잠금 | `process()`, `ExMainLoop()`는 그 Watch를 `enter()`한 상태에서 불러야 합니다. 대기할 때 `leave()`와 `enter()`를 하기 때문입니다. |
| I/O 콜백의 `Ex_Remove` | 두 플랫폼 모두 감시 등록만 해제합니다. fd나 HANDLE은 소유자가 닫습니다. Linux epoll은 등록별 식별자로 같은 fd에 남은 이전 이벤트를 거릅니다. Windows에서는 콜백 안에서 같은 HANDLE을 재등록하고 `Ex_Remove`를 반환하면 새 등록도 지워질 수 있습니다. |
| Windows 등록 한도 | 메시지 대기용 한 자리와 내부 깨우기 이벤트를 빼면 일반적으로 사용자 HANDLE 62개를 등록할 수 있습니다. |
| Windows 시간 해상도 | `GetTickCount64()` 값을 µs 단위로 바꿔도 실제 해상도는 그대로입니다. 짧은 주기에는 오차가 생길 수 있습니다. |
| Linux 스레드 우선순위 | `ExThread`의 우선순위 설정은 Linux에서 아직 구현되지 않았습니다. 필요하면 `pthread_setschedparam(watch.id(), …)`을 직접 불러주세요. appdemo에 예시가 주석으로 있습니다. |
| `exWatchLast` | 이름과 달리 현재는 메인 Watch를 가리킵니다. 다른 Watch에서 타이머를 돌리려면 `ExTimer::init(&myWatch, …)`처럼 명시해주세요. |
| 교착 상태 | Watch 사이의 `enter()`는 한 방향으로만 해주세요 (5.4). |

## 마치며

데이터마다 뮤텍스를 따로 두지 않고 그 데이터를 가진 Watch의 잠금 하나로 보호하므로 잠금 순서를 따져야 하는 곳이 줄어듭니다. 같은 API가 Windows와 Linux에서 거의 그대로 동작해 장치 입력과 통신 스레드를 한 벌의 코드로 관리할 수 있습니다.

다음 글에서는 바뀐 영역만 골라 그리는 `ExRender`를 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/exwatch.h`, `exwatch.cpp`, `exwatch_w32.cpp`, `exevent.cpp`, `exthread.cpp`)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [[libex2-02] extk appdemo 예제 사용법 (extk 1.2)](libex2-02.md)
- [[libex2-03] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-03.md)
- 라이선스: GPL-2.0+
