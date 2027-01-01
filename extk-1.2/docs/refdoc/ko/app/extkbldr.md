# extkbldr

[앱 색인](README.md) · [API 색인](../api/README.md) · [사용 예제](#examples) · [구현 따라가기](#구현-따라가기) · [English](../../en/app/extkbldr.md)

XML로 화면과 대화상자를 설계하고 검증합니다. 설계한 화면을 PNG로 저장하거나 XML에서 C++ 코드를 생성할 수 있습니다. 폴더에서 UTF-8 소스 파일을 찾아 편집할 수도 있습니다.

## 구현 따라가기

| 코드 해설 | 주요 함수 |
| --- | --- |
| [01 · XML에서 첫 편집 화면까지](extkbldr-01.md) | `cmdEdit()` · `rebuildDesign()` |
| [02 · 클릭 판정과 드래그 배치](extkbldr-02.md) | `hitTest()` · `canvasRelease()` |
| [03 · 속성 검증과 실행 취소](extkbldr-03.md) | `setAttr()` · `commitOrRevert()` |
| [04 · 텍스트 편집과 한글 검색](extkbldr-04.md) | `findLines()` · `goTo()` |
| [05 · 프로젝트 링크와 모달 대화상자](extkbldr-05.md) | `bindLinks()` · `openDialog()` |
| [06 · 코드 생성과 빌드 및 실행](extkbldr-06.md) | `generateProject()` · `pollProjectBuild()` |

## Synopsis

```text
extkbldr [edit] [file] [--text] [--view files|search|widgets|settings|preview]
         [--snapshot image.png] [--select id]
         [--tab props|callbacks|resources] [--arm Widget]
extkbldr check file.xml
extkbldr render file.xml -o image.png [--outline] [--set id.prop=value]...
extkbldr preview file.xml [--outline] [--set id.prop=value]...
extkbldr gen file.xml [-o dir] [--name base] [--class Name]
         [--no-stub] [--main] [--force]
extkbldr build-run project.xml [-o dir] [--name base] [--class Name] [--build-only]
extkbldr classes [--md]
extkbldr --help
```

위의 `extkbldr`는 Linux x86-64 X11 개발 빌드에서 `./out/dbg/extkbldr_x11_x64_a.bin`을 뜻합니다.
`file.xml`은 단일 `<Screen>` 또는 `<Project>` 문서입니다. `build-run`에는 프로젝트를 지정합니다.

## Options

각 명령은 위에 표시한 옵션만 받습니다. 값이 필요한 옵션 뒤에 빈 문자열이나 다음 옵션이 오면 오류를 반환합니다. `-`로 시작하는 경로에는 `-o ./-out`처럼 `./`를 붙여주세요.

| 명령 | 동작 |
| --- | --- |
| `edit` | 파일을 생략하면 새 화면으로 시작합니다. `.xml`과 `.XML`은 화면이나 프로젝트로 읽습니다. 기존 파일이나 새 `.xml` 경로에서는 `edit`를 생략할 수 있습니다. 새 `.XML` 경로는 `extkbldr edit fresh.XML`처럼 지정해주세요. 새 파일은 처음 저장할 때 만듭니다. 확장자가 다른 기존 텍스트 파일은 텍스트 탭에서 엽니다. |
| `check` | 화면 구조와 속성, 프로젝트의 모듈과 링크를 검사합니다. 파일과 줄 번호가 있는 진단을 표준 오류에, 검사 요약을 표준 출력에 씁니다. `<Project>`를 불러오거나 링크를 검증하는 데 실패하면 요약 없이 종료 코드 `1`을 반환합니다. 자동 검사에서는 [종료 코드](#exit-status)로 성공 여부를 판단해주세요. |
| `render` | 단일 화면 또는 프로젝트의 시작 화면을 PNG로 저장합니다. `-o`가 필요합니다. |
| `preview` | 화면을 별도 윈도우에 표시합니다. 단일 화면은 파일을 저장하면 다시 읽습니다. 프로젝트는 시작 화면과 대화상자 링크를 실행하며 자동으로 다시 읽지 않습니다. |
| `gen` | C++ 코드를 생성합니다. `-o`를 생략하면 생성한 파일을 현재 작업 디렉터리에 저장합니다. |
| `build-run` | 프로젝트를 검증하고 코드를 생성한 뒤 `make`로 빌드해 별도 프로세스로 실행합니다. 기본 출력 경로는 프로젝트 XML이 있는 디렉터리 아래 `build/<이름>/`입니다. |
| `classes` | 등록된 위젯의 속성과 이벤트를 출력합니다. `--md`는 같은 정보를 Markdown으로 출력합니다. |
| `--help`, `-h`, `help` | 사용법을 출력하고 종료합니다. |

| 옵션 | 적용 대상과 의미 |
| --- | --- |
| `--text` | `edit`에서 XML 원문을 텍스트 탭에 엽니다. 파일을 생략하면 새 텍스트 파일을 만듭니다. |
| `--view` | `edit`를 시작할 때 [왼쪽 뷰](#description)를 지정합니다. 텍스트 파일에는 `files`나 `search`를 사용해주세요. `--arm`과 함께 쓸 때는 `widgets`를 지정해주세요. |
| `--snapshot image.png` | 현재 뷰와 활성 탭을 포함한 편집기 전체를 PNG로 저장하고 종료합니다. |
| `--select id`, `--tab tab`, `--arm Widget` | `edit`에서 선택할 위젯 ID, 속성(`props`)·콜백(`callbacks`)·리소스(`resources`) 탭, 배치할 위젯 종류를 지정합니다. `--arm ListView`는 팔레트에서 리스트뷰가 있는 페이지를 엽니다. `Screen`은 루트에만 쓸 수 있어 `--arm Screen`을 지정하면 오류가 납니다. |
| `--outline` | `render`, `preview`에서 위젯 경계를 표시합니다. |
| `--set id.prop=value` | `render`, `preview`에서 지정한 위젯 속성을 실행 중에만 바꿉니다. 여러 번 지정할 수 있습니다. 프로젝트에서는 시작 모듈의 ID를 사용합니다. |
| `-o path` | `render`에서는 PNG 파일명, `gen`과 `build-run`에서는 출력 디렉터리입니다. 두 코드 생성 명령은 필요한 디렉터리를 만듭니다. |
| `--name base`, `--class Name` | `gen`, `build-run`에서 출력 파일의 기본 이름과 C++ 클래스 이름을 정합니다. |
| `--no-stub` | 단일 화면 `gen`에서 사용자 핸들러용 헤더와 소스 생성을 생략합니다. |
| `--main` | `gen`에서 실행 진입점과 Linux용 빌드 파일을 함께 만듭니다. |
| `--force` | `gen`에서 기존 사용자 파일까지 덮어씁니다. 직접 작성한 핸들러나 진입점은 먼저 백업해주세요. |
| `--build-only` | `build-run`에서 컴파일과 실행 파일 확인까지 마치고 종료합니다. X 서버가 없어도 사용할 수 있습니다. |

## Description

[편집기](../../../../extkbldr/src/workbench.cpp)는 VS Code의 다크 스타일을 사용합니다. 왼쪽 세로 도구 모음에서 아이콘을 선택하면 바로 옆에 그 뷰가 열립니다. 같은 아이콘을 다시 누르면 뷰가 접힙니다.
설계 탭 한 개와 여러 텍스트 탭을 함께 열 수 있습니다. 각 탭의 문서와 실행 취소 기록은 따로 유지됩니다.
메뉴 왼쪽과 윈도우 아이콘에 표시되는 [ExTk 로고](../../../../extkbldr/src/editoricon.cpp)는 빨강·초록·파랑·빨강 순으로 글자를 겹쳐 그립니다. X11에서는 윈도우 제목에 한글 파일명과 프로젝트 제목을 UTF-8로 전달합니다.

| 도구 | `--view` 값 | 뷰의 기능 |
| --- | --- | --- |
| 파일 | `files` | 폴더를 클릭해 이동하거나 파일 이름을 클릭해 엽니다. `<Screen>`과 `<Project>` XML은 설계 탭에서, 나머지 텍스트 파일은 텍스트 탭에서 편집합니다. |
| 검색 | `search` | 현재 폴더와 하위 폴더에서 문자열을 찾습니다. [결과를 클릭](#텍스트-파일-열기와-검색)하면 텍스트 탭에서 그 줄과 열로 이동합니다. |
| 위젯 | `widgets` | 팔레트에서 위젯을 골라 배치하거나 트리에서 기존 위젯을 선택합니다. |
| 설정 | `settings` | 단일 화면 또는 프로젝트 제목과 현재 화면의 너비·높이를 편집합니다. 프로젝트에서는 모듈 목록에서 편집할 화면을 고를 수 있습니다. |
| 미리보기 | `preview` | 테스트를 시작합니다. 화면 크기를 100%, 75%, 50%로 바꿔 앵커 배치를 확인합니다. |

[위젯 갤러리](../../../../extkbldr/ui/widgets.xml)는 800 × 680 화면에 [표준 위젯 21종](../../../../extkbldr/WIDGETS.md)을 모두 보여 줍니다.
루트 `Screen` 하나에 팔레트로 배치할 수 있는 20종을 담았습니다.
왼쪽에서 위젯을 고른 뒤 캔버스를 드래그해주세요. 클릭만 하면 기본 크기로 배치합니다.
오른쪽 패널에서 속성과 콜백 이름을 지정하면 앱에서 [ExDoc](../../../../libex2/exux/exdoc.h)으로 저장한 문서를 읽거나 `gen`으로 코드를 생성할 수 있습니다.

XML 로더와 생성한 C++ 코드는 속성을 설정한 뒤 위젯을 처음 배치합니다. [선택 행 예제](../../../../extkbldr/test/selection.xml)의 `ListBox`에서 `selected`와 `fontSize`의 순서를 바꿔도 선택한 `seven` 행이 보입니다. `--set`으로 ID를 변경하면 다음 `--set`부터 새 ID를 사용합니다.

![위젯 갤러리의 확인 버튼 btnOk를 선택해 오른쪽 콜백 탭에서 onClick의 okClicked를 확인하는 편집기](img/extkbldr-editor.png)

왼쪽 위젯 트리에서 `Button btnOk`를 선택하면 가운데 캔버스의 **확인** 버튼에 크기 조절 핸들이 나타납니다. 오른쪽 **콜백** 탭의 `onClick` 행에서 생성할 핸들러 이름 `okClicked`를 확인해주세요.

갤러리의 `Image imgThumb`과 `<Label>` 위젯은 모두 `ExLabel`로 생성됩니다. 두 태그 모두 `src`와 `fit`으로 이미지를 지정하고 배치합니다. `<Label>`은 [이미지 위에 텍스트를 표시](extkbldr-03.md#속성-행에서-xml까지)할 수 있습니다. `Button btnOk`는 `ExBasic`을 직접 상속하는 `ExXmlButton`입니다. C++에서 이미지와 텍스트를 함께 표시하는 버튼은 [ExButton](../api/ExButton.md#setsrc)입니다.

### 갤러리 아래쪽의 위젯

`Ctrl+T`로 테스트 모드에 들어가서 리스트뷰의 `Camera 03`을 선택해주세요. 상태 줄에 `viewFiles.onChange` 값 2와 `selectionChanged` 핸들러가 표시됩니다. [XML 위젯 계층도](../api/ClassHierarchy.md#libexux)에서 각 태그의 클래스도 확인할 수 있습니다.

| 태그와 ID | 속성 및 사용법 |
| --- | --- |
| `ListView viewFiles` | `items`는 세로줄로 구분합니다. `selected="1"`은 두 번째 항목, `-1`은 선택 해제입니다. 사용자가 선택을 바꾸면 `onChange`로 0부터 시작하는 인덱스가 전달됩니다. [ExXmlListView](../../../../libex2/exux/exxmllistview.h)의 `view()`로 내부 [ExListView](../api/ExListView.md)를 사용할 수 있습니다. |
| `Surface previewSurface` | `placeholder`는 첫 프레임을 표시할 때까지 보이는 문구입니다. GUI에서 [ExXmlSurface](../../../../libex2/exux/exxmlsurface.h)의 `producer()`로 핸들을 얻어주세요. 작업자는 `publish()`로 이미지를 채우고 GUI는 `present()`로 최신 프레임을 표시합니다. [프레임 전달 예제](../api/ExSurface.md#examples)를 참고해주세요. |
| `TextEditor txtNotes` | 영상 표시 위젯 아래에 있는 두 줄의 메모를 편집합니다. [ExTextEditor](../api/ExTextEditor.md)는 긴 줄을 자동으로 나누고 편집할 때마다 `notesChanged`를 호출합니다. |
| `Dialog sampleDialog` | `title`과 자식 위젯이 화면 안에 표시됩니다. 앱에서 [ExXmlDialog](../../../../libex2/exux/exxmldialog.h)의 `open()`을 호출하면 모달로 동작합니다. `btnApply`의 `applyClicked`에 `accept()`를 연결하면 `onChange`의 `dialogFinished`에 1이 전달됩니다. `reject()`로 취소하면 0이 전달됩니다. |

[카메라 선택 예제](../../../../extkbldr/README.md#카메라-선택-예제)는 리스트뷰, 영상 표시 위젯, 대화상자를 C++로 연결합니다.
`<Project>` 안의 `<Dialog file="…">`는 별도 화면 파일을 참조하는 모듈입니다.
[설정 프로젝트](../../../../extkbldr/ui/settings-project/settings-demo.xml)는 시작 모듈 `main`과 대화상자 모듈 `settings`를 연결합니다.
`btnSettings`의 `onClick`으로 열고 `btnClose`의 `onClick`으로 닫습니다. 두 화면은 윈도우 하나를 공유하며, 대화상자가 열리면 그 안에서 키보드와 포인터 입력을 처리합니다.

숨긴 위젯과 그 자식은 캔버스에서 클릭할 수 없습니다. 왼쪽 트리에서 선택해 속성을 편집하면 됩니다. 숨긴 위젯과 표시된 위젯을 함께 선택하면 표시된 위젯에만 테두리가 나타납니다. `Shift`를 놓고 드래그하면 누른 위젯만 이동합니다. 여러 위젯을 함께 선택하면 선택 순서와 관계없이 이름과 타입이 모두 같은 속성만 표시합니다.

## Controls

메뉴를 열고 다른 제목에 포인터를 올리면 그 메뉴가 펼쳐집니다. 메뉴 밖을 클릭하면 아래의 도구나 캔버스에는 클릭을 전달하지 않고 메뉴를 닫습니다. `Esc`로도 닫을 수 있습니다.

[메뉴 막대](../../../../extkbldr/src/editwin.cpp)는 높이를 30px로 유지하고 메뉴를 연 동안만 [setSelect()](../api/ExWidget.md#setselect)로 입력 범위를 윈도우 아래쪽까지 넓힙니다. 포커스 테두리는 메뉴 막대에 표시합니다. 펼친 목록은 별도 위젯이 그리며 항목 사이로 강조 표시를 옮기면 이전 행과 새 행을 다시 그립니다.

**보기** 메뉴에서 글자 크기를 조절할 수 있습니다. 설계 탭과 Linux 파일 대화상자에서는 빌더의 기준 글자 크기(10~16 px)를, 텍스트 탭에서는 본문과 줄 번호의 크기(9~32 px)를 조절합니다.
두 설정은 편집기를 종료할 때까지 따로 유지됩니다. 캔버스에 배치한 위젯의 속성은 바뀌지 않습니다.

| 입력 | 동작 |
| --- | --- |
| `Ctrl++`, `Ctrl+-` | 글자 크기를 1 px씩 늘리거나 줄입니다. `Ctrl+=`으로도 글자를 키울 수 있습니다. 숫자 패드의 `+`와 `-`도 지원합니다. |
| `Ctrl+0` | 현재 조절하는 글자 크기를 기본값인 13 px로 되돌립니다. |
| `Ctrl+O` | 파일 열기 대화상자를 엽니다. 설계 탭의 경로를 직접 바꿨다면 그 파일을 엽니다. Linux에서는 `Ctrl+L`로 경로를 입력하고 `Enter`로 이동합니다. `Alt+↑`는 상위 폴더로 이동하고 `Esc`는 대화상자를 닫습니다. |
| Linux 파일 대화상자에서 `Ctrl+U` | 현재 입력 중인 경로나 파일 이름을 지웁니다. 새 텍스트 파일을 저장할 때 기본 이름인 `untitled.txt`를 지우고 원하는 이름을 입력해주세요. |
| `Ctrl+Shift+F` | 폴더 검색 뷰를 엽니다. 검색어를 입력한 뒤 `Enter` 또는 **검색**을 눌러주세요. |
| 검색 결과를 열 때 미저장 경고 | `Esc`로 취소하거나 `Enter`로 열어주세요. 다른 탭의 편집 내용은 유지됩니다. |
| `Ctrl+Tab`, `Ctrl+Shift+Tab` | 다음 또는 이전 텍스트 탭으로 이동합니다. 탭마다 선택과 스크롤 위치를 유지합니다. |
| `Ctrl+F`, `Ctrl+H` | 텍스트 탭에서 찾기 또는 바꾸기를 엽니다. 설계 탭에서 `Ctrl+F`는 폴더를 검색합니다. |
| `Ctrl+G`, `Ctrl+Shift+G` | 텍스트 탭에서 다음 또는 이전 일치를 선택합니다. |
| `Ctrl+P` | 현재 텍스트를 PDF로 인쇄합니다. |
| `Ctrl+Shift+N`, `Ctrl+W` | 새 텍스트 파일을 만들거나 텍스트 탭을 닫습니다. |
| `+ Screen`, `Ctrl+N` | 새 화면을 만듭니다. 저장하지 않은 변경을 버리려면 상태 줄의 안내에 따라 같은 명령을 한 번 더 실행해주세요. |
| 텍스트 탭에서 드래그, `Shift`+방향키, `Ctrl+A` | 범위 또는 전체를 선택합니다. |
| `Ctrl+X`, `Ctrl+C`, `Ctrl+V` | 시스템 클립보드로 잘라내기, 복사, 붙여넣기를 합니다. |
| 텍스트 탭에서 `Tab`, `Shift+Tab`, `Enter` | 들여쓰기를 늘리거나 줄입니다. 새 줄에는 앞줄의 들여쓰기를 적용합니다. |
| 팔레트의 `<`, `>` 또는 마우스 휠 | 높이가 부족하면 페이지 단위로 표시합니다. 팔레트 위에서 휠을 위로 굴리면 이전 페이지, 아래로 굴리면 다음 페이지로 이동합니다. |
| 위젯 이동이나 크기 조절 중 `Esc` | 드래그를 취소하고 원래 배치로 되돌립니다. |
| 설계 탭에서 `PageUp`, `PageDown` | 선택한 위젯을 앞으로 보내거나 뒤로 보냅니다. |
| 같은 팔레트 버튼을 다시 누르거나 `Esc` | 배치를 취소합니다. 위젯을 배치한 뒤에도 선택이 자동으로 풀립니다. |
| `Ctrl+S`, `Ctrl+Shift+S` | 활성 탭을 저장하거나 다른 이름으로 저장합니다. 프로젝트 모듈은 지정된 경로에 `Ctrl+S`로 저장해주세요. |
| `Ctrl+Z`, `Ctrl+Y` | 활성 탭에서 실행을 취소하거나 다시 적용합니다. |
| `Shift` 또는 `Ctrl`을 누른 채 클릭 | X11에서 같은 부모 아래 위젯을 선택에 추가하거나 제외합니다. |
| `Tab`, `Shift+Tab`, `Enter`, `Esc` | 속성 입력란을 이동하고 편집값을 확정하거나 취소합니다. 열린 콤보 목록은 방향키와 `Esc`를 먼저 처리합니다. |
| `Ctrl+T` | 편집기 안에서 시험하고 다시 편집으로 돌아옵니다. 프로젝트는 시작 화면부터 시험합니다. |
| `Ctrl+G` | 설계 탭에서 C++ 코드를 생성합니다. 프로젝트를 컴파일해 별도 윈도우에서 실행하려면 **빌드 → 빌드 및 실행**을 선택합니다. |
| `o`, `r`, 오른쪽 클릭 | 단일 화면 미리보기에서 경계를 표시하거나 문서를 다시 읽거나 위젯 정보를 출력합니다. 입력란에 포커스가 있으면 `o`와 `r`은 글자로 입력됩니다. |

### 저장 충돌과 코드 생성

새 화면에 경로를 지정해 열면 `Ctrl+G`로 코드를 생성하기 전에 XML을 먼저 저장합니다. 첫 저장 전에 같은 이름의 파일이 생기면 덮어쓸지 확인합니다. 다른 폴더에 저장하면 설계와 미리보기가 그 폴더를 기준으로 이미지와 글꼴의 상대 경로를 다시 해석합니다.

프로젝트를 연 뒤 디스크의 매니페스트가 달라지면 설계와 XML 원문 모두 저장을 중단합니다. 편집 내용을 보존하고 프로젝트를 다시 열어 링크를 확인해주세요.

단독 화면 XML이나 텍스트 파일을 연 뒤 외부에서 내용을 바꾸거나 파일을 삭제하면 편집기가 저장을 중단합니다. 현재 편집 내용을 보존하려면 `Ctrl+Shift+S`를 눌러 다른 이름으로 저장해주세요.

## Environment

로고와 윈도우 아이콘을 기본값 `CONF_CAIRO=y`에서는 Cairo로, `CONF_CAIRO=n`에서는 EXGL로 그립니다. Linux의 `extk-1.2/`에서 `make CONF_CAIRO=n extkbldr`로 EXGL을 선택합니다. MSYS2에서는 `make -C extkbldr -f win32.mk CONF_CAIRO=n`을 실행하고 Visual Studio에서는 MSBuild에 `/p:CONF_CAIRO=n`을 전달합니다. 공용 위젯, XML 화면과 생성한 앱은 두 구성 모두 EXGL을 사용합니다.

- 편집기와 미리보기, 새로 생성한 앱은 [`ExHost::runGui()`](../api/ExHost.md#rungui)로 별도 GUI 스레드에서 윈도우를 엽니다. `DISPLAY`는 연결할 X 서버를 지정합니다. `check`, `classes`, `render`, `gen` 및 `edit --snapshot`은 디스플레이와 별도 GUI 스레드 없이 실행합니다.
- `EX_FONT`는 사용할 수 있는 문서 글꼴이 없을 때 우선 시도할 글꼴 파일입니다. 이후 문서 기준 `font/NanumGothic.ttf`와 시스템 글꼴을 찾습니다.
- [Linux 파일 대화상자](../../../../extkbldr/src/filedlg_posix.cpp)는 빌더 윈도우 안에서 열립니다. [Windows 구현](../../../../extkbldr/src/filedlg_w32.cpp)은 시스템의 파일 열기·저장 대화상자를 사용합니다. 기존 파일을 선택하면 덮어쓸지 묻습니다. **예**를 누르면 교체하고 **아니요**를 누르면 이름을 다시 선택합니다. Linux X11의 `build-run`에는 GNU Make와 C++17 컴파일러가 필요합니다.

## Files

| 파일 | 생성 및 갱신 규칙 |
| --- | --- |
| `<이름>_ui.h`, `<이름>_ui.cpp` | 단일 화면의 위젯과 구성 코드를 매번 갱신합니다. |
| `<이름>.h`, `<이름>.cpp` | 단일 화면의 사용자 핸들러를 구현합니다. 다시 생성할 때는 기존 구현을 유지하면서 새 핸들러를 추가합니다. |
| `<이름>_project.h`, `<이름>_project.cpp` | 프로젝트와 모듈 XML을 포함합니다. 매번 갱신합니다. 글꼴과 이미지 파일은 별도로 배포합니다. |
| `<이름>_main.cpp`, `<이름>.mk` | `gen --main`과 `build-run`에서 만듭니다. 기본적으로 기존 파일을 유지합니다. |
| `build-run.log.*` | 출력 디렉터리에서 컴파일러와 생성 앱의 실행 기록을 확인합니다. |

`<이름>_project.cpp`의 `load()`는 [`ExPath::join()`](../api/ExPath.md#join)으로 리소스 디렉터리와 프로젝트 파일명을 결합한 뒤 [`ExProject::parse()`](../api/ExProject.md#parse)에 전달합니다. 기존 로더를 갱신하려면 같은 프로젝트 XML로 `gen`을 다시 실행해주세요.

기본 설정에서는 생성 파일 경로에 사용자 파일이 있으면 쓰기를 시작하기 전에 중단합니다. 예를 들어 `panel_ui.xml`의 사용자 파일 `panel_ui.cpp`는 `panel.xml`의 생성 파일과 이름이 같습니다. `--name`으로 다른 기본 이름을 지정하거나 출력 디렉터리를 바꿔주세요. 빌더는 모든 임시 파일의 쓰기와 닫기에 성공한 뒤 원본을 교체합니다.

생성 파일이나 Linux 빌드의 실행 파일·중간 파일이 입력 XML과 겹치면 `--force`를 지정해도 파일을 쓰기 전에 중단합니다. 예를 들어 `main.xml.xml` 프로젝트가 `main.xml` 모듈을 사용하면 실행 파일 이름도 `main.xml`이 됩니다. `-o`로 별도 출력 폴더를 지정하거나 `--name`으로 실행 파일 이름을 바꿔주세요.

실행 파일 경로에 다른 프로젝트 XML이나 사용자 소스가 있으면 생성을 중단합니다. 새 Makefile은 `.<이름>.build/`에 중간 파일과 실행 파일의 `cksum` 결과를 저장합니다. 실행 파일 경로의 파일이 빌드 기록과 다르면 빌드와 `clean`을 중단합니다. 기존 Makefile은 기본적으로 유지하므로 새 규칙을 적용하려면 별도 폴더에 생성해 비교한 뒤 병합해주세요.

프로젝트의 기본 출력 이름에는 확장자를 뺀 파일명의 한글, 이름 안의 공백과 마침표를 유지합니다. 예를 들어 시작 모듈이 같아도 `첫째.xml`과 `둘째.xml`은 각각 `build/첫째/`와 `build/둘째/`에 빌드합니다. 다른 프로젝트의 출력 파일이 있거나 기존 진입점의 소속을 확인할 수 없으면 생성을 중단합니다.

단일 화면의 기본 사용자 클래스 이름이 `Screen`, `Window`, `Status` 등 X11 이름과 충돌하면 `Form`을 붙입니다. 예를 들어 `screen.xml`은 `ScreenForm`을 생성합니다. `--no-stub`으로 UI만 다시 생성해도 `ScreenFormUi`를 유지합니다. 이전 생성 헤더에 `ScreenUi`가 있으면 기존 진입점에서 계속 쓸 수 있게 이 클래스도 제공합니다. 사용자 클래스를 생성할 때 `--class`로 X11과 충돌하는 이름을 지정하면 오류를 반환합니다. 핸들러 이름이 생성할 클래스 이름과 같아도 오류를 반환합니다. 기존 헤더의 클래스가 다르면 새 디렉터리에 생성한 뒤 사용자 코드를 옮겨주세요. [ExCodegen](../api/ExCodegen.md)에서 기존 파일과 핸들러를 확인하는 기준을 확인하면 됩니다.

단일 화면에서 핸들러 이름을 바꾸거나 연결을 해제하면 기존 구현은 유지하고 생성한 선언에서 `override`만 제거합니다. 같은 이름을 다시 연결하면 `override`를 복원합니다.

이전 버전에서 만든 단일 화면은 같은 XML로 `gen`을 다시 실행한 뒤 사용자 핸들러의 선언과 정의를 `void name(ExBasic& sender, int32 value)` 형식으로 맞춰주세요. [코드 생성기](../../../../libex2/exux/excodegen.cpp)는 기존 사용자 함수의 매개변수 타입을 자동으로 바꾸지 않습니다. [이미지와 레이블](../api/ClassHierarchy.md#palette-and-xml-tags) 멤버는 모두 `ExLabel*`입니다. `<Image>`는 `ExLabel::createImage()`로, `<Label>`은 `ExLabel::create()`로 만듭니다.

## Exit status

- `0`은 성공입니다. `check`는 경고만 있어도 성공합니다.
- `1`은 인자, 검증, 출력, 빌드 또는 윈도우 초기화 오류를 나타냅니다. 컴파일에 실패하면 남아 있는 이전 실행 파일을 실행하지 않습니다.
- `build-run`이 앱을 실행하면 종료할 때까지 기다렸다가 앱의 종료 상태를 반환합니다. 명령 자체가 `SIGINT`나 `SIGTERM`으로 중단되면 128에 시그널 번호를 더한 값을 반환합니다.

## Examples

각 예제는 `extk-1.2/`에서 시작합니다. 먼저 빌더를 만듭니다.

```sh
make -j4 extkbldr
```

### 텍스트 파일 열기와 검색

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
"$bin" edit extkbldr/src/builder.h --view files --snapshot out/source.png
"$bin" edit extkbldr/ui/widgets.xml --text --snapshot out/xml-source.png
```

첫 번째 명령은 왼쪽에 파일 목록을, 가운데에 `builder.h` 소스를 표시한 편집기 화면을 저장합니다. 두 번째 명령은 갤러리의 XML 원문을 표시합니다.

![파일 탐색기 옆의 텍스트 탭에서 builder.h 소스와 줄 번호를 확인하는 모습](img/extkbldr-source.png)

직접 찾으려면 X11에서 첫 번째 명령의 `--snapshot out/source.png`를 빼고 실행해주세요.
`Ctrl+Shift+F`를 누르고 `struct PropOverride`를 입력한 뒤 `Enter`를 눌러주세요. 결과 목록에서 `builder.h`를 클릭하거나 방향키로 선택하고 `Enter`를 누르면 선언으로 이동합니다.

[공용 입력기](../api/ExTextInput.md)는 X11에서 XIM을, Windows에서 IME를 사용합니다. 입력기가 조합 내용을 전달하면 밑줄로 표시하고 확정할 때 선택 영역을 한 번 교체합니다. 조합을 취소하면 원문과 선택이 유지됩니다. 저장, 검색, 실행 취소 기록에는 확정된 글자만 반영합니다.

조합 중에 텍스트 편집기가 포커스를 잃으면 [포커스 처리기](../../../../libex2/exux/extexteditor.cpp)가 확정되지 않은 조합 표시를 지우고 커서가 보이도록 화면을 갱신합니다. 고정 폭 편집기에서는 [반각 한글 자모도 두 칸](../api/ExTextLayout.md#exgraphemeboundaries)을 차지합니다. 아래 검색 결과의 열 번호는 화면의 칸 수와 다를 수 있습니다.

소스 편집기는 영문과 숫자에 [나눔고딕코딩](../../../../appdemo/res/font/NanumGothicCoding.ttf)을 우선 사용하며, 이 글꼴이 없으면 툴킷 기본 글꼴로 표시합니다. 예를 들어 분해형 `한`이 들어 있는 파일에서 완성형 `한`을 검색해보면 됩니다. [NFC로 정규화](../api/ExTextLayout.md#exnormalizenfc)한 뒤 비교하고 원문에서 찾은 글자로 이동합니다. 파일명과 본문은 정규화해 덮어쓰지 않습니다. 호환 자모 `ㅎㅏㄴ`은 별개로 취급합니다.

[텍스트 편집기](../api/ExTextEditor.md)의 **텍스트** 메뉴에서 자동 줄바꿈, 줄 번호, 공백 표시, 구문 강조와 읽기 전용을
선택합니다.
탭 너비는 4칸이며 **탭 너비 2칸**을 켜면 2칸으로 바뀝니다.
자동 줄바꿈은 원문과 줄 번호에 영향을 주지 않습니다.
괄호 옆에 커서를 놓으면 구문 강조가 같은 종류의 괄호 쌍을 표시합니다.
UTF-8 단어 목록을 열면 한 줄에 한 단어씩 읽어 **다음 미등록 단어**로 이동할 수 있습니다.
NFC로 비교하며 영문 ASCII 대소문자를 구분하지 않습니다.
이 기능은 사전에 없는 단어를 선택하며 문법이나 활용형을 판정하지 않습니다.

텍스트 탭에서 `Ctrl+F`를 누르면 저장 전 내용까지 검색합니다.
`Ctrl+H`로 바꿀 내용을 입력하고 **바꾸기** 또는 **모두 바꾸기**를 선택해주세요.
**대소문자**, **단어**, **정규식**을 함께 설정할 수 있습니다.
일반 검색은 NFC로 비교하고 정규식은 원문에서 찾습니다.
정규식 그룹은 바꿀 내용에서 `$1`처럼 참조할 수 있습니다.
모두 바꾼 내용은 `Ctrl+Z` 한 번으로 되돌립니다.
`Ctrl+Shift+F`는 디스크에서 파일당 2 MiB 이하인 UTF-8 파일을 검색합니다.

**인코딩** 메뉴에서 CP949 파일을 열거나 UTF-8, BOM을 포함한 UTF-8, UTF-16LE,
UTF-16BE 또는 CP949로 저장할 수 있습니다.
기본 열기는 BOM을 읽어 UTF-8과 UTF-16을 구분하고 BOM이 없으면 UTF-8로 읽습니다.
설계에 연결한 XML은 UTF-8로 저장합니다.
`Ctrl+P`는 저장 전 내용을 A4 크기의 회색조 이미지로 나눠 PDF 파일에 저장합니다.
PDF에서 글자를 선택하거나 검색할 수 없습니다.

화면을 표시하는 빌더는 5초마다 파일의 수정 시각과 크기를 확인합니다.
변경된 파일은 탭에 편집 내용이 없으면 다시 읽고, 편집 중이면 상태 줄에 알립니다.
저장 전에는 디스크의 원문 전체를 비교합니다.
**최근** 메뉴에는 파일 경로와 인코딩을 최대 10건 보관합니다.
**텍스트 → 세션 복원**은 중단된 세션을 우선 복원하며, 없으면 마지막 정상 종료 때
열려 있던 파일을 다시 엽니다.
저장 전 원문은 5초마다 별도 파일에 평문으로 기록하며 이름 없는 탭으로 복원합니다.
Linux에서는 `$XDG_STATE_HOME/extkbldr/sessions`를 사용합니다.
기본 경로는 `$HOME/.local/state/extkbldr/sessions`입니다.
Windows에서는 `%LOCALAPPDATA%\extkbldr\sessions`를 사용합니다.

- [텍스트 편집기](../../../../extkbldr/src/texteditor.h)는 원본과 UTF-8 변환 결과가 각각 8 MiB 이하인 파일을 엽니다. 제어 문자는 탭과 줄바꿈만 허용하고, 파일의 기존 BOM과 줄바꿈 형식을 유지합니다. 저장하기 전에 디스크의 내용이 바뀌면 다른 이름으로 저장하도록 안내합니다.
- 설계 화면을 저장한 뒤 **파일 → XML 소스 편집**을 선택해주세요. 원문을 수정해 저장하면 문서를 검증한 뒤 설계 탭을 갱신합니다. 같은 파일의 변경이 남아 있으면 현재 탭을 먼저 저장해주세요.
- 같은 원문을 다시 열 때 저장하지 않은 편집이 없으면 디스크의 변경을 반영합니다. 내용이 같으면 커서와 실행 취소 기록을 유지합니다. 프로젝트 링크를 검사할 때 다른 모듈의 XML에는 텍스트 탭의 8 MiB 제한을 적용하지 않습니다.
- [폴더 검색](../../../../extkbldr/src/workfiles.cpp)은 디스크의 파일에서 ASCII 대소문자를 구분하지 않고 한 줄마다 첫 번째 일치를 표시합니다. 행과 열은 1부터 세며 한글 한 글자와 탭은 각각 한 열입니다.
- 심볼릭 링크와 `.git`, `.svn`, `.hg`, `build`, `out`, `node_modules` 하위 폴더는 건너뜁니다. 한 번에 파일과 폴더를 합쳐 최대 4,096개, 총 8 MiB를 읽고 500줄까지 표시합니다. 한도에 도달하면 하위 폴더를 선택해 다시 검색해주세요.

### 화면과 편집기 이미지 저장

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui/widgets.xml
"$bin" check "$ui"
"$bin" render "$ui" -o out/gallery.png --set chkAuto.checked=false
"$bin" edit "$ui" --select btnOk --tab callbacks --snapshot out/editor.png
```

`gallery.png`는 자동 시작 체크를 해제한 800 × 680 화면입니다. `editor.png`는 확인 버튼의 콜백 탭을 연 편집기입니다. XML 파일은 그대로 유지됩니다.

### 카메라 선택과 배치 도구 확인

세 위젯의 표시값을 한 번에 바꾸고 `Dialog` 배치 도구를 선택한 편집기도 저장해보면 됩니다.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui/widgets.xml
"$bin" render "$ui" -o out/camera.png --set viewFiles.selected=2 \
    --set 'previewSurface.placeholder=Camera 03' --set 'sampleDialog.title=Camera 03'
"$bin" edit "$ui" --arm Dialog --snapshot out/palette.png
"$bin" edit "$ui" --view preview --snapshot out/preview.png
```

`camera.png`에서는 왼쪽 아래 리스트뷰의 세 번째 행인 `Camera 03`이 파란색으로 강조됩니다. 영상 영역의 문구와 대화상자 제목에도 `Camera 03`이 표시됩니다.
`palette.png`에는 `Dialog` 배치 도구가 선택됩니다. `--arm`은 캔버스에 새 위젯을 추가하기 전 단계입니다.

`camera.png`와 편집기 미리보기인 `preview.png` 모두 [리스트뷰](../api/ExListView.md)에 `Camera 01`부터 `Camera 07`까지와 위아래 버튼의 `^`, `v`가 표시됩니다. 앞선 `--set`은 `render`에만 적용되므로 미리보기에는 XML의 원래 선택 항목인 `Camera 02`가 강조됩니다.

### XML을 변경하지 않고 온도 미리 보기

게이지와 스핀 상자에는 각각 `value` 속성이 있습니다. 한 번의 렌더링에서 두 값만 24에서 28로 바꾸고 원본 XML을 복사본과 비교합니다.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui/widgets.xml
work=$(mktemp -d)
cp "$ui" "$work/original.xml"
"$bin" render "$ui" -o "$work/temperature.png" \
    --set gaugeTemp.value=28 --set spnTemp.value=28
test -s "$work/temperature.png" && cmp "$ui" "$work/original.xml" && printf 'OK\n'
```

저장한 PNG에서는 두 위젯 모두 `28°C`를 표시합니다. 마지막 명령은 PNG 파일이 비어 있지 않고 원본 XML이 바뀌지 않았으면 `OK`를 출력합니다. `--set`을 생략하고 다시 렌더링하면 두 값은 `24°C`로 돌아갑니다.

![가운데 열에서 게이지와 설정 온도 스핀 상자가 모두 28°C를 표시하는 위젯 갤러리](img/extkbldr-temperature.png)

### 확인 버튼의 콜백 코드 찾기

화면 하나에서 C++ 코드를 생성한 뒤 [편집기의 콜백 이름](#description)으로 연결부와 구현부를 찾습니다.

```sh
work=$(mktemp -d)
./out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/widgets.xml \
    -o "$work" --name gallery --class Gallery
grep -F 'this->okClicked(' "$work/gallery_ui.cpp"
grep -F 'void Gallery::okClicked(' "$work/gallery.cpp"
```

코드 생성기는 XML 속성 `onClick`에 대응하는 `ExEvent::Click`을 [`exEventCpp()`](../../../../libex2/exux/excore.cpp)로 구합니다. 첫 줄은 `btnOk`의 클릭 이벤트에 연결한 콜백이고 두 번째 줄은 `Gallery::okClicked`의 정의입니다. 버튼 동작은 `gallery.cpp`에서 수정합니다. `gallery_ui.cpp`는 코드를 생성할 때마다 다시 씁니다.

### 단일 화면에서 실행 파일 만들기

```sh
./out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/demo.xml --main -o out/demo-ui
make -C out/demo-ui -f demo.mk
./out/demo-ui/demo
```

`-o out/demo-ui`는 생성 코드와 앱을 둘 디렉터리를 정합니다. 생성된 `demo.mk`에서 `OUTDIR`는 링크할 라이브러리의 디렉터리입니다. [빌더가 생성하는 Makefile](../../../../extkbldr/src/projectgen.cpp)은 `libexux`와 `libex2`를 순서대로 링크합니다.

생성된 Makefile은 X11과 fb0을 전환해도 같은 이름의 실행 파일을 갱신합니다. 헤더가 바뀌면 직접 또는 간접 참조한 소스만 다시 컴파일합니다. 링크 옵션만 바꾸면 다시 링크합니다.
GNU Make 4.2 이상은 라이브러리 옆의 `.a.abi` 파일에서 화면 구성, 아키텍처, 디버그·릴리스, PPOLL과 RTTI 설정을 확인합니다. 기존 `.mk`를 유지하면서 새 규칙을 적용하는 방법은 [빌더 안내서](../../../../extkbldr/README.md)에서 확인하면 됩니다.

### 프로젝트 검사와 빌드

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
project=extkbldr/ui/settings-project/settings-demo.xml
"$bin" check "$project"
"$bin" build-run "$project" --build-only -o out/settings-test
```

검사 결과는 모듈 2개, 링크 2개입니다. X11 세션에서 마지막 명령의 `--build-only`를 빼면 생성 앱을 실행합니다.

### Windows에서 빌드하고 실행하기

#### Visual Studio 2022와 2026

[Visual Studio 2022](../../../../build-vs2022/extk-1.2-vs2022.sln) 또는 [Visual Studio 2026](../../../../build-vs2026/extk-1.2-vs2026.sln) 솔루션을 열어주세요. 기본 구성은 Windows 10 버전 1903 이상에서 내장 ICU와 Cairo를 사용합니다. 공통 빌드 설정에서 `ExtkUseExternalIcu=true`를 선택하면 [appdemo2와 같은 방법](appdemo2.md#windows에서-빌드하고-실행하기)으로 외부 ICU의 x64 설치 경로를 지정해주세요. 편집기의 글자 배치는 두 설정에서 모두 [ExTextLayout](../api/ExTextLayout.md#shape)을 사용합니다.

`extkbldr`를 시작 프로젝트로 지정하고 `Debug | x64` 또는 `Release | x64`를 선택해주세요. `F5`를 누르면 `extk-1.2/`에서 `edit extkbldr/ui/demo.xml` 인자로 실행되어 [예제 화면](../../../../extkbldr/ui/demo.xml)이 열립니다.

Visual Studio 2022에서 디버그 빌드를 마친 뒤 `extk-1.2/`에서 PowerShell로 XML을 검사해주세요. Visual Studio 2026에서는 `build-vs2022`를 `build-vs2026`으로, 릴리스 빌드에서는 `Debug`를 `Release`로 바꿔주세요.

```powershell
.\build-vs2022\extkbldr\x64\Debug\extkbldr.exe check extkbldr/ui/demo.xml
```

예제 화면의 검사 결과는 `0 error(s), 0 warning(s)`입니다.

#### MSYS2 MINGW64

MSYS2 MINGW64 셸에서 `extk-1.2/`로 이동해주세요. POSIX 스레드를 지원하는 C++17 컴파일러와 GNU Make를 사용해주세요. [공통 빌드 설정](../../../../mkcore/extk-win32.mk)에 맞춰 라이브러리와 DLL을 같은 환경에서 준비해주세요.

아래 명령은 기본 구성용입니다.
EXGL을 사용하려면 `pkg-config`에서 `cairo`를 빼고 빌드와 테스트의 `make` 명령에
`CONF_CAIRO=n`을 추가해주세요.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C extkbldr -f win32.mk test
./out/dbg/extkbldr_win32_x64_a.exe edit extkbldr/src/builder.h --text
```

## Classification

Linux와 Windows용 XML 화면 편집기와 명령줄 도구입니다. `libexux`와 `libex2`를 사용합니다.
생성한 프로젝트의 `build-run`은 Linux X11 빌드에서만 제공합니다. `CONF_X11=n`으로 빌드한 `out/dbg/extkbldr_fb0_x64_a.bin`은 헤드리스 명령을 지원하며 프레임버퍼 장치를 직접 열지 않습니다.

## See also

[편집기 사용법](../../../../extkbldr/README.md) · [명령 처리](../../../../extkbldr/src/main.cpp) · [프로젝트 빌드](../../../../extkbldr/src/projectbuild.cpp) · [PNG 저장 API 예제](../../../../libex2/exux/README.md#디스플레이-없이-png-저장) · [ExFocusScope](../api/ExFocusScope.md) · [ExDialog](../api/ExDialog.md) · [작업 메모](../../../../libex2/exux/workmemo.md)
