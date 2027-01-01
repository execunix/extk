# ExPanel class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExPanel.md)

`ExPanel` derives from [ExContainer](ExContainer.md) and draws a shared background and border for a set of widgets. Use [createBound()](#createbound) to keep an object used by child callbacks alive with the panel.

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

`parent` is the parent widget for the panel.

**Library**

`libexux` → `libex2`

**Description**

Creates a panel corresponding to `<Panel>` in XML. The initial background is transparent and the border width is zero. Set the bounds with [setGeometry()](ExContainer.md#setgeometry) and the appearance with `setBg()`, `setBorderColor()`, and `setBorderWidth()`. Destroy the panel with its parent or call [destroy()](ExWidget.md#destroy).

**Returns**

`create()` returns a pointer to the new panel. `uiClass()` returns `&ExPanel::klass`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExContainer::setGeometry`](ExContainer.md#setgeometry) · [`ExBasic::setBg`](ExBasic.md#setbg) · [`ExGroup`](ExGroup.md) · [Examples](#examples)

## createBound

**Synopsis**

```cpp
#include <exux2.h>

static ExPanel* createBound(ExWidget* parent, std::shared_ptr<void> controller);
```

**Arguments**

`parent` is the parent widget. `controller` shares ownership of an object with the panel.

**Library**

`libexux` → `libex2`

**Description**

The panel stores `controller` as a member. Even if the caller releases its reference, the object remains alive while descendant destruction callbacks run. The panel releases its reference when [ExApp::collect()](ExApp.md#collect) reclaims the panel.

**Returns**

Returns a pointer to the new panel. Allocation failure throws `std::bad_alloc`.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`create`](#create) · [`ExApp::collect`](ExApp.md#collect) · [Examples](#examples)

## Examples

Keep a count of button clicks after `addCounter()` returns.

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

Each click changes the caption to `1`, `2`, and so on. Keep the button under the panel because the callback borrows a pointer to the counter that the panel owns.
