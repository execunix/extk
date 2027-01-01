# ExListBox 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExListBox.md)

리스트뷰에서 행을 누르면 그 행이 선택됩니다. 위아래로 드래그하면 리스트뷰가 스크롤됩니다. `ExListBox`는 [ExBasic](ExBasic.md)을 상속하며 XML의 `<ListBox>`에 대응합니다. 스크롤 위치는 픽셀 단위입니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setGeometry`](#setgeometry) · [`setItems`](#setitems) · [`setSelected`](#setselected) · [`setItemHeight`](#setitemheight) · [`scrollTo`](#scrollto)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExListBox() noexcept;
static ExListBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libexux` → `libex2`

**Description**

초기 상태는 행이 없고 선택 번호는 `-1`, 스크롤 위치는 `0`입니다. 한 위젯에서 보이는 행을 직접 그립니다. 별도 데이터 모델과 재사용할 행 위젯이 필요하면 [ExListView](ExListView.md)를 사용합니다.

**Returns**

`create()`는 새 `ExListBox`의 포인터를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다. `uiClass()`는 `&ExListBox::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setGeometry`](#setgeometry) · [`setItems`](#setitems) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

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

첫 배치 전처럼 기존 높이가 0 이하이면 새 영역에서 선택한 행이 보이도록 스크롤합니다. 이후 크기를 바꾸면 스크롤 위치를 새 범위 안으로 조정합니다. 현재 선택을 다시 화면에 맞추려면 [ensureVisible()](#scrollto)을 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`scrollTo`](#scrollto) · [예제](#examples)

## setItems

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const std::string& v);
const std::string& getItems() const noexcept;
int32 getItemCount() const noexcept;
std::string getItem(int32 index) const;
std::string getSelectedText() const;
```

**Arguments**

`v`는 `|`로 구분한 행 문자열입니다. `index`는 0부터 시작하는 항목 번호입니다.

**Library**

`libexux` → `libex2`

**Description**

빈 문자열을 지정하면 항목이 모두 사라집니다. `A||C|`처럼 구분자를 연달아 쓰거나 마지막에 붙이면 빈 항목도 보존하므로 이 예에서는 항목이 네 개입니다. 행을 바꾸면 선택 번호를 `-1`부터 마지막 번호 사이로 조정하고 선택한 행이 보이도록 스크롤합니다.

스크롤할 때 위아래에 일부만 보이는 행까지 고려해 글자 배치를 보관합니다. `setItems()`를 호출하면 저장한 배치를 비웁니다. [ExListView](ExListView.md#clearrowcache)와 마찬가지로 UTF-8로 4,096바이트가 넘는 문구는 매번 전체를 배치합니다. 같은 항목의 문구, 글꼴, 크기와 글꼴 등록 상태가 같으면 저장한 배치를 재사용합니다. 스크롤로 행이 이동하거나 선택 색상만 바뀌면 새 위치와 색상으로 그립니다.

**Returns**

`setItems()`는 반환값이 없습니다. `getItems()`는 저장한 문자열의 상수 참조를, `getItemCount()`는 항목 수를 반환합니다. `getItem()`은 항목을 복사해 반환하며 번호가 범위를 벗어나면 빈 문자열을 반환합니다. `getSelectedText()`는 선택한 항목의 문자열을 반환하고 선택이 없으면 빈 문자열을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setSelected`](#setselected) · [`scrollTo`](#scrollto) · [예제](#examples)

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

행이 아직 없으면 지정한 번호를 기억했다가 [setItems()](#setitems)에서 적용합니다. 행이 있으면 번호를 `-1`부터 마지막 번호 사이로 조정합니다. `setSelected()`는 선택한 행을 보이게 하며 이벤트는 보내지 않습니다.

다른 행을 누르면 `ExEvent::Change`로 행 번호를 전달합니다. 처리기가 위젯을 파괴하지 않았다면 이어서 `ExEvent::Click`으로 같은 번호를 전달합니다. 같은 행을 다시 누르면 `Click`만 전달합니다. 위아래 방향키로 선택을 바꾸고 `Enter`나 스페이스바로 선택한 행을 실행할 수 있습니다.

**Returns**

`setSelected()`는 반환값이 없습니다. `getSelected()`는 선택한 번호를 반환합니다. 항목이 없거나 선택하지 않았으면 `-1`을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setItems`](#setitems) · [`ExBasic::on`](ExBasic.md#on) · [예제](#examples)

## setItemHeight

**Synopsis**

```cpp
#include <exux2.h>

void setItemHeight(int32 v);
int32 getItemHeight() const noexcept;
```

**Arguments**

`v`는 한 행의 높이입니다. 픽셀 단위로 지정하며 기본값 `0`은 자동입니다.

**Library**

`libexux` → `libex2`

**Description**

음수는 `0`으로 저장합니다. 자동 설정에서는 글꼴 픽셀 크기의 두 배를 반올림한 값과 8픽셀 중 큰 값을 사용합니다. 높이를 바꾸면 선택한 행이 보이도록 스크롤합니다.

**Returns**

`getItemHeight()`는 저장한 설정값을 반환하므로 자동일 때는 `0`입니다. `setItemHeight()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`scrollTo`](#scrollto) · [`ExBasic::setFont`](ExBasic.md#setfont) · [예제](#examples)

## scrollTo

**Synopsis**

```cpp
#include <exux2.h>

void scrollTo(int32 y);
int32 getScroll() const noexcept;
void ensureVisible(int32 index);
```

**Arguments**

`y`는 내용 맨 위에서부터의 픽셀 거리이고 `index`는 0부터 시작하는 행 번호입니다.

**Library**

`libexux` → `libex2`

**Description**

`scrollTo()`는 위치를 0부터 최대 스크롤 거리 사이로 제한합니다. 표시 높이는 테두리를 뺀 안쪽 높이입니다. `ensureVisible()`은 지정한 행을 보이게 하는 데 필요한 거리만큼만 이동합니다. 행 번호가 잘못되었거나 위젯 높이가 0 이하면 이동하지 않습니다. 두 함수 모두 선택을 유지합니다.

**Returns**

`getScroll()`은 현재 범위 안의 픽셀 위치를 반환합니다. 나머지 두 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setGeometry`](#setgeometry) · [`setItemHeight`](#setitemheight) · [`setSelected`](#setselected) · [예제](#examples)

## Examples

GUI 스레드에서 마지막 행을 먼저 선택하고 두 행이 보이도록 배치합니다.

```cpp
#include <exux2.h>

ExListBox* addPorts(ExWidget& parent) {
    auto* ports = ExListBox::create(&parent);
    ports->setBorderWidth(0);
    ports->setItemHeight(24);
    ports->setItems("Port A|Port B|Port C|Port D");
    ports->setSelected(3);
    ports->setGeometry(12, 12, 180, 48);
    return ports;
}
```

스크롤 위치는 48픽셀이고 `Port C`와 `Port D`가 보입니다. `scrollTo(0)`으로 처음 두 행을 표시해도 `getSelectedText()`는 `Port D`를 반환합니다.
