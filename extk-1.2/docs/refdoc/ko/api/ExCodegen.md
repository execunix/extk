# ExCodegen 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCodegen.md)

단일 `<Screen>`을 C++ 소스로 변환합니다. [generate](#generate)는 메모리에서 결과를 만들고 [write](#write)는 기존 파일의 종류를 확인한 뒤 저장합니다. 여러 모듈을 묶은 프로젝트의 생성과 빌드는 [extkbldr](../app/extkbldr.md)에서 확인하면 됩니다.

[libex2/exux/excodegen.h](../../../../libex2/exux/excodegen.h) · [libex2/exux/excodegen.cpp](../../../../libex2/exux/excodegen.cpp) · [libex2/exux/exdoc_p.h](../../../../libex2/exux/exdoc_p.h)

[`generate`](#generate) · [`ExCodegenOptions`](#excodegenoptions) · [`write`](#write) · [`mergeStub`](#mergestub) · [`pascalCase`](#pascalcase) · [`includeGuard`](#pascalcase)

## generate

검증한 모델에서 파일 경로와 내용을 만듭니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool generate(const ExModel& model, const ExCodegenOptions& opt,
                     std::vector<ExCodegenFile>& files, std::string& err);
```

**Arguments**

- `model` — `ExModel::ok()`가 참인 화면 모델입니다.
- `opt` — 출력 경로, 이름과 생성할 파일을 지정합니다.
- `files` — 기존 목록을 비우고 생성한 파일 정보를 채웁니다.
- `err` — 실패 시 진단을 받습니다.

**Library**

`libextk` → `libex2`

**Description**

파일명에 디렉터리를 넣거나 클래스 이름에 유효하지 않은 식별자를 쓰면 실패합니다. 명시적 위젯 ID와 핸들러 이름은 서로 겹치거나 UI 클래스 이름, `build`, `screenWidth`, `screenHeight`와 같으면 안 됩니다. `Bool`, `False`, `None`, `Status`, `Success`, `True`와 `KeyPress`, `FocusIn`, `Expose` 같은 [X11 이벤트 매크로](../../../../libex2/exux/excodegen_p.h)도 사용할 수 없습니다. `stub=true`이면 핸들러 이름이 사용자 클래스 이름과 같아도 생성에 실패합니다. 자동 ID로 만든 위젯은 지역 변수로 참조합니다.

생성한 `build()`는 [ExClass](ExRegistry.md#findprop)의 `cppFactory`로 자식 위젯을 만들고 [문서 로더](ExDoc.md#build)와 같은 순서로 속성을 적용합니다. 선언한 리소스를 읽지 못하면 위젯을 유지하면서 `false`를 반환합니다. 위젯을 만들거나 ID를 설정하지 못하면 그때까지 만든 트리를 파괴하고 위젯 멤버를 `nullptr`로 초기화한 뒤 `false`를 반환합니다. 이벤트 람다가 `this`를 참조하므로 화면을 사용하는 동안 생성한 클래스의 객체를 유지합니다.

**Returns**

파일 목록을 만들면 `true`, 모델이나 이름에 오류가 있으면 `false`입니다. 이 단계에서는 디스크에 쓰지 않습니다.

**Classification**

C++ 코드 생성.

**See also**

[`ExCodegenOptions`](ExCodegen.md#excodegenoptions) · [`ExCodegen::write`](ExCodegen.md#write) · [`ExModel::parseFile`](ExModel.md#parsefile) · [예제](#examples)

## ExCodegenOptions

출력 파일과 이름을 선택합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

struct ExCodegenOptions {
    std::string outDir = ".";
    std::string baseName;
    std::string className;
    bool stub = true;
    bool force = false;
    bool mainFile = false;
    std::string resDir;
};
```

**Library**

`libextk` → `libex2`

**Description**

`outDir` 아래에 `<base>_ui.h`와 `<base>_ui.cpp`를 만듭니다. `baseName`이 비어 있으면 원본 파일명에서 확장자를 뺀 이름을 사용하며 모델 경로가 없으면 `ui`를 사용합니다. `className`의 기본값은 [pascalCase](#pascalcase)로 구합니다.

기본 이름이 `Screen`, `Window`, `Status`, `XImage`, `XEvent` 등 [생성기가 검사하는 X11 이름](../../../../libex2/exux/excodegen.cpp)과 충돌하면 빌드 구성과 `stub` 설정에 관계없이 `Form`을 덧붙입니다. UI 클래스 이름에는 최종 이름 뒤에 `Ui`를 붙입니다. 예를 들어 `screen.xml`에서 기본 옵션으로 생성한 사용자 클래스 `ScreenForm`은 `ScreenFormUi`를 상속합니다. `stub=false`로 UI만 다시 생성해도 `ScreenFormUi`라는 이름은 그대로입니다. `className`으로 직접 지정한 이름이 X11 이름과 충돌하면 `stub=true`일 때만 `generate()`가 `false`를 반환합니다.

`stub`을 켜면 사용자용 `<base>.h`와 `<base>.cpp`를, `mainFile`을 켜면 `<base>_main.cpp`를 추가합니다. `resDir`은 생성한 실행 파일의 기본 리소스 경로입니다. `resDir`이 비어 있으면 생성 시점에 [`exAbsolutePath()`](Platform.md#exabsolutepath)로 모델의 기준 디렉터리를 절대 경로로 바꿉니다. 기준 디렉터리가 비어 있으면 `.`을 사용하며, 변환에 실패하면 변환 전 경로를 유지합니다. 실행할 때 첫 번째 인자로 이 경로를 바꿀 수 있습니다.

**Value**

기본 설정은 파일 네 개를 준비합니다. `force=true`로 저장하면 기존 사용자 코드까지 교체할 수 있습니다.

**Classification**

C++ 코드 생성.

**See also**

[`ExCodegen::generate`](ExCodegen.md#generate) · [`ExCodegen::write`](ExCodegen.md#write) · [예제](#examples)

## write

생성 결과와 기존 파일의 용도를 대조하고 변경분을 저장합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                  ExCodegenResult& result, std::string& err);
static bool write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                  std::vector<std::string>& written, std::vector<std::string>& kept,
                  std::string& err);
```

**Arguments**

- `files`, `opt` — `generate()`가 만든 파일 목록과 저장 옵션입니다.
- `result` — 파일별 처리 결과와 추가한 핸들러 이름을 받습니다.
- `written`, `kept` — 두 번째 원형에서 저장한 파일과 보존하거나 병합한 파일 목록을 받습니다.
- `err` — 충돌이나 파일 처리 오류를 받습니다.

**Library**

`libextk` → `libex2`

**Description**

같은 출력 경로가 두 번 나오면 실패합니다. 기본 설정에서는 기존 파일의 생성 표식을 검사합니다. 사용자 헤더는 표식이 일치해도 클래스와 상속 관계를 확인합니다.

| 파일 | 병합 조건 |
| --- | --- |
| `<base>.h` | 지정한 사용자 클래스가 UI 클래스를 상속합니다. |
| 생성 표식이 없는 `<base>.cpp` | 사용자 클래스의 멤버 함수를 정의하거나, `#include "<base>.h"`로 같은 디렉터리에서 위 조건을 만족하는 헤더를 포함합니다. |

기존 파일이 출력 용도와 맞지 않으면 파일을 쓰기 전에 중단하고 `err`에 `output conflict`와 경로를 기록합니다. 예를 들어 기존 헤더의 `Screen`과 새 기본 이름 `ScreenForm`이 다르면 별도 디렉터리에 생성한 뒤 사용자 코드를 옮기면 됩니다.

일치하는 사용자 헤더와 구현 파일은 [mergeStub](#mergestub)으로 병합하며 기존 진입점은 보존합니다. 예를 들어 구버전이 만든 `screen_ui.h`에 `ScreenUi`가 있으면 기본 이름으로 다시 저장할 때 새 `ScreenFormUi`를 상속하는 `ScreenUi`도 선언합니다. 따라서 `stub=false`로 만든 기존 진입점의 `class ScreenUi ui;`를 그대로 사용할 수 있습니다. `force=true`이면 기존 파일의 용도 검사와 병합을 건너뛰고 생성한 내용으로 교체합니다.

모든 변경을 준비한 뒤 [프로젝트 저장](ExProject.md#save)과 같은 방식으로 파일을 하나씩 교체합니다. `result.written`은 생성 또는 교체 대상으로 분류한 경로입니다. 실제 내용이 같을 때는 디스크에 다시 쓰지 않습니다. `kept`는 그대로 둔 사용자 파일, `updated`는 병합한 사용자 파일, `added`는 소스에 추가한 핸들러 이름입니다.

**Returns**

성공하면 `true`입니다. 두 번째 원형은 `updated`를 `kept`에 합칩니다. 실패하면 `false`를 반환하며 결과 목록은 비어 있습니다. 복구 오류는 `err`에서 확인합니다.

**Classification**

C++ 코드 생성.

**See also**

[`ExCodegen::generate`](ExCodegen.md#generate) · [`ExProject::save`](ExProject.md#save) · [예제](#examples)

## mergeStub

기존 사용자 코드에 빠진 핸들러를 추가합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::vector<std::string> mergeStub(const ExCodegenFile& file,
                                          std::string& existing);
```

**Arguments**

- `file` — 생성한 사용자 헤더 또는 구현 파일의 정보입니다.
- `existing` — 메모리에서 갱신할 기존 소스입니다.

**Library**

`libextk` → `libex2`

**Description**

기존 함수 본문을 남기고 누락된 선언이나 정의를 추가합니다. 사용자 헤더에서는 지정한 클래스의 핸들러 선언을 찾습니다. 구현 파일에서는 `void Form::save(ExBasic&, int32) {}`처럼 클래스 이름과 매개변수가 맞고 본문이 있는 정의를 찾습니다. 두 번째 매개변수는 이름을 생략하거나 `const int32 value`, `int32 const value`처럼 써도 같은 값 매개변수로 인식합니다. 매개변수 앞이나 이름 뒤에 붙인 `[[maybe_unused]]` 등의 C++ 속성은 선언과 정의를 비교할 때 건너뜁니다. 주석이나 문자열에 적은 예시, 함수 호출, 다른 클래스의 동명 함수는 핸들러 정의로 보지 않습니다.

생성 표식이 있는 사용자 헤더에서는 핸들러 연결을 해제하면 `override`를 제거하고 다시 연결하면 복원합니다. 생성 당시 형식을 유지한 선언만 이렇게 갱신합니다. 매크로를 전개하지 않으므로 매크로로 핸들러를 선언하거나 정의했다면 병합 결과를 확인하면 됩니다.

**Returns**

추가한 이름의 목록을 반환합니다. `override`만 바뀌면 목록이 비어 있을 수 있습니다.

**Classification**

C++ 코드 생성.

**See also**

[`ExCodegen::write`](ExCodegen.md#write) · [예제](#examples)

## pascalCase

클래스 이름과 인클루드 가드를 구합니다.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::string pascalCase(const std::string& s);
static std::string includeGuard(const std::string& stem);
```

**Arguments**

- `s` — 클래스 이름의 바탕이 되는 문자열입니다.
- `stem` — 확장자를 뺀 헤더 파일명입니다.

**Library**

`libextk` → `libex2`

**Description**

`pascalCase()`는 영숫자 묶음마다 첫 글자를 대문자로 바꿉니다. 결과가 비거나 숫자로 시작하면 `Ui`를 붙입니다. `includeGuard()`는 ASCII 영문자를 소문자로 바꾸고 구분 기호를 밑줄로, 비ASCII 바이트를 밑줄과 두 자리 16진수로 표현합니다.

**Returns**

`settings-demo`의 클래스 이름은 `SettingsDemo`이고 `demo_ui`의 가드는 `__demo_ui_h__`입니다.

**Classification**

C++ 코드 생성.

**See also**

[`ExCodegenOptions`](ExCodegen.md#excodegenoptions) · [예제](#examples)

## Examples

파일을 쓰기 전에 생성할 파일 수와 헤더 가드를 확인합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

int main() {
    ExModel model;
    if (!ExModel::parseString(R"(<Screen w="240" h="80"/>)", ".", model)) return 1;
    ExCodegenOptions opt;
    opt.baseName = "demo";
    std::vector<ExCodegenFile> files;
    std::string err;
    if (!ExCodegen::generate(model, opt, files, err)) return 2;
    std::printf("%zu %s\n", files.size(), ExCodegen::includeGuard("demo_ui").c_str());
    return 0;
}
```

기본 옵션은 UI 파일 두 개와 사용자 파일 두 개를 준비하므로 `4 __demo_ui_h__`를 출력합니다.
