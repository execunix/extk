# ExThread API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExThread.md)

계산이나 파일 읽기를 별도 스레드로 분리합니다.

[libex2/exthread.h](../../../../libex2/exthread.h) · [libex2/exthread.cpp](../../../../libex2/exthread.cpp)

[`create`](#create) · [`join`](#join) · [`self`](#self)

## create

작업 함수를 별도 스레드에서 실행합니다.

**Synopsis**

```cpp
#include <ex.h>

explicit ExThread(const char* name) noexcept;
bool create(const Proc& proc, size_t stacksize = 1048576UL, bool joinable = true);
```

**Arguments**

- `name` — 디버그 로그에 쓰는 이름입니다. 포인터를 보관하므로 문자열 리터럴처럼 오래 유지되는 값을 넘겨주세요.
- `proc` — 스레드가 실행할 함수입니다.
- `stacksize` — 스택 크기(바이트)입니다.
- `joinable` — `true`이면 다른 스레드에서 `join()`으로 종료를 기다립니다.

**Library**

`libex2`

**Description**

`Proc(this, &Loader::run)`처럼 멤버 함수와 수신자를 연결합니다. 스레드는 자기 객체를 인자로 전달하고 함수가 `0U`를 반환하는지 검사합니다. 소멸자가 종료를 기다리지 않으므로 스레드가 끝날 때까지 객체와 수신자를 유지해주세요. 타이머와 파일 디스크립터를 감시하려면 `ExWatch`를 사용해주세요. Linux에서는 스레드 생성 시 우선순위를 지정하지 않습니다.

**Returns**

`create()`는 스레드를 만들면 `true`, 실패하면 `false`를 반환합니다.

**Classification**

Linux, Windows. 실행 중인 객체를 다시 시작하지 말아주세요.

**See also**

[`join`](#join) · [`self`](#self) · [`ExWatch::init`](ExWatch.md#init) · [예제](#examples)

## join

시작한 스레드의 종료를 기다립니다.

**Synopsis**

```cpp
#include <ex.h>

bool join(uint wait = 4000U);
```

**Arguments**

- `wait` — Windows 대기 시간(밀리초)입니다. Linux에서는 무시합니다.

**Library**

`libex2`

**Description**

`joinable`을 켜고 만든 스레드에 한 번만 호출해주세요. Linux는 `pthread_join()`으로 종료까지 기다립니다. Windows에서는 대기 후 핸들을 닫습니다. 현재 구현은 `WAIT_TIMEOUT`을 실패로 처리하지 않아 제한 시간을 넘겨도 `true`일 수 있습니다. 객체를 해제하기 전에 종료를 보장하려면 Windows에서 `INFINITE`를 지정해주세요.

**Returns**

대기할 수 없는 스레드이거나 대기 또는 핸들 닫기에 실패하면 `false`입니다. 디버그 빌드에서는 단언도 검사합니다.

**Classification**

Linux, Windows. 대상과 다른 스레드에서 호출합니다.

**See also**

[`create`](#create) · [`ExWatch::fini`](ExWatch.md#fini) · [예제](#examples)

## self

현재 스레드에 등록된 객체를 찾습니다.

**Synopsis**

```cpp
#include <ex.h>

static ExThread* self();
```

**Library**

`libex2`

**Description**

스레드 로컬 저장소를 조회합니다. `create()`로 만든 작업 스레드와 `ExInitProcess()`에 등록한 메인 스레드에서 사용할 수 있습니다.

**Returns**

등록한 객체의 주소입니다. 등록되지 않은 스레드에서는 `nullptr`입니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`create`](#create) · [`ExApp::init`](ExApp.md#init) · [예제](#examples)

## Examples

작업 함수에서 현재 스레드가 인자로 받은 객체와 같은지 확인합니다. `join()` 후 `same=1`이 출력됩니다.

```cpp
#include <ex.h>
#include <cstdio>

struct Loader : ExThread {
    bool same = false;
    Loader() : ExThread("loader") {}
    uint32 run(ExThread* thread) {
        same = (self() == thread);
        return 0U;
    }
};

int main() {
    ExWatch mainWatch("main");
    ExInitProcess(&mainWatch, "./loader");
    Loader loader;
    const bool started = loader.create(ExThread::Proc(&loader, &Loader::run));
#ifdef WIN32
    const bool ok = started && loader.join(INFINITE);
#else
    const bool ok = started && loader.join();
#endif
    ExFiniProcess();
    if (!ok) return 1;
    std::printf("same=%d\n", loader.same);
    return loader.same ? 0 : 1;
}
```

GUI 앱에서 작업이 끝나는 즉시 알리려면 `run()`에서 반환하기 전에 `ExEmitMessage(WM_APP + 2, 0U)`를 호출해주세요. 큐 등록 실패를 확인하려면 [ExPostMessage](Global.md#expostmessage)를 사용해주세요.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#exthread-api) · [API 색인](README.md)
