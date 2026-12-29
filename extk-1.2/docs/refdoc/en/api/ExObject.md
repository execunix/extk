# ExObject class

[API index](README.md) · [Class hierarchy](ClassHierarchy.md#libec2) · [Examples](#examples) · [한국어](../../ko/api/ExObject.md)

Use an `ExObject*` to inspect the type registered with EXTK. For example, [ExWatch](ExWatch.md) derives from [ExThread](ExThread.md), so `ExIsBase<ExThread>()` returns true and `ExIsType<ExThread>()` returns false for an `ExWatch` object.

[libex2/excu/exobject.h](../../../../libex2/excu/exobject.h)

[`getTypeName`](#gettypename) · [`getDynamicTypeInfo`](#gettypename) · [`getStaticTypeInfo`](#gettypename) · [`ExIsBase`](#exisbase) · [`ExIsType`](#exisbase) · [`ExTypeInfo::isBase`](#exisbase) · [`Ex_DECLARE_TYPEINFO`](#ex_declare_typeinfo)

## getTypeName

**Synopsis**

```cpp
#include <excu2.h>

const char* getTypeName() const;
virtual const ExTypeInfo* getDynamicTypeInfo() const;
static const ExTypeInfo* getStaticTypeInfo();
```

**Arguments**

None.

**Library**

`libec2` / `libex2`

**Description**

`ExThread::getStaticTypeInfo()` retrieves the type information for `ExThread`. Calling `getDynamicTypeInfo()` on an object via an `ExThread*` invokes a virtual function. An `ExWatch` object returns the type information for `ExWatch`.

Include `<excu2.h>` for a console app or `<extk2.h>` for a GUI app. Register a subclass with [`Ex_DECLARE_TYPEINFO`](#ex_declare_typeinfo). The `ExObject` constructor and virtual destructor are `protected`. Follow the lifetime rules of the concrete subclass.

**Returns**

`getTypeName()` returns the registered name as a null-terminated string. The other two functions return pointers to `ExTypeInfo` objects with static storage duration. The caller must not free the returned memory.

**Classification**

Runtime type queries. Call during the lifetime of the object.

**See also**

[`ExIsBase`](#exisbase) · [ExTimer](ExTimer.md) · [Examples](#examples)

## ExIsBase

**Synopsis**

```cpp
#include <excu2.h>

template <typename T> inline bool ExIsBase(const ExObject* obj);
template <typename T> inline bool ExIsType(const ExObject* obj);

// ExTypeInfo
bool isBase(const ExTypeInfo* type) const noexcept;
```

**Arguments**

- `T` is the type to compare against. It provides `getStaticTypeInfo()`.
- `obj` points to a live object. Both functions dereference the pointer, so never pass `nullptr`.
- `type` — Address of the type descriptor to compare.

**Library**

`libec2` / `libex2`

**Description**

`ExIsBase<T>()` calls `obj->getDynamicTypeInfo()->isBase(T::getStaticTypeInfo())`. Starting with the current type, `isBase()` follows the base classes and returns `true` if any descriptor address matches `type`. [`ExDoc::get<T>()`](ExDoc.md#find) uses the same check after locating a widget. `ExIsType<T>()` compares the dynamic type information only with the static type information of `T`. Neither template converts the pointer.

**Returns**

`ExIsBase<T>()` returns `true` if the registered type is `T` or derives from `T`. `ExIsType<T>()` returns `true` only for an exact match.

**Classification**

Runtime type queries.

**See also**

[`getTypeName`](#gettypename) · [Comparing widget types](ClassHierarchy.md#examples) · [Examples](#examples)

## Ex_DECLARE_TYPEINFO

Declare a derived class’s own type descriptor.

**Synopsis**

```cpp
#include <excu2.h>

Ex_DECLARE_TYPEINFO(ClassName, BaseClass)
```

**Arguments**

- `ClassName` — Derived class being declared.
- `BaseClass` — Base class to follow in the descriptor chain.

**Library**

`libec2` / `libex2`

**Description**

Use the macro in the derived class’s `public` section. It overrides `getDynamicTypeInfo()` and defines `getStaticTypeInfo()` with the class name and base descriptor. A subclass without its own declaration reports its inherited descriptor.

**Value**

Expands to two member functions that expose type information.

**Classification**

Shared type information for console and GUI apps.

**See also**

[`ExObject::getTypeName`](ExObject.md#gettypename) · [`ExIsBase`](ExObject.md#exisbase) · [Examples](#examples)

## Examples

Check the type name and both comparisons in a console app before starting a timer.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <excu2.h>
#include <cassert>
#include <cstring>

int main() {
    ExTimer timer;
    const ExObject* obj = &timer;
    assert(std::strcmp(obj->getTypeName(), "ExTimer") == 0);
    assert(ExIsBase<ExObject>(obj));
    assert(!ExIsType<ExObject>(obj));
    assert(ExIsBase<ExTimer>(obj) && ExIsType<ExTimer>(obj));
    assert(!ExIsBase<ExThread>(obj));
    assert(obj->getDynamicTypeInfo()->isBase(ExObject::getStaticTypeInfo()));
}
```

Both `ExTimer` and `ExThread` derive directly from `ExObject`. The last call to `ExIsBase<ExThread>()` therefore returns `false`.
