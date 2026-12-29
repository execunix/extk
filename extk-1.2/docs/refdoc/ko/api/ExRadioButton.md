# ExRadioButton 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExRadioButton.md)

라디오 버튼을 하나 선택하면 같은 그룹에서 이전에 선택한 버튼의 표시가 사라집니다. [ExBasic](ExBasic.md)에서 파생된 `ExRadioButton`은 부모 위젯과 그룹 이름으로 선택 범위를 정합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setText`](#settext) · [`setGroup`](#setgroup) · [`setChecked`](#setchecked) · [`getCheckedInGroup`](#getcheckedingroup)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExRadioButton() noexcept;
static ExRadioButton* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libextk` → `libex2`

**Description**

XML의 `<RadioButton>`에 대응합니다. 처음에는 선택되지 않으며 `text`와 `group`은 빈 문자열입니다.

`create()`로 만든 위젯은 [setGeometry()](ExBasic.md#setgeometry)로 위치와 크기를 정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출하면 됩니다.

**Returns**

`create()`는 새로 할당한 `ExRadioButton` 객체의 포인터를 반환합니다. `uiClass()`는 `&ExRadioButton::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setText`](#settext) · [`ExBasic::setProp`](ExBasic.md#setprop) · [예제](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(const std::string& v);
const std::string& getText() const noexcept;
```

**Arguments**

`v`는 표시할 UTF-8 문자열입니다. 빈 문자열을 전달하면 문구가 사라집니다.

**Library**

`libextk` → `libex2`

**Description**

원형 표시 오른쪽에 문구를 그립니다. `setText()`는 문자열을 복사하고 갱신을 요청합니다. 문구를 바꿔도 선택 상태는 유지됩니다.

**Returns**

`setText()`는 반환값이 없습니다. `getText()`는 위젯이 보관한 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setChecked`](#setchecked) · [`ExBasic::setFont`](ExBasic.md#setfont) · [예제](#examples)

## setGroup

**Synopsis**

```cpp
#include <exux2.h>

void setGroup(const std::string& v);
const std::string& getGroup() const noexcept;
```

**Arguments**

`v`는 그룹 이름입니다. 빈 문자열도 그룹 이름으로 사용합니다.

**Library**

`libextk` → `libex2`

**Description**

같은 부모의 자식 중 그룹 이름이 같은 라디오 버튼끼리 하나의 그룹을 이룹니다. 이미 선택된 버튼을 다른 그룹으로 옮기면 새 그룹에서 이전에 선택한 버튼의 선택을 해제합니다.

C++에서는 `setGroup()`을 먼저 호출한 뒤 `setChecked(true)`를 호출하면 됩니다. [XML 로더](../../../../libex2/exux/exdoc.cpp)는 속성 순서와 관계없이 `group`을 `checked`보다 먼저 적용합니다.

**Returns**

`setGroup()`은 반환값이 없습니다. `getGroup()`은 저장된 이름의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`getCheckedInGroup`](#getcheckedingroup) · [ExButtonGroup](ExButtonGroup.md) · [예제](#examples)

## setChecked

**Synopsis**

```cpp
#include <exux2.h>

void setChecked(bool v);
bool getChecked() const noexcept;
```

**Arguments**

`v`가 `true`이면 이 버튼을 선택하고 `false`이면 이 버튼의 선택을 해제합니다.

**Library**

`libextk` → `libex2`

**Description**

`setChecked(true)`는 같은 그룹의 다른 버튼을 모두 해제합니다. `setChecked(false)`로 현재 선택을 해제하면 그룹에 선택된 버튼이 없을 수 있습니다. 이 함수는 이벤트를 보내지 않습니다.

사용자가 새 버튼을 선택하면 그 버튼이 `ExEvent::Change`에 `1`을 전달합니다. 자동으로 해제된 버튼은 이벤트를 보내지 않습니다. 선택한 버튼이 계속 살아 있으면 `ExEvent::Click`에 `0`을 전달합니다. 이미 선택한 버튼을 다시 누르면 선택을 유지하고 `Click`만 보냅니다.

**Returns**

`setChecked()`는 반환값이 없습니다. `getChecked()`는 선택된 상태에서 `true`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setGroup`](#setgroup) · [`ExBasic::on`](ExBasic.md#on) · [예제](#examples)

## getCheckedInGroup

**Synopsis**

```cpp
#include <exux2.h>

ExRadioButton* getCheckedInGroup();
const ExRadioButton* getCheckedInGroup() const;
```

**Arguments**

인자가 없습니다.

**Library**

`libextk` → `libex2`

**Description**

현재 버튼의 선택 상태를 먼저 확인합니다. 선택되지 않았으면 부모의 첫 자식부터 같은 그룹에서 선택된 라디오 버튼을 찾습니다.

**Returns**

선택한 버튼의 포인터를 반환합니다. 선택한 버튼이 없으면 `nullptr`를 반환합니다. 상수 객체에서는 읽기 전용 포인터를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setChecked`](#setchecked) · [`setGroup`](#setgroup) · [예제](#examples)

## Examples

GUI 스레드에서 두 버튼을 같은 부모 아래에 놓고 음질을 하나 선택합니다.

```cpp
#include <exux2.h>

ExRadioButton* addQuality(ExWidget& parent) {
    auto* low = ExRadioButton::create(&parent);
    auto* high = ExRadioButton::create(&parent);
    low->setGeometry(16, 16, 128, 32);
    high->setGeometry(16, 52, 128, 32);
    low->setText("Low");
    high->setText("High");
    low->setGroup("quality");
    high->setGroup("quality");
    high->setChecked(true);
    return low;
}
```

반환된 버튼에서 `getCheckedInGroup()`을 호출하면 처음에는 `High` 버튼을 반환합니다. `Low`를 누르면 `High`의 선택이 해제되고 같은 함수가 `Low` 버튼을 반환합니다.
