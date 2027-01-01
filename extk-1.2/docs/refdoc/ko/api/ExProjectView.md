# ExProjectView 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExProjectView.md)

[ExProject](ExProject.md)의 시작 화면과 대화상자 한 개를 기존 윈도우에 표시합니다. 화면을 표시하는 동안 프로젝트를 유지하고 편집하기 전에는 [reset](#reset)으로 분리합니다.

[libex2/exux/exprojectview.h](../../../../libex2/exux/exprojectview.h) · [libex2/exux/exprojectview.cpp](../../../../libex2/exux/exprojectview.cpp)

[`build`](#build) · [`resize`](#resize) · [`openDialog`](#opendialog) · [`closeDialog`](#opendialog) · [`dialogId`](#opendialog) · [`find`](#find) · [`onModule`](#onmodule) · [`onLink`](#onmodule) · [`onError`](#onmodule) · [`reset`](#reset) · [`lifetime`](#reset)

## build

시작 모듈의 위젯 트리와 링크를 준비합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool build(const ExProject& project, ExWidget* parent, std::string& err,
           int32 width = 0, int32 height = 0);
```

**Arguments**

- `project` — 검증한 프로젝트입니다. 뷰는 프로젝트의 주소를 보관합니다.
- `parent` — 살아 있는 윈도우에 속한 부모 위젯입니다.
- `err` — 실패 원인을 받습니다.
- `width`, `height` — 표시 영역의 너비와 높이입니다.

**Library**

`libexux` → `libex2`

**Description**

양수가 아닌 치수는 축마다 부모의 크기, 시작 화면의 XML 크기 순으로 결정합니다. 부모, 시작 모듈과 치수를 확인한 다음 기존 화면을 내리고 새 패널을 만듭니다. 시작 화면은 [buildIsolated](ExDoc.md#buildisolated)로 만들고 링크와 배치를 적용한 뒤 [onModule](#onmodule)을 호출합니다.

기존 패널을 내린 뒤 새 패널이나 화면을 준비하는 데 실패하면 이전 화면이 자동으로 복원되지 않습니다. 콜백에서 뷰를 재설정할 수도 있으므로 호출 뒤에 필요한 위젯은 [find](#find)로 조회합니다.

**Returns**

시작 화면을 준비하면 `true`를 반환합니다. [`onModule`](#onmodule)에서 즉시 `reset()`을 호출해 화면을 제거해도 반환값은 `true`입니다. 인자가 잘못되었거나 콜백을 호출하기 전에 준비 과정이 실패하거나 중단되면 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExProject::load`](ExProject.md#load) · [`ExHost::open`](ExHost.md#open) · [`ExProjectView::reset`](ExProjectView.md#reset) · [예제](#examples)

## resize

시작 화면과 열린 대화상자의 표시 영역을 조정합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

void resize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — 새 표시 영역의 너비와 높이입니다.

**Library**

`libexux` → `libex2`

**Description**

크기가 바뀌면 열린 콤보 목록을 닫고 시작 화면을 새 영역에 맞춥니다. 대화상자는 원본 크기를 상한으로 표시 영역에 맞춰 줄이고 가운데 놓습니다. 화면이 없거나 치수가 양수가 아니거나 크기가 같으면 변경하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExProjectView::build`](ExProjectView.md#build) · [`ExHost::open`](ExHost.md#open) · [예제](#examples)

## openDialog

프로젝트의 대화상자 모듈을 엽니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool openDialog(const std::string& id, std::string& err);
void closeDialog();
const std::string& dialogId() const noexcept;
```

**Arguments**

- `id` — 프로젝트에 등록한 `Dialog` 모듈 ID입니다.
- `err` — 열기 실패 이유를 받습니다.

**Library**

`libexux` → `libex2`

**Description**

유효한 새 대상을 확인한 뒤 기존 대화상자를 닫고 독립된 문서와 배경을 만듭니다. 모달 입력 범위와 포커스는 [ExDialog](ExDialog.md)가 관리합니다. `openDialog()`는 사용자의 응답을 기다리지 않습니다. `closeDialog()`는 진행 중인 열기도 무효화합니다. 다시 열면 새 트리를 만들므로 이전 위젯 포인터를 재사용하지 않습니다.

**Returns**

대화상자를 열었거나 같은 모듈이 이미 열려 있으면 `true`를 반환합니다. [`onModule`](#onmodule)에서 바로 `closeDialog()`를 호출해도 `true`를 반환합니다. 대상이 잘못되었거나 알림 전에 열기가 실패하거나 중단되면 `false`를 반환합니다. `closeDialog()`는 반환값이 없습니다. `dialogId()`는 현재 ID의 참조를 반환하며 열려 있지 않으면 빈 문자열입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExProject::setLink`](ExProject.md#setlink) · [`ExDialog::open`](ExDialog.md#open) · [`ExProjectView::find`](ExProjectView.md#find) · [예제](#examples)

## find

표시 중인 모듈 안에서 위젯을 찾습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

ExBasic* find(const std::string& module, const std::string& widget) const;
```

**Arguments**

- `module` — 시작 모듈 또는 현재 대화상자의 ID입니다.
- `widget` — 모듈 안의 위젯 ID입니다.

**Library**

`libexux` → `libex2`

**Description**

지정한 모듈의 [ExDoc::find](ExDoc.md#find)를 호출합니다. 대화상자가 열려 있어도 시작 화면의 위젯을 조회할 수 있습니다.

**Returns**

일치하는 첫 위젯을 반환합니다. 화면이 없거나 모듈이나 위젯을 찾지 못하면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExDoc::find`](ExDoc.md#find) · [`ExProjectView::openDialog`](ExProjectView.md#opendialog) · [예제](#examples)

## onModule

모듈을 표시할 때 핸들러를 연결하고 링크 처리 결과를 받습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

std::function<void(const std::string& module, ExDoc& doc)> onModule;
std::function<void(const ExProjectLink&)> onLink;
std::function<void(const std::string&)> onError;
```

**Arguments**

- `module`, `doc` — 방금 표시한 모듈 ID와 그 문서입니다.

**Library**

`libexux` → `libex2`

**Description**

`build()` 전에 `onModule`을 지정하고, 콜백 안에서 [doc.bind()](ExDoc.md#bind)로 화면의 일반 핸들러를 연결합니다. 대화상자를 다시 열 때마다 이 콜백도 다시 실행됩니다. 프로젝트 링크를 처리한 뒤에도 뷰가 연결되어 있으면 성공 시 `onLink`에 링크를, 실패 시 `onError`에 오류 문자열을 전달합니다. 직접 호출한 `openDialog()`의 결과는 반환값과 `err`로 확인합니다.

**Value**

세 멤버는 선택적으로 지정하는 콜백이며 모두 반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExDoc::bind`](ExDoc.md#bind) · [`ExProject::setLink`](ExProject.md#setlink) · [예제](#examples)

## reset

모듈을 분리하고 뷰 자체의 수명을 구분합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

void reset();
ExWeakLife lifetime() const;
```

**Library**

`libexux` → `libex2`

**Description**

`reset()`으로 패널과 그 아래의 화면을 제거한 뒤 프로젝트를 편집하거나 교체할 수 있습니다. 뷰가 소멸할 때는 수명 토큰을 먼저 무효화한 뒤 화면을 내립니다.

**Returns**

`reset()`은 반환값이 없습니다. `lifetime()`은 뷰가 소멸할 때 만료되는 토큰을 반환합니다. `reset()`만으로는 만료되지 않습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExWeakLife`](ExWeakLife.md) · [`ExHost`](ExHost.md) · [`ExProjectView::build`](ExProjectView.md#build) · [예제](#examples)

## Examples

메모리에서 만든 프로젝트로 대화상자의 표시 전후를 비교합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

static int check(ExWidget* parent) {
    ExProject project;
    ExProjectView view;
    std::string err;
    const char* xml = R"(<Project startup="home">
        <Window id="home" file="home.xml"/>
        <Dialog id="prefs" file="prefs.xml"/>
    </Project>)";
    auto read = [](const std::string&, std::string& text) {
        text = R"(<Screen w="100" h="60"><Label id="title"/></Screen>)";
        return true;
    };
    if (!ExProject::parse(xml, "demo.xml", project, err, read)) return 2;
    if (!view.build(project, parent, err) || !view.openDialog("prefs", err)) return 3;
    if (!view.find("prefs", "title")) return 4;
    view.closeDialog();
    if (view.find("prefs", "title") || !view.find("home", "title")) return 5;
    std::puts("home only");

    view.onModule = [&view](const std::string& id, ExDoc&) {
        if (id == "prefs") view.closeDialog();
        if (id == "home") view.reset();
    };
    if (!view.openDialog("prefs", err) || !view.dialogId().empty()) return 6;
    if (!view.build(project, parent, err) || view.find("home", "title")) return 7;
    return 0;
}

int main(int argc, char** argv) {
    ExHost host(argc, argv);
    if (!host.open("Modules", 240, 120, ExHost::Headless)) return host.finish(1);
    const int rc = check(host.window());
    return host.finish(rc);
}
```

두 모듈의 위젯 ID가 같아도 대화상자를 닫은 뒤에는 시작 화면에서만 `title`을 찾으므로 `home only`를 출력합니다. 이어서 `onModule`에서 대화상자를 닫고 시작 화면을 제거합니다. 두 호출 모두 성공하지만, 콜백이 끝나면 `dialogId()`는 비어 있고 시작 화면의 `title`도 조회되지 않습니다.
