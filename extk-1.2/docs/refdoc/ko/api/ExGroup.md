# ExGroup 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExGroup.md)

[ExContainer](ExContainer.md)를 상속한 `ExGroup`은 여러 위젯을 한 그룹으로 묶어 함께 이동할 수 있게 합니다. 각 자식의 위치는 그룹의 왼쪽 위를 기준으로 정합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [`<Group>`](../../../../extkbldr/WIDGETS.md#group-exgroup)

[`create`](#create)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExGroup* create(ExWidget* parent);
static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 그룹을 붙일 부모 위젯입니다.

**Library**

`libexux` → `libex2`

**Description**

XML의 `<Group>`에 대응합니다. 그룹의 위치와 크기는 처음에 모두 0입니다. 그룹의 [영역](ExContainer.md#setgeometry)을 먼저 정한 뒤 자식을 배치합니다. 그룹을 이동하면 자식의 상대 위치를 유지하고, 크기를 바꾸면 각 자식의 [앵커](ExBasic.md#setanchor)를 적용합니다.

그룹에 별도 속성이나 이벤트를 추가하지 않고 [ExBasic](ExBasic.md)의 공통 속성을 사용합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출합니다.

**Returns**

`create()`는 새 그룹의 포인터를 반환하고 `uiClass()`는 `&ExGroup::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExContainer::setGeometry`](ExContainer.md#setgeometry) · [`ExPanel`](ExPanel.md) · [`ExBasic::setAnchor`](ExBasic.md#setanchor) · [예제](#examples)

## Examples

초기화한 부모 위젯에 레이블 두 개를 묶어 배치합니다.

```cpp
#include <exux2.h>

ExGroup* addReadout(ExWidget& parent) {
    auto* group = ExGroup::create(&parent);
    group->setGeometry(12, 8, 168, 32);
    auto* name = ExLabel::create(group);
    name->setGeometry(0, 0, 96, 32);
    name->setText("Speed");
    auto* value = ExLabel::create(group);
    value->setGeometry(96, 0, 72, 32);
    value->setText("42 km/h");
    group->setX(36);
    return group;
}
```

`setX(36)`을 호출하면 두 레이블이 함께 오른쪽으로 24픽셀 이동합니다. 그룹 안의 가로 좌표는 각각 0과 96입니다.
