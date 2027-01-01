# ExXml 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExXml.md)

`ExXml`은 UTF-8 XML의 요소, 속성과 텍스트를 트리로 읽습니다. 위젯을 만들기 전에 화면의 태그와 속성까지 검사하려면 [ExModel](ExModel.md)을 사용합니다.

[libex2/exux/exxml.h](../../../../libex2/exux/exxml.h) · [libex2/exux/exxml.cpp](../../../../libex2/exux/exxml.cpp)

[`parse`](#parse) · [`parseFile`](#parse) · [`attr`](#attr) · [`findAttr`](#attr) · [`write`](#write) · [`escape`](#write)

## parse

문자열이나 파일에서 루트 요소 하나를 읽습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::unique_ptr<ExXmlNode> parse(const std::string& src, ExXmlError& err);
static std::unique_ptr<ExXmlNode> parseFile(const std::string& path, ExXmlError& err);
```

**Arguments**

- `src` — UTF-8 XML 문자열입니다.
- `path` — UTF-8 파일 경로입니다.
- `err` — 오류가 발생한 행 번호와 메시지를 받습니다.

**Library**

`libexux` → `libex2`

**Description**

시작 태그와 끝 태그, 속성, 주석, CDATA, 미리 정의된 엔터티와 숫자 문자 참조를 읽습니다. 루트의 깊이는 0이며 깊이가 64를 넘으면 실패합니다. DTD는 지원하지 않으며 네임스페이스 접두어는 이름의 일부로 취급합니다. `children`은 자식 노드를 소유합니다. `text`에는 요소의 문자 데이터를 이어 붙이고 양 끝의 공백을 제거한 값이 들어갑니다.

**Returns**

성공하면 루트를 소유하는 포인터를, 읽기 또는 구문 오류가 있으면 `nullptr`를 반환합니다. 파일을 열 수 없으면 `err.line`은 0입니다.

**Classification**

XML 화면 문서 처리.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExProject::parse`](ExProject.md#parse) · [예제](#examples)

## attr

`ExXmlNode`에서 속성의 값과 원본 위치를 찾습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

const ExXmlAttr* findAttr(const char* key) const noexcept;
const char* attr(const char* key, const char* def = nullptr) const noexcept;
```

**Arguments**

- `key` — 대소문자를 구분하는 속성 이름입니다.
- `def` — 속성이 없을 때 반환할 포인터입니다.

**Library**

`libexux` → `libex2`

**Description**

`findAttr()`로 찾은 항목의 `name`, `value`, `line`을 읽습니다. 값만 필요하면 `attr()`를 호출합니다. 반환된 포인터로 값을 읽는 동안 노드와 속성 저장소를 유지합니다.

**Returns**

`findAttr()`는 일치하는 속성의 주소 또는 `nullptr`를 반환합니다. `attr()`는 값이 빈 문자열이어도 그대로 반환하며 속성이 없을 때만 `def`를 반환합니다.

**Classification**

XML 화면 문서 처리.

**See also**

[`ExXml::parse`](ExXml.md#parse) · [예제](#examples)

## write

요소를 XML로 직렬화하거나 문자열을 이스케이프합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::string escape(const std::string& s);
static void write(const ExXmlNode& node, std::string& out, int depth = 0);
```

**Arguments**

- `s` — 이스케이프할 원문입니다.
- `node` — 출력할 하위 트리의 루트입니다.
- `out` — 결과를 덧붙일 문자열입니다.
- `depth` — 0 이상의 시작 들여쓰기 단계입니다.

**Library**

`libexux` → `libex2`

**Description**

`escape()`는 `<`, `>`, `&`, 큰따옴표와 줄바꿈(LF)을 변환합니다. `write()`는 단계마다 두 칸을 들여 쓰고, 텍스트를 먼저 쓴 뒤 자식을 출력합니다. 기존 출력에 이어 쓰므로 새 문서를 시작할 때는 `out`을 비웁니다. 주석과 원래의 공백 배치, 텍스트와 자식이 섞인 순서는 보존하지 않습니다.

**Returns**

`escape()`는 변환한 문자열을 반환합니다. `write()`는 반환값이 없습니다.

**Classification**

XML 화면 문서 처리.

**See also**

[`ExXml::parse`](ExXml.md#parse) · [`ExProject::toXml`](ExProject.md#toxml) · [예제](#examples)

## Examples

빈 속성과 없는 속성을 구분한 뒤 XML을 다시 출력합니다.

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

`<Label text="" id="title"/>`을 출력합니다. 이 요소만으로는 `<Screen>` 루트를 요구하는 화면 검사를 통과하지 못합니다.
