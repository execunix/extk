# extkbldr 06 · 코드 생성과 빌드 및 실행

[extkbldr](extkbldr.md) · [앱 색인](README.md) · [English](../../en/app/extkbldr-06.md)

## 개요

[05편의 프로젝트](extkbldr-05.md)에서는 XML 링크만으로 **설정 열기**가 동작합니다. 이번에는 생성한 앱에 함수를 추가해 **일반 콜백 예제**를 누르면 터미널에 메시지가 나타나도록 합니다. 프로젝트를 다시 생성해도 작성한 함수가 남아 있는지 확인합니다.

**핵심 요약**

- `generateProject()`가 만든 파일 중 프로젝트 XML을 담은 코드는 다시 생성할 때 갱신되고, 사용자가 편집하는 진입점과 Makefile은 기본적으로 유지됩니다.
- 진입점의 `onModule`에서 `ExDoc::bind()`로 함수를 연결하면 대화상자를 다시 열 때 새 문서에도 같은 함수를 연결할 수 있습니다.
- **빌드 및 실행**을 고르면 편집기가 100 ms마다 `ProjectBuildJob`의 상태를 확인합니다. `Build`와 `Run`을 마치면 `Done`, 빌드나 실행에 실패하면 `Failed`입니다.

## 작업 폴더에 프로젝트 생성하기

