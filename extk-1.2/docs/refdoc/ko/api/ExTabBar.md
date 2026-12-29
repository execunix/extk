# ExTabBar 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTabBar.md)

[ExBasic](ExBasic.md)을 상속한 `ExTabBar`는 너비가 같은 탭을 한 줄에 표시합니다. XML 태그는 `<TabBar>`입니다. 탭을 선택할 때 보여 줄 화면은 앱에서 정합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setItems`](#setitems) · [`setSelected`](#setselected)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExTabBar() noexcept;
static ExTabBar* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libextk` → `libex2`

**Description**

생성 직후 항목 수는 0이고 저장된 선택 번호는 `0`입니다. [setItems()](#setitems)로 처음에 비어 있지 않은 목록을 지정하면 첫 탭을 강조합니다.

**Returns**

`create()`는 새 `ExTabBar`의 포인터를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다. `uiClass()`는 `&ExTabBar::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setItems`](#setitems) · [`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## setItems

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const std::string& v);
const std::string& getItems() const noexcept;
int32 getItemCount() const noexcept;
std::string getItem(int32 index) const;
```

**Arguments**

`v`는 `|`로 구분한 탭 제목 문자열입니다. `index`는 0부터 시작하는 항목 번호입니다.

**Library**

`libextk` → `libex2`

**Description**

빈 문자열을 지정하면 항목이 모두 사라집니다. `A||C|`처럼 구분자를 연달아 쓰거나 마지막에 붙이면 빈 항목도 보존하므로 이 예에서는 항목이 네 개입니다. 목록을 교체하면 선택 번호를 `-1`부터 마지막 번호 사이로 조정합니다. 목록을 비우면 `-1`이 되며 다시 제목을 넣어도 선택은 해제된 상태로 남습니다.

**Returns**

`setItems()`는 반환값이 없습니다. `getItems()`는 저장한 문자열의 상수 참조를, `getItemCount()`는 항목 수를 반환합니다. `getItem()`은 항목을 복사해 반환하며 번호가 범위를 벗어나면 빈 문자열을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setSelected`](#setselected) · [예제](#examples)

## setSelected

**Synopsis**

```cpp
#include <exux2.h>

void setSelected(int32 v);
int32 getSelected() const noexcept;
```

**Arguments**

`v`는 0부터 시작하는 탭 번호입니다. `-1`로 선택을 해제합니다.

**Library**

`libextk` → `libex2`

**Description**

`setSelected()`는 전달한 값을 그대로 저장하고 갱신을 요청합니다. 유효한 탭 번호가 아니면 강조된 탭이 없습니다. 코드에서 값을 지정할 때는 `ExEvent::Change`를 보내지 않습니다.

사용자가 다른 탭을 누르거나 키로 선택을 바꾸면 새 번호를 `ExEvent::Change`로 전달합니다. 왼쪽·아래쪽 방향키는 번호를 줄이고 오른쪽·위쪽 방향키는 번호를 늘립니다. `Home`은 첫 탭, `End`는 마지막 탭으로 이동합니다.

**Returns**

`getSelected()`는 저장된 번호를 반환합니다. `setSelected()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setItems`](#setitems) · [`ExBasic::on`](ExBasic.md#on) · [예제](#examples)

## Examples

GUI 스레드에서 탭 세 개를 배치하고 선택 변경 처리기를 등록합니다.

```cpp
#include <exux2.h>

ExTabBar* addTabs(ExWidget& parent) {
    auto* tabs = ExTabBar::create(&parent);
    tabs->setGeometry(8, 8, 300, 36);
    tabs->setItems("Input|Output|Status");
    tabs->setSelected(1);
    tabs->on(ExEvent::Change, [tabs](ExBasic&, int32 index) {
        tabs->setFg(index == 2 ? 0xff008060U : 0U);
    });
    return tabs;
}
```

처음에는 `Output`을 강조합니다. `Status`를 누르면 처리기가 번호 `2`를 받아 선택하지 않은 탭의 글자색을 바꿉니다.
