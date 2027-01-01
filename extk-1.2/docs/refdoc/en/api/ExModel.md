# ExModel struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExModel.md)

`ExModel` validates a screen’s structure and properties before widget creation. [ExDoc](ExDoc.md) and [ExCodegen](ExCodegen.md) use the same model and apply properties in the same order at runtime and in generated C++.

[libex2/exux/exdoc.h](../../../../libex2/exux/exdoc.h) · [libex2/exux/exdoc.cpp](../../../../libex2/exux/exdoc.cpp)

[`parseFile`](#parsefile) · [`parseString`](#parsefile) · [`ok`](#ok) · [`count`](#ok) · [`report`](#ok) · [`findProp`](#findprop) · [`intProp`](#findprop) · [`resolve`](#resolve)

## parseFile

Validate a screen file or XML in memory.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool parseFile(const std::string& path, ExModel& out);
static bool parseString(const std::string& xml, const std::string& baseDir, ExModel& out);
```

**Arguments**

- `path` — Path to a `<Screen>` file.
- `xml` — UTF-8 screen source.
- `baseDir` — Base directory for relative resource paths.
- `out` — Model receiving the root, resource declarations, and diagnostics.

**Library**

`libexux` → `libex2`

**Description**

The root must be a `<Screen>` with positive `w` and `h`. Place `<Resources>` directly under the root. The reader looks up tags and properties in [ExRegistry](ExRegistry.md). Duplicate widget IDs, unsupported events, and invalid property values are errors. Missing files and references to undeclared resources produce warnings.

Both functions clear the old root, resources, and diagnostics first. `parseFile()` sets the path and base directory. `parseString()` preserves the existing `out.path`. Use a fresh model for an unrelated string. Parsing leaves the displayed widgets unchanged until the app calls [ExDoc::build](ExDoc.md#build).

**Returns**

Returns `out.ok()`. A failed parse can leave a partial tree, so a non-null root alone does not establish success.

**Classification**

XML screen document processing.

**See also**

[`ExXml::parse`](ExXml.md#parse) · [`ExModel::ok`](ExModel.md#ok) · [`ExDoc::load`](ExDoc.md#load) · [Examples](#examples)

## ok

Check the validation result and count diagnostics by level.

**Synopsis**

```cpp
#include <exbuilder.h>

bool ok() const noexcept;
size_t count(ExDiag::Level level) const noexcept;
std::string report() const;
```

**Arguments**

- `level` — Either `ExDiag::Error` or `ExDiag::Warning`.

**Library**

`libexux` → `libex2`

**Description**

Each `ExDiag` in `diags` contains `level`, `line`, and `message`. `report()` formats one diagnostic per line and uses `<string>` for an empty path. `ok()` reads the stored root and diagnostics. Parse the source again to revalidate after manual changes.

**Returns**

`ok()` returns `true` if a root exists and there are no errors. `count()` returns the number at the requested level. `report()` returns the diagnostic text.

**Classification**

XML screen document processing.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExDoc::diagnostics`](ExDoc.md#diagnostics) · [Examples](#examples)

## findProp

Read a property specified on an `ExModelNode`.

**Synopsis**

```cpp
#include <exbuilder.h>

const ExValue* findProp(const char* name) const noexcept;
int32 intProp(const char* name, int32 def) const noexcept;
```

**Arguments**

- `name` — XML property name.
- `def` — Integer to use for an absent property.

**Library**

`libexux` → `libex2`

**Description**

`props` excludes the ID and events. An omitted `id` receives a generated name such as `label1` that avoids explicit IDs, and `autoId` is set. Events go into `events`. Radio buttons apply `group` before `checked`. Position and size take effect together after the remaining properties.

**Returns**

`findProp()` returns a pointer to the node’s value or `nullptr`. `intProp()` converts the value’s `i` field to `int32` or returns `def` if absent.

**Classification**

XML screen document processing.

**See also**

[`ExClass::findProp`](ExRegistry.md#findprop) · [`ExDoc::build`](ExDoc.md#build) · [Examples](#examples)

## resolve

Resolve a resource path relative to the document.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::string resolve(const std::string& baseDir, const std::string& file);
```

**Arguments**

- `baseDir` — Screen file directory.
- `file` — Path stored in `ExResDecl::file`.

**Library**

`libexux` → `libex2`

**Description**

`resolve()` uses [`ExPath::join()`](ExPath.md#join) to resolve relative paths without checking whether the file exists.

**Returns**

Returns an empty or absolute file path unchanged. Otherwise returns the joined path.

**Classification**

XML screen document processing.

**See also**

[`ExPath::join`](ExPath.md#join) · [`ExRes`](ExRes.md) · [Examples](#examples)

## Examples

Check how automatic IDs avoid an explicit ID.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

int main() {
    ExModel model;
    const char* xml = R"(<Screen w="240" h="80"><Label/><Label id="label1"/></Screen>)";
    if (!ExModel::parseString(xml, ".", model)) return 1;
    const auto& first = *model.root->children.at(0);
    std::printf("%s %d\n", first.id.c_str(), model.root->intProp("w", 0));
    return first.autoId && first.id == "label2" ? 0 : 2;
}
```

The program prints `label2 240` because the second label reserves `label1`.
