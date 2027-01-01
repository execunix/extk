# ExWidget 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExWidget.md)

위젯 트리의 부모·자식 관계와 각 위젯의 위치, 크기, 표시 상태, 이벤트 리스너를 관리합니다.

[libex2/extk/exwidget.h](../../../../libex2/extk/exwidget.h) · [libex2/extk/exwidget.cpp](../../../../libex2/extk/exwidget.cpp)

[`init`](#init) · [`getName`](#getname) · [`getData`](#getdata) · [`create`](#create) · [`getParent`](#getparent) · [`getWindow`](#getwindow) · [`getChildHead`](#getchildhead) · [`getChildTail`](#getchildtail) · [`getBroPrev`](#getbroprev) · [`getBroNext`](#getbronext)

[`attachHead`](#attachhead) · [`attachTail`](#attachtail) · [`detachParent`](#detachparent) · [`detachAll`](#detachall) · [`toFront`](#tofront) · [`toBack`](#toback)

[`next`](#next) · [`prev`](#prev) · [`last`](#last) · [`seekNext`](#seeknext) · [`seekPrev`](#seekprev) · [`seekLast`](#seeklast) · [`enumBackToFront`](#enumbacktofront) · [`enumFrontToBack`](#enumfronttoback)

[`layout`](#layout) · [`setArea`](#setarea) · [`setPos`](#setpos) · [`setSize`](#setsize) · [`getBox`](#getbox) · [`getRect`](#getrect) · [`calcRect`](#calcrect) · [`calcBox`](#calcbox)

[`damage`](#damage) · [`dumpImage`](#dumpimage) · [`isOpaque`](#isopaque) · [`setOpaque`](#setopaque) · [`setOpaqueRegion`](#setopaqueregion) · [`setFlags`](#setflags) · [`getFlags`](#getflags) · [`setSelect`](#setselect) · [`isExtentContainPoint`](#isextentcontainpoint) · [`isSelectable`](#isselectable) · [`getPointOwner`](#getpointowner) · [`getSelectable`](#getselectable)

[`realize`](#realize) · [`unrealize`](#unrealize) · [`setVisible`](#setvisible) · [`isVisible`](#isvisible) · [`isFlagVisible`](#isflagvisible) · [`destroy`](#destroy) · [`onWidgetDestroyed`](#onwidgetdestroyed) · [`lifetime`](#lifetime)

[`link`](#link) · [`addListener`](#addlistener) · [`removeListener`](#removelistener) · [`invokeListener`](#invokelistener)

## init

위젯의 이름, 부모와 초기 영역을 설정합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 init(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
[[nodiscard]] bool bindNameBuffer(char* buffer, size_t capacity) noexcept;
bool setName(const char* text);
```

**Arguments**

- `parent` — 부모로 연결할 위젯입니다. `nullptr`이면 연결 단계를 건너뜁니다.
- `name` — 복사할 이름입니다. `nullptr`이면 객체 주소를 사용합니다.
- `area` — 부모 기준 영역입니다. `nullptr`이면 기존 영역을 유지합니다.
- `buffer` — 위젯이 소멸할 때까지 유지할 이름 버퍼입니다.
- `capacity` — 종료 문자를 포함한 바이트 수입니다. 1부터 `UINT32_MAX`까지 지정합니다.
- `text` — 새 이름입니다. `nullptr`을 전달하면 객체 주소를 기록합니다.

**Library**

`libex2`

**Description**

부모가 있으면 자식 목록 끝에 붙입니다. `Ex_Destroyed`를 해제하고 `Ex_Exposed`와 `Ex_Damaged`를 설정해 영역 재계산을 요청합니다. 파생 클래스의 상태나 데이터 포인터까지 초기화하지는 않습니다.

처음 생성한 위젯의 `area`는 `(0, 0, 0, 0)`입니다. `init()`은 객체의 저장 공간을 할당하거나 소유권을 넘기지 않습니다.

**Returns**

`init()`은 성공하면 `0`을 반환합니다. 이름을 저장하지 못하면 부모 연결과 영역 설정을 진행하지 않고 `1`을 반환합니다.

`bindNameBuffer()`는 첫 이름을 지정하기 전에 유효한 버퍼를 연결하면 `true`, 이름이나 버퍼가 이미 있거나 인자가 유효하지 않으면 `false`를 반환합니다. 연결에 성공하면 이름을 저장할 때 힙을 사용하지 않습니다.

`setName()`은 이름을 저장하면 `true`를 반환합니다. 고정 버퍼에 종료 문자까지 넣을 공간이 없거나 할당에 실패하면 이전 이름을 유지하고 `false`를 반환합니다. [`getName()`](#getname)으로 저장한 값을 읽습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::getParent`](ExWidget.md#getparent) · [`ExWidget::create`](ExWidget.md#create) · [예제](#examples)

## getName

**Synopsis**

```cpp
#include <extk2.h>

const char* getName() const noexcept;
```

**Library**

`libex2`

**Description**

`ExWgtRes`에서 상속한 함수입니다. [`init()`](#init)이나 `setName()`이 저장한 이름을 읽습니다. `bindNameBuffer()`로 버퍼만 연결하고 이름을 쓰지 않았으면 빈 문자열을 가리킵니다. 이름이 바뀌거나 위젯이 소멸한 뒤에도 필요하면 문자열을 미리 복사해주세요.

**Returns**

현재 이름을 가리키는 포인터입니다. 이름도 버퍼도 없으면 문자열 `"(null)"`을 가리킵니다.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::init`](#init) · [`ExWidget::getData`](#getdata) · [예제](#examples)

## getData

**Synopsis**

```cpp
#include <extk2.h>

void* getData() const noexcept;
void setData(void* p) noexcept;
```

**Arguments**

- `p` — 호출자가 수명을 관리하는 데이터의 주소입니다. 연결을 지울 때는 `nullptr`을 지정합니다.

**Library**

`libex2`

**Description**

`ExWgtRes`에서 상속한 `setData()`는 주소만 저장합니다. 새 주소를 대입하거나 위젯을 파괴해도 기존 데이터를 해제하지 않습니다. 툴킷이나 복합 위젯이 이 필드를 사용할 수 있으므로 용도를 확인한 뒤 지정해주세요. Draw 콜백에서는 `getData()`로 필요한 값을 읽기만 합니다.

**Returns**

`getData()`는 마지막에 저장한 포인터를 반환합니다. 초깃값은 `nullptr`입니다. `setData()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getName`](#getname) · [`ExDrawFunc`](ExCallback.md#exdrawfunc) · [예제](#examples)

## create

새 위젯을 할당하고 부모의 자식 목록 끝에 붙입니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* create(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
```

**Arguments**

- `parent` — 부모 위젯입니다. `nullptr`이면 분리된 상태로 만듭니다.
- `name` — 복사할 디버그용 이름입니다. 생략하면 객체 주소를 문자열로 사용합니다.
- `area` — 부모 기준 영역입니다. 생략하면 위치와 크기가 모두 0입니다.

**Library**

`libex2`

**Description**

`new ExWidget()`으로 할당한 뒤 `Ex_FreeMemory`를 설정하고 `init()`을 호출합니다. 새 위젯의 표시 플래그는 켜져 있습니다. 부모가 있으면 형제 중 가장 앞에 놓입니다. `drawFunc`에 그리기 함수를 지정해주세요. 기본 그리기 함수는 `DEBUG` 빌드에서만 확인용 테두리를 그립니다.

위젯이나 조상의 `destroy()`를 호출하면 그 위젯은 `ExApp::collect()`의 삭제 대상이 됩니다. 직접 `delete`하지 말아주세요. 호출자가 저장 공간을 관리하는 멤버 객체나 지역 변수는 `init()`으로 초기화합니다.

**Returns**

성공하면 새 위젯을 가리키는 포인터를 반환합니다. 객체를 할당하지 못하거나 `init()`이 실패하면 `nullptr`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::init`](ExWidget.md#init) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [예제](#examples)

## getParent

바로 위 부모를 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getParent() const noexcept;
```

**Library**

`libex2`

**Description**

현재 트리의 연결을 읽습니다. 반환한 포인터를 저장해도 부모의 수명은 연장되지 않습니다.

**Returns**

부모 위젯을 반환합니다. 부모가 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getWindow`](ExWidget.md#getwindow) · [`ExWidget::init`](ExWidget.md#init) · [예제](#examples)

## getWindow

위젯이 속한 `ExWindow`를 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWindow* getWindow() const;
```

**Library**

`libex2`

**Description**

자신부터 부모 방향으로 올라가며 독립된 윈도우 경계를 찾습니다. `ExWindow`에서 호출하면 자기 자신을 얻습니다.

**Returns**

연결된 `ExWindow`를 가리키는 포인터입니다. 트리에 `ExWindow`가 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getParent`](ExWidget.md#getparent) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [예제](#examples)

## getChildHead

맨 뒤에 있는 직계 자식을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getChildHead() noexcept;

const ExWidget* getChildHead() const noexcept;
```

**Library**

`libex2`

**Description**

자식 목록의 첫 항목입니다. 여기서 `getBroNext()`를 반복하면 그리는 순서대로 뒤에서 앞으로 이동합니다.

**Returns**

첫 자식의 포인터입니다. 자식이 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::getBroNext`](ExWidget.md#getbronext) · [`ExWidget::attachHead`](ExWidget.md#attachhead) · [예제](#examples)

## getChildTail

맨 앞에 있는 직계 자식을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getChildTail() noexcept;

const ExWidget* getChildTail() const noexcept;
```

**Library**

`libex2`

**Description**

자식 목록의 마지막 항목입니다. 다른 형제보다 나중에 그려지며 포인터 입력을 판정할 때 먼저 검사합니다. `getBroPrev()`로 뒤쪽 형제를 찾습니다.

**Returns**

마지막 자식의 포인터입니다. 자식이 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getChildHead`](ExWidget.md#getchildhead) · [`ExWidget::getBroPrev`](ExWidget.md#getbroprev) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [예제](#examples)

## getBroPrev

바로 뒤에 있는 형제를 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getBroPrev() noexcept;

const ExWidget* getBroPrev() const noexcept;
```

**Library**

`libex2`

**Description**

같은 부모의 자식 목록에서 한 칸만 이동합니다. `prev()`와 달리 하위 트리나 부모로 이동하지 않습니다.

**Returns**

바로 뒤쪽 형제의 포인터입니다. 부모가 없거나 자신이 맨 뒤에 있으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getBroNext`](ExWidget.md#getbronext) · [`ExWidget::getChildHead`](ExWidget.md#getchildhead) · [`ExWidget::prev`](ExWidget.md#prev) · [예제](#examples)

## getBroNext

바로 앞에 있는 형제를 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getBroNext() noexcept;

const ExWidget* getBroNext() const noexcept;
```

**Library**

`libex2`

**Description**

같은 부모의 자식 목록에서 한 칸만 이동합니다. `next()`와 달리 하위 트리나 부모로 이동하지 않습니다.

**Returns**

바로 앞쪽 형제의 포인터입니다. 부모가 없거나 자신이 맨 앞에 있으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getBroPrev`](ExWidget.md#getbroprev) · [`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::next`](ExWidget.md#next) · [예제](#examples)

## attachHead

자식을 형제 중 맨 뒤에 붙입니다.

**Synopsis**

```cpp
#include <extk2.h>

void attachHead(ExWidget* child);
```

**Arguments**

- `child` — 붙일 위젯입니다. `nullptr`이거나 이미 그 위치라면 그대로 둡니다. 자신이나 조상은 전달하지 말아주세요.

**Library**

`libex2`

**Description**

맨 앞에 붙인 자식은 형제 위젯보다 먼저 그려집니다. 이 자식을 옮기면 하위 트리 전체가 함께 이동합니다. 부모를 바꿀 때 좌표와 입력 상태는 `attachTail()`과 같은 규칙을 따릅니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::getChildHead`](ExWidget.md#getchildhead) · [`ExWidget::toBack`](ExWidget.md#toback) · [`ExWidget::detachParent`](ExWidget.md#detachparent) · [예제](#examples)

## attachTail

자식을 형제 중 맨 앞에 붙입니다.

**Synopsis**

```cpp
#include <extk2.h>

void attachTail(ExWidget* child);
```

**Arguments**

- `child` — 붙일 위젯입니다. `nullptr`이거나 이미 그 위치라면 그대로 둡니다. 자신이나 조상은 전달하지 말아주세요.

**Library**

`libex2`

**Description**

기존 부모에서 자식을 분리하고 하위 트리와 함께 옮깁니다. `area`는 새 부모 기준으로 해석하며 다음 렌더링에서 영역을 다시 계산합니다. 다른 부모로 옮기면 이전 `ExWindow`의 입력 상태를 정리합니다. 같은 부모에서 순서만 바꾸면 포커스와 진행 중인 포인터 입력을 유지합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::attachHead`](ExWidget.md#attachhead) · [`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::toFront`](ExWidget.md#tofront) · [`ExWidget::detachParent`](ExWidget.md#detachparent) · [예제](#examples)

## detachParent

하위 트리의 내부 연결을 유지한 채 부모에서 분리합니다.

**Synopsis**

```cpp
#include <extk2.h>

void detachParent();
```

**Library**

`libex2`

**Description**

이전 `ExWindow`에서 하위 트리의 포커스, 캡처, 누름과 자동 반복 상태를 정리하고 이전 위치의 갱신을 요청합니다. 부모가 없으면 그대로 둡니다. 다시 붙일 때는 새 부모의 `attachTail()`이나 `attachHead()`를 호출해주세요.

분리한 위젯은 이전 `ExWindow`를 파괴해도 남습니다. 사용이 끝나면 `destroy()`를 호출해주세요. 잠시 숨길 때는 `setVisible(false)`로 연결을 유지할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::detachAll`](ExWidget.md#detachall) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## detachAll

자신과 모든 하위 위젯을 개별 위젯으로 분리합니다.

**Synopsis**

```cpp
#include <extk2.h>

void detachAll();
```

**Library**

`libex2`

**Description**

하위 트리의 입력 상태를 정리하고 이전 영역을 갱신 대상으로 표시합니다. 마지막 자손부터 자신까지 각각 부모에서 분리합니다. `destroy()`는 호출하지 않습니다. 재사용하거나 나중에 파괴할 각 위젯의 포인터를 미리 보관해주세요.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::detachParent`](ExWidget.md#detachparent) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## toFront

하위 트리를 형제 중 맨 앞으로 옮깁니다.

**Synopsis**

```cpp
#include <extk2.h>

void toFront();
```

**Library**

`libex2`

**Description**

부모의 `attachTail(this)`를 호출합니다. 부모가 없거나 이미 맨 앞에 있으면 그대로 둡니다. 다음 렌더링에서 겹친 부분을 갱신합니다. 포커스와 포인터 입력은 유지되며, 숨긴 위젯을 표시하려면 `setVisible(true)`도 호출해주세요.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::toBack`](ExWidget.md#toback) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## toBack

하위 트리를 형제 중 맨 뒤로 옮깁니다.

**Synopsis**

```cpp
#include <extk2.h>

void toBack();
```

**Library**

`libex2`

**Description**

부모의 `attachHead(this)`를 호출합니다. 부모가 없거나 이미 맨 뒤에 있으면 그대로 둡니다. 다음 렌더링에서 겹친 부분을 갱신합니다. 위치와 크기, 포커스와 진행 중인 포인터 입력은 유지됩니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::toFront`](ExWidget.md#tofront) · [`ExWidget::attachHead`](ExWidget.md#attachhead) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## next

깊이 우선 순서의 다음 위젯을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* next() noexcept;
```

**Library**

`libex2`

**Description**

맨 뒤 자식, 바로 앞 형제, 조상의 바로 앞 형제 순으로 찾습니다. 숨긴 위젯도 방문합니다. 시작점의 하위 트리를 벗어날 수 있으므로 한 하위 트리만 순회하려면 시작점의 `last()`까지 처리하고 멈춰주세요. 순회 중에 위젯을 파괴하거나 옮기지 말아주세요.

**Returns**

다음 위젯의 포인터입니다. 트리 끝이면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::prev`](ExWidget.md#prev) · [`ExWidget::last`](ExWidget.md#last) · [`ExWidget::getBroNext`](ExWidget.md#getbronext) · [`ExWidget::seekNext`](ExWidget.md#seeknext) · [예제](#examples)

## prev

깊이 우선 순서의 이전 위젯을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* prev() noexcept;
```

**Library**

`libex2`

**Description**

바로 뒤 형제가 있으면 그 형제의 `last()`로 이동합니다. 자신이 첫 자식이면 부모로 이동합니다. 하위 트리를 역순으로 순회할 때는 `last()`에서 시작해 그 하위 트리의 루트에서 멈춰주세요.

**Returns**

이전 위젯의 포인터입니다. 부모가 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::next`](ExWidget.md#next) · [`ExWidget::last`](ExWidget.md#last) · [`ExWidget::getBroPrev`](ExWidget.md#getbroprev) · [`ExWidget::seekPrev`](ExWidget.md#seekprev) · [예제](#examples)

## last

하위 트리를 깊이 우선 순서로 순회할 때의 마지막 위젯을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* last() noexcept;
```

**Library**

`libex2`

**Description**

맨 앞 자식으로 계속 내려가며 자식이 없는 위젯에서 멈춥니다. `next()` 순회의 마지막 항목 또는 `prev()` 순회의 시작점으로 사용합니다.

**Returns**

마지막 자손의 포인터입니다. 자식이 없으면 자신입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::next`](ExWidget.md#next) · [`ExWidget::prev`](ExWidget.md#prev) · [`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::seekLast`](ExWidget.md#seeklast) · [예제](#examples)

## seekNext

지정한 위젯을 기준으로 깊이 우선 순서의 다음 위젯을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* seekNext(ExWidget* seek) noexcept;
```

**Arguments**

- `seek` — 탐색을 시작할 위젯입니다. `nullptr`은 전달할 수 없습니다.

**Library**

`libex2`

**Description**

`seek->next()`와 같은 순서로 탐색합니다. 호출자가 전달한 `seek` 포인터는 바뀌지 않습니다.

**Returns**

다음 위젯의 포인터입니다. 트리 끝이면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::next`](ExWidget.md#next) · [`ExWidget::seekPrev`](ExWidget.md#seekprev) · [예제](#examples)

## seekPrev

지정한 위젯을 기준으로 깊이 우선 순서의 이전 위젯을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* seekPrev(ExWidget* seek) noexcept;
```

**Arguments**

- `seek` — 탐색을 시작할 위젯입니다. `nullptr`은 전달할 수 없습니다.

**Library**

`libex2`

**Description**

`seek->prev()`와 같은 순서로 탐색합니다. 호출자가 전달한 `seek` 포인터는 바뀌지 않습니다.

**Returns**

이전 위젯의 포인터입니다. 부모가 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::prev`](ExWidget.md#prev) · [`ExWidget::seekNext`](ExWidget.md#seeknext) · [예제](#examples)

## seekLast

지정한 위젯의 하위 트리에서 깊이 우선 순서의 마지막 위젯을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* seekLast(ExWidget* seek) noexcept;
```

**Arguments**

- `seek` — 탐색을 시작할 위젯입니다. `nullptr`은 전달할 수 없습니다.

**Library**

`libex2`

**Description**

`seek->last()`와 같은 순서로 탐색합니다. 호출자가 전달한 `seek` 포인터는 바뀌지 않습니다.

**Returns**

마지막 자손의 포인터입니다. 자식이 없으면 `seek`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::last`](ExWidget.md#last) · [`ExWidget::seekNext`](ExWidget.md#seeknext) · [예제](#examples)

## enumBackToFront

형제를 뒤에서 앞으로 방문하며 위젯마다 진입과 이탈을 알립니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* enumBackToFront(ExWidget* begin, ExWidget* end,
                                  const ExCallback& cb, ExCbInfo* cbinfo);
```

**Arguments**

- `begin` — 처음 방문할 위젯입니다. 유효한 포인터를 전달합니다.
- `end` — 이 위젯의 처리를 마치면 멈춥니다. 하위 트리 하나만 방문하려면 `begin`을 전달합니다. `nullptr`이면 루트까지 올라갑니다.
- `cb` — 현재 위젯과 이벤트 정보를 받는 콜백입니다.
- `cbinfo` — 순회 중 재사용할 정보입니다. `nullptr`이면 임시 객체를 만듭니다.

**Library**

`libex2`

**Description**

자식을 방문하기 전에 `cbinfo->type`을 `Ex_CbEnumEnter`로, 방문한 뒤에 `Ex_CbEnumLeave`로 바꿔 콜백을 호출합니다. 자식이 없는 위젯에도 두 번 호출합니다. 숨긴 위젯도 포함합니다.

`Ex_Continue`로 계속합니다. 진입할 때 `Ex_Discard`를 반환하면 그 위젯의 자손과 이탈 호출을 건너뜁니다. 어느 단계에서든 `Ex_Break`가 있으면 즉시 멈춥니다. 순회 도중 위젯을 이동하거나 파괴하지 말아주세요.

**Returns**

중단한 위젯 또는 순회를 마친 위젯(보통 `end`)입니다. 검색 성공 여부를 별도로 기록해주세요.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::enumFrontToBack`](ExWidget.md#enumfronttoback) · [`ExWidget::next`](ExWidget.md#next) · [`ExWidget::last`](ExWidget.md#last) · [예제](#examples)

## enumFrontToBack

형제를 앞에서 뒤로 방문하며 위젯마다 진입과 이탈을 알립니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* enumFrontToBack(ExWidget* begin, ExWidget* end,
                                  const ExCallback& cb, ExCbInfo* cbinfo);
```

**Arguments**

- `begin` — 처음 방문할 위젯입니다. 유효한 포인터를 전달합니다.
- `end` — 이 위젯의 처리를 마치면 멈춥니다. 하위 트리 하나만 방문하려면 `begin`을 전달합니다. `nullptr`이면 루트까지 올라갑니다.
- `cb` — 현재 위젯과 이벤트 정보를 받는 콜백입니다.
- `cbinfo` — 순회 중 재사용할 정보입니다. `nullptr`이면 임시 객체를 만듭니다.

**Library**

`libex2`

**Description**

맨 앞 자식부터 시작해 바로 뒤 형제 쪽으로 이동합니다. 겹친 위젯을 앞쪽부터 검색할 때 사용합니다. 부모 진입은 자식보다 먼저, 이탈은 자식보다 나중입니다. `enumBackToFront()`와 같은 진입·이탈 코드와 중단 규칙을 사용합니다.

**Returns**

중단한 위젯 또는 순회를 마친 위젯(보통 `end`)입니다. 검색 성공 여부를 별도로 기록해주세요.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::enumBackToFront`](ExWidget.md#enumbacktofront) · [`ExWidget::next`](ExWidget.md#next) · [`ExWidget::last`](ExWidget.md#last) · [예제](#examples)

## layout

부모 기준 영역을 적용하고 배치 콜백을 호출합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 layout(ExRect& ar);
```

**Arguments**

- `ar` — 적용할 위치와 크기입니다. 변경 가능한 `ExRect` 변수를 전달합니다.

**Library**

`libex2`

**Description**

숨김 상태에서도 먼저 영역을 복사하고 `Ex_CbLayout`을 동기 호출합니다. `ExCbInfo::data`는 이 호출 동안의 `ar` 주소입니다. 자식은 부모의 로컬 원점 기준으로 배치합니다. 콜백이 끝나면 `Ex_Exposed`를 설정하고 영역 재계산을 요청합니다.

`ExCbInfo::subtype`은 `Ex_LayoutInit`입니다. `Ex_LayoutDone`은 정의만 되어 있습니다. 각 자식의 `layout()`은 리스너에서 직접 호출합니다. `ExWindow`의 크기를 직접 바꿀 때는 캔버스의 `resize()`도 처리해주세요. `layout()`은 캔버스의 크기를 바꾸지 않습니다.

**Returns**

현재 구현은 `0`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::damage`](ExWidget.md#damage) · [`ExWidget::setArea`](ExWidget.md#setarea) · [예제](#examples)

## setArea

부모 기준의 위치와 크기를 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

void setArea(const ExRect& area);
```

**Arguments**

- `area` — 새 부모 기준의 위치와 크기입니다.

**Library**

`libex2`

**Description**

공개 멤버 `area`를 복사해 바꾸고 영역 재계산을 요청합니다. `area`를 직접 수정하면 이 요청을 건너뜁니다. `Ex_CbLayout` 호출이 필요하면 `layout()`을 사용해주세요.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::setPos`](ExWidget.md#setpos) · [`ExWidget::setSize`](ExWidget.md#setsize) · [예제](#examples)

## setPos

부모 기준의 왼쪽 위 위치를 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

void setPos(const ExPoint& pos);
```

**Arguments**

- `pos` — 새 부모 기준의 왼쪽 위 위치입니다.

**Library**

`libex2`

**Description**

크기를 유지한 채 하위 트리를 함께 옮깁니다. `Ex_CbLayout`을 호출하지 않습니다. 새 위치는 `getRect()`에서 즉시 읽을 수 있습니다. `calcRect()`와 입력 판정은 다음 렌더링에서 갱신됩니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::setArea`](ExWidget.md#setarea) · [`ExWidget::calcRect`](ExWidget.md#calcrect) · [예제](#examples)

## setSize

너비와 높이를 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

void setSize(const ExSize& size);
```

**Arguments**

- `size` — 새 너비와 높이입니다.

**Library**

`libex2`

**Description**

왼쪽 위 위치는 그대로 두고 영역 재계산을 요청합니다. `Ex_CbLayout`을 호출하지 않으므로 자식의 배치와 부분 불투명 영역은 필요에 따라 직접 조정해주세요.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::setArea`](ExWidget.md#setarea) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::setOpaqueRegion`](ExWidget.md#setopaqueregion) · [예제](#examples)

## getBox

위젯의 위치와 크기를 왼쪽·위쪽과 오른쪽·아래쪽 경계로 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExBox& getBox(ExBox& bx) const;

ExBox getBox() const;
```

**Arguments**

- `bx` — 결과를 써 넣을 사각형입니다. 인자를 생략하면 값을 직접 반환합니다.

**Library**

`libex2`

**Description**

`getRect()`와 같은 방식으로 현재 위치를 계산하고 `(l, t, r, b)`로 변환합니다. 오른쪽과 아래쪽 경계는 포함하지 않습니다. `getBox()`는 위치를 바꾼 직후에도 새 좌표를 반환합니다.

`ExWindow` 안의 부모 패널이 `(10, 20)`에 있고 패널 안에 `(3, 4)`부터 시작하는 80×30 버튼이 있으면 `getRect()`는 `(13, 24, 80, 30)`, `getBox()`는 `(13, 24, 93, 54)`를 반환합니다. 버튼의 위치는 한 번만 더합니다. [위젯 트리 실습](../../../extk.api/intro/appdemo2-04.md)에서 부모 위치를 바꿔 두 결과를 비교하면 됩니다.

**Returns**

출력 인자를 주면 그 객체의 참조, 생략하면 `ExBox` 값입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExWidget::calcBox`](ExWidget.md#calcbox) · [예제](#examples)

## getRect

위젯의 위치와 크기를 왼쪽 위 위치와 폭·높이로 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExRect& getRect(ExRect& rc) const;

ExRect getRect() const;
```

**Arguments**

- `rc` — 결과를 써 넣을 사각형입니다. 인자를 생략하면 값을 직접 반환합니다.

**Library**

`libex2`

**Description**

자신의 위치에 부모부터 독립 윈도우 경계 직전까지 각 조상의 위치를 한 번씩 더합니다. 독립 `ExWindow` 자체를 조회하면 상위 패널의 위치를 더하지 않고 자신의 위치를 사용합니다. 예를 들어 부모가 (10, 20), 자식이 (3, 4)에 있으면 자식 원점은 (13, 24)입니다. 가려진 부분을 제외하거나 물리 화면으로 회전하지 않습니다.

호출할 때마다 현재 `area`로 계산하므로 부모 밖으로 나간 부분도 포함합니다. 그리기 콜백에서는 렌더러가 원점을 계산해 둔 `calcRect()`를 사용할 수 있습니다.

**Returns**

출력 인자를 주면 그 객체의 참조, 생략하면 `ExRect` 값입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getBox`](ExWidget.md#getbox) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExWidget::calcRect`](ExWidget.md#calcrect) · [예제](#examples)

## calcRect

그리기용 위치와 크기를 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExRect& calcRect(ExRect& rc) const noexcept;

ExRect calcRect() const noexcept;
```

**Arguments**

- `rc` — 결과를 저장할 사각형입니다.

**Library**

`libex2`

**Description**

`ExWgtRes`에서 상속합니다. `drawFunc`가 받는 `const ExWgtRes*`에서도 호출할 수 있습니다. 마지막 렌더링에서 계산한 윈도우 기준 원점과 현재 `area.w`, `area.h`를 사용합니다. 부모 밖으로 나간 부분도 포함합니다. 생성하거나 이동한 직후의 위치는 `getRect()`로 확인해주세요.

**Returns**

인자를 주면 `rc`의 참조를, 생략하면 `ExRect` 값을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::calcBox`](ExWidget.md#calcbox) · [`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::damage`](ExWidget.md#damage) · [예제](#examples)

## calcBox

그리기용 사각형의 네 경계를 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExBox& calcBox(ExBox& bx) const noexcept;

ExBox calcBox() const noexcept;
```

**Arguments**

- `bx` — 결과를 저장할 사각형입니다.

**Library**

`libex2`

**Description**

`ExWgtRes`에서 상속합니다. `calcRect()`와 같은 원점과 크기로 `(l, t, r, b)`를 만듭니다. 오른쪽과 아래쪽 경계는 포함하지 않습니다. `Ex_HasOwnGC`인 위젯 아래에서도 윈도우 기준 좌표를 사용합니다.

**Returns**

인자를 주면 `bx`의 참조를, 생략하면 `ExBox` 값을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::calcRect`](ExWidget.md#calcrect) · [`ExWidget::getBox`](ExWidget.md#getbox) · [`ExWidget::damage`](ExWidget.md#damage) · [예제](#examples)

## dumpImage

위젯과 표시 중인 자식을 임시 캔버스에 그립니다.

**Synopsis**

```cpp
#include <extk2.h>

void dumpImage(ExCanvas* canvas);
```

**Arguments**

- `canvas` — 호출자가 준비한 쓰기 가능한 캔버스입니다.

**Library**

`libex2`

**Description**

배치를 마치고 표시 중인 위젯에서 호출합니다. `drawFunc`가 있고 표시 영역이 비어 있지 않으면 콜백에 캔버스와 표시 영역을 전달합니다. 표시 중인 자식도 같은 캔버스에 그립니다.

`dumpImage()`는 `ExRender`를 거치지 않고 지정한 캔버스에서 위젯과 보이는 자식의 `ExDrawFunc`를 직접 호출합니다. 각 콜백은 [gc()](ExCanvas.md#gc)로 그 캔버스의 컨텍스트를 빌립니다. 호출자는 그린 `fbo`를 PNG로 저장하거나 다른 이미지 작업에 사용할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux, Windows. `exWatchDisp`.

**See also**

[`ExDrawFunc`](ExCallback.md#exdrawfunc) · [`damage`](#damage) · [예제](#examples)

## damage

위젯 전체 또는 지정한 영역의 다시 그리기를 요청합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 damage();

uint32 damage(const ExBox& clip);
```

**Arguments**

- `clip` — 윈도우 좌표로 지정한 갱신 사각형입니다. 위젯 내부의 상대 좌표는 먼저 변환해주세요.

**Library**

`libex2`

**Description**

인자 없는 호출은 위젯의 가시 영역을, `clip`을 넘긴 호출은 지정 영역을 갱신 목록에 추가합니다. 위젯과 조상이 모두 표시될 때 경로상의 캔버스마다 갱신 영역을 따로 관리합니다. 여러 사각형이 대기 중이면 이미 포함된 사각형의 중복 병합을 생략합니다. 실제 그리기는 렌더링 단계에서 합니다.

메뉴에서 강조 표시만 옮기면 이전 행과 새 행을 각각 갱신합니다. 한 패널의 글자 크기를 한꺼번에 바꿀 때는 자식 위젯을 변경하기 전에 `panel.damage(panel.getBox())`로 패널 범위를 먼저 등록합니다. 뒤이어 그 안에 들어오는 갱신 요청이 [ExRegion](ExRegion.md#exregion)을 잘게 나누지 않으므로 영역을 합치는 비용과 저장 공간을 줄일 수 있습니다. [복잡한 화면에서 갱신 영역을 묶는 기준](../../../devnote/06_ExRender_Performance_Code_Recommendations.md#321-복잡한-화면에서-갱신-영역을-묶는-기준)에서 두 경우를 비교합니다.

[Draw 콜백](ExCallback.md#exdrawfunc) 안에서는 어떤 위젯에도 `damage()`를 호출하면 안 됩니다. 위젯 상태 변경과 갱신 요청은 입력 처리기나 타이머에서 합니다.

첫 렌더링에서는 새 위젯을 그리므로 생성 직후에는 호출할 필요가 없습니다. 유효하지 않은 `clip`은 무시합니다. 갱신 영역이 겹치면 뒤쪽 위젯도 필요에 따라 다시 그립니다.

작업 스레드에서 직접 갱신할 때는 위젯과 `exWatchDisp`의 수명을 먼저 보장해주세요. `exWatchDisp->enter()`가 성공한 뒤 `damage()`를 호출하고 `leave()`로 잠금을 풉니다. 대기 중인 GUI 루프를 즉시 깨우려면 이어서 `wakeup()`을 호출해주세요.

**Returns**

인자가 없으면 자체 표시 플래그가 꺼진 경우 `uint32(-1)`, 이미 `Ex_Damaged` 또는 `Ex_Exposed`이거나 가시 영역이 비었으면 `1`, 그 외에는 `0`입니다. 영역을 지정한 호출은 항상 `0`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getBox`](ExWidget.md#getbox) · [`ExWindow::render`](ExWindow.md#render) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWidget::calcBox`](ExWidget.md#calcbox) · [예제](#examples)

## isOpaque

**Synopsis**

```cpp
#include <extk2.h>

bool isOpaque() const noexcept;
```

**Library**

`libex2`

**Description**

`ExWgtRes`의 이 함수는 위젯이 어떤 부분이라도 불투명하다고 선언했는지 확인합니다. `setOpaque(false)`로 전체 불투명 표시를 꺼도 [`setOpaqueRegion()`](#setopaqueregion)으로 지정한 영역은 남습니다. 위젯 전체를 불투명하다고 선언했는지만 확인하려면 `getFlags(Ex_Opaque)`를 사용합니다.

**Returns**

`Ex_Opaque`가 켜져 있거나 불투명 영역이 비어 있지 않으면 `true`, 그 밖에는 `false`입니다.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[`setOpaque`](#setopaque) · [`getFlags`](#getflags) · [`ExRender::render`](ExRender.md#render) · [예제](#examples)

## setOpaque

위젯 전체가 불투명하게 그려지는지 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setOpaque(bool set);
```

**Arguments**

- `set` — `true`이면 전체 영역을 우선합니다. `false`이면 기존 부분 불투명 영역이 다시 적용됩니다.

**Library**

`libex2`

**Description**

그리기 함수가 있는 위젯에 `true`를 지정하면 렌더러는 이 위젯이 가린 부분을 뒤쪽 위젯의 그리기 영역에서 제외합니다. 실제 픽셀의 알파 값은 바꾸지 않습니다. 선언한 영역을 전부 채우지 않으면 이전 화면이 남을 수 있습니다. `drawFunc`가 비어 있으면 가림 계산에 사용하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::setOpaqueRegion`](ExWidget.md#setopaqueregion) · [`ExWidget::setFlags`](ExWidget.md#setflags) · [`ExWidget::damage`](ExWidget.md#damage) · [예제](#examples)

## setOpaqueRegion

항상 불투명하게 채우는 부분을 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setOpaqueRegion(const ExRegion& op);
```

**Arguments**

- `op` — 위젯의 왼쪽 위를 원점으로 한 영역입니다. 빈 `ExRegion`을 전달하면 부분 지정을 해제합니다.

**Library**

`libex2`

**Description**

영역을 복사해 저장합니다. 렌더러는 이 영역을 윈도우 좌표로 변환하고 위젯의 유효 영역으로 잘라 뒤쪽 위젯을 그릴 때 제외합니다. 둥근 모서리가 있는 패널이라면 가운데 띠만 지정할 수 있습니다. 크기를 바꿔도 저장한 영역은 그대로이므로 다시 계산해주세요. `setOpaque(true)`가 우선합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::setOpaque`](ExWidget.md#setopaque) · [`ExWidget::setSize`](ExWidget.md#setsize) · [`ExWidget::layout`](ExWidget.md#layout) · [예제](#examples)

## setFlags

선택한 위젯 플래그의 값만 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 setFlags(uint32 masks, uint32 value = Ex_BitTrue) noexcept;
```

**Arguments**

- `masks` — 교체할 비트를 지정합니다.
- `value` — `masks` 위치에 쓸 값입니다. 생략하면 선택한 비트를 켜고 0이면 끕니다.

**Library**

`libex2`

**Description**

마스크 밖의 비트는 유지합니다. 포커스를 이동하거나 다시 그리기를 요청하지 않습니다. 모양이 달라지면 `damage()`를 호출해주세요. 표시와 불투명 상태는 영역을 다시 계산하는 `setVisible()`과 `setOpaque()`로 바꿉니다. `ExButton`의 입력 허용 여부는 `setEnabled()`로 지정합니다.

| 플래그 | 동작 |
| --- | --- |
| `Ex_Selectable` | 포인터와 버튼 입력의 대상이 됩니다. |
| `Ex_AutoHighlight` | 포인터 입력을 받고 진입·이탈과 누름·해제 시 다시 그리기를 요청합니다. |
| `Ex_FocusRender` | 포커스가 바뀔 때 다시 그리기를 요청합니다. |
| `Ex_Blocked` | 자신과 하위 위젯의 포인터 선택을 차단합니다. |
| `Ex_Ghost`, `Ex_Set`, `Ex_Toggle` | 기본 위젯은 값만 저장합니다. 표시와 동작은 그리기 함수와 콜백에서 정합니다. |

**Returns**

변경 후의 전체 플래그 값입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::setVisible`](ExWidget.md#setvisible) · [`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExWidget::getFlags`](ExWidget.md#getflags) · [`ExWidget::setOpaque`](ExWidget.md#setopaque) · [`ExWidget::damage`](ExWidget.md#damage) · [예제](#examples)

## getFlags

지정한 상태 비트를 읽습니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 getFlags(uint32 masks) const noexcept;
```

**Arguments**

- `masks` — 읽을 플래그를 `|`로 묶은 마스크입니다.

**Library**

`libex2`

**Description**

`ExWgtRes`에서 상속하므로 그리기 콜백에서도 사용할 수 있습니다. `getFlags(mask) != 0U`는 하나 이상, `getFlags(mask) == mask`는 지정한 비트가 모두 켜진 경우입니다.

포인터가 들어온 상태는 `Ex_PtrEntered`, 누른 상태는 `Ex_ButPressed`, 포커스 경로에 있는 상태는 `Ex_Focused`, 파괴된 상태는 `Ex_Destroyed`로 확인합니다. 이 비트는 라이브러리가 관리합니다.

**Returns**

전체 플래그와 `masks`의 비트 AND 결과입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::setFlags`](ExWidget.md#setflags) · [`ExWidget::isFlagVisible`](ExWidget.md#isflagvisible) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## setSelect

기본 입력 판정 영역의 네 방향 여백을 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setSelect(const ExBox& box) noexcept;
```

**Arguments**

- `box` — 왼쪽, 위, 오른쪽, 아래 여백입니다. 각 값은 픽셀 단위입니다.

**Library**

`libex2`

**Description**

[appdemo2의 위젯 페이지](../../../../appdemo2/src/view/wgtpages.cpp)에서 작은 버튼 밖이면서 점선 안인 곳을 누르고 놓으면 터치 횟수가 늘어납니다. `hit_target.setSelect(ExBox(22, 10, 22, 10))`을 적용한 [28×22픽셀 버튼의 입력 영역](../../../extk.api/intro/img/appdemo2-05-02-hit-area.svg)은 72×42픽셀입니다.

`setSelect(ExBox(l, t, r, b))`는 네 여백을 한 번에 교체합니다. 기본 [위치 판정](#isextentcontainpoint)은 부모 경계에 맞춰 잘린 `extent`가 비어 있지 않을 때 왼쪽과 위쪽에서 `l`, `t`를 빼고 오른쪽과 아래쪽에 `r`, `b`를 더합니다. 오른쪽과 아래쪽 경계는 포함하지 않습니다. `setSelect(ExBox(0))`으로 네 여백을 모두 없앱니다. 인자 없는 [`ExBox()`](ExBox.md#exbox)는 값을 초기화하지 않습니다.

새 여백은 다음 위치 판정부터 적용됩니다. 위젯의 배치와 그리기 영역, `Ex_Selectable` 플래그는 그대로이며 다시 그리기를 요청하지 않습니다. [getSelectable()](#getselectable)은 `Ex_Selectable` 또는 `Ex_AutoHighlight`가 설정된 위젯을 앞쪽 자식부터 검사합니다. 여백이 이웃 버튼까지 덮으면 앞쪽 버튼이 입력을 받을 수 있습니다.

| 용도 | 여백과 그리기 처리 |
| --- | --- |
| [extkbldr 메뉴 막대](../../../../extkbldr/src/editwin.cpp) | 메뉴를 열 때 아래 여백만 윈도우 끝까지 늘리고 닫을 때 0으로 되돌립니다. 펼친 목록은 별도 위젯이 그립니다. |
| [appdemo의 Setup](../../../../appdemo/src/view/wgtsetup.cpp) | 열거나 옮기거나 윈도우 크기를 바꿀 때 네 변에서 윈도우 가장자리까지의 거리를 다시 계산합니다. 포인터 위치에 입력을 받을 자식이 없으면 Setup이 뒤쪽 위젯으로 가는 입력을 막습니다. |
| [ExComboBox의 팝업](ExComboBox.md#open) | 리스트뷰 크기로 그리고 바깥 클릭을 받도록 여백을 넓힙니다. 여백을 더한 뒤에는 부모 경계로 자동으로 잘리지 않으므로 [팝업 구현](../../../../libex2/exux/exbasic.cpp)에서 보이는 화면 안인지도 검사합니다. |

[메뉴 막대 예제](#메뉴가-열려-있는-동안만-아래쪽-입력-범위-넓히기)처럼 바깥 클릭을 받아야 할 때는 입력 여백만 넓히면 됩니다. [대화상자 배경](../../../../libex2/exux/exdialog.cpp)처럼 화면 전체를 어둡게 그릴 때는 그 범위를 덮는 위젯이 필요합니다.

첫 렌더링 전에는 `extent`가 비어 있고, 이동이나 크기 변경 직후에는 이전 값이 남아 있을 수 있습니다. 다음 프레임 전에 입력을 처리해야 하면 [isSelectable()](#isselectable)에서 현재 배치와 조상의 표시 범위를 확인합니다. 재정의한 함수에서 기본 여백을 적용할 때는 `isSelectContainPoint(pt)`를 호출합니다.

이름이 같은 [ExListView::setSelect(int32)](ExListView.md#setselect)는 인자로 받은 인덱스의 행을 선택합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::isSelectable`](ExWidget.md#isselectable) · [`ExWidget::getPointOwner`](ExWidget.md#getpointowner) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [예제](#examples)

## isExtentContainPoint

**Synopsis**

```cpp
#include <extk2.h>

bool isExtentContainPoint(const ExPoint& pt) const noexcept;
bool isSelectContainPoint(const ExPoint& pt) const noexcept;
```

**Arguments**

- `pt` — 윈도우 좌표로 나타낸 점입니다.

**Library**

`libex2`

**Description**

`isExtentContainPoint()`는 렌더러가 계산한 `extent` 안에 점이 있는지 검사합니다. `isSelectContainPoint()`는 이 경계에 [`setSelect()`](#setselect)로 지정한 네 변의 여백을 적용합니다. 기본 [`isSelectable()`](#isselectable)은 두 번째 함수를 호출합니다.

두 함수는 앞쪽 위젯의 가림이나 입력 차단 플래그를 검사하지 않습니다. 이동 직후에는 다음 [렌더링](ExWindow.md#render)까지 이전 경계가 남을 수 있습니다. 트리에서 실제 입력 대상을 찾으려면 [`getSelectable()`](#getselectable)을 사용합니다.

**Returns**

지정한 범위에 점이 있으면 `true`입니다. `extent`가 비어 있으면 두 함수 모두 `false`입니다.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[`setSelect`](#setselect) · [`getPointOwner`](#getpointowner) · [`getSelectable`](#getselectable) · [예제](#examples)

## isSelectable

한 위젯의 입력 판정 영역에 점이 있는지 검사합니다.

**Synopsis**

```cpp
#include <extk2.h>

virtual bool isSelectable(const ExPoint& pt);
```

**Arguments**

- `pt` — `ExWindow`의 논리 좌표로 나타낸 점입니다.

**Library**

`libex2`

**Description**

기본 구현은 `isSelectContainPoint(pt)`를 호출합니다. 렌더러가 부모 영역에 맞춰 자른 `extent`에 `setSelect()`로 지정한 여백을 적용합니다. 첫 렌더링 전이나 `extent`가 비어 있을 때는 일치하지 않습니다. 파생 클래스는 모양에 맞춰 이 함수를 재정의할 수 있습니다.

**Returns**

판정 영역 안이면 `true`입니다. 입력 플래그는 검사하지 않습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getPointOwner`](ExWidget.md#getpointowner) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [`ExWidget::setSelect`](ExWidget.md#setselect) · [예제](#examples)

## getPointOwner

위치에 해당하는 맨 앞 위젯을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getPointOwner(const ExPoint& pt);
```

**Arguments**

- `pt` — `ExWindow`의 논리 좌표로 나타낸 점입니다.

**Library**

`libex2`

**Description**

현재 위젯에서 탐색을 시작하며 표시 플래그가 꺼진 하위 트리는 건너뜁니다. 맨 앞 자식부터 검사하고 마지막으로 자신을 검사합니다. `isSelectable(pt)`가 참이면 `Ex_Selectable`, `Ex_AutoHighlight`, `Ex_Blocked` 값과 관계없이 반환합니다. 입력 대상을 고를 때는 `getSelectable()`을 사용해주세요.

**Returns**

처음 일치한 위젯입니다. 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::getSelectable`](ExWidget.md#getselectable) · [`ExWidget::isSelectable`](ExWidget.md#isselectable) · [`ExWidget::setSelect`](ExWidget.md#setselect) · [예제](#examples)

## getSelectable

포인터 위치에서 가장 앞에 있는 입력 대상을 찾습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getSelectable(const ExPoint& pt);
```

**Arguments**

- `pt` — `ExWindow`의 논리 좌표계로 변환한 입력 위치입니다.

**Library**

`libex2`

**Description**

표시된 하위 트리를 앞에서 뒤로 조사합니다. `Ex_Selectable`이나 `Ex_AutoHighlight`가 설정되고 위치 조건을 만족한 첫 위젯을 검사합니다. 이 위젯에서 탐색 시작점까지 `Ex_Blocked`가 있으면 그 뒤의 후보로 넘어가지 않습니다.

기본 위치 판정은 렌더링에서 계산한 영역과 `setSelect()` 여백을 사용합니다. 생성하거나 이동한 후에는 화면을 갱신하고 검사해주세요.

**Returns**

선택 가능한 위젯을 반환합니다. 후보가 없거나 앞의 후보가 차단됐으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExScreenTransform::toLogical`](ExScreenTransform.md#tological) · [`ExWidget::getPointOwner`](ExWidget.md#getpointowner) · [`ExWidget::setSelect`](ExWidget.md#setselect) · [`ExWidget::isSelectable`](ExWidget.md#isselectable) · [예제](#examples)

## realize

표시 가능한 위젯에 실체화 완료를 알립니다.

**Synopsis**

```cpp
#include <extk2.h>

virtual uint32 realize();
```

**Library**

`libex2`

**Description**

자신부터 하위 트리 끝까지 순회하며 표시되고 아직 `Ex_Realized`가 없는 위젯에 플래그를 설정한 뒤 `Ex_CbRealized`를 보냅니다. 콜백에서 순회 중인 트리의 구조를 변경하지 않습니다.

`realize()`와 `unrealize()`는 기존 코드와의 호환을 위해 남겨 둔 함수입니다. `Ex_Realized`를 설정하지 않아도 그리기와 입력이 동작합니다. 새 코드에서는 `setVisible()`로 표시 상태를 바꿔주세요.

**Returns**

자신이 이미 실체화돼 있으면 하위 순회를 생략하고 `1`, 순회하면 `0`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::unrealize`](ExWidget.md#unrealize) · [`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## unrealize

하위 위젯부터 실체화 상태를 해제합니다.

**Synopsis**

```cpp
#include <extk2.h>

virtual uint32 unrealize();
```

**Library**

`libex2`

**Description**

하위 트리의 끝에서 자신까지 역순으로 `Ex_Realized`를 지우고 각 위젯에 `Ex_CbUnrealized`를 보냅니다. 표시 여부는 다시 검사하지 않습니다. 콜백 중에 트리의 구조를 변경하지 않습니다.

호환용 함수입니다. 화면에서 숨기려면 `setVisible(false)`를 호출해주세요.

**Returns**

자신이 실체화되지 않은 상태이면 순회 없이 `1`, 순회하면 `0`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::realize`](ExWidget.md#realize) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## setVisible

위젯 자체의 표시 플래그를 바꾸고 화면 갱신을 요청합니다.

**Synopsis**

```cpp
#include <extk2.h>

virtual void setVisible(bool show);
```

**Arguments**

- `show` — `true`이면 `Ex_Visible`을 켜고 `false`이면 끕니다.

**Library**

`libex2`

**Description**

이미 같은 상태이면 아무 작업도 하지 않습니다. 숨기면 기존 표시 영역을 비우고 자신과 하위 위젯의 캡처, 포인터 진입, 누름과 자동 반복을 해제합니다. 이 범위에 포커스가 있으면 부모에게 넘깁니다. 부모가 없거나 포커스를 받을 수 없으면 `ExWindow`의 포커스를 해제합니다. 자식의 표시 플래그는 그대로 유지합니다. 부모가 숨겨져 있으면 자신을 표시해도 `isVisible()`은 `false`입니다. 자식 대화상자까지 취소하려면 부모를 숨기기 전에 대화상자를 직접 닫습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExWidget::isFlagVisible`](ExWidget.md#isflagvisible) · [`ExDialog::setVisible`](ExDialog.md#setvisible) · [예제](#examples)

## isVisible

조상 위젯의 표시 상태를 포함해 현재 위젯의 가시성을 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isVisible() const;
```

**Library**

`libex2`

**Description**

이 위젯에서 시작해 `isClassDisjoint()`가 `true`를 반환하는 `ExWindow`까지 `Ex_Visible`을 검사합니다. 실제 화면에 그려진 픽셀, 다른 위젯과의 겹침, 입력 차단 여부는 검사하지 않습니다.

**Returns**

`ExWindow`까지의 모든 위젯에 표시 플래그가 켜져 있으면 `true`입니다. 중간에 숨겨진 위젯이 있거나 `ExWindow`에 연결되지 않았으면 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::isFlagVisible`](ExWidget.md#isflagvisible) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [`ExFocusScope::available`](ExFocusScope.md#available) · [예제](#examples)

## isFlagVisible

위젯 자체의 표시 플래그를 조회합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isFlagVisible() const noexcept;
```

**Library**

`libex2`

**Description**

자신의 `Ex_Visible` 비트만 읽습니다. 부모가 숨겨졌거나 위젯이 `ExWindow`에서 분리된 상태에서도 이 플래그가 켜져 있을 수 있습니다.

**Returns**

`Ex_Visible`이 켜져 있으면 `true`, 꺼져 있으면 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## destroy

위젯과 하위 위젯을 트리에서 분리하고 파괴를 통지합니다.

**Synopsis**

```cpp
#include <extk2.h>

virtual uint32 destroy();
using Reclaimer = void (*)(void*, ExWidget*) noexcept;
[[nodiscard]] bool setReclaimer(void* owner, Reclaimer fn) noexcept;
```

**Arguments**

- `owner` — `setReclaimer()`로 등록할 회수 함수의 첫 번째 인자입니다. 소유자가 직접 수명을 관리합니다.
- `fn` — [`ExApp::collect()`](ExApp.md#collect)가 소유자와 위젯의 포인터를 넘겨 호출할 `noexcept` 함수입니다. `nullptr`이면 등록을 취소합니다.

**Library**

`libex2`

**Description**

`ExWindow`와의 연결을 끊기 전에 자신과 하위 위젯의 입력 상태를 정리합니다. 포커스는 부모에게 넘기고, 부모가 차단되어 있으면 해제합니다. `detachParent()`로 먼저 분리한 경우에도 이전 `ExWindow`에 입력 참조가 남지 않습니다. 같은 부모 안에서 `toFront()`와 `toBack()`으로 표시 순서만 변경하면 포커스와 진행 중인 입력을 유지합니다.

자식부터 `Ex_Destroyed`를 설정하고 수명 토큰을 무효화한 뒤 부모에서 분리합니다. 트리 분리가 끝나면 각 위젯의 [`onWidgetDestroyed()`](#onwidgetdestroyed)를 먼저 실행하고 `Ex_CbDestroyed` 리스너를 호출한 뒤 관리되는 연결을 해제합니다. 리스너가 `Ex_Break`를 반환해도 대화상자의 필수 종료 처리는 이미 실행된 상태입니다. `Ex_FreeMemory`가 켜진 객체는 나중에 `ExApp::collect()`에서 삭제하므로 직접 해제하지 않습니다.

`Ex_CbDestroyed`에서는 모든 대상의 `getParent()`가 `nullptr`입니다. `ExWindow` 자체의 `getWindow()`는 여전히 자신을 반환합니다. 위젯을 참조하는 외부 포인터를 정리하고 직접 관리하는 타이머를 중지해주세요.

하위 트리 파괴와 수거에는 독립된 침입형 큐를 사용합니다.
소유자가 관리하는 위젯은 파괴 전에 `setReclaimer(owner, fn)`을 호출합니다.
`Ex_FreeMemory`가 설정되었거나 이미 파괴·수거 목록에 들어간 위젯은 등록에 실패합니다.
`fn`에 `nullptr`을 전달하면 등록을 취소합니다.
파괴 후 [ExApp::collect()](ExApp.md#collect)가 등록을 해제한 뒤
`fn(owner, widget)`을 한 번 호출합니다.
이때까지 소유자와 위젯의 수명을 유지해주세요.
저장소를 재사용하기 전에 외부 리스너와 타이머를 해제합니다.
회수 함수에서 소유 자원을 정리하고 다음 등록을 준비합니다.

**Returns**

기본 구현은 파괴 처리를 마치면 `0`, 이미 `Ex_Destroyed`가 설정되어 있으면 `1`을 반환합니다.
`setReclaimer()`는 성공하면 `true`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::create`](ExWidget.md#create) · [`ExWidget::detachParent`](ExWidget.md#detachparent) · [예제](#examples)

## onWidgetDestroyed

**Synopsis**

```cpp
#include <extk2.h>

protected:
    virtual void onWidgetDestroyed();
```

**Library**

`libex2`

**Description**

`destroy()`가 하위 트리 전체를 분리하고 수명 토큰을 무효화한 뒤 각 위젯에서 이 함수를 호출합니다. 그 위젯의 `Ex_CbDestroyed` 리스너는 이 함수가 끝난 뒤 실행됩니다. 리스너가 `Ex_Break`를 반환해도 반드시 실행해야 하는 종료 처리는 파생 클래스에서 이 함수를 재정의해 구현합니다.

기본 구현은 아무 작업도 하지 않습니다. 중간 기반 클래스에서 이미 재정의했다면 그 클래스의 정리 절차도 유지해주세요. 예를 들어 [`ExDialog`](../../../../libex2/exux/exdialog.cpp)는 이 단계에서 활성 세션을 취소합니다. 소멸자만 호출하면 이 경로를 거치지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

파생 클래스용 보호 가상 함수입니다. GUI 스레드에서 실행합니다.

**See also**

[`destroy`](#destroy) · [`lifetime`](#lifetime) · [`ExApp::collect`](ExApp.md#collect) · [예제](#examples)

## lifetime

위젯의 현재 수명을 관찰하는 토큰을 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWeakLife lifetime() const;
```

**Library**

`libex2`

**Description**

GUI 스레드에서 초기화된 위젯에 호출합니다. 위젯 자신이나 상위 위젯의 `destroy()`가 위젯을 파괴 대상으로 표시하면 `Ex_CbDestroyed` 통지 전에 토큰이 만료됩니다. C++ 소멸 시에도 만료됩니다. 같은 주소에서 위젯을 다시 초기화해도 예전 토큰이 유효해지지 않습니다.

**Returns**

현재 수명을 가리키는 `ExWeakLife` 값입니다. 초기화 전이거나 `Ex_Destroyed` 상태이면 이미 만료된 빈 토큰입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWeakLife::expired`](ExWeakLife.md#expired) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExPostMessage`](Global.md#expostmessage) · [예제](#examples)

## link

수신자의 수명에 맞춰 자동으로 해제되는 이벤트 리스너를 등록합니다.

**Synopsis**

```cpp
#include <extk2.h>

template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32(A::*method)(W*, C*), uint32 type, uint8 prio = 5U);

template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32(A::*method)(W*, C*), uint32 type, uint8 prio = 5U);
```

**Arguments**

- `receiver` — 멤버 함수를 실행할 수신 객체입니다. 소유권은 호출자에게 있습니다. 토큰을 생략하면 `receiver->lifetime()`을 사용합니다.
- `method` — 송신 위젯 `W*`와 이벤트 정보 `C*`를 받는 수신자의 멤버 함수입니다. `W`와 `C`에는 각각 `ExWidget`, `ExCbInfo` 또는 실제 인자에 맞는 파생 형식을 씁니다.
- `type` — 등록할 이벤트 종류입니다. `invokeListener()`의 `type`과 같은 리스너만 실행됩니다.
- `prio` — 호출 우선순위입니다. `uint8` 범위에서 작은 값이 먼저 실행되며 기본값은 `5U`입니다.
- `life` — 수신자가 유효한 기간을 나타내는 토큰입니다. 일반 객체는 그 객체가 소유한 `ExLife`의 `weak()` 결과를 전달합니다.

**Library**

`libex2`

**Description**

GUI 스레드에서 호출합니다. 수신자의 토큰이 만료되거나 송신 위젯이 파괴되면 등록이 해제됩니다. 명시적 토큰은 수신 객체보다 오래 유효해지지 않도록 관리합니다. 핸들을 버려도 리스너는 남습니다. 같은 우선순위에서는 최근 등록이 먼저 실행됩니다. 같은 목록을 순회하는 동안 추가한 항목은 가장 바깥쪽 호출이 끝난 뒤부터 실행됩니다.

복사한 핸들은 같은 등록을 가리킵니다. 어느 한 핸들에서 `unlink()`가 성공하면 모든 복사본의 `linked()`가 `false`입니다.

**Returns**

등록한 리스너를 가리키는 `ExLink`입니다. 송신 위젯이 `Ex_Destroyed` 상태이거나 `receiver` 또는 `method`가 널이거나 토큰이 만료되었으면 빈 핸들입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [`ExLink::linked`](ExLink.md#linked) · [예제](#examples)

## addListener

지정한 이벤트에 함수 또는 멤버 함수를 리스너로 등록합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool addListener(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddListenerCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint32 type, uint8 prio = 5U) noexcept;
bool addListener(ExCallback&&, uint32 type, uint8 prio = 5U) = delete;
void addListener(uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, const uint32 type, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addListener(uint32(*f)(A*, W*, C*), A* d, const uint32 type, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addListener(A* d, uint32(A::*f)(W*, C*), const uint32 type, const uint8 prio = 5U);
```

**Arguments**

- `cb` — 소유자가 준비한 [ExCallback](ExCallback.md#excallback) 객체입니다.
- `pool` — 복사본을 보관하는 [고정 풀](ExCallback.md#excallbackpool)입니다. 모든 핸들의 사용과 진행 중인 호출이 끝날 때까지 유지합니다.
- `src` — 호출 대상을 복사할 원본 콜백입니다. 수신자나 캡처가 참조하는 객체의 수명은 연장되지 않습니다.
- `f` — 유효한 함수 포인터 또는 멤버 함수 포인터입니다. 송신 위젯과 이벤트 정보는 각각 `ExWidget`, `ExCbInfo` 또는 실제 인자에 맞는 파생 형식의 포인터로 받습니다.
- `d` — 일반 함수의 첫 번째 인자 또는 멤버 함수를 실행할 객체입니다. 리스너가 사용하는 동안 호출자가 수명을 유지합니다.
- `type` — 등록할 이벤트 종류입니다. `invokeListener()`의 `type`과 같은 리스너만 실행됩니다.
- `prio` — 호출 우선순위입니다. `uint8` 범위에서 작은 값이 먼저 실행되며 기본값은 `5U`입니다.

**Library**

`libex2`

**Description**

`cb`를 전달하면 목록이 객체를 직접 연결하므로 노드를 할당하지 않습니다. 함수와 수신자 또는 데이터 포인터를 따로 전달하는 오버로드는 등록할 때 노드를 할당합니다. 정확히 한 객체를 지정해 제거하려면 `cb.unbind()`를 호출합니다.

GUI 스레드에서 등록합니다. `d`의 소멸을 감지하지 않으므로 필요하면 객체를 파괴하기 전에 해제합니다. 동일한 종류와 우선순위로 여러 번 등록할 수 있으며 최근 등록이 먼저 실행됩니다. 같은 목록을 순회 중이면 가장 바깥쪽 호출이 끝날 때까지 새 리스너의 실행을 미룹니다. 위젯 자신의 파괴 통지처럼 수명 토큰이 만료된 뒤에도 받아야 하는 이벤트에 사용할 수 있습니다.

일반 함수 대신 캡처가 없는 람다도 전달할 수 있습니다. 기본 포인터 처리기는 `Ex_CbActivate`에 등록한 리스너로 진입·이탈, 이동, 누름·해제, 반복과 활성화를 전달합니다. 예를 들어 `Ex_CbButPress`를 받으려면 `Ex_CbActivate`로 등록하고 `cbinfo->type`이 `Ex_CbButPress`인지 검사합니다. 위젯에는 `Ex_Selectable` 또는 `Ex_AutoHighlight`가 필요합니다. 키 입력은 `ExWindow`의 필터나 핸들러에서 `ExFocusScope::dispatchKey()`로 전달할 수 있습니다.

**Returns**

`ExCallback&`를 받는 오버로드는 등록에 성공하면 `true`, 콜백이 비어 있거나 이미 등록되었거나 해제 대기 중이면 `false`를 반환합니다. 함수 포인터를 받는 등록 함수는 반환값이 없습니다. [`tryAddListenerCopy()`](ExCallback.md#excallbackpool)는 `pool`에 `src`의 호출 대상을 복사하고 등록 핸들을 반환합니다. 실패하면 빈 핸들을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [예제](#examples)

## removeListener

이벤트 종류와 우선순위가 일치하는 첫 번째 리스너를 제거합니다.

**Synopsis**

```cpp
#include <extk2.h>

void removeListener(const uint32 type, const uint8 prio = 5U);
```

**Arguments**

- `type` — 제거할 리스너에 등록한 이벤트 종류입니다.
- `prio` — 등록할 때 지정한 우선순위입니다. 생략하면 `5U`인 항목만 찾습니다.

**Library**

`libex2`

**Description**

GUI 스레드에서 호출합니다. `addListener()`와 `link()`로 등록한 항목을 함께 검색합니다. 조건이 같은 항목이 여러 개면 최근 등록한 하나만 제거합니다. 일치하는 항목이 없으면 아무 작업도 하지 않습니다. 순회 중에는 제거 표시를 하고 다음 호출부터 건너뜁니다. 특정 연결을 지정하려면 그 연결 핸들의 `unlink()`를 사용합니다.

함수와 데이터 포인터는 비교하지 않습니다. 다른 모듈의 등록과 구별할 우선순위를 정해주세요. 한 번만 실행할 리스너는 콜백에서 `Ex_Remove`를 반환하면 그 등록만 제거됩니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::addListener`](ExWidget.md#addlistener) · [`ExWidget::link`](ExWidget.md#link) · [`ExLink::unlink`](ExLink.md#unlink) · [예제](#examples)

## invokeListener

지정한 종류의 리스너를 우선순위에 따라 동기적으로 호출합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 invokeListener(const uint32 type);

uint32 invokeListener(const uint32 type, const ExCbInfo* cbinfo);
```

**Arguments**

- `type` — 호출할 리스너를 찾는 이벤트 종류입니다. `cbinfo->type`과 다를 수 있습니다.
- `cbinfo` — 호출 동안 유효한 이벤트 정보의 주소입니다. 그대로 전달하므로 콜백이 주소를 보관하지 않도록 합니다. 생략하면 `ExCbInfo(type)`을 임시로 만듭니다.

**Library**

`libex2`

**Description**

등록한 타입과 같은 `type` 인자로 [리스너 버킷](ExCallback.md#exlistenerlist)을 선택합니다. 예를 들어 `invokeListener(Ex_CbActivate, &info)`에서 `info.type`이 `Ex_CbButPress`여도 `Ex_CbActivate`에 등록한 리스너를 호출합니다.

GUI 스레드에서 실행하며 현재 위젯을 송신자로 전달합니다. 우선순위 값이 작은 순서로 호출하고 동순위에서는 최근 등록한 리스너를 먼저 호출합니다. `Ex_Continue`는 다음 리스너로 진행합니다. `Ex_Remove`는 현재 리스너를 제거한 뒤 계속 진행하고 `Ex_Break`는 순회를 끝냅니다. `Ex_End`는 두 동작을 함께 합니다. `Ex_Halt`는 순회를 중단하고 디스패치 담당 `ExWatch`가 있으면 종료 상태를 설정합니다.

앱 전용 이벤트에는 `Ex_CbUser` 이상의 고유한 값을 사용해주세요. 인자를 생략하면 자동으로 생성되는 `ExCbInfo`의 `exmsg`는 `nullptr`입니다. 앞선 리스너들의 반환 코드를 합산하지 않습니다.

**Returns**

실행한 리스너가 없으면 `Ex_Continue`입니다. 그 외에는 마지막으로 실행한 리스너의 반환 코드에 이벤트 루프의 종료 상태가 반영된 값입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [예제](#examples)

## Examples

![패널 좌표 (10, 20)에 자식의 상대 위치 (8, 8)을 더하면 ExWindow 안의 위치는 (18, 28)입니다.](img/ExWidget.svg)

패널 안에 입력 필드를 배치하고 부모가 숨겨진 동안 필드의 표시 설정을 바꿉니다. `layout()`에 넘기는 위치는 부모 기준이고 `getBox()`가 돌려주는 위치는 윈도우 기준입니다.

```cpp
#include <extk2.h>
#include <algorithm>
#include <cstdio>

ExBox placeChild(ExWidget& child, int32 width) {
    ExRect bounds(8, 8, std::max(0, width - 16), 32);
    child.layout(bounds);
    return child.getBox();
}

int main() {
    ExWindow window;
    window.init("form", 320, 200);
    ExWidget panel, field;
    const ExRect bounds(10, 20, 160, 60);
    panel.init(&window, "panel", &bounds);
    field.init(&panel, "field");
    const ExBox box = placeChild(field, bounds.w);
    std::printf("box=(%d, %d, %d, %d)\n", box.l, box.t, box.r, box.b);

    panel.setVisible(false);
    field.setVisible(false);
    field.setVisible(!field.isFlagVisible());
    std::printf("flag=%d visible=%d\n", field.isFlagVisible(), field.isVisible());
    panel.setVisible(true);
    std::printf("visible=%d\n", field.isVisible());
    window.destroy();
}
```

패널의 시작점 `(10, 20)`에 안쪽 여백 `(8, 8)`이 더해져 `box=(18, 28, 162, 60)`이 출력됩니다. 마지막 두 값은 오른쪽과 아래쪽 경계입니다.

패널을 숨기면 필드 자체를 표시하도록 설정해도 `flag=1 visible=0`입니다. 패널을 다시 표시하면 `visible=1`이 됩니다. 필드의 설정을 반전할 때는 `isFlagVisible()`을 사용합니다.

### 페이지 교체와 팝업 배치

`ExWindow`의 자식인 `popup`을 버튼 바로 아래에 표시합니다. `switchPage()`는 이전 페이지의 자식 연결을 유지합니다. 분리한 페이지는 호출자가 보관했다가 다시 붙이거나 파괴합니다.

```cpp
#include <extk2.h>

void switchPage(ExWidget& frame, ExWidget*& current, ExWidget& page) {
    if (current == &page) return;
    if (current) current->detachParent();
    frame.attachTail(&page);
    current = &page;
}

void showBelow(ExWidget& popup, const ExWidget& button) {
    const ExRect rc = button.getRect();
    popup.setPos(ExPoint(rc.x, rc.bottom()));
    popup.setVisible(true);
    popup.toFront();
}
```

### 하위 트리의 크기와 표시된 항목 검색

`countWidgets()`는 루트와 숨긴 위젯도 셉니다. `findVisible()`은 트리의 루트에서 시작해 숨긴 가지를 건너뜁니다. 일치하는 ID가 여러 개면 앞쪽 형제부터 방문해 처음 만난 항목을 반환합니다. `enumFrontToBack()`의 반환값과 검색 결과를 구분합니다.

```cpp
#include <extk2.h>

int32 countWidgets(ExWidget& root) {
    int32 count = 0;
    ExWidget* const end = root.last();
    for (ExWidget* w = &root; w; w = w->next()) {
        ++count;
        if (w == end) break;
    }
    return count;
}

struct Search {
    int32 id;
    ExWidget* match = nullptr;

    uint32 visit(ExWidget* w, ExCbInfo* info) {
        if (info->type != Ex_CbEnumEnter) return Ex_Continue;
        if (!w->isFlagVisible()) return Ex_Discard;
        if (w->id != id) return Ex_Continue;
        match = w;
        return Ex_Break;
    }
};

ExWidget* findVisible(ExWidget& root, int32 id) {
    Search search{id};
    ExWidget::enumFrontToBack(&root, &root, ExCallback(&search, &Search::visit), nullptr);
    return search.match;
}
```

### 세로 배치 리스너 등록과 해제

패널의 자식을 높이 40픽셀로 배치합니다. `installColumn()`을 한 번 호출하고 해제할 때는 `panel.removeListener(Ex_CbLayout, columnPriority)`를 호출해주세요. 우선순위 20은 이 리스너 전용으로 둡니다.

```cpp
#include <extk2.h>

constexpr uint8 columnPriority = 20U;

uint32 layoutColumn(void*, ExWidget* panel, ExCbInfo* info) {
    const auto* bounds = static_cast<const ExRect*>(info->data);
    int32 y = 0;
    for (auto* row = panel->getChildHead(); row; row = row->getBroNext()) {
        ExRect rc(0, y, bounds->w, 40);
        row->layout(rc);
        y += rc.h;
    }
    return Ex_Continue;
}

void installColumn(ExWidget& panel) {
    panel.addListener(layoutColumn, nullptr, Ex_CbLayout, columnPriority);
    ExRect bounds = panel.area;
    panel.layout(bounds);
}
```

### 터치 영역을 넓힌 버튼

`makeButton()`은 누른 동안 색이 바뀌는 버튼을 만듭니다. 그리기 함수가 전체를 채우므로 전체 영역을 불투명하게 지정합니다. 첫 렌더링 후에는 버튼 경계 밖 8픽셀까지 입력을 받습니다. 다른 위젯과 겹치면 앞쪽 후보를 먼저 검사합니다.

```cpp
#include <extk2.h>
#include <appgl.h>

void drawButton(void*, ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    const bool pressed = w->getFlags(Ex_ButPressed) != 0U;
    const auto color = pressed ? AppGl::Color(.9, .5, .1) : AppGl::Color(.4, .4, .4);
    gl.fill_rect_rgba(AppGl::Rect(w->calcRect()), color);
    gl.restoreDraw();
}

ExWidget* makeButton(ExWidget& parent, const ExRect& bounds) {
    auto* button = ExWidget::create(&parent, "counter", &bounds);
    button->drawFunc = ExDrawFunc(drawButton, static_cast<void*>(nullptr));
    button->setFlags(Ex_Selectable | Ex_AutoHighlight);
    button->setSelect(ExBox(8, 8, 8, 8));
    button->setOpaque(true);
    return button;
}
```

### 메뉴가 열려 있는 동안만 아래쪽 입력 범위 넓히기

윈도우의 맨 위에서 가로 전체를 차지하는 메뉴 막대에 `Ex_Selectable`을 설정하고 첫 렌더링을 마친 예입니다. 메뉴를 열거나 닫을 때 이 함수를 호출합니다. 높이가 480픽셀인 윈도우에서 막대 높이가 30픽셀이면 아래 여백은 열 때 450픽셀, 닫을 때 0픽셀입니다.

```cpp
#include <extk2.h>
#include <algorithm>

void setMenuInput(ExWidget& bar, int32 windowHeight, bool open) noexcept {
    const int32 bottom = open ? std::max(0, windowHeight - bar.area.h) : 0;
    bar.setSelect(ExBox(0, 0, 0, bottom));
}
```

메뉴를 연 뒤 `const ExPoint pt(10, 479);`로 점을 지정하면 `bar.isExtentContainPoint(pt)`는 `false`, `bar.isSelectContainPoint(pt)`는 `true`를 반환합니다. 닫으면 같은 좌표에서 두 함수 모두 `false`를 반환합니다. 메뉴를 연 채 윈도우 크기를 바꾸면 새 높이로 여백을 다시 계산합니다.

### 부분 가림과 오른쪽 끝 갱신

둥근 패널은 배치할 때마다 완전히 채우는 가운데 띠를 다시 계산합니다. `redrawTail()`은 렌더링된 그래프의 오른쪽 끝만 갱신합니다. 폭을 전체 너비 이내로 제한합니다.

```cpp
#include <extk2.h>
#include <algorithm>

void updateCoverage(ExWidget& panel, int32 radius) {
    panel.setOpaque(false);
    const ExRect& a = panel.area;
    if (radius < 0 || a.w <= 0 || a.h <= 0 || radius >= a.h - radius) {
        panel.setOpaqueRegion(ExRegion());
        return;
    }
    panel.setOpaqueRegion(ExRegion(ExBox(0, radius, a.w, a.h - radius)));
}

void redrawTail(ExWidget& graph, int32 width) {
    ExBox box = graph.calcBox();
    if (!box.valid() || width <= 0) return;
    box.l = box.r - std::min(width, box.width());
    graph.damage(box);
}
```

### 활성화와 값 변경 통지

`Counter`를 초기화한 뒤 `counter.listen(button)`으로 연결합니다. 누름·해제 중간 통지는 건너뛰고 활성화가 완료되면 값을 한 번 올립니다. `valueChanged` 리스너는 콜백 안에서 `info->data`를 `const int32*`로 읽을 수 있습니다. `counter.destroy()`를 호출하면 연결이 해제됩니다.

```cpp
#include <extk2.h>
#include <limits>

constexpr uint32 valueChanged = Ex_CbUser + 1U;

struct Counter : ExWidget {
    uint32 onButton(ExWidget*, ExCbInfo* info) {
        if (info->type != Ex_CbActivate || value == std::numeric_limits<int32>::max())
            return Ex_Continue;
        ++value;
        damage();
        ExCbInfo change(valueChanged, 0U, nullptr, &value);
        return invokeListener(valueChanged, &change);
    }

    ExLink listen(ExWidget& button) {
        return button.link(this, &Counter::onButton, Ex_CbActivate);
    }
};
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [페이지 처음](#exwidget-클래스) · [API 색인](README.md)
