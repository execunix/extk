# EtHBoxLayout API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/EtHBoxLayout.md)

가로로 배치하며 최소 폭과 가중치로 각 항목의 폭을 정합니다.

[libextk/etlayout.h](../../../../libextk/etlayout.h) · [libextk/etlayout.cpp](../../../../libextk/etlayout.cpp)

기반 클래스는 [EtLayout](EtLayout.md)입니다.

[`apply`](#apply)

## apply

항목을 등록한 순서대로 왼쪽에서 오른쪽으로 배치합니다.

**Synopsis**

```cpp
#include <et.h>

void apply(ExRect bounds) const;
```

**Arguments**

- `bounds` — 자식 위젯의 부모를 기준으로 한 배치 영역입니다. 입력값은 복사합니다.

**Library**

`libextk` → `libex2`

**Description**

여백과 간격을 뺀 폭에서 최소 길이를 먼저 배정한 다음, 남은 픽셀을 가중치 비율로 나눕니다. 가중치가 모두 0이면 여분을 비워 둡니다. 최소 길이의 합조차 들어가지 않으면 최소 길이에 비례해 줄입니다. 각 항목은 안쪽 영역의 높이 전체를 사용합니다. 각 위젯의 `layout()`을 호출하므로 그 콜백에서 등록 목록을 바꾸지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`EtLayout::addWidget`](EtLayout.md#addwidget) · [`EtLayout::setMargin`](EtLayout.md#setmargin) · [`EtLayout::setSpacing`](EtLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [예제](#examples)

## Examples

![208픽셀 안에서 Back은 80픽셀, 간격은 8픽셀, Next는 120픽셀을 차지합니다.](img/EtHBoxLayout.svg)

뒤로 버튼과 다음 버튼에 각각 40픽셀을 먼저 확보하고, 남는 폭을 다음 버튼에 두 배로 배분합니다.

```cpp
#include <et.h>

void arrangeActions(EtButton& back, EtButton& next) {
    EtHBoxLayout row;
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    // 208 - 8 - 80 = 120을 1대 2로 나눠 최종 폭은 80과 120입니다.
    row.apply(ExRect(0, 0, 208, 40));
}
```

`back`은 `x = 0`에서 시작해 80픽셀을 차지합니다. 8픽셀을 띄운 뒤 `next`는 `x = 88`에서 시작해 120픽셀을 차지합니다. 두 버튼의 높이는 모두 40픽셀입니다.

[윈도우 크기별 PNG 저장 예제](README.md#examples) · [test.cpp](../../../../libextk/tests/test.cpp) · [페이지 처음](#ethboxlayout-api) · [API 색인](README.md)
