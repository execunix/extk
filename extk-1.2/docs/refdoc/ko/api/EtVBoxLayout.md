# EtVBoxLayout API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/EtVBoxLayout.md)

세로로 배치하며 최소 높이와 가중치로 각 항목의 높이를 정합니다.

[libextk/etlayout.h](../../../../libextk/etlayout.h) · [libextk/etlayout.cpp](../../../../libextk/etlayout.cpp)

기반 클래스는 [EtLayout](EtLayout.md)입니다.

[`apply`](#apply)

## apply

항목을 등록한 순서대로 위에서 아래로 배치합니다.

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

여백과 간격을 뺀 높이에서 최소 길이를 먼저 배정한 다음, 남은 픽셀을 가중치 비율로 나눕니다. 가중치가 모두 0이면 여분을 비워 둡니다. 최소 길이의 합조차 들어가지 않으면 최소 길이에 비례해 줄입니다. 각 항목은 안쪽 영역의 폭 전체를 사용합니다. 각 위젯의 `layout()`을 호출하므로 그 콜백에서 등록 목록을 바꾸지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`EtLayout::addWidget`](EtLayout.md#addwidget) · [`EtLayout::setMargin`](EtLayout.md#setmargin) · [`EtLayout::setSpacing`](EtLayout.md#setspacing) · [`ExWidget::layout`](ExWidget.md#layout) · [예제](#examples)

## Examples

![높이가 120이면 제목과 본문이 32와 84, 높이가 64이면 24와 36픽셀을 차지합니다.](img/EtVBoxLayout.svg)

제목에 32픽셀을 배정하고 본문이 나머지 높이를 쓰게 합니다. `ExWindow`의 배치 콜백에서 두 위젯의 부모를 기준으로 `content`를 전달합니다.

```cpp
#include <et.h>

void arrangePage(ExWidget& title, ExWidget& body, ExRect content) {
    EtVBoxLayout page;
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

[test.cpp](../../../../libextk/tests/test.cpp) · [페이지 처음](#etvboxlayout-api) · [API 색인](README.md)
