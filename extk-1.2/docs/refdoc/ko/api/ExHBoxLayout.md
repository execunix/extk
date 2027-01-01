# ExHBoxLayout 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExHBoxLayout.md)

위젯을 한 줄에 가로로 배치합니다. 각 위젯의 최소 폭과 가중치에 따라 가로 공간을 나눕니다.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

기반 클래스는 [ExLayout](ExLayout.md)입니다.

[`apply`](#apply)

## apply

항목을 등록한 순서대로 왼쪽에서 오른쪽으로 배치합니다.

**Synopsis**

```cpp
#include <exux2.h>

void apply(ExRect bounds) const;
```

**Arguments**

- `bounds` — 자식 위젯의 부모를 기준으로 한 배치 영역입니다. 입력값은 복사합니다.

**Library**

`libexux` → `libex2`

**Description**

여백과 간격을 뺀 폭에서 각 항목의 최소 폭을 먼저 배정합니다. 남은 공간은 가중치에 비례해 나누고, 가중치가 모두 0이면 비워 둡니다. 최소 폭의 합이 가용 폭을 넘으면 각 항목의 최소 폭에 비례해 줄입니다. 각 항목은 안쪽 영역의 높이 전체를 사용합니다. 각 위젯의 `layout()` 콜백에서는 등록 목록을 바꾸지 않습니다.

예를 들어 여백과 간격을 뺀 폭이 101픽셀이고 최소 폭이 0인 두 항목의 가중치가 같으면 왼쪽부터 50픽셀과 51픽셀을 배정합니다. 먼저 배정한 정수 폭과 가중치를 뺀 나머지로 다음 항목의 폭을 계산합니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [예제](#examples)

## Examples

![208픽셀 안에서 Back은 80픽셀, 간격은 8픽셀, Next는 120픽셀을 차지합니다.](img/ExHBoxLayout.svg)

뒤로 버튼과 다음 버튼에 각각 40픽셀을 먼저 배정합니다. 남은 폭은 뒤로 버튼과 다음 버튼에 1대 2의 비율로 나눠 줍니다.

```cpp
#include <exux2.h>

void arrangeActions(ExButton& back, ExButton& next) {
    ExHBoxLayout row;
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    // 208 - 8 - 80 = 120을 1대 2로 나눠 최종 폭은 80과 120입니다.
    row.apply(ExRect(0, 0, 208, 40));
}
```

`back`은 `x = 0`에서 시작하고 폭은 80픽셀입니다. 8픽셀 간격을 두고 `next`는 `x = 88`에서 시작하며 폭은 120픽셀입니다. 두 버튼의 높이는 모두 40픽셀입니다.

[윈도우 크기별 PNG 저장 예제](README.md#examples) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exhboxlayout-클래스) · [API 색인](README.md)
