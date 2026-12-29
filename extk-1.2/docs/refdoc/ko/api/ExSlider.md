# ExSlider 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSlider.md)

가로 막대에서 원하는 위치를 누르거나 손잡이를 끌면 값이 바뀝니다. [ExBasic](ExBasic.md)에서 파생된 `ExSlider`는 변경된 정수를 `ExEvent::Change`에 전달합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setMin`](#setmin) · [`setValue`](#setvalue)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExSlider() noexcept;
static ExSlider* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libextk` → `libex2`

**Description**

XML의 `<Slider>`에 대응합니다. 왼쪽 끝은 최솟값, 오른쪽 끝은 최댓값입니다. XML에서 입력에 따른 변화를 받으려면 `onChange`에 처리기 이름을 지정합니다.

`create()`로 만든 위젯은 [setGeometry()](ExBasic.md#setgeometry)로 위치와 크기를 정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출하면 됩니다.

**Returns**

`create()`는 새로 할당한 `ExSlider` 객체의 포인터를 반환합니다. `uiClass()`는 `&ExSlider::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setMin`](#setmin) · [`ExBasic::setProp`](ExBasic.md#setprop) · [예제](#examples)

## setMin

**Synopsis**

```cpp
#include <exux2.h>

void setMin(int32 v);
int32 getMin() const noexcept;
void setMax(int32 v);
int32 getMax() const noexcept;
```

**Arguments**

`setMin()`의 `v`는 최솟값이고 `setMax()`의 `v`는 최댓값입니다. 기본 범위는 0부터 100까지입니다.

**Library**

`libextk` → `libex2`

**Description**

두 함수는 각 경계를 따로 저장합니다. 경계를 바꿔도 현재 값은 그대로입니다. 최댓값이 최솟값 이하면 손잡이가 왼쪽 끝에 표시되고 포인터 입력으로 값을 바꿀 수 없습니다. XML의 `min`, `max`, `value`에는 −1,000,000부터 1,000,000까지의 정수를 지정할 수 있습니다.

**Returns**

`getMin()`과 `getMax()`는 각각 최솟값과 최댓값을 반환합니다. 두 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setValue`](#setvalue) · [ExProgressBar](ExProgressBar.md) · [예제](#examples)

## setValue

**Synopsis**

```cpp
#include <exux2.h>

void setValue(int32 v);
int32 getValue() const noexcept;
```

**Arguments**

`v`는 저장할 정수입니다. 초기값은 `0`입니다.

**Library**

`libextk` → `libex2`

**Description**

`setValue()`는 범위를 벗어난 값도 그대로 저장하고 갱신을 요청합니다. `ExEvent::Change`는 보내지 않습니다.

손잡이를 그릴 때는 범위를 벗어난 값을 가까운 끝에 표시합니다. 포인터로 누르거나 끌면 트랙 위의 가로 위치를 범위 안의 값으로 환산하고 가장 가까운 정수로 반올림합니다.

포커스가 있을 때 왼쪽·아래쪽 방향키는 1을 빼고 오른쪽·위쪽 방향키는 1을 더합니다. `Home`과 `End`는 각각 최솟값과 최댓값으로 이동합니다. 포인터나 키 입력으로 값이 달라질 때만 `Change`를 보냅니다.

**Returns**

`setValue()`는 반환값이 없습니다. `getValue()`는 현재 저장된 값을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setMin`](#setmin) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [예제](#examples)

## Examples

GUI 스레드에서 음량을 0부터 10까지 조절하는 슬라이더를 만듭니다.

```cpp
#include <exux2.h>

ExSlider* addVolume(ExWidget& parent) {
    auto* slider = ExSlider::create(&parent);
    slider->setGeometry(16, 16, 208, 28);
    slider->setMax(10);
    slider->setValue(5);
    return slider;
}
```

처음에는 손잡이가 가운데에 있습니다. 포커스를 주고 오른쪽 방향키를 한 번 누르면 값이 6으로 바뀝니다. `End`를 누르면 값이 10이 되고 손잡이가 오른쪽 끝으로 이동합니다.
