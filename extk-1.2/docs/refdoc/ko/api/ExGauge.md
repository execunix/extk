# ExGauge 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExGauge.md)

[ExBasic](ExBasic.md)을 상속한 `ExGauge`는 270도 원호와 가운데 숫자로 측정값을 표시합니다. XML에서는 `<Gauge>`를 사용합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setValue`](#setvalue) · [`setThickness`](#setthickness) · [`setSuffix`](#setsuffix)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExGauge() noexcept;
static ExGauge* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libexux` → `libex2`

**Description**

초기 범위는 0부터 100까지이고 값은 0입니다. 사용자는 게이지를 직접 조작할 수 없습니다. 입력 처리기나 타이머에서 [setValue()](#setvalue)로 값을 바꿉니다. 너비와 높이 중 작은 쪽이 8픽셀 미만이면 테두리와 배경만 그립니다.

**Returns**

`create()`는 새 `ExGauge`의 포인터를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다. `uiClass()`는 `&ExGauge::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`setValue`](#setvalue) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## setValue

**Synopsis**

```cpp
#include <exux2.h>

void setMin(int32 v);
int32 getMin() const noexcept;
void setMax(int32 v);
int32 getMax() const noexcept;
void setValue(int32 v);
int32 getValue() const noexcept;
```

**Arguments**

`v`는 각 함수에 지정하는 최솟값, 최댓값 또는 현재 값입니다.

**Library**

`libexux` → `libex2`

**Description**

현재 값이 최솟값 이하면 색을 채우지 않고 최댓값 이상이면 원호 전체를 채웁니다. 최댓값이 최솟값 이하면 빈 원호만 표시합니다. 범위를 바꿔도 저장한 값과 중앙에 표시하는 숫자는 그대로입니다.

**Returns**

조회 함수는 각각 저장한 최솟값, 최댓값, 현재 값을 반환합니다. 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setThickness`](#setthickness) · [`setSuffix`](#setsuffix) · [예제](#examples)

## setThickness

**Synopsis**

```cpp
#include <exux2.h>

void setThickness(int32 v);
int32 getThickness() const noexcept;
```

**Arguments**

`v`는 원호의 두께입니다. 픽셀 단위로 지정하며 기본값 `0`은 자동입니다.

**Library**

`libexux` → `libex2`

**Description**

양수이면 그 두께를 사용합니다. 자동 설정에서는 짧은 변의 9%를 반올림해 최소 4픽셀로 그립니다. 활성 상태에서 `setFg()`로 채운 부분의 색을 지정합니다. 색 값이 0이면 테마의 강조색을 사용합니다.

**Returns**

`getThickness()`는 저장한 설정값을 반환하므로 자동 설정에서는 `0`입니다. `setThickness()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setValue`](#setvalue) · [`ExBasic::setBg`](ExBasic.md#setbg) · [예제](#examples)

## setSuffix

**Synopsis**

```cpp
#include <exux2.h>

void setSuffix(const std::string& v);
const std::string& getSuffix() const noexcept;
```

**Arguments**

`v`는 숫자 뒤에 붙일 UTF-8 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

숫자와 단위 사이에 공백이 필요하면 `" rpm"`처럼 문자열 앞에 공백을 넣습니다. 기본값은 빈 문자열입니다.

**Returns**

`getSuffix()`는 저장한 문자열의 상수 참조를 반환합니다. `setSuffix()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setValue`](#setvalue) · [예제](#examples)

## Examples

기본 글꼴을 준비한 뒤 GUI 스레드에서 부하 게이지를 만듭니다.

```cpp
#include <exux2.h>

ExGauge* addLoad(ExWidget& parent) {
    auto* gauge = ExGauge::create(&parent);
    gauge->setGeometry(12, 12, 140, 140);
    gauge->setMin(0);
    gauge->setMax(100);
    gauge->setThickness(10);
    gauge->setSuffix("%");
    gauge->setValue(75);
    return gauge;
}
```

원호의 4분의 3이 채워지고 가운데에 `75%`가 표시됩니다. `setValue(120)`을 호출하면 원호가 모두 채워지고 숫자는 `120%`로 바뀝니다.
