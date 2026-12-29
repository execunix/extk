# ExSpinBox 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSpinBox.md)

숫자 옆의 `−`를 누르면 값이 한 단계 줄고 `+`를 누르면 한 단계 늘어납니다. 버튼을 길게 누르면 값이 같은 방향으로 계속 바뀝니다. [ExBasic](ExBasic.md)에서 파생된 `ExSpinBox`는 숫자 뒤에 단위도 표시합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setMin`](#setmin) · [`setStep`](#setstep) · [`setValue`](#setvalue) · [`setSuffix`](#setsuffix) · [`stepBy`](#stepby)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExSpinBox() noexcept;
static ExSpinBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libextk` → `libex2`

**Description**

XML의 `<SpinBox>`에 대응합니다. 가운데에 숫자와 단위를 표시하고 왼쪽에 감소 버튼, 오른쪽에 증가 버튼을 그립니다. 가운데를 눌러도 숫자는 바뀌지 않습니다.

`create()`로 만든 위젯은 [setGeometry()](ExBasic.md#setgeometry)로 위치와 크기를 정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출하면 됩니다.

**Returns**

`create()`는 새로 할당한 `ExSpinBox` 객체의 포인터를 반환합니다. `uiClass()`는 `&ExSpinBox::klass`를 반환합니다.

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

두 함수는 각 경계를 따로 저장합니다. 경계를 바꿔도 현재 값은 그대로입니다. 최댓값이 최솟값보다 작으면 `stepBy()`는 값을 바꾸지 않습니다. XML의 `min`, `max`, `value`에는 −1,000,000부터 1,000,000까지의 정수를 지정할 수 있습니다.

**Returns**

`getMin()`과 `getMax()`는 각각 최솟값과 최댓값을 반환합니다. 두 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setValue`](#setvalue) · [`stepBy`](#stepby) · [예제](#examples)

## setStep

**Synopsis**

```cpp
#include <exux2.h>

void setStep(int32 v) noexcept;
int32 getStep() const noexcept;
```

**Arguments**

`v`는 한 단계의 크기입니다. 기본값은 `1`입니다.

**Library**

`libextk` → `libex2`

**Description**

XML의 `step`은 1부터 1,000,000까지 지정할 수 있습니다. C++에서 `setStep()`은 전달한 정수를 그대로 저장합니다. 저장한 값이 1보다 작으면 버튼, 방향키와 `stepBy()`는 단계 크기로 1을 사용합니다.

**Returns**

`setStep()`은 반환값이 없습니다. `getStep()`은 저장한 단계 크기를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`stepBy`](#stepby) · [`setValue`](#setvalue) · [예제](#examples)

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

포커스가 있을 때 왼쪽·아래쪽 방향키는 한 단계 줄이고 오른쪽·위쪽 방향키는 한 단계 늘립니다. `Home`은 최솟값, `End`는 최댓값을 선택합니다. 키 입력으로 값이 바뀌면 `Change`에 새 값을 전달합니다.

**Returns**

`setValue()`는 반환값이 없습니다. `getValue()`는 현재 저장된 값을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setMin`](#setmin) · [`stepBy`](#stepby) · [예제](#examples)

## setSuffix

**Synopsis**

```cpp
#include <exux2.h>

void setSuffix(const std::string& v);
const std::string& getSuffix() const noexcept;
```

**Arguments**

`v`는 숫자 뒤에 붙일 UTF-8 문자열입니다. 기본값은 빈 문자열입니다.

**Library**

`libextk` → `libex2`

**Description**

숫자와 단위 사이에 공백을 자동으로 넣지 않으므로 간격이 필요하면 `" rpm"`처럼 앞에 공백을 넣습니다. 단위를 바꿔도 저장한 숫자와 단계 크기는 그대로입니다.

**Returns**

`setSuffix()`는 반환값이 없습니다. `getSuffix()`는 저장한 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setValue`](#setvalue) · [`ExBasic::setFont`](ExBasic.md#setfont) · [예제](#examples)

## stepBy

**Synopsis**

```cpp
#include <exux2.h>

bool stepBy(int32 dir);
```

**Arguments**

`dir`에 `-1`을 전달하면 한 단계 줄이고 `1`을 전달하면 한 단계 늘립니다.

**Library**

`libextk` → `libex2`

**Description**

현재 값에 `dir × max(1, step)`을 더하고 결과를 최솟값과 최댓값 사이로 제한합니다. 값이 바뀌면 갱신을 요청하고 `ExEvent::Change`에 새 값을 전달합니다. 버튼을 누를 때와 반복 입력이 들어올 때 이 함수를 호출합니다.

**Returns**

값을 변경하면 `true`를 반환합니다. `dir`이 0이거나 최댓값이 최솟값보다 작거나 결과가 현재 값과 같으면 이벤트를 보내지 않고 `false`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setStep`](#setstep) · [`ExBasic::on`](ExBasic.md#on) · [예제](#examples)

## Examples

GUI 스레드에서 회전 속도를 50씩 조절하는 스핀 상자를 만듭니다.

```cpp
#include <exux2.h>

ExSpinBox* addSpeed(ExWidget& parent) {
    auto* speed = ExSpinBox::create(&parent);
    speed->setGeometry(16, 16, 208, 44);
    speed->setMax(1000);
    speed->setStep(50);
    speed->setValue(975);
    speed->setSuffix(" rpm");
    return speed;
}
```

처음에는 `975 rpm`이 보입니다. `speed->stepBy(1)`을 호출하면 최댓값인 `1000 rpm`이 표시되고 `true`를 반환합니다. 같은 호출을 반복하면 `false`를 반환합니다.
