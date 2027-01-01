# [libec2-04] ExTimer와 ExEvCnt로 작업 스레드 연결하기

[English](en/libec2-04.md)

[전체 목록](README.md) · 게시글 04 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=4) · [블로그 원문](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) · [이전 글](libec2-03.md) · [다음 글](appcore-01.md)

## 개요

메인 스레드가 100 ms 간격으로 1, 2, 3을 보내면 작업 스레드가 제곱한 값 1, 4, 9를 출력합니다. 메인 스레드는 결과를 기다리며 멈추지 않고, 완료 신호를 받을 때마다 개수를 확인합니다.

이 글에서는 이 프로그램에 필요한 타이머, 신호와 잠금을 하나씩 살펴본 뒤 전체 코드를 실행합니다. 콜백이 실행되는 루프는 [libec2-03](libec2-03.md)에서 확인하면 됩니다.

**핵심 요약**

- `ExTimer`의 콜백은 `init()`에 지정한 워치의 스레드에서 실행됩니다. `initBound()`로 등록하면 수신자의 수명이 끝날 때 예약이 취소됩니다.
- 다른 스레드는 `enter()`와 `leave()`로 데이터를 보호하고, `ExEvCnt::signal()`, `post()`나 `wakeup()`으로 대기 중인 워치를 깨웁니다.
- 두 워치가 서로의 잠금을 기다리면 교착 상태에 빠질 수 있습니다. 워치 사이의 `enter()`는 한 방향으로만 호출합니다.

**목차**

