# ExProjectView class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExProjectView.md)

Display an [ExProject](ExProject.md) startup screen and one dialog at a time in an existing window. Keep the project alive while mounted and call [reset](#reset) before editing it.

[libex2/exux/exprojectview.h](../../../../libex2/exux/exprojectview.h) · [libex2/exux/exprojectview.cpp](../../../../libex2/exux/exprojectview.cpp)

[`build`](#build) · [`resize`](#resize) · [`openDialog`](#opendialog) · [`closeDialog`](#opendialog) · [`dialogId`](#opendialog) · [`find`](#find) · [`onModule`](#onmodule) · [`onLink`](#onmodule) · [`onError`](#onmodule) · [`reset`](#reset) · [`lifetime`](#reset)

## build

Build the startup module’s widget tree and install its links.

**Synopsis**

```cpp
#include <exbuilder.h>

bool build(const ExProject& project, ExWidget* parent, std::string& err,
           int32 width = 0, int32 height = 0);
```

**Arguments**

- `project` — Validated project whose address the view retains.
- `parent` — Parent widget in a live window.
- `err` — Receives the failure reason.
- `width`, `height` — Width and height of the display area.

**Library**

`libexux` → `libex2`

**Description**

Each nonpositive dimension falls back to the parent’s size and then the size in the startup XML. After validating the parent, startup module, and dimensions, the view removes the old screen and creates a panel. It calls [buildIsolated](ExDoc.md#buildisolated), installs links, sizes the screen, and calls [onModule](#onmodule).

If panel or screen setup fails after unmounting, the previous screen is not restored. A callback may reset the view. Use [find](#find) after the call to retrieve the widgets you need.

**Returns**

Returns `true` once the startup screen is ready, even if [`onModule`](#onmodule) immediately removes it with `reset()`. Invalid arguments, setup failure, or interruption before the notification return `false`.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExProject::load`](ExProject.md#load) · [`ExHost::open`](ExHost.md#open) · [`ExProjectView::reset`](ExProjectView.md#reset) · [Examples](#examples)

## resize

Resize the startup screen and any open dialog.

**Synopsis**

```cpp
#include <exbuilder.h>

void resize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — New width and height.

**Library**

`libexux` → `libex2`

**Description**

A size change dismisses open combo lists and fits the startup screen to the new area. The dialog is centered and limited by both its original size and the available area. The call does nothing if unmounted, either dimension is nonpositive, or the size is unchanged.

**Returns**

No return value.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExProjectView::build`](ExProjectView.md#build) · [`ExHost::open`](ExHost.md#open) · [Examples](#examples)

## openDialog

Open a dialog module in the project.

**Synopsis**

```cpp
#include <exbuilder.h>

bool openDialog(const std::string& id, std::string& err);
void closeDialog();
const std::string& dialogId() const noexcept;
```

**Arguments**

- `id` — ID of a `Dialog` module in the project.
- `err` — Receives a diagnostic if opening fails.

**Library**

`libexux` → `libex2`

**Description**

After validating the new target, the view closes the old dialog and creates a separate document and backdrop. [ExDialog](ExDialog.md) manages modal input and focus. `openDialog()` returns without waiting for a response. `closeDialog()` also invalidates an opening in progress. Reopening creates a new tree, so discard old widget pointers.

**Returns**

Returns `true` if the dialog opens or the same module is already open. The result remains `true` even if [`onModule`](#onmodule) immediately calls `closeDialog()`. An invalid target, failure, or interruption before the notification returns `false`. `closeDialog()` returns no value. `dialogId()` returns a reference to the current ID, empty if no dialog is open.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExProject::setLink`](ExProject.md#setlink) · [`ExDialog::open`](ExDialog.md#open) · [`ExProjectView::find`](ExProjectView.md#find) · [Examples](#examples)

## find

Find a widget within a mounted module.

**Synopsis**

```cpp
#include <exbuilder.h>

ExBasic* find(const std::string& module, const std::string& widget) const;
```

**Arguments**

- `module` — ID of the startup module or current dialog.
- `widget` — Widget ID within that module.

**Library**

`libexux` → `libex2`

**Description**

The method calls [ExDoc::find](ExDoc.md#find) on the requested module. The startup screen remains searchable while a dialog is open.

**Returns**

Returns the first matching widget or `nullptr` if the view is unmounted or the module or widget is unavailable.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExDoc::find`](ExDoc.md#find) · [`ExProjectView::openDialog`](ExProjectView.md#opendialog) · [Examples](#examples)

## onModule

Bind handlers when mounting a module and observe link outcomes.

**Synopsis**

```cpp
#include <exbuilder.h>

std::function<void(const std::string& module, ExDoc& doc)> onModule;
std::function<void(const ExProjectLink&)> onLink;
std::function<void(const std::string&)> onError;
```

**Arguments**

- `module`, `doc` — ID and document of the newly mounted module.

**Library**

`libexux` → `libex2`

**Description**

Set `onModule` before `build()` and use [doc.bind()](ExDoc.md#bind) inside the callback to connect ordinary screen handlers. Each reopening invokes the callback again. If the view remains mounted after processing a project link, success passes the link to `onLink` and failure passes a diagnostic to `onError`. For a direct `openDialog()` call, inspect the return value and `err`.

**Value**

All three members are optional callbacks returning `void`.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExDoc::bind`](ExDoc.md#bind) · [`ExProject::setLink`](ExProject.md#setlink) · [Examples](#examples)

## reset

Unmount the modules and distinguish their lifetime from the view’s.

**Synopsis**

```cpp
#include <exbuilder.h>

void reset();
ExWeakLife lifetime() const;
```

**Library**

`libexux` → `libex2`

**Description**

After `reset()` removes the panel and its screens, the project can be edited or replaced. Destruction invalidates the view’s lifetime token before unmounting the screens.

**Returns**

`reset()` has no return value. `lifetime()` returns a token that expires on view destruction and survives `reset()`.

**Classification**

Widgets and display. Call on the GUI thread. In headless mode, call on the thread that owns the host.

**See also**

[`ExWeakLife`](ExWeakLife.md) · [`ExHost`](ExHost.md) · [`ExProjectView::build`](ExProjectView.md#build) · [Examples](#examples)

## Examples

Use an in-memory project to compare widget lookup before and after closing a dialog.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

static int check(ExWidget* parent) {
    ExProject project;
    ExProjectView view;
    std::string err;
    const char* xml = R"(<Project startup="home">
        <Window id="home" file="home.xml"/>
        <Dialog id="prefs" file="prefs.xml"/>
    </Project>)";
    auto read = [](const std::string&, std::string& text) {
        text = R"(<Screen w="100" h="60"><Label id="title"/></Screen>)";
        return true;
    };
    if (!ExProject::parse(xml, "demo.xml", project, err, read)) return 2;
    if (!view.build(project, parent, err) || !view.openDialog("prefs", err)) return 3;
    if (!view.find("prefs", "title")) return 4;
    view.closeDialog();
    if (view.find("prefs", "title") || !view.find("home", "title")) return 5;
    std::puts("home only");

    view.onModule = [&view](const std::string& id, ExDoc&) {
        if (id == "prefs") view.closeDialog();
        if (id == "home") view.reset();
    };
    if (!view.openDialog("prefs", err) || !view.dialogId().empty()) return 6;
    if (!view.build(project, parent, err) || view.find("home", "title")) return 7;
    return 0;
}

int main(int argc, char** argv) {
    ExHost host(argc, argv);
    if (!host.open("Modules", 240, 120, ExHost::Headless)) return host.finish(1);
    const int rc = check(host.window());
    return host.finish(rc);
}
```

Both modules use the same widget ID. After the dialog closes, only the startup screen has a live `title`, so the program prints `home only`. Next, `onModule` closes the reopened dialog and removes the rebuilt startup screen. Both calls succeed, but `dialogId()` is empty after the first callback and the startup screen’s `title` is gone after the second.
