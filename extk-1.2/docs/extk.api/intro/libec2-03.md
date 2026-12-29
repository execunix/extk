# [libec2-03] ExWatch 이벤트 루프와 플랫폼별 대기

[English](en/libec2-03.md)

[전체 목록](README.md) · 게시글 03 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=3) · [블로그 원문](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) · [이전 글](libec2-02.md) · [다음 글](libec2-04.md)

## 개요

**ExWatch**는 스레드 하나에 이벤트 루프 하나와 뮤텍스 하나를 묶은 클래스입니다. 타이머와 파일·핸들 감시, 다른 스레드가 맡긴 작업을 그 스레드 안에서 차례로 실행합니다. 같은 API로 Linux의 epoll과 Windows의 핸들 대기를 모두 사용하므로 장치 입력과 통신 코드를 두 환경에서 함께 쓸 수 있습니다.

이 글에서는 루프가 언제 잠금을 풀고 무엇을 기다리는지, 두 운영체제에서 달라지는 점은 무엇인지 살펴봅니다. 윈도우 메시지와 화면 갱신까지 처리하는 GUI 루프는 [libex2-03](libex2-03.md)에서 확인하면 됩니다.

**핵심 요약**

- 같은 워치에 등록한 콜백은 한 스레드에서 차례로 실행되고, 운영체제에서 대기하는 동안에만 잠금이 풀립니다.
- 루프는 만료된 타이머를 먼저 처리한 뒤, 다음 만료 시각까지만 I/O를 기다립니다.
- `ioAdd()`와 콜백의 형태는 두 운영체제에서 같습니다. 감시할 수 있는 대상과 등록 수, 시간 해상도는 다릅니다.

**목차**

