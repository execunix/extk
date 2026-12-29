# ExObject 클래스

[API 색인](README.md) · [클래스 계층도](ClassHierarchy.md#libec2) · [사용 예제](#examples) · [English](../../en/api/ExObject.md)

`ExObject*`로 받은 객체에서 EXTK에 등록된 타입을 확인합니다. 예를 들어 [ExWatch](ExWatch.md)는 [ExThread](ExThread.md)를 상속하므로 `ExIsBase<ExThread>()`는 참이고 `ExIsType<ExThread>()`는 거짓입니다.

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

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

`ExThread::getStaticTypeInfo()`는 `ExThread`의 타입 정보를 조회합니다. 반면 `ExThread*`가 가리키는 객체의 `getDynamicTypeInfo()`를 호출하면 가상 함수가 실행됩니다. 객체가 `ExWatch`이면 `ExWatch`의 타입 정보를 받습니다.

콘솔 앱은 `<excu2.h>`를, GUI 앱은 `<extk2.h>`를 포함합니다. 파생 클래스의 타입 정보는 [`Ex_DECLARE_TYPEINFO`](#ex_declare_typeinfo)로 등록합니다. `ExObject`의 생성자와 가상 소멸자가 `protected`이므로 앱은 구체적인 파생 클래스의 수명 관리 방식을 따릅니다.

**Returns**

`getTypeName()`은 등록된 이름을 담은 널 종료 문자열을 반환합니다. 나머지 두 함수는 정적 수명을 가진 `ExTypeInfo` 객체의 포인터를 반환합니다. 호출자가 반환된 메모리를 해제하지 않습니다.

**Classification**

런타임 타입 조회. 객체의 수명 안에서 호출합니다.

**See also**

[`ExIsBase`](#exisbase) · [ExTimer](ExTimer.md) · [예제](#examples)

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

- `T`는 `getStaticTypeInfo()`를 제공하는 비교 대상 타입입니다.
- `obj`는 수명이 끝나지 않은 객체의 포인터입니다. 두 함수 모두 포인터를 역참조하므로 `nullptr`를 전달하면 안 됩니다.
- `type` — 비교할 타입 정보의 주소입니다.

**Library**

`libec2` / `libex2`

**Description**

`ExIsBase<T>()`는 `obj->getDynamicTypeInfo()->isBase(T::getStaticTypeInfo())`를 호출합니다. `isBase()`는 현재 타입부터 기반 타입까지 차례로 타입 정보의 주소를 비교하고, `type`과 일치하는 주소가 있으면 `true`를 반환합니다. [`ExDoc::get<T>()`](ExDoc.md#find)도 위젯을 찾은 뒤 이 방식으로 타입을 확인합니다. `ExIsType<T>()`는 동적 타입 정보와 `T`의 정적 타입 정보만 비교합니다. 두 템플릿 모두 포인터를 변환하지 않습니다.

**Returns**

`ExIsBase<T>()`는 객체의 등록 타입이 `T`이거나 `T`에서 파생되면 `true`를 반환합니다. `ExIsType<T>()`는 타입 정보가 정확히 일치할 때만 `true`를 반환합니다.

**Classification**

런타임 타입 조회.

**See also**

[`getTypeName`](#gettypename) · [위젯에서 타입 비교](ClassHierarchy.md#examples) · [예제](#examples)

## Ex_DECLARE_TYPEINFO

파생 클래스에 자체 타입 정보를 선언합니다.

**Synopsis**

```cpp
#include <excu2.h>

Ex_DECLARE_TYPEINFO(ClassName, BaseClass)
```

**Arguments**

- `ClassName` — 선언 중인 파생 클래스 이름입니다.
- `BaseClass` — 타입 정보의 다음 단계가 될 기반 클래스입니다.

**Library**

`libec2` / `libex2`

**Description**

파생 클래스의 `public` 영역에 씁니다. 매크로는 `getDynamicTypeInfo()`를 재정의하고 `getStaticTypeInfo()`에 클래스 이름과 기반 타입 정보를 저장합니다. 자체 선언이 없는 파생 클래스는 상속한 타입 정보로 식별됩니다.

**Value**

타입 정보를 조회하는 두 멤버 함수로 확장됩니다.

**Classification**

공통 타입 정보. 콘솔 앱과 GUI 앱에서 사용합니다.

**See also**

[`ExObject::getTypeName`](ExObject.md#gettypename) · [`ExIsBase`](ExObject.md#exisbase) · [예제](#examples)

## Examples

콘솔 앱에서 타이머를 시작하기 전에 타입 이름과 두 가지 비교 결과를 확인합니다.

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

`ExTimer`와 `ExThread`는 모두 `ExObject`를 직접 상속합니다. 따라서 `ExIsBase<ExThread>()`는 `false`를 반환합니다.
