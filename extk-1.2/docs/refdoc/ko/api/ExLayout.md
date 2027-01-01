# ExLayout 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExLayout.md)

모든 레이아웃은 `ExLayout`의 공통 API로 배치할 위젯을 등록하고 바깥 여백과 위젯 사이의 간격을 설정합니다.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

[`setMargin`](#setmargin) · [`setSpacing`](#setspacing) · [`addWidget`](#addwidget)

## setMargin

배치 영역 네 변의 안쪽 여백을 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setMargin(int32 value) noexcept;
```

**Arguments**

- `value` — 각 변에서 뺄 픽셀 수입니다. 음수는 0으로 저장합니다.

**Library**

`libexux` → `libex2`

**Description**

기본값은 0입니다. `apply()`에서 각 축의 여백을 그 축 길이의 절반 이하로 제한합니다. 폭이나 높이가 음수인 입력은 먼저 0으로 보정합니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExHBoxLayout::apply`](ExHBoxLayout.md#apply) · [`ExStackLayout::apply`](ExStackLayout.md#apply) · [예제](#examples)

## setSpacing

인접한 항목 사이의 간격을 설정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setSpacing(int32 value) noexcept;
```

**Arguments**

- `value` — 픽셀 단위의 간격입니다. 음수는 0으로 저장합니다.

**Library**

`libexux` → `libex2`

**Description**

기본값은 0입니다. 가로와 세로 배치는 진행 방향에만 적용합니다. 격자는 열 사이와 행 사이에 같은 값을 쓰며, `setRowSpacing()`으로 행 간격만 바꿀 수 있습니다. 공간이 부족하면 간격을 줄입니다. 스택은 간격을 사용하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExGridLayout::setRowSpacing`](ExGridLayout.md#setrowspacing) · [예제](#examples)

## addWidget

다음 배치에 참여할 위젯을 목록 끝에 추가합니다.

**Synopsis**

```cpp
#include <exux2.h>

void addWidget(ExWidget* widget, int32 stretch = 1, int32 minimum = 0);
```

**Arguments**

- `widget` — 배치할 위젯입니다. `nullptr`이면 추가하지 않습니다.
- `stretch` — 남는 길이를 나누는 가중치입니다. 0이면 추가 공간을 받지 않습니다.
- `minimum` — 진행 방향으로 먼저 확보할 길이입니다. 단위는 픽셀입니다.

**Library**

`libexux` → `libex2`

**Description**

레이아웃은 위젯 포인터만 저장합니다. 레이아웃을 사용하는 동안 위젯의 수명을 유지해주세요. 위젯을 등록해도 부모에 연결하거나 즉시 배치하지 않습니다. 가중치나 최소 길이가 음수이면 0으로 보정합니다. 격자와 스택은 두 값을 모두 무시합니다.

등록한 위젯이 숨겨져 있어도 `apply()`의 배치 대상에 포함됩니다. 한 줄이나 한 열을 비율에 따라 나누려면 가로·세로 레이아웃을 사용합니다. 부모 크기가 바뀔 때 특정 가장자리의 여백을 유지하려면 [ExContainer와 앵커](ExBasic.md#setanchor)를 사용할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExWidget::init`](ExWidget.md#init) · [`ExHBoxLayout::apply`](ExHBoxLayout.md#apply) · [`ExVBoxLayout::apply`](ExVBoxLayout.md#apply) · [`ExGridLayout::apply`](ExGridLayout.md#apply) · [`ExStackLayout::apply`](ExStackLayout.md#apply) · [예제](#examples)

## Examples

![너비를 200에서 100으로 줄이면 두 칸이 64와 114에서 48과 30으로 줄어듭니다.](img/ExLayout.svg)

설정 행의 제목은 64픽셀로 유지하고 값 표시 영역에 남는 폭을 모두 줍니다. 두 최소 폭을 확보할 수 없으면 제목과 값이 함께 줄어듭니다.

```cpp
#include <exux2.h>

// 부모의 Ex_CbLayout에서 호출합니다. 좌우 여백 8, 간격 6을 뺀 폭을 씁니다.
void arrangeRow(ExWidget& label, ExWidget& value, int32 width) {
    ExHBoxLayout row;
    row.setMargin(8);
    row.setSpacing(6);
    row.addWidget(&label, 0, 64);
    row.addWidget(&value, 1, 40);
    row.apply(ExRect(0, 0, width, 48));
}
```

가로 여백 16픽셀과 간격 6픽셀을 먼저 뺍니다. 높이는 두 경우 모두 32픽셀입니다.

| 입력 폭 | 배치 가능한 폭 | 제목 폭 | 값 폭 |
| --- | --- | --- | --- |
| 200 | 178 | 64 | 114 |
| 100 | 78 | 48 | 30 |

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exlayout-클래스) · [API 색인](README.md)