1. [동기화 모델](#1-동기화-모델)
2. [구성 요소](#2-구성-요소)
3. [기본 루프](#3-기본-루프)
4. [API 정리](#4-api-정리)
5. [Linux와 Windows의 차이](#5-linux와-windows의-차이)
6. [감시 대상 등록하기](#6-감시-대상-등록하기)
7. [주의할 점과 알려진 문제](#7-주의할-점과-알려진-문제)

## 1. 동기화 모델

`ExWatch`의 기본 루프는 타이머와 I/O 콜백을 실행할 때 워치의 뮤텍스를 잡고, 운영체제에 대기를 요청할 때 잠금을 풉니다.

- 같은 워치에 등록한 콜백은 한 스레드에서 차례로 실행됩니다.
- 다른 스레드가 `enter()`에 성공하면 `leave()`까지 같은 뮤텍스로 보호하는 데이터를 독점합니다. 잠금 획득만으로 상대 스레드가 대기 함수 안에 있는지는 알 수 없습니다.
- 대기 중인 워치에 작업을 맡기려면 워치를 깨워야 합니다. `post()`, `ExEvCnt::signal()`, `wakeup()`이 그 역할을 합니다.

객체 하나가 자기 스레드와 잠금을 함께 가지는 모니터(monitor) 구조와 같습니다. 데이터마다 뮤텍스를 따로 두지 않고 데이터를 관리하는 워치의 뮤텍스 하나로 보호합니다.

## 2. 구성 요소

[`ExWatch`](../../../libex2/excu/exwatch.h)는 `ExThread`를 상속하며 다음을 가집니다.

| 구성 요소 | 역할 |
| --- | --- |
| `mutex` (`ExMutex`) | 재귀 잠금 뮤텍스. `enter()` / `leave()` |
| `iomuxmap` | 감시 대상(fd 또는 HANDLE)과 알림 콜백(`ExCallback`) 목록. 대기 함수가 여기 있습니다. |
| `timerset` | 만료 시각 순으로 예약을 관리하는 침입형 레드블랙 트리 |
| `evWake` (`ExEvCnt`) | 대기 중인 루프를 깨우는 이벤트. `init()` 때 자동 등록 |
| `halt` | 종료 표시. `Ex_Halt`가 들어가면 루프를 빠져나옴 |
| `hookStartup` / `hookProcess` / `hookCleanup` | 스레드 시작, 루프, 종료 단계에서 부를 함수 (`ExHookProc`) |
| 게시 큐 | 콜백과 데이터의 주소를 보관하고 게시 순서대로 호출합니다. 기본 용량은 64칸입니다. |

## 3. 기본 루프

새 스레드에서 실행하는 워치는 [`proc()`](../../../libex2/excu/exwatch.cpp)에서 다음 순서로 동작합니다. 훅의 반환값은 루프를 중단하는 조건으로 사용하지 않습니다.

```text
proc()
  enter()                                // 이후 대기 구간을 빼고 계속 잠금 유지
  hookStartup(Startup)                   // 스레드 안에서 초기화 (ioAdd 등)
  hookProcess(Process)                   // 기본값: process()
     while (!ExIsHalt(getHalt())) {
        if (timerset.empty()) { iomuxmap.invoke(); continue; }
        tickCount = ExGetTickCount()
        timerset.invoke(tickCount, 64U)  // 한 번에 최대 64개
        if (ExIsHalt(getHalt())) break
        waittick = timerset.waitAt(ExGetTickCount())  // µs
        iomuxmap.invoke(waittick)
            leave()                      // ← 여기서만 잠금이 풀림
            epoll_wait / WaitForMultipleObjects (최대 waittick)
            enter()
            신호가 온 fd/HANDLE의 콜백 실행
     }
  hookCleanup(Cleanup)                   // 스레드 안에서 종료 처리
  leave()
```

`timerset.invoke()`는 만료된 타이머를 최대 64개까지 호출합니다. [`TimerSet::waitAt()`](../../../libex2/excu/extimer.cpp)은 다음 만료까지 남은 시간을 계산합니다. 이미 만료됐으면 0을, 타이머가 없거나 60초 이상 남았으면 60,000,000µs를 반환합니다.

`evWake`에 신호가 들어오면 [`onWake()`](../../../libex2/excu/exwatch.cpp)가 카운터를 비우고 `drainPosts()`를 호출합니다. 기본 설정에서는 한 번에 게시 작업을 최대 64건 처리합니다. 처리 한도에 이르기 전에는 8건마다 타이머 만료 여부를 확인합니다. 만료된 타이머가 있으면 루프로 제어를 돌려주고, 남은 작업이 있으면 워치를 다시 깨웁니다. `postBatch()`가 한 묶음을 모두 받아도 실행은 여러 회차로 나뉠 수 있습니다.

## 4. API 정리

| API | 설명 |
| --- | --- |
| `ExWatch(const char* name)` | 생성자. `name`은 로그에 쓰임 |
| `bool init(max_iomux = 256, stacksize = 1048576)` | 감시 목록과 깨우기 이벤트를 준비하고 스레드를 시작합니다. `stacksize`가 0이면 새 스레드를 만들지 않고 `ExThread::self()`가 이 워치일 때만 초기화합니다. Main Watch는 먼저 `ExInitProcess()`로 등록합니다. |
| `bool init(store, stacksize = 1048576)` | 호출자가 준비한 I/O 슬롯과 게시 큐를 사용합니다. `fini()`가 성공할 때까지 `store`를 같은 주소에 유지해주세요. |
| `bool fini()` | 직접 생성한 join 가능한 스레드만 종료 요청 후 join하고 감시 자원을 정리 |
| `bool enter()` / `bool leave()` | 워치 뮤텍스 잠금 / 해제 (재귀 가능) |
| `bool wakeup()` | 대기 중인 루프를 깨움 (`evWake` 신호) |
| `uint32 setHalt(r = Ex_Halt)` / `getHalt()` | 종료 표시 설정 / 조회. 인자 없이 `setHalt()`를 호출하면 대기 중인 워치도 깨웁니다. |
| `uint64 getTick()` / `uint32 getTickMs()` | 루프가 마지막으로 갱신한 시각 (µs / ms) |
| `ioAdd(callback, fd, events)` | 소유자가 준비한 `ExCallback`을 등록합니다. 실행할 때 `ExWatch*`와 `const epoll_event*`를 받습니다. |
| `post(callback, payload)` / `postBatch(items, count)` | 콜백과 데이터의 주소를 다른 워치에 보냅니다. 공간이 부족하면 `false`를 반환합니다. 묶음은 전부 받거나 전부 거절합니다. |
| `setPostBudget(n)` / `setTimerCheckInterval(n)` | 초기화 전에 한 차례에 처리할 최대 게시 건수(기본 64건)와 타이머 확인 간격(기본 8건)을 정합니다. 각각 1~64건을 지정할 수 있습니다. |
| `postOverflows()` | 공간 부족으로 거절한 게시 요청 수를 반환합니다. 묶음은 한 건으로 셉니다. |
| `ioMod(...)` / `ioDel(fd)` | 콜백이나 이벤트 변경 / 등록 해제 |
| `uint32 process(hook)` | [기본 루프](#3-기본-루프). 호출 전 `enter()` 상태여야 함 |
| `hookStartup`, `hookProcess`, `hookCleanup` | 단계별 훅 (`ExHookProc(this, &C::f)`, `uint32 f(uint32 hook)`) |
| `static uint64 tickAppLaunch` | 프로그램 시작 시각 (µs) |

[`ExWatch::Storage<32, 8>`](../../refdoc/ko/api/ExWatch.md#init)은 내부 항목을 포함한 I/O 슬롯 32개와 게시 큐 8칸, Linux 대기 배열을 확보합니다. 실행 중인 워치마다 전용 저장소가 필요합니다. 큐 용량은 1~64 범위에서 2의 거듭제곱으로 정합니다. 이 배열에는 힙을 쓰지 않습니다. 스레드 생성이나 앱 코드에서는 메모리를 할당할 수 있습니다.

명령을 보낼 때는 매번 `post()`의 반환값을 확인해주세요. 주기적으로 최신 상태만 읽어 표시할 때는 [`ExWatch::Latest<T>`](../../refdoc/ko/api/ExWatch.md#post)를 쓸 수 있습니다. 뮤텍스로 보호하는 값 한 개를 `publish()`로 덮어쓰고 `take()`로 꺼냅니다. `replacements()`는 읽기 전에 덮어쓴 횟수를 셉니다. 값을 써도 워치를 깨우지 않습니다.

## 5. Linux와 Windows의 차이

### 공통점

- **API가 같습니다.** `init`, `fini`, `enter`, `leave`, `wakeup`, `setHalt`, `ioAdd`, `ioMod`, `ioDel`, `post`, 훅과 타이머를 같은 이름과 인자로 씁니다.
- **루프 구조가 같습니다.** 타이머 실행 → 대기 시간 계산 → 잠금 풀고 대기 → 잠금 잡고 콜백 실행 순서입니다.
- **콜백 형태가 같습니다.** I/O 콜백은 두 환경 모두 `const epoll_event*`를 받습니다. Windows에서는 [excompat.h](../../../libex2/excu/excompat.h)에 정의한 호환 구조체를 사용합니다.
- **감시 대상 타입을 감춥니다.** `ExIoFd`가 Linux에서는 `int`(fd), Windows에서는 `HANDLE`입니다. `ExEvCnt`는 양쪽 모두 `ExIoFd`로 변환되므로 `ioAdd(handler, evcnt)`가 그대로 컴파일됩니다.
- **잠금과 깨우기 모델이 같습니다.** 재귀 뮤텍스, 대기 중에 풀리는 잠금, 깨우기 이벤트를 씁니다.

### 차이점

| 항목 | Linux | Windows |
| --- | --- | --- |
| I/O 대기 구현 | [exwatch.cpp](../../../libex2/excu/exwatch.cpp) | [exwatch_w32.cpp](../../../libex2/excu/exwatch_w32.cpp) |
| 대기 함수 | `epoll_wait()`와 `timerfd` 사용. 구성에 따라 `ppoll()` 또는 `epoll_pwait2()`도 사용 | `WaitForMultipleObjects()` |
| 감시 대상 | fd: 장치, 소켓, 파이프, FIFO, eventfd, X 서버 연결 등 | 대기 가능한 HANDLE: Event, 변경 알림, 프로세스, 스레드 등 |
| 등록 수 | 기본 epoll 구성에서는 `max_iomux` 256개 중 `timerfd`와 `evWake`를 제외한 254개를 앱에서 사용 | `max_iomux`와 `MAXIMUM_WAIT_OBJECTS` 중 작은 값. `libec2`에서 `evWake`를 포함해 최대 64개 |
| `events` 인자 | `EPOLLIN`, `EPOLLET` 등을 그대로 epoll에 전달 | 무시됨 (HANDLE이 신호 상태인지만 봄. 콜백에는 항상 `EPOLLIN`) |
| 콜백의 `ev->data` | `ev->data.fd` (int) | `ev->data` (HANDLE) |
| I/O 콜백의 `Ex_Remove` | 그 fd 등록을 자동 해제 | 그 HANDLE 등록을 자동 해제 |
| 이미 등록한 대상에 `ioAdd()` | 중복 등록을 거부하고 `false` 반환 | 중복 등록을 거부하고 `false` 반환 |
| 다른 스레드에서 `ioAdd` | epoll에 즉시 반영 | 대기 중이면 등록 코드가 `wakeup()`을 호출하고 다음 대기부터 HANDLE 배열에 반영 |
| 시간 (`ExGetTickCount`) | `CLOCK_MONOTONIC` 기반, µs 단위 | `QueryPerformanceCounter()` 값을 µs로 환산 |
| 깨우기 카운터 (`ExEvCnt`) | 앱이 만든 `eventfd`는 기본적으로 신호가 올 때까지 읽기에서 대기합니다. `ExWatch::init()`은 내부의 `evWake`에 `O_NONBLOCK`을 설정합니다. | 수동 리셋 Event와 잠금으로 보호한 카운터. 읽을 때 신호를 기다리지 않음 |
| 뮤텍스 (`ExMutex`) | 재귀형 `pthread_mutex` | `CRITICAL_SECTION` |
| 스레드 (`ExThread`) | `pthread_create` (스택 크기 지정, 우선순위는 미구현) | `CreateThread`, `getPriority()` / `setPriority()` |

> 공통 코드에서 이미 등록한 대상의 콜백을 바꿀 때는 [`ioMod()`](../../refdoc/ko/api/ExWatch.md#iomod)를 써주세요.

## 6. 감시 대상 등록하기

아래는 Linux에서 읽을 수 있는 파일 디스크립터를 한 번 감시하는 예입니다. 워치를 초기화한 뒤 그 워치의 스레드에서 등록하고, 입력이 들어오면 등록을 해제합니다. 파일 디스크립터 자체는 소유자가 닫아주세요.

```cpp
#include <excu2.h>

class WatchDev : public ExWatch {
public:
    WatchDev() : ExWatch("dev") {}
    ExCallback input{this, &WatchDev::onInput};
    uint32 onInput(ExWatch*, const epoll_event*) { return Ex_Remove; }
    bool watchOnce(int fd) {
        return ioAdd(input, fd, EPOLLIN);
    }
};
```

두 운영체제에서 함께 쓰는 코드는 다음과 같이 작성합니다.

- 콜백 안에서 `ev->data`를 읽지 말고, **감시 대상마다 콜백을 따로** 등록해주세요. 그러면 호출된 콜백만으로 어느 대상에 이벤트가 발생했는지 구분할 수 있습니다.
- 워치끼리 신호를 주고받을 때는 `ExEvCnt`를 써주세요. 양쪽에서 같은 코드로 `ioAdd`할 수 있습니다.
- Windows에서는 HANDLE 상태를 직접 되돌려야 하는 경우가 있습니다. 수동 리셋 Event라면 `ResetEvent`, 변경 알림이라면 `FindNextChangeNotification`을 불러주세요. 그러지 않으면 콜백이 계속 호출됩니다. `ExEvCnt`는 `reset()`이 이 일을 합니다.

앱에서 터치 장치, FIFO와 Windows 이벤트를 등록하는 코드는 [appdemo의 플랫폼별 감시 대상](appdemo-02.md#4-플랫폼별-감시-대상)에서 확인하면 됩니다.

## 7. 주의할 점과 알려진 문제

![fd 7을 해제하고 다시 등록하면 이전 일련번호 41의 이벤트는 새 일련번호 42와 일치하지 않아 건너뜁니다.](img/libec2-03-01-fd-reuse.svg)

[Linux의 epoll 경로](../../../libex2/excu/exwatch.cpp)는 한 번에 여러 이벤트를 받을 수 있습니다. 첫 콜백이 다른 파일 디스크립터를 닫고 같은 번호로 새 대상을 등록해도 이전 등록에 속한 이벤트가 남아 있을 수 있습니다. `IomuxMap::install()`은 일련번호와 슬롯 번호를 묶어 저장합니다. 대기 결과를 준비 목록에 넣을 때와 `Ex_Remove` 처리 직전에 이 값을 현재 등록과 비교합니다.

| 항목 | 내용 |
| --- | --- |
| Main Watch 종료 | `init(…, 0)`으로 준비한 Main Watch도 `fini()`로 정리해주세요. 보조 스레드를 종료할 때는 그 스레드에 필요한 잠금을 먼저 해제해주세요. |
| 루프 진입 전 잠금 | `process()`를 직접 호출할 때는 먼저 워치를 `enter()`로 잠급니다. 작업 스레드에서는 `proc()`이 잠금을 관리합니다. |
| I/O 콜백의 `Ex_Remove` | 두 플랫폼 모두 감시 등록만 해제합니다. fd나 HANDLE은 소유자가 닫습니다. 두 플랫폼 모두 등록별 식별자를 확인하므로 호출 중 같은 대상을 재등록하면 새 등록을 유지합니다. |
| Windows 등록 한도 | `libec2`는 64칸 중 한 칸을 깨우기에 쓰므로 앱에서 HANDLE을 최대 63개까지 등록할 수 있습니다. `libex2`에서 모달 루프를 허용한 워치는 메시지 큐에도 한 칸을 배정하므로 앱에서 최대 62개까지 등록할 수 있습니다. |
| Windows 시간 해상도 | 시계는 짧은 간격도 측정하지만 대기 함수에 넘기는 양수 시간은 밀리초로 올리므로 콜백이 늦게 실행될 수 있습니다. |
| Linux 스레드 우선순위 | `ExThread`의 우선순위 설정은 Linux에서 아직 구현되지 않았습니다. 필요하면 `pthread_setschedparam(watch.id(), …)`을 직접 불러주세요. |

## 마치며

루프가 잠금을 푸는 지점을 알면 다른 스레드가 언제 데이터를 바꿀 수 있는지 판단할 수 있습니다. 감시 대상마다 콜백을 따로 두면 콜백 안에서 운영체제별 이벤트 구조를 해석해 대상을 찾을 필요가 없습니다.

다음 글에서는 타이머와 신호를 이용해 두 워치가 작업과 결과를 주고받는 프로그램을 만듭니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excu/exwatch.h`, `exwatch.cpp`, `exwatch_w32.cpp`)
- [[libex2-03] ExWatch의 Windows와 Linux 이벤트 루프 및 동기화](libex2-03.md)
- [ExWatch 레퍼런스](../../refdoc/ko/api/ExWatch.md)
- 라이선스: MPL-2.0
