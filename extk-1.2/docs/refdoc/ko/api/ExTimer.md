# ExTimer 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTimer.md)

이벤트 루프에 일회성 또는 반복 콜백을 예약합니다.

[libex2/excu/extimer.h](../../../../libex2/excu/extimer.h) · [libex2/excu/extimer.cpp](../../../../libex2/excu/extimer.cpp)

[`ExTimer`](#extimer) · [`userdata_of`](#userdata_of) · [`setup`](#setup) · [`init`](#init) · [`initBound`](#initbound) · [`fini`](#fini) · [`start`](#start) · [`startUs`](#startus) · [`startAt`](#startat) · [`stop`](#stop) · [`isActive`](#isactive) · [`tick`](#tick) · [`operator uint64`](#operator-uint64)

## ExTimer

예약과 콜백이 없는 타이머를 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExTimer() noexcept;
~ExTimer() noexcept override;
```

**Library**

`libec2` / `libex2`

**Description**

이벤트 루프와 수명 연결이 타이머의 주소를 사용하므로 복사하거나 이동할 수 없습니다. `init()`, `initBound()` 또는 `setup()`으로 콜백을 설정한 뒤 `start()`로 예약합니다. 소멸자는 `fini()`를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::fini`](ExTimer.md#fini) · [예제](#examples)

## userdata_of

타이머와 함께 유지할 사용자 데이터를 읽고 씁니다.

**Synopsis**

```cpp
#include <extk2.h>

union {
    mutable uint64 u64[4];
    mutable uint32 u32[8];
    mutable void* ptr[4];
};
template <typename T> T& userdata_of() const;
```

**Arguments**

- `T` — 저장소에 이미 존재하는 객체의 타입입니다. 크기, 정렬과 객체 수명은 호출자가 확인합니다.

**Library**

`libec2` / `libex2`

**Description**

세 배열은 같은 32바이트를 공유합니다. 생성자는 `u64`의 네 원소를 0으로 초기화합니다. 예를 들어 `timer.u64[0] = 3U`로 시작하고 콜백에서 `source->u64[0]`을 하나씩 줄일 수 있습니다. `stop()`과 `fini()`는 이 값을 초기화하지 않으므로 다시 사용할 때 시작값을 지정합니다. 포인터를 보관해도 타이머가 그 대상을 소유하지 않습니다.

**Returns**

`userdata_of<T>()`는 저장소 시작 위치를 `T&`로 반환합니다. 크기나 타입을 검사하거나 객체를 생성하지 않습니다. 단순한 카운터는 배열 원소를 직접 사용하면 됩니다.

**Classification**

타이머를 담당하는 워치의 스레드에서 접근합니다.

**See also**

[`init`](#init) · [`start`](#start) · [`fini`](#fini) · [예제](#examples)

## setup

미리 구성한 `ExCallback`과 이벤트 루프를 타이머에 설정합니다.

**Synopsis**

```cpp
#include <extk2.h>

const void* object;
void setup(ExWatch* watch, const ExCallback& callback, const void* object = nullptr);
```

**Arguments**

- `watch` — 타이머를 실행할 `ExWatch`입니다. `nullptr`이면 설정 시점의 `exWatchLast`를 사용합니다. 타이머가 참조하는 동안 호출자가 수명을 유지합니다.
- `callback` — 설정할 유효한 콜백입니다. 콜백이 참조하는 객체의 수명은 호출자가 관리합니다.
- `object` — 호출할 때 콜백에 전달할 객체의 주소입니다. `nullptr`이면 타이머 자신의 주소를 전달합니다. 소유권을 넘기지 않습니다.

**Library**

`libec2` / `libex2`

**Description**

기존 예약과 수명 연결을 `fini()`로 정리한 뒤 새 설정을 저장합니다. 수신자의 소멸을 자동으로 추적하지 않습니다. 설정한 뒤 `start()`를 호출해야 실행됩니다.

일반 함수와 멤버 함수는 호출 정보만 보관합니다. [bind](ExCallback.md#bind)로 저장한 캡처는 원래 객체를 참조합니다. `stop()`은 예약만 취소하므로 캡처를 재사용하려면 먼저 `fini()`를 호출해주세요. 캡처 소유자가 먼저 소멸하면 타이머의 예약과 설정이 해제됩니다.

**Returns**

반환값이 없습니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [예제](#examples)

## init

함수 또는 멤버 함수를 타이머 콜백으로 설정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void init(ExWatch* watch, uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, ExWidget* widget);

void init(ExWatch* watch, uint32(*f)(void*, ExTimer*, ExCbInfo*), void* d);

template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d);

template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*));

template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d, B* obj);

