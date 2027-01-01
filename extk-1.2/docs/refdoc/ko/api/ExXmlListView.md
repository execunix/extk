# ExXmlListView 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExXmlListView.md)

XML의 `<ListView>`는 [ExBasic](ExBasic.md)을 상속한 `ExXmlListView`를 만듭니다. 이 위젯이 행 문자열을 보관하고 내부 [ExListView](ExListView.md)가 선택과 스크롤을 처리합니다.

[libex2/exux/exxmllistview.h](../../../../libex2/exux/exxmllistview.h) · [libex2/exux/exxmllistview.cpp](../../../../libex2/exux/exxmllistview.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setGeometry`](#setgeometry) · [`setItems`](#setitems) · [`setSelected`](#setselected) · [`view`](#view)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlListView* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libexux` → `libex2`

**Description**

일곱 행을 재사용하는 리스트뷰를 자식으로 초기화합니다. `Tab` 키로 이동할 때는 전체 리스트뷰가 하나의 포커스 대상입니다. 각 행과 스크롤 버튼은 포인터 입력을 받습니다.

**Returns**

`create()`는 새 `ExXmlListView`의 포인터를 반환합니다. 내부 위젯을 초기화하지 못하면 `nullptr`를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다. `uiClass()`는 `&ExXmlListView::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setItems`](#setitems) · [`view`](#view) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## setGeometry

**Synopsis**

```cpp
#include <exux2.h>

void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`x`와 `y`는 부모 기준 왼쪽 위 좌표이며 `w`와 `h`는 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libexux` → `libex2`

**Description**

외부 위젯의 위치와 크기를 정합니다. 너비나 높이가 내부 리스트뷰의 크기와 다르면 내부 리스트뷰를 부모 기준 `(0, 0)`에 같은 크기로 배치합니다. 테두리는 외부 위젯에서 그립니다.

**Returns**

반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`view`](#view) · [예제](#examples)

## setItems

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const std::string& v);
const std::string& getItems() const noexcept;
```

**Arguments**

`v`는 `|`로 행을 구분한 UTF-8 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

빈 문자열을 지정하면 모든 행을 지웁니다. `A||C`를 지정하면 두 번째 행의 내용이 빈 세 행을 만듭니다. 새 문자열로 내부 모델을 교체하고 스크롤 위치를 처음으로 되돌린 다음, 기억해 둔 선택 번호를 새 행 수에 맞춰 적용합니다.

행 수는 `view().getCount()`로, 개별 문자열은 [view().getItemText()](ExListView.md#getitemtext)로 확인합니다. 항목을 교체한 뒤에는 행 문자열의 포인터를 다시 받아야 합니다.

**Returns**

`setItems()`는 반환값이 없습니다. `getItems()`는 구분자를 포함한 원본 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setSelected`](#setselected) · [`view`](#view) · [예제](#examples)

## setSelected

**Synopsis**

```cpp
#include <exux2.h>

void setSelected(int32 v);
int32 getSelected() const noexcept;
```

**Arguments**

`v`는 0부터 시작하는 항목 번호입니다. `-1`로 선택을 해제합니다.

**Library**

`libexux` → `libex2`

**Description**

행이 없으면 지정한 번호를 기억합니다. 행이 있으면 번호를 `-1`부터 마지막 번호 사이로 조정하고 선택한 행이 보이도록 스크롤합니다. 선택된 행이 있을 때 `setSelected(-1)`을 호출하면 모델을 다시 연결해 선택을 해제하고 스크롤 위치를 처음으로 되돌립니다.

`setSelected()`는 `ExEvent::Change`를 보내지 않습니다. 사용자가 다른 행을 선택하거나 내부 리스트뷰의 [setSelect()](ExListView.md#setselect)로 선택을 바꾸면 새 번호를 `ExEvent::Change`로 전달합니다. 행이 있을 때 `view().setSelect(-1)`은 첫 행을 선택하므로 선택 해제에는 `setSelected(-1)`을 사용합니다.

**Returns**

`setSelected()`는 반환값이 없습니다. `getSelected()`는 선택한 번호를 반환합니다. 항목이 없거나 선택하지 않았으면 `-1`을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`view`](#view) · [`ExBasic::on`](ExBasic.md#on) · [예제](#examples)

## view

**Synopsis**

```cpp
#include <exux2.h>

ExListView& view() noexcept;
const ExListView& view() const noexcept;
```

**Arguments**

인자가 없습니다.

**Library**

`libexux` → `libex2`

**Description**

행 단위로 스크롤하려면 `view().scrollBy()`를 호출합니다. 내부 리스트뷰의 모델은 `ExXmlListView`가 관리합니다. 행을 바꿀 때는 [setItems()](#setitems)를 사용하고 내부 리스트뷰를 별도로 파괴하지 않습니다.

**Returns**

내부 리스트뷰의 참조를 반환합니다. 상수 객체에서는 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::scrollBy`](ExListView.md#scrollby) · [`setSelected`](#setselected) · [예제](#examples)

## Examples

GUI 스레드에서 항목보다 선택 번호를 먼저 지정합니다.

```cpp
#include <exux2.h>

ExXmlListView* addChannels(ExWidget& parent) {
    auto* channels = ExXmlListView::create(&parent);
    if (!channels) return nullptr;
    channels->setGeometry(8, 8, 220, 224);
    channels->setSelected(7);
    channels->setItems("A|B|C|D|E|F|G|H");
    return channels;
}
```

생성에 성공하면 마지막 행 `H`가 선택되고 `view().getOffset()`은 `1`입니다. `setSelected(-1)`을 호출하면 첫 행 `A`가 다시 보입니다.
