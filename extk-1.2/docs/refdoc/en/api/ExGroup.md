# ExGroup class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExGroup.md)

`ExGroup` derives from [ExContainer](ExContainer.md) and lets you move its child widgets as a group. Position each child relative to the group’s top-left corner.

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

`parent` is the parent widget for the group.

**Library**

`libexux` → `libex2`

**Description**

Creates the widget for the XML tag `<Group>`. The initial position and size are zero. Set the group’s [bounds](ExContainer.md#setgeometry) before placing its children. Moving the group preserves each child’s relative position. Resizing the group applies each child’s [anchors](ExBasic.md#setanchor).

The group uses the common [ExBasic](ExBasic.md) properties and adds no properties or events of its own. Destroy the group with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the new group. `uiClass()` returns `&ExGroup::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExContainer::setGeometry`](ExContainer.md#setgeometry) · [`ExPanel`](ExPanel.md) · [`ExBasic::setAnchor`](ExBasic.md#setanchor) · [Examples](#examples)

## Examples

Place two labels in a group under an initialized parent.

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

Calling `setX(36)` moves both labels 24 pixels to the right. Their horizontal coordinates within the group remain 0 and 96.
