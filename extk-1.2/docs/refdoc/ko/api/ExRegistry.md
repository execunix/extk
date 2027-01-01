# ExRegistry 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExRegistry.md)

XML 태그로 위젯의 생성 함수, 속성과 이벤트를 조회합니다. 화면을 읽을 때는 `ExClass::create`를 호출하고, C++ 코드를 만들 때는 `cppType`과 `cppFactory`를 사용합니다.

[libex2/exux/excore.h](../../../../libex2/exux/excore.h) · [libex2/exux/excore.cpp](../../../../libex2/exux/excore.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`add`](#add) · [`find`](#find) · [`all`](#find) · [`findProp`](#findprop) · [`hasEvent`](#findprop) · [`collectProps`](#findprop) · [`exParseValue`](#exparsevalue) · [`exTypeName`](#exparsevalue) · [`exFormatValue`](#exparsevalue) · [`exParseColor`](#exparsecolor) · [`exFormatColor`](#exparsecolor) · [`exCppValue`](#excppvalue) · [`exCppString`](#excppvalue) · [`exIsIdentifier`](#excppvalue)

## add

사용자 위젯의 클래스 정보를 등록합니다.

**Synopsis**

```cpp
#include <exux2.h>

static void add(const ExClass* klass);
```

**Arguments**

- `klass` — 위젯의 태그, 생성 함수와 속성 표를 담은 클래스 정보입니다.

**Library**

`libexux` → `libex2`

**Description**

등록할 때 객체를 복사하지 않고 포인터를 저장합니다. `klass`와 그 안에서 참조하는 이름 및 표를 계속 유지합니다. 초기화 단계에서 등록을 마치고 조회 도중에는 등록 목록을 바꾸지 않습니다. 이미 등록한 태그를 다시 추가하면 먼저 등록한 항목을 유지합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯 등록과 속성 처리.

**See also**

[`ExRegistry::find`](ExRegistry.md#find) · [`ExClass::findProp`](ExRegistry.md#findprop) · [예제](#examples)

## find

태그로 클래스 정보를 찾거나 전체 목록을 읽습니다.

**Synopsis**

```cpp
#include <exux2.h>

static const ExClass* find(const char* tag);
static const std::vector<const ExClass*>& all();
```

**Arguments**

- `tag` — `Label`처럼 대소문자를 구분하는 널 종료 태그 이름입니다.

**Library**

`libexux` → `libex2`

**Description**

`all()`을 처음 호출할 때 기본 위젯을 등록합니다. `find()`도 이 목록을 사용합니다. 등록된 [기본 태그](../../../../extkbldr/WIDGETS.md)에는 문서 루트인 `Screen`과 배치할 수 있는 20종이 있습니다. `Button`은 [ExXmlButton](ExXmlButton.md)으로 연결됩니다.

**Returns**

`find()`는 일치한 클래스의 주소 또는 `nullptr`를, `all()`은 등록 목록의 상수 참조를 반환합니다.

**Classification**

위젯 등록과 속성 처리.

**See also**

[`ExRegistry::add`](ExRegistry.md#add) · [`ExModel::parseFile`](ExModel.md#parsefile) · [예제](#examples)

## findProp

`ExClass`에서 상속받은 속성과 이벤트까지 확인합니다.

**Synopsis**

```cpp
#include <exux2.h>

const ExProp* findProp(const char* name) const noexcept;
bool hasEvent(ExEvent ev) const noexcept;
void collectProps(std::vector<const ExProp*>& out) const;
```

**Arguments**

- `name` — 널 문자로 끝나는 속성 이름입니다.
- `ev` — 검사할 `ExEvent` 값입니다.
- `out` — 속성의 주소를 덧붙일 목록입니다.

**Library**

`libexux` → `libex2`

**Description**

`findProp()`과 `hasEvent()`는 현재 클래스에서 시작해 `base`를 따라갑니다. `collectProps()`는 기반 클래스부터 순서대로 추가합니다. 빈 목록부터 시작하려면 호출 전에 `out`을 비웁니다.

`Image`와 `Label`의 `cppType`은 모두 `ExLabel`입니다. 생성 코드에서 `Image`는 `createImage`를, `Label`은 `create`를 호출합니다. `text`는 `Label`에서만 설정할 수 있습니다.

**Returns**

`findProp()`는 첫 번째 속성의 주소 또는 `nullptr`를 반환합니다. `hasEvent()`는 이벤트를 지원하면 `true`입니다. `collectProps()`는 반환값이 없습니다.

**Classification**

위젯 등록과 속성 처리.

**See also**

[`ExEvent`](ExBasic.md#exevent) · [`ExLabel::createImage`](ExLabel.md#createimage) · [`ExCodegen::generate`](ExCodegen.md#generate) · [예제](#examples)

## exParseValue

XML 속성의 문자열과 `ExValue`를 변환합니다.

**Synopsis**

```cpp
#include <exux2.h>

const char* exTypeName(ExType type) noexcept;
bool exParseValue(const ExProp& prop, const std::string& text, ExValue& out,
                  std::string& err);
std::string exFormatValue(const ExProp& prop, const ExValue& v);
```

**Arguments**

- `type`, `prop` — 속성 타입과 범위, 선택지를 정의한 속성 정보입니다.
- `text`, `out`, `err` — 입력 문자열, 변환한 값과 실패 원인입니다.
- `v` — 형식에 맞춰 출력할 값입니다.

**Library**

`libexux` → `libex2`

**Description**

정수는 `minv`와 `maxv`를 포함한 범위에 있어야 합니다. 불리언은 `true`, `false`, `1`, `0`을 받습니다. 플래그는 쉼표로 구분하며 `none`은 0입니다. `ExValue::i`에 수치, 색과 선택 값을 저장하고 `s`에 문자열, 글꼴과 이미지 ID를 저장합니다. 변환을 시작할 때 `out`을 초기화하므로 성공을 확인한 뒤 값을 사용합니다.

**Returns**

각각 타입 이름, 변환 성공 여부, XML에 쓸 속성 문자열을 반환합니다. 변환 실패 시 `err`에 이유를 기록합니다.

**Classification**

위젯 등록과 속성 처리.

**See also**

[`ExBasic::setProp`](ExBasic.md#setprop) · [`exParseColor`](ExRegistry.md#exparsecolor) · [예제](#examples)

## exParseColor

XML 색 표현과 ARGB 정수를 변환합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool exParseColor(const std::string& text, uint32& out);
std::string exFormatColor(uint32 argb);
```

**Arguments**

- `text` — 색 이름 또는 `#RGB`, `#RRGGBB`, `#RRGGBBAA` 형식의 값입니다.
- `out`, `argb` — `0xAARRGGBB` 형식의 출력값과 입력값입니다.

**Library**

`libexux` → `libex2`

**Description**

XML에서 끝에 쓴 알파 값은 정수의 상위 8비트로 옮깁니다. `#1234AB80`은 `0x801234AB`입니다. 알파를 생략하면 `FF`를 사용합니다.

**Returns**

`exParseColor()`는 유효한 색이면 `true`입니다. `exFormatColor()`는 불투명한 색을 6자리로, 나머지는 8자리로 반환합니다.

**Classification**

위젯 등록과 속성 처리.

**See also**

[`exParseValue`](ExRegistry.md#exparsevalue) · [예제](#examples)

## exCppValue

속성 값을 C++ 소스에 쓸 표현식으로 바꿉니다.

**Synopsis**

```cpp
#include <exux2.h>

std::string exCppValue(const ExProp& prop, const ExValue& v);
std::string exCppString(const std::string& utf8);
bool exIsIdentifier(const std::string& s) noexcept;
```

**Arguments**

- `prop`, `v` — 속성 정보와 검증한 값입니다.
- `utf8`, `s` — 문자열 리터럴의 원문과 검사할 식별자입니다.

**Library**

`libexux` → `libex2`

**Description**

`exCppValue()`는 생성 코드의 설정 함수에 전달할 값을 만들고 `exCppString()`은 큰따옴표를 포함한 문자열 리터럴을 만듭니다. `exIsIdentifier()`는 ASCII 영문자나 밑줄로 시작하고 이후 숫자도 허용하며 툴킷이 예약한 키워드는 거부합니다. 위젯 ID와 함수 이름 사이의 충돌은 코드 생성 단계에서 따로 검사합니다.

**Returns**

앞의 두 함수는 C++ 표현식을 반환합니다. `exIsIdentifier()`는 식별자 검사를 통과하면 `true`입니다.

**Classification**

위젯 등록과 속성 처리.

**See also**

[`ExCodegen::generate`](ExCodegen.md#generate) · [예제](#examples)

## Examples

두 태그가 사용하는 생성 함수와 `text` 속성 지원 여부를 비교합니다.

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

`Image ExLabel::createImage text=0`과 `Label ExLabel::create text=1`을 차례로 출력합니다.