Linux x86-64의 `extk-1.2/`에서 X11용 빌더와 라이브러리, GNU Make, C++17 컴파일러를 준비해주세요. 같은 셸에서 순서대로 실행합니다.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
project=extkbldr/ui/settings-project/settings-demo.xml
work=$(mktemp -d)
"$bin" gen "$project" --main -o "$work"
ls "$work"
echo "$work"
```

[generateProject()](../../../../extkbldr/src/projectgen.cpp)는 `ExCodegenOptions`에서 출력 위치와 이름을 정하고 각 파일의 경로, 내용, 사용자 편집 여부를 `ExCodegenFile`에 기록합니다. `--name`을 생략하면 확장자를 뺀 프로젝트 파일명의 한글, 이름 안의 공백과 마침표를 유지합니다. 아래 표에서 네 파일의 역할을 확인하면 됩니다.

| 파일 | 역할 | 재생성할 때 |
| --- | --- | --- |
| `settings-demo_project.h` | `SettingsDemoProject::load()`와 `resourceDir()` 선언 | 갱신합니다. |
| `settings-demo_project.cpp` | 프로젝트와 화면 XML을 문자열로 포함하고 `ExProject::parse()`에 공급합니다. | 갱신합니다. |
| `settings-demo_main.cpp` | [`ExHost::runGui()`](../api/ExHost.md#rungui)가 시작한 GUI 스레드에서 `runWindow()`가 윈도우를 열고 모듈별 콜백을 연결한 뒤 이벤트 루프를 실행합니다. | 기존 파일을 유지합니다. |
| `settings-demo.mk` | 실행 파일의 소스, 라이브러리와 컴파일 옵션을 지정합니다. | 기존 파일을 유지합니다. |

글꼴과 이미지는 별도 파일입니다. 생성한 앱은 기본적으로 생성 시점의 프로젝트 폴더를 기준으로 리소스를 찾습니다. 폴더를 옮기면 상대 경로 구조를 유지하고 새 기준 폴더를 실행 파일의 첫 인자로 지정해주세요.

## 일반 버튼에 함수 연결하기

`settings-demo_main.cpp`에서 `app.onModule` 람다 안의 `Use doc.bind` 주석 자리에 아래 코드를 넣고 저장해주세요. [ExDoc::bind()](../../../../libex2/exux/exdoc.h)는 현재 문서에서 지정한 핸들러 이름을 사용하는 위젯에 함수를 연결합니다. 화면을 새로 만들 때마다 `onModule`이 호출되므로 대화상자를 다시 열어도 그 문서의 핸들러를 연결할 수 있습니다.

```cpp
doc.bind("showMessage", [](ExBasic&, int32) {
    std::fputs("showMessage clicked\n", stderr);
});
```

편집한 진입점을 복사해 두고 같은 폴더에 다시 생성한 뒤 두 파일을 비교해주세요. `checkInputPaths()`는 `--force`를 지정해도 생성 파일과 빌드 산출물이 프로젝트나 모듈 XML과 겹치는지 검사합니다. `checkBuildPaths()`는 실행 파일 경로와 빌드 기록을 확인해 다른 프로젝트 파일을 보호합니다. 기본 설정에서 `checkProjectOutputs()`는 기존 출력을 만든 프로젝트 XML의 경로를 확인합니다. 다른 프로젝트의 파일과 이름이 겹쳐 `output conflict`가 표시되면 `-o`로 출력 폴더를 구분해주세요.

```sh
cp "$work/settings-demo_main.cpp" "$work/saved.cpp"
"$bin" build-run "$project" --build-only -o "$work"
cmp "$work/saved.cpp" "$work/settings-demo_main.cpp"
test -x "$work/settings-demo"
```

`cmp`가 아무것도 출력하지 않고 정상 종료하면 사용자 코드가 그대로 남아 있습니다. `gen --force`는 사용자 파일도 덮어쓰므로 이 실습에서는 사용하지 말아주세요. 여기까지는 X 서버 없이 확인할 수 있습니다.

## 클릭 결과와 빌드 상태 확인하기

X11 세션에서 직접 실행하고 **일반 콜백 예제**를 눌러주세요. 터미널에 `showMessage clicked`가 한 줄씩 표시됩니다. **설정 열기**와 **닫기**도 계속 동작합니다.

```sh
"$work/settings-demo"
```

편집기의 **빌드 → 빌드 및 실행**을 선택하면 [cmdBuildRun()](../../../../extkbldr/src/editwin.cpp)이 입력을 확정하고 변경한 프로젝트를 저장한 뒤 빌드를 시작합니다. GUI 스레드의 `exWatchDisp`에 등록한 타이머가 100 ms마다 `pollProjectBuild()`를 호출해 진행 상태를 확인합니다.

1. [ProjectBuildJob::start()](../../../../extkbldr/src/projectbuild.cpp)는 파일을 다시 검사하고 출력 폴더를 잠급니다. 별도 로그를 만들고 코드를 생성한 뒤 `make`를 시작하면 `Build` 상태로 들어갑니다.
2. `poll()`은 `waitpid()`에 `WNOHANG`을 지정해 자식 프로세스가 아직 동작 중이면 즉시 돌아옵니다. 컴파일 성공 후 실행 가능한 일반 파일이 있는지 확인합니다. `--build-only`이면 여기서 `Done`으로 끝납니다.
3. 실행까지 요청했으면 `spawnApp()`으로 앱을 띄워 `Run`으로 옮깁니다. 정상 종료하면 `Done`, 빌드나 실행이 실패하면 `Failed`입니다. [명령줄 실행부](../../../../extkbldr/src/main.cpp)는 실행한 앱의 종료 상태를 반환합니다.

## 문제가 생긴 단계 찾기

검증 오류는 먼저 `check`로 파일과 행을 확인해주세요. 출력 폴더를 사용 중이라는 메시지가 나오면 먼저 실행한 작업이 끝나기를 기다리거나 다른 폴더를 지정해주세요. 컴파일 오류나 자동 실행한 앱의 출력은 그 실행에서 안내한 `build-run.log.*`에 있습니다. 편집기의 기본 출력 폴더는 프로젝트 아래 `build/settings-demo/`입니다. 실습에서 지정한 임시 폴더의 코드를 시험하려면 같은 `-o` 경로를 계속 사용해주세요.

## 마치며

`gen`으로 만든 프로젝트를 `build-run --build-only`로 다시 생성한 뒤 `cmp`로 진입점 파일을 비교하면 직접 추가한 콜백이 남아 있는지 알 수 있습니다. `gen --force`는 사용자 파일까지 덮어씁니다. 작성한 코드를 유지하려면 기본 옵션을 사용해주세요.

extkbldr 편을 끝으로 코드 해설 연재를 마칩니다. 앱별 사용법은 [앱 색인](README.md)에서, 함수별 설명은 [API 레퍼런스](../api/README.md)에서 확인하면 됩니다. 끝까지 읽어 주셔서 감사합니다.

[이전 · 05](extkbldr-05.md) · [앱 목차](extkbldr.md) · [앱 색인](README.md)
