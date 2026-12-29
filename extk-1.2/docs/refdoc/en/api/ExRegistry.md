# ExRegistry class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExRegistry.md)

Look up the widget factory, properties, and events for an XML tag. Runtime loading calls `ExClass::create`. C++ generation uses `cppType` and `cppFactory`.

[libex2/exux/excore.h](../../../../libex2/exux/excore.h) · [libex2/exux/excore.cpp](../../../../libex2/exux/excore.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`add`](#add) · [`find`](#find) · [`all`](#find) · [`findProp`](#findprop) · [`hasEvent`](#findprop) · [`collectProps`](#findprop) · [`exParseValue`](#exparsevalue) · [`exTypeName`](#exparsevalue) · [`exFormatValue`](#exparsevalue) · [`exParseColor`](#exparsecolor) · [`exFormatColor`](#exparsecolor) · [`exCppValue`](#excppvalue) · [`exCppString`](#excppvalue) · [`exIsIdentifier`](#excppvalue)

## add

Register a custom widget descriptor.

**Synopsis**

```cpp
#include <exux2.h>

static void add(const ExClass* klass);
```

**Arguments**

- `klass` — Descriptor containing the tag, factory, and property table.

**Library**

`libextk` → `libex2`

**Description**

The registry stores a pointer. Keep the descriptor, its strings, and its tables alive. Finish registration during initialization and leave the registry unchanged during lookups. Adding the same tag again keeps the first entry.

**Returns**

No return value.

**Classification**

Widget registration and property handling.

**See also**

[`ExRegistry::find`](ExRegistry.md#find) · [`ExClass::findProp`](ExRegistry.md#findprop) · [Examples](#examples)

## find

Find a descriptor by tag or read the entire registry.

**Synopsis**

```cpp
#include <exux2.h>

static const ExClass* find(const char* tag);
static const std::vector<const ExClass*>& all();
```

**Arguments**

- `tag` — Null-terminated, case-sensitive tag name such as `Label`.

**Library**

`libextk` → `libex2`

**Description**

The first call to `all()` registers the built-in widgets. `find()` consults the same list. The [built-in tags](../../../../extkbldr/WIDGETS.md) include the `Screen` root and 19 types available for placement. `Button` maps to [ExXmlButton](ExXmlButton.md).

**Returns**

`find()` returns the matching descriptor or `nullptr`. `all()` returns a const reference to the registry.

**Classification**

Widget registration and property handling.

**See also**

[`ExRegistry::add`](ExRegistry.md#add) · [`ExModel::parseFile`](ExModel.md#parsefile) · [Examples](#examples)

## findProp

Inspect an `ExClass` including inherited properties and events.

**Synopsis**

```cpp
#include <exux2.h>

const ExProp* findProp(const char* name) const noexcept;
bool hasEvent(ExEvent ev) const noexcept;
void collectProps(std::vector<const ExProp*>& out) const;
```

**Arguments**

- `name` — Null-terminated property name.
- `ev` — The `ExEvent` to test.
- `out` — List to append property pointers to.

**Library**

`libextk` → `libex2`

**Description**

`findProp()` and `hasEvent()` start at the current class and follow `base`. `collectProps()` appends base properties first. Clear `out` before the call to start with an empty list.

Both `Image` and `Label` have `ExLabel` as their `cppType`. Generated code calls `createImage` for `Image` and `create` for `Label`. Of these two tags, only `Label` accepts `text`.

**Returns**

`findProp()` returns the first matching property or `nullptr`. `hasEvent()` returns `true` for a supported event. `collectProps()` has no return value.

**Classification**

Widget registration and property handling.

**See also**

[`ExEvent`](ExBasic.md#exevent) · [`ExLabel::createImage`](ExLabel.md#createimage) · [`ExCodegen::generate`](ExCodegen.md#generate) · [Examples](#examples)

## exParseValue

Convert between XML attribute text and `ExValue`.

**Synopsis**

```cpp
#include <exux2.h>

const char* exTypeName(ExType type) noexcept;
bool exParseValue(const ExProp& prop, const std::string& text, ExValue& out,
                  std::string& err);
std::string exFormatValue(const ExProp& prop, const ExValue& v);
```

**Arguments**

- `type`, `prop` — Type and property descriptor defining the range or choices.
- `text`, `out`, `err` — Input text, parsed value, and error destination.
- `v` — Value to format.

**Library**

`libextk` → `libex2`

**Description**

Integer bounds `minv` and `maxv` are inclusive. Booleans accept `true`, `false`, `1`, and `0`. Separate flags with commas and use `none` for zero. `ExValue::i` holds numbers, colors, and choices. `s` holds strings, font IDs, and image IDs. Parsing resets `out` first, so check for success before using the value.

**Returns**

The functions return the type name, conversion success, and formatted attribute text, respectively. A failed conversion sets `err`.

**Classification**

Widget registration and property handling.

**See also**

[`ExBasic::setProp`](ExBasic.md#setprop) · [`exParseColor`](ExRegistry.md#exparsecolor) · [Examples](#examples)

## exParseColor

Convert between XML colors and ARGB integers.

**Synopsis**

```cpp
#include <exux2.h>

bool exParseColor(const std::string& text, uint32& out);
std::string exFormatColor(uint32 argb);
```

**Arguments**

- `text` — Color name or `#RGB`, `#RRGGBB`, or `#RRGGBBAA` value.
- `out`, `argb` — Output and input in `0xAARRGGBB` form.

**Library**

`libextk` → `libex2`

**Description**

The last pair of hex digits in an eight-digit XML color becomes the high byte of the integer. `#1234AB80` maps to `0x801234AB`. Omitted alpha defaults to `FF`.

**Returns**

`exParseColor()` returns `true` for a valid color. `exFormatColor()` returns six hex digits for opaque colors and eight for other colors, preceded by `#`.

**Classification**

Widget registration and property handling.

**See also**

[`exParseValue`](ExRegistry.md#exparsevalue) · [Examples](#examples)

## exCppValue

Format a property value as a C++ expression.

**Synopsis**

```cpp
#include <exux2.h>

std::string exCppValue(const ExProp& prop, const ExValue& v);
std::string exCppString(const std::string& utf8);
bool exIsIdentifier(const std::string& s) noexcept;
```

**Arguments**

- `prop`, `v` — Descriptor and validated value.
- `utf8`, `s` — Text for a string literal and identifier to check.

**Library**

`libextk` → `libex2`

**Description**

`exCppValue()` prepares a setter argument. `exCppString()` builds a quoted literal. Identifiers must start with an ASCII letter or underscore and can then include digits. `exIsIdentifier()` rejects keywords in the toolkit’s reserved list. Code generation separately checks for collisions between widget IDs and function names.

**Returns**

The first two functions return C++ expressions. `exIsIdentifier()` returns `true` if the name passes the identifier check.

**Classification**

Widget registration and property handling.

**See also**

[`ExCodegen::generate`](ExCodegen.md#generate) · [Examples](#examples)

## Examples

Compare the two tags’ factory names and support for `text`.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exux2.h>
#include <cstdio>

int main() {
    for (const char* tag : {"Image", "Label"}) {
        const auto* k = ExRegistry::find(tag);
        if (!k) return 1;
        std::printf("%s %s::%s text=%d\n", tag, k->cppType, k->cppFactory,
                    k->findProp("text") != nullptr);
    }
    return 0;
}
```

The program prints `Image ExLabel::createImage text=0` followed by `Label ExLabel::create text=1`.
