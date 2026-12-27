# EtButton API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/EtButton.md)

버튼에 표시할 텍스트를 바꾸고 버튼을 활성화하거나 비활성화합니다.

[libextk/etbutton.h](../../../../libextk/etbutton.h) · [libextk/etbutton.cpp](../../../../libextk/etbutton.cpp)

[ExWidget](ExWidget.md)을 상속합니다.

Cairo 기본 스킨은 버튼마다 최근 한 문구의 글리프 배치를 보관합니다. UTF-8 문구나 글꼴 설정이 바뀌면 다시 배치합니다. 256바이트가 넘는 문구의 배치는 보관하지 않습니다. EXGL 구성에서는 루프에 들어가기 전에 `exglLoadFonts()`로 고정 문구의 비트맵 팩을 읽습니다.

[`init`](#init) · [`getText`](#gettext) · [`setText`](#settext) · [`setEnabled`](#setenabled) · [`isEnabled`](#isenabled) · [`linkGroup`](#linkgroup)

## init

텍스트 버튼을 초기화하고 기본 그리기 함수를 등록합니다.

**Synopsis**

```cpp
#include <extk.h>

uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
```

**Arguments**

- `parent` — 버튼을 붙일 부모 위젯입니다. `nullptr`이면 부모 없이 초기화합니다.
- `name` — 위젯을 식별하는 이름입니다. 문자열을 복사하며 `nullptr`이면 객체 주소를 이름으로 씁니다.
- `text` — 버튼에 표시할 문자열입니다. 내용을 복사하며 `nullptr`이면 빈 문자열을 씁니다.
- `id` — 위젯의 정수 ID입니다. 기본값은 `0`이며 버튼 그룹의 ID와 별개입니다.

**Library**

`libextk` → `libex2`

**Description**

`ExWidget::init()`을 호출하고 `Ex_Selectable`, `Ex_AutoHighlight`, `Ex_FocusRender`를 설정합니다. 부모 위젯에서 버튼을 배치할 때 위치와 크기를 지정해주세요. 앱의 스킨을 쓰려면 초기화한 뒤 `drawFunc`를 교체해주세요. 파괴한 버튼을 다시 초기화하면 이전 그룹과의 연결은 복원되지 않습니다.

**Returns**

`ExWidget::init()`의 결과를 반환합니다. 현재 구현은 `0`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtButton::setText`](EtButton.md#settext) · [`EtButton::setEnabled`](EtButton.md#setenabled) · [`EtButtonGroup::addButton`](EtButtonGroup.md#addbutton) · [예제](#examples)

## getText

버튼에 표시할 문자열을 읽습니다.

**Synopsis**

```cpp
#include <extk.h>

const char* getText() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

반환된 포인터는 버튼이 소유한 `std::string`의 내부 버퍼를 가리킵니다. 이 포인터를 직접 해제하지 말아주세요. 문구를 바꾸거나 버튼을 다시 초기화한 뒤에도 문자열이 필요하면 미리 복사해주세요.

**Returns**

널 문자로 끝나는 읽기 전용 문자열을 반환합니다. 문구가 없으면 빈 문자열을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtButton::setText`](EtButton.md#settext) · [`EtButton::init`](EtButton.md#init) · [예제](#examples)

## setText

버튼에 표시할 문구를 바꿉니다.

**Synopsis**

```cpp
#include <extk.h>

void setText(const char* text);
```

**Arguments**

- `text` — 복사할 문자열입니다. `nullptr`은 빈 문자열로 처리합니다.

**Library**

`libextk` → `libex2`

**Description**

기존 문구와 내용이 다를 때만 내부 문자열을 교체하고 `damage()`로 다시 그리기를 요청합니다. 글자 수가 달라져도 버튼 크기는 유지합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtButton::getText`](EtButton.md#gettext) · [`EtButton::init`](EtButton.md#init) · [예제](#examples)

## setEnabled

버튼의 활성 상태를 설정합니다.

**Synopsis**

```cpp
#include <extk.h>

void setEnabled(bool enable);
```

**Arguments**

- `enable` — `true`이면 `Ex_Ghost`를 해제하고 `false`이면 설정합니다.

**Library**

`libextk` → `libex2`

**Description**

상태를 설정한 뒤 `damage()`를 호출합니다. `Ex_Blocked`는 그대로 두므로 `true`를 넘겨도 차단된 버튼은 계속 비활성 상태입니다. 비활성 버튼의 리스너에도 포인터 이벤트가 전달될 수 있으므로 명령을 실행하기 전에 `isEnabled()`를 확인해주세요.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtButton::isEnabled`](EtButton.md#isenabled) · [`EtButtonGroup::setCheckedId`](EtButtonGroup.md#setcheckedid) · [예제](#examples)

## isEnabled

버튼 자체의 플래그로 활성 여부를 확인합니다.

**Synopsis**

```cpp
#include <extk.h>

bool isEnabled() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

버튼에 설정된 `Ex_Ghost`와 `Ex_Blocked`만 검사합니다. 상위 위젯의 상태와 표시 여부, 포커스를 받을 수 있는지도 확인하려면 `ExFocusScope::available()`을 사용해주세요.

**Returns**

두 플래그가 모두 꺼져 있으면 `true`, 하나라도 켜져 있으면 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtButton::setEnabled`](EtButton.md#setenabled) · [`ExFocusScope::available`](ExFocusScope.md#available) · [예제](#examples)

## linkGroup

버튼의 활성화 리스너 중 하나를 그룹 전용으로 등록합니다.

**Synopsis**

```cpp
#include <extk.h>

template <typename A>
ExLink linkGroup(const ExWeakLife& life, A* receiver,
                          uint32(A::*method)(ExWidget*, ExCbInfo*));
```

**Arguments**

- `life` — 수신자의 수명 토큰입니다. 수신자가 소멸하기 전에 만료되도록 관리해주세요.
- `receiver` — 그룹 동작을 처리할 객체입니다. 버튼이 소유권을 가져가지 않습니다.
- `method` — 버튼과 콜백 정보를 받는 수신자의 멤버 함수입니다.

**Library**

`libextk` → `libex2`

**Description**

일반 앱에서는 [EtButtonGroup::addButton()](EtButtonGroup.md#addbutton)으로 버튼을 등록해주세요. 그룹 동작을 직접 구현할 때는 `linkGroup()`을 사용할 수 있습니다. 버튼 하나에 유효한 그룹 연결은 한 개입니다. 다른 그룹을 연결하려면 먼저 기존 연결을 해제하거나 수명 토큰을 만료시켜주세요.

이 함수는 [ExWidget::link()](ExWidget.md#link)에 `Ex_CbActivate`와 우선순위 `3U`를 전달합니다. 반환한 핸들을 버려도 등록은 유지됩니다. 눌렀다 놓는 과정에서 같은 리스너가 여러 차례 호출될 수 있으므로 선택을 확정할 때는 `info->type == Ex_CbActivate`와 버튼의 활성 상태를 확인해주세요.

**Returns**

성공하면 등록한 리스너의 `ExLink` 핸들을 반환합니다. 유효한 그룹 연결이 이미 있거나 버튼이 파괴된 경우, 토큰이 만료됐거나 `receiver` 또는 `method`가 널인 경우에는 빈 핸들을 반환합니다. 기존 연결은 유지됩니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExLink::linked`](ExLink.md#linked) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`EtButtonGroup::addButton`](EtButtonGroup.md#addbutton) · [예제](#examples)

## Examples

![Confirm 버튼을 활성화하면 문구가 Confirmed로 바뀌고 버튼이 비활성화됩니다. reset()으로 다시 활성화할 수 있습니다.](img/EtButton.svg)

부모 위젯을 초기화한 뒤 `setup()`을 한 번 호출해주세요. 확인을 마칠 때마다 문구와 활성 상태만 바꾸므로 리스너를 다시 등록할 필요가 없습니다.

```cpp
#include <extk.h>

// 부모의 멤버로 두고 초기화한 뒤 한 번만 확인할 수 있게 합니다.
struct ConfirmButton : EtButton {
    void setup(ExWidget& parent, ExRect bounds) {
        init(&parent, "confirm", "Confirm");
        layout(bounds);
        link(this, &ConfirmButton::onConfirm, Ex_CbActivate);
    }

    void reset() {
        setText("Confirm");
        setEnabled(true);
    }

    uint32 onConfirm(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && isEnabled()) {
            setText("Confirmed");
            setEnabled(false);
        }
        return Ex_Continue;
    }
};
```

버튼을 누르는 동안에는 `Confirm`을 유지합니다. 클릭이 완료되면 `Confirmed`로 바뀌고 포커스 탐색에서 빠집니다. 다음 작업을 시작할 때 `reset()`을 호출하면 다시 확인할 수 있습니다.

그룹을 직접 구현하려면 다음 예제처럼 수신자가 수명 토큰을 관리해주세요. 그룹에 속하지 않은 버튼에 `observer.attach(button)`을 두 번 호출하면 첫 번째 핸들만 연결됩니다. 버튼을 활성화하면 `lastId`에 버튼 ID가 기록됩니다. `observer.life.invalidate()`를 호출하면 같은 수명으로 등록한 버튼의 그룹 연결이 모두 해제됩니다.

```cpp
#include <extk.h>

struct ButtonObserver {
    ExLife life;
    int32 lastId = -1;

    uint32 onActivate(ExWidget* sender, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && static_cast<EtButton*>(sender)->isEnabled()) {
            lastId = sender->id;
        }
        return Ex_Continue;
    }

    ExLink attach(EtButton& button) {
        return button.linkGroup(life.weak(), this, &ButtonObserver::onActivate);
    }
};
```

[focus.cpp](../../../../libextk/tests/focus.cpp) · [test.cpp](../../../../libextk/tests/test.cpp) · [페이지 처음](#etbutton-api) · [API 색인](README.md)
