# ExProject 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExProject.md)

한 `<Project>`에 시작 화면 하나와 대화상자 모듈을 묶습니다. 모듈마다 화면 XML과 [ExModel](ExModel.md)을 보관하고, 화면 전환은 위젯의 `onClick`에 연결합니다. 실제 위젯은 [ExProjectView](ExProjectView.md)가 만듭니다.

[libex2/exux/exproject.h](../../../../libex2/exux/exproject.h) · [libex2/exux/exproject.cpp](../../../../libex2/exux/exproject.cpp)

[`load`](#load) · [`parse`](#parse) · [`module`](#module) · [`link`](#module) · [`replaceScreen`](#replacescreen) · [`setLink`](#setlink) · [`toXml`](#toxml) · [`save`](#save) · [`exWriteTextFile`](#exwritetextfile)

## load

프로젝트 파일과 각 모듈의 화면을 함께 읽습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool load(const std::string& file, ExProject& out, std::string& err);
```

**Arguments**

- `file` — 프로젝트 XML 파일명입니다.
- `out` — 검증을 마친 프로젝트를 받습니다.
- `err` — 실패 원인을 받습니다.

**Library**

`libexux` → `libex2`

**Description**

[설정 예제](../../../../extkbldr/ui/settings-project/settings-demo.xml)의 `startup="main"`은 유일한 `<Window>` 모듈을 가리킵니다. `<Dialog>` 모듈은 하나 이상 필요합니다. 각 `file`은 프로젝트 파일 기준 상대 경로입니다. 모듈끼리 같은 파일을 가리키거나 프로젝트 파일 자체를 가리키면 실패합니다.

**Returns**

프로젝트, 화면과 링크가 모두 유효하면 `true`입니다. 실패하면 `false`를 반환하고 기존 `out`을 유지합니다.

**Classification**

화면 프로젝트 관리.

**See also**

[`ExProject::parse`](ExProject.md#parse) · [`ExProjectView::build`](ExProjectView.md#build) · [예제](#examples)

## parse

프로젝트 원문을 검증하고 필요하면 콜백에서 화면 원문을 받습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

using ReadModule = std::function<bool(const std::string& authoredFile, std::string& xml)>;
static bool parse(const std::string& manifest, const std::string& projectFile,
                  ExProject& out, std::string& err, const ReadModule& read = {});
```

**Arguments**

- `manifest`, `projectFile` — 프로젝트 XML과 경로를 해석할 때 기준이 되는 파일명입니다.
- `out`, `err` — 결과 프로젝트와 실패 시 진단을 받습니다.
- `read` — 모듈의 `file` 값을 받아 `xml`에 화면 원문을 쓰고 성공 여부를 반환합니다.

**Library**

`libexux` → `libex2`

**Description**

`read`를 생략하면 각 파일을 직접 읽습니다. 콜백을 지정하면 그 결과만 사용하며 `false`를 반환해도 디스크에서 다시 읽지 않습니다. 모든 화면을 읽은 뒤 [링크 조건](#setlink)을 검사합니다. 메모리에서 읽은 내용을 실제 파일로 저장하려면 같은 원문이라도 [replaceScreen](#replacescreen)으로 저장 대상에 넣습니다.

**Returns**

검증이 끝나 `out`을 교체하면 `true`, 오류가 있어 교체하지 않으면 `false`입니다.

**Classification**

화면 프로젝트 관리.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExProject::load`](ExProject.md#load) · [예제](#examples)

## module

모듈 또는 클릭 링크를 조회합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

const ExProjectModule* module(const std::string& id) const noexcept;
const ExProjectLink* link(const std::string& module, const std::string& widget) const noexcept;
```

**Arguments**

- `id`, `module` — 모듈의 ID입니다.
- `widget` — 링크를 실행할 위젯의 명시적 ID입니다.

**Library**

`libexux` → `libex2`

**Description**

`ExProjectModule`의 `file`은 XML에 쓴 경로이며 `path`는 기준 디렉터리와 결합한 경로입니다. `ExProjectLink`는 출발 모듈과 위젯, 동작, 대상 모듈을 저장합니다. 프로젝트가 소유한 벡터가 바뀌면 이전 포인터를 다시 조회합니다.

**Returns**

일치한 항목의 주소 또는 `nullptr`를 반환합니다.

**Classification**

화면 프로젝트 관리.

**See also**

[`ExProject::setLink`](ExProject.md#setlink) · [`ExProjectView::find`](ExProjectView.md#find) · [예제](#examples)

## replaceScreen

새 화면 원문을 검사하고 저장 대상으로 표시합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool replaceScreen(const std::string& module, const std::string& xml, std::string& err);
```

**Arguments**

- `module` — 변경할 모듈의 ID입니다.
- `xml`, `err` — 새 `<Screen>` 원문과 오류 메시지를 받을 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

원문이 다르면 새 모델을 먼저 만들고 기존 링크가 모두 유효한지 확인합니다. 링크의 출발 위젯을 삭제하기 전에 링크를 해제합니다. 원문이 같아도 다음 [save](#save)의 대상에 포함합니다. 이 호출은 디스크에 쓰지 않습니다.

**Returns**

저장 대상으로 등록하면 `true`입니다. 모듈, 원문 또는 링크가 유효하지 않으면 `false`를 반환하고 이전 화면을 유지합니다.

**Classification**

화면 프로젝트 관리.

**See also**

[`ExProject::setLink`](ExProject.md#setlink) · [`ExProject::save`](ExProject.md#save) · [예제](#examples)

## setLink

위젯의 클릭으로 대화상자를 열거나 닫는 링크를 설정합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool setLink(const std::string& module, const std::string& widget,
             const std::string& action, const std::string& target, std::string& err);
```

**Arguments**

- `module`, `widget` — 출발 모듈과 위젯의 ID입니다.
- `action`, `target` — `open`과 대화상자 ID, `close`와 빈 문자열, 또는 해제할 때 빈 문자열 두 개를 지정합니다.
- `err` — 실패 이유를 받습니다.

**Library**

`libexux` → `libex2`

**Description**

링크를 추가하거나 바꿀 때는 위젯에 명시적 ID가 있어야 하며 `onClick`을 지원하고 별도 클릭 핸들러가 없어야 합니다. `open`은 시작 화면에서 대화상자로 연결하고 `close`는 대화상자에서만 사용합니다. XML에서 `close`에는 `target` 속성을 생략합니다.

**Returns**

성공하면 `true`입니다. 유효한 모듈과 식별자로 이미 없는 링크를 해제해도 성공합니다. 검증 실패 시 `false`를 반환합니다.

**Classification**

화면 프로젝트 관리.

**See also**

[`ExProject::module`](ExProject.md#module) · [`ExProjectView::onModule`](ExProjectView.md#onmodule) · [예제](#examples)

## toXml

프로젝트 구성을 XML 문자열로 만듭니다.

**Synopsis**

```cpp
#include <exbuilder.h>

std::string toXml() const;
```

**Library**

`libexux` → `libex2`

**Description**

시작 모듈, 제목, 화면 파일 참조와 링크를 기록합니다. 화면 원문은 각 모듈의 `xml`에 따로 보관합니다.

**Returns**

직렬화한 프로젝트 문자열을 반환합니다.

**Classification**

화면 프로젝트 관리.

**See also**

[`ExProject::save`](ExProject.md#save) · [`ExXml::write`](ExXml.md#write) · [예제](#examples)

## save

변경한 화면과 프로젝트 파일을 저장합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool save(std::string& err) const;
```

**Arguments**

- `err` — 저장 또는 복구 오류를 받습니다.

**Library**

`libexux` → `libex2`

**Description**

`path`가 비어 있거나 저장할 파일의 대상이 겹치면 실패합니다. 디스크와 내용이 같은 파일은 건너뜁니다. [파일 교체 코드](../../../../libex2/exux/exproject.cpp)는 임시 파일과 백업을 먼저 준비하고 파일별로 교체합니다. 도중에 실패하면 이미 교체한 파일을 역순으로 복구합니다. 복구 자체가 실패할 수도 있으므로 `err`의 `rollback` 메시지를 확인합니다.

**Returns**

모든 저장이 끝나면 대기 목록을 비우고 `true`를 반환합니다. 실패하면 목록을 유지하고 `false`를 반환합니다.

**Classification**

화면 프로젝트 관리.

**See also**

[`ExProject::replaceScreen`](ExProject.md#replacescreen) · [`ExCodegen::write`](ExCodegen.md#write) · [`exWriteTextFile`](#exwritetextfile) · [예제](#examples)

## exWriteTextFile

**Synopsis**

```cpp
#include <exproject.h>

bool exWriteTextFile(const std::string& file, const std::string& text, std::string& err);
```

**Arguments**

- `file` — 저장할 파일의 UTF-8 경로입니다. 빈 문자열이나 널 문자가 포함된 경로는 사용할 수 없습니다.
- `text` — 저장할 내용입니다. 인코딩과 줄바꿈을 변환하지 않습니다.
- `err` — 실패 원인을 받을 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

대상 디렉터리 안에 임시 파일을 만들어 내용을 모두 씁니다. 대상이 일반 파일이면 원본의 권한을 임시 파일에 복사합니다. 준비가 끝나면 임시 파일의 이름을 바꿔 대상 파일을 만들거나 교체합니다. 심볼릭 링크로 지정한 파일은 링크를 유지하고 실제 대상만 교체합니다. 대상이 없는 심볼릭 링크는 거부합니다.

여러 화면과 프로젝트 파일을 함께 저장할 때는 각 파일의 백업과 복구를 처리하는 [`ExProject::save()`](#save)를 사용합니다.

**Returns**

성공하면 `err`를 비우고 `true`를 반환합니다. 경로 확인, 임시 파일 작성, 권한 복사 또는 파일 교체에 실패하면 `err`에 원인을 기록하고 `false`를 반환합니다.

**Classification**

`<exproject.h>`에 선언한 독립 함수입니다. `ExProject` 객체를 만들지 않아도 호출할 수 있습니다.

**See also**

[`ExProject::save`](#save) · [`ExCodegen::write`](ExCodegen.md#write) · [예제](#examples)

## Examples

파일을 쓰지 않고 대화상자 링크를 검사합니다.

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

`show`가 없는 화면으로 바꾸면 링크가 끊어지므로 교체를 거부합니다. 기존 링크의 대상인 `prefs`를 출력합니다.
