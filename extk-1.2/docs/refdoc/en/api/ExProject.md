# ExProject class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExProject.md)

A `<Project>` combines one startup screen with dialog modules. Each module holds screen XML and an [ExModel](ExModel.md). Links associate screen transitions with a widget’s `onClick`. [ExProjectView](ExProjectView.md) creates the live widgets.

[libex2/exux/exproject.h](../../../../libex2/exux/exproject.h) · [libex2/exux/exproject.cpp](../../../../libex2/exux/exproject.cpp)

[`load`](#load) · [`parse`](#parse) · [`module`](#module) · [`link`](#module) · [`replaceScreen`](#replacescreen) · [`setLink`](#setlink) · [`toXml`](#toxml) · [`save`](#save) · [`exWriteTextFile`](#exwritetextfile)

## load

Read the project file and its module screens.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool load(const std::string& file, ExProject& out, std::string& err);
```

**Arguments**

- `file` — Project XML filename.
- `out` — Receives the validated project.
- `err` — Receives the failure reason.

**Library**

`libexux` → `libex2`

**Description**

In the [settings example](../../../../extkbldr/ui/settings-project/settings-demo.xml), `startup="main"` identifies the only `<Window>` module. A project requires at least one `<Dialog>` module. Each `file` is relative to the project file. Modules cannot refer to the same file or to the project file itself.

**Returns**

Returns `true` for a valid project, screens, and links. Failure returns `false` and leaves `out` unchanged.

**Classification**

Screen project management.

**See also**

[`ExProject::parse`](ExProject.md#parse) · [`ExProjectView::build`](ExProjectView.md#build) · [Examples](#examples)

## parse

Validate a manifest and optionally read screen text from a callback.

**Synopsis**

```cpp
#include <exbuilder.h>

using ReadModule = std::function<bool(const std::string& authoredFile, std::string& xml)>;
static bool parse(const std::string& manifest, const std::string& projectFile,
                  ExProject& out, std::string& err, const ReadModule& read = {});
```

**Arguments**

- `manifest`, `projectFile` — Manifest XML and the filename used to resolve relative paths.
- `out`, `err` — Receive the project and any failure diagnostic.
- `read` — Receives the authored `file` value, fills `xml` with screen text, and reports success.

**Library**

`libexux` → `libex2`

**Description**

Without `read`, the parser reads each file directly. With a callback it uses only the supplied text and does not retry from disk if the callback returns `false`. It checks the [link rules](#setlink) after loading all screens. To save an in-memory screen to disk, queue it with [replaceScreen](#replacescreen) even if its text is unchanged.

**Returns**

Returns `true` after replacing `out` on success, or `false` without replacing it on error.

**Classification**

Screen project management.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExProject::load`](ExProject.md#load) · [Examples](#examples)

## module

Look up a module or click link.

**Synopsis**

```cpp
#include <exbuilder.h>

const ExProjectModule* module(const std::string& id) const noexcept;
const ExProjectLink* link(const std::string& module, const std::string& widget) const noexcept;
```

**Arguments**

- `id`, `module` — Module ID.
- `widget` — Explicit ID of the widget that activates the link.

**Library**

`libexux` → `libex2`

**Description**

`ExProjectModule::file` preserves the authored path and `path` resolves it against the base directory. `ExProjectLink` records the source module, widget, action, and target module. Repeat the lookup after modifying the project’s owning vectors.

**Returns**

Returns a pointer to the matching entry or `nullptr`.

**Classification**

Screen project management.

**See also**

[`ExProject::setLink`](ExProject.md#setlink) · [`ExProjectView::find`](ExProjectView.md#find) · [Examples](#examples)

## replaceScreen

Check replacement screen text and queue it for saving.

**Synopsis**

```cpp
#include <exbuilder.h>

bool replaceScreen(const std::string& module, const std::string& xml, std::string& err);
```

**Arguments**

- `module` — ID of the module to change.
- `xml`, `err` — New `<Screen>` XML and the destination for an error message.

**Library**

`libexux` → `libex2`

**Description**

If the text differs, the method builds a replacement model and checks all existing links against it. Remove a link before deleting its source widget. Even identical text queues the screen for the next [save](#save). The call does not write to disk.

**Returns**

Returns `true` after queuing the screen. An invalid module, screen, or link returns `false` and leaves the previous screen intact.

**Classification**

Screen project management.

**See also**

[`ExProject::setLink`](ExProject.md#setlink) · [`ExProject::save`](ExProject.md#save) · [Examples](#examples)

## setLink

Configure a widget click to open or close a dialog.

**Synopsis**

```cpp
#include <exbuilder.h>

bool setLink(const std::string& module, const std::string& widget,
             const std::string& action, const std::string& target, std::string& err);
```

**Arguments**

- `module`, `widget` — Source module and widget IDs.
- `action`, `target` — Use `open` with a dialog ID, `close` with an empty target, or two empty strings to remove a link.
- `err` — Receives the failure reason.

**Library**

`libexux` → `libex2`

**Description**

To add or replace a link, use a widget with an explicit ID, support for `onClick`, and no separate click handler. `open` links the startup screen to a dialog. `close` is valid only in a dialog. Omit the `target` attribute for `close` in XML.

**Returns**

Returns `true` on success, including removal of an absent link with a valid module and identifiers. Validation failure returns `false`.

**Classification**

Screen project management.

**See also**

[`ExProject::module`](ExProject.md#module) · [`ExProjectView::onModule`](ExProjectView.md#onmodule) · [Examples](#examples)

## toXml

Serialize the project manifest to XML.

**Synopsis**

```cpp
#include <exbuilder.h>

std::string toXml() const;
```

**Library**

`libexux` → `libex2`

**Description**

The manifest contains the startup ID, title, screen file references, and links. Each module holds its screen text separately in `xml`.

**Returns**

Returns the serialized manifest.

**Classification**

Screen project management.

**See also**

[`ExProject::save`](ExProject.md#save) · [`ExXml::write`](ExXml.md#write) · [Examples](#examples)

## save

Save queued screens and the manifest.

**Synopsis**

```cpp
#include <exbuilder.h>

bool save(std::string& err) const;
```

**Arguments**

- `err` — Receives write or recovery errors.

**Library**

`libexux` → `libex2`

**Description**

An empty `path` or conflicting save destinations cause failure. Files already containing the desired bytes are skipped. The [file replacement code](../../../../libex2/exux/exproject.cpp) prepares temporary files and backups first, then replaces each file individually. On a later failure it attempts to restore earlier files in reverse order. Check `err` for `rollback` messages because recovery can also fail.

**Returns**

Returns `true` and clears the queue after all saves succeed. Failure returns `false` and preserves the queue.

**Classification**

Screen project management.

**See also**

[`ExProject::replaceScreen`](ExProject.md#replacescreen) · [`ExCodegen::write`](ExCodegen.md#write) · [`exWriteTextFile`](#exwritetextfile) · [Examples](#examples)

## exWriteTextFile

**Synopsis**

```cpp
#include <exproject.h>

bool exWriteTextFile(const std::string& file, const std::string& text, std::string& err);
```

**Arguments**

- `file` — UTF-8 destination path. The path must be nonempty and contain no embedded NUL.
- `text` — Contents to save. The function preserves the encoding and line endings.
- `err` — Receives a diagnostic on failure.

**Library**

`libexux` → `libex2`

**Description**

The function writes all the contents to a temporary file under the destination directory. If the destination is a regular file, the function copies its permissions to the temporary file. A final rename creates or replaces the destination. For a symbolic link, the function preserves the link and replaces its target. It rejects dangling symbolic links.

To save several screens together with a project file, use [`ExProject::save()`](#save) to handle backups and recovery for each file.

**Returns**

Clears `err` and returns `true` on success. If path resolution, writing the temporary file, copying permissions, or replacing the destination fails, the function sets `err` and returns `false`.

**Classification**

Free function declared in `<exproject.h>`. No `ExProject` instance is required.

**See also**

[`ExProject::save`](#save) · [`ExCodegen::write`](ExCodegen.md#write) · [Examples](#examples)

## Examples

Check a dialog link without writing files.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

int main() {
    ExProject project;
    std::string err;
    auto read = [](const std::string& file, std::string& xml) {
        xml = file == "ui.xml"
            ? R"(<Screen w="240" h="120"><Button id="show"/></Screen>)"
            : R"(<Screen w="80" h="60"/>)";
        return true;
    };
    const char* manifest = R"(<Project startup="home">
        <Window id="home" file="ui.xml"/>
        <Dialog id="prefs" file="prefs.xml"/>
    </Project>)";
    if (!ExProject::parse(manifest, "demo.xml", project, err, read)) return 1;
    if (!project.setLink("home", "show", "open", "prefs", err)) return 2;
    if (project.replaceScreen("home", R"(<Screen w="240" h="120"/>)", err)) return 3;
    const auto* link = project.link("home", "show");
    if (!link) return 4;
    std::puts(link->target.c_str());
    return 0;
}
```

The replacement lacks `show` and would break the link, so the project rejects it. The program prints `prefs`, the target of the original link.
