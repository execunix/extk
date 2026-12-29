# ExButtonGroup 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExButtonGroup.md)

그룹 안에서 각 버튼에 고유한 ID를 부여하고 선택 방식을 단일 선택이나 다중 선택으로 설정합니다.

[libex2/exux/exbuttongroup.h](../../../../libex2/exux/exbuttongroup.h) · [libex2/exux/exbuttongroup.cpp](../../../../libex2/exux/exbuttongroup.cpp)

[`changed`](#changed) · [`addButton`](#addbutton) · [`setExclusive`](#setexclusive) · [`setCheckedId`](#setcheckedid) · [`checkedId`](#checkedid) · [`isChecked`](#ischecked)

## changed

그룹의 선택 상태가 바뀔 때 실행할 콜백을 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

std::function<void(int32 id, bool checked)> changed;
```

**Arguments**

- `id` — 선택 상태를 설정할 때 지정한 그룹 내 ID입니다.
- `checked` — 그 ID에 요청한 상태입니다. `true`는 선택, `false`는 선택 해제를 뜻합니다.

**Library**

`libextk` → `libex2`

**Description**

`setCheckedId()`가 하나 이상의 버튼 상태를 바꾸면 갱신 요청을 마친 뒤 등록된 콜백을 한 번 호출합니다. 단일 선택으로 다른 버튼을 해제해도 해제한 ID마다 따로 호출하지 않습니다. 버튼 등록이나 파괴만으로는 호출하지 않습니다. 참조로 캡처한 객체는 콜백이 실행될 때까지 유효해야 합니다.

**Returns**

반환값이 없습니다.

**Classification**

콜백. GUI 스레드에서 실행됩니다.

**See also**

[`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [`ExButtonGroup::setExclusive`](ExButtonGroup.md#setexclusive) · [`ExButtonGroup::isChecked`](ExButtonGroup.md#ischecked) · [예제](#examples)

## addButton

버튼을 그룹에 등록하고 활성화 이벤트를 선택 동작에 연결합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool addButton(ExButton* button, int32 id);
```

**Arguments**

- `button` — 등록할 버튼입니다. 그룹은 버튼의 소유권을 갖지 않습니다.
- `id` — 그룹 안에서 고유한 `0` 이상의 정수입니다. `button->id`와 독립적으로 지정합니다.

**Library**

`libextk` → `libex2`

**Description**

한 버튼은 선택 방식에 관계없이 한 그룹에만 속합니다. 단일 선택 그룹에 이미 선택한 버튼이 있으면 새로 들어온 버튼의 `Ex_Set`을 해제합니다. 활성화 이벤트 중 `Ex_CbActivate` 단계에서만 활성 버튼의 선택을 처리합니다. 버튼이 파괴되면 그 ID를 다시 쓸 수 있고, 그룹이 소멸하면 남은 버튼을 다른 그룹에 등록할 수 있습니다.

그룹은 [수명 토큰](ExWeakLife.md)과 [연결 핸들](ExLink.md)로 각 등록을 확인합니다. 같은 주소에서 버튼을 다시 초기화하더라도 이전 등록은 살아나지 않습니다. `addButton()`을 다시 호출하면 만료된 등록을 정리한 뒤 ID 중복을 검사합니다.

**Returns**

버튼을 등록하면 `true`를 반환합니다. 버튼이 `nullptr`이거나 파괴됐거나 이미 그룹에 속해 있으면 `false`를 반환합니다. ID가 음수이거나 같은 그룹에서 이미 쓰는 ID여도 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::init`](ExButton.md#init) · [`ExButton::linkGroup`](ExButton.md#linkgroup) · [`ExButtonGroup::setExclusive`](ExButtonGroup.md#setexclusive) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [예제](#examples)

## setExclusive

그룹의 단일 선택과 다중 선택 방식을 전환합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setExclusive(bool enabled);
```

**Arguments**

- `enabled` — `true`이면 단일 선택, `false`이면 다중 선택을 사용합니다. 기본은 단일 선택입니다.

**Library**

`libextk` → `libex2`

**Description**

단일 선택을 켜면 등록 순서상 첫 번째로 선택된 버튼만 남깁니다. 이 과정에서 다른 선택을 해제하면 남긴 버튼의 ID와 `true`로 `changed`를 한 번 호출합니다. 선택이 없을 때는 자동으로 선택하지 않습니다. 다중 선택을 켜면 기존 선택을 유지하고 활성화할 때마다 그 버튼의 상태만 반전합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [`ExButtonGroup::checkedId`](ExButtonGroup.md#checkedid) · [`ExButtonGroup::changed`](ExButtonGroup.md#changed) · [예제](#examples)

## setCheckedId

그룹 내 ID로 버튼을 선택하거나 선택을 해제합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool setCheckedId(int32 id, bool checked = true);
```

**Arguments**

- `id` — `addButton()`에 넘긴 그룹 내 ID입니다.
- `checked` — `true`이면 선택하고 `false`이면 선택을 해제합니다. 기본값은 `true`입니다.

**Library**

`libextk` → `libex2`

**Description**

단일 선택 모드에서 `true`를 지정하면 다른 버튼의 선택도 해제합니다. `false`를 지정하면 그 버튼의 선택만 해제하므로 아무 버튼도 선택되지 않을 수 있습니다. 직접 호출하면 비활성 버튼의 상태도 설정할 수 있습니다. `Ex_Set`이 바뀐 버튼마다 `damage()`를 호출하고 변경이 있으면 등록된 `changed`를 한 번 호출합니다.

**Returns**

유효한 버튼을 찾으면 기존 선택 상태와 같아도 `true`를 반환합니다. ID가 없거나 버튼이 파괴됐거나 연결이 끊겼으면 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButtonGroup::changed`](ExButtonGroup.md#changed) · [`ExButtonGroup::isChecked`](ExButtonGroup.md#ischecked) · [`ExButtonGroup::setExclusive`](ExButtonGroup.md#setexclusive) · [예제](#examples)

## checkedId

등록 순서상 처음 선택된 버튼의 그룹 ID를 찾습니다.

**Synopsis**

```cpp
#include <exux2.h>

int32 checkedId() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

등록한 순서대로 유효한 연결을 확인해 `Ex_Set`이 설정된 첫 버튼을 찾습니다. 다중 선택 모드에서 모든 선택 상태를 확인하려면 ID별로 `isChecked()`를 호출합니다.

**Returns**

선택된 버튼의 그룹 ID를 반환합니다. 선택된 유효한 버튼이 없으면 `-1`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButtonGroup::isChecked`](ExButtonGroup.md#ischecked) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [예제](#examples)

## isChecked

특정 버튼의 선택 상태를 그룹 ID로 확인합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool isChecked(int32 id) const noexcept;
```

**Arguments**

- `id` — 등록할 때 지정한 그룹 내 ID입니다.

**Library**

`libextk` → `libex2`

**Description**

버튼이 살아 있고 그룹과의 연결이 유효할 때 `Ex_Set`을 확인합니다. 단일 선택과 다중 선택 모두에서 사용할 수 있습니다.

**Returns**

`id`의 버튼이 선택돼 있으면 `true`를 반환합니다. 선택되지 않았거나 유효한 등록이 없으면 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButtonGroup::checkedId`](ExButtonGroup.md#checkedid) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [예제](#examples)

## Examples

![Celsius를 선택한 상태에서 Fahrenheit를 누르면 선택 ID가 0에서 1로 바뀝니다. 다시 누르면 그대로입니다.](img/ExButtonGroup.svg)

온도 단위 선택기를 만듭니다. 두 버튼은 다른 그룹에 속하지 않고 둘 다 선택이 해제된 상태에서 시작합니다.

```cpp
#include <exux2.h>
#include <cstdio>

// 초기화한 두 버튼과 빈 그룹을 넘깁니다. 그룹은 선택 기능이 필요한 동안 유지합니다.
bool setupTemperatureUnits(ExButtonGroup& units, ExButton& celsius,
                           ExButton& fahrenheit) {
    if (!units.addButton(&celsius, 0) || !units.addButton(&fahrenheit, 1)) {
        return false;
    }
    units.setExclusive(true);
    units.changed = [](int32 id, bool checked) {
        if (checked) {
            std::puts(id == 0 ? "Celsius" : "Fahrenheit");
        }
    };
    return units.setCheckedId(0);
}
```

초기화에 성공하면 `Celsius`가 출력됩니다. 화씨 버튼을 누르면 `checkedId()`가 `1`로 바뀌고 `Fahrenheit`만 한 번 출력됩니다. 같은 버튼을 다시 누르면 선택이 유지되고 추가 출력은 없습니다.

[input.cpp](../../../../libex2/exux/tests/input.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exbuttongroup-클래스) · [API 색인](README.md)
