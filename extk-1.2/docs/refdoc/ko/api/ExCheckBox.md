# ExCheckBox 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCheckBox.md)

확인란이나 옆의 문구를 누르면 체크 표시가 나타나거나 사라집니다. 여러 항목을 각각 선택할 때 [ExBasic](ExBasic.md)에서 파생된 `ExCheckBox`를 사용합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setText`](#settext) · [`setChecked`](#setchecked)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExCheckBox() noexcept;
static ExCheckBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libexux` → `libex2`

**Description**

XML의 `<CheckBox>`에 대응합니다. 처음에는 문구가 비어 있고 선택되지 않은 상태입니다. `text`와 `checked` 속성으로 초기 표시를 정합니다.

`create()`로 만든 위젯은 [setGeometry()](ExBasic.md#setgeometry)로 위치와 크기를 정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출하면 됩니다.

**Returns**

`create()`는 새로 할당한 `ExCheckBox` 객체의 포인터를 반환합니다. `uiClass()`는 `&ExCheckBox::klass`를 반환합니다.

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

`libexux` → `libex2`

**Description**

문구는 사각형 오른쪽에 세로로 가운데 정렬합니다. `setText()`는 문자열을 복사하고 갱신을 요청합니다. 문구를 바꿔도 선택 상태는 유지됩니다.

**Returns**

`setText()`는 반환값이 없습니다. `getText()`는 위젯이 보관한 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setChecked`](#setchecked) · [`ExBasic::setFont`](ExBasic.md#setfont) · [예제](#examples)

## setChecked

**Synopsis**

```cpp
#include <exux2.h>

void setChecked(bool v);
bool getChecked() const noexcept;
```

**Arguments**

`v`가 `true`이면 체크 표시를 그리고 `false`이면 지웁니다.

**Library**

`libexux` → `libex2`

**Description**

`setChecked()`는 상태를 저장하고 갱신을 요청합니다. 이벤트는 보내지 않습니다.

사용자가 확인란을 활성화하면 상태를 반전하고 `ExEvent::Change`에 새 값인 `1` 또는 `0`을 전달합니다. 위젯이 계속 살아 있으면 이어서 `ExEvent::Click`에 `0`을 전달합니다. 선택 상태는 `Change`의 값이나 `getChecked()`로 확인하면 됩니다.

**Returns**

`setChecked()`는 반환값이 없습니다. `getChecked()`는 선택된 상태에서 `true`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExBasic::on`](ExBasic.md#on) · [ExSwitch](ExSwitch.md) · [ExRadioButton](ExRadioButton.md) · [예제](#examples)

## Examples

GUI 스레드에서 자동 시작 옵션을 만들고 현재 상태를 문구로 표시합니다.

```cpp
#include <exux2.h>

ExCheckBox* addAutoStart(ExWidget& parent) {
    auto* box = ExCheckBox::create(&parent);
    box->setGeometry(16, 16, 208, 32);
    box->setChecked(true);
    box->setText("Auto start: on");
    box->on(ExEvent::Change, [](ExBasic& sender, int32 value) {
        static_cast<ExCheckBox&>(sender).setText(value ? "Auto start: on" : "Auto start: off");
    });
    return box;
}
```

처음에는 체크 표시와 `Auto start: on`이 보입니다. 한 번 누르면 체크 표시가 사라지고 문구가 `Auto start: off`로 바뀝니다.
