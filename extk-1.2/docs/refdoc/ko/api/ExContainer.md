# ExContainer 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExContainer.md)

[ExPanel](ExPanel.md)이나 [ExGroup](ExGroup.md)의 너비를 늘리면 양쪽에 고정한 자식 위젯도 넓어집니다. [ExBasic](ExBasic.md)을 상속한 `ExContainer`가 자식의 앵커를 적용합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`setGeometry`](#setgeometry) · [`uiClass`](#uiclass)

## setGeometry

**Synopsis**

```cpp
#include <exux2.h>

void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`x`, `y`는 부모 기준 왼쪽 위 좌표이고 `w`, `h`는 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libexux` → `libex2`

**Description**

[ExBasic::setGeometry()](ExBasic.md#setgeometry)로 컨테이너의 영역을 정합니다. 위치만 바꾸면 자식의 상대 좌표를 유지합니다. 크기가 바뀌면 이전 크기와 새 크기를 사용해 자식의 [앵커](ExBasic.md#setanchor)를 계산합니다.

왼쪽과 오른쪽을 함께 고정하면 양쪽 여백을 유지하도록 너비를 바꿉니다. 오른쪽만 고정하면 너비를 유지하고 위치를 옮깁니다. 위쪽과 아래쪽에도 같은 규칙을 적용합니다. 자식 컨테이너의 크기가 바뀌면 그 아래 위젯도 다시 배치합니다.

**Returns**

반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExBasic::setAnchor`](ExBasic.md#setanchor) · [`ExScreen`](ExScreen.md) · [`ExPanel`](ExPanel.md) · [예제](#examples)

## uiClass

**Synopsis**

```cpp
#include <exux2.h>

static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

인자가 없습니다.

**Library**

`libexux` → `libex2`

**Description**

`ExContainer::klass`의 `container`는 `true`이고 `create`는 `nullptr`입니다. XML에서는 자식을 담을 수 있는 [`<Panel>`](ExPanel.md)이나 [`<Group>`](ExGroup.md) 같은 구체적인 태그를 사용합니다.

**Returns**

`ExContainer`의 구현은 `&ExContainer::klass`를 반환합니다. 파생 클래스가 재정의한 함수는 그 클래스의 정보를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExGroup`](ExGroup.md) · [`ExPanel`](ExPanel.md) · [`ExXmlDialog`](ExXmlDialog.md) · [예제](#examples)

## Examples

초기화한 부모 위젯에 패널을 만들고 너비를 80픽셀 늘립니다.

```cpp
#include <exux2.h>

ExPanel* addStatusPanel(ExWidget& parent) {
    auto* panel = ExPanel::create(&parent);
    panel->setGeometry(0, 0, 240, 48);
    auto* label = ExLabel::create(panel);
    label->setGeometry(12, 8, 216, 32);
    label->setAnchor(ExAnchorLeft | ExAnchorRight | ExAnchorTop);
    label->setText("Ready");
    panel->setGeometry(0, 0, 320, 48);
    return panel;
}
```

레이블은 좌우 여백을 각각 12픽셀로 유지하고 너비가 216픽셀에서 296픽셀로 늘어납니다.
