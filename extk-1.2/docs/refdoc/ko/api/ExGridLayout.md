# ExGridLayout 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExGridLayout.md)

열 수를 지정하면 위젯을 순서대로 배치하고 필요한 행 수를 계산합니다.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

기반 클래스는 [ExLayout](ExLayout.md)입니다.

[`ExGridLayout`](#exgridlayout) · [`setRowSpacing`](#setrowspacing) · [`apply`](#apply)

## ExGridLayout

열 수가 고정된 격자를 만듭니다.

**Synopsis**

```cpp
#include <exux2.h>

explicit ExGridLayout(int32 columns) noexcept;
```

**Arguments**

- `columns` — 한 행의 최대 항목 수입니다. 1보다 작으면 1열로 만듭니다.

**Library**

`libextk` → `libex2`

**Description**

행 수는 배치할 때 항목 수와 열 수로 계산합니다. 마지막 행이 덜 채워져도 다른 행과 같은 열 너비를 사용합니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExGridLayout::apply`](ExGridLayout.md#apply) · [예제](#examples)

## setRowSpacing

행 사이의 세로 간격을 따로 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setRowSpacing(int32 value) noexcept;
```

**Arguments**

- `value` — 행 사이의 픽셀 수입니다. 음수는 0으로 보정합니다.

**Library**

`libextk` → `libex2`

**Description**

처음에는 `setSpacing()`이 두 축에 모두 적용됩니다. 행 간격을 한 번 지정한 뒤부터 `setSpacing()`은 열 간격만 바꿉니다. 행이 하나면 세로 간격이 없습니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExLayout::setSpacing`](ExLayout.md#setspacing) · [`ExGridLayout::apply`](ExGridLayout.md#apply) · [예제](#examples)

## apply

위젯을 왼쪽 위부터 한 행씩 균등한 칸에 배치합니다.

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

여백과 간격을 제외한 영역을 열 수와 행 수에 맞춰 나눕니다. 각 경계의 누적 위치를 정수로 계산하므로 칸별 크기는 최대 1픽셀 차이가 납니다. 항목마다 `layout()`을 호출하며 항목이 없으면 아무 작업도 하지 않습니다.

예를 들어 간격과 여백을 제외한 폭이 100픽셀이고 열이 세 개이면 왼쪽부터 33, 33, 34픽셀씩 배정합니다. 마지막 행에 항목이 하나만 남아도 첫 열의 폭은 33픽셀입니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExGridLayout::ExGridLayout`](ExGridLayout.md#exgridlayout) · [`ExGridLayout::setRowSpacing`](ExGridLayout.md#setrowspacing) · [`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExWidget::layout`](ExWidget.md#layout) · [예제](#examples)

## Examples

![80 × 40 크기의 키를 행 순서대로 배치합니다. 마지막 행에서는 첫 번째 열만 채웁니다.](img/ExGridLayout.svg)

같은 부모에 초기화한 키 10개를 3열로 배치합니다. 마지막 행에서 빈 두 칸을 남겨 첫 번째 열의 키가 위쪽 행과 정렬되도록 합니다.

```cpp
#include <exux2.h>

void arrangeKeypad(ExButton (&keys)[10], ExRect bounds) {
    ExGridLayout grid(3);
    grid.setMargin(4);
    grid.setSpacing(6);
    grid.setRowSpacing(8);
    for (auto& key : keys) grid.addWidget(&key);
    grid.apply(bounds);  // 마지막 키는 네 번째 행의 첫 칸에 놓입니다.
}
```

`arrangeKeypad(keys, ExRect(0, 0, 260, 192))`를 호출하면 열 너비는 `(260 − 8 − 12) / 3 = 80`, 행 높이는 `(192 − 8 − 24) / 4 = 40`입니다. `keys[0]`은 `(4, 4)`, `keys[9]`는 `(4, 148)`에서 시작합니다.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exgridlayout-클래스) · [API 색인](README.md)
