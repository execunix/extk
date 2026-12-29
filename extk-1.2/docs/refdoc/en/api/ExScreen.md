# ExScreen class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExScreen.md)

`ExScreen` is the [ExContainer](ExContainer.md) at the root of an XML document. Screens in the same window can manage their string IDs and resources separately.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [`<Screen>`](../../../../extkbldr/WIDGETS.md#screen-exscreen)

[`create`](#create) · [`createIsolated`](#createisolated) · [`setTitle`](#settitle)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExScreen* create(ExWidget* parent);
static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

`parent` is the parent widget for the screen.

**Library**

`libextk` → `libex2`

**Description**

Creates the widget for the XML tag `<Screen>`. The screen draws inside its parent’s window. It inherits the resource scope of its nearest [ExBasic](ExBasic.md) ancestor in the same `ExWindow`.

When a child sets a new ID with [setId()](ExBasic.md#setid), the nearest screen defines the scope of the duplicate check. Children on two sibling screens can share the same ID.

**Returns**

`create()` returns a pointer to the new screen. `uiClass()` returns `&ExScreen::klass`.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`createIsolated`](#createisolated) · [`ExBasic::findById`](ExBasic.md#findbyid) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## createIsolated

**Synopsis**

```cpp
#include <exux2.h>

static ExScreen* createIsolated(ExWidget* parent, const std::shared_ptr<ExRes>& scope);
```

**Arguments**

`parent` is the parent widget. `scope` is the font and image store for this screen.

**Library**

`libextk` → `libex2`

**Description**

Creates the screen with [create()](#create), then replaces its inherited resource scope with `scope`. Children created afterward inherit this scope. Use [ExRes::makeIsolated()](ExRes.md#makeisolated) to create a separate store. An empty shared pointer selects the [global store](ExRes.md#get).

**Returns**

Returns a pointer to the new screen that shares the store.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`ExRes::makeIsolated`](ExRes.md#makeisolated) · [`ExRes::loadImage`](ExRes.md#loadimage) · [`create`](#create) · [Examples](#examples)

## setTitle

**Synopsis**

```cpp
#include <exux2.h>

void setTitle(const std::string& v);
const std::string& getTitle() const noexcept;
```

**Arguments**

`v` is the string to store as the screen title.

**Library**

`libextk` → `libex2`

**Description**

`setTitle()` updates the string corresponding to the XML `title` attribute. The initial value is empty. To change the title of an open native window, use `setTitle()` on [ExHost](ExHost.md).

**Returns**

`setTitle()` has no return value. `getTitle()` returns a const reference to the title stored in the screen.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`ExHost::open`](ExHost.md#open) · [`ExBasic::setProp`](ExBasic.md#setprop) · [Examples](#examples)

## Examples

Attach a screen with a separate resource store to an initialized parent.

```cpp
#include <exux2.h>

ExScreen* addMonitor(ExWidget& parent) {
    auto scope = ExRes::makeIsolated();
    auto* screen = ExScreen::createIsolated(&parent, scope);
    screen->setGeometry(0, 0, 320, 200);
    screen->setTitle("Monitor");
    auto* panel = ExPanel::create(screen);
    panel->setGeometry(8, 8, 304, 184);
    panel->setId("status");
    return screen;
}
```

The screen and panel still share the store after `addMonitor()` returns. Call `findById("status")` on the returned screen to locate the panel.
