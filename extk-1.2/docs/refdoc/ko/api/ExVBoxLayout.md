# ExVBoxLayout 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExVBoxLayout.md)

위젯을 한 열에 세로로 배치합니다. 각 위젯의 최소 높이와 가중치에 따라 세로 공간을 나눕니다.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

기반 클래스는 [ExLayout](ExLayout.md)입니다.

[`apply`](#apply)

## apply

항목을 등록한 순서대로 위에서 아래로 배치합니다.

**Synopsis**

```cpp
#include <exux2.h>

void apply(ExRect bounds) const;
```

**Arguments**

- `bounds` — 자식 위젯의 부모를 기준으로 한 배치 영역입니다. 입력값은 복사합니다.

**Library**

`libextk` → `libex2`

**Description**

여백과 간격을 뺀 높이에서 각 항목의 최소 높이를 먼저 배정합니다. 남은 공간은 가중치에 비례해 나누고, 가중치가 모두 0이면 비워 둡니다. 최소 높이의 합이 가용 높이를 넘으면 각 항목의 최소 높이에 비례해 줄입니다. 각 항목은 안쪽 영역의 폭 전체를 사용합니다. 각 위젯의 `layout()` 콜백에서는 등록 목록을 바꾸지 않습니다.

최소 높이의 합이 120픽셀인 두 항목에 각각 80픽셀과 40픽셀을 요청했는데 가용 높이가 90픽셀이라면, 가중치와 관계없이 위에서부터 60픽셀과 30픽셀을 배정합니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [예제](#examples)

## Examples

![높이가 120이면 제목과 본문이 32와 84, 높이가 64이면 24와 36픽셀을 차지합니다.](img/ExVBoxLayout.svg)

제목에 32픽셀을 배정하고 본문이 나머지 높이를 쓰게 합니다. `ExWindow`의 배치 콜백에서 두 위젯의 부모를 기준으로 `content`를 전달합니다.

```cpp
#include <exux2.h>

void arrangePage(ExWidget& title, ExWidget& body, ExRect content) {
    ExVBoxLayout page;
    page.setSpacing(4);
    page.addWidget(&title, 0, 32);
    page.addWidget(&body, 1, 48);
    page.apply(content);
}
```

`arrangePage(title, body, ExRect(8, 12, 240, 120))`을 호출하면 제목은 `y = 12`에서 시작하고 본문은 `y = 48`에서 시작합니다. 높이를 64로 줄이면 간격 4를 제외한 60픽셀을 두 최소 높이의 비율로 나눕니다.

| 입력 높이 | 제목 높이 | 간격 | 본문 높이 |
| --- | --- | --- | --- |
| 120 | 32 | 4 | 84 |
| 64 | 24 | 4 | 36 |

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exvboxlayout-클래스) · [API 색인](README.md)
