# ExModel 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExModel.md)

`ExModel`은 위젯을 생성하기 전에 화면 구조와 속성을 검증합니다. [ExDoc](ExDoc.md)과 [ExCodegen](ExCodegen.md)이 같은 모델을 사용하므로 실행 중 화면을 만들 때와 C++ 코드를 생성할 때 같은 속성 적용 순서를 따릅니다.

[libex2/exux/exdoc.h](../../../../libex2/exux/exdoc.h) · [libex2/exux/exdoc.cpp](../../../../libex2/exux/exdoc.cpp)

[`parseFile`](#parsefile) · [`parseString`](#parsefile) · [`ok`](#ok) · [`count`](#ok) · [`report`](#ok) · [`findProp`](#findprop) · [`intProp`](#findprop) · [`resolve`](#resolve)

## parseFile

화면 파일 또는 메모리에 있는 XML을 검증합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool parseFile(const std::string& path, ExModel& out);
static bool parseString(const std::string& xml, const std::string& baseDir, ExModel& out);
```

**Arguments**

- `path` — `<Screen>` 파일 경로입니다.
- `xml` — UTF-8로 작성한 화면 원문입니다.
- `baseDir` — 상대 리소스 경로의 기준 디렉터리입니다.
- `out` — 루트와 리소스 선언, 진단 목록을 받는 모델입니다.

**Library**

`libexux` → `libex2`

**Description**

루트는 양수인 `w`와 `h`를 가진 `<Screen>`이어야 합니다. `<Resources>`는 루트 바로 아래에 둡니다. 태그와 속성은 [ExRegistry](ExRegistry.md)에서 찾습니다. 중복 위젯 ID, 지원하지 않는 이벤트와 잘못된 속성 값은 오류입니다. 리소스 파일이 없거나 참조한 리소스 ID를 선언하지 않으면 경고합니다.

두 함수 모두 이전 루트, 리소스와 진단을 먼저 지웁니다. `parseFile()`은 경로와 기준 디렉터리를 설정하고 `parseString()`은 기존 `out.path`를 유지합니다. 문자열을 별개 문서로 읽으려면 새 모델을 사용합니다. 현재 표시 중인 위젯은 [ExDoc::build](ExDoc.md#build)를 호출하기 전까지 바뀌지 않습니다.

**Returns**

`out.ok()`의 결과를 반환합니다. 오류가 있어도 일부 노드가 남을 수 있으므로 루트의 유무만으로 성공을 판단하지 않습니다.

**Classification**

XML 화면 문서 처리.

**See also**

[`ExXml::parse`](ExXml.md#parse) · [`ExModel::ok`](ExModel.md#ok) · [`ExDoc::load`](ExDoc.md#load) · [예제](#examples)

## ok

검증 결과를 확인하고 수준별로 진단을 집계합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool ok() const noexcept;
size_t count(ExDiag::Level level) const noexcept;
std::string report() const;
```

**Arguments**

- `level` — `ExDiag::Error` 또는 `ExDiag::Warning`입니다.

**Library**

`libexux` → `libex2`

**Description**

`diags`의 각 `ExDiag`에는 `level`, `line`, `message`가 있습니다. `report()`는 진단 한 건을 한 줄에 표시하고 경로가 비어 있으면 `<string>`을 사용합니다. `ok()`는 저장된 루트와 진단을 읽으므로 모델을 직접 변경한 뒤 다시 검증하려면 원문을 파싱합니다.

**Returns**

`ok()`는 루트가 있고 오류가 없으면 `true`입니다. `count()`는 지정한 수준의 진단 수를, `report()`는 진단 문자열을 반환합니다.

**Classification**

XML 화면 문서 처리.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExDoc::diagnostics`](ExDoc.md#diagnostics) · [예제](#examples)

## findProp

`ExModelNode`에서 명시한 속성 값을 읽습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

const ExValue* findProp(const char* name) const noexcept;
int32 intProp(const char* name, int32 def) const noexcept;
```

**Arguments**

- `name` — XML 속성 이름입니다.
- `def` — 속성이 없을 때 사용할 정수입니다.

**Library**

`libexux` → `libex2`

**Description**

`props`에는 `id`와 이벤트를 제외한 속성이 들어갑니다. `id`가 없으면 명시한 이름과 겹치지 않게 `label1` 같은 ID를 만들고 `autoId`를 설정합니다. 이벤트는 `events`에 저장합니다. 라디오 버튼의 `group`은 `checked`보다 먼저 적용합니다. 크기와 위치는 나머지 속성을 설정한 뒤 한 번에 적용합니다.

**Returns**

`findProp()`는 노드가 소유한 값의 주소 또는 `nullptr`를 반환합니다. `intProp()`는 값의 `i`를 `int32`로 변환하거나 속성이 없으면 `def`를 반환합니다.

**Classification**

XML 화면 문서 처리.

**See also**

[`ExClass::findProp`](ExRegistry.md#findprop) · [`ExDoc::build`](ExDoc.md#build) · [예제](#examples)

## resolve

리소스 경로를 문서 위치를 기준으로 구합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::string resolve(const std::string& baseDir, const std::string& file);
```

**Arguments**

- `baseDir` — 화면 파일의 디렉터리입니다.
- `file` — `ExResDecl::file`에 저장한 경로입니다.

**Library**

`libexux` → `libex2`

**Description**

상대 경로를 [`ExPath::join()`](ExPath.md#join) 규칙으로 결합합니다. 이 호출은 파일의 존재 여부를 검사하지 않습니다.

**Returns**

파일명이 비어 있거나 절대 경로이면 원래 값을, 그 밖에는 결합한 경로를 반환합니다.

**Classification**

XML 화면 문서 처리.

**See also**

[`ExPath::join`](ExPath.md#join) · [`ExRes`](ExRes.md) · [예제](#examples)

## Examples

명시한 ID와 자동 ID가 충돌하지 않는지 확인합니다.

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

두 번째 라벨이 `label1`을 먼저 확보하므로 `label2 240`을 출력합니다.
