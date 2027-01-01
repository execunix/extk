# ExContainer class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExContainer.md)

Widening an [ExPanel](ExPanel.md) or [ExGroup](ExGroup.md) also widens a child anchored to both sides. `ExContainer` derives from [ExBasic](ExBasic.md) and applies the children’s anchors.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`setGeometry`](#setgeometry) · [`uiClass`](#uiclass)

## setGeometry

**Synopsis**

```cpp
#include <exux2.h>

void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`x` and `y` give the top-left position relative to the parent. `w` and `h` give the width and height. All four values are in pixels.

**Library**

`libexux` → `libex2`

**Description**

[ExBasic::setGeometry()](ExBasic.md#setgeometry) sets the container bounds. Moving the container alone preserves the relative positions of its children. Resizing it applies each child’s [anchors](ExBasic.md#setanchor) using the old and new sizes.

Anchoring both horizontal edges changes the width to preserve both margins. Anchoring only the right edge moves the child while preserving its width. The same rules apply to the top and bottom edges. Resizing a nested container also lays out its children.

**Returns**

No return value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExBasic::setAnchor`](ExBasic.md#setanchor) · [`ExScreen`](ExScreen.md) · [`ExPanel`](ExPanel.md) · [Examples](#examples)

## uiClass

**Synopsis**

```cpp
#include <exux2.h>

static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

No arguments.

**Library**

`libexux` → `libex2`

**Description**

In `ExContainer::klass`, `container` is `true` and `create` is `nullptr`. In XML, use a concrete tag that accepts children, such as [`<Panel>`](ExPanel.md) or [`<Group>`](ExGroup.md).

**Returns**

The `ExContainer` implementation returns `&ExContainer::klass`. Overrides in derived classes return their own descriptors.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExGroup`](ExGroup.md) · [`ExPanel`](ExPanel.md) · [`ExXmlDialog`](ExXmlDialog.md) · [Examples](#examples)

## Examples

Create a panel under an initialized parent and increase its width by 80 pixels.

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

The label keeps a 12-pixel margin on each side and grows from 216 to 296 pixels wide.
