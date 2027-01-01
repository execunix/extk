# ExProgressBar 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExProgressBar.md)

작업이 진행되면 완료한 비율만큼 막대가 왼쪽부터 채워집니다. `ExProgressBar`는 [ExBasic](ExBasic.md)을 상속합니다. 사용자가 직접 값을 조절하는 화면에는 [ExSlider](ExSlider.md)를 사용합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setMin`](#setmin) · [`setValue`](#setvalue)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExProgressBar() noexcept;
static ExProgressBar* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libexux` → `libex2`

**Description**

XML의 `<ProgressBar>`에 대응합니다. 이 위젯은 읽기 전용이며 XML 이벤트를 제공하지 않습니다. 활성 상태에서 전경색을 지정하면 그 색으로 진행 부분을 채웁니다. 전경색이 `0`이면 테마의 강조색을 사용합니다.

`create()`로 만든 위젯은 [setGeometry()](ExBasic.md#setgeometry)로 위치와 크기를 정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출하면 됩니다.

**Returns**

`create()`는 새로 할당한 `ExProgressBar` 객체의 포인터를 반환합니다. `uiClass()`는 `&ExProgressBar::klass`를 반환합니다.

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

`libexux` → `libex2`

**Description**

두 함수는 각 경계를 따로 저장합니다. 경계를 바꿔도 현재 값은 그대로입니다. 최댓값이 최솟값 이하면 채워진 부분이 보이지 않습니다. XML의 `min`, `max`, `value`에는 −1,000,000부터 1,000,000까지의 정수를 지정할 수 있습니다.

**Returns**

`getMin()`과 `getMax()`는 각각 최솟값과 최댓값을 반환합니다. 두 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setValue`](#setvalue) · [`ExBasic::setBg`](ExBasic.md#setbg) · [예제](#examples)

## setValue

**Synopsis**

```cpp
#include <exux2.h>

void setValue(int32 v);
int32 getValue() const noexcept;
```

**Arguments**

`v`는 저장할 정수입니다. 초깃값은 `0`입니다.

**Library**

`libexux` → `libex2`

**Description**

`setValue()`는 범위를 벗어난 값도 그대로 저장하고 갱신을 요청합니다. `ExEvent::Change`는 보내지 않습니다.

최댓값이 최솟값보다 크면 `(value - min) / (max - min)`으로 채울 비율을 계산합니다. 그릴 때 이 비율을 0부터 1까지로 제한합니다. 범위가 0부터 100일 때 120을 지정하면 막대가 가득 차고 `getValue()`는 120을 반환합니다.

**Returns**

`setValue()`는 반환값이 없습니다. `getValue()`는 현재 저장된 값을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setMin`](#setmin) · [ExSlider](ExSlider.md) · [예제](#examples)

## Examples

GUI 스레드에서 파일 8개 중 3개를 복사한 상태를 표시합니다.

```cpp
#include <exux2.h>

ExProgressBar* addCopyProgress(ExWidget& parent) {
    auto* bar = ExProgressBar::create(&parent);
    bar->setGeometry(16, 16, 240, 12);
    bar->setMax(8);
    bar->setValue(3);
    return bar;
}
```

처음에는 막대의 37.5%가 채워집니다. 다음 파일을 복사한 뒤 GUI 스레드에서 `bar->setValue(4)`를 호출하면 절반이 채워집니다.
