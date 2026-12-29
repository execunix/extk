# ExStackLayout 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExStackLayout.md)

여러 페이지를 같은 영역에 배치합니다. 한 페이지만 표시하려면 `setCurrentIndex()`로 페이지를 선택합니다.

[libex2/exux/exlayout.h](../../../../libex2/exux/exlayout.h) · [libex2/exux/exlayout.cpp](../../../../libex2/exux/exlayout.cpp)

기반 클래스는 [ExLayout](ExLayout.md)입니다.

[`apply`](#apply) · [`setCurrentIndex`](#setcurrentindex)

## apply

모든 페이지를 같은 영역에 겹쳐 배치합니다.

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

숨겨진 위젯을 포함한 모든 위젯에 `layout()`을 호출하고 여백 안쪽의 같은 사각형을 전달합니다. 각 페이지의 표시 플래그는 그대로 유지합니다. 한 페이지만 표시하려면 `setCurrentIndex()`를 따로 호출합니다.

화면 크기가 바뀔 때는 `apply()`만 다시 호출하면 숨겨진 페이지의 크기도 바뀌고 현재 페이지는 유지됩니다. 페이지를 바꾸려면 [setCurrentIndex()](#setcurrentindex)의 반환값을 확인한 뒤 앱에서 선택 인덱스를 갱신합니다.

**Returns**

반환값이 없습니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExStackLayout::setCurrentIndex`](ExStackLayout.md#setcurrentindex) · [`ExLayout::setMargin`](ExLayout.md#setmargin) · [`ExLayout::addWidget`](ExLayout.md#addwidget) · [예제](#examples)

## setCurrentIndex

선택한 페이지만 표시하고 나머지 페이지를 숨깁니다.

**Synopsis**

```cpp
#include <exux2.h>

bool setCurrentIndex(int32 index) const;
```

**Arguments**

- `index` — `addWidget()`으로 등록한 순서에 따른 0부터 시작하는 인덱스입니다.

**Library**

`libextk` → `libex2`

**Description**

범위를 먼저 확인한 뒤 각 위젯의 `setVisible()`을 호출합니다. 선택한 포인터와 같은 위젯만 표시 요청을 받습니다. 배치 영역과 선택 인덱스는 따로 저장하지 않습니다.

**Returns**

유효한 인덱스로 표시를 요청하면 `true`입니다. 음수이거나 항목 수 이상이면 아무것도 바꾸지 않고 `false`입니다.

**Classification**

레이아웃. 위젯을 배치하거나 표시할 때는 GUI 스레드에서 호출합니다.

**See also**

[`ExStackLayout::apply`](ExStackLayout.md#apply) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## Examples

![인덱스 1로 바꾸면 목록 대신 상세 화면이 보입니다. 잘못된 인덱스 2는 선택을 유지합니다.](img/ExStackLayout.svg)

같은 부모에 연결된 목록과 상세 화면을 전환합니다. 두 페이지가 같은 영역에 배치되므로 윈도우 크기가 바뀌면 새 `bounds`와 현재 인덱스를 함께 전달합니다.

```cpp
#include <exux2.h>

bool switchPage(ExWidget& list, ExWidget& detail, ExRect bounds, int32 index) {
    ExStackLayout stack;
    stack.addWidget(&list);
    stack.addWidget(&detail);
    stack.apply(bounds);
    return stack.setCurrentIndex(index);  // 목록은 0, 상세 화면은 1
}
```

인덱스 `1`을 넘기면 상세 화면만 보입니다. 이어서 `2`를 넘기면 `false`를 반환하고 상세 화면이 계속 보입니다. `apply()`가 먼저 실행되므로 두 페이지의 영역은 이미 새 `bounds`에 맞춰져 있습니다.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exstacklayout-클래스) · [API 색인](README.md)
