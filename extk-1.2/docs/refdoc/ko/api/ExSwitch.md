# ExSwitch 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSwitch.md)

스위치를 누르면 손잡이가 왼쪽과 오른쪽 사이를 오갑니다. [ExBasic](ExBasic.md)에서 파생된 `ExSwitch`로 켜짐과 꺼짐을 표시합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setChecked`](#setchecked)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExSwitch() noexcept;
static ExSwitch* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libextk` → `libex2`

**Description**

XML의 `<Switch>`에 대응합니다. `checked`의 기본값은 `false`입니다. 스위치에는 문구가 없으므로 설명이 필요하면 옆에 [ExLabel](ExLabel.md)을 배치합니다.

`create()`로 만든 위젯은 [setGeometry()](ExBasic.md#setgeometry)로 위치와 크기를 정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출하면 됩니다.

**Returns**

`create()`는 새로 할당한 `ExSwitch` 객체의 포인터를 반환합니다. `uiClass()`는 `&ExSwitch::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setChecked`](#setchecked) · [`ExBasic::setProp`](ExBasic.md#setprop) · [예제](#examples)

## setChecked

**Synopsis**

```cpp
#include <exux2.h>

void setChecked(bool v);
bool getChecked() const noexcept;
```

**Arguments**

`v`가 `true`이면 켜고 `false`이면 끕니다.

**Library**

`libextk` → `libex2`

**Description**

켜면 손잡이가 오른쪽으로, 끄면 왼쪽으로 이동합니다. `setChecked()`는 상태를 저장하고 갱신을 요청하지만 이벤트를 보내지 않습니다.

사용자가 스위치를 활성화하면 상태가 바뀌고 `ExEvent::Change`에 켜짐은 `1`, 꺼짐은 `0`으로 전달됩니다. XML에서는 `onChange`에 처리기 이름을 지정합니다.

**Returns**

`setChecked()`는 반환값이 없습니다. `getChecked()`는 켜진 상태에서 `true`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExBasic::on`](ExBasic.md#on) · [ExCheckBox](ExCheckBox.md) · [예제](#examples)

## Examples

GUI 스레드에서 저장된 야간 모드 설정으로 스위치를 초기화합니다.

```cpp
#include <exux2.h>

ExSwitch* addNightMode(ExWidget& parent, bool nightMode) {
    auto* toggle = ExSwitch::create(&parent);
    toggle->setGeometry(16, 16, 56, 28);
    toggle->setChecked(nightMode);
    return toggle;
}
```

`addNightMode(parent, true)`로 만들면 손잡이가 오른쪽에 있습니다. 한 번 누르면 손잡이가 왼쪽으로 이동하고 `getChecked()`가 `false`를 반환합니다.
