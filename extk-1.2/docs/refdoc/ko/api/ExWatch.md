# ExWatch 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExWatch.md)

Linux와 Windows에서 각 워치는 자신이 속한 스레드에서 타이머와 입출력 이벤트를 차례로 처리합니다. 다른 스레드가 [게시한 작업](#post)도 작업을 받은 워치의 스레드에서 실행합니다.

[libex2/excu/exwatch.h](../../../../libex2/excu/exwatch.h) · [libex2/excu/exwatch.cpp](../../../../libex2/excu/exwatch.cpp) · [libex2/excu/exwatch_w32.cpp](../../../../libex2/excu/exwatch_w32.cpp) · [libex2/extk/exmodal.h](../../../../libex2/extk/exmodal.h) · [libex2/extk/exmodal.cpp](../../../../libex2/extk/exmodal.cpp) · [libex2/excu/extypes.h](../../../../libex2/excu/extypes.h)

콘솔 앱은 `libec2`를 링크하고 다른 EXTK 헤더보다 `<excu2.h>`를 먼저 포함합니다. GUI 앱은 `libex2`를 링크하고 `<extk2.h>`를 포함합니다. 두 빌드에서 `ExWatch`의 메모리 배치가 다르므로 앱과 라이브러리의 `EX_CORE_ONLY` 설정을 일치시킵니다. [모달 루프 API](#beginmodal)는 `libex2`에서만 제공합니다.

[`init`](#init) · [`process`](#process) · [`ExHookProc`](#process) · [`fini`](#fini) · [`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [`ioDel`](#iodel) · [`post`](#post) · [`postBatch`](#post) · [`setPostBudget`](#post) · [`getPostBudget`](#post) · [`setTimerCheckInterval`](#post) · [`getTimerCheckInterval`](#post) · [`postOverflows`](#post) · [`Latest`](#post) · [`guiloop`](#beginmodal) · [`beginModal`](#beginmodal) · [`runModal`](#beginmodal) · [`endModal`](#beginmodal) · [`cancelModal`](#beginmodal) · [`modalDepth`](#beginmodal) · [`modalLimit`](#beginmodal) · [`modalPeak`](#beginmodal) · [`ExWatchGroup`](#exwatchgroup) · [`enter`](#enter) · [`leave`](#leave) · [`isOwner`](#isowner) · [`wakeup`](#wakeup) · [`setHalt`](#sethalt) · [`getHalt`](#sethalt) · [`getTick`](#gettick) · [`getTickMs`](#gettick) · [`ExGetTickCount`](#gettick)

## init

입출력과 타이머 콜백을 처리할 워치를 준비합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef EX_CORE_ONLY
explicit ExWatch(const char* name) noexcept;
#else
static constexpr size_t DefaultModalLimit = 8U;
explicit ExWatch(const char* name, size_t modalLimit = DefaultModalLimit) noexcept;
#endif
bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);
template <size_t IoSlots, size_t Posts = PostCapacity> class Storage;
template <size_t IoSlots, size_t Posts>
bool init(Storage<IoSlots, Posts>& store, size_t stacksize = 1048576UL);

ExHookProc hookStartup;
ExHookProc hookProcess;
ExHookProc hookCleanup;
void flushCallbackWarnings() noexcept;
```

**Arguments**

- `modalLimit` — GUI 빌드에서 메인 루프를 포함한 모달 등록의 최대 깊이입니다. 기본값은 8이며 0이면 등록을 거부합니다. `libec2` 생성자는 `name`만 받으며 모달 상태를 저장하지 않습니다.
- `name` — 디버그 로그에 쓰는 이름입니다. 포인터를 보관하므로 문자열 리터럴처럼 오래 유지되는 값을 넘겨주세요.
- `store` — 호출자가 제공하는 전용 저장소입니다. `ExWatch::Storage<32, 8>`은 내부 항목을 포함한 입출력 슬롯 32개와 게시 큐 8칸, Linux 대기 배열을 제공합니다. `Posts`는 1부터 64까지 2의 거듭제곱으로 지정합니다. 기본값은 64입니다. `fini()`가 성공할 때까지 저장소의 주소를 유지해주세요. 다른 워치가 동시에 사용할 수 없습니다. 다시 초기화하면 이전 큐의 내용을 버립니다. 워치는 이 저장소를 위해 힙 메모리를 할당하지 않습니다. 스레드 생성, 운영체제 핸들, 사용자 코드에 필요한 메모리는 별도입니다.
- `max_iomux` — 내부 감시 항목을 포함한 입출력 감시 항목의 최대 개수입니다. Linux 기본 epoll 구성에서는 타이머와 깨우기에 각각 한 칸씩 쓰므로 최소 두 칸이 필요합니다. 예를 들어 16을 지정하면 앱에서 14개를 등록할 수 있습니다. Windows에서 `libec2`와 `modalLimit`이 0인 `libex2` 워치는 최대 `MAXIMUM_WAIT_OBJECTS`칸(64칸)을 사용합니다. 모달 루프를 허용한 `libex2` 워치는 메시지 큐에 한 칸을 남기므로 최대 63칸입니다. 두 경우 모두 등록 공간 중 한 칸을 깨우기에 씁니다. 두 운영체제 모두 등록을 해제한 칸은 다시 사용합니다. Linux의 `IOMUX_PPOLL` 구성에서는 깨우기용 슬롯 하나만 예약합니다. Windows에서는 요청한 수가 상한을 넘으면 상한까지만 사용합니다.
- `stacksize` — 스레드 스택 크기(바이트)입니다. `0`은 이미 등록된 현재 스레드를 사용합니다.

**Library**

`libec2` / `libex2`

**Description**

크기를 지정하는 `init()`은 등록 공간과 64칸짜리 전송 큐를 미리 확보합니다. Linux에서는 대기 결과 배열도 준비합니다. 이후 등록·해제, 준비된 이벤트 전달, 작업 게시와 타이머 재예약 과정에서 워치가 힙 메모리를 추가로 할당하지 않습니다. 사용자 콜백과 그리기는 별도로 메모리를 할당할 수 있습니다.

워치는 각 [ExTimer](ExTimer.md#start)에 들어 있는 링크로 침입형 레드블랙 트리를 구성합니다. 예약된 타이머가 n개일 때 가장 이른 만료 시각은 O(1)에 조회하고, 삽입과 삭제에는 각각 최악의 경우 O(log n)이 걸립니다. 기본 루프는 한 번에 만료된 타이머 콜백을 최대 64개 실행합니다. 만료된 타이머가 남아 있으면 대기 없이 입출력을 확인한 뒤 다음 차례에 이어서 처리합니다.

`flushCallbackWarnings()`는 이 워치에 연결된 [콜백 풀](ExCallback.md#excallbackpool)의 보류 중인 경고를 출력합니다. 기본 루프는 대기 전에 이 함수를 호출합니다.

GUI 프로그램은 `ExApp::init()`으로 최초 스레드를 등록하고 Main Watch에 `init(16U, 0U)`을 호출한 뒤 [`ExApp::runGui()`](ExApp.md#rungui)에 별도 워치를 전달합니다. Windows에서는 `process()`가 `WaitForMultipleObjects()`를 사용하고 GUI 루프는 `MsgWaitForMultipleObjectsEx()`로 메시지와 핸들을 함께 기다립니다.

GUI 없이 Main Watch를 실행할 때는 [`ExModule::init()`](ExModule.md#init)으로 현재 스레드를 등록한 뒤 `init(16UL, 0UL)`, `enter()`, `process()`를 차례로 호출합니다. 정지 요청으로 `process()`가 반환하면 `leave()`, `fini()`, [`ExModule::fini()`](ExModule.md#fini) 순으로 정리합니다. 전체 예제는 [core_runtime.cpp](../../../../appdemo/tests/core_runtime.cpp)에서 확인하면 됩니다.

별도 워치에 기본 인자를 사용하면 새 스레드가 잠금을 잡고 `hookStartup`, `hookProcess`, `hookCleanup`을 차례로 실행합니다. `hookProcess`의 기본값은 `ExWatch::process`입니다. `hookProcess`가 반환하면 새 게시와 워치 그룹의 배정을 중단합니다. 보조 워치는 `hookCleanup`에서 [ioDel()](#iodel)로 등록을 해제할 수 있습니다. 장치 열기와 정리 등 필요한 훅은 `init()` 전에 지정해주세요. 같은 객체를 다시 초기화하려면 먼저 `fini()`로 정리해주세요.

**Returns**

요청한 자원을 준비하고 필요한 스레드를 만들면 `true`를 반환합니다. 스레드 상태가 맞지 않거나 감시 자원 준비 또는 스레드 생성에 실패하면 `false`를 반환합니다. Linux와 Windows 모두 `max_iomux`가 0이거나 `fini()`를 호출하기 전에 다시 `init()`을 호출하면 실패합니다.

**Classification**

Linux, Windows. 워치를 구성하는 스레드에서 호출합니다.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExMainLoop`](Global.md#exmainloop) · [`ExThread::create`](ExThread.md#create) · [`fini`](#fini) · [예제](#examples)

## process

워치에서 타이머와 입출력, 게시 작업을 처리합니다.

**Synopsis**

```cpp
#include <extk2.h>

struct ExHookProc : public ExPolyFunc<uint32(uint32)> {
    ExHookProc() noexcept = default;
    template <typename A>
    ExHookProc(A* d, uint32 (A::*f)(uint32)) noexcept;
    template <typename A>
    ExHookProc(uint32 (*f)(A*, uint32), A* d) noexcept;
    enum : uint32 { Startup, Process, Cleanup };
};

// ExWatch
uint32 process(uint32 hook = ExHookProc::Process);
```

**Arguments**

- `d`, `f` — 훅을 실행할 객체와 멤버 함수 또는 독립 함수와 함께 사용할 데이터입니다. 마지막 호출이 끝날 때까지 객체나 데이터를 유지합니다.
- `hook` — 훅의 실행 단계입니다. `process()`는 이 값을 사용하지 않습니다.

**Library**

`libec2` / `libex2`

**Description**

`init()`이 새 스레드를 만들면 워치가 잠금을 획득하고 다음 순서로 훅을 호출합니다. 훅을 바꾸려면 `init()` 전에 `ExHookProc`를 대입합니다.

| 워치 멤버 | 전달하는 값 | 동작 |
| --- | --- | --- |
| `hookStartup` | `ExHookProc::Startup` | 장치를 열고 콜백을 등록합니다. 기본 훅은 비어 있습니다. |
| `hookProcess` | `ExHookProc::Process` | 기본 훅은 `process()`입니다. 이 훅이 복귀하면 워치가 정지 상태로 바뀝니다. |
| `hookCleanup` | `ExHookProc::Cleanup` | 등록을 해제하고 장치를 닫습니다. 기본 훅은 비어 있습니다. |

워치는 훅의 반환값을 검사하지 않습니다. 시작 훅에서 초기화에 실패하면 [setHalt()](#sethalt)를 호출해주세요. 이 경우에도 처리 훅과 정리 훅은 호출되며 기본 `process()`는 곧바로 복귀합니다. 처리 훅을 교체했다면 정지 상태를 직접 확인합니다.

`process()`는 한 차례에 만료된 타이머를 최대 64개 호출하고 입출력을 확인합니다. 게시 작업은 워치를 깨우는 이벤트의 콜백에서 처리합니다. 잠금을 한 번 획득한 상태로 진입해야 기다리는 동안 다른 스레드가 잠금을 획득할 수 있습니다.

`init(store, 0)`으로 현재 스레드를 사용하면 위 훅을 자동으로 호출하지 않습니다. 콘솔 앱의 Main Watch에서는 `enter()`, `process()`, `leave()` 순으로 호출합니다. GUI 메시지 처리와 화면 갱신은 [모달 루프](#beginmodal)에서 담당합니다.

**Returns**

`process()`는 정지 요청으로 루프를 마치면 `0U`를 반환합니다.

**Classification**

Linux와 Windows에서 워치의 소유 스레드가 호출합니다.

**See also**

[`init`](#init) · [`post`](#post) · [`fini`](#fini) · [예제](#examples)

## fini

워치의 스레드와 감시 자원을 정리합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool fini();
```

**Library**

`libec2` / `libex2`

**Description**

보조 워치에 정지를 요청하고 진행 중인 콜백과 정리 훅이 끝날 때까지 기다립니다. 감시 목록, 예약된 타이머와 깨우기 이벤트를 정리합니다. 메인 스레드는 빌려 쓰므로 기다리지 않습니다. GUI에서는 `ExQuitMainLoop()`로 루프를 빠져나온 다음 정리해주세요. 소멸자도 `fini()`를 호출합니다. 파생 클래스의 멤버를 훅에서 사용한다면 멤버가 소멸하기 전에 명시적으로 `fini()`를 호출해주세요.

보조 워치가 자기 콜백에서 `fini()`를 호출하면 정지를 요청하고 `false`를 반환합니다. 콜백에서는 `setHalt()`를 호출하고 소유 스레드에서 `fini()`로 정리해주세요. 보조 워치에 필요한 잠금을 잡은 채 기다리면 교착 상태가 될 수 있습니다.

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
#include <extk2.h>

bool ioAdd(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `callback` — 이름이 있는 [ExCallback](ExCallback.md#excallback) 객체입니다. 실행할 때 `ExWatch*`와 `const epoll_event*`를 받습니다.
- `mux_fd` — Linux의 열린 파일 디스크립터 또는 Windows의 대기 가능한 핸들입니다.
- `events` — Linux에서 감시할 비트의 조합입니다. Windows에서는 핸들의 신호를 기다립니다.

**Library**

`libec2` / `libex2`

**Description**

워치는 `callback`의 주소를 보관합니다. 등록을 교체하거나 해제하고 실행 중인 호출이 모두 끝날 때까지 같은 주소와 호출 대상을 유지해주세요. 수신 워치에서 인자 형식을 유지한 채 [rebind](ExCallback.md#rebind)로 함수를 교체하면 다음 호출부터 반영됩니다. 빈 객체는 거부합니다.

Linux에서는 소켓, 직렬 포트, 파이프나 `ExEvCnt`를 등록합니다. 일반 파일은 epoll로 감시할 수 없습니다. 워치 스레드가 `ev->data.fd`와 `ev->events`를 전달합니다. Windows에서는 `ev->data`에 핸들을 담고 `EPOLLIN`을 전달합니다. 입력을 읽거나 신호를 해제해야 같은 조건으로 계속 호출되는 일을 막을 수 있습니다.

`Ex_Halt`는 워치를 멈추며 `Ex_Remove`는 감시를 해제합니다. 콜백 안에서 `ioMod()`로 교체하거나 해제 후 다시 등록하면 이전 호출의 `Ex_Remove`는 새 등록에 영향을 주지 않습니다. 디스크립터를 닫을 때는 직접 `ioDel()`로 먼저 해제해주세요.

**Returns**

등록하면 `true`입니다. 용량 초과나 OS 등록 실패 시 `false`입니다. 중복 등록 시 기존 콜백을 유지하고 `false`를 반환합니다. 교체에는 `ioMod()`를 사용합니다.

**Classification**

Linux, Windows. 등록 변경은 워치 잠금을 획득하므로 다른 스레드의 콜백이 끝날 때까지 대기할 수 있습니다.

**See also**

[`ioMod`](#iomod) · [`ioDel`](#iodel) · [`ExEvCnt::getEvent`](ExEvCnt.md#getevent) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [예제](#examples)

## ioMod

등록된 콜백과 감시 조건을 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

bool ioMod(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
```

**Arguments**

- `callback` — 이름이 있는 [ExCallback](ExCallback.md#excallback) 객체입니다. 실행할 때 `ExWatch*`와 `const epoll_event*`를 받습니다.
- `mux_fd` — Linux의 열린 파일 디스크립터 또는 Windows의 대기 가능한 핸들입니다.
- `events` — Linux에서 감시할 비트의 조합입니다. Windows에서는 핸들의 신호를 기다립니다.

**Library**

`libec2` / `libex2`

**Description**

워치는 `callback`의 주소를 보관합니다. 등록을 교체하거나 해제하고 실행 중인 호출이 모두 끝날 때까지 같은 주소와 호출 대상을 유지해주세요. 수신 워치에서 인자 형식을 유지한 채 [rebind](ExCallback.md#rebind)로 함수를 교체하면 다음 호출부터 반영됩니다. 빈 객체는 거부합니다.

이벤트만 바꿀 때도 콜백을 지정합니다. Linux에서는 보낼 데이터가 있을 때만 `EPOLLOUT`을 추가하고 전송이 끝나면 해제해주세요. Windows에서는 콜백만 바뀝니다.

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
#include <extk2.h>

bool ioDel(const ExIoFd mux_fd);
```

**Arguments**

- `mux_fd` — Linux의 열린 파일 디스크립터 또는 Windows의 대기 가능한 핸들입니다.

**Library**

`libec2` / `libex2`

**Description**

디스크립터를 닫지 않습니다. 번호가 재사용되기 전에 감시를 해제한 뒤 직접 닫아주세요. Linux의 epoll 루프는 등록 번호를 확인해 이번 대기에서 받은 이전 등록의 이벤트를 건너뜁니다. Windows에서 다른 스레드가 핸들을 기다리는 중이면 대기를 깨우고 그 대기가 끝난 뒤 삭제를 완료합니다. 삭제가 성공한 뒤 핸들을 닫아주세요.

**Returns**

등록을 해제하면 `true`입니다. 등록이 없거나 운영체제에서 해제에 실패하면 `false`입니다. 정지를 요청한 뒤에는 소유 스레드만 `fini()` 전에 등록을 해제할 수 있습니다.

**Classification**

Linux, Windows. 등록 변경은 워치 잠금을 획득하므로 다른 스레드의 콜백이 끝날 때까지 대기할 수 있습니다.

**See also**

[`ioAdd`](#ioadd) · [`ioMod`](#iomod) · [예제](#examples)

## post

다른 워치에서 실행할 일을 미리 할당한 큐에 넣습니다.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t PostCapacity = 64U;
bool setPostBudget(size_t limit) noexcept;
size_t getPostBudget() const noexcept;
bool setTimerCheckInterval(size_t count) noexcept;
size_t getTimerCheckInterval() const noexcept;
uint64 postOverflows() const noexcept;
template <typename T> class Latest {
public:
    void publish(const T& item) noexcept;
    bool take(T& item) noexcept;
    uint64 replacements() const noexcept;
};
bool post(ExCallback& callback, const void* payload = nullptr);
struct Post {
    Post() noexcept = default;
    Post(ExCallback& cb, const void* data = nullptr) noexcept;
};
bool postBatch(const Post* items, size_t count);
```

**Arguments**

- `callback`, `cb` — 수신 워치와 데이터를 인자로 받는 `ExCallback` 객체입니다.
- `payload`, `data` — 대상 워치에 빌려주는 포인터입니다. 콜백이 받는 자료형과 일치해야 합니다.
- `limit` — 한 차례에 실행할 게시 콜백 수의 상한입니다. 1부터 `PostCapacity`까지 지정합니다.
- `items`, `count` — `postBatch()`에 넘길 `Post` 배열과 항목 수입니다. 1부터 `PostCapacity`까지 유효합니다. 빈칸이 `count`개보다 적으면 묶음 전체를 거절합니다.
- `count` — `setTimerCheckInterval()`에서 만료 여부를 확인할 때까지 처리할 게시 콜백 수입니다. 기본값은 8이며 1부터 64까지 지정합니다.
- `item` — `Latest<T>`가 복사할 값 또는 최신 값을 받을 변수입니다. `T`는 기본 생성할 수 있어야 하며 단순 복사와 단순 복사 대입을 지원해야 합니다.

**Library**

`libec2` / `libex2`

**Description**

`post(cb, payload)`와 `Post{cb, payload}`는 이름이 있는 `ExCallback`의 주소를 보관합니다. 수신 워치는 `cb(this, payload)`를 호출합니다. 송신자가 작업을 게시하기 전에 콜백을 설정해주세요. 모든 송신이 끝나고 대기 중이거나 실행 중인 작업이 모두 끝난 뒤에 `reset()`을 호출하거나 콜백을 소멸시킬 수 있습니다. 같은 캡처를 여러 워치에서 동시에 실행하면 안 됩니다. 수신 워치에서 인자 형식을 유지한 채 [rebind](ExCallback.md#rebind)로 함수를 바꾸면 대기 중인 작업에도 적용됩니다. 빈 콜백으로 만든 항목은 거부합니다.

여러 송신자는 원자 연산으로 지정한 큐의 용량 안에서 필요한 만큼 예약합니다. 호출 정보를 모두 쓴 다음 고정 링에 공개하므로 먼저 예약한 송신자가 멈춰도 다른 송신자가 남은 칸을 사용할 수 있습니다. 수신 워치는 공개 순서대로 한 칸씩 돌려준 뒤 워치 잠금을 잡은 상태에서 호출합니다. 기본 처리 한도는 한 차례에 64건입니다.
`init()` 전에 `setPostBudget(16)`을 호출하면 큐 용량은 그대로 두고 한 차례에 최대 16건씩 처리합니다.
타이머가 있으면 지정한 간격마다 만료 여부를 확인하고, 만료됐으면 루프로 돌아갑니다. 간격이 짧을수록 시계를 자주 읽습니다.
남은 작업은 순서를 유지한 채 다시 깨워 처리합니다.
이미 실행 중인 콜백을 중단하지는 않습니다. 중첩 호출은 완료 순서가 다를 수 있습니다.

`postOverflows()`는 마지막 초기화 이후 빈칸이 모자라 게시를 거부한 횟수입니다.
[4칸 큐 시험](../../../../appdemo/tests/watch_common.cpp)처럼 3칸을 채우고 2건을 묶어 보내면 거부 횟수가 1 늘고 남은 1칸은 그대로입니다. 입력이 잘못됐거나 워치가 종료 중이면 거부 횟수에 넣지 않습니다.
주기적으로 읽는 상태값에는 별도의 뮤텍스가 보호하는 `ExWatch::Latest<T>` 한 칸을 사용할 수 있습니다.
`publish(value)`로 값을 덮어쓰고 `take(out)`으로 한 번 꺼냅니다.
비어 있으면 `false`를 반환합니다. `replacements()`는 읽기 전에 덮어쓴 횟수입니다.
이 채널은 큐를 사용하지 않고 워치를 깨우지 않습니다.

Linux와 Windows 모두 64비트 원자 연산이 항상 잠금 없이 실행되는 환경에서만 이 큐를 사용할 수 있습니다. 작업을 게시할 때 큐를 뮤텍스로 잠그지 않습니다. 여러 송신자가 경쟁하면 재시도 횟수와 전달 시간에 상한이 없습니다. 대기 중인 워치를 깨울 때 Linux에서는 비차단 `eventfd`를 사용하고 Windows에서는 뮤텍스로 보호하는 수동 리셋 이벤트를 사용합니다.

종료 시에는 진행 중인 송신자가 빠져나갈 때까지 `fini()`가 기다립니다. 먼저 송신 스레드에 종료를 요청하고 종료될 때까지 기다려주세요. 게시 중인 스레드를 강제로 종료하거나 비동기 방식으로 취소하면 안 됩니다. 수신 루프가 끝난 뒤 워치를 정리하거나 다시 초기화해주세요.

`postBatch()`는 같은 워치에 보낼 여러 항목을 한 번에 접수합니다. 하나라도 유효하지 않거나 남은 공간이 부족하면 전부 거부합니다. 접수한 항목은 다른 송신자의 게시가 사이에 끼지 않고 배열 순서대로 호출을 시작합니다. 접수 후 종료 요청이 오면 아직 실행하지 않은 항목은 취소될 수 있습니다. 배열은 함수가 반환하면 재사용할 수 있습니다.

워치는 각 항목을 호출하기 직전에 큐의 한 칸을 돌려줍니다. 중첩 루프가 실행되면 같은 묶음의 남은 항목부터 확인합니다. 예외 처리를 지원하는 빌드에서 게시 콜백이 예외를 던지면 워치는 다시 깨울 신호를 보낸 뒤 예외를 전파합니다. 호출자가 예외를 처리하고 [process()](#process)를 다시 실행하면 실패한 항목을 건너뛰고 남은 항목부터 이어갑니다. 기본 작업 스레드가 예외를 처리해 루프를 자동으로 다시 시작하지는 않습니다.

큐는 호출 정보와 포인터만 복사합니다. 소유자는 호출이 끝날 때까지 대상, 캡처, 참조 대상과 데이터를 유지합니다. 처리 중인 데이터는 변경하지 말아주세요. 종료할 때는 송신을 먼저 중지하고 수신 워치의 `fini()`가 성공한 뒤에만 저장 공간을 재사용해주세요. 미처리 항목은 취소됩니다.

**Returns**

`setPostBudget()`과 `setTimerCheckInterval()`은 초기화 전에 유효한 값을 지정하면 `true`를 반환합니다. 그 밖에는 설정을 유지하고 `false`를 반환합니다.
`getPostBudget()`은 처리 한도를, `getTimerCheckInterval()`은 타이머 검사 간격을 반환합니다. 두 설정 모두 `fini()` 뒤에도 유지됩니다.

`post()`와 `postBatch()`는 작업을 접수하면 `true`를 반환합니다. 워치를 초기화하지 않았거나 워치가 정지한 경우, 입력이 잘못된 경우, 큐에 공간이 부족한 경우에는 `false`를 반환합니다. 작업을 게시한 뒤 워치를 깨우는 과정에서 복구할 수 없는 오류가 발생하면 워치에 정지를 요청하지만 반환값은 `true`입니다. 이미 접수한 항목을 다시 게시하지 말아주세요. 콜백이 `Ex_Halt`를 반환해도 워치가 정지합니다.

**Classification**

Linux, Windows. 초기화한 워치에 여러 스레드에서 게시할 수 있습니다.

**See also**

[ExCallback](ExCallback.md#excallback) · [fini](#fini) · [appdemo](../app/appdemo.md#watch-pilot)

## beginModal

GUI 담당 워치에서 모달 루프를 등록하고 응답, 취소 또는 정지 요청이 올 때까지 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

enum class ExModalEnd : uint8 {
    Pending, Answered, Cancelled, Halted, Invalid, DepthLimit
};
struct ExModalResult { ExModalEnd end; void* value; };

// ExModalHandle
ExModalHandle() noexcept = default;
explicit operator bool() const noexcept;

// ExModalCtrl
ExModalCtrl() noexcept = default;
~ExModalCtrl() noexcept;
ExModalEnd status() const noexcept;

// ExWatch

uint32 guiloop(uint32 hook = ExHookProc::Process);
[[nodiscard]] ExModalHandle beginModal(ExModalCtrl& ctrl);
[[nodiscard]] ExModalResult runModal(ExModalCtrl& ctrl);
[[nodiscard]] bool endModal(ExModalHandle handle, void* value = nullptr);
[[nodiscard]] bool cancelModal(ExModalHandle handle);
size_t modalDepth() const noexcept;
size_t modalLimit() const noexcept;
size_t modalPeak() const noexcept;
```

**Arguments**

- `hook` — `guiloop()`의 기본값은 `ExHookProc::Process`이며 현재 구현은 이 값을 사용하지 않습니다.
- `ctrl` — 호출자가 스택에 만든 새 `ExModalCtrl`입니다. 복사와 이동을 금지하며 등록한 스레드에서 역순으로 정리합니다.
- `handle` — 응답자에게 복사해 전달할 `ExModalHandle`입니다. 같은 주소에 새로 만든 제어 객체에는 이전 핸들이 적용되지 않습니다.
- `value` — 호출자가 소유하는 응답 포인터입니다. 응답을 읽을 때까지 대상을 유지합니다.

**Library**

`libex2`

**Description**

모달 루프를 등록하고 실행하거나 응답하고 취소할 때는 같은 `ExWatch` 객체를 사용합니다. `exWatchDisp`를 지정하면 이 워치만 모달 루프에 진입할 수 있습니다. 단일 스레드 GUI에서는 Main Watch가, [`ExApp::runGui()`](ExApp.md#rungui) 실행 중에는 GUI 스레드의 워치가 등록과 실행을 맡습니다. 두 구성 모두 메시지 큐 `exMsgList`와 `ExApp::mainWnd`를 공유하므로 보조 워치는 자신의 루프에서 GUI 메시지를 꺼낼 수 없습니다. 다른 스레드가 [`enter()`](#enter)로 `exWatchDisp`의 잠금을 획득해도 모달 루프를 실행할 수 없습니다. GUI 스레드에 열기를 요청하려면 [`post()`](#post)로 작업을 전달합니다. `ExModalCtrl::status()`로 현재 상태를 조회하고, 응답 값은 `runModal()`이 반환한 `ExModalResult::value`에서 읽습니다.

다른 워치에서는 `beginModal()`이 빈 핸들을, `guiloop()`이 `EXIT_FAILURE`를 반환하고 `WM_QUIT`를 비롯한 대기 메시지는 그대로 남습니다. 이때 새로 만든 `ctrl`의 상태는 `Pending` 그대로이므로 등록 성공 여부는 반드시 반환한 핸들로 확인해주세요. 등록 후 `exWatchDisp`가 다른 워치를 가리키면 이전 워치의 `runModal()`은 `Invalid`를 반환합니다. `exWatchDisp`가 없는 독립 실행 환경에서는 호출자가 잠금을 소유하고, 현재 스레드에 등록된 워치이거나 상태가 `Idle`인 워치로만 실행할 수 있습니다.

등록을 마친 뒤 복사한 핸들은 루프가 끝나도 `bool`로 변환하면 `true`입니다. 이 값은 등록 번호가 있다는 뜻입니다. 이미 끝난 루프에 응답하면 `endModal()`과 `cancelModal()`은 `false`를 반환합니다. 제어 객체의 주소를 다시 사용해도 이전 핸들로 새 루프에 응답할 수 없습니다.

`runModal()`은 진입할 때 남은 게시 작업을 먼저 확인합니다. 한 차례에 메시지를 최대 64개, 만료된 타이머를 최대 64개 처리한 뒤 메인 윈도우가 있으면 [flush()](ExWindow.md#flush)와 [ExApp::collect()](ExApp.md#collect)를 호출합니다. 메시지가 남았으면 입출력을 기다리지 않고 확인합니다. 메인 윈도우의 캔버스에서 프레임 처리가 실패했으면 다음 타이머와 프레임 재시도 중 더 이른 시각까지만 기다립니다.

`beginModal()`로 등록한 뒤 위젯을 표시하고 `runModal()`을 한 번 호출합니다. 포커스 콜백이 먼저 응답하면 대기 없이 복귀합니다. 실행 전에 호출자가 돌아가면 지역 제어 객체의 소멸자가 등록을 해제합니다.

`endModal()`과 `cancelModal()`은 최초 응답만 기록합니다. 다른 스레드에서 응답하면 필요하면 워치를 깨웁니다. 바깥 단계에 먼저 응답해도 안쪽 루프는 계속 실행됩니다. 현재 단계에 응답하면 진행 중인 콜백을 마치고 루프가 복귀할 때 그 단계만 제거합니다. 아직 호출하지 않은 게시 작업, 타이머와 I/O는 다음 처리 기회까지 보존합니다. 응답 처리는 활성 등록을 최대 `modalDepth()`개 검색합니다.

`modalDepth()`는 복귀 전인 등록 수, `modalLimit()`은 상한, `modalPeak()`는 워치 생성 이후 최대 깊이입니다. `ExMainLoop()`도 한 단계입니다. 사용률이 처음 80% 이상이 되면 경고를 기록합니다.

**Returns**

`guiloop()`은 등록 실패 시 `EXIT_FAILURE`를 반환합니다. 등록되면 직접 처리한 `WM_QUIT`의 `wParam`을 반환하고, 워치 정지로 끝나면 `0`을 반환합니다.

`beginModal()`은 등록에 성공하면 핸들을, 실패하면 빈 핸들을 반환합니다. `ctrl.status()`로 깊이 초과(`DepthLimit`), 워치 정지(`Halted`), 이전 단계의 종료 처리 중 등록 시도(`Invalid`)를 구분합니다. `endModal()`과 `cancelModal()`은 첫 응답을 기록하면 `true`를 반환합니다. 워치가 정지했거나 핸들이 유효하지 않거나 이미 응답한 경우에는 `false`입니다. `runModal()`은 종료 사유 `end`와 응답 값 `value`를 반환합니다. `Answered`이면 `nullptr`도 정상 응답입니다. `Cancelled`는 취소, `Halted`는 워치 정지, `Invalid`는 잘못된 실행 요청을 뜻합니다.

**Classification**

Linux, Windows의 GUI 빌드에서만 지원합니다. 등록·실행·깊이 조회는 잠금을 보유한 워치 스레드에서 처리합니다. 응답과 취소는 다른 스레드에서도 가능합니다. 모든 응답자가 작업을 끝낼 때까지 워치를 유지합니다.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`ExDialog::exec`](ExDialog.md#exec) · [예제](#examples)

## ExWatchGroup

등록 비용의 합이 가장 작은 워치를 선택합니다.

**Synopsis**

```cpp
#include <extk2.h>

struct Worker { ExWatch* watch; uint64 load = 0U; };
ExWatchGroup(Worker* workers, size_t count) noexcept;
ExWatch* acquire(uint32 cost) noexcept;
bool release(ExWatch* watch, uint32 cost) noexcept;
```

**Arguments**

- `workers`, `count` — 초기화한 워치를 한 번씩 나열한 `ExWatchGroup::Worker` 배열과 원소 수입니다. 그룹을 사용하는 동안 배열과 워치를 유지해주세요.
- `watch` — `acquire()`가 반환한 워치입니다. `release()`에 전달합니다.
- `cost` — 예상 작업 비용을 나타내는 양수입니다. 작업을 배정하고 해제할 때 같은 값을 사용합니다.

**Library**

`libec2` / `libex2`

**Description**

한 스레드에서 워치별 누적 비용을 관리합니다. `acquire()`는 누적 비용이 가장 낮은 워치를 선택해 `cost`를 더합니다. 비용이 같으면 배열에서 앞선 워치를 선택합니다. `ioAdd()`가 실패하거나 `ioDel()`로 감시를 해제하면 `release()`로 비용을 빼주세요. `Ex_Remove`로 자동 해제된 항목도 마찬가지입니다. 그룹은 감시 중인 디스크립터를 다른 워치로 옮기거나 실제 CPU 사용률을 측정하지 않습니다.

**Returns**

`acquire()`는 선택한 워치의 포인터를 반환합니다. 정지한 워치와 비용을 더하면 합계가 `UINT64_MAX`를 넘는 워치는 건너뜁니다. `cost`가 0이거나 선택할 워치가 없으면 `nullptr`을 반환합니다. `release()`는 지정한 워치의 합계에서 양수인 `cost`를 뺄 수 있으면 차감한 뒤 `true`를 반환합니다. 그 밖에는 합계를 유지하고 `false`를 반환합니다.

**Classification**

Linux, Windows. 한 스레드에서 관리합니다.

**See also**

[ioAdd](#ioadd) · [ioDel](#iodel) · [appdemo](../app/appdemo.md#watch-pilot)

## enter

워치의 재귀 잠금을 획득합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool enter() const;
```

**Library**

`libec2` / `libex2`

**Description**

이벤트 루프는 입출력 대기에 들어갈 때 잠금을 한 단계 풀고, 대기에서 돌아오면 다시 잠급니다. 콜백을 실행하거나 Windows 메시지를 처리하는 동안에는 잠금을 유지합니다. 루프에 진입하기 전에 같은 잠금을 여러 번 획득하면 대기 중에도 다른 스레드가 진입하지 못할 수 있습니다.

다른 스레드에서 워치 잠금으로 보호하는 공유 데이터를 읽거나 바꾸려면 `enter()`에 성공한 뒤 접근하고 [`leave()`](#leave)로 잠금을 풀어주세요. 위젯 갱신은 `exWatchDisp`에 작업을 게시한 뒤 GUI 스레드의 콜백에서 상태를 바꾸고 [`damage()`](ExWidget.md#damage)를 호출합니다. 게시 함수가 필요한 [깨우기](#wakeup)를 처리합니다.

잠금을 획득해도 호출 스레드는 그대로입니다. GUI 스레드에서 실행할 작업은 [`post()`](#post)로 전달합니다. 두 워치를 함께 잠글 때는 획득 순서를 통일해주세요. 한쪽 잠금을 잡은 채 상대 스레드의 응답을 기다리면 교착 상태가 발생할 수 있습니다.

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
#include <extk2.h>

bool leave() const;
```

**Library**

`libec2` / `libex2`

**Description**

`enter()`에 성공한 횟수만큼 소유 스레드에서 호출합니다. 화면 갱신을 요청했다면 잠금을 푼 다음 `wakeup()`을 호출해주세요.

**Returns**

잠금을 풀면 `true`입니다.

**Classification**

Linux, Windows. 잠금 소유 스레드에서 호출합니다.

**See also**

[`enter`](#enter) · [`wakeup`](#wakeup) · [예제](#examples)

## isOwner

현재 스레드가 워치 잠금을 보유하고 있는지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isOwner() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

잠금을 획득하거나 재귀 횟수를 바꾸지 않습니다. 스레드에 등록된 워치는 [`ExThread::self()`](ExThread.md#self)로 확인합니다.

**Returns**

호출 스레드가 잠금을 보유하면 `true`입니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`enter`](#enter) · [`leave`](#leave) · [`ExApp::runGui`](ExApp.md#rungui)

## wakeup

대기 중인 워치에 신호를 보냅니다.

**Synopsis**

```cpp
#include <extk2.h>

bool wakeup() const;
```

**Library**

`libec2` / `libex2`

**Description**

`init()`으로 준비한 이벤트에 신호를 보내 루프를 다시 실행합니다. GUI 루프는 대기 중인 메시지와 화면 갱신을 처리합니다. 메시지 게시 함수와 가장 이른 타이머를 예약하는 `start()`는 필요한 신호를 직접 보냅니다.

**Returns**

신호 전송에 성공하면 `true`입니다.

**Classification**

Linux, Windows. 어느 스레드에서나 호출할 수 있습니다.

**See also**

[`ExEvCnt::signal`](ExEvCnt.md#signal) · [`ExTimer::start`](ExTimer.md#start) · [`ExEmitMessage`](Global.md#exemitmessage) · [예제](#examples)

## setHalt

워치의 종료를 요청하고 상태를 읽습니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 setHalt(uint32 r = Ex_Halt);
uint32 getHalt() const;
```

**Arguments**

- `r` — `Ex_Halt`를 포함하는 종료 코드입니다.

**Library**

`libec2` / `libex2`

**Description**

`setHalt()`는 종료 비트를 원자적으로 기록하고 첫 종료 요청에서 워치를 깨웁니다. 다른 반환 플래그를 함께 지정해도 동작합니다. 입출력과 타이머 콜백은 `Ex_Halt`를 반환할 수 있습니다. `proc()`은 각 훅의 반환값을 무시하므로 시작 훅에서는 직접 `setHalt()`를 호출합니다. 현재 콜백은 끝까지 실행됩니다.

**Returns**

두 함수 모두 현재 상태 비트를 반환합니다. `ExIsHalt(watch.getHalt())`로 검사합니다. `0`은 정지 요청이 없다는 뜻입니다.

**Classification**

Linux, Windows. 초기화된 워치의 종료 플래그를 여러 스레드에서 읽고 설정할 수 있습니다.

**See also**

[`fini`](#fini) · [`wakeup`](#wakeup) · [`ExCallbackRet`](ExCallback.md#excallbackret) · [예제](#examples)

## getTick

워치의 기준 시각과 현재 시각을 구분해 읽습니다.

**Synopsis**

```cpp
#include <extk2.h>

uint64 getTick() const;
uint32 getTickMs() const;
static uint64 tickAppLaunch;

uint64 ExGetTickCount();
```

**Library**

`libec2` / `libex2`

**Description**

`getTick()`은 워치가 초기화될 때, 타이머 처리 전과 입출력 콜백 처리를 마칠 때 기록한 시각입니다. 입출력 콜백 안에서는 대기 전 값일 수 있습니다. 워치는 타이머를 처리할 때 이 시각을 기준으로 만료 여부를 판단합니다. [타이머 실행 순서](ExTimer.md#start)는 두 만료 시각을 직접 비교해 정합니다. `tickAppLaunch`는 라이브러리 초기화 시점의 값입니다. 소요 시간은 작업 전후에 전역 함수 `ExGetTickCount()`로 읽은 두 값의 차이로 구합니다. Linux에서는 `CLOCK_MONOTONIC`을 읽고 Windows에서는 `QueryPerformanceCounter()` 값을 마이크로초로 환산합니다. Windows 핸들의 대기 시간은 밀리초 단위로 올림합니다.

**Returns**

기본 단위는 마이크로초입니다. `getTickMs()`는 32비트 밀리초 값으로 약 49.7일마다 순환합니다.

**Classification**

Linux, Windows. 저장된 시각은 그 워치의 루프에서 읽어주세요.

**See also**

[`ExTimer::tick`](ExTimer.md#tick) · [`ExTimer::start`](ExTimer.md#start) · [예제](#examples)

## Examples

**타이머로 모달 루프 종료하기**

GUI 스레드에서 `exWatchDisp`가 가리키는 워치의 잠금을 유지한 채 `waitForTimer(*exWatchDisp)`를 호출해주세요. 타이머 콜백은 모달 루프를 등록할 때 사용한 워치와 핸들로 응답합니다. 지역 객체의 수명이 끝나기 전에 `timer.fini()`로 타이머의 연결을 해제합니다.

```cpp
#include <extk2.h>

struct TimedReply {
    ExWatch& watch;
    ExModalHandle handle;

    uint32 finish(ExTimer*, ExCbInfo*) {
        (void)watch.endModal(handle);
        return Ex_Remove;
    }
};

bool waitForTimer(ExWatch& watch) {
    ExModalCtrl ctrl;
    TimedReply reply{watch, watch.beginModal(ctrl)};
    if (!reply.handle) return false;
    ExTimer timer;
    timer.init(&watch, &reply, &TimedReply::finish);
    timer.start(10U);
    const auto result = watch.runModal(ctrl);
    timer.fini();
    return result.end == ExModalEnd::Answered;
}
```

**Linux와 Windows에서 작업 게시하기**

`Reply`를 송신 스레드보다 먼저 준비합니다. Main Watch가 두 항목을 처리하거나 종료할 때까지 `Reply`와 배열을 유지합니다. `total`은 Main Watch에서만 변경합니다.

```cpp
#include <extk2.h>

struct Reply {
    unsigned total = 0;
    const unsigned values[2] = {1, 2};
    ExCallback callback;

    bool init() {
        return callback.bind<ExWatch, const unsigned>(
            [this](ExWatch*, const unsigned* n) { total += *n; });
    }
    bool send(ExWatch& mainWatch) {
        const ExWatch::Post items[] = {{callback, values}, {callback, values + 1}};
        return mainWatch.postBatch(items, 2);
    }
};
```

입출력 슬롯 8개와 게시 큐 4칸을 소유자가 제공합니다. 워치가 먼저 소멸하도록 저장소부터 선언합니다. 보조 워치는 시작할 때 미리 신호를 보낸 이벤트를 등록합니다. 콜백이 누적값을 읽고 `Ex_Halt`를 반환합니다. 스레드 종료를 기다린 뒤 `count=3`을 확인해주세요.

```cpp
#include <extk2.h>
#include <cstdio>

struct DeviceWatch : ExWatch {
    ExEvCnt evcnt;
    ExCallback input{this, &DeviceWatch::readReady};
    uint64 count = 0;
    DeviceWatch() : ExWatch("device") {
        hookStartup = ExHookProc(this, &DeviceWatch::open);
        hookCleanup = ExHookProc(this, &DeviceWatch::close);
    }
    uint32 open(uint32) {
        if (!ioAdd(input, evcnt)) setHalt();
        return Ex_Continue;
    }
    uint32 readReady(ExWatch*, const epoll_event*) {
        evcnt.getEvent(&count);
        return Ex_Halt;
    }
    uint32 close(uint32) {
        ioDel(evcnt);
        evcnt.fini();
        return Ex_Continue;
    }
};

int main() {
    ExWatch mainWatch("main");
    if (!ExModule::init(&mainWatch, "./device")) return 1;
    ExWatch::Storage<8, 4> storage;
    DeviceWatch worker;
    const bool started = worker.evcnt.init() && worker.evcnt.setEvent(3) && worker.init(storage);
#ifdef WIN32
    const bool ok = started && worker.join(INFINITE);
#else
    const bool ok = started && worker.join();
#endif
    worker.fini();
    ExModule::fini();
    if (!ok) return 1;
    std::printf("count=%llu\n", static_cast<unsigned long long>(worker.count));
    return worker.count == 3 ? 0 : 1;
}
```

Linux에서 다음 코드는 비차단 디스크립터를 감시합니다. `writePending()`으로 쓰기 알림을 켜고, 보낼 데이터를 처리하면 다시 끕니다. `detach()`는 감시를 해제한 뒤 디스크립터를 닫습니다.

```cpp
#include <extk2.h>
#include <unistd.h>
#include <cerrno>

struct SerialPort {
    ExWatch& loop;
    int fd;
    ExCallback input{this, &SerialPort::onEvent};
    bool attach() { return loop.ioAdd(input, fd); }
    bool writePending(bool pending) {
        const uint32 events = pending ? (EPOLLIN | EPOLLOUT) : EPOLLIN;
        return loop.ioMod(input, fd, events);
    }
    uint32 onEvent(ExWatch*, const epoll_event* ev) {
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
#include <extk2.h>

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

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#exwatch-클래스) · [API 색인](README.md)