template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*), B* obj);
```

**Arguments**

- `watch` — 타이머를 실행할 `ExWatch`입니다. `nullptr`이면 설정 시점의 `exWatchLast`를 사용합니다. 타이머가 참조하는 동안 호출자가 수명을 유지합니다.
- `f` — 호출할 함수 또는 멤버 함수입니다. 콜백 정보에는 `Ex_CbTimer`와 타이머 주소가 들어갑니다.
- `d` — 함수의 첫 번째 인자 또는 멤버 함수를 실행할 수신자입니다. 수명은 호출자가 관리합니다.
- `widget` — 위젯 인자를 받는 콜백에 전달할 유효한 위젯 주소입니다. 타이머가 소유하지 않습니다.
- `obj` — 콜백의 `B*`로 암시적으로 변환할 수 있는 객체 포인터입니다. 호출자가 객체를 해제하기 전에 `fini()`를 호출합니다.

객체를 생략하면 타이머 자신을 전달합니다. 이때 `B`에는 `ExTimer`와 `ExObject`만 허용합니다. `ExWidget*`을 받는 콜백에는 위젯을 지정해야 컴파일됩니다. 모든 형식에서 `C`는 `ExCbInfo`입니다. `B`와 `C`에 `const`를 붙일 수 있습니다.

`widget`이나 `obj`에 `nullptr`을 명시하면 `fini()`로 이전 예약과 연결을 해제합니다. 다시 초기화할 때까지 `start()`는 동작하지 않습니다. 위젯을 전달해도 [`ExCbInfo::timer()`](ExCallback.md#excbinfo)는 만료된 타이머를 반환합니다. [appdemo 05편](../app/appdemo-05.md)에서 위젯과 타이머가 같은 함수를 호출하는 예를 확인할 수 있습니다.

**Library**

`libec2` / `libex2`

**Description**

기존 예약과 수명 연결을 정리하고 `setup()`으로 새 콜백을 저장합니다. 타이머가 실행될 때 생성하는 정보는 `ExCbInfo`이며 `data`는 타이머를 가리킵니다. 콜백에서 사용하는 객체는 호출자가 관리합니다. 초기화 후 `start()`를 별도로 호출합니다.

콜백은 [워치](ExWatch.md#init)의 스레드에서 실행됩니다. 위젯 갱신은 `exWatchDisp`에서 처리합니다. 통신 타임아웃과 재접속은 입출력 핸들을 소유한 워치에서 처리합니다. [사용자 데이터](#userdata_of)에 호출 횟수 등을 보관할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::start`](ExTimer.md#start) · [예제](#examples)

## initBound

수신자의 수명이 끝나면 자동으로 중단되는 타이머를 설정합니다.

**Synopsis**

```cpp
#include <extk2.h>

template <typename A, typename B, typename C>
void initBound(ExWatch* watch, A* receiver, uint32(A::*method)(B*, C*));

template <typename A, typename B, typename C>
void initBound(ExWatch* watch, const ExWeakLife& life, A* receiver, uint32(A::*method)(B*, C*));
```

**Arguments**

- `watch` — 타이머를 실행할 `ExWatch`입니다. `nullptr`이면 설정 시점의 `exWatchLast`를 사용합니다. 타이머가 참조하는 동안 호출자가 수명을 유지합니다.
- `receiver` — 멤버 함수를 실행할 수신 객체입니다. 소유권은 호출자에게 있습니다. 토큰을 생략하면 `receiver->lifetime()`을 사용합니다.
- `method` — 수신자의 멤버 함수입니다. `B`에는 `ExTimer` 또는 `const ExTimer`를, 이벤트 정보에는 `ExCbInfo`를 받는 형식을 사용합니다.
- `life` — 수신자가 유효한 기간을 나타내는 토큰입니다. 일반 객체는 자신의 `ExLife`에서 얻은 토큰을 사용합니다.

**Library**

`libec2` / `libex2`

**Description**

초기화와 수신자 수명 무효화는 콜백이 실행되는 같은 이벤트 루프에서 처리합니다. 기존 예약을 취소하고 새 수명에 연결합니다. `receiver`나 `method`가 널이거나 토큰이 만료됐으면 `fini()`로 정리하고 종료합니다. 유효한 설정은 `start()`로 예약합니다. 토큰이 만료되면 실행 대기 중인 예약과 현재 콜백 이후의 반복이 취소되고 다시 초기화할 때까지 `start()`는 동작하지 않습니다.

`initBound()`는 [수명 토큰](ExLife.md#weak)과 연결 노드를 준비할 때 메모리를 할당할 수 있습니다. 예약할 때마다 같은 타이머를 재사용하면 워치가 별도 노드를 만들지 않고 타이머 자체를 만료 시각 순으로 연결합니다. 수신자의 수명을 직접 관리할 때는 [init()](#init)으로 연결하고 수신자를 해제하기 전에 [fini()](#fini)를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [예제](#examples)

## fini

예약과 수명 연결을 해제하고 타이머에서 이벤트 루프 참조를 지웁니다.

**Synopsis**

```cpp
#include <extk2.h>

void fini();
```

**Library**

`libec2` / `libex2`

**Description**

예약된 타이머를 제거하고 실행 중인 콜백이 있으면 그 호출의 자동 반복도 취소합니다. 수신자나 이벤트 루프를 소멸시키지 않습니다. 소멸할 때 자동으로 호출되며 여러 번 호출해도 됩니다. 이후에는 다시 초기화해야 `start()`나 `tick()`을 사용할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::setup`](ExTimer.md#setup) · [`ExTimer::initBound`](ExTimer.md#initbound) · [예제](#examples)

## start

첫 실행까지의 지연 시간과 반복 간격을 지정해 타이머를 예약합니다.

**Synopsis**

```cpp
#include <extk2.h>

void start(uint32 initial, uint32 repeat = 0U);
```

**Arguments**

- `initial` — 첫 실행까지의 지연 시간으로 단위는 밀리초입니다. `0`이면 이벤트 루프가 타이머를 처리할 때 바로 실행 대상이 됩니다.
- `repeat` — 밀리초 단위 반복 간격입니다. 기본값 `0`은 한 번만 실행합니다.

**Library**

`libec2` / `libex2`

**Description**

예약할 때 `ExGetTickCount()`로 읽은 현재 단조 시각을 밀리초 단위로 내림한 후 `initial`을 더해 첫 만료 시각을 정합니다. I/O 콜백에서 `tick()`이 대기 전의 시각을 가리켜도 대기 시간만큼 지연 시간이 줄어들지 않습니다. 밀리초 단위로 내리므로 만료 시각은 요청한 시점보다 1밀리초 미만 앞설 수 있습니다. 앞선 콜백이 길어지면 실제 실행은 늦어질 수 있습니다.

예를 들어 `start(20)`이 읽은 시각이 12,345,678 µs이면 첫 만료 시각은 `(12345 + 20) × 1000 = 12365000 µs`입니다. 이전 [tick()](#tick) 값부터 20 ms를 세면 입출력 대기 시간만큼 어긋날 수 있습니다. 반복 예약과 화면 갱신은 [타이머 실습](../../../extk.api/intro/appdemo2-07.md)에서 확인하면 됩니다.

기존 예약은 교체하며 콜백 안에서 다시 호출하면 새 예약을 유지합니다. 초기화 전이거나 수명 연결이 만료되어 이벤트 루프가 해제된 경우 예약하지 않습니다. 콜백이 `Ex_Break`, `Ex_Remove` 또는 `Ex_Halt`를 반환하면 그 호출에 따른 자동 반복을 중단합니다.

만료 시각이 같은 타이머는 예약한 순서대로 콜백을 호출합니다. 같은 시각으로 다시 예약하면 그 시각에 이미 예약된 타이머 뒤에 놓입니다. 워치는 각 `ExTimer`에 들어 있는 링크로 침입형 레드블랙 트리를 구성하므로 예약·취소·자동 반복 때 별도의 노드를 할당하지 않습니다. 예약된 타이머가 n개일 때 가장 이른 만료 시각은 O(1)에 조회하고, 삽입과 삭제에는 각각 최악의 경우 O(log n)이 걸립니다.

Linux와 Windows의 기본 워치 루프는 한 번에 만료된 타이머 콜백을 최대 64개 실행합니다. 만료된 타이머가 남아 있으면 대기 없이 입출력을 확인한 뒤 다음 차례에 이어서 처리합니다.

`start()`로 예약한 반복 타이머의 콜백이 `Ex_Continue`를 반환하면 워치는 이전 만료 시각에 반복 간격을 더해 다음 만료 시각을 정합니다. 계산한 시각이 이번 타이머 처리의 기준 시각과 같거나 더 이르면 다음 만료 시각을 기준 시각보다 1마이크로초 뒤로 조정합니다. 놓친 주기마다 콜백을 다시 호출하지 않습니다. `Ex_Halt`는 그 워치의 종료도 요청합니다. 각 코드의 의미는 [콜백 반환 코드](ExCallback.md#excallbackret)에서 확인하면 됩니다.

**Returns**

반환값이 없습니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::init`](ExTimer.md#init) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::isActive`](ExTimer.md#isactive) · [예제](#examples)

## startUs

첫 실행까지의 시간과 반복 간격을 마이크로초 단위로 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool startUs(uint64 initial, uint64 repeat = 0U);
```

**Arguments**

- `initial` — 예약 시점부터 첫 실행까지의 시간입니다. `0`이면 바로 실행 대상이 됩니다.
- `repeat` — 마이크로초 단위의 반복 간격입니다. `0`이면 한 번만 실행합니다.

**Library**

`libec2` / `libex2`

**Description**

예약할 때 `ExGetTickCount()`로 읽은 현재 시각에 `initial`을 더합니다.
밀리초 단위로 내리지 않으므로 현재 시각이 12,345,678 µs이면
`startUs(125)`의 만료 시각은 12,345,803 µs입니다.
두 인자는 각각 `2^62` µs 미만이어야 합니다.

워치는 만료 시각에 도달했는지 확인하고 콜백을 실행합니다.
시계 해상도, 운영체제의 대기 해제 지연, 앞선 콜백의 실행 시간에 따라 늦어질 수 있습니다. Windows에서는 [워치의 시계](ExWatch.md#gettick)가 마이크로초 단위여도 핸들 대기 시간은 밀리초 단위로 올립니다.
콜백이 `Ex_Continue`를 반환하면 [startAt()](#startat)과 같이 첫 만료 시각을 기준으로
놓친 주기를 건너뜁니다.
침입형 타이머와 콜백 반환 코드, 재예약 규칙은 [start()](#start)와 같습니다.
재예약할 때 타이머 노드를 새로 할당하지 않습니다.

**Returns**

예약하면 `true`를 반환합니다.
워치나 콜백이 없거나 인자가 범위를 벗어나거나 워치 잠금을 획득하지 못하면 기존 예약을 유지하고 `false`를 반환합니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::startAt`](ExTimer.md#startat) · [`ExTimer::stop`](ExTimer.md#stop) · [예제](#examples)

## startAt

단조 시계의 절대 시각을 마이크로초 단위로 지정해 콜백을 예약합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool startAt(uint64 deadline, uint64 repeat = 0U);
```

**Arguments**

- `deadline` — `ExGetTickCount()` 기준의 시각입니다. 이미 지난 시각이면 다음 타이머 처리 때 실행 대상이 됩니다.
- `repeat` — 마이크로초 단위의 반복 간격입니다. `0`이면 한 번만 실행합니다.

**Library**

`libec2` / `libex2`

**Description**

[tick()](#tick)과 같은 단조 시계의 시각을 전달합니다.
예를 들어 `startAt(12345678, 500)`의 첫 만료 시각은 12,345,678 µs입니다.
워치가 12,346,900 µs에 타이머 처리를 시작하면 놓친 주기를 건너뛰고
다음 만료 시각을 12,347,178 µs로 정합니다.
계산에는 이번 타이머 처리를 시작한 시각을 사용합니다.

시각 카운터가 최댓값에서 0으로 넘어가는 경우를 포함해 만료 시각과 현재 시각의
차이는 앞뒤로 각각 `2^62` µs 미만이어야 합니다.
반복 간격도 `2^62` µs 미만이어야 합니다.
예약과 취소, 대기에 관한 규칙은 [startUs()](#startus)와 같습니다.

**Returns**

예약하면 `true`를 반환합니다.
워치나 콜백이 없거나 인자가 범위를 벗어나거나 워치 잠금을 획득하지 못하면 기존 예약을 유지하고 `false`를 반환합니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::startUs`](ExTimer.md#startus) · [`ExTimer::stop`](ExTimer.md#stop) · [예제](#examples)

## stop

타이머 예약을 취소하고 자동 반복을 중단합니다.

**Synopsis**

```cpp
#include <extk2.h>

void stop();
```

**Library**

`libec2` / `libex2`

**Description**

이미 시작한 콜백의 실행을 강제로 끝내지 않습니다. 콜백 안에서 호출하면 진행 중인 호출에 따른 다음 반복을 취소합니다. 설정과 수명 연결은 남아 있어 수신자가 유효한 동안 `start()`로 다시 예약할 수 있습니다. 예약이 없어도 호출할 수 있습니다.

`start()`와 `stop()`은 워치 잠금을 획득합니다. 다른 스레드에서 호출하면 콜백 처리가 끝날 때까지 대기할 수 있습니다. 콜백이 참조하는 객체를 해제하기 전에 예약을 취소해주세요. 수명 연결 해제와 `fini()`는 워치 스레드에서 처리해주세요.

**Returns**

반환값이 없습니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::fini`](ExTimer.md#fini) · [`ExTimer::isActive`](ExTimer.md#isactive) · [예제](#examples)

## isActive

타이머가 이벤트 루프에 예약되어 있는지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isActive() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

소유 이벤트 루프에서 조회합니다. 만료 시 예약을 제거한 뒤 콜백을 호출하므로 반복 타이머도 콜백이 실행되는 동안에는 직접 다시 예약하지 않는 한 `false`입니다. 자동 반복은 콜백이 끝난 뒤에 다시 예약됩니다.

**Returns**

이벤트 루프의 타이머 집합에 등록되어 있으면 `true`, 아니면 `false`입니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::stop`](ExTimer.md#stop) · [`ExTimer::operator uint64`](ExTimer.md#operator-uint64) · [예제](#examples)

## tick

연결된 이벤트 루프가 마지막으로 기록한 시각을 읽습니다.

**Synopsis**

```cpp
#include <extk2.h>

uint64 tick() const;
```

**Library**

`libec2` / `libex2`

**Description**

`watch->getTick()`에 저장된 값을 읽으므로 같은 반복 주기 안에서는 시간이 경과해도 값이 같을 수 있습니다. 유효한 `ExWatch`에 연결된 상태에서만 호출합니다. 초기화 전, `fini()` 이후 또는 연결된 수신자의 토큰이 만료된 뒤에는 `watch`가 널일 수 있습니다.

**Returns**

이벤트 루프의 기준 시각을 마이크로초 단위로 나타낸 값입니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::start`](ExTimer.md#start) · [`ExTimer::operator uint64`](ExTimer.md#operator-uint64) · [`ExTimer::fini`](ExTimer.md#fini) · [예제](#examples)

## operator uint64

타이머에 저장된 절대 만료 시각을 정수로 읽습니다.

**Synopsis**

```cpp
#include <extk2.h>

operator uint64 () const;
```

**Library**

`libec2` / `libex2`

**Description**

`start()`, `startUs()`, `startAt()` 또는 자동 반복으로 예약할 때 갱신한 `value`를 반환합니다. 생성 직후에는 `0`이며 정지하거나 만료된 뒤에도 마지막 값이 남을 수 있습니다. 실제 예약 여부는 `isActive()`로 확인합니다. 워치는 두 만료 시각을 `uint64`로 뺀 결과의 최상위 비트로 선후를 판단합니다. 현재 시각과 예약된 모든 타이머의 만료 시각이 `2^63`마이크로초 미만의 한 구간에 있으면 카운터가 최댓값에서 0으로 넘어가도 순서를 유지합니다.

**Returns**

`tick()`과 같은 시간 기준을 사용하는 마이크로초 단위의 절대 만료 시각입니다.

**Classification**

타이머. 수신자와 연결된 작업은 그 워치의 이벤트 루프에서 실행합니다.

**See also**

[`ExTimer::tick`](ExTimer.md#tick) · [`ExTimer::start`](ExTimer.md#start) · [`ExTimer::isActive`](ExTimer.md#isactive) · [예제](#examples)

## Examples

![100밀리초 후에 첫 콜백이 실행되고 같은 간격으로 2, 1, 0을 출력한 뒤 멈춥니다.](img/ExTimer.svg)

현재 스레드에서 이벤트 루프를 실행하면 위젯에 연결한 타이머가 100밀리초 간격으로 2, 1, 0을 출력한 뒤 멈춥니다. `start(100, 100)`의 첫 번째 인자는 첫 호출까지의 지연 시간이고 두 번째는 반복 간격입니다. 단위는 모두 밀리초입니다.

```cpp
#include <extk2.h>
#include <cstdio>

struct Countdown : ExWidget {
    ExTimer timer;
    int remaining = 3;

    uint32 onTick(ExTimer* source, ExCbInfo*) {
        std::printf("%d\n", --remaining);
        if (remaining == 0) {
            source->stop();
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("countdown");
    if (!ExModule::init(&loop, "./countdown")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    Countdown counter;
    counter.init(nullptr, "counter");
    counter.timer.initBound(&loop, &counter, &Countdown::onTick);
    counter.timer.start(100, 100);
    const int result = ExMainLoop();
    counter.destroy();
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

`2`, `1`, `0`이 차례로 출력됩니다. 마지막 콜백에서 `stop()`을 호출해 다음 반복을 취소합니다. 수신 위젯을 먼저 `destroy()`하면 `initBound()`로 연결한 타이머도 중지됩니다.

이 예제는 자체 이벤트 루프를 종료하기 위해 `ExQuitMainLoop()`를 호출합니다. 이미 실행 중인 GUI에 적용할 때는 기존 워치에 타이머를 연결하고 카운트가 끝나면 `stop()`만 호출합니다.

실행 중인 GUI에서 다음 위젯을 초기화하고 `begin()`을 호출하면 500밀리초마다 표시 상태를 바꿉니다. `pause()` 후 `resume()`으로 재개해주세요. 열 번째 호출에서 `Ex_Remove`를 반환해 반복을 끝냅니다.

```cpp
#include <extk2.h>

struct Blinker : ExWidget {
    ExTimer timer;
    int remaining = 0;
    uint32 onTimer(ExTimer*, ExCbInfo*) {
        setVisible(!isFlagVisible());
        return --remaining > 0 ? Ex_Continue : Ex_Remove;
    }
    void begin() {
        remaining = 10;
        timer.initBound(exWatchDisp, this, &Blinker::onTimer);
        resume();
    }
    void pause() { timer.stop(); }
    void resume() { if (remaining > 0) timer.start(500, 500); }
};
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [페이지 처음](#extimer-클래스) · [API 색인](README.md)
