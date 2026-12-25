# ExCallback API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCallback.md)

리스너 등록, 콜백 인자, 입력 순서와 반환 코드의 관계를 설명합니다.

[libex2/excallback.h](../../../../libex2/excallback.h) · [libex2/extypes.h](../../../../libex2/extypes.h) · [libex2/excallback.cpp](../../../../libex2/excallback.cpp) · [libex2/exwproc.cpp](../../../../libex2/exwproc.cpp) · [libex2/exapp.h](../../../../libex2/exapp.h)

[`ExCallback`](#excallback) · [`ExCallbackList`](#excallbacklist) · [`ExListenerList`](#exlistenerlist) · [`ExDrawFunc`](#exdrawfunc) · [`ExFlushFunc`](#exflushfunc) · [`ExNotify`](#exnotify) · [`ExCbInfo`](#excbinfo) · [`ExCallbackType`](#excallbacktype) · [`ExCallbackRet`](#excallbackret) · [`Ex_CbActivate`](#ex_cbactivate)

## ExCallback

필터, 핸들러, 타이머와 트리 순회에 쓰는 함수를 감쌉니다.

**Synopsis**

```cpp
#include <ex.h>

ExCallback() noexcept;
template <typename A, typename B, typename C>
ExCallback(uint32 (*f)(A*, B*, C*), A* d) noexcept;
template <typename A, typename B, typename C>
ExCallback(A* d, uint32 (A::*f)(B*, C*)) noexcept;
```

**Arguments**

- `f` — 일반 함수, 정적 멤버 함수 또는 멤버 함수 포인터입니다.
- `d` — 일반 함수의 첫 인자 또는 멤버 함수를 호출할 수신자입니다.

**Library**

`libex2`

**Description**

호출 대상과 함수 포인터를 보관합니다. 별도 메모리를 할당하지 않으며 대상의 수명을 연장하지 않습니다. 리스너는 `link()`, 타이머는 `initBound()`로 수명을 연결할 수 있습니다.

수신자에는 변경 가능한 포인터를 사용해주세요. 데이터가 없을 때는 첫 인자를 `void*`로 선언하고 `static_cast<void*>(nullptr)`을 전달해 형식을 지정합니다. 캡처가 없는 람다는 앞에 `+`를 붙여 함수 포인터로 바꿀 수 있습니다. 캡처가 필요하면 상태를 `d`로 전달해주세요.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExCbInfo`](#excbinfo) · [`ExCallbackRet`](#excallbackret) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [예제](#examples)

## ExCallbackList

이벤트 타입을 구분하지 않고 등록한 콜백을 우선순위 순으로 호출합니다.

**Synopsis**

```cpp
#include <ex.h>

ExCallbackList() noexcept;
ExCallbackList(const ExCallbackList&) = delete;
ExCallbackList& operator=(const ExCallbackList&) = delete;

void add(const ExCallback& cb, uint8 prio = 5U);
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

- `cb`, `f`, `d` — [ExCallback](#excallback) 값 또는 함수와 수신자·데이터 포인터입니다.
- `prio` — 우선순위입니다. 기본값은 5입니다.
- `object`, `cbinfo` — 각 콜백에 전달할 두 인자입니다.

**Library**

`libex2`

**Description**

`ExCallbackList`는 복사하거나 이동할 수 없습니다. 함수에 목록을 전달할 때는 `ExCallbackList&`를 사용해주세요. `ExCallback` 값은 복사할 수 있으므로 같은 콜백을 여러 목록에 등록할 수 있습니다. 수신자의 수명은 호출자가 관리합니다.

`invoke()`는 우선순위 숫자가 작은 항목부터 동기적으로 호출합니다. 우선순위가 같으면 최근 등록한 항목이 먼저입니다. `remove(cb)`는 이 순서로 함수와 수신자·데이터 포인터가 일치하는 첫 항목을 제거합니다. 호출 중 추가와 제거는 [ExListenerList](#exlistenerlist)와 같은 보류 규칙을 따릅니다.

**Returns**

`add()`와 `remove()`는 반환값이 없습니다. `size()`는 보류 중인 항목을 포함한 등록 수입니다. `invoke()`는 마지막 콜백의 결과를 반환하며, 호출한 항목이 없으면 `Ex_Continue`를 반환합니다. `Ex_Halt` 비트가 있으면 `Ex_End` 비트도 설정합니다.

**Classification**

Linux, Windows. 같은 목록의 등록·호출·제거는 한 스레드에서 처리해주세요.

**See also**

[`ExCallback`](#excallback) · [`ExListenerList`](#exlistenerlist) · [`ExCallbackRet`](#excallbackret)

## ExListenerList

이벤트 타입별로 콜백을 등록하고 호출합니다. 등록 하나, 특정 타입 전체 또는 목록 전체를 제거할 수 있습니다.

**Synopsis**

```cpp
#include <ex.h>

ExListenerList() noexcept;
ExListenerList(const ExListenerList&) = delete;
ExListenerList& operator=(const ExListenerList&) = delete;

void add(const ExCallback& cb, uint32 type, uint8 prio = 5U);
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

- `type`, `prio` — 이벤트 타입과 우선순위입니다. 등록 시 기본 우선순위는 5입니다.
- `cb`, `f`, `d` — [ExCallback](#excallback) 값 또는 함수와 수신자·데이터 포인터입니다.
- `object`, `cbinfo` — 송신자와 콜백 정보입니다. `B`는 `ExObject` 계열, `C`는 `ExCbInfo` 계열입니다.

**Library**

`libex2`

**Description**

`ExListenerList`는 복사하거나 이동할 수 없습니다. 함수에 목록을 전달할 때는 `ExListenerList&`를 사용해주세요.

`add()`는 콜백을 복사하며 수신자의 수명은 연장하지 않습니다. `invoke()`는 지정한 타입의 콜백을 동기적으로 호출합니다. 우선순위 숫자가 작을수록 앞에 오며, 같으면 최근에 등록한 항목이 앞에 옵니다. `remove()`도 이 순서로 검색합니다.

**기존 코드 변경 안내** — `remove(type)`은 이제 `type`의 등록을 모두 제거합니다. 이전처럼 우선순위 5인 등록 하나만 제거하려면 `remove(type, 5U)`로 바꿔주세요.

호출 중 추가한 항목(`fHoldOff`)은 가장 바깥쪽 `invoke()`가 끝날 때까지 실행을 보류하며, 보류 중에도 제거 대상으로 선택할 수 있습니다. 제거 표시가 있는 항목(`fRemoved`)은 호출과 제거 검색에서 건너뜁니다. 실제 삭제는 가장 바깥쪽 호출이 끝날 때 일어납니다.

같은 콜백을 여러 번 등록할 수 있습니다. 콜백에서 직접 호출한 `remove(…)`와 반환값 `Ex_Remove`는 독립적으로 처리합니다. 두 요청이 같은 등록을 가리키면 한 건만 제거됩니다. 다른 등록을 제거하고 `Ex_Remove`를 반환하면 현재 등록도 제거됩니다.

**Returns**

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
#include <ex.h>

ExDrawFunc() noexcept;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(void (*f)(A*, B*, C*, D*), A* d) noexcept;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(A* d, void (A::*f)(B*, C*, D*)) noexcept;
```

**Arguments**

- `f` — 일반 함수, 정적 멤버 함수 또는 멤버 함수 포인터입니다.
- `d` — 일반 함수의 첫 인자 또는 멤버 함수를 호출할 수신자입니다.

**Library**

`libex2`

**Description**

`B`는 `ExCanvas` 계열, `C`는 `ExWgtRes` 또는 `const ExWgtRes`, `D`는 `ExRegion` 계열입니다. `if (widget->drawFunc)`로 등록 여부를 확인합니다. 그림을 그릴 때는 전달받은 변경 영역을 클립으로 사용해주세요.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExCairo::ExCairo`](ExCairo.md#excairo) · [`ExRender::render`](ExRender.md#render) · [`ExFlushFunc`](#exflushfunc) · [예제](#examples)

## ExFlushFunc

`ExWindow`의 `flushFunc`와 `paintFunc`에 출력 함수를 연결합니다.

**Synopsis**

```cpp
#include <ex.h>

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

`libex2`

**Description**

첫 번째 호출 인자는 윈도우이고 두 번째는 갱신 영역입니다. `ExWindow`와 영역의 수명은 호출자가 관리합니다. 변경 영역을 출력하는 순서는 [ExWindow::flush](ExWindow.md#flush)를 참고해주세요.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExDrawFunc`](#exdrawfunc) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::paint`](ExWindow.md#paint) · [예제](#examples)

## ExNotify

워치의 입출력 콜백을 감쌉니다.

**Synopsis**

```cpp
#include <ex.h>

ExNotify() noexcept;
template <typename A, typename B>
ExNotify(uint32 (*f)(A*, B*), A* d) noexcept;
template <typename A, typename B>
ExNotify(A* d, uint32 (A::*f)(B*)) noexcept;
```

**Arguments**

- `f` — 일반 함수, 정적 멤버 함수 또는 멤버 함수 포인터입니다.
- `d` — 일반 함수의 첫 인자 또는 멤버 함수를 호출할 수신자입니다.

**Library**

`libex2`

**Description**

`ioAdd()`와 `ioMod()`는 `epoll_event`를 받는 함수를 저장합니다. 수신 객체를 해제하기 전에 등록을 제거해주세요.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExWatch::ioMod`](ExWatch.md#iomod) · [`ExWatch::ioDel`](ExWatch.md#iodel) · [예제](#examples)

## ExCbInfo

콜백의 원인과 추가 정보를 전달합니다.

**Synopsis**

```cpp
#include <ex.h>

uint32 type;
uint32 subtype;
ExMsg* exmsg;
void* data;

ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr) noexcept;
```

**Arguments**

- `t, s` — `type`과 세부 구분인 `subtype`입니다.
- `e, d` — 원본 메시지 `exmsg`와 추가 정보 `data`입니다. 둘 다 비어 있을 수 있습니다.

**Library**

`libex2`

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

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExCallbackType`](#excallbacktype) · [`ExMsg`](ExMsg.md) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [예제](#examples)

## ExCallbackType

리스너를 등록할 때와 이벤트를 구분할 때 사용하는 상수입니다.

**Synopsis**

```cpp
#include <ex.h>

enum class ExCallbackType : uint32;
const uint32 Ex_CbActivate = static_cast<uint32>(ExCallbackType::Ex_CbActivate);
const uint32 Ex_CbUser = static_cast<uint32>(ExCallbackType::Ex_CbUser);
```

**Library**

`libex2`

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
#include <ex.h>

enum class ExCallbackRet : uint32;
inline bool ExIsHalt(const uint32 r);
```

**Arguments**

- `r` — 반환 코드 또는 워치의 상태 비트입니다.

**Library**

`libex2`

**Description**

| 코드 | 리스너·필터·핸들러 | 타이머 |
| --- | --- | --- |
| `Ex_Continue` (`0x00`) | 다음 콜백을 호출합니다. | 반복 간격이 있으면 계속합니다. |
| `Ex_Remove` (`0x01`) | 자신을 제거하고 계속합니다. | 자동 반복을 멈춥니다. |
| `Ex_Break` (`0x02`) | 남은 콜백을 건너뜁니다. | 자동 반복을 멈춥니다. |
| `Ex_End` (`0x03`) | 자신을 제거하고 나머지를 건너뜁니다. | 자동 반복을 멈춥니다. |
| `Ex_Halt` (`0x80`) | 연결된 워치의 종료를 요청합니다. | 타이머가 속한 워치의 종료를 요청합니다. |

필터에서 `Ex_Break` 비트를 반환하면 기본 처리와 핸들러도 건너뜁니다. 트리 진입 시 `Ex_Discard`(`0x01`)는 하위 트리와 그 노드의 나가기 콜백을 건너뜁니다. 입출력 콜백은 `Ex_Halt`를 먼저 확인하고 이어서 `Ex_Remove`를 검사합니다.

**Returns**

`ExIsHalt(r)`은 `Ex_Halt` 비트가 켜져 있으면 `true`입니다. 중단 여부는 `(r & Ex_Break) != 0U`로 검사합니다.

**Classification**

Linux, Windows. 콜백의 호출 스레드와 수명은 등록 대상에 따릅니다.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExTimer::start`](ExTimer.md#start) · [`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [예제](#examples)

## Ex_CbActivate

포인터를 누르고 놓을 때의 입력 순서를 확인합니다.

**Synopsis**

```cpp
#include <ex.h>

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

기본 반복은 250밀리초 뒤부터 100밀리초 간격입니다. 기본값이 0인 더블클릭 기준은 두 값 모두 설정해야 합니다. 같은 `ExWindow`와 위젯에서 두 번 누를 때 경과 시간이 `double_click_time`(마이크로초, 0.3초는 `300000U`) 미만이고 가로·세로 거리의 합이 `double_click_distance`(픽셀) 미만이면 두 번째 메시지가 `WM_LBUTTONDBLCLK`로 바뀝니다.

**Classification**

Linux, Windows. GUI 스레드에서 입력을 처리합니다.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExWindow::onRepeatBut`](ExWindow.md#onrepeatbut) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [`ExMsg`](ExMsg.md) · [예제](#examples)

## Examples

먼저 `a`의 우선순위 1 등록을 제거합니다. 우선순위 5에서는 나중에 등록한 `b`가 먼저 제거됩니다. 남은 `a`의 두 등록을 호출한 뒤 그 타입의 두 항목과 다른 타입의 한 항목을 차례로 제거합니다. 성공하면 프로그램은 0을 반환합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <ex.h>

struct Observer {
    int calls = 0;
    uint32 onEvent(ExWidget*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
};

int main() {
    Observer a, b;
    const ExCallback cb(&a, &Observer::onEvent);
    constexpr uint32 type = Ex_CbUser;
    ExListenerList list;
    list.add(cb, type, 1U);
    list.add(cb, type);
    list.add(&b, &Observer::onEvent, type);
    list.add(cb, type, 7U);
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
#include <ex.h>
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
#include <ex.h>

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
#include <ex.h>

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
#include <ex.h>

class Chart {
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        ExCairo cr(canvas, damage);
        cr.fill_rect_rgba(ExCairo::Rect(wgt->calcRect()), ExCairo::Color(.1, .1, .1));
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

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#excallback-api) · [API 색인](README.md)