1. [ExTimer로 시간 예약하기](#1-extimer로-시간-예약하기)
2. [수신자의 수명과 타이머](#2-수신자의-수명과-타이머)
3. [ExEvCnt, ExMutex와 ExAutoLock](#3-exevcnt-exmutex와-exautolock)
4. [다른 워치에 일 맡기기](#4-다른-워치에-일-맡기기)
5. [교착 상태 피하기](#5-교착-상태-피하기)
6. [예제: 작업 스레드](#6-예제-작업-스레드)
7. [ExThread](#7-exthread)

## 1. ExTimer로 시간 예약하기

`ExTimer`는 지정한 워치의 루프에서 실행됩니다. 지역 변수로도 사용할 수 있으나 필요한 기간 동안 객체를 유지해주세요. 복사와 이동은 금지됩니다. 워치보다 먼저 타이머를 정리해주세요.

| API | 설명 |
| --- | --- |
| `init(watch, f, data)` | 함수 콜백 `uint32 f(void*, ExTimer*, ExCbInfo*)` |
| `init(watch, obj, &Class::method [, object])` | 멤버 함수 콜백 |
| `initBound(watch, receiver, &Class::method)` | 수신자의 수명이 끝나면 자동 취소. 멤버 함수는 `ExTimer*`와 `ExCbInfo*`를 받음 |
| `initBound(watch, life, receiver, &Class::method)` | 별도로 지정한 수명 토큰이 만료되면 취소합니다. 수신자는 적어도 그때까지 살아 있어야 합니다. |
| `start(initial, repeat = 0)` | 밀리초 단위로 첫 만료와 반복 간격을 지정. `repeat`가 0이면 한 번만 실행 |
| `startUs(initial, repeat = 0)` | 지금부터 첫 만료까지의 시간과 반복 주기를 µs로 지정합니다. |
| `startAt(deadline, repeat = 0)` | `ExGetTickCount()` 기준의 절대 만료 시각과 반복 주기를 µs로 지정합니다. |
| `isActive()` | 예약 여부 확인. 콜백 실행에 앞서 타이머 큐에서 빠짐 |
| `stop()` / `fini()` | 현재 예약과 반복 취소 / 예약 취소 후 워치와 수명 연결을 해제 |
| `tick()` | 워치가 마지막으로 갱신한 틱(µs) |
| `object`, `u64[4]` / `u32[8]` / `ptr[4]` | 연결 객체와 32바이트 사용자 데이터 |

`watch`가 `nullptr`이면 `exWatchLast`를 사용합니다. `start()`의 첫 만료 시각은 `ExGetTickCount()`를 밀리초로 내림한 뒤 `initial`을 더해 계산합니다. 콜백에서 `stop()`을 부르거나 `Ex_Remove` 또는 `Ex_Break`를 반환하면 자동 반복을 멈춥니다. 콜백에서 `start()`로 다시 예약하면 새 예약을 따릅니다. `initBound()`로 등록한 수신자의 파기와 콜백은 같은 워치에서 처리합니다.

`startUs()`와 `startAt()`은 초기화나 수신자 연결이 없거나 시각이 범위를 벗어나면 `false`를 반환합니다. 예약 요청을 거절해도 기존 예약은 유지합니다. 주기와 현재 시각부터 만료 시각까지의 차이는 각각 2⁶²µs 미만이어야 합니다.

반복 타이머가 한 주기 이상 늦어지면 시작 함수에 따라 [다음 만료 시각](../../../libex2/excu/extimer.cpp)이 달라집니다. `startUs()`와 `startAt()`은 지난 주기를 건너뛰고 원래 주기에 맞춰 다음 만료를 예약합니다. `start()`는 워치가 만료를 확인한 시각에서 1 µs 뒤로 예약합니다. 실제 호출 시각은 운영체제와 다른 콜백의 실행 시간에 따라 달라집니다.

### 다른 워치에서 실행되는 타이머

타이머는 `init()`에 지정한 워치에서 실행됩니다. `start()`는 그 워치의 잠금을 잡고 타이머를 넣으며, 다른 스레드에서 가장 먼저 만료되는 타이머를 추가하면 워치를 깨웁니다. 만료 시각은 호출 시점을 기준으로 정하므로 루프가 마지막으로 저장한 `getTick()` 값이 오래됐더라도 영향을 받지 않습니다.

[작업 스레드 예제](#6-예제-작업-스레드)에서는 Main Watch의 타이머가 작업을 보내고 Worker가 신호를 받아 처리합니다.
장치가 있을 때만 타이머를 등록하는 경우는 [appdemo의 Linux 워치독](appdemo-02.md#31-linux-워치독-갱신-타이머)에서 확인하면 됩니다.

## 2. 수신자의 수명과 타이머

타이머보다 먼저 사라질 수 있는 객체에는 `ExLife`를 멤버로 두고 `initBound()`에 수명 토큰을 넘깁니다. 다음 예제는 20 ms 간격으로 `onTick()`을 호출하다가 110 ms 뒤에 수신자를 파기합니다. 그 뒤로는 호출 횟수가 늘지 않습니다.

```cpp
#include <excu2.h>
#include <cassert>
#include <memory>

struct Meter {
    ExLife life;
    static int calls;
    uint32 onTick(ExTimer*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
};
int Meter::calls = 0;

static ExWatch gMain("Main");
static std::unique_ptr<Meter> gMeter;

int main(int argc, char* argv[]) {
    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 1;
    if (!gMain.init(16U, 0U)) {
        ExModule::fini();
        return 2;
    }
    gMain.enter();
    gMeter = std::make_unique<Meter>();

    ExTimer repeat, remove, stop;
    repeat.initBound(&gMain, gMeter->life.weak(), gMeter.get(), &Meter::onTick);
    repeat.start(20U, 20U);
    remove.init(&gMain, [](void*, ExTimer*, ExCbInfo*) -> uint32 {
        assert(Meter::calls > 0);
        Meter::calls = 0;
        gMeter.reset();                       // 수신자를 먼저 파기
        return Ex_Continue;
    }, nullptr);
    remove.start(110U);
    stop.init(&gMain, [](void*, ExTimer*, ExCbInfo*) -> uint32 {
        gMain.setHalt();
        return Ex_Continue;
    }, nullptr);
    stop.start(250U);

    gMain.process();
    assert(Meter::calls == 0);                // 파기한 뒤에는 호출하지 않음

    repeat.fini();
    remove.fini();
    stop.fini();
    gMain.leave();
    gMain.fini();
    ExModule::fini();
}
```

위젯처럼 `lifetime()`이 있는 수신자는 토큰을 따로 넘기지 않아도 됩니다. 위젯을 사용한 예는 [위젯과 타이머의 수명](libex2-01.md#8-extimer-타이머)에서 확인하면 됩니다.

## 3. ExEvCnt, ExMutex와 ExAutoLock

[`exthread.h`](../../../libex2/excu/exthread.h)는 세 클래스를 `ExThread`와 함께 선언합니다. 플랫폼별 동작은 [`exthread.cpp`](../../../libex2/excu/exthread.cpp)에서 구현합니다. `ExEvCnt`는 스레드 사이에 보낸 신호를 셉니다. `libexux`의 [ExEvent](../../../libex2/exux/excore.h)는 `Click`, `Change` 같은 위젯 이벤트를 구분합니다.

| 클래스 | API | 설명 |
| --- | --- | --- |
| `ExEvCnt` | `init()`, `signal()`, `setEvent(n)`, `getEvent(&count)`, `reset()`, `isSignaled()`, `fini()` | Linux의 eventfd 또는 Windows의 수동 리셋 Event와 카운터. `ioAdd`로 감시 가능 |
| `ExMutex` | `lock()`, `trylock()`, `unlock()`, `isowner()` | 재귀 잠금이 되는 뮤텍스 |
| `ExAutoLock` | 생성자 / 소멸자 | 범위 기반 잠금 (복사 금지) |

`signal()`은 카운터에 1을, `setEvent(n)`은 `n`을 더합니다. `getEvent(&count)`는 누적 신호 횟수를 `uint64`로 읽고 비웁니다. `reset()`은 횟수를 버립니다. 신호가 없을 때 Linux는 읽기에서 대기할 수 있고 Windows는 기다리지 않습니다. [작업 스레드 예제](#6-예제-작업-스레드)에서는 신호와 실제 작업 큐를 함께 사용합니다.

`isowner()`는 현재 스레드가 뮤텍스를 소유하는지 알려 줍니다. 공유 데이터에 접근할 때는 먼저 잠금을 얻어야 합니다. `ExAutoLock`은 생성할 때 잠금을 한 번 얻고 범위를 벗어날 때 한 번 풉니다.

```cpp
#include <excu2.h>

void increment(ExMutex& sharedMutex, uint32& value) {
    ExAutoLock lock(sharedMutex);
    ++value;
}
```

## 4. 다른 워치에 일 맡기기

### 데이터 보호하기: enter와 leave

[작업 스레드 예제](#6-예제-작업-스레드)의 `Worker::post()`에서 Main Watch가 Worker의 큐에 값 하나를 넣는 과정을 살펴봅니다.
[`enter()`와 `leave()`](../../../libex2/excu/exwatch.h)는 그 워치의 뮤텍스를 잠그고 풉니다.
`ExWatch`를 상속한 Worker는 자신의 `mutex`에 직접 접근하므로 이 함수에서는 [`ExAutoLock`](../../../libex2/excu/exthread.h)으로 잠금 범위를 정합니다.

![Main Watch에서 Worker의 뮤텍스를 잠그고 작업을 추가합니다. 블록을 벗어나 잠금을 푼 뒤 evJob.signal()을 호출합니다.](img/libec2-04-01-queue-lock.svg)

`jobs.push_back(j)`가 끝나면 안쪽 블록을 벗어나면서 `ExAutoLock`이 Worker의 뮤텍스를 풉니다.
그 뒤에 `evJob.signal()`을 호출하므로 Worker가 깨어나 큐를 확인할 때 게시자가 잡은 잠금을 기다릴 필요가 없습니다.
이때 풀리는 잠금은 Worker의 뮤텍스입니다. 타이머 콜백을 실행 중인 Main Watch는 자신의 잠금을 유지합니다.

### 깨우기

| 방법 | 쓰는 경우 |
| --- | --- |
| `ExEvCnt::signal()` + `ioAdd` | "이 일이 생겼다"를 특정 콜백으로 받고 싶을 때 |
| `watch.post(callback, payload)` | 실행할 콜백과 데이터 주소를 그 워치에 넘길 때 |
| `watch.wakeup()` | 콜백을 따로 등록하지 않고 대기 중인 루프를 깨울 때 |
| `setHalt()` | 그 워치의 루프를 끝낼 때 |

`signal()`을 여러 번 호출해도 여러 신호가 합쳐져 콜백이 한 번만 실행될 수 있습니다. 신호를 받은 쪽에서 `uint64 count = 0;`을 준비하고 `getEvent(&count)`로 누적 횟수를 읽거나, 작업 큐를 따로 관리하면 `reset()`으로 신호만 비워주세요. Linux에서 아직 신호가 없을 때 `reset()`을 호출하면 대기할 수 있습니다.

### 작업 게시하기: post

`post()`로 다른 워치에 작업을 맡기면 잠금과 큐를 직접 구현할 필요가 없습니다. 콜백과 데이터의 **주소**만 전달하므로 처리가 끝날 때까지 둘 다 유지해주세요. 큐가 가득 찼거나 워치가 종료 중이면 `false`를 반환합니다.

```cpp
#include <excu2.h>
#include <cstdio>

static ExWatch gMain("Main");
static ExWatch gWorker("Worker");
static int gValues[] = {1, 2, 3};              // 처리가 끝날 때까지 유지

static uint32 onSquare(void*, ExWatch*, const int* value) {
    std::printf("[worker] %d -> %d\n", *value, *value * *value);
    if (value == &gValues[2]) gMain.setHalt();
    return Ex_Continue;
}

int main(int argc, char* argv[]) {
    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 1;
    ExCallback square(&onSquare, static_cast<void*>(nullptr));
    bool ok = gMain.init(16U, 0U) && gWorker.init(16U);

    for (int& value : gValues) {
        if (!ok) break;
        ok = gWorker.post(square, &value);
    }
    if (ok) {
        gMain.enter();
        gMain.process();
        gMain.leave();
    }

    gWorker.fini();                            // square가 살아 있는 동안 종료 요청 후 join
    gMain.fini();
    ExModule::fini();
    return ok ? 0 : 1;
}
```

작업 스레드는 1, 4, 9를 순서대로 출력하고 마지막 작업에서 메인 스레드의 루프를 끝냅니다.
중간에 `post()`가 실패하면 마지막 작업이 보내는 종료 신호를 기다리지 않습니다. 앞서 보낸 작업이 `square`를 사용하고 있을 수 있으므로 `gWorker.fini()`로 작업 스레드가 끝난 뒤에 `main()`에서 반환합니다.

## 5. 교착 상태 피하기

워치 A의 콜백 안에서 `B.enter()`를 하고, 동시에 워치 B의 콜백 안에서 `A.enter()`를 하면 서로 기다리며 멈춥니다. 다음 원칙을 지켜주세요.

- 워치 사이의 `enter()`는 **한 방향으로만** 합니다. 예를 들어 메인 → 작업 스레드 방향만 허용합니다.
- 반대 방향 알림은 `ExEvCnt`나 `post()`로 보내고, 받는 쪽이 자기 콜백에서 처리하게 합니다.
- [`ExMutex::lock()`](../../../libex2/excu/exthread.cpp)은 다른 스레드가 잠금을 풀 때까지 기다립니다. 기다리지 않고 잠금을 얻을 수 있는지 확인하려면 `trylock()`을 호출합니다.

## 6. 예제: 작업 스레드

메인 스레드는 **Main Watch**에 등록한 타이머로 100 ms마다 작업을 보냅니다. 작업 스레드인 Worker는 `evJob` 신호를 받으면 큐에 쌓인 작업을 처리하고 `evDone`으로 완료를 알립니다. 예제의 `Worker::post()`는 작업 값을 직접 보관하려고 따로 만든 함수이며 [앞에서 살펴본 `ExWatch::post()`](#작업-게시하기-post)와 다릅니다.

![Main이 Worker 큐에 작업을 넣고 evJob으로 깨우면 Worker가 제곱을 계산하고 evDone을 보냅니다. Main은 완료 횟수가 3 이상이면 종료합니다.](img/libec2-04-02-worker.svg)

```cpp
#include <excu2.h>
#include <deque>
#include <cstdio>

static ExWatch gMain("Main");
static ExEvCnt evDone;                           // Worker → Main 알림

// 작업 스레드: 작업 큐 + "작업 있음" 이벤트
class Worker : public ExWatch {
public:
    ExEvCnt evJob;                               // Main → Worker 알림
    std::deque<int> jobs;                        // Worker의 mutex로 보호
    int done = 0;                                // Worker의 mutex로 보호
    Worker() noexcept : ExWatch("Worker") {}
    bool init() {
        hookStartup = ExHookProc(this, &Worker::startup);
        return ExWatch::init(16UL);              // 새 스레드 시작 (스택 1MB)
    }
    uint32 startup(uint32) {                     // Worker 스레드에서 실행
        if (!ioAdd(job, evJob)) {
            gMain.setHalt();                     // 완료 신호를 기다리지 않도록 알림
            setHalt();
        }
        return 0U;
    }
    ExCallback job{this, &Worker::onJob};
    uint32 onJob(ExWatch*, const epoll_event*) {                 // Worker 스레드, mutex를 잡은 상태
        evJob.reset();
        while (!jobs.empty()) {
            int j = jobs.front(); jobs.pop_front();
            printf("[worker] job %d -> %d\n", j, j * j);
            done++;
        }
        if (!evDone.signal()) gMain.setHalt();
        return Ex_Continue;
    }
    void post(int j) {                           // 다른 스레드에서 호출
        {
            ExAutoLock lock(mutex);              // Worker의 큐 잠금
            jobs.push_back(j);
        }
        if (!evJob.signal()) gMain.setHalt();
    }
};
static Worker gWorker;

static uint32 onDone(void*, ExWatch*, const epoll_event*) { // Main 스레드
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
    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 1;
    ExCallback doneHandler(&onDone, static_cast<void*>(nullptr));
    if (gMain.init(16U, 0U) && evDone.init() && gWorker.evJob.init()) {
        gMain.enter();
        if (gMain.ioAdd(doneHandler, evDone) && gWorker.init()) {
            static ExTimer tPost;
            tPost.init(&gMain, [](void*, ExTimer* t, ExCbInfo*) -> uint32 {
                gWorker.post(static_cast<int>(++t->u32[0]));
                return (t->u32[0] >= 3U) ? Ex_Remove : Ex_Continue;
            }, nullptr);
            tPost.start(100U, 100U);
            gMain.process();
            tPost.fini();
        }
        gMain.leave();
    }
    gWorker.fini();                              // Worker halt + join
    gMain.fini();
    evDone.fini();
    gWorker.evJob.fini();
    ExModule::fini();
    if (gWorker.done != 3) return 1;
    printf("[main] exit\n");
    return 0;
}
```

Linux x86-64에서 위 예제를 `/tmp/worker.cpp`로 저장한 뒤 `extk-1.2/`에서 실행해주세요.

```sh
make -j"$(nproc)" libec2
g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2/excu /tmp/worker.cpp \
    out/dbg/libec2_linux_x64.a -pthread -o /tmp/worker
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

> - `ExModule::init()`으로 등록한 메인 스레드의 상태는 `Borrowed`입니다. `leave()`와 `fini()`를 차례로 호출하면 됩니다. `tid`와 `hThread`는 직접 수정하지 않아도 됩니다.
> - 종료 표시가 설정된 뒤에는 워치의 소유 스레드만 [`ioDel()`](../../../libex2/excu/exwatch.h)로 감시를 해제할 수 있습니다. 예제에서는 두 워치의 `fini()`가 감시 목록을 정리한 뒤 이벤트를 닫습니다.
> - 실행 결과는 Linux에서 확인했습니다. Windows에서도 같은 공개 API를 사용하며, HANDLE 대기는 [`exwatch_w32.cpp`](../../../libex2/excu/exwatch_w32.cpp)에서 처리합니다.
> - `evJob`은 Worker 스레드를 시작하기 **전에** 만들어 둡니다. 그래야 Worker가 시작되기 전에 `post()`를 호출해도 신호가 사라지지 않습니다.

## 7. ExThread

`ExWatch`의 기반 클래스로, 일반 스레드로도 쓸 수 있습니다. `create(proc, stacksize, joinable)`, `join(wait)`, `id()`, `ExThread::self()`를 제공합니다. `ExMutex`는 `lock()`, `unlock()`, `trylock()`을 제공합니다.

## 마치며

예제의 `Worker::post()`는 작업을 큐에 넣은 뒤 잠금을 풀고 `evJob`으로 작업 스레드를 깨웁니다. 큐를 비운 작업 스레드는 `evDone`으로 Main Watch에 완료를 알립니다. Windows와 Linux에서 같은 흐름으로 요청과 완료를 처리할 수 있습니다.

이것으로 libec2 편을 마칩니다. 다음 글부터는 콘솔 앱 [appcore](appcore-01.md)로 `libec2`의 통신 기능을 시험하는 방법을 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excu/extimer.h`, `extimer.cpp`, `exthread.h`, `exthread.cpp`)
- [ExTimer 레퍼런스](../../refdoc/ko/api/ExTimer.md) · [ExEvCnt 레퍼런스](../../refdoc/ko/api/ExEvCnt.md)
- [[libec2-03] ExWatch 이벤트 루프와 플랫폼별 대기](libec2-03.md)
- 라이선스: MPL-2.0
