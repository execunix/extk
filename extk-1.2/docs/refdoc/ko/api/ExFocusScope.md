# ExFocusScope 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExFocusScope.md)

지정한 루트 위젯의 범위 안에서 포커스를 이동하고 키 입력을 전달합니다.

[libex2/extk/exfocus.h](../../../../libex2/extk/exfocus.h) · [libex2/extk/exfocus.cpp](../../../../libex2/extk/exfocus.cpp)

[`ExFocusScope`](#exfocusscope) · [`available`](#available) · [`move`](#move) · [`dispatchKey`](#dispatchkey) · [`activate`](#activate)

## ExFocusScope

지정한 위젯의 하위 트리를 포커스 탐색과 입력 전달 범위로 정합니다.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExFocusScope(ExWidget& root) noexcept;
```

**Arguments**

- `root` — 범위의 기준이 되는 `ExWindow` 또는 컨테이너입니다. 참조만 저장하므로 범위를 사용하는 동안 객체가 살아 있어야 합니다.

**Library**

`libex2`

**Description**

포커스를 이동할 때는 기준 위젯을 후보에서 제외합니다. 키 이벤트는 기준 위젯까지 전달할 수 있습니다. 하위 위젯 목록을 저장하지 않으므로 이동할 때마다 현재 위젯 트리와 표시 상태를 확인합니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::move`](ExFocusScope.md#move) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [예제](#examples)

## available

위젯이 지정한 범위에 속하고 입력 조건을 충족하는지 검사합니다.

**Synopsis**

```cpp
#include <extk2.h>

static bool available(const ExWidget& root, const ExWidget* widget, uint32 required = Ex_Selectable);
```

**Arguments**

- `root` — 범위의 기준 위젯입니다. 기준 위젯 자체는 검사 대상에서 제외합니다.
- `widget` — 검사할 위젯의 비소유 포인터입니다. `nullptr`이면 `false`를 반환합니다.
- `required` — 대상에 요구할 플래그의 비트 마스크입니다. 여러 비트 중 하나 이상이 켜져 있으면 충족합니다. `0`이면 대상 플래그 조건을 생략합니다.

**Library**

`libex2`

**Description**

대상에서 `ExWindow`까지 올라가며 `root`를 지나는지 검사합니다. 대상과 모든 조상에서 `Ex_Visible`이 켜져 있어야 하고 `Ex_Ghost`, `Ex_Blocked`, `Ex_Destroyed`는 꺼져 있어야 합니다. 위젯의 크기나 다른 위젯에 가려진 정도는 검사하지 않습니다.

**Returns**

`ExWindow`에 연결된 하위 위젯이 모든 조건을 만족하면 `true`, 그 밖에는 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExFocusScope::move`](ExFocusScope.md#move) · [`ExFocusScope::activate`](ExFocusScope.md#activate) · [`ExWidget::isVisible`](ExWidget.md#isvisible) · [예제](#examples)

## move

현재 포커스를 기준으로 지정한 칸 수만큼 순환 이동합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* move(int32 steps, std::initializer_list<ExWidget*> order = {}) const;
```

**Arguments**

- `steps` — 후보 목록에서 이동할 칸 수입니다. 양수는 순방향, 음수는 역방향이고 `0`이면 현재 후보를 유지합니다.
- `order` — 명시적 순회 순서입니다. 위젯 포인터는 호출 중에만 사용합니다. 빈 목록이면 위젯 트리 순서로 탐색합니다.

**Library**

`libex2`

**Description**

자동 탐색은 기준 위젯의 하위 트리에서 `Ex_Selectable`이 켜진 후보를 찾습니다. `order`를 지정하면 `Ex_FocusRender`만 켜진 위젯도 포함합니다. 두 방식 모두 [`available()`](#available)로 사용할 수 없는 대상을 제외합니다.

첫 순회에서 후보 수와 현재 포커스가 처음 나타나는 위치를 구합니다. 둘째 순회에서 이동할 대상을 찾은 뒤에만 [`giveFocus()`](ExWindow.md#givefocus)를 호출합니다. 같은 위젯을 순서에 두 번 넣으면 두 자리로 계산합니다. 양 끝에서 순환하며 현재 포커스가 후보에 없으면 음수일 때 마지막 후보를, 0 이상일 때 첫 후보를 선택합니다.

**Returns**

`ExWindow`의 `giveFocus()`가 반환한 현재 포커스의 비소유 포인터입니다. `ExWindow`나 후보가 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [예제](#examples)

## dispatchKey

현재 포커스에서 시작해 기준 위젯까지 키 이벤트를 전달합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool dispatchKey(ExMsg& message) const;
```

**Arguments**

- `message` — 전달할 `WM_KEYDOWN` 또는 `WM_KEYUP` 메시지입니다. 콜백에 같은 메시지의 주소를 전달하므로 호출 중에 유효해야 합니다.

**Library**

`libex2`

**Description**

`WM_KEYUP`은 `Ex_CbKeyRelease`로 전달합니다. `WM_KEYDOWN`은 `lParam`의 `0x40000000` 비트가 켜져 있으면 `Ex_CbKeyRepeat`로, 꺼져 있으면 `Ex_CbKeyPress`로 전달합니다. 포커스를 받은 위젯부터 부모 방향으로 리스너를 호출합니다. 포커스를 받은 하위 위젯은 `Ex_Selectable`이 설정되어 있지 않아도 키를 받습니다.

**Returns**

리스너가 `Ex_Break`나 종료 신호를 반환하거나 처리 중 포커스, 대상 수명 또는 범위의 유효성이 바뀌어 전파를 중단하면 `true`입니다. 대상이 없거나 대상 키 메시지가 아니거나 끝까지 전파되면 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::activate`](ExFocusScope.md#activate) · [`ExDialog::onKeyDown`](ExDialog.md#onkeydown) · [예제](#examples)

## activate

현재 포커스를 받은 선택 가능한 하위 위젯에 활성화 이벤트를 전달합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool activate(ExMsg& message) const;
```

**Arguments**

- `message` — 활성화를 일으킨 입력 메시지입니다. 콜백이 호출되는 동안 `ExCbInfo::exmsg`로 같은 메시지에 접근합니다.

**Library**

`libex2`

**Description**

`available()`의 기본 조건으로 대상을 검사한 뒤 `Ex_CbActivate` 리스너를 호출합니다. 부모로 이벤트를 전달하거나 포커스를 옮기지 않습니다.

**Returns**

대상을 찾아 활성화 호출을 시도하면 `true`입니다. 등록된 리스너가 없어도 `true`를 반환합니다. `ExWindow` 또는 유효한 대상이 없으면 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExDialog::setDefaultButton`](ExDialog.md#setdefaultbutton) · [예제](#examples)

## Examples

![middle이 숨겨져 있으면 Tab은 first에서 last로, Shift+Tab은 last에서 first로 이동합니다.](img/ExFocusScope.svg)

폼의 윈도우 필터에서 포커스를 받은 위젯에 먼저 키를 보냅니다. 위젯이 키를 소비하면 폼에서 같은 입력을 다시 처리하지 않습니다.

```cpp
#include <extk2.h>

// 윈도우 필터에서 현재 폼의 키 메시지를 전달합니다.
uint32 handleFormKey(ExWidget& form, ExMsg& message, bool shift) {
    ExFocusScope scope(form);
    if (scope.dispatchKey(message)) return Ex_Break;
    if (message.message != WM_KEYDOWN) return Ex_Continue;

    if (message.wParam == VK_TAB) {
        return scope.move(shift ? -1 : 1) ? Ex_Break : Ex_Continue;
    }
    if (message.wParam == VK_RETURN && scope.activate(message)) {
        return Ex_Break;
    }
    return Ex_Continue;
}

ExWidget* moveInOrder(ExWidget& form, bool shift,
                      ExWidget& first, ExWidget& middle, ExWidget& last) {
    return ExFocusScope(form).move(shift ? -1 : 1, {&first, &middle, &last});
}
```

기본 탐색 순서를 바꾸려면 Tab 분기에서 `moveInOrder()`를 호출해주세요. `first`와 `last`는 포커스를 받을 수 있는 위젯이어야 합니다. `first`에 포커스가 있고 `middle`이 숨겨져 있으면 Tab을 누를 때 `last`로 이동합니다. Shift+Tab을 누르면 `first`로 돌아옵니다.

[focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exfocusscope-클래스) · [API 색인](README.md)
