# ExThread 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExThread.md)

계산이나 파일 읽기 작업을 별도 스레드에서 실행합니다.

[libex2/excu/exthread.h](../../../../libex2/excu/exthread.h) · [libex2/excu/exthread.cpp](../../../../libex2/excu/exthread.cpp)

[`create`](#create) · [`Proc`](#create) · [`join`](#join) · [`self`](#self) · [`getTlsSelf`](#self) · [`setTlsSelf`](#self) · [`getState`](#getstate) · [`id`](#getstate) · [`getPriority`](#getpriority) · [`setPriority`](#getpriority) · [`exit`](#exit) · [`ExInitProcess`](#exinitprocess) · [`ExFiniProcess`](#exfiniprocess) · [`ExGetCurrentTime`](#exgetcurrenttime) · [`ExThreadGetTime`](#exthreadgettime)

## create

작업 함수를 별도 스레드에서 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

class Proc {
public:
    Proc() noexcept = default;
    template <typename A, typename B>
    Proc(A* d, uint32 (A::*f)(B*)) noexcept;
    template <typename A, typename B>
    Proc(uint32 (*f)(A*, B*), A* d) noexcept;
    explicit operator bool() const noexcept;
    uint32 operator()(ExThread* thread) const;
};

explicit ExThread(const char* name) noexcept;
bool create(const Proc& proc, size_t stacksize = 1048576UL, bool joinable = true);
```

**Arguments**

- `name` — 디버그 로그에 쓰는 이름입니다. 포인터를 보관하므로 문자열 리터럴처럼 오래 유지되는 값을 넘겨주세요.
- `proc` — 새 스레드의 실행 함수입니다. `Proc`은 `d`에 수신자 또는 사용자 데이터 포인터를, `f`에 호출할 함수 포인터를 받습니다. 스레드가 시작되면 `thread`로 그 `ExThread` 객체를 전달합니다.
- `stacksize` — 스택 크기(바이트)입니다. `0`이면 운영체제 기본값을 사용합니다.
- `joinable` — `true`이면 다른 스레드에서 `join()`으로 종료를 기다립니다.

**Library**

`libec2` / `libex2`

**Description**

`Proc(this, &Loader::run)`으로 멤버 함수와 수신자를 연결합니다. 일반 함수는 `Proc(&run, data)`로 연결합니다. `Proc`은 원래 함수 포인터를 객체 안에 저장하고 원래 타입으로 호출합니다. 스레드 인자는 `ExThread*`나 `const ExThread*`를 사용합니다. 파생 타입을 지정하면 수신자와 실행할 스레드가 같은 객체여야 합니다. 작업 함수는 `0U`를 반환합니다.

`ExThread`와 [ExMutex](ExMutex.md#lock)는 복사하거나 이동할 수 없습니다. `ExThread` 소멸자는 스레드 종료를 기다리지 않습니다. 소유자는 스레드 객체와 수신자를 유지하고 `create()`와 `join()`이 동시에 실행되지 않도록 관리합니다. 분리한 스레드라면 `getState()`가 `Idle`로 돌아올 때까지 두 객체를 유지해주세요. Linux에서는 우선순위를 별도로 지정하지 않습니다. 타이머와 입출력 감시에는 [ExWatch](ExWatch.md)를 사용합니다.

**Returns**

스레드를 만들면 `true`입니다. 빈 콜백, 수신자 불일치, 사용 중인 객체, 속성 설정 오류 또는 생성 실패 시 `false`를 반환하며 이전 상태를 유지합니다.

`Proc`를 `bool`로 변환하면 호출 대상이 있는지 확인할 수 있습니다. `Proc::operator()`는 작업 함수의 반환값을 돌려줍니다. 호출 대상이나 스레드가 없거나 파생 타입에 필요한 수신자가 일치하지 않으면 작업 함수를 호출하지 않고 `0U`를 반환합니다.

**Classification**

Linux, Windows. 실행 중인 객체를 다시 시작하지 말아주세요.

**See also**

[`join`](#join) · [`self`](#self) · [`getState`](#getstate) · [`ExInitProcess`](#exinitprocess) · [`ExFiniProcess`](#exfiniprocess) · [`ExGetCurrentTime`](#exgetcurrenttime) · [`ExThreadGetTime`](#exthreadgettime) · [`ExWatch::init`](ExWatch.md#init) · [예제](#examples)

## join

시작한 스레드의 종료를 기다립니다.

**Synopsis**

```cpp
#include <extk2.h>

bool join(uint wait = 4000U);
```

**Arguments**

- `wait` — Windows 대기 시간(밀리초)입니다. Linux에서는 무시합니다.

**Library**

`libec2` / `libex2`

**Description**

Linux에서는 `wait`를 무시하고 `pthread_join()`으로 종료까지 기다립니다. Windows에서는 기본 4초 동안 기다리며 `INFINITE`로 무기한 대기할 수 있습니다. 제한 시간이 지나면 핸들을 유지합니다. 객체와 수신자를 유지한 채 같은 스레드에 다시 `join()`을 호출할 수 있습니다.

**Returns**

종료와 자원 정리가 끝나면 `true`입니다. 자기 자신이나 대기할 수 없는 객체, 시간 초과, 대기 오류, 핸들 닫기 실패에는 `false`를 반환합니다.

**Classification**

Linux, Windows. 대상과 다른 스레드에서 호출합니다.

**See also**

[`create`](#create) · [`ExWatch::fini`](ExWatch.md#fini) · [예제](#examples)

## self

현재 스레드에 등록된 객체를 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExThread* self() noexcept;
static ExThread* getTlsSelf() noexcept;
static void setTlsSelf(ExThread* self) noexcept;
```

**Arguments**

- `self` — 현재 스레드의 로컬 저장소에 기록할 포인터입니다. `nullptr`로 지울 수 있습니다.

**Library**

`libec2` / `libex2`

**Description**

스레드 로컬 저장소를 조회합니다. `create()`로 만든 작업 스레드와 `ExInitProcess()`에 등록한 메인 스레드에서 사용할 수 있습니다. `self()`는 `getTlsSelf()`가 읽은 포인터를 반환합니다. `setTlsSelf()`는 라이브러리가 이 포인터를 기록할 때 사용합니다. 이 함수만 호출하면 스레드 ID, 상태와 워치 잠금은 그대로입니다. 앱에서는 [ExInitProcess()](#exinitprocess)와 [create()](#create)에 등록을 맡겨주세요.

**Returns**

등록한 객체의 주소입니다. 등록되지 않은 스레드에서는 `nullptr`입니다. `setTlsSelf()`는 반환값이 없습니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`create`](#create) · [`ExApp::init`](ExApp.md#init) · [예제](#examples)

## getState

**Synopsis**

```cpp
#include <extk2.h>

enum class State : uint8 { Idle, Borrowed, Joinable, Detached };
State getState() const noexcept;
#ifdef WIN32
DWORD id() const noexcept;
#else
pthread_t id() const noexcept;
#endif
```

**Library**

`libec2` / `libex2`

**Description**

스레드 객체의 상태를 원자적으로 조회합니다. `Joinable`은 작업이 끝나도 `join()`에 성공할 때까지 유지합니다. `Detached`는 콜백과 라이브러리의 객체 접근이 끝나면 `Idle`로 바뀝니다. 운영체제의 스레드 종료까지 기다려야 하면 `Joinable`을 사용합니다. `id()`는 운영체제의 스레드 식별자를 조회합니다. 식별자를 읽는 동안 다른 스레드에서 같은 객체를 다시 시작하거나 `join()`으로 정리하지 않도록 동기화합니다.

**Returns**

`Idle`은 사용 가능, `Borrowed`는 Main Watch, `Joinable`은 종료 대기 가능, `Detached`는 분리 실행입니다. `id()`는 `Idle`이면 Windows에서 `0U`, Linux에서 `pthread_t{}`를 반환합니다. 그 밖의 상태에서는 저장된 식별자를 반환합니다.

**Classification**

Linux, Windows.

**See also**

[`create`](#create) · [`join`](#join) · [예제](#examples)

## getPriority

Windows에서 스레드의 우선순위를 조회하거나 변경합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
int32 getPriority() const noexcept;
int32 setPriority(int32 priority);
#endif
```

**Arguments**

- `priority` — Windows 우선순위 값입니다. `ExThread`의 `PrioLow`, `PrioNormal`, `PrioHigh`, `PrioUrgent`를 사용할 수 있습니다.

**Library**

`libec2` / `libex2`

**Description**

`Borrowed` 상태의 Main Watch는 복제한 핸들을 사용합니다. `Joinable` 스레드는 `join()`이 성공할 때까지 핸들을 유지합니다. `Detached` 스레드는 생성 직후 핸들을 닫으므로 두 함수를 사용할 수 없습니다.

**Returns**

`getPriority()`는 핸들이 있으면 Windows의 우선순위 조회 결과를, 없으면 `-1`을 반환합니다. `PrioLow`도 `-1`이므로 이 값만으로 핸들 유무를 판단할 수 없습니다. `setPriority()`는 성공하면 `0`, 핸들이 없거나 변경에 실패하면 `-1`을 반환합니다.

**Classification**

Windows 전용입니다.

**See also**

[`create`](#create) · [`getState`](#getstate) · [예제](#examples)

## exit

호출한 작업 스레드의 실행을 끝냅니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
static void exit(DWORD dwExitCode);
#else
static void exit(void* retval);
#endif
```

**Arguments**

- `dwExitCode` — Windows에서 `ExitThread()`에 전달하는 종료 코드입니다.
- `retval` — Linux에서 `pthread_exit()`에 전달하는 포인터입니다.

**Library**

`libec2` / `libex2`

**Description**

현재 스레드의 로컬 등록을 지우고 `Detached` 객체를 `Idle`로 되돌린 뒤 운영체제의 종료 함수를 호출합니다. `Joinable` 객체는 여전히 다른 스레드에서 [join()](#join)으로 정리해야 합니다. 일반 작업 함수가 `0U`를 반환해도 같은 방식으로 등록을 해제합니다. 워치 콜백에서는 [setHalt()](ExWatch.md#sethalt)로 정지를 요청하고 복귀해야 정리 훅과 잠금 해제까지 실행됩니다.

**Returns**

호출한 위치로 복귀하지 않습니다. `join()`은 종료 코드나 포인터를 호출자에게 전달하지 않습니다.

**Classification**

Linux와 Windows에서 작업 스레드가 호출합니다.

**See also**

[`create`](#create) · [`self`](#self) · [`ExWatch::process`](ExWatch.md#process) · [예제](#examples)

## ExInitProcess

**Synopsis**

```cpp
#include <extk2.h>

extern const char* exModulePath;
extern const char* exModuleName;
bool ExInitProcess(ExWatch* self, const char* pathname = nullptr);
```

**Arguments**

- `self` — Main Watch입니다. `nullptr`이면 기본 워치를 사용합니다.
- `pathname` — Linux에서 사용할 실행 경로입니다. 생략하거나 빈 문자열을 넘기면 `/proc/self/exe`를 읽습니다. Windows에서는 이 인자를 무시합니다.

**Library**

`libec2` / `libex2`

**Description**

작업 스레드를 만들기 전에 메인 스레드를 등록합니다. Windows에서는 실제 스레드 핸들을 복제하고 실행 경로를 UTF-8로 변환합니다. `exModulePath`와 `exModuleName`에 디렉터리와 파일명을 저장합니다. 로그에는 Windows에서 역슬래시, Linux에서 슬래시를 사용합니다. `libec2`에서는 `exWatchMain`과 `exWatchLast`가 등록한 워치를 가리키고 `exWatchDisp`는 `nullptr`입니다. GUI 라이브러리에서는 [`ExApp::runGui()`](ExApp.md#rungui)가 실행되는 동안 `exWatchDisp`와 `exWatchLast`가 GUI 스레드의 워치를 가리킵니다.

**Returns**

등록하면 `true`를 반환합니다. 이미 등록했거나 워치가 `Idle` 상태가 아니면 `false`입니다. 파일명이 비어 있거나 경로 조회·변환, 문자열 복사, 핸들 복제에 실패해도 `false`를 반환합니다.

**Classification**

Linux, Windows.

**See also**

[`ExFiniProcess`](#exfiniprocess) · [예제](#examples)

## ExFiniProcess

**Synopsis**

```cpp
#include <extk2.h>

void ExFiniProcess();
```

**Library**

`libec2` / `libex2`

**Description**

보조 스레드를 정리한 뒤 등록한 메인 스레드에서 호출합니다. 경로 문자열과 Windows에서 복제한 핸들을 해제하고 현재 스레드 등록과 전역 워치 포인터를 초기 상태로 되돌립니다. 이후 다시 초기화할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux, Windows.

**See also**

[`ExInitProcess`](#exinitprocess) · [예제](#examples)

## ExGetCurrentTime

**Synopsis**

```cpp
#include <extk2.h>

typedef struct {
    int64 tv_sec;
    long tv_usec;
} ExTimeVal;

void ExGetCurrentTime(ExTimeVal* result) noexcept;
```

**Arguments**

- `result` — 초와 마이크로초를 받을 구조체입니다. `nullptr`이면 아무 작업도 하지 않습니다.

**Library**

`libec2` / `libex2`

**Description**

Unix 기준 시각 이후의 초를 `int64 tv_sec`에, 나머지 마이크로초를 `long tv_usec`에 저장합니다.

**Returns**

반환값이 없습니다. 시각을 읽지 못하면 두 필드에 0을 저장합니다.

**Classification**

Linux, Windows.

**See also**

[`ExThreadGetTime`](#exthreadgettime) · [예제](#examples)

## ExThreadGetTime

**Synopsis**

```cpp
#include <extk2.h>

uint64 ExThreadGetTime() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

시스템 시각을 읽습니다. 스레드 CPU 사용 시간이나 경과 시간을 측정하지 않습니다. 경과 시간에는 [ExGetTickCount](ExWatch.md#gettick)를 사용합니다.

**Returns**

Unix 기준 시각 이후의 나노초입니다. 조회 실패 시 0입니다.

**Classification**

Linux, Windows.

**See also**

[`ExGetCurrentTime`](#exgetcurrenttime) · [예제](#examples)

## Examples

작업 함수에서 현재 스레드가 인자로 받은 객체와 같은지 확인합니다. `join()` 후 `same=1`이 출력됩니다.

```cpp
#include <extk2.h>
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
    if (!ExInitProcess(&mainWatch, "./loader")) return 1;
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

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#exthread-클래스) · [API 색인](README.md)
