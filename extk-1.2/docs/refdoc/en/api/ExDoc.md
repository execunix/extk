# ExDoc class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExDoc.md)

`ExDoc` builds and owns a live widget tree for a validated screen. If widget construction fails, the current screen remains usable. Choose [buildIsolated](#buildisolated) for screens with independent fonts and images.

[libex2/exux/exdoc.h](../../../../libex2/exux/exdoc.h) · [libex2/exux/exdoc.cpp](../../../../libex2/exux/exdoc.cpp) · [libex2/exux/exdoc_p.h](../../../../libex2/exux/exdoc_p.h)

[`load`](#load) · [`build`](#build) · [`buildIsolated`](#buildisolated) · [`unload`](#unload) · [`screen`](#screen) · [`find`](#find) · [`get<T>`](#find) · [`bind`](#bind) · [`handlerNames`](#bind) · [`diagnostics`](#diagnostics) · [`report`](#diagnostics)

## load

Read an XML file and build a screen with shared resources.

**Synopsis**

```cpp
#include <exbuilder.h>

bool load(const std::string& path, ExWidget* parent);
```

**Arguments**

- `path` — Path to the `<Screen>` XML file.
- `parent` — Live parent widget for the new screen.

**Library**

`libexux` → `libex2`

**Description**

The loader calls [ExModel::parseFile](ExModel.md#parsefile) and follows the same construction sequence as [build](#build). To reuse one parsed file, keep its model and call `build()`. `load()` includes parser warnings in [diagnostics](#diagnostics).

**Returns**

Returns `true` if the new screen remains current. Returns `false` on parsing or construction failure or if a later request supersedes the operation.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExDoc::build`](ExDoc.md#build) · [`ExDoc::diagnostics`](ExDoc.md#diagnostics) · [Examples](#examples)

## build

Finish the new tree before replacing the current screen and shared resources.

**Synopsis**

```cpp
#include <exbuilder.h>

bool build(const ExModel& model, ExWidget* parent);
```

**Arguments**

- `model` — Valid model with an `ExScreen` root.
- `parent` — Live widget outside the current screen and its descendants. A detached widget is allowed.

**Library**

`libexux` → `libex2`

**Description**

The loader prepares resources in a temporary registry and creates the widgets and their IDs. For each widget it applies ordinary properties before setting `x`, `y`, `w`, and `h` together. The [selection example](../../../../extkbldr/test/selection.xml) displays the same initial item in either order of `selected` and `fontSize`.

An invalid model or parent, a failed factory, or a failed ID assignment leaves the previous screen and shared registry intact. Success replaces the contents of [ExRes::get()](ExRes.md#get), affecting other screens that consult the shared registry. A resource file that fails to load produces a warning and construction continues.

A later build or unload on the same document from a construction or destruction callback takes precedence. Check [screen](#screen) again to determine which screen remains after an interrupted call.

**Returns**

Returns `true` if the new screen is installed and remains current when the call completes. Failure or interruption returns `false`.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExDoc::buildIsolated`](ExDoc.md#buildisolated) · [`ExModel::ok`](ExModel.md#ok) · [`ExCodegen::generate`](ExCodegen.md#generate) · [Examples](#examples)

## buildIsolated

Build a screen with its own resource registry.

**Synopsis**

```cpp
#include <exbuilder.h>

bool buildIsolated(const ExModel& model, ExWidget* parent);
```

**Arguments**

- `model` — Validated screen model.
- `parent` — Widget attached to a live `ExWindow` outside the tree being replaced.

**Library**

`libexux` → `libex2`

**Description**

The loader checks the parent’s window attachment before and after construction. The new tree references a private `ExRes`, so modules can reuse resource IDs without overwriting the shared registry. [ExProjectView](ExProjectView.md) uses this mode for the startup screen and dialogs.

**Returns**

Returns `true` if the new screen remains current. A parent without a window or any failure described under [build](#build) returns `false`.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExRes`](ExRes.md) · [`ExProjectView::build`](ExProjectView.md#build) · [Examples](#examples)

## unload

Detach the current screen from the document and destroy the widget tree.

**Synopsis**

```cpp
#include <exbuilder.h>

void unload();
```

**Library**

`libexux` → `libex2`

**Description**

`unload()` invalidates any build in progress and clears the root reference before calling `destroy()`. You can call `unload()` even after the parent leaves the window. The destructor calls `unload()` automatically. [ExApp::collect()](ExApp.md#collect) reclaims destroyed widgets, so do not delete them directly.

**Returns**

No return value.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExWidget::destroy`](ExWidget.md#destroy) · [`ExDoc::screen`](ExDoc.md#screen) · [Examples](#examples)

## screen

Query the current live root.

**Synopsis**

```cpp
#include <exbuilder.h>

ExScreen* screen() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

The document owns the screen. Query the root again after a replacement or callback before reusing a cached pointer.

**Returns**

Returns the current `ExScreen`, or `nullptr` if absent or destroyed.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExDoc::find`](ExDoc.md#find) · [`ExDoc::unload`](ExDoc.md#unload) · [Examples](#examples)

## find

Look up a widget by ID in the live tree.

**Synopsis**

```cpp
#include <exbuilder.h>

ExBasic* find(const std::string& id) const;
template <typename T> T* get(const std::string& id) const;
```

**Arguments**

- `id` — Nonempty, case-sensitive widget ID.
- `T` — Requested widget type, such as `ExLabel`.

**Library**

`libexux` → `libex2`

**Description**

[findById](ExBasic.md#findbyid) searches depth first from the root in child order. It includes automatic IDs, runtime additions, and renames, and excludes detached or destroyed children. If reattachment creates a duplicate ID, the search stops at the first match. `get<T>()` checks only that match, even if a later widget has the requested type. Use `ExXmlButton` for XML `<Button>` widgets.

**Returns**

Returns the first matching widget. An empty ID, no match, or a type mismatch in `get<T>()` returns `nullptr`.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExBasic::setId`](ExBasic.md#setid) · [`ExDoc::screen`](ExDoc.md#screen) · [Examples](#examples)

## bind

Bind a function to events that share a handler name.

**Synopsis**

```cpp
#include <exbuilder.h>

int bind(const std::string& name, ExBasic::Handler fn);
std::vector<std::string> handlerNames() const;
```

**Arguments**

- `name` — Handler name from an XML event attribute.
- `fn` — Callable with signature `void(ExBasic&, int32)`.

**Library**

`libexux` → `libex2`

**Description**

`handlerNames()` lists distinct nonempty names in tree and `ExEvent` order. `bind()` uses [on](ExBasic.md#on) to replace the function in each matching slot. Use a listed name because an empty name also matches unnamed slots. Bind again after rebuilding the screen.

**Returns**

`bind()` returns the number of matching events. Without a screen it returns `0`, and `handlerNames()` returns an empty list.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExBasic::on`](ExBasic.md#on) · [`ExProjectView::onModule`](ExProjectView.md#onmodule) · [Examples](#examples)

## diagnostics

Read diagnostics from the most recent build attempt.

**Synopsis**

```cpp
#include <exbuilder.h>

const std::vector<ExDiag>& diagnostics() const noexcept;
std::string report() const;
```

**Library**

`libexux` → `libex2`

**Description**

Diagnostics describe the latest request even if a failure left the previous screen in place. `load()` includes parser warnings. For a valid model passed to `build()` or `buildIsolated()`, read parser warnings separately in `model.diags`. The document copies the model’s diagnostics if the model is invalid.

**Returns**

`diagnostics()` returns a reference to the document’s list. `report()` returns a string containing paths, line numbers, levels, and messages.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExModel::ok`](ExModel.md#ok) · [`ExDoc::load`](ExDoc.md#load) · [Examples](#examples)

## Examples

Rename a widget in a headless host, then try to replace the screen with an invalid model.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

static int check(ExWidget* parent) {
    ExModel model;
    ExDoc doc;
    if (!ExModel::parseString(R"(<Screen w="160" h="80"><Label id="old"/></Screen>)",
                              ".", model) || !doc.buildIsolated(model, parent)) return 2;
    auto* label = doc.get<ExLabel>("old");
    if (!label || !label->setId("current") || doc.find("old")) return 3;
    ExModel invalid;
    if (ExModel::parseString("<Label/>", ".", invalid) || doc.buildIsolated(invalid, parent))
        return 4;
    if (doc.find("current") != label || doc.diagnostics().empty()) return 5;
    std::puts("previous screen retained");
    return 0;
}

int main(int argc, char** argv) {
    ExHost host(argc, argv);
    if (!host.open("Document", 160, 80, ExHost::Headless)) return host.finish(1);
    const int rc = check(host.window());
    return host.finish(rc);
}
```

The program prints `previous screen retained` if the new ID still resolves to the same widget after the failed replacement.
