# ExCallback 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCallback.md)

리스너를 등록하고 콜백 인자로 입력 정보를 확인합니다. 콜백의 반환 코드로 다음 리스너에게 입력을 전달할지 결정합니다.

[libex2/excu/excallback.h](../../../../libex2/excu/excallback.h) · [libex2/extk/excbfunc.h](../../../../libex2/extk/excbfunc.h) · [libex2/excu/extypes.h](../../../../libex2/excu/extypes.h) · [libex2/excu/excallback.cpp](../../../../libex2/excu/excallback.cpp) · [libex2/extk/exwproc.cpp](../../../../libex2/extk/exwproc.cpp) · [libex2/extk/exapp.h](../../../../libex2/extk/exapp.h)

[`ExCallback`](#excallback) · [`ExPolyFunc`](#expolyfunc) · [`ExCallbackPool`](#excallbackpool) · [`ExCallbackHandle`](#excallbackpool) · [`ExCallbackBatch`](#excallbackpool) · [`bind`](#bind) · [`rebind`](#rebind) · [`ExCallbackList`](#excallbacklist) · [`ExListenerList`](#exlistenerlist) · [`ExDrawFunc`](#exdrawfunc) · [`ExFlushFunc`](#exflushfunc) · [`ExCbInfo`](#excbinfo) · [`ExCallbackType`](#excallbacktype) · [`ExCallbackRet`](#excallbackret) · [`Ex_CbActivate`](#ex_cbactivate)

콘솔 앱은 `<excu2.h>`의 [ExCallback](#excallback)과 [ExCbInfo](#excbinfo)를 사용합니다. GUI 앱은 `<extk2.h>`를 포함해 같은 콜백과 함께 [ExDrawFunc](#exdrawfunc)와 [ExFlushFunc](#exflushfunc)를 사용합니다. [위젯의 이름 있는 이벤트](ClassHierarchy.md#libexux)는 `<exux2.h>`에서 [`ExBasic::on()`](ExBasic.md#on)으로 연결합니다.

## ExCallback

필터, 핸들러, 타이머와 트리 순회에 쓰는 함수를 감쌉니다.

**Synopsis**

```cpp
#include <extk2.h>

ExCallback() noexcept;
ExCallback(const ExCallback&) = delete;
ExCallback& operator=(const ExCallback&) = delete;
ExCallback(ExCallback&&) = delete;
ExCallback& operator=(ExCallback&&) = delete;
bool unbind() noexcept;
bool registered() const noexcept;
bool pendingRemoval() const noexcept;
[[nodiscard]] bool tryCopyFrom(const ExCallback& src) noexcept;
bool bound() const noexcept;
bool reset() noexcept;
uint32 operator()(const void* source, const void* info) const;
template <typename A, typename B, typename C>
ExCallback(uint32 (*f)(A*, B*, C*), A* d) noexcept;
template <typename A, typename B, typename C>
ExCallback(A* d, uint32 (A::*f)(B*, C*)) noexcept;
```

**Arguments**

- `source`, `info` — 호출 대상에 전달할 송신자와 인자입니다.

- `src` — [호출 대상을 복사](#excallbackpool)할 원본입니다. 원본의 목록 등록은 유지됩니다.
- `f` — 일반 함수, 정적 멤버 함수 또는 멤버 함수 포인터입니다.
- `d` — 일반 함수의 첫 인자 또는 멤버 함수를 호출할 수신자입니다.

**Library**

`libec2` / `libex2`

**Description**

호출 대상과 함수 포인터를 보관합니다. 별도 메모리를 할당하지 않으며 대상의 수명을 연장하지 않습니다. 리스너는 `link()`, 타이머는 `initBound()`로 수명을 연결할 수 있습니다.

수신자에는 변경 가능한 포인터를 사용해주세요. 데이터가 없을 때는 첫 인자를 `void*`로 선언하고 `static_cast<void*>(nullptr)`을 전달해 형식을 지정합니다. 캡처가 없는 람다는 앞에 `+`를 붙여 함수 포인터로 바꿀 수 있습니다.
캡처 람다는 [bind](#bind)로 같은 객체 안에 저장합니다.

`ExCallback`은 복사하거나 이동할 수 없습니다. 목록에 등록할 때는 이름이 있는 변경 가능한 객체를 전달합니다. 한 객체는 한 번에 한 목록의 한 항목으로만 등록할 수 있습니다. 같은 함수를 여러 곳에 등록하려면 등록마다 객체를 준비합니다.

워치의 [post](ExWatch.md#post), [ioAdd](ExWatch.md#ioadd), [ioMod](ExWatch.md#iomod)에도 `ExCallback&`을 직접 전달합니다. 첫 인자는 실행하는 `ExWatch*`, 둘째 인자는 데이터 또는 `const epoll_event*`입니다. 워치가 주소를 빌려 쓰므로 `registered()`와 `pendingRemoval()`로는 워치 사용 여부를 확인할 수 없습니다.

다른 콜백 안에서 `action(sender, info)`를 직접 호출하면 현재 스레드에서 즉시 실행합니다. 두 인자의 실제 형식은 대상 함수와 일치해야 합니다. 호출자는 결과를 그대로 반환하거나 필요한 플래그만 전달할 수 있습니다. 예를 들어 목록이 호출한 A가 B의 `Ex_Remove`를 그대로 반환하면 목록은 A를 제거합니다. B의 등록은 바뀌지 않습니다.

`cb.unbind()`는 그 객체의 목록 등록만 해제합니다. 함수와 수신자 정보는 유지하며 게이트나 타이머 설정에는 영향을 주지 않습니다. 호출 도중에 해제하면 중첩 호출에서도 곧바로 건너뜁니다. 같은 객체를 다시 등록하려면 가장 바깥쪽 호출이 끝날 때까지 기다려야 합니다. 객체가 먼저 소멸하면 목록에서 빠지고, 목록이 먼저 소멸하면 객체의 등록이 해제됩니다. 수신자와 캡처는 마지막 호출이 끝날 때까지 유지해주세요.

**Returns**

`registered()`는 노드가 목록에 연결된 동안, `pendingRemoval()`은 그중 삭제를 예약한 동안 `true`입니다. 삭제를 예약하면 두 값 모두 `true`이고 최외곽 호출이 끝나면 둘 다 `false`입니다. 삭제 예정 노드에 직접 등록, `bind()`, [rebind](#rebind), `reset()` 또는 복사 대상 쓰기를 시도하면 같은 삭제 기간에 한 번 경고합니다.

`unbind()`는 등록을 해제하면 `true`, 미등록 상태이거나 이미 해제를 요청했으면 `false`를 반환합니다.

`bound()`는 호출 대상이 있으면 `true`를 반환합니다. 목록 등록 여부는 검사하지 않습니다.
`reset()`은 호출 대상을 비우면 `true`를 반환합니다. 이미 비어 있어도 성공합니다. 목록에 등록되어 있거나 해제 대기 중이면 `false`를 반환합니다. 캡처를 생성·호출·소멸하는 중이거나 게이트 또는 타이머가 캡처를 사용하고 있어도 실패합니다.
`operator()`는 호출 결과를 반환하고 빈 객체는 `Ex_Continue`를 반환합니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExCbInfo`](#excbinfo) · [`ExCallbackRet`](#excallbackret) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [예제](#examples)

## ExPolyFunc

호출 형식과 캡처 용량을 컴파일할 때 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

template <typename Signature, size_t Bytes = 0>
class ExPolyFunc;
```

**Arguments**

- `Signature` — 수신자나 사용자 데이터를 제외한 호출 형식입니다. 예를 들어 워치 훅은 `uint32(uint32)`를 사용합니다.
- `Bytes` — 객체 안에 보관할 캡처의 최대 바이트 수입니다.

**Library**

`libec2` / `libex2`

**Description**

일반 함수와 멤버 함수는 등록할 때의 포인터 형식으로 호출하고 비교합니다. 수신자와 사용자 데이터는 소유자가 관리합니다. 형식이 지워진 이벤트와 I/O 인자는 실제 객체 및 읽기 전용 여부와 일치해야 합니다.

`Bytes`가 0이면 호출 정보만 복사합니다. `ExFlushFunc`과 `ExHookProc`이 이 방식을 사용합니다. `Bytes`가 양수이면 `fits<F>()`, `bind(fn)`, `reset()`으로 고정 공간을 사용합니다. 캡처가 너무 크거나 정렬 조건에 맞지 않으면 컴파일할 때 거부합니다. 캡처를 호출하는 동안 소유자를 이동하거나 파괴할 수 없습니다.

**Returns**

빈 호출 대상은 `uint32` 형식에서 `Ex_Continue`를 반환하며 `void` 형식에서는 아무 작업도 하지 않습니다. `bind()`는 빈 저장소에 등록하면, `reset()`은 생성·호출·소멸 중이 아니면 `true`를 반환합니다.

**Classification**

Linux, Windows. C++17.

**See also**

[`ExCallback::bind`](#bind) · [`ExDrawFunc`](#exdrawfunc) · [예제](#examples)

## ExCallbackPool

고정된 수의 등록 슬롯을 미리 준비하고 같은 호출 대상을 여러 목록에 복사합니다.

**Synopsis**

```cpp
#include <extk2.h>

template <typename T, size_t Capacity = 256> class ExCallbackPool;
template <size_t Capacity> class ExCallbackBatch;
using ExCallbackHandle = ExCallbackPoolBase::Handle;

// ExCallbackPoolBase
struct Stats {
    size_t capacity;
    size_t used;
    size_t peak;
    uint64 failures;
    uint64 warnings;
};

// ExCallbackPool<ExCallback, Capacity>
static constexpr size_t capacity = Capacity;
explicit ExCallbackPool(const char* name = "callback") noexcept;
explicit ExCallbackPool(ExWatch& owner, const char* name = "callback") noexcept;
ExCallbackPoolBase::Stats stats() const noexcept;
size_t available() const noexcept;
void flushWarnings() noexcept;

// ExCallbackPoolBase::Handle (ExCallbackHandle)
Handle() noexcept = default;
explicit operator bool() const noexcept;
bool unbind() const noexcept;

// ExCallbackBatch<Capacity>
ExCallbackBatch() noexcept = default;
~ExCallbackBatch() noexcept;
[[nodiscard]] bool add(ExCallbackHandle handle) noexcept;
[[nodiscard]] bool commit() noexcept;
```

**Arguments**

- `T`, `Capacity` — 현재 지원하는 노드는 `ExCallback`입니다. 슬롯 수와 묶음의 최대 등록 수는 양수로 지정합니다. `ExCallbackPool`의 슬롯 수를 생략하면 256개입니다. `ExCallbackBatch`의 최대 등록 수는 별도로 지정합니다.
- `owner`, `name` — 경고를 출력하는 워치와 진단용 이름입니다. 이름은 최대 31바이트까지 복사합니다.
- `handle` — 새로 등록한 항목을 가리키는 핸들입니다.

**Library**

`libec2` / `libex2`

**Description**

풀과 등록 목록은 한 스레드에서 관리합니다. 워치를 시작하기 전이나 소유 스레드에서 풀을 연결합니다. 핸들은 복사할 수 있으며 같은 등록을 가리킵니다. 모든 핸들 사용과 진행 중인 호출이 끝날 때까지 풀을 유지합니다. 해제 대기 중인 슬롯이 남은 상태로 풀을 파괴하면 프로그램이 중단됩니다.

`tryCopyFrom(src)`는 비어 있는 객체에 호출 대상만 복사합니다. 일반 함수, 멤버 함수와 예외 없이 단순 복사 생성하고 단순 소멸할 수 있는 캡처를 지원합니다. 일반 함수와 멤버 함수의 호출 대상은 실행 중에도 복사할 수 있습니다. 실행 중인 캡처와 이동 전용 캡처는 복사할 수 없습니다. 목록 연결 정보는 복제하지 않습니다. 캡처한 포인터와 참조가 가리키는 객체의 수명은 소유자가 관리합니다.

`tryAddCopy()`와 위젯 및 윈도우의 복사 등록 함수는 등록마다 독립된 슬롯을 사용합니다. 개별 해제, 전체 삭제, `Ex_Remove`와 목록 소멸 시 슬롯을 반환합니다. 호출 중 해제한 핸들은 즉시 무효가 되며 슬롯은 가장 바깥 호출이 끝날 때 반환합니다. 슬롯을 재사용해도 이전 세대의 핸들은 무효입니다.

새 핸들을 하나씩 `add()`로 모은 뒤 `commit()`을 호출합니다. 핸들이 비었거나 묶음이 가득 차면 `add()`는 방금 받은 핸들과 이전에 모은 핸들의 등록을 모두 해제합니다. 실패한 묶음은 이후의 `add()`에서도 받은 등록을 해제하며 `commit()`도 실패합니다. 다시 시도할 때는 새 묶음을 만들어주세요.

등록은 `commit()` 전에 이미 목록에 들어갑니다. 묶음을 구성하는 동안에는 이벤트를 전달하지 않습니다. 성공한 `commit()`은 등록을 유지하고 묶음에서 핸들만 비웁니다. `commit()`을 호출하지 않고 묶음을 소멸시키면 등록이 역순으로 해제됩니다.

사용량이 처음 80%에 도달하면 경고합니다. 70% 이하로 줄어들면 다음 경고를 허용합니다. 워치가 있으면 대기 전에 모아서 출력하고 워치가 없으면 즉시 출력합니다. `flushWarnings()`로 보류한 경고를 직접 출력할 수도 있습니다.

**Returns**

`stats()`는 슬롯 수(`capacity`), 사용량(`used`), 최대 사용량(`peak`), 등록 실패 횟수(`failures`), 경고 기준 도달 횟수(`warnings`)를 반환합니다. `available()`은 즉시 사용할 수 있는 슬롯 수입니다. 복사 등록은 풀이 가득 찼거나 복사할 수 없으면 빈 핸들을 반환하며 힙을 사용하지 않습니다. 핸들은 등록이 유효할 때만 참입니다. `unbind()`, `tryCopyFrom()`, `add()`, `commit()`은 성공하면 `true`를 반환합니다.

**Classification**

Linux, Windows. C++17.

**See also**

[`ExWidget::tryAddListenerCopy`](ExWidget.md#addlistener) · [`ExWindow::tryAddFilterCopy`](ExWindow.md#addfilter) · [`ExWindow::tryAddHandlerCopy`](ExWindow.md#addhandler) · [예제](#examples)

## bind

캡처 람다를 `ExCallback` 안에 직접 생성합니다.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t capacity = 4 * sizeof(void*);
template <typename S, typename C, typename F>
static constexpr bool fits() noexcept;
template <typename S, typename C, typename F>
[[nodiscard]] bool bind(F&& next) &;
```

**Arguments**

- `S`, `C` — 실제 송신자와 콜백 인자의 형식입니다. 읽기 전용이면 `const`를 포함해주세요.
- `F`, `next` — `S*`와 `C*`를 받는 호출 대상의 형식과 객체입니다. 이동만 가능한 람다도 전달할 수 있습니다.

**Library**

`libec2` / `libex2`

**Description**

`ExCallback cb;`로 빈 객체를 만들고 `cb.bind<S, C>(fn)`을 호출한 뒤 `cb`를 직접 등록합니다. `ExCallback::List<N>`는 등록한 객체의 주소를 유지합니다. `cb.unbind()`로 목록에서 해제한 뒤 `cb.reset()`으로 캡처를 소멸시킵니다. 게이트는 `unlink()`, 타이머는 `fini()`로 캡처 사용을 끝낼 수 있습니다.

저장 한도는 포인터 네 개 크기입니다. 크기, 정렬 또는 호출 형식이 맞지 않으면 컴파일이 실패합니다. 힙으로 전환하지 않습니다. 캡처의 생성자와 소멸자, 람다 본문에서는 별도로 할당할 수 있습니다.

참조로 캡처한 객체는 마지막 호출까지 유지해주세요. 캡처가 실행 중이면 소유자를 파괴하지 말고 반환 후에 파괴해주세요. 생성·호출·소멸 중에 소유자를 파괴하면 프로그램이 중단됩니다. 등록할 때 지정한 `S`와 `C`는 실제 인자와 일치해야 합니다. 실행할 때 형식을 검사하지 않습니다.

**Returns**

- `fits<S, C, F>()`는 캡처가 저장소에 들어가고 `F`로 생성할 수 있으며 소멸자가 예외를 던지지 않고 호출 형식이 맞으면 `true`를 반환합니다. 정렬 한도는 `alignof(std::max_align_t)`입니다.
- `bind()`는 성공하면 `true`를 반환합니다. 호출 대상이 이미 있거나 생성·소멸 중이거나 함수 포인터가 비어 있으면 `false`를 반환합니다.
- 람다의 반환형은 `void`, `uint32` 또는 `ExCallbackRet`입니다. `void`는 `Ex_Continue`로 처리합니다.

**Classification**

Linux, Windows. 한 객체의 등록, 호출, 해제와 소멸은 같은 스레드에서 처리해주세요.

**See also**

[`ExCallback`](#excallback) · [`ExTimer::setup`](ExTimer.md#setup) · [예제](#examples)

## rebind

목록의 등록 위치를 유지하면서 기존 호출 대상을 교체합니다.

**Synopsis**

```cpp
#include <extk2.h>

// ExCallback
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(A* d, uint32 (A::*f)(B*, C*)) noexcept;
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(uint32 (*f)(A*, B*, C*), A* d) noexcept;
template <typename S, typename C, typename F>
[[nodiscard]] bool rebind(F&& next) & noexcept;

// ExCallbackHandle
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(A* d, uint32 (A::*f)(B*, C*)) const noexcept;
template <typename A, typename B, typename C>
[[nodiscard]] bool rebind(uint32 (*f)(A*, B*, C*), A* d) const noexcept;
template <typename S, typename C, typename F>
[[nodiscard]] bool rebind(F&& next) const noexcept;
```

**Arguments**

- `d`, `f` — 새 수신자와 멤버 함수 또는 일반 함수의 첫 인자와 함수 포인터입니다.
- `S`, `C`, `F`, `next` — [bind](#bind)와 같은 송신자 형식, 인자 형식, 호출 객체 형식과 값입니다. 기존 이벤트가 전달하는 포인터 형식과 `const`를 맞춰주세요.

**Library**

`libec2` / `libex2`

**Description**

소유 스레드에서 `cb.rebind(this, &Reader::body)`를 호출합니다. 실행 중인 일반 함수나 멤버 함수는 원래 수신자와 인자로 실행을 마칩니다. 다음 호출부터 새 함수를 사용합니다. 같은 목록의 중첩 호출이나 아직 순서가 오지 않은 다른 노드의 호출도 포함합니다. 타입, 우선순위, 보류 상태와 목록 순서는 유지합니다. 이전 함수가 `Ex_Remove`를 반환하면 교체한 등록도 제거됩니다.

풀에 복사한 등록은 [핸들](#excallbackpool)의 `rebind()`로 교체합니다. 슬롯과 세대 번호가 유지되므로 같은 핸들의 복사본도 유효합니다. 원본과 다른 슬롯의 호출 대상은 바뀌지 않습니다. 게이트와 타이머가 복사해 둔 일반 함수와 멤버 함수도 그대로입니다.

새 캡처는 고정 공간에 들어가고 전달한 값으로 예외 없이 생성할 수 있어야 합니다. 핸들에서는 그 생성과 복사 생성, 소멸이 모두 자명해야 합니다. 조건에 맞지 않으면 컴파일할 수 없습니다. 기존 캡처를 게이트나 타이머가 참조하고 있으면 먼저 `unlink()` 또는 `fini()`로 참조를 해제합니다.

**Returns**

교체하면 `true`입니다. 빈 객체, 무효 핸들, 빈 함수 포인터, 널 멤버 함수 수신자, 삭제 예정 등록, 생성·실행·소멸 중인 캡처 또는 참조 중인 캡처에는 `false`를 반환하고 기존 상태를 유지합니다. 일반 함수의 데이터 포인터는 비어 있어도 됩니다.

**Classification**

Linux와 Windows. 소유 스레드에서 호출합니다.

**See also**

[`ExCallback`](#excallback) · [`ExCallbackPool`](#excallbackpool) · [`bind`](#bind) · [예제](#examples)

## ExCallbackList

이벤트 타입을 구분하지 않고 등록한 콜백을 우선순위 순으로 호출합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExCallbackList() noexcept;
ExCallbackList(const ExCallbackList&) = delete;
ExCallbackList& operator=(const ExCallbackList&) = delete;

bool add(ExCallback& cb, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint8 prio = 5U) noexcept;
bool add(ExCallback&&, uint8 prio = 5U) = delete;
template <typename A, typename B, typename C>
void add(uint32 (*f)(A*, B*, C*), A* d, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(A* d, uint32 (A::*f)(B*, C*), uint8 prio = 5U);
void remove(const ExCallback& cb);
template <typename B, typename C>
uint32 invoke(B* object, C* cbinfo);
size_t size() const;
```

**Arguments**

- `pool`, `src` — 복사 등록에 사용할 [고정 풀](#excallbackpool)과 원본 콜백입니다. 마지막 호출과 핸들 사용이 끝날 때까지 풀을 유지합니다.
- `cb`, `f`, `d` — [ExCallback](#excallback) 값 또는 함수와 수신자·데이터 포인터입니다.
- `prio` — 우선순위입니다. 기본값은 5입니다.
- `object`, `cbinfo` — 각 콜백에 전달할 두 인자입니다.

**Library**

`libec2` / `libex2`

**Description**

일반 콜백과 `ExWindow`의 필터와 핸들러는 각각 `ExCallback::List<1>`을 사용합니다. 각 목록에는 타입을 구분하지 않는 버킷 하나가 있습니다.

`ExCallbackList`는 복사하거나 이동할 수 없습니다. 함수에 목록을 전달할 때는 `ExCallbackList&`를 사용해주세요. `cb`를 전달하면 목록이 객체를 직접 연결하므로 노드를 할당하지 않습니다. 함수와 수신자 또는 데이터 포인터를 따로 전달하는 오버로드는 등록할 때 노드를 할당합니다. 정확히 한 객체를 지정해 제거하려면 `cb.unbind()`를 호출합니다. 수신자의 수명은 호출자가 관리합니다.

`invoke()`는 우선순위 숫자가 작은 항목부터 동기적으로 호출합니다. 우선순위가 같으면 최근 등록한 항목이 먼저입니다. `remove(cb)`는 이 순서로 함수와 수신자·데이터 포인터가 일치하는 첫 항목을 제거합니다. 호출 중 추가와 제거는 [ExListenerList](#exlistenerlist)와 같은 보류 규칙을 따릅니다.

**Returns**

`ExCallback&`를 받는 오버로드는 등록에 성공하면 `true`, 콜백이 비어 있거나 이미 등록되었거나 해제 대기 중이면 `false`를 반환합니다. 함수 포인터를 받는 등록 함수는 반환값이 없습니다. [`tryAddCopy()`](#excallbackpool)는 `pool`에 `src`의 호출 대상을 복사하고 등록 핸들을 반환합니다. 실패하면 빈 핸들을 반환합니다. `remove()`는 반환값이 없습니다. `size()`는 보류 중인 항목을 포함한 등록 수입니다. `invoke()`는 마지막 콜백의 결과를 반환하며, 호출한 항목이 없으면 `Ex_Continue`를 반환합니다. `Ex_Halt` 비트가 있으면 `Ex_End` 비트도 설정합니다.

**Classification**

Linux, Windows. 같은 목록의 등록·호출·제거는 한 스레드에서 처리해주세요.

**See also**

[`ExCallback`](#excallback) · [`ExListenerList`](#exlistenerlist) · [`ExCallbackRet`](#excallbackret)

## ExListenerList

이벤트 타입별로 콜백을 등록하고 호출합니다. 등록 하나, 특정 타입 전체 또는 목록 전체를 제거할 수 있습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExListenerList() noexcept;
ExListenerList(const ExListenerList&) = delete;
ExListenerList& operator=(const ExListenerList&) = delete;

bool add(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint32 type, uint8 prio = 5U) noexcept;
bool add(ExCallback&&, uint32 type, uint8 prio = 5U) = delete;
template <typename A, typename B, typename C>
void add(uint32 (*f)(A*, B*, C*), A* d, uint32 type, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(A* d, uint32 (A::*f)(B*, C*), uint32 type, uint8 prio = 5U);

size_t remove();
size_t remove(uint32 type);
bool remove(uint32 type, uint8 prio);
bool remove(uint32 type, const ExCallback& cb);

template <typename B, typename C>
uint32 invoke(uint32 type, B* object, C* cbinfo);
size_t size() const;
```

**Arguments**

- `pool`, `src` — 복사 등록에 사용할 [고정 풀](#excallbackpool)과 원본 콜백입니다. 마지막 호출과 핸들 사용이 끝날 때까지 풀을 유지합니다.
- `type`, `prio` — 이벤트 타입과 우선순위입니다. 등록 시 기본 우선순위는 5입니다.
- `cb`, `f`, `d` — [ExCallback](#excallback) 값 또는 함수와 수신자·데이터 포인터입니다.
- `object`, `cbinfo` — 송신자와 콜백 정보입니다. `B`는 `ExObject` 계열, `C`는 `ExCbInfo` 계열입니다.

**Library**

`libec2` / `libex2`

**Description**

`ExListenerList`와 위젯 리스너는 각각 `ExCallback::List<4>`에 네 개의 버킷을 미리 둡니다. 등록, 호출과 타입별 제거는 `type & 3U`로 버킷을 선택한 뒤 전체 타입 값을 비교합니다. 예를 들어 `Ex_CbUser`와 `Ex_CbUser + 4`는 같은 버킷에 들어가지만 서로 다른 이벤트입니다. 등록할 수 있는 타입 수는 네 개로 제한되지 않습니다.

같은 목록에서 다른 타입을 중첩 호출해도 등록과 제거의 보류 상태는 모든 버킷이 공유합니다. `remove()`와 `size()`는 모든 버킷을 대상으로 합니다.

`ExListenerList`는 복사하거나 이동할 수 없습니다. 함수에 목록을 전달할 때는 `ExListenerList&`를 사용해주세요.

`cb`를 전달하면 목록이 객체를 직접 연결하므로 노드를 할당하지 않습니다. 함수와 수신자 또는 데이터 포인터를 따로 전달하는 오버로드는 등록할 때 노드를 할당합니다. 정확히 한 객체를 지정해 제거하려면 `cb.unbind()`를 호출합니다. 수신자의 수명은 호출자가 관리합니다. `invoke()`는 지정한 타입의 콜백을 동기적으로 호출합니다. 우선순위 숫자가 작을수록 앞에 오며, 같으면 최근에 등록한 항목이 앞에 옵니다. `remove()`도 이 순서로 검색합니다.

**기존 코드 변경 안내** — `remove(type)`은 이제 `type`의 등록을 모두 제거합니다. 이전처럼 우선순위 5인 등록 하나만 제거하려면 `remove(type, 5U)`로 바꿔주세요.

호출 중 추가한 항목(`fHoldOff`)은 가장 바깥쪽 `invoke()`가 끝날 때까지 실행을 보류하며, 보류 중에도 제거 대상으로 선택할 수 있습니다. 제거 표시가 있는 항목(`fRemoved`)은 호출과 제거 검색에서 건너뜁니다. 실제 삭제는 가장 바깥쪽 호출이 끝날 때 일어납니다.

같은 함수를 여러 번 등록하려면 등록마다 별도 객체를 사용합니다. 콜백에서 직접 호출한 `remove(…)`와 반환값 `Ex_Remove`는 독립적으로 처리합니다. 두 요청이 같은 등록을 가리키면 한 건만 제거됩니다. 다른 등록을 제거하고 `Ex_Remove`를 반환하면 현재 등록도 제거됩니다.

**Returns**

`ExCallback&`를 받는 오버로드는 등록에 성공하면 `true`, 콜백이 비어 있거나 이미 등록되었거나 해제 대기 중이면 `false`를 반환합니다. 함수 포인터를 받는 등록 함수는 반환값이 없습니다. [`tryAddCopy()`](#excallbackpool)는 `pool`에 `src`의 호출 대상을 복사하고 등록 핸들을 반환합니다. 실패하면 빈 핸들을 반환합니다.

| 호출 | 제거할 항목 | 반환값 |
| --- | --- | --- |
| `remove()` | 모든 타입의 등록 전체 | 제거한 개수 |
| `remove(type)` | `type`의 등록 전체 | 제거한 개수 |
| `remove(type, prio)` | 타입과 우선순위가 일치하는 첫 항목 | 제거하면 `true`, 없으면 `false` |
| `remove(type, cb)` | 타입, 함수와 수신자·데이터 포인터가 일치하는 첫 항목 | 제거하면 `true`, 없으면 `false` |

호출 중에는 이번에 새로 제거 표시를 한 항목만 제거 결과에 반영합니다. `size()`는 호출 보류 및 삭제 대기 항목까지 셉니다. `invoke()`는 마지막 콜백의 반환값을 돌려주며, 호출한 항목이 없으면 `Ex_Continue`를 반환합니다. `Ex_Halt` 비트가 있으면 `Ex_End` 비트를 더해 반환합니다.

**Classification**

Linux, Windows. 같은 목록의 등록·호출·제거는 한 스레드에서 처리해주세요.

**See also**

[`ExCallbackList`](#excallbacklist) · [`ExCallbackRet`](#excallbackret) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [예제](#examples)

## ExDrawFunc

위젯의 `drawFunc`에 그리기 함수를 연결합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExDrawFunc() noexcept;
ExDrawFunc(ExDrawFunc&& src) noexcept;
ExDrawFunc& operator=(ExDrawFunc&& src) noexcept;
static constexpr size_t capacity = 4 * sizeof(void*);
template <typename F> static constexpr bool fits() noexcept;
template <typename F> [[nodiscard]] bool bind(F&& next) &;
[[nodiscard]] bool tryCopyFrom(const ExDrawFunc& src) noexcept;
bool bound() const noexcept;
[[nodiscard]] bool reset() noexcept;
void operator()(ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) const;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(void (*f)(A*, B*, C*, D*), A* d) noexcept;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(A* d, void (A::*f)(B*, C*, D*)) noexcept;
```

**Arguments**

- `src`, `next` — 이동할 원본과 새로 저장할 호출 대상입니다.
- `f` — 일반 함수, 정적 멤버 함수 또는 멤버 함수 포인터입니다.
- `d` — 일반 함수의 첫 인자 또는 멤버 함수를 호출할 수신자입니다.
- `damage` — 호출자는 유효하고 비어 있지 않은 윈도우 좌표의 영역을 전달하고 콜백이 끝날 때까지 유지합니다. 직접 호출과 중첩 호출에도 같은 규칙을 적용합니다. 콜백은 영역의 유효성을 다시 검사하지 않습니다.

**Library**

`libex2` · [excbfunc.h](../../../../libex2/extk/excbfunc.h)

**Description**

`operator()`는 전달받은 캔버스, 위젯 리소스와 영역으로 콜백을 호출합니다. 콜백에서 [컨텍스트](ExCanvas.md#gc)를 빌리고 `saveDraw()`, `identityMatrix()`, `clip(damage)` 순서로 그리기를 준비합니다. 그린 뒤에는 `restoreDraw()`로 복원합니다.

캔버스는 `ExCanvas*`, 위젯과 변경 영역은 `const ExWgtRes*`와 `const ExRegion*`로 받습니다. 변경 영역으로 그리기를 제한합니다.

위젯의 Draw 콜백에서는 현재 위젯과 다른 위젯을 조작할 수 없습니다. 캡처한 포인터나 멤버 함수를 통해서도 위젯을 생성·삭제하거나 상태, 배치, 표시 여부, 포커스를 바꾸면 안 됩니다. 위젯 상태를 읽고 전달받은 영역에만 그립니다. 상태 변경과 [`damage()`](ExWidget.md#damage) 호출은 입력 처리기나 타이머 등 그리기 콜백 밖에서 합니다.

`ExDrawFunc`는 복사를 금지합니다. 이동하면 원본은 비워집니다. 캡처는 포인터 네 개 크기까지 저장하며 예외 없이 이동할 수 있어야 합니다. 이미 등록된 그리기 함수를 바꿀 때는 호출이 끝난 뒤 `reset()`을 먼저 호출합니다.

**Returns**

`fits<F>()`는 저장하고 이동할 수 있는지, `bound()`는 호출 대상이 있는지 알려 줍니다. `bind()`와 `reset()`은 성공하면 `true`를 반환합니다. 이동 대입은 자기 참조를 반환합니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`AppGl::AppGl`](AppGl.md#appgl) · [`ExRender::render`](ExRender.md#render) · [`ExFlushFunc`](#exflushfunc) · [예제](#examples)

## ExFlushFunc

`ExWindow`의 `flushFunc`와 `paintFunc`에 출력 함수를 연결합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExFlushFunc() noexcept;
template <typename A, typename W>
ExFlushFunc(void (*f)(A*, W*, const ExRegion*), A* d) noexcept;
template <typename A, typename W>
ExFlushFunc(A* d, void (A::*f)(W*, const ExRegion*)) noexcept;
```

**Arguments**

- `f` — 일반 함수, 정적 멤버 함수 또는 멤버 함수 포인터입니다.
- `d` — 일반 함수의 첫 인자 또는 멤버 함수를 호출할 수신자입니다.

**Library**

`libex2` · [excbfunc.h](../../../../libex2/extk/excbfunc.h)

**Description**

콜백의 첫 번째 인자는 `ExWindow`, 두 번째 인자는 갱신 영역입니다. 두 객체의 수명은 호출자가 관리합니다. 변경 영역을 출력하는 순서는 [ExWindow::flush](ExWindow.md#flush)에서 확인하면 됩니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExDrawFunc`](#exdrawfunc) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::paint`](ExWindow.md#paint) · [예제](#examples)

## ExCbInfo

콜백의 원인과 추가 정보를 전달합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 type;
uint32 subtype;
ExMsg* exmsg;
void* data;

ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr) noexcept;
ExTimer* timer() const noexcept;
```

**Arguments**

- `t, s` — `type`과 세부 구분인 `subtype`입니다.
- `e, d` — 원본 메시지 `exmsg`와 추가 정보 `data`입니다. 둘 다 비어 있을 수 있습니다.

**Library**

`libec2` / `libex2`

**Description**

리스너, 필터, 핸들러와 타이머 콜백의 마지막 인자로 받습니다. 콜백이 끝나기 전에 필요한 값을 복사해주세요. `ExCbInfo` 자체를 복사해도 포인터의 대상은 복사되지 않습니다.

| `type` | `subtype`과 `data` |
| --- | --- |
| `Ex_CbLayout` | `Ex_LayoutInit`과 새 영역을 가리키는 `ExRect*`입니다. |
| `Ex_CbGotFocus`, `Ex_CbLostFocus` | 직접 대상은 `1`, 조상은 `0`입니다. `data`는 새 포커스 위젯 또는 `nullptr`입니다. |
| `Ex_CbTimer` | `data`는 만료된 `ExTimer*`입니다. |
| 앱 정의 타입 | `invokeListener()` 호출자가 지정합니다. |

**Returns**

생성자이므로 반환값이 없습니다.

`timer()`는 `type`이 `Ex_CbTimer`이면 `data`에 담긴 `ExTimer*`를 반환합니다. 다른 이벤트이거나 `data`가 비어 있으면 `nullptr`을 반환합니다. 직접 `Ex_CbTimer`를 만들 때도 `data`에는 유효한 타이머 주소 또는 `nullptr`만 지정합니다. 타이머의 수명은 소유자가 관리합니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExCallbackType`](#excallbacktype) · [`ExMsg`](ExMsg.md) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [예제](#examples)

## ExCallbackType

리스너 등록과 이벤트 구분에 쓰는 상수입니다.

**Synopsis**

```cpp
#include <extk2.h>

enum class ExCallbackType : uint32;
const uint32 Ex_CbActivate = static_cast<uint32>(ExCallbackType::Ex_CbActivate);
const uint32 Ex_CbUser = static_cast<uint32>(ExCallbackType::Ex_CbUser);
```

**Library**

`libec2` / `libex2`

**Description**

| 종류 | 등록과 전달 |
| --- | --- |
| `Ex_CbActivate` | `addListener()`로 포인터 이동, 누름, 반복, 해제와 클릭을 한 번에 등록합니다. 세부 동작은 `type`으로 구분합니다. |
| `Ex_CbGotFocus`, `Ex_CbLostFocus` | 위젯이 포커스 경로에 들어가거나 벗어날 때 전달합니다. |
| `Ex_CbLayout`, `Ex_CbDestroyed` | 배치와 파괴 시점에 전달합니다. |
| `Ex_CbKeyPress`, `Ex_CbKeyRepeat`, `Ex_CbKeyRelease` | `ExWindow`에서 `ExFocusScope::dispatchKey()`를 호출하면 포커스 위젯부터 부모 방향으로 전달합니다. |
| `Ex_CbFilter`, `Ex_CbHandler` | `ExWindow`의 `addFilter()`와 `addHandler()`로 등록합니다. |
| `Ex_CbTimer` | 타이머의 `init()`, `initBound()` 또는 `setup()`으로 설정합니다. |
| `Ex_CbEnumEnter`, `Ex_CbEnumLeave` | `enumBackToFront()`와 `enumFrontToBack()`이 노드에 진입하거나 나갈 때 전달합니다. |

`Ex_CbRealized`와 `Ex_CbUnrealized`는 사용이 중단된 실체화 경로에만 남아 있습니다. 기본 이벤트 처리기는 `Ex_CbBlocked`, `Ex_CbHotkey`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbDND`, `Ex_CbException`, `Ex_CbInput`을 자동으로 보내지 않습니다.

**Value**

앱 정의 타입은 `Ex_CbUser`(`0x100U`)부터 배정해주세요.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExCbInfo`](#excbinfo) · [`Ex_CbActivate`](#ex_cbactivate) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [예제](#examples)

## ExCallbackRet

콜백의 반환 비트로 다음 동작을 정합니다.

**Synopsis**

```cpp
#include <extk2.h>

enum class ExCallbackRet : uint32;
inline bool ExIsHalt(const uint32 r);
```

**Arguments**

- `r` — 반환 코드 또는 워치의 상태 비트입니다.

**Library**

`libec2` / `libex2`

**Description**

| 코드 | 리스너·필터·핸들러 | 타이머 |
| --- | --- | --- |
| `Ex_Continue` (`0x00`) | 다음 콜백을 호출합니다. | 반복 간격이 있으면 계속합니다. |
| `Ex_Remove` (`0x01`) | 자신을 제거하고 계속합니다. | 자동 반복을 멈춥니다. |
| `Ex_Break` (`0x02`) | 남은 콜백을 건너뜁니다. | 자동 반복을 멈춥니다. |
| `Ex_End` (`0x03`) | 자신을 제거하고 나머지를 건너뜁니다. | 자동 반복을 멈춥니다. |
| `Ex_Halt` (`0x80`) | 연결된 워치의 종료를 요청합니다. | 타이머가 속한 워치의 종료를 요청합니다. |

필터에서 `Ex_Break` 비트를 반환하면 기본 처리와 핸들러도 건너뜁니다. 트리 진입 시 `Ex_Discard`(`0x01`)는 하위 트리와 그 노드의 나가기 콜백을 건너뜁니다. 입출력 콜백은 `Ex_Halt`를 먼저 확인하고 이어서 `Ex_Remove`를 검사합니다.

[워치에 게시한 함수](ExWatch.md#post)의 반환 비트 중에는 `Ex_Halt`만 워치가 처리합니다. [게이트](ExGate.md#invoke)는 `Ex_Remove`가 있으면 호출했던 연결만 해제합니다. [워치 훅](ExWatch.md#process)의 반환값은 무시하므로 정지가 필요하면 `setHalt()`를 호출합니다.

**Returns**

`Ex_Halt` 비트가 켜져 있으면 `ExIsHalt(r)`은 `true`를 반환합니다. 중단 여부는 `(r & Ex_Break) != 0U`로 검사합니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExTimer::start`](ExTimer.md#start) · [`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [예제](#examples)

## Ex_CbActivate

포인터를 누르고 놓을 때의 입력 순서를 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

// ExApp
static uint32 double_click_time;
static uint32 double_click_distance;

// exapp.h
extern uint32 ex_but_timer_default_initial;
extern uint32 ex_but_timer_default_repeat;
```

**Library**

`libex2`

**Description**

필터, 기본 처리, 핸들러 순서로 진행합니다. 포인터 리스너는 기본 처리 단계에서 실행됩니다. `Ex_Selectable` 위젯의 `Ex_CbActivate` 리스너가 받는 `ExCbInfo::type`은 다음과 같습니다.

| 입력 | 이벤트 순서 |
| --- | --- |
| `WM_MOUSEMOVE` | 대상이 바뀌면 `Ex_CbPtrLeave`, `Ex_CbPtrEnter`를 거쳐 `Ex_CbPtrMove`를 전달합니다. |
| `WM_LBUTTONDOWN` | `Ex_CbButPress`에서 드래그할 위젯을 `setCapture()`로 지정할 수 있습니다. |
| 누른 상태 유지 | 눌린 위젯과 진입한 위젯이 같으면 `Ex_CbButRepeat`를 보냅니다. `subtype`은 반복 횟수이고 `exmsg`는 누를 때의 메시지 사본입니다. |
| `WM_LBUTTONUP` | `Ex_CbButRelease` 후 같은 위젯 위에서 놓으면 `Ex_CbActivate`를 전달합니다. `subtype`은 누적 반복 횟수입니다. |

다른 곳에서 놓거나 포커스 이탈 등으로 `Ex_PtrCancelled`가 설정되면 마지막 클릭을 생략합니다. 반복 메시지 사본에서 필요한 값은 콜백 안에서 복사해주세요.

**Value**

기본 반복은 250밀리초 뒤부터 100밀리초 간격입니다. 두 번 클릭을 감지하려면 기본값이 0인 시간과 거리 기준을 모두 설정해야 합니다. 같은 `ExWindow`와 위젯에서 두 번 누를 때 경과 시간이 `double_click_time`(마이크로초, 0.3초는 `300000U`) 미만이고 가로·세로 거리의 합이 `double_click_distance`(픽셀) 미만이면 두 번째 메시지가 `WM_LBUTTONDBLCLK`로 바뀝니다. 두 입력의 시간 차이는 `ExMsg::time`(밀리초)을 기준으로 계산합니다. 값이 0이면 메시지를 처리할 때 `ExGetTickCount()`로 시간을 구합니다.

**Classification**

Linux, Windows. GUI 스레드에서 입력을 처리합니다.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExWindow::onRepeatBut`](ExWindow.md#onrepeatbut) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [`ExMsg`](ExMsg.md) · [예제](#examples)

## Examples

한 번 등록한 리스너를 `header()`에서 `body()`로 교체합니다. 중첩 호출과 다음 이벤트를 처리한 결과는 `1232`입니다.

```cpp
#include <extk2.h>

struct Reader {
    ExCallback receive{this, &Reader::header};
    unsigned trace = 0;

    uint32 header(ExWidget* sender, ExCbInfo* info) {
        trace = trace * 10 + 1;
        if (!receive.rebind(this, &Reader::body)) return Ex_Break;
        sender->invokeListener(Ex_CbUser, info);
        trace = trace * 10 + 3;
        return Ex_Continue;
    }

    uint32 body(ExWidget*, ExCbInfo*) {
        trace = trace * 10 + 2;
        return Ex_Continue;
    }
};

bool checkRebind() {
    Reader reader;
    ExWidget sender;
    ExCbInfo info(Ex_CbUser);
    if (!sender.addListener(reader.receive, Ex_CbUser)) return false;
    sender.invokeListener(Ex_CbUser, &info);
    sender.invokeListener(Ex_CbUser, &info);
    return reader.trace == 1232 && reader.receive.unbind();
}
```

`fits()`로 클로저를 저장할 수 있는지 확인한 뒤 같은 콜백을 두 목록에 복사해 등록합니다. 원본을 초기화해도 두 복사본은 같은 변수 `calls`를 참조합니다. 두 목록에서 콜백 호출이 모두 끝날 때까지 `calls`를 유지해주세요.

```cpp
#include <extk2.h>

bool checkPool() {
    ExCallbackPool<ExCallback, 4> pool("events");
    ExCallbackList first, second;
    unsigned calls = 0;
    ExCallback src;
    const auto fn = [&calls](void*, void*) { ++calls; };
    static_assert(ExCallback::fits<void, void, decltype(fn)&>());
    if (!src.bind<void, void>(fn)) return false;
    ExCallbackBatch<2> batch;
    const auto one = first.tryAddCopy(pool, src);
    if (!batch.add(one) || !batch.add(second.tryAddCopy(pool, src)) ||
        !batch.commit() || !src.reset()) return false;
    first.invoke<void, void>(nullptr, nullptr);
    second.invoke<void, void>(nullptr, nullptr);
    return calls == 2 && one.unbind() && pool.stats().used == 1;
}
```

호출 형식을 지정하고 포인터 한 개 크기 안에 증가량을 저장합니다.

```cpp
#include <extk2.h>

bool checkIncrement() {
    ExPolyFunc<uint32(uint32), sizeof(void*)> add;
    if (!add.bind([step = uint32{2}](uint32 value) { return value + step; })) return false;
    return add(3) == 5 && add.reset();
}
```

리스너가 다른 `ExCallback`에 송신 위젯과 이벤트의 `subtype`을 전달합니다.
항목을 제거한 뒤 두 소유자를 초기화합니다. 합계가 3이면 프로그램은 0을 반환합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>

int main() {
    uint32 total = 0U;
    ExCallback add;
    if (!add.bind<ExWidget, const uint32>([&total](ExWidget*, const uint32* n) { total += *n; })) {
        return 1;
    }
    ExCallback cb;
    if (!cb.bind<ExWidget, ExCbInfo>([&add](ExWidget* sender, ExCbInfo* info) {
        return add(sender, &info->subtype);
    })) {
        return 2;
    }
    ExWidget widget;
    ExCbInfo info(Ex_CbUser, 3U);
    ExListenerList events;
    if (!events.add(cb, Ex_CbUser)) return 3;
    (void)events.invoke(Ex_CbUser, &widget, &info);
    if (!cb.unbind()) {
        return 3;
    }
    return cb.reset() && add.reset() && total == 3U ? 0 : 4;
}
```

먼저 `a`의 우선순위 1 등록을 제거합니다. 우선순위 5에서는 나중에 등록한 `b`가 먼저 제거됩니다. 남은 `a`의 두 등록을 호출한 뒤 그 타입의 두 항목과 다른 타입의 한 항목을 차례로 제거합니다. 성공하면 프로그램은 0을 반환합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>

struct Observer {
    int calls = 0;
    uint32 onEvent(ExWidget*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
};

int main() {
    Observer a, b;
    ExCallback cb(&a, &Observer::onEvent);
    ExCallback middle(&a, &Observer::onEvent);
    ExCallback last(&a, &Observer::onEvent);
    constexpr uint32 type = Ex_CbUser;
    ExListenerList list;
    list.add(cb, type, 1U);
    list.add(middle, type);
    list.add(&b, &Observer::onEvent, type);
    list.add(last, type, 7U);
    list.add(&b, &Observer::onEvent, type + 1U);

    if (!list.remove(type, cb)) return 1;
    if (!list.remove(type, 5U)) return 2;
    ExWidget sender;
    ExCbInfo info(type);
    list.invoke(type, &sender, &info);
    if (a.calls != 2 || b.calls != 0) return 3;
    if (list.remove(type) != 2U) return 4;
    return list.remove() == 1U ? 0 : 5;
}
```

첫 클릭에서만 위젯 상태를 바꿉니다. 다음 예제는 `Ex_CbActivate`를 두 번 전달하고 실제로 등록이 해제되는지 확인합니다. `first=1 second=0`이 출력됩니다.

```cpp
#include <extk2.h>
#include <cstdio>

static uint32 onFirstClick(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue;
    }
    wgt->setFlags(Ex_Set);
    wgt->damage();
    return Ex_Remove;
}

void listenOnce(ExWidget* wgt) {
    wgt->addListener(onFirstClick, static_cast<void*>(nullptr), Ex_CbActivate);
}

int main() {
    ExWidget item;
    item.init(nullptr, "item");
    listenOnce(&item);
    ExCbInfo click(Ex_CbActivate);
    item.invokeListener(Ex_CbActivate, &click);
    const bool first = item.getFlags(Ex_Set) != 0;
    item.setFlags(Ex_Set, 0U);
    item.invokeListener(Ex_CbActivate, &click);
    const bool second = item.getFlags(Ex_Set) != 0;
    std::printf("first=%d second=%d\n", first, second);
    item.destroy();
    return first && !second ? 0 : 1;
}
```

다음 조각은 GUI 스레드에서 사용합니다. `trackFocus()`는 자식이 없는 입력 위젯에 연결해주세요. 부모에서 자식으로 포커스를 옮기면 부모는 경로에 남아 `Ex_CbLostFocus`를 받지 않을 수 있습니다. 직접 포커스 대상은 `window->getFocused()`로 확인해주세요. `notifySelection()`은 앱이 정한 항목 번호를 동기적으로 전달합니다.

```cpp
#include <extk2.h>

static uint32 onFocus(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->subtype == 1U) {
        const bool got = (cbinfo->type == Ex_CbGotFocus);
        wgt->setFlags(Ex_Highlighted, got ? Ex_BitTrue : 0U);
        wgt->damage();
    }
    return Ex_Continue;
}

void trackFocus(ExWidget* wgt) {
    wgt->addListener(onFocus, static_cast<void*>(nullptr), Ex_CbGotFocus);
    wgt->addListener(onFocus, static_cast<void*>(nullptr), Ex_CbLostFocus);
}

constexpr uint32 Ex_CbSelectionChanged = Ex_CbUser + 10U;

void notifySelection(ExWidget* list, int32* index) {
    ExCbInfo cbinfo(Ex_CbSelectionChanged, 0U, nullptr, index);
    (void)list->invokeListener(Ex_CbSelectionChanged, &cbinfo);
}
```

`Draggable::attach()`로 한 위젯에 리스너를 연결해주세요. 누른 위치와 위젯 원점의 차이를 유지하면 끌기 시작할 때 위젯이 튀지 않습니다. 수신자가 먼저 소멸하면 리스너도 해제되도록 `link()`를 사용합니다.

```cpp
#include <extk2.h>

struct Draggable {
    ExLife life;
    ExPoint grab = ExPoint(0);

    uint32 onEvent(ExWidget* wgt, ExCbInfo* cbinfo) {
        ExWindow* wnd = wgt->getWindow();
        if (!wnd || !cbinfo->exmsg) return Ex_Continue;
        const ExPoint pt = cbinfo->exmsg->pt;
        if (cbinfo->type == Ex_CbButPress) {
            grab = pt - wgt->area.u.pt;
            wnd->setCapture(wgt);
        } else if ((cbinfo->type == Ex_CbPtrMove) && (wnd->getPressed() == wgt)) {
            wgt->setPos(pt - grab);
        } else if (cbinfo->type == Ex_CbButRelease) {
            wnd->setCapture(nullptr);
        }
        return Ex_Continue;
    }
    void attach(ExWidget* wgt) {
        wgt->setFlags(Ex_Selectable);
        wgt->link(life.weak(), this, &Draggable::onEvent, Ex_CbActivate);
    }
};
```

`Chart`를 그리기 객체로 연결합니다. `drawFunc`는 수신자의 수명을 추적하지 않으므로 `Chart`를 없애기 전에 `detach()`를 호출해주세요.

```cpp
#include <extk2.h>
#include <appgl.h>

class Chart {
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        if (!canvas->prepare<AppGl>()) return;
        AppGl& gl = canvas->gc<AppGl>();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(AppGl::Rect(wgt->calcRect()), AppGl::Color(.1, .1, .1));
        gl.restoreDraw();
    }
public:
    void attach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc(this, &Chart::onDraw);
    }
    static void detach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc();
    }
};
```

색상 값을 캡처하고 그리기 함수를 위젯에 이동합니다.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <utility>

bool setShade(ExWidget& widget, double shade) {
    ExDrawFunc draw;
    if (!draw.bind([shade](ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        if (!canvas->prepare<AppGl>()) return;
        AppGl& gl = canvas->gc<AppGl>();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(AppGl::Rect(wgt->calcRect()), AppGl::Color(shade, shade, shade));
        gl.restoreDraw();
    })) return false;
    widget.drawFunc = std::move(draw);
    return true;
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#excallback-구조체) · [API 색인](README.md)
