# ExXml class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExXml.md)

`ExXml` reads UTF-8 XML elements, attributes, and text into a tree. Use [ExModel](ExModel.md) to check screen tags and properties before creating widgets.

[libex2/exux/exxml.h](../../../../libex2/exux/exxml.h) · [libex2/exux/exxml.cpp](../../../../libex2/exux/exxml.cpp)

[`parse`](#parse) · [`parseFile`](#parse) · [`attr`](#attr) · [`findAttr`](#attr) · [`write`](#write) · [`escape`](#write)

## parse

Read a single root element from a string or file.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::unique_ptr<ExXmlNode> parse(const std::string& src, ExXmlError& err);
static std::unique_ptr<ExXmlNode> parseFile(const std::string& path, ExXmlError& err);
```

**Arguments**

- `src` — UTF-8 XML text.
- `path` — UTF-8 file path.
- `err` — Receives the line number and error message.

**Library**

`libexux` → `libex2`

**Description**

The reader handles paired tags, attributes, comments, CDATA, predefined entities, and numeric character references. The root is at depth 0 and depths above 64 fail. DTDs are unsupported. Namespace prefixes remain part of the name. The `children` collection owns the child nodes. The `text` field contains the element’s concatenated character data with surrounding whitespace removed.

**Returns**

Returns an owning pointer to the root on success or `nullptr` on a read or syntax error. If the file cannot be opened, `err.line` is 0.

**Classification**

XML screen document processing.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExProject::parse`](ExProject.md#parse) · [Examples](#examples)

## attr

Look up an attribute value and its source location in an `ExXmlNode`.

**Synopsis**

```cpp
#include <exbuilder.h>

const ExXmlAttr* findAttr(const char* key) const noexcept;
const char* attr(const char* key, const char* def = nullptr) const noexcept;
```

**Arguments**

- `key` — Case-sensitive attribute name.
- `def` — Pointer to return if the attribute is missing.

**Library**

`libexux` → `libex2`

**Description**

Read `name`, `value`, and `line` from the result of `findAttr()`. Use `attr()` for just the value. Keep the node and its attribute storage alive while reading pointers into it.

**Returns**

`findAttr()` returns the matching attribute or `nullptr`. `attr()` returns the value even if empty and returns `def` only for a missing attribute.

**Classification**

XML screen document processing.

**See also**

[`ExXml::parse`](ExXml.md#parse) · [Examples](#examples)

## write

Serialize an element or escape a string.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::string escape(const std::string& s);
static void write(const ExXmlNode& node, std::string& out, int depth = 0);
```

**Arguments**

- `s` — Unescaped input.
- `node` — Root of the subtree to write.
- `out` — String to append to.
- `depth` — Nonnegative initial indentation level.

**Library**

`libexux` → `libex2`

**Description**

`escape()` converts `<`, `>`, `&`, double quotes, and LF. `write()` indents by two spaces per level and writes text before children. Clear `out` before starting a new document. Serialization does not preserve comments, original whitespace, or the interleaving of text and children.

**Returns**

`escape()` returns the escaped string. `write()` has no return value.

**Classification**

XML screen document processing.

**See also**

[`ExXml::parse`](ExXml.md#parse) · [`ExProject::toXml`](ExProject.md#toxml) · [Examples](#examples)

## Examples

Distinguish an empty attribute from a missing one, then serialize the element.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

int main() {
    ExXmlError error{};
    auto root = ExXml::parse(R"(<Label text="" id="title"/>)", error);
    if (!root || !root->attr("text") || root->attr("src")) return 1;
    std::string out;
    ExXml::write(*root, out);
    std::fputs(out.c_str(), stdout);
    return 0;
}
```

The program prints `<Label text="" id="title"/>`. The element alone fails screen validation, which requires a `<Screen>` root.
