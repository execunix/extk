# ExDialog 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExDialog.md)

`ExWindow` 안에 대화상자를 표시하고 사용자가 승인했는지 거절했는지 알립니다.

[libex2/exux/exdialog.h](../../../../libex2/exux/exdialog.h) · [libex2/exux/exdialog.cpp](../../../../libex2/exux/exdialog.cpp)

기반 클래스는 [ExWidget](ExWidget.md)입니다.

[`Completion`](#completion) · [`initDialog`](#initdialog) · [`createBackdrop`](#createbackdrop) · [`setVisible`](#setvisible) · [`open`](#open) · [`openInline`](#open) · [`exec`](#exec) · [`accept`](#accept) · [`reject`](#reject) · [`isActive`](#isactive) · [`active`](#active) · [`setDefaultButton`](#setdefaultbutton) · [`setCancelButton`](#setcancelbutton) · [`onKeyDown`](#onkeydown) · [`onChar`](#onchar) · [`onWheel`](#onwheel) · [`ExXmlDialog`](#exxmldialog)

## Completion

비동기 대화상자의 종료 결과를 받는 함수 형식입니다.

**Synopsis**

```cpp
#include <exux2.h>

using Completion = std::function<void(bool)>;
```

**Arguments**

- `bool` — 승인 시 `true`, 거절·숨김·파괴 시 `false`가 전달됩니다.

**Library**

`libextk` → `libex2`

**Description**

`open()`이 성공하면 대화상자는 세션이 끝날 때 포커스 복원을 시도한 뒤 이 함수를 호출합니다. 콜백이 필요 없으면 빈 함수 객체를 넘깁니다. 참조로 캡처하는 객체의 수명은 직접 보장하거나 만료 여부를 확인합니다.

**Returns**

콜백은 값을 반환하지 않습니다.

**Classification**

콜백. GUI 스레드에서 실행됩니다.

**See also**

[`ExDialog::open`](ExDialog.md#open) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [예제](#examples)

## initDialog

부모 위젯에 대화상자를 연결하고 숨김 상태로 초기화합니다.

**Synopsis**

```cpp
#include <exux2.h>

uint32 initDialog(ExWidget* parent, const char* name);
```

**Arguments**

- `parent` — 대화상자를 배치할 `ExWindow` 또는 그 하위 위젯입니다. 대화상자를 열 때는 부모가 표시된 `ExWindow`에 연결되어 있어야 합니다.
- `name` — 위젯 이름으로 복사할 널 종료 문자열입니다. `nullptr`이면 객체 주소를 이름으로 씁니다.

**Library**

`libextk` → `libex2`

**Description**

`ExWidget::init()`으로 부모에 연결한 뒤 `Ex_Selectable`을 켜고 `Ex_Visible`을 끕니다. 대화상자는 같은 `ExWindow`에 그리는 위젯입니다. 배경에 포인터 입력이 전달되지 않도록 부모 전체를 덮게 배치하고, 윈도우 필터에서 `active()`로 찾은 대화상자에 키와 문자 입력을 전달합니다.

XML의 `<Dialog>`는 자식 위젯을 담는 [`ExXmlDialog`](#exxmldialog)로 생성됩니다. `ExXmlDialog::open()`을 호출하면 `ExDialog`로 모달 대화상자가 열립니다.

**Returns**

성공하면 `0`을 반환합니다. `ExWidget::init()`에서 이름을 저장하지 못하면 `1`을 반환하며 선택과 표시 플래그를 바꾸지 않습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::createBackdrop`](#createbackdrop) · [`ExDialog::open`](ExDialog.md#open) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::active`](ExDialog.md#active) · [ExXmlDialog](../../../../libex2/exux/exxmldialog.h) · [extkbldr 사용법](../app/extkbldr.md#description) · [예제](#examples)

## createBackdrop

부모 위에 지정한 색으로 배경을 그리는 모달 대화상자를 숨김 상태로 생성합니다.

**Synopsis**

```cpp
#include <exux2.h>

static ExDialog* createBackdrop(ExWidget* parent, uint32 argb = 0x99000000U);
```

**Arguments**

- `parent` — 대화상자를 소유할 `ExWindow` 또는 하위 위젯입니다. 열 때는 표시된 `ExWindow`에 연결되어 있어야 합니다.
- `argb` — `0xAARRGGBB` 형식의 배경색입니다. 기본값 `0x99000000U`는 불투명도 60%의 검은색입니다.

**Library**

`libextk` → `libex2`

**Description**

반환된 대화상자를 부모로 삼아 내용과 버튼을 배치한 뒤 `open()` 또는 `exec()`로 엽니다.
열 때 영역이 비어 있으면 부모 전체를 덮습니다. 부모의 크기가 바뀌면 새 크기에 맞춰 대화상자의 영역도 갱신합니다.
표시 중에는 부모와 조상의 표시 영역 안에서 배경이 포인터 입력을 받습니다. 배경색이 투명해도 같은 규칙을 적용합니다.

닫힌 대화상자는 다시 열 수 있습니다. 부모를 파괴하면 함께 파괴됩니다.
먼저 제거하려면 `destroy()`를 호출합니다. `Ex_FreeMemory`가 설정되어 있어 메모리는 `ExApp::collect()`에서 해제하므로 직접 `delete`하지 않습니다.

**Returns**

생성한 대화상자를 가리키는 포인터를 반환합니다. 초기화에 실패하면 `nullptr`를 반환합니다. 파괴된 뒤에는 이 포인터를 사용하지 않습니다.

**Classification**

정적 멤버 함수. 위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::initDialog`](#initdialog) · [`ExDialog::open`](#open) · [`ExDialog::exec`](#exec) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## setVisible

대화상자의 표시 상태를 바꾸고 숨길 때 열린 대화상자를 취소합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setVisible(bool show) override;
```

**Arguments**

- `show` — `true`이면 표시하고 `false`이면 숨깁니다.

**Library**

`libextk` → `libex2`

**Description**

`true`만 전달하면 위젯이 표시되며 모달 처리는 시작되지 않습니다. `open()`이나 `openInline()`으로 연 대화상자를 숨기면 이 함수가 반환되기 전에 완료 함수가 `false`를 인자로 받아 실행될 수 있습니다. `exec()` 실행 중에 숨기면 취소를 요청하며, 중첩된 루프가 있으면 안쪽부터 종료합니다. 부모만 숨기는 경우 자식 대화상자의 취소 처리가 실행되지 않으므로 자식부터 닫습니다. 같은 `ExWindow`의 대화상자는 마지막에 연 것부터 닫습니다. 아래쪽 대화상자를 먼저 숨기면 위쪽 대화상자의 포인터 캡처가 해제되고 최초 포커스가 복원되지 않을 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::open`](ExDialog.md#open) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## open

대화상자를 열고 응답을 기다리지 않은 채 호출자에게 제어를 돌려줍니다.

**Synopsis**

```cpp
#include <exux2.h>

static constexpr size_t AsyncCapacity = 8U;
bool open(ExWidget* initialFocus = nullptr, Completion completed = {});
template <typename F>
[[nodiscard]] bool openInline(ExWidget* initialFocus, F&& completed);
```

**Arguments**

- `initialFocus` — 처음 포커스를 받을 하위 위젯입니다. 소유권은 호출자에게 있습니다. `nullptr`이거나 대상이 유효하지 않으면 선택 가능한 첫 하위 위젯을 찾고, 후보가 없으면 대화상자에 포커스를 줍니다.
- `completed` — `open()`은 생략 가능한 `std::function<void(bool)>`을, `openInline()`은 `bool`을 받는 호출 객체를 저장합니다. 캡처한 참조와 포인터의 수명을 확인합니다.

**Library**

`libextk` → `libex2`

**Description**

GUI 스레드에서 숨겨진 대화상자에 호출합니다. 이전 포커스를 기록하고 그 `ExWindow`의 포인터 상태를 정리한 뒤 대화상자를 앞으로 옮겨 배치합니다. 지정한 포커스 대상은 `Ex_Selectable` 또는 `Ex_FocusRender`가 있어야 합니다. 열기에 성공하면 종료 시 포커스 복원을 시도한 뒤 등록된 완료 함수를 한 번 호출합니다. 승인하면 `true`, 거절하거나 숨기거나 파괴하면 `false`를 전달합니다. 포커스 콜백에서 바로 응답하면 `open()`이 반환되기 전에 완료 함수가 실행될 수 있습니다.

Windows에서는 [`filter()`](ExMsgFifo.md#filter)로 남은 마우스 메시지를 제거할 때 윈도우 프로시저가 다시 실행될 수 있습니다. 필터링 후 대화상자와 `ExWindow`의 수명, 대화상자의 표시 상태와 소속 윈도우, 네이티브 핸들을 다시 확인합니다. 이때 같은 대화상자가 이미 열렸으면 세션을 중복 등록하지 않습니다.

`open()`과 `openInline()`은 스레드마다 미리 준비한 슬롯 `AsyncCapacity`개를 공유합니다. 모두 사용 중이면 `false`를 반환합니다. 포커스 복원과 완료 함수 호출 전에 슬롯을 반환하므로 완료 함수에서 다시 열 수 있습니다. `open()`의 `std::function`은 캡처에 따라 메모리를 할당할 수 있습니다. `openInline()`은 `sizeof(Completion)` 이내이며 저장소의 정렬 조건을 만족하고 예외 없이 이동할 수 있는 호출 객체를 슬롯 안에 저장합니다. 참조로 캡처한 객체는 완료 함수가 끝날 때까지 유지합니다.

**Returns**

대화상자를 열면 `true`를 반환합니다. 빈 슬롯이 없거나 대화상자가 이미 표시 중이거나 열려 있으면 `false`를 반환합니다. 대화상자, `ExWindow`, 부모 중 하나라도 사용할 수 없거나 배치 또는 메시지 필터링 후 재검사에 실패해도 `false`를 반환합니다. 실패한 요청의 완료 함수는 호출하지 않습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::initDialog`](ExDialog.md#initdialog) · [`ExDialog::createBackdrop`](#createbackdrop) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [예제](#examples)

## exec

GUI 스레드에서 중첩 이벤트 루프를 실행하고 대화상자의 승인 여부를 반환합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool exec(ExWatch& watch, ExWidget* initialFocus = nullptr);
```

**Arguments**

- `watch` — GUI 스레드에서 잠근 `*exWatchDisp`입니다. 다른 워치를 전달하면 표시 전에 `false`를 반환합니다.
- `initialFocus` — 처음 포커스를 받을 하위 위젯입니다. 소유권은 호출자에게 있습니다. `nullptr`이거나 대상이 유효하지 않으면 선택 가능한 첫 하위 위젯을 찾고, 후보가 없으면 대화상자에 포커스를 줍니다.

**Library**

`libextk` → `libex2`

**Description**

`exWatchDisp`를 잠근 GUI 스레드에서 호출합니다. `exec()`는 `ExModalCtrl` 객체와 세션을 스택에 두고 대화상자를 표시하기 전에 [watch.beginModal()](ExWatch.md#beginmodal)로 등록합니다. 깊이 한도에 도달하거나 [`open()`](#open)과 같은 열기 조건을 충족하지 못하면 중첩 루프에 들어가지 않고 `false`를 반환합니다. 포커스를 정한 뒤 `watch.runModal()`에서 메시지와 타이머를 처리합니다. 초기 포커스 콜백에서 이미 응답했으면 기다리지 않습니다.

각 `ExWindow`에서 가장 최근에 연 활성 대화상자만 응답합니다. 다른 `ExWindow`의 중첩 루프가 실행 중이면 바깥 응답을 보관하고 안쪽부터 복귀합니다. 닫을 때 유효한 이전 포커스를 복원합니다. 반환 뒤 다시 사용할 위젯의 수명을 확인합니다.

`exec()`에는 GUI를 담당하는 워치만 전달할 수 있습니다. [ExHost::runGui()](ExHost.md#rungui)로 스레드를 분리한 앱에서 공통 입출력을 담당하는 Main Watch를 전달하면 대화상자를 표시하기 전에 `false`를 반환합니다.

**Returns**

승인 후 대화상자가 여전히 살아 있으면 `true`입니다. 거절, 취소, 파괴, 이벤트 루프 중단, `exWatchDisp` 미설정이나 불일치 또는 열기 실패 시에는 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::open`](ExDialog.md#open) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExDialog::isActive`](ExDialog.md#isactive) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [예제](#examples)

## accept

활성 대화상자에 승인 응답을 보냅니다.

**Synopsis**

```cpp
#include <exux2.h>

void accept();
```

**Library**

`libextk` → `libex2`

**Description**

`open()`과 `openInline()`은 대화상자를 숨기고 포커스 복원을 시도한 뒤 완료 함수에 `true`를 전달합니다. `exec()`는 첫 응답을 기록하고 안쪽 루프부터 복귀합니다. 같은 `ExWindow`에서 비활성인 대화상자의 요청은 무시합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::reject`](ExDialog.md#reject) · [`ExDialog::open`](ExDialog.md#open) · [`ExDialog::exec`](ExDialog.md#exec) · [`ExDialog::isActive`](ExDialog.md#isactive) · [예제](#examples)

## reject

활성 대화상자에 거절 응답을 보냅니다.

**Synopsis**

```cpp
#include <exux2.h>

void reject();
```

**Library**

`libextk` → `libex2`

**Description**

`open()`과 `openInline()`은 대화상자를 숨기고 포커스 복원을 시도한 뒤 완료 함수에 `false`를 전달합니다. `exec()`는 첫 응답을 기록하고 안쪽 루프부터 복귀합니다. 같은 `ExWindow`에서 비활성인 대화상자의 요청은 무시합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::accept`](ExDialog.md#accept) · [`ExDialog::setVisible`](ExDialog.md#setvisible) · [`ExDialog::isActive`](ExDialog.md#isactive) · [예제](#examples)

## isActive

이 대화상자가 현재 `ExWindow`에서 응답을 받을 수 있는 상태인지 검사합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool isActive() const;
```

**Library**

`libextk` → `libex2`

**Description**

현재 스레드에서 이 `ExWindow`에 가장 최근에 연 대화상자가 자신인지, 이미 응답을 기록했는지 검사합니다. 부모의 표시 상태나 다른 `ExWindow`의 모달 루프 깊이는 검사하지 않습니다.

**Returns**

이 대화상자가 `ExWindow`의 최상위 모달 대화상자이고 종료 요청을 받지 않았으면 `true`를 반환합니다. `ExWindow`에서 분리됐거나 취소됐거나 다른 대화상자가 그 위에 열려 있으면 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::active`](ExDialog.md#active) · [`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExDialog::exec`](ExDialog.md#exec) · [예제](#examples)

## active

지정한 `ExWindow`의 입력을 받을 최상위 모달 대화상자를 찾습니다.

**Synopsis**

```cpp
#include <exux2.h>

static ExDialog* active(const ExWindow& window);
```

**Arguments**

- `window` — 입력 범위를 조회할 `ExWindow`입니다. `ExWindow`의 GUI 스레드에서 호출합니다.

**Library**

`libextk` → `libex2`

**Description**

현재 스레드에 기록된 대화상자를 최근에 연 순서로 검사합니다. 취소되었거나 `ExWindow` 또는 대화상자의 수명이 끝난 항목은 건너뜁니다. `exec()`에 응답한 직후에는 루프가 반환될 때까지 `isActive()`가 `false`인 대화상자가 조회될 수 있습니다.

**Returns**

`window`에서 찾은 대화상자의 비소유 포인터를 반환합니다. 찾지 못하면 `nullptr`입니다. 이벤트를 처리하는 동안 대상이 바뀔 수 있으므로 다음 입력을 처리할 때 다시 조회합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::isActive`](ExDialog.md#isactive) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [예제](#examples)

## setDefaultButton

Enter 키의 기본 동작을 처리할 위젯을 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setDefaultButton(ExWidget* widget);
```

**Arguments**

- `widget` — 활성화할 하위 위젯의 비소유 포인터입니다. `nullptr`을 전달하면 지정을 해제합니다.

**Library**

`libextk` → `libex2`

**Description**

Enter 키를 누르면 현재 포커스를 받은 위젯에 먼저 활성화를 시도합니다. 그 위젯에 전달할 수 없을 때만 기본 버튼에 `Ex_CbActivate`를 전달합니다. 지정한 위젯이 파괴되었거나 선택할 수 없으면 건너뜁니다. 승인하려면 버튼의 활성화 리스너에서 `accept()`를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExDialog::setCancelButton`](ExDialog.md#setcancelbutton) · [`ExDialog::accept`](ExDialog.md#accept) · [`ExFocusScope::activate`](ExFocusScope.md#activate) · [예제](#examples)

## setCancelButton

Esc 키의 취소 동작을 처리할 위젯을 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setCancelButton(ExWidget* widget);
```

**Arguments**

- `widget` — 활성화할 하위 위젯의 비소유 포인터입니다. `nullptr`을 전달하면 지정을 해제합니다.

**Library**

`libextk` → `libex2`

**Description**

Esc 키를 누르면 지정한 위젯의 수명과 선택 가능 여부를 확인합니다. 전달할 수 있으면 `Ex_CbActivate`만 전달하며, 대화상자를 닫을지는 리스너가 결정합니다. 지정하지 않았거나 전달할 수 없으면 `reject()`를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExDialog::setDefaultButton`](ExDialog.md#setdefaultbutton) · [`ExDialog::reject`](ExDialog.md#reject) · [예제](#examples)

## onKeyDown

활성 대화상자에서 포커스 이동과 버튼 활성화 키를 처리합니다.

**Synopsis**

```cpp
#include <exux2.h>

virtual uint32 onKeyDown(ExMsg& message, bool shift);
```

**Arguments**

- `message` — 윈도우 필터가 전달하는 `WM_KEYDOWN` 메시지입니다. `wParam`에서 가상 키 코드를 읽으며 활성화 콜백에도 같은 메시지를 전달합니다.
- `shift` — 키를 누를 때 Shift가 눌려 있으면 `true`입니다. Tab의 이동 방향을 결정합니다.

**Library**

`libextk` → `libex2`

**Description**

기본 구현은 Tab과 Shift+Tab으로 포커스를 순환하고 Space로 현재 위젯을 활성화합니다. Enter는 현재 위젯을 우선하고, 활성화 대상을 찾지 못하면 기본 버튼을 사용합니다. Esc는 취소 버튼을 활성화하거나 `reject()`를 호출합니다. 파생 클래스는 별도 키를 먼저 처리한 다음 나머지 키를 기본 구현에 넘길 수 있습니다.

**Returns**

기본 구현은 비활성 상태이거나 지정된 동작이 없는 키에도 `Ex_Break`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExFocusScope::move`](ExFocusScope.md#move) · [`ExDialog::setDefaultButton`](ExDialog.md#setdefaultbutton) · [`ExDialog::setCancelButton`](ExDialog.md#setcancelbutton) · [예제](#examples)

## onChar

대화상자에 전달된 문자 입력을 처리합니다.

**Synopsis**

```cpp
#include <exux2.h>

virtual uint32 onChar(uint32);
```

**Arguments**

- `ch` — 입력 문자 하나를 나타내는 `uint32` 값입니다. 헤더에서는 매개변수 이름을 생략합니다.

**Library**

`libextk` → `libex2`

**Description**

윈도우 필터에서 `WM_CHAR`의 `wParam`을 전달합니다. 기본 구현은 문자를 소비하며 내용을 변경하지 않습니다. 텍스트를 편집하는 파생 클래스는 이 함수를 재정의해 포커스와 입력 가능 상태를 확인한 뒤 문자를 반영합니다.

**Returns**

기본 구현은 `Ex_Break`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::active`](ExDialog.md#active) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [예제](#examples)

## onWheel

대화상자에 전달된 포인터 휠 입력을 처리합니다.

**Synopsis**

```cpp
#include <exux2.h>

virtual bool onWheel(const ExMsg&);
```

**Arguments**

- `message` — 휠 입력을 담은 읽기 전용 메시지입니다. 호출 중에만 참조하며 헤더에서는 매개변수 이름을 생략합니다.

**Library**

`libextk` → `libex2`

**Description**

윈도우 필터에서 활성 대화상자에 전달합니다. 기본 구현은 아무 작업도 하지 않습니다. 스크롤이 필요한 파생 클래스가 포인터 위치와 윈도우 필터에서 정한 이동량 단위를 확인해 처리합니다.

**Returns**

기본 구현은 `false`입니다. 파생 클래스에서는 입력을 처리했으면 `true`를 반환할 수 있습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExDialog::active`](ExDialog.md#active) · [`ExDialog::isActive`](ExDialog.md#isactive) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [예제](#examples)

## ExXmlDialog

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlDialog* create(ExWidget* parent);
const std::string& getTitle() const noexcept;
void setTitle(const std::string& text);
bool open(ExWidget* initialFocus = nullptr);
bool isActive() const;
void accept();
void reject();
void setVisible(bool show) override;
```

**Arguments**

`parent`는 대화상자를 담는 부모 위젯, `text`는 제목입니다. `initialFocus`로 처음 포커스를 받을 위젯을 지정합니다. `show`는 표시 여부입니다.

**Library**

`libextk` → `libex2`

**Description**

화면 안의 XML `<Dialog>`는 [ExXmlDialog](../../../../libex2/exux/exxmldialog.h)로 생성됩니다. `ExContainer`를 상속하므로 자식 위젯을 같은 문서에 배치할 수 있습니다. `setVisible(true)`는 편집 중 내용을 표시할 뿐입니다. 프로젝트 XML에서 별도 화면을 참조하는 [대화상자 모듈](ExProject.md)은 별도의 화면 파일을 사용합니다.

`open()`은 원래 부모 아래에 [모달 배경](#createbackdrop)을 만들고 대화상자와 자식을 함께 옮긴 뒤 [openInline()](#open)으로 비동기 세션을 시작합니다. 중첩 루프에 진입하지 않습니다. 열려 있는 동안에도 [findById()](ExBasic.md#findbyid)로 내부 위젯을 찾을 수 있습니다.

부모와 대화상자가 살아 있으면 세션 종료 시 대화상자를 숨기고 원래 부모의 마지막 자식으로 돌려놓은 뒤 [ExEvent::Change](ExBasic.md#exevent)를 보냅니다. `accept()`로 승인하면 1, `reject()`로 거절하거나 `setVisible(false)`로 취소하면 0입니다. [구현](../../../../libex2/exux/exxmldialog.cpp)은 파괴된 대화상자에 완료 이벤트를 보내지 않습니다.

**Returns**

`create()`는 새 위젯을, `getTitle()`은 제목의 상수 참조를 반환합니다. `open()`은 세션 시작에 성공하면 `true`입니다. 부모나 윈도우가 없거나 이미 열려 있거나 입력이 차단되었거나 배경 생성 또는 열기에 실패하면 `false`입니다. `isActive()`는 현재 입력을 받는 모달 세션인지 알려 줍니다. 다른 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExXmlDialog`](ExXmlDialog.md) · [`ExDialog::open`](#open) · [`ExDialog::exec`](#exec) · [`ExDoc`](ExDoc.md) · [예제](#examples)

## Examples

```cpp
#include <exux2.h>

bool showChoice(ExDialog& dialog, bool& result) {
    return dialog.openInline(nullptr, [&result](bool accepted) {
        result = accepted;
    });
}
```

`showChoice()`의 반환값은 대화상자를 열었는지 알려 줍니다. 완료 함수가 사용자의 응답을 `result`에 기록하므로 함수가 끝날 때까지 `result`를 유지해주세요.

![open()이 성공한 뒤 Enter는 done(true), Esc는 done(false)를 호출합니다. 열기 실패는 따로 처리합니다.](img/ExDialog.svg)

저장 여부를 동기식 `ask(watch)` 또는 비동기식 `askLater()`로 묻습니다. 윈도우를 표시한 뒤 둘 중 하나를 호출합니다. `reportChoice()`는 열기 실패와 사용자의 취소를 따로 처리합니다.

```cpp
#include <exux2.h>
#include <cstdio>

// ExWindow 파생 클래스의 멤버로 두고, 그 객체를 초기화한 뒤 setup()을 한 번 호출합니다.
struct SaveDialog final : ExDialog {
    ExButton save, cancel;

    bool setup(ExWindow& window) {
        if (initDialog(&window, "save_dialog") != 0U) return false;
        if (save.init(this, "save", "Save") || cancel.init(this, "cancel", "Cancel")) {
            destroy();
            return false;
        }
        save.setArea(ExRect(16, 16, 100, 40));
        cancel.setArea(ExRect(124, 16, 100, 40));
        save.link(this, &SaveDialog::answer, Ex_CbActivate);
        cancel.link(this, &SaveDialog::answer, Ex_CbActivate);
        setDefaultButton(&save);
        setCancelButton(&cancel);
        return true;
    }

    uint32 answer(ExWidget* button, ExCbInfo* info) {
        if (info->type != Ex_CbActivate) return Ex_Continue;
        if (button == &save && save.isEnabled()) accept();
        if (button == &cancel && cancel.isEnabled()) reject();
        return Ex_Break;
    }

    // GUI 이벤트 처리 중에 호출합니다. 윈도우 필터는 활성 대화상자에 키를 전달합니다.
    bool ask(ExWatch& watch) { return exec(watch, &save); }
};

// 반환값은 열기 성공 여부입니다. 실제 응답은 done으로 전달됩니다.
bool askLater(SaveDialog& dialog, ExDialog::Completion done) {
    return dialog.open(&dialog.save, done);
}

void reportChoice(SaveDialog& dialog) {
    if (!askLater(dialog, [](bool accepted) {
        std::puts(accepted ? "Save" : "Canceled");
    })) {
        std::puts("Cannot open");
    }
}

// ExWindow를 초기화할 때 한 번 생성하고, 윈도우를 표시한 뒤 notice->open()으로 엽니다.
ExDialog* createNotice(ExWindow& window) {
    auto* notice = ExDialog::createBackdrop(&window);
    if (!notice) return nullptr;
    auto* ok = ExXmlButton::create(notice);
    ok->setGeometry(16, 16, 100, 40);
    ok->setText("OK");
    ok->on(ExEvent::Click, [notice](ExBasic&, int32) { notice->accept(); });
    notice->setDefaultButton(ok);
    return notice;
}
```

`reportChoice(dialog)`를 호출하면 저장 버튼이 포커스를 받습니다. Enter를 누르면 `Save`, Esc를 누르면 `Canceled`가 출력됩니다. 열린 상태에서 같은 대화상자를 다시 요청하면 두 번째 호출은 `Cannot open`을 출력하고 첫 번째 응답을 기다리는 콜백은 그대로 남습니다.

[dialog.cpp](../../../../libex2/exux/tests/dialog.cpp) · [focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [페이지 처음](#exdialog-클래스) · [API 색인](README.md)
