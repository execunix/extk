# ExPanel 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExPanel.md)

[ExContainer](ExContainer.md)를 상속한 `ExPanel`은 여러 위젯에 공통 배경과 테두리를 그립니다. 자식 위젯의 콜백이 사용하는 객체를 패널과 함께 관리하려면 [createBound()](#createbound)를 사용합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [`<Panel>`](../../../../extkbldr/WIDGETS.md#panel-expanel)

[`create`](#create) · [`createBound`](#createbound)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExPanel* create(ExWidget* parent);
static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 패널을 붙일 부모 위젯입니다.

**Library**

`libextk` → `libex2`

**Description**

XML의 `<Panel>`과 같은 패널을 만듭니다. 처음에는 배경이 투명하고 테두리 두께가 0입니다. [setGeometry()](ExContainer.md#setgeometry)로 영역을 정하고 `setBg()`, `setBorderColor()`, `setBorderWidth()`로 외관을 설정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출합니다.

**Returns**

`create()`는 새 패널의 포인터를 반환하고 `uiClass()`는 `&ExPanel::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExContainer::setGeometry`](ExContainer.md#setgeometry) · [`ExBasic::setBg`](ExBasic.md#setbg) · [`ExGroup`](ExGroup.md) · [예제](#examples)

## createBound

**Synopsis**

```cpp
#include <exux2.h>

static ExPanel* createBound(ExWidget* parent, std::shared_ptr<void> controller);
```

**Arguments**

`parent`는 부모 위젯이고 `controller`는 패널과 소유권을 공유할 객체입니다.

**Library**

`libextk` → `libex2`

**Description**

패널은 `controller`를 멤버로 보관합니다. 호출자가 자신의 참조를 해제해도 자식 위젯의 파괴 콜백이 실행되는 동안 객체가 살아 있습니다. 패널이 보관한 참조는 [ExApp::collect()](ExApp.md#collect)가 패널의 메모리를 회수할 때 해제됩니다.

**Returns**

새 패널의 포인터를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`create`](#create) · [`ExApp::collect`](ExApp.md#collect) · [예제](#examples)

## Examples

`addCounter()`가 반환된 뒤에도 버튼을 누른 횟수를 유지합니다.

```cpp
#include <exux2.h>

ExPanel* addCounter(ExWidget& parent) {
    auto count = std::make_shared<unsigned>(0);
    auto* panel = ExPanel::createBound(&parent, count);
    panel->setGeometry(0, 0, 160, 64);
    panel->setBg(0xff203040U);
    auto* button = ExXmlButton::create(panel);
    button->setGeometry(8, 8, 144, 48);
    button->setText("0");
    button->on(ExEvent::Click, [button, value = count.get()](ExBasic&, int32) {
        button->setText(std::to_string(++*value));
    });
    return panel;
}
```

버튼을 누를 때마다 문구가 `1`, `2` 순서로 바뀝니다. 콜백은 패널이 소유한 카운터의 포인터를 빌리므로 버튼을 패널 밖으로 옮기지 않습니다.
