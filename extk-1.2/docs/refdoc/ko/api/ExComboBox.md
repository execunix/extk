# ExComboBox 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExComboBox.md)

콤보 상자를 누르면 선택할 수 있는 항목이 팝업에 나타납니다. 선택을 확정하면 콤보 상자에 항목 이름이 표시됩니다. `ExComboBox`는 [ExBasic](ExBasic.md)을 상속하며 XML의 `<ComboBox>`에 대응합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setItems`](#setitems) · [`setSelected`](#setselected) · [`setPlaceholder`](#setplaceholder) · [`setMaxVisible`](#setmaxvisible) · [`open`](#open)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExComboBox();
static ExComboBox* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libexux` → `libex2`

**Description**

처음에는 팝업이 닫혀 있고 선택 번호는 `-1`입니다. 항목을 넣고 [setGeometry()](ExBasic.md#setgeometry)로 상자의 크기를 지정합니다. 위젯을 파괴하면 열려 있던 팝업도 닫힙니다.

**Returns**

`create()`는 새 `ExComboBox`의 포인터를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다. `uiClass()`는 `&ExComboBox::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setItems`](#setitems) · [`open`](#open) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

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

`v`는 `|`로 구분한 선택 항목 문자열입니다. `index`는 0부터 시작하는 항목 번호입니다.

**Library**

`libexux` → `libex2`

**Description**

빈 문자열을 지정하면 항목이 모두 사라집니다. `A||C|`처럼 구분자를 연달아 쓰거나 마지막에 붙이면 빈 항목도 보존하므로 이 예에서는 항목이 네 개입니다. 팝업은 항목을 복사해서 사용합니다. `setItems()`는 열려 있는 팝업을 닫고 항목을 교체한 뒤 선택 번호를 `-1`부터 마지막 번호 사이로 조정합니다.

**Returns**

`setItems()`는 반환값이 없습니다. `getItems()`는 저장한 문자열의 상수 참조를, `getItemCount()`는 항목 수를 반환합니다. `getItem()`은 항목을 복사해 반환하며 번호가 범위를 벗어나면 빈 문자열을 반환합니다. `getSelectedText()`는 선택한 항목의 문자열을 반환하고 선택이 없으면 빈 문자열을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setSelected`](#setselected) · [`open`](#open) · [예제](#examples)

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

항목을 넣기 전에 지정한 번호는 [setItems()](#setitems)에서 적용합니다. 항목이 있으면 번호를 `-1`부터 마지막 번호 사이로 조정합니다. 팝업이 열려 있으면 안쪽 리스트뷰의 선택도 바뀝니다.

코드로 선택을 지정하면 `ExEvent::Change`를 보내지 않습니다. 사용자가 다른 항목을 확정하면 팝업을 닫고 새 번호를 `ExEvent::Change`로 전달합니다.

**Returns**

`setSelected()`는 반환값이 없습니다. `getSelected()`는 선택한 번호를 반환합니다. 항목이 없거나 선택하지 않았으면 `-1`을 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`open`](#open) · [`ExBasic::on`](ExBasic.md#on) · [예제](#examples)

## setPlaceholder

**Synopsis**

```cpp
#include <exux2.h>

void setPlaceholder(const std::string& v);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`v`는 선택한 항목이 없을 때 표시할 UTF-8 안내 문구입니다.

**Library**

`libexux` → `libex2`

**Description**

기본 문구는 빈 문자열입니다. 사용자가 내용이 빈 항목을 선택하면 안내 문구도 표시하지 않습니다. 선택 여부는 [getSelected()](#setselected)로 구분합니다.

**Returns**

`getPlaceholder()`는 저장한 문구의 상수 참조를 반환합니다. `setPlaceholder()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setSelected`](#setselected) · [`setItems`](#setitems) · [예제](#examples)

## setMaxVisible

**Synopsis**

```cpp
#include <exux2.h>

void setMaxVisible(int32 v) noexcept;
int32 getMaxVisible() const noexcept;
```

**Arguments**

`v`는 한 번에 표시할 최대 행 수입니다. 기본값은 `6`입니다.

**Library**

`libexux` → `libex2`

**Description**

다음에 팝업을 열 때 최소 한 행, 최대 전체 항목 수로 제한합니다. 각 행의 높이는 상자 높이와 24픽셀 중 큰 값입니다. XML의 `maxVisible` 범위는 1부터 50까지입니다.

**Returns**

`getMaxVisible()`은 지정한 값을 그대로 반환합니다. `setMaxVisible()`은 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`open`](#open) · [예제](#examples)

## open

**Synopsis**

```cpp
#include <exux2.h>

void open();
void close();
bool isOpen() const noexcept;
```

**Arguments**

인자가 없습니다.

**Library**

`libexux` → `libex2`

**Description**

이미 열려 있거나 항목이 없거나 `ExWindow`에 연결되지 않았거나 위젯이 파괴되었으면 `open()`은 아무 작업도 하지 않습니다. 팝업은 내부 [ExListBox](ExListBox.md)를 아래에 배치합니다. 아래 공간이 부족하고 위에 충분한 공간이 있으면 위에 배치합니다.

팝업은 리스트뷰 크기로 그리고 바깥 클릭을 받는 범위만 [setSelect()](ExWidget.md#setselect)로 넓힙니다. 격리된 문서에서는 화면 밖이나 상위 위젯에 가려진 영역의 입력을 가로채지 않습니다. [setGeometry()](ExBasic.md#setgeometry)로 화면 크기를 바꿔 자식의 앵커를 적용할 때 리스트뷰를 상자 위에 둘지 아래에 둘지 다시 계산합니다. [ExWidget::setSize()](ExWidget.md#setsize)나 [setArea()](ExWidget.md#setarea)로 크기만 바꾸면 리스트뷰 위치는 그대로입니다.

팝업에서 `↑`, `↓`, `Page Up`, `Page Down`, `Home`, `End`로 후보를 이동하고 `Enter`나 `Space`로 확정합니다. `←`와 `→`는 후보를 바꾸지 않습니다. `Esc`를 누르거나 목록 바깥을 누르면 후보를 확정하지 않고 팝업을 닫습니다. `Tab`도 확정하지 않고 팝업을 닫은 뒤 포커스 이동 처리를 계속합니다. 팝업이 이미 닫혀 있으면 `close()`는 아무 작업도 하지 않습니다.

**Returns**

`isOpen()`은 팝업이 열려 있으면 `true`를 반환합니다. `open()`과 `close()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setMaxVisible`](#setmaxvisible) · [`setSelected`](#setselected) · [예제](#examples)

## Examples

GUI 스레드에서 `ExScreen`을 `parent`로 전달해 콤보 상자를 추가합니다. 상자 아래에 두 행을 표시할 공간을 남겨주세요.

```cpp
#include <exux2.h>

ExComboBox* addSpeed(ExWidget& parent) {
    auto* speed = ExComboBox::create(&parent);
    speed->setGeometry(12, 12, 180, 32);
    speed->setPlaceholder("Choose speed");
    speed->setItems("Low|Medium|High");
    speed->setMaxVisible(2);
    return speed;
}
```

처음에는 `Choose speed`가 표시됩니다. 팝업에서 `Medium`을 선택하면 `getSelected()`는 `1`을 반환하고 `isOpen()`은 `false`를 반환합니다.
