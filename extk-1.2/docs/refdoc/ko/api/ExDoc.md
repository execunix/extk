# ExDoc 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExDoc.md)

`ExDoc`은 검증한 화면을 실제 위젯 트리로 만들고 그 수명을 관리합니다. 위젯을 만드는 데 실패하면 기존 화면을 계속 사용할 수 있습니다. 여러 화면이 서로 다른 글꼴과 이미지를 사용하려면 [buildIsolated](#buildisolated)를 선택합니다.

[libex2/exux/exdoc.h](../../../../libex2/exux/exdoc.h) · [libex2/exux/exdoc.cpp](../../../../libex2/exux/exdoc.cpp) · [libex2/exux/exdoc_p.h](../../../../libex2/exux/exdoc_p.h)

[`load`](#load) · [`build`](#build) · [`buildIsolated`](#buildisolated) · [`unload`](#unload) · [`screen`](#screen) · [`find`](#find) · [`get<T>`](#find) · [`bind`](#bind) · [`handlerNames`](#bind) · [`diagnostics`](#diagnostics) · [`report`](#diagnostics)

## load

XML 파일을 읽고 공유 리소스를 사용하는 화면을 만듭니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool load(const std::string& path, ExWidget* parent);
```

**Arguments**

- `path` — `<Screen>` XML 파일의 경로입니다.
- `parent` — 새 화면을 붙일 살아 있는 부모 위젯입니다.

**Library**

`libextk` → `libex2`

**Description**

[ExModel::parseFile](ExModel.md#parsefile)로 읽은 뒤 [build](#build)와 같은 순서로 화면을 만듭니다. 파일을 한 번 읽어 여러 번 표시하려면 모델을 따로 보관하고 `build()`를 호출합니다. `load()`는 파싱 경고도 [diagnostics](#diagnostics)에 남깁니다.

**Returns**

새 화면이 현재 화면으로 남으면 `true`입니다. 파싱 실패, 생성 실패 또는 다른 요청으로 중단되면 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExModel::parseFile`](ExModel.md#parsefile) · [`ExDoc::build`](ExDoc.md#build) · [`ExDoc::diagnostics`](ExDoc.md#diagnostics) · [예제](#examples)

## build

새 트리를 완성한 뒤 기존 화면과 공유 리소스를 교체합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool build(const ExModel& model, ExWidget* parent);
```

**Arguments**

- `model` — 루트가 `ExScreen`인 유효한 모델입니다.
- `parent` — 현재 화면과 그 자손을 제외한 살아 있는 위젯입니다. 윈도우에서 분리된 위젯도 허용합니다.

**Library**

`libextk` → `libex2`

**Description**

먼저 임시 저장소에 리소스를 읽고 새 트리의 위젯과 ID를 설정합니다. 각 위젯은 일반 속성을 적용한 뒤 `x`, `y`, `w`, `h`를 한 번에 반영합니다. [선택 행 예제](../../../../extkbldr/test/selection.xml)에서 `selected`와 `fontSize`를 쓰는 순서가 달라도 처음 배치할 때 같은 항목을 표시합니다.

부모나 모델이 유효하지 않거나 위젯 생성 또는 ID 설정에 실패하면 기존 화면과 공유 리소스를 유지합니다. 성공하면 [ExRes::get()](ExRes.md#get)의 내용을 교체하므로 공유 저장소를 참조하는 다른 화면에도 영향을 줍니다. 리소스 파일을 읽지 못하면 경고를 남기고 계속합니다.

생성이나 이전 트리의 파괴 콜백 안에서 같은 문서에 다시 생성 또는 해제를 요청하면 나중 요청이 우선합니다. 이때는 중단된 호출의 반환값만 보고 어느 화면이 남았는지 판단할 수 없습니다. [screen](#screen)으로 다시 확인합니다.

**Returns**

새 화면을 설치하고 호출이 끝날 때까지 유지하면 `true`입니다. 생성에 실패하거나 요청이 중단되면 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExDoc::buildIsolated`](ExDoc.md#buildisolated) · [`ExModel::ok`](ExModel.md#ok) · [`ExCodegen::generate`](ExCodegen.md#generate) · [예제](#examples)

## buildIsolated

화면마다 독립된 리소스 저장소를 사용합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

bool buildIsolated(const ExModel& model, ExWidget* parent);
```

**Arguments**

- `model` — 검증을 마친 화면 모델입니다.
- `parent` — 살아 있는 `ExWindow`에 속하며 교체할 트리 밖에 있는 위젯입니다.

**Library**

`libextk` → `libex2`

**Description**

위젯을 만들기 전과 만든 뒤에 부모의 윈도우 연결을 확인합니다. 새 트리는 독립된 `ExRes`를 참조하므로 여러 모듈에서 같은 리소스 ID를 사용해도 공유 저장소를 덮어쓰지 않습니다. [ExProjectView](ExProjectView.md)는 시작 화면과 대화상자를 이 방식으로 만듭니다.

**Returns**

새 화면이 유지되면 `true`입니다. 부모가 윈도우에 연결되지 않았거나 [build](#build)의 실패 조건에 해당하면 `false`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExRes`](ExRes.md) · [`ExProjectView::build`](ExProjectView.md#build) · [예제](#examples)

## unload

현재 화면을 문서에서 분리하고 위젯 트리를 파괴합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

void unload();
```

**Library**

`libextk` → `libex2`

**Description**

진행 중인 생성 요청을 무효화하고 루트 참조를 비운 뒤 `destroy()`를 호출합니다. 부모가 윈도우에서 분리되어도 동작하며 소멸자에서도 호출합니다. 파괴한 위젯의 메모리는 [ExApp::collect()](ExApp.md#collect)에서 회수하므로 직접 삭제하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExWidget::destroy`](ExWidget.md#destroy) · [`ExDoc::screen`](ExDoc.md#screen) · [예제](#examples)

## screen

현재 살아 있는 루트를 조회합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

ExScreen* screen() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

문서가 소유하는 포인터입니다. 화면을 교체하거나 콜백을 호출한 뒤에는 기존 포인터를 재사용하기 전에 루트를 다시 조회합니다.

**Returns**

현재 `ExScreen`을 반환합니다. 화면이 없거나 파괴되었으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExDoc::find`](ExDoc.md#find) · [`ExDoc::unload`](ExDoc.md#unload) · [예제](#examples)

## find

현재 트리에서 ID로 위젯을 찾습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

ExBasic* find(const std::string& id) const;
template <typename T> T* get(const std::string& id) const;
```

**Arguments**

- `id` — 대소문자를 구분하는 비어 있지 않은 위젯 ID입니다.
- `T` — `ExLabel`처럼 조회할 위젯 타입입니다.

**Library**

`libextk` → `libex2`

**Description**

[findById](ExBasic.md#findbyid)로 루트부터 자식 순서대로 깊이 우선 탐색합니다. 자동 ID, 실행 중 추가한 위젯과 변경한 ID도 반영합니다. 트리에서 분리하거나 파괴한 자식은 제외합니다. 위젯을 다시 연결해 ID가 중복되면 첫 번째 일치 항목에서 탐색을 마칩니다. `get<T>()`는 이 항목만 검사하므로 타입이 달라도 다음 위젯을 찾지 않습니다. XML의 `<Button>`은 `ExXmlButton`으로 조회합니다.

**Returns**

첫 번째 위젯을 반환합니다. 빈 ID, 일치 항목 없음, `get<T>()`의 타입 불일치에는 `nullptr`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExBasic::setId`](ExBasic.md#setid) · [`ExDoc::screen`](ExDoc.md#screen) · [예제](#examples)

## bind

같은 핸들러 이름을 가진 이벤트에 함수를 연결합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

int bind(const std::string& name, ExBasic::Handler fn);
std::vector<std::string> handlerNames() const;
```

**Arguments**

- `name` — XML 이벤트 속성에 지정한 핸들러 이름입니다.
- `fn` — `void(ExBasic&, int32)` 형식의 함수입니다.

**Library**

`libextk` → `libex2`

**Description**

`handlerNames()`는 트리 순서와 `ExEvent` 순서로 읽은 이름에서 빈 값과 중복을 뺍니다. `bind()`는 이름이 같은 이벤트마다 [on](ExBasic.md#on)으로 기존 함수를 교체합니다. 빈 이름은 핸들러 이름이 없는 슬롯에도 일치하므로 목록에 있는 이름을 사용합니다. 새 화면을 만들면 다시 연결합니다.

**Returns**

`bind()`는 이름과 일치한 이벤트 수를 반환합니다. 화면이 없으면 `0`이고 `handlerNames()`는 빈 목록을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExBasic::on`](ExBasic.md#on) · [`ExProjectView::onModule`](ExProjectView.md#onmodule) · [예제](#examples)

## diagnostics

가장 최근 생성 시도의 진단을 읽습니다.

**Synopsis**

```cpp
#include <exbuilder.h>

const std::vector<ExDiag>& diagnostics() const noexcept;
std::string report() const;
```

**Library**

`libextk` → `libex2`

**Description**

최근 시도가 실패해 이전 화면이 남아 있어도 진단은 최근 요청을 가리킵니다. `load()`는 파싱 경고를 포함합니다. 유효한 모델로 `build()`나 `buildIsolated()`를 호출하면 파싱 경고는 `model.diags`에서 따로 확인합니다. 모델이 유효하지 않으면 모델 진단도 문서에 복사합니다.

**Returns**

`diagnostics()`는 문서가 소유한 목록의 참조를, `report()`는 경로, 행 번호, 수준과 메시지를 담은 문자열을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 호출하며, 헤드리스 모드에서는 호스트를 소유한 스레드에서 호출합니다.

**See also**

[`ExModel::ok`](ExModel.md#ok) · [`ExDoc::load`](ExDoc.md#load) · [예제](#examples)

## Examples

헤드리스 호스트에서 위젯의 ID를 바꾼 뒤 잘못된 모델로 교체를 시도합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

static int check(ExWidget* parent) {
    ExModel model;
    ExDoc doc;
    if (!ExModel::parseString(R"(<Screen w="160" h="80"><Label id="old"/></Screen>)",
                              ".", model) || !doc.buildIsolated(model, parent)) return 2;
    auto* label = doc.get<ExLabel>("old");
    if (!label || !label->setId("current") || doc.find("old")) return 3;
    ExModel invalid;
    if (ExModel::parseString("<Label/>", ".", invalid) || doc.buildIsolated(invalid, parent))
        return 4;
    if (doc.find("current") != label || doc.diagnostics().empty()) return 5;
    std::puts("previous screen retained");
    return 0;
}

int main(int argc, char** argv) {
    ExHost host(argc, argv);
    if (!host.open("Document", 160, 80, ExHost::Headless)) return host.finish(1);
    const int rc = check(host.window());
    return host.finish(rc);
}
```

교체 실패 후에도 변경한 ID로 같은 위젯을 찾으면 `previous screen retained`를 출력합니다.
