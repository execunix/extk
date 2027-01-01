# extkbldr 화면·텍스트 편집기

[English](README.en.md)

[명령과 실행 예제](../docs/refdoc/ko/app/extkbldr.md) · [위젯 레퍼런스](WIDGETS.md) ·
[작업 메모](../libex2/exux/workmemo.md) ·
[위젯 계층도](../docs/devnote/img/22-01-widget-hierarchy.svg)

![빨강 E, 초록 x, 파랑 T, 빨강 k를 겹쳐 그린 ExTk 윈도우 아이콘](img/extk.png)

extkbldr에서는 XML 화면을 설계하고 소스 파일을 편집합니다.
편집기에는 VS Code와 비슷한 어두운 테마를 적용했습니다.
왼쪽 도구 모음에서 **파일**, **검색**, **위젯**, **설정**, **미리보기** 중 하나를 선택하면
도구 모음 옆에 선택한 뷰가 열립니다.
위젯을 배치하고 콜백을 연결한 뒤 C++ 코드를 생성하면 됩니다.
명령줄에서도 같은 XML을 검증하고 화면을 PNG로 저장할 수 있습니다.
시작 화면과 여기서 여는 대화상자를 한 프로젝트에서 함께 편집할 수 있습니다.
Linux X11에서는 생성한 앱을 빌드해 별도 윈도우에서 실행할 수 있습니다.
위젯과 프로퍼티 리플렉션은 [libexux](../libex2/exux/README.md)에 있습니다.

![왼쪽 세로 도구 모음과 위젯 팔레트, 가운데 설계 캔버스, 오른쪽 속성 편집 패널](img/editor.png)

[위젯 갤러리](ui/widgets.xml)를 열면 800 × 680 화면에서 루트 `Screen`과
[팔레트 위젯 20종](#표준-위젯)을 확인할 수 있습니다.
아래쪽의 리스트뷰에서 카메라를 선택하고 영상 표시 영역과 대화상자를 앱에 연결하는 방법은
[카메라 선택 예제](#카메라-선택-예제)를 참고하면 됩니다.

## 빌드

Windows 빌드 방법은 [Visual Studio와 MSYS2 빌드 안내](#windows)에서 확인하면 됩니다.

### Linux

편집기는 로고와 윈도우 아이콘을 기본값 `CONF_CAIRO=y`에서 Cairo로 그립니다.
`extk-1.2/`에서 `make CONF_CAIRO=n extkbldr`로 빌드하면 EXGL로 그립니다.
공용 위젯, XML 화면과 생성한 앱은 두 구성 모두 EXGL을 사용합니다.
Linux에서는 FreeType과 ICU 개발 패키지를 준비하고 `y`일 때 Cairo도 설치해주세요.
소스 편집기는 [나눔고딕코딩](../appdemo/res/font/NanumGothicCoding.ttf)을 우선 사용합니다.
이 파일이 없으면 등록된 기본 글꼴로 표시합니다.

저장소 루트에서 아래 명령을 실행합니다.
Linux 데스크톱에서 편집기는 X11을 기본으로 사용합니다.
`extk-1.2/`에서 `make extkbldr`를 실행하면 편집기와 같은 구성으로 `libex2`와 `libexux`의
정적 라이브러리도 빌드합니다.
`make -C extkbldr`와 `make -C libex2/exux extkbldr`도 같은 [편집기 Makefile](Makefile)을 사용합니다.
기본 장치 빌드와 설치에는 편집기 실행 파일이 포함되지 않습니다.

```sh
cd extk-1.2
make -j4 extkbldr
bin=out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui
"$bin" check "$ui/widgets.xml"
"$bin" edit "$ui/widgets.xml" --snapshot out/editor.png --select btnOk
"$bin" edit "$ui/widgets.xml"
```

`_x64`는 x86-64 아키텍처를, `.bin` 앞의 `_a`는 정적 링크를 뜻합니다.
기본 빌드는 `out/dbg/`를 사용합니다.
`make -C extkbldr CONF_X11=y release` 또는 `make CONF_X11=y RELEASE_BUILD=y extkbldr`로
빌드하면
`out/rel/extkbldr_x11_x64_a.bin`이 생성됩니다.
`make OUTDIR=경로 extkbldr`로 빌드하면 실행 파일과 라이브러리를 그 디렉터리에 바로 만듭니다.
두 구성에서 파일명이 같으므로 디버그와 릴리스에 서로 다른 경로를 지정해주세요.
`-o`와 `--snapshot`으로 지정한 출력 경로는 빌드 구성에 따라 바뀌지 않습니다.
이후 명령은 모두 `extk-1.2/`에서 실행합니다.

```sh
make -C extkbldr CONF_X11=n test
make -C extkbldr CONF_X11=y test
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr test-x11
```

`test`는 실제 디스플레이 없이 XML 검증, 편집, 렌더링, 생성 코드 빌드와 사용자 파일 보존을
확인합니다.
`test-x11`은 별도 X 서버에서 한글 윈도우 제목, 윈도우 크기 변경, 보조 키와 숫자 키패드 단축키를
검사합니다.
서로 떨어진 화면 영역의 전송과 Xlib 큐에 남은 입력도 확인합니다.
`CONF_X11=n`으로 만든 `out/dbg/extkbldr_fb0_x64_a.bin`은 `check`, `render`, `gen`,
`edit --snapshot`을 지원합니다.
이 설정에서 `ExHost`는 화면 장치를 열지 않습니다.
실제 프레임버퍼의 출력과 입력 연결은 앱이 담당합니다.

### Windows

Visual Studio에서 `F5`를 누르면 편집기에 [예제 화면](ui/demo.xml)이 열립니다.

1. [Visual Studio 2022](../build-vs2022/extk-1.2-vs2022.sln) 또는
   [Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) 솔루션을 열어주세요.
2. `extkbldr`를 시작 프로젝트로 지정하고 `Debug | x64` 또는 `Release | x64`를 선택해주세요.
   `F5`로 실행하면 작업 디렉터리는 `extk-1.2/`, 인자는 `edit extkbldr/ui/demo.xml`입니다.

기본 구성은 Windows 10 버전 1903 이상에서 내장 ICU와 Cairo를 사용합니다.
EXGL 구성은 MSBuild에 `/p:CONF_CAIRO=n`을 전달하거나 MSYS2의 `extk-1.2/`에서
`make -C extkbldr -f win32.mk CONF_CAIRO=n`으로 빌드합니다.
[공통 빌드 설정](../mkcore/msvc/extk-text.props)에서 `ExtkUseExternalIcu=true`를 선택하면
[appdemo2와 같은 방법](../appdemo2/README.md#windows에서-빌드하기)으로 외부 ICU의 x64 설치 경로를
지정해주세요.
편집기의 [글자 배치](src/texteditor.cpp)는 두 설정에서 모두 `ExTextLayout`을 사용합니다.

Visual Studio 2022의 디버그 실행 파일은 `build-vs2022/extkbldr/x64/Debug/extkbldr.exe`입니다.
Visual Studio 2026은 `build-vs2026`, 릴리스 구성은 `Release` 폴더를 사용합니다.
[Windows 명령 예제](../docs/refdoc/ko/app/extkbldr.md#windows에서-빌드하고-실행하기)에서 콘솔의 XML
검사와 MSYS2 MINGW64 빌드 방법을 확인하면 됩니다.
생성한 프로젝트의 `build-run`은 Linux X11에서만 지원합니다.

## 런타임 API

[exux2.h](../libex2/exux/exux2.h)는 `libex2/exux/`의 [excore.h](../libex2/exux/excore.h)와
[exbasic.h](../libex2/exux/exbasic.h)를 포함합니다.
C++에서 `<exux2.h>`를 포함하면 `ExBasic`을 상속한 `ExLabel`, `ExSlider` 등을 만들 수 있습니다.
빌더는 XML의 `<Image>`와 `<Label>`을 모두 `ExLabel`로 생성합니다.
두 태그 모두 `src`로 이미지 리소스를 선택하고 `fit`으로 배치합니다.
`<Image>`는 이미지가 없으면 빈 이미지 표식을 표시합니다.
`<Label>`은 이미지 위에 텍스트를 표시하며 `src`를 생략하면 텍스트만 표시합니다.
`<Resources>`에 `<Image id="logo" file="logo.gif"/>`를 등록하고 위젯에 `src="logo"`를
지정하면 미리보기와 생성 앱에서 첫 프레임을 정지 이미지로 표시합니다.
두 환경 모두 [ExRes::loadImage()](../docs/refdoc/ko/api/ExRes.md#loadimage)를 사용하므로
각각의 `libex2`에 GIF 디코더가 필요합니다(`CONF_IMM_GIF=y`, 기본값).
`file="logo.tiff"`를 지정하면 Classic TIFF의 첫 페이지를 표시합니다.
미리보기와 생성 앱 모두 `CONF_IMM_TIFF=y`(기본값)로 빌드한 `libex2`를 사용합니다.
XML의 `<Button>`은 `ExBasic`을 직접 상속하는 `ExXmlButton`으로 생성됩니다.
C++에서 버튼에 이미지와 텍스트를 함께 표시하려면 `ExLabel`을 상속한
[ExButton](../libex2/exux/exbutton.h)을 사용합니다.

[exbuilder.h](../libex2/exux/exbuilder.h)는 `exux2.h`를 포함하고 `libex2/exux/`의
[XML 문서 모델](../libex2/exux/exdoc.h), [화면 프로젝트](../libex2/exux/exproject.h),
[코드 생성](../libex2/exux/excodegen.h)과 [윈도우 관리](../libex2/exux/exhost.h)를 제공합니다.
경로·파일·환경 변수 함수는 콘솔과 GUI 앱이 공유하는
[explat.h](../libex2/excu/explat.h)에 선언합니다.
`ExHost(argc, argv)`는 [ExHost::init()](../libex2/exux/exhost.h)을 호출한 뒤 Main Watch를
초기화합니다.
파일 하나를 저장할 때는 [exWriteTextFile()](../libex2/exux/exproject.h)을 사용합니다.
편집기와 미리보기는 [ExHost::runGui()](../docs/refdoc/ko/api/ExHost.md#rungui)가 시작한 GUI
스레드에서 윈도우를 엽니다.
단일 화면과 프로젝트의 `render`, 편집기의 `--snapshot`은 메인 스레드에서
[ExHost](../libex2/exux/exhost.h)의 헤드리스 캔버스에 그립니다.
문서 로더와 생성 앱은 [ExRes::ensureDefaultFont()](../libex2/exux/excore.h)로
문서에 선언한 글꼴을 먼저 확인하고, 사용할 수 없으면 대체 글꼴을 찾습니다.
XML 태그별 속성과 이벤트는 [위젯 레퍼런스](WIDGETS.md)에서 확인할 수 있습니다.
여러 화면을 함께 유지하려면 `ExDoc::buildIsolated()`로 화면별 리소스를 분리합니다.

## GUI 빌더

```sh
bin=out/dbg/extkbldr_x11_x64_a.bin
"$bin"                                              # 새 화면
"$bin" edit extkbldr/ui/demo.xml --view widgets      # 화면 설계
"$bin" edit extkbldr/src/builder.h --view files      # 소스 파일 편집
"$bin" edit extkbldr/ui/demo.xml --text              # XML 원문 편집
```

### 윈도우 구성

열린 뷰의 아이콘을 다시 누르면 뷰가 접혀 편집 공간이 넓어집니다.
시작할 때 표시할 뷰는 `--view`로 고를 수 있습니다.
[EditorView](src/editwin.h)가 설계 탭 한 개와 여러 텍스트 탭을 관리합니다.
각 탭에 문서와 실행 취소 기록이 따로 있습니다.
[편집기 색상](src/editorstyle.h)은 설계하는 화면의 테마에 영향을 주지 않습니다.
[ExTk 아이콘](src/editoricon.cpp)은 상단 메뉴 왼쪽에 한 줄로, 윈도우 아이콘에는 두 줄로 표시합니다.
X11에서는 한글 파일명과 프로젝트 제목을 UTF-8로 전달합니다.

| 왼쪽 도구 | `--view` 값 | 바로 옆의 뷰에서 할 수 있는 작업 |
| --- | --- | --- |
| 파일 | `files` | 폴더를 클릭해 이동하고 파일을 클릭해 엽니다. **상위**를 누르면 한 단계 올라가고 **새로고침**을 누르면 목록이 갱신됩니다. **새 파일**은 빈 텍스트 탭을 엽니다. |
| 검색 | `search` | 현재 폴더와 하위 폴더에서 문자열을 찾습니다. 결과를 클릭하면 텍스트 탭에서 그 줄의 일치 위치로 이동합니다. |
| 위젯 | `widgets` | 팔레트에서 배치 도구를 고르거나 위젯 트리에서 자식 위젯을 선택합니다. X11에서는 `Shift` 또는 `Ctrl`을 누른 채 클릭해 여러 위젯을 고를 수 있습니다. |
| 설정 | `settings` | 제목과 현재 화면의 너비·높이를 편집합니다. 프로젝트에서는 제목이 프로젝트 전체에 적용됩니다. 아래 목록에서 편집할 모듈을 골라주세요. |
| 미리보기 | `preview` | 설계한 위젯을 바로 시험합니다. 화면 크기를 100%, 75%, 50%로 바꿔 앵커 배치를 확인하고 `Ctrl+T`로 편집에 돌아갑니다. |

| 영역 | 역할 |
|---|---|
| 메뉴와 상단 탭 | 명령을 선택하거나 설계와 텍스트 편집 사이를 전환합니다. |
| 캔버스 | 선택한 위젯을 함께 옮기거나 크기를 조절합니다. 화면에 보이는 다른 컨테이너로 끌어 놓으면 부모가 바뀝니다. 앵커 연결선도 표시합니다. |
| 속성 탭 | 선택한 위젯의 속성을 편집합니다. 여러 위젯을 선택하면 모든 위젯에서 이름과 타입이 같은 속성만 표시합니다. 플래그는 항목별로 켜고 끄며 앵커는 가장자리 버튼으로 설정합니다. |
| 콜백 탭 | `onClick` 등 위젯이 지원하는 이벤트에 핸들러 이름을 입력합니다. +를 누르면 `btnOkClicked`처럼 이름을 제안합니다. 문서의 콜백 함수 목록과 코드 생성 버튼도 이 탭에 있습니다. |
| 리소스 탭 | 글꼴과 이미지 파일을 등록하거나 제거하고 기본 글꼴을 지정합니다. 등록한 리소스는 위젯 속성의 콤보 상자에서 선택할 수 있습니다. |
| 상태 줄 | 명령 결과와 오류, 드래그 중인 위젯의 좌표와 크기, 테스트 모드의 이벤트, 텍스트 편집 위치를 표시합니다. |

### 파일 열기와 폴더 검색

1. **파일**에서 폴더를 열고 파일 이름을 클릭해주세요.
   `<Screen>`과 `<Project>` XML은 설계 탭에, 다른 텍스트 파일은 텍스트 탭에 열립니다.
   설계한 화면을 저장한 뒤 **파일 → XML 소스 편집**을 선택하면 원문을 열 수 있습니다.
2. `Ctrl+O`로도 파일을 열 수 있습니다.
   [Linux 파일 대화상자](src/filedlg_posix.cpp)에서 `Ctrl+L`을 누르고 경로를 입력한 뒤
   `Enter`를 누르면 지정한 위치로 이동합니다.
   `Alt+↑`로 상위 폴더에 가거나 `Esc`로 대화상자를 닫을 수 있습니다.
   다른 이름으로 저장할 때 기존 파일을 선택하면 덮어쓸지 다시 확인합니다.
   [Windows](src/filedlg_w32.cpp)에서는 시스템 파일 대화상자를 사용합니다.
   기존 파일을 선택한 뒤 덮어쓰기 확인에서 **예**를 눌러야 교체합니다.
   **아니요**를 누르면 파일 이름을 다시 선택할 수 있습니다.
3. `Ctrl+Shift+F`를 누르고 검색어를 입력한 뒤 `Enter` 또는 **검색**을 눌러주세요.
   예를 들어 `extkbldr/src`에서 `struct PropOverride`를 찾고 `builder.h` 결과를 클릭하면 선언으로
   이동합니다.
   키보드로는 결과 목록에서 방향키로 행을 고르고 `Enter`를 눌러주세요.

파일 탐색기와 Linux 파일 대화상자는 [WorkList](src/worklist.h)에 폴더를 먼저 표시합니다.
폴더 하나에서 최대 4,096개 항목을 읽습니다.
[폴더 검색](src/workfiles.cpp)은 디스크의 파일에서 줄마다 처음 일치한 위치를 표시합니다.
검색할 때는 ASCII 대소문자를 구분하지 않습니다.
심볼릭 링크와 `.git`, `.svn`, `.hg`, `build`, `out`, `node_modules` 하위 폴더는 건너뜁니다.
한 번에 파일과 폴더를 합쳐 최대 4,096개, 읽을 데이터는 총 8 MiB, 결과는 500줄까지 처리합니다.
범위를 줄이려면 **파일**에서 하위 폴더로 들어간 뒤 다시 검색해주세요.

### 텍스트 편집

**텍스트** 메뉴에서 자동 줄바꿈, 줄 번호, 공백 표시, 구문 강조와 읽기 전용을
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

[ExTextEditor](../docs/refdoc/ko/api/ExTextEditor.md)를 상속한
[TextEditor](src/texteditor.h)는 줄 번호와 현재 줄을 표시하고 C++ 키워드, XML 태그, 문자열과 주석을
줄 단위로 구분해 표시합니다.
[공용 입력기](../docs/refdoc/ko/api/ExTextInput.md)는 X11에서 XIM을, Windows에서 IME를 사용합니다.
입력기가 조합 내용을 전달하면 밑줄로 표시하고 확정할 때 선택 영역을 한 번 교체합니다.
조합을 취소하면 원문과 선택이 유지됩니다.
저장, 검색, 실행 취소 기록에는 확정된 글자만 반영합니다.

분해형 `한`이 들어 있는 파일에서 완성형 `한`을 검색해보면 됩니다.
[ICU로 두 문자열을 NFC로 정규화](../docs/refdoc/ko/api/ExTextLayout.md#exnormalizenfc)해 비교하고
원문에서 일치하는 위치로 이동합니다.
파일명과 본문은 원래 형태를 유지합니다.
호환 자모 `ㅎㅏㄴ`은 별개로 취급합니다.

텍스트 탭에서 [문서](../libex2/exux/extextdocument.h)의 원본과 UTF-8 변환 결과는 각각
8 MiB까지 허용합니다.
지정한 인코딩으로 읽을 수 없거나 탭·줄바꿈 이외의 제어 문자가 있으면 열지 않습니다.
프로젝트 링크를 검증할 때 읽는 다른 모듈의 XML에는 이 크기 제한이 없습니다.
기존 BOM과 줄바꿈을 유지하며 새 줄에는 파일의 첫 줄바꿈 형식을 적용합니다.
행과 열은 1부터 세며 탭 하나와 한글 한 글자는 각각 한 열을 차지합니다.
설계 탭과 텍스트 탭에서 같은 XML을 다룰 때는 먼저 현재 탭을 저장해주세요.
설계 중인 문서의 원문을 저장하면 문서를 검증한 뒤 설계 탭의 화면도 갱신합니다.
편집 중 디스크의 내용이 바뀌면 저장을 중지합니다.
프로젝트 XML이 외부에서 바뀌면 모듈 원문 저장도 중지합니다.
편집한 내용을 보관하려면 `Ctrl+Shift+S`로 다른 이름을 지정해주세요.
같은 XML을 다시 열거나 설계 탭에서 저장하면 텍스트 탭의 원문을 디스크의 내용과 비교합니다.
텍스트 탭에 저장하지 않은 변경이 있으면 이 비교를 건너뜁니다.
내용이 바뀌면 원문을 다시 읽고, 같으면 텍스트의 실행 취소 기록을 유지합니다.

| 입력 | 텍스트 탭에서의 동작 |
| --- | --- |
| `Ctrl+Tab`, `Ctrl+Shift+Tab` | 다음 또는 이전 텍스트 탭으로 이동합니다. 탭마다 선택과 스크롤 위치를 유지합니다. |
| `Ctrl+F`, `Ctrl+H` | 텍스트 탭에서 찾기 또는 바꾸기를 엽니다. 설계 탭에서 `Ctrl+F`는 폴더를 검색합니다. |
| `Ctrl+G`, `Ctrl+Shift+G` | 텍스트 탭에서 다음 또는 이전 일치를 선택합니다. |
| `Ctrl+P` | 현재 텍스트를 PDF로 인쇄합니다. |
| `Ctrl+Shift+N`, `Ctrl+W` | 새 텍스트 파일을 만들거나 텍스트 탭을 닫습니다. |
| Linux 파일 대화상자에서 `Ctrl+U` | 현재 입력 중인 경로나 파일 이름을 지웁니다. 새 파일을 저장할 때 기본 이름인 `untitled.txt`를 지우고 원하는 이름을 입력해주세요. |
| 마우스 드래그, `Shift`+방향키, `Ctrl+A` | 범위를 선택하거나 문서 전체를 선택합니다. |
| `Ctrl+X`, `Ctrl+C`, `Ctrl+V` | 선택한 텍스트를 잘라내거나 복사한 뒤 시스템 클립보드에서 붙여 넣습니다. |
| `Tab`, `Shift+Tab`, `Enter` | 들여쓰기를 늘리거나 줄입니다. 새 줄은 앞줄의 들여쓰기를 따릅니다. |
| `Home`, `End`, `Ctrl+Home`, `Ctrl+End` | 현재 줄 또는 문서의 처음과 끝으로 이동합니다. |
| `Ctrl+Z`, `Ctrl+Y` | 실행을 취소하거나 다시 적용합니다. |

### 글자 크기

**보기** 메뉴에서 **글자 크게**, **글자 작게**, **기본 글자 크기**를 선택하거나 `Ctrl`을 누른 채
`+`, `-`, `0`을 눌러주세요.
`Ctrl+=`과 숫자 키패드의 `+`, `-`도 사용할 수 있습니다.
한 번에 1px씩 조절하며 기본값은 13px입니다.

| 조작 위치 | 바뀌는 글자 | 범위 |
| --- | --- | --- |
| 설계 탭, Linux 파일 대화상자 | 메뉴와 패널, 목록, 입력란의 기준 크기가 바뀝니다. 설계 중인 위젯의 글자 크기는 그대로 유지됩니다. | 10~16px |
| 텍스트 탭 | 본문과 줄 번호의 크기가 바뀝니다. 줄 간격, 커서와 선택 영역도 함께 조절됩니다. | 9~32px |

두 크기는 각각 설정할 수 있으며 편집기를 종료할 때까지 유지됩니다.
`Ctrl+0`은 현재 조작 중인 쪽의 크기만 초기화합니다.

### 조작

상단 메뉴를 열고 다른 제목 위로 포인터를 옮기면 그 메뉴가 펼쳐집니다.
메뉴 밖을 클릭하면 아래쪽 도구나 캔버스에는 클릭을 전달하지 않고 메뉴를 닫습니다.

| 입력 | 동작 |
|---|---|
| 메뉴가 열린 상태에서 `↑` `↓` `←` `→` / `Enter` / `Esc` | 항목 또는 메뉴 사이 이동 / 선택한 명령 실행 / 메뉴 닫기 |
| `+ Screen` 또는 `Ctrl+N` | 새 화면을 만듭니다. 저장하지 않은 변경이 있으면 상태 줄의 안내를 확인해주세요. 변경을 버리려면 같은 명령을 한 번 더 실행해주세요. |
| 검색 결과를 열 때 미저장 경고 | `Esc`로 취소하거나 `Enter`로 열어주세요. 다른 탭의 편집 내용은 유지됩니다. |
| 팔레트의 `<`, `>` 또는 팔레트 위에서 마우스 휠 | 윈도우 높이가 부족하면 페이지 번호와 이동 버튼이 나타납니다. 휠을 위로 굴리면 이전 페이지, 아래로 굴리면 다음 페이지를 표시합니다. |
| 위젯 선택 후 캔버스 드래그 | 누른 지점에서 보이는 가장 안쪽 컨테이너(`Screen`, `Panel`, `Group`, `Dialog`)에 드래그한 크기로 배치합니다. 클릭만 하면 기본 크기를 사용합니다. |
| 위젯 클릭 / Shift·Ctrl+클릭 (X11) | 다른 위젯을 클릭하면 그 위젯만 선택합니다. Shift나 Ctrl을 누른 채 클릭하면 같은 부모를 둔 위젯을 선택에 추가하거나 선택에서 뺍니다. |
| 선택한 위젯 드래그 | 선택한 위젯을 함께 옮깁니다. 다른 컨테이너에 놓으면 그 컨테이너가 새 부모가 됩니다. |
| 핸들 드래그 | 선택 영역 크기 조절(구성 위젯도 비율에 맞춰 조정) |
| 방향키 (Shift: 10px) | 선택 위젯 이동 |
| 위젯 → 너비 맞추기 / 높이 맞추기 | 같은 부모의 위젯을 둘 이상 선택한 뒤, 처음 선택한 위젯의 너비 또는 높이를 나머지에 적용합니다. 위치와 다른 축의 크기는 유지되며 한 번에 실행 취소할 수 있습니다. |
| `Ctrl+Shift+L/R/T/B` | 왼쪽/오른쪽/위쪽/아래쪽 정렬 |
| `Ctrl+Shift+E/M` | 가로/세로 중앙 정렬 |
| `Ctrl+Shift+H/V` | 수평/수직 간격 분배(3개 이상 선택) |
| 미리보기 `100%/75%/50%` | 문서 크기를 유지한 채 라이브 Screen 크기를 바꿔 앵커 재배치 확인. 100%가 아니면 캔버스 드래그 생성/이동/크기 조절이 잠기며, 선택/속성 조회와 직접 속성 편집은 가능합니다. |
| `격자/스냅` | 캔버스 격자 표시와 4px 스냅을 함께 켜거나 끕니다. |
| `Delete` | 삭제 |
| 설계 탭에서 `PageUp` / `PageDown` | 선택한 위젯을 앞으로 보내거나 뒤로 보냅니다. |
| `Esc` | 배치, 이동 또는 크기 조절을 취소합니다. 취소할 작업이 없으면 부모 위젯을 선택합니다. |
| `Tab`, `Shift+Tab`, `↑` `↓` | 표시된 속성 입력란 중 편집 가능한 항목 사이를 이동합니다. `Enter`로 적용하고 `Esc`로 취소합니다. |
| 콤보 목록에서 `↑` `↓`, `Esc` | 항목을 탐색하거나 목록을 닫습니다. 설계 화면의 선택 위젯은 그대로 유지됩니다. |
| `Ctrl+Z` / `Ctrl+Y` | 실행 취소 / 다시 실행 |
| `Ctrl+S` / `Ctrl+Shift+S` | 활성 탭을 저장하거나 다른 이름으로 저장합니다. 프로젝트의 화면은 지정된 경로에 `Ctrl+S`로 저장해주세요. |
| `Ctrl+O` / `Ctrl+Shift+F` | 파일 대화상자 또는 폴더 검색 뷰를 엽니다. |
| `Ctrl+D` | 복제 |
| `Ctrl+G` | 설계 탭에서 코드 생성 |
| `Ctrl+T` | 설계 화면의 미리보기를 시작하거나 편집으로 돌아갑니다. |
| 속성 패널이나 위젯 트리 위에서 마우스 휠 | 포인터가 있는 영역을 스크롤합니다. |

- **입력 검증:** 잘못된 값(정수 범위, 색 형식, anchor 이름, 예약어 id, 중복 id, 지원하지 않는
  이벤트)은 적용되지 않고 상태 줄에 이유가 표시됩니다.
  문서는 항상 유효한 상태로 유지됩니다.
- 숨긴 위젯과 그 자식은 위젯 트리에서 선택할 수 있습니다.
  캔버스에서는 선택하거나 새 위젯의 부모로 지정할 수 없습니다.
  숨긴 위젯과 표시된 위젯을 함께 선택하면 표시된 위젯에만 테두리가 나타납니다.
  `Shift`를 놓고 드래그하면 누른 위젯만 이동합니다.
  드래그 중 선택이 바뀌면 이동이나 크기 조절을 취소합니다.
- **여러 위젯의 앵커**를 설정할 때 가장자리 버튼의 배경이 파란색이면 모두 켜진 상태입니다.
  테두리만 파란색이면 일부만 켜진 상태입니다.
  버튼을 누르면 그 가장자리만 모두 켜거나 끕니다.
  `Ctrl+Z` 한 번으로 이 변경 전체를 되돌릴 수 있습니다.
- **X11 원시 입력:** X11 빌드의 `ExHost::onX11Event(const void*)` 가상 핸들러는 `const XEvent*`를
  받아 키 누름/해제, 버튼 누름/해제, 포인터 이동·진입·이탈 등 원시 이벤트를 처리할 수 있습니다.
  `false`를 반환하면 XIM과 기본 입력 처리를 계속하고 `true`를 반환하면 그 이벤트를 소비합니다.
  이 포인터는 콜백 실행 중에만 유효합니다.
  빌더의 다중 선택은 마지막 원시 이벤트가 아닌 각 클릭의 Shift·Ctrl 상태를 따릅니다.
- **한글 입력:** 입력기(XIM, 예: ibus/fcitx의 XIM 모드)가 실행 중이면 조합된 한글이 입력됩니다.
- **테스트 모드:** 캔버스의 위젯이 실제로 동작합니다.
  이벤트가 발생하면 `[테스트] btnOk.onClick value=0 → btnOkClicked()`처럼 상태 줄에 표시됩니다.
  편집으로 돌아가면 문서 상태로 복원됩니다.
- 경로를 지정하지 않은 새 화면은 `untitled.xml`로 시작합니다.
  이름이 겹치면 `untitled2.xml`처럼 번호를 붙입니다.
  처음 저장할 때 파일 대화상자에서 이름을 정해주세요.
  코드 생성을 먼저 눌러도 이름을 정한 뒤 XML을 저장합니다.
- `edit new.xml`처럼 새 경로를 지정하면 첫 저장이나 코드 생성 때 그 경로에 XML을 만듭니다.
  그사이에 같은 이름의 파일이 생기면 덮어쓸지 확인합니다.
- 저장하지 않은 문서의 탭에 `●`가, 윈도우 제목에 `*`가 표시됩니다.
  새 문서로 전환하거나 윈도우를 닫을 때 변경을 버리려면 상태 줄의 안내를 확인해주세요.
- 설계 탭에서 XML을 저장하면 속성 순서를 정리하고 주석을 제거합니다.
  주석을 유지하려면 텍스트 탭에서 편집해주세요.

### 코드 생성

설계 탭에서 **빌드 → 코드 생성** 또는 `Ctrl+G`를 누르면 문서와 같은 디렉터리에 아래 파일이 생깁니다.
저장하지 않은 문서는 먼저 저장합니다.
이 명령은 실제 앱을 빌드하거나 실행하지 않습니다.

| 파일 | 내용 | 다시 생성하면 |
|---|---|---|
| `<이름>_ui.h/.cpp` | 위젯 멤버, `build()`, 빈 가상 핸들러 | 기존 생성 파일만 갱신 |
| `<이름>.h/.cpp` | 핸들러 override (사용자 코드) | 구현을 보존하고 새 콜백을 추가하며 생성한 선언의 `override`를 갱신 |
| `<이름>_main.cpp` | `main()`에서 `ExHost::runGui()`를 호출하고 GUI 스레드에서 `runWindow()`로 윈도우와 UI를 생성해 실행 | 없을 때만 생성 |
| `<이름>.mk` | 빌드 파일 | 없을 때만 생성 |

이전 버전에서 생성한 프로젝트는 같은 XML로 `gen`을 다시 실행해주세요.
빌더가 보존하는 `<이름>_main.cpp`와 사용자 코드에서는 `EtHost`를 `ExHost`로,
`<etbuilder.h>`를 [`<exbuilder.h>`](../libex2/exux/exbuilder.h)로 직접 바꿔주세요.
다른 툴킷 타입과 독립 함수의 접두어도 각각 `Ex`와 `ex`로 바꿔주세요.
사용자 위젯의 [선언 매크로](../libex2/exux/exbasic.h)는 `EX_DECLARE_CLASS`,
`EX_DECLARE_CLASS_BASE`, `EX_DECLARE_CONTAINER_CLASS`로 바꾼 뒤 다시 빌드해주세요.

`gen -o`는 지정한 출력 디렉터리가 없으면 하위 경로까지 만듭니다.
그 경로에 일반 파일이 있으면 오류를 출력하고 파일을 그대로 유지합니다.
기본적으로 기존 콜백 파일이 이 화면의 코드인지 확인할 수 없으면 쓰기 전에 중단합니다.
생성 표시가 없는 구버전 파일은 클래스 정의나 관련 헤더를 확인합니다.
충돌이 발생하면 `--name`으로 다른 기본 이름을 정하거나 출력 디렉터리를 바꿔주세요.
`--force`는 이 확인을 건너뛰고 사용자 코드를 덮어씁니다.
모든 파일을 임시 위치에 쓰고 닫은 뒤 원본을 교체합니다.

```sh
out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/demo.xml --main -o out/demo-ui
make -C out/demo-ui -f demo.mk
out/demo-ui/demo
```

단일 화면의 기본 사용자 클래스 이름이 `Screen`, `Window`, `Status` 등 X11과 충돌하는 이름이면
`Form`을 붙입니다.
예를 들어 `screen.xml`의 사용자 클래스는 `ScreenForm`입니다.
`--no-stub`으로 UI만 다시 생성해도 UI 클래스 이름은 `ScreenFormUi`로 유지됩니다.
이전 생성 헤더가 `ScreenUi`를 선언했다면 기존 진입점을 위해 `ScreenUi`도 제공합니다.
사용자 클래스를 생성할 때 `--class`로 X11과 충돌하는 이름을 지정하면 생성을 중단합니다.
핸들러 이름이 생성할 클래스 이름과 같아도 중단합니다.

콜백 함수 본문은 `<이름>.cpp`에 작성합니다.
빌더에서 콜백을 추가하고 다시 코드를 생성해도 작성한 코드는 유지됩니다.
매개변수에 `[[maybe_unused]]`를 붙인 핸들러도 기존 구현을 유지합니다.
주석이나 문자열에만 있는 핸들러 이름은 함수 정의로 취급하지 않습니다.
콜백 이름을 바꾸거나 연결을 해제하면 기존 함수 본문은 그대로 두고 빌더가 생성한
선언에서 `override`만 제거합니다.
같은 이름을 다시 연결하면 `override`를 복원합니다.

## 프로젝트와 대화상자

`<Project>` 안의 `<Dialog file="…">`는 별도의 화면 파일을 참조하는 모듈입니다.
[팔레트의 Dialog](#카메라-선택-예제)는 현재 `<Screen>` 안에 자식을 담고 `open()`을 호출할 때 모달로
동작합니다.

기존 `<Screen>` 파일은 형식을 바꾸지 않습니다.
[설정 예제](ui/settings-project/settings-demo.xml)처럼 별도의 XML에 시작 화면과 대화상자를 나열하고
링크를 선언합니다.

```xml
<Project startup="main" title="설정 예제">
  <Window id="main" file="main.xml"/>
  <Dialog id="settings" file="settings.xml"/>
  <Link module="main" widget="btnSettings" event="onClick" action="open" target="settings"/>
  <Link module="settings" widget="btnClose" event="onClick" action="close"/>
</Project>
```

- 프로젝트에는 시작 `Window` 하나와 `Dialog` 하나 이상을 둡니다.
  모듈 `file`은 프로젝트 XML 기준 상대 경로이며, 각 화면의 리소스는 그 `<Screen>` 파일 기준으로
  찾습니다.
  모듈끼리 같은 리소스 ID를 사용해도 서로 덮어쓰지 않습니다.
- `open`은 시작 화면에서 대화상자를 열고, `close`는 현재 대화상자를 닫습니다.
  링크의 위젯은 명시적인 `id`와 `onClick` 지원이 필요합니다.
  한 위젯의 `onClick`에는 프로젝트 링크와 C++ 핸들러를 동시에 지정하지 않습니다.
- 왼쪽 **설정** 뷰나 **프로젝트** 메뉴에서 편집할 모듈을 선택합니다.
  **설정**에서 제목과 화면 크기를 바꿨다면 모듈을 전환하기 전에 `Ctrl+S`로 저장해주세요.
  위젯을 선택하고 **콜백 → 프로젝트 링크**에서 열기 또는 닫기를 지정합니다.
  `Ctrl+S`는 현재 화면과 링크를 저장합니다.
  편집기는 링크 변경과 화면의 실행 취소 기록을 따로 관리합니다.
  실행 취소나 다시 실행으로 연결된 위젯이 사라질 때는 먼저 링크를 해제해주세요.
- `Ctrl+T`는 현재 편집 중인 모듈과 관계없이 시작 화면부터 테스트합니다.
  설정 버튼으로 대화상자를 열고, 닫기 버튼이나 `Esc`로 닫을 수 있습니다.
  대화상자는 한 번에 하나만 표시되며 열린 동안 시작 화면에 포인터 입력을 보내지 않습니다.

```sh
proj=extkbldr/ui/settings-project/settings-demo.xml
out/dbg/extkbldr_x11_x64_a.bin check "$proj"
out/dbg/extkbldr_x11_x64_a.bin edit "$proj"
```

`gen`을 실행할 때마다 프로젝트와 화면 XML을 담은 `<이름>_project.h/.cpp`를 새로 만듭니다.
생성한 `load()`는 [ExPath::join()](../libex2/excu/explat.h)으로 리소스 디렉터리와
프로젝트 파일명을 결합합니다.
기존 프로젝트의 로더를 갱신하려면 같은 프로젝트 XML로 `gen`을 다시 실행해주세요.
`--name`을 생략하면 확장자를 뺀 프로젝트 파일명의 한글, 이름 안의 공백과 마침표를 유지합니다.
출력 이름으로 쓸 수 없는 파일명은 원래 이름을 구별할 수 있게 변환합니다.
프로젝트의 `--name`에는 영문자, 숫자, 밑줄과 하이픈을 쓸 수 있습니다.
한글이 포함된 출력 이름은 UTF-8 바이트를 16진수로 바꿔 C++ 클래스 이름을 구분합니다.
클래스 이름을 직접 정하려면 `--class`를 사용해주세요.
`--main`은 사용자용 `<이름>_main.cpp`와 Linux 빌드용 `<이름>.mk`를 생성합니다.
기본적으로 원본 프로젝트 XML의 경로를 확인한 뒤 같은 프로젝트의 기존 `<이름>_main.cpp`와
`<이름>.mk`를 유지합니다.
가능하면 출력 폴더에서 프로젝트까지의 상대 경로를 기록하므로 두 폴더를 함께 옮겨도 됩니다.
`--force`는 기존 파일이 어느 프로젝트에 속하는지 확인하지 않고 두 파일도 덮어씁니다.
생성 파일이나 Linux 빌드의 실행 파일·중간 파일이 입력 XML과 겹치면 `--force`를 지정해도
생성 전에 중단합니다.
예를 들어 `main.xml.xml` 프로젝트가 `main.xml` 모듈을 사용하면 실행 파일 이름도 `main.xml`이
되므로 `-o`로 별도 출력 폴더를 지정해주세요.
실행 파일 경로에 다른 프로젝트 XML이나 사용자 소스가 있어도 생성을 중단합니다.
생성 앱을 실행할 때 XML 파일은 필요 없지만 글꼴·이미지 파일은 필요합니다.
파일을 옮길 때는 상대 경로 구조를 유지하고 실행 인자로 새 프로젝트 기준 디렉터리를 넘깁니다.
리소스 경로가 `..`을 사용하면 그 경로가 지나가는 모듈 디렉터리도 남겨 둡니다.
절대 경로로 등록한 리소스는 이 인자로 변경되지 않습니다.
일반 C++ 콜백은 생성된 `main`의 `onModule`에서 `doc.bind()`로 연결할 수 있습니다.
단일 `<Screen>`의 출력 파일은 [코드 생성](#코드-생성)에서 확인할 수 있습니다.

### 빌드 및 실행 (Linux X11)

프로젝트를 열고 **빌드 → 빌드 및 실행**을 선택하면 빌더가 변경 사항을 저장합니다.
이어서 프로젝트를 검증하고 코드를 생성한 뒤 `make`로 빌드해 별도 윈도우에서 실행합니다.
빌드와 실행 중에도 빌더는 응답합니다.
실패한 단계는 상태 줄에 표시하며, 컴파일러와 앱의 출력은 터미널에 안내되는 로그 파일에서 확인할 수
있습니다.
이전 실행 파일이 있어도 새 컴파일에 실패하면 실행하지 않습니다.

명령줄에서는 [빌드](#빌드)에서 X11용 라이브러리와 편집기를 빌드한 뒤 아래처럼 실행합니다.

```sh
proj=extkbldr/ui/settings-project/settings-demo.xml
out/dbg/extkbldr_x11_x64_a.bin build-run "$proj" -o out/settings-demo
# 디스플레이가 없는 환경에서 컴파일까지만 검증
out/dbg/extkbldr_x11_x64_a.bin build-run "$proj" -o out/settings-demo --build-only
```

`-o`를 생략하면 프로젝트 XML이 있는 디렉터리 아래 `build/<이름>/`을 사용합니다.
`<이름>_project.h/.cpp`는 갱신하지만 `<이름>_main.cpp`와 `<이름>.mk`는 있으면 그대로 둡니다.
로그는 실행마다 출력 디렉터리의 `build-run.log.*`에 남습니다.

`gen --main`으로 생성한 디렉터리는 `-o`로 재사용할 수 있습니다.
`gen`에서 `--name` 또는 `--class`를 지정했다면 `build-run`에도 동일하게 전달해주세요.
`build-run`은 상위 Make의 `MAKEFLAGS` 등 제어 설정을 이어받지 않고 별도로 빌드합니다.
따라서 상위 Make의 모의 실행 옵션이 컴파일을 건너뛰게 하지 않습니다.

앱의 작업 디렉터리는 출력 디렉터리이고, 기본 리소스 경로는 원래 프로젝트 기준을 유지합니다.
빌드와 앱 실행은 비대화형이며 표준 입력은 즉시 EOF를 반환합니다.
터미널 입력이 필요한 앱은 `--build-only`로 컴파일한 뒤 실행 파일을 터미널에서 직접 실행해주세요.
명령줄의 `build-run`은 앱이 끝날 때까지 기다려 종료 코드를 반환합니다.
실행 중 빌더를 닫거나 명령을 중단하면 그 작업도 종료합니다.

이 기능은 Linux X11의 `<Project>` 전용입니다.
단일 `<Screen>`의 코드 생성과 프로젝트의 빌더 내 **테스트 모드**(`Ctrl+T`)는 기존 방식으로 사용할 수
있습니다.

## 명령

표의 `extkbldr`는 X11 x86-64 기본 빌드에서 `out/dbg/extkbldr_x11_x64_a.bin`을 가리킵니다.

| 명령 | 설명 |
|---|---|
| `extkbldr [edit] [파일] [--text] [--view 뷰]` | `--text`는 XML 원문을 엽니다. `--view`는 [왼쪽 뷰](#윈도우-구성)를 고릅니다. `--snapshot out.png`로 편집기 화면을 PNG로 저장합니다. 설계 탭에서는 `--select id`, `--tab props\|callbacks\|resources`, `--arm Widget`으로 선택 상태를 지정합니다. |
| `extkbldr check <파일>` | 화면 또는 프로젝트와 링크를 검증하고 진단을 표준 오류에 씁니다. 오류가 있으면 종료 코드 `1`을 반환합니다. `<Project>`를 불러오거나 링크를 검증하는 데 실패하면 표준 출력에 요약을 쓰지 않습니다. |
| `extkbldr preview <파일> [--outline]` | 미리보기 윈도우를 엽니다. 단일 화면은 저장하면 자동으로 다시 로드됩니다(X11). 프로젝트는 시작 화면과 대화상자 링크를 실행하며 자동 다시 로드는 하지 않습니다. |
| `extkbldr render <파일> -o out.png [--outline]` | 디스플레이 없이 PNG로 렌더링합니다. 프로젝트는 시작 화면을 렌더링합니다. |
| `extkbldr gen <파일> [-o dir] [--name base] [--class Name] [--no-stub] [--main] [--force]` | C++ 코드를 생성합니다. `--main`을 지정하면 실행 진입점도 만듭니다. 단일 화면에서는 기존 사용자 구현을 유지하고 핸들러 선언을 갱신하며 새 함수를 추가합니다(`updated`). |
| `extkbldr build-run <project.xml> [-o dir] [--name base] [--class Name] [--build-only]` | Linux X11 프로젝트를 검증·생성·컴파일·실행합니다. `--build-only`는 앱을 실행하지 않습니다. |
| `extkbldr classes [--md]` | 위젯과 속성 목록을 출력합니다. [WIDGETS.md](WIDGETS.md)는 이 출력으로 만든 파일입니다. |

`render`에 `--main`처럼 다른 명령의 옵션을 지정하면 오류가 발생합니다.
옵션 값은 비워 두거나 `-`로 시작할 수 없습니다.
`-`로 시작하는 파일명은 `-o ./-out.png`처럼 경로를 지정해주세요.

기존 파일이나 새 `.xml` 경로에서는 `edit`를 생략할 수 있습니다.
새 `.XML` 경로는 `extkbldr edit fresh.XML`처럼 `edit`를 명시해주세요.

`edit --text`는 빈 텍스트 탭으로 시작합니다.
파일 경로를 지정하면 그 파일을 읽습니다.
텍스트 파일에서는 `--view files`와 `--view search`를 사용할 수 있습니다.
`--arm`과 `--view`를 함께 쓸 때는 `--view widgets`를 지정해주세요.

`--set id.prop=value` 옵션은 preview와 render에서 쓸 수 있고, 여러 번 지정할 수 있습니다.
코드를 실행하지 않고 특정 상태를 확인할 때 씁니다.
예: `--set btnStop.enabled=true --set chkBt.checked=true`

단일 화면 `preview` 조작:

| 입력 | 동작 |
|---|---|
| `Esc` | 편집 중인 값이나 열린 콤보 목록을 취소합니다. 취소할 내용이 없으면 종료합니다. |
| `o` | 위젯 경계선 표시 전환 |
| `r` | 강제로 다시 로드 |
| 마우스 오른쪽 클릭 | 포인터 아래 위젯의 프로퍼티와 핸들러를 출력 |

입력란에 포커스가 있으면 `o`와 `r`은 문자로 입력됩니다.
이벤트가 발생하면 `[event] btnApply.onClick value=0 -> applyClicked`처럼 로그가 출력됩니다.

프로젝트 `preview`에서는 위젯을 직접 눌러 대화상자 링크를 실행합니다.
`Esc`는 입력 취소, 대화상자 닫기, 미리보기 종료 순으로 한 단계씩 처리합니다.

## 문서 형식

```xml
<Screen id="mainScreen" w="800" h="480" bg="#1E1F24">
  <Resources>
    <Font id="body" file="font/NanumGothic.ttf" default="true"/>
    <Image id="logo" file="img/logo.png"/>
  </Resources>
  <Panel id="header" x="0" y="0" w="800" h="56" anchor="left,right,top" bg="#2B2D35">
    <Label id="title" x="20" y="0" w="460" h="56" text="제목" fontSize="22"/>
  </Panel>
  <Button id="btnApply" x="620" y="400" w="160" h="48" anchor="right,bottom" text="적용" onClick="applyClicked"/>
</Screen>
```

- **루트 요소:** 반드시 `<Screen w h>`이어야 합니다.
- **좌표와 앵커:** `x y w h`는 부모 기준 좌표입니다.
  `anchor`는 부모의 가장자리(`left`, `right`, `top`, `bottom`)에 위젯을 고정합니다.
  기본값 `left,top`은 기존 절대 배치와 같습니다.
  같은 축의 양쪽 가장자리를 지정하면 그 축으로 늘어나고, `right` 또는 `bottom`만 지정하면 끝
  간격을 유지하며 이동합니다.
  `anchor="none"`과 `anchor=""`는 가장자리를 고정하지 않습니다.
  속성 탭에서 모든 앵커를 끄면 `none`이 저장되고, ×를 누르면 속성을 지워 기본값으로 돌아갑니다.
  크기 조절을 지원하는 `ExHost` 윈도우에서는 윈도우 크기가 바뀔 때 루트 `Screen`이 호스트 캔버스
  크기를 따릅니다.
- **리소스:** `<Resources>`는 `<Screen>` 바로 아래에만 둘 수 있습니다.
  파일 경로는 문서 위치를 기준으로 합니다.
  다른 폴더에 저장하면 설계 화면과 미리보기에서 새 폴더를 기준으로 상대 경로를 해석합니다.
  속성 탭의 콤보 상자에서는 리소스 ID의 `|`와 `&`를 각각 `&#124;`와 `&amp;`로 표시합니다.
  선택한 리소스의 ID는 원래 값으로 저장합니다.
  - 사용할 수 있는 글꼴이 없으면 `EX_FONT` 환경 변수, `<문서>/font/NanumGothic.ttf`, 시스템 글꼴
    순으로 찾습니다.
    생성 코드도 같은 순서로 검색합니다.
- **색:** `#RGB`, `#RRGGBB`, `#RRGGBBAA` 형식이나 이름(`white`, `transparent` 등)을 씁니다.
- **위젯 id:** C++ 식별자여야 합니다(예약어 불가).
  생성 코드에서 멤버 이름이 됩니다.
  id가 없는 위젯은 `label1` 같은 지역 변수가 됩니다.
- **이벤트:** `onClick`, `onChange`, `onPress`, `onRelease` 속성으로 핸들러 이름(C++ 식별자)을
  지정합니다.
  위젯마다 지원하는 이벤트는 [WIDGETS.md](WIDGETS.md)에 있습니다.
- `ListBox`, `ListView`, `ComboBox`, `TabBar`의 `items`는 `items="자동|수동|예약"`처럼 세로줄로
  구분합니다.

## 표준 위젯

| 분류 | 위젯 |
|---|---|
| 문서 루트 | Screen (`+ Screen`으로 새 문서 생성) |
| 컨테이너 | Panel, Group, Dialog |
| 표시 | Label, Image, ProgressBar, Gauge, Surface |
| 버튼/선택 | Button, CheckBox, RadioButton, Switch, TabBar |
| 값 입력 | TextField, TextEditor, Slider, SpinBox |
| 목록 | ListBox, ListView, ComboBox |

[등록된 21종](WIDGETS.md) 중 `Screen`은 문서마다 하나씩 있는 루트입니다.
[팔레트](src/editwin.cpp)에는 나머지 20종을 배치 도구로 표시합니다.
예를 들어 `edit --arm ListView`를 사용하면 리스트뷰가 있는 페이지를 열어 바로 배치할 수 있습니다.
`--arm Screen`은 오류로 처리합니다.
새 화면은 `+ Screen`으로 만들어주세요.
[팔레트 회귀 테스트](test/editor_main.cpp)는 윈도우를 줄인 뒤에도 모든 배치 도구를 선택할 수 있는지
확인합니다.

[갤러리](ui/widgets.xml)에서 미리보기 크기를 바꾸면 상단 `Panel`의 너비가 바뀝니다.
탭을 담은 `Group`은 오른쪽 여백을 유지합니다.
[클래스 계층도](../docs/refdoc/ko/api/ClassHierarchy.md#libexux)에서 XML 태그별 생성 클래스와 C++
위젯의 관계를 확인할 수 있습니다.

위젯의 속성이나 이벤트를 수정한 뒤에는 편집기를 다시 빌드하고 레퍼런스를 갱신합니다.

```sh
make -j4 extkbldr
out/dbg/extkbldr_x11_x64_a.bin classes --md > extkbldr/WIDGETS.md
```

- **RadioButton:** 부모가 같고 `group`이 같은 버튼끼리 하나만 선택됩니다.
  `onChange`는 새로 선택된 버튼에서 값 1로 발생합니다.
- **SpinBox:** -/+ 버튼을 누르고 있으면 반복해서 증감합니다.
  값은 `min`~`max`로 제한됩니다.
- **ListBox:** 드래그하면 스크롤하고, 탭하면 선택합니다.
  `onClick`은 탭할 때마다, `onChange`는 선택이 바뀔 때만 발생합니다.
- **ComboBox:** 탭하면 화면 최상위에 드롭다운 목록이 열립니다.
  아래 공간이 부족하면 위로 열립니다.
  목록 밖을 탭하면 선택 없이 닫힙니다.
- **Gauge:** 270° 원호 게이지입니다(읽기 전용).
  `fg`로 원호 색을 지정합니다.

### 카메라 선택 예제

[갤러리](ui/widgets.xml)를 열고 `Ctrl+T`로 테스트 모드에 들어가면 됩니다.
아래쪽 리스트뷰에서 `Camera 03`을 선택하면 `selectionChanged`에 전달할 값이 2로 표시됩니다.
테스트 모드는 이벤트와 핸들러 이름을 보여 줍니다.
앱에서 프레임을 전달하고 모달 대화상자를 열도록 연결해주세요.

`viewFiles`에서 `font`, `fontSize`, `fg`를 바꾸면 지정한 속성만 행의 글자에 적용합니다.
속성을 지우면 기본 글꼴, 14px 크기, 흰색으로 돌아갑니다.
스크롤 버튼과 트랙은 그대로 유지합니다.

| 위젯과 ID | XML 속성 및 동작 | 앱에서 사용할 API |
| --- | --- | --- |
| `ListView viewFiles` | `items`에 세로줄로 구분한 카메라 9개가 있습니다. `selected="1"`은 두 번째 항목이고 `-1`은 선택 해제입니다. 사용자가 선택을 바꾸면 `onChange`가 0부터 시작하는 인덱스를 전달합니다. | [ExXmlListView](../libex2/exux/exxmllistview.h)의 `getSelected()`로 선택 인덱스를 읽고 `view()`로 내부 [ExListView](../libex2/exux/exlistview.h)에 접근합니다. |
| `Surface previewSurface` | 첫 프레임을 표시할 때까지 `placeholder`의 문구 **프레임 대기 중**이 보입니다. | GUI에서 [ExXmlSurface](../libex2/exux/exxmlsurface.h)의 `producer()`로 핸들을 얻어주세요. 작업자는 핸들 사본의 `publish()`로 ARGB32 이미지를 채우고 GUI는 `present()`로 최신 완성본을 채택합니다. [프레임 전달 예제](../docs/refdoc/ko/api/ExSurface.md#examples)를 참고하면 됩니다. |
| `TextEditor txtNotes` | `wrap="true"`로 긴 줄을 자동으로 나눕니다. 편집할 때마다 `notesChanged`를 호출합니다. | [ExTextEditor::text()](../docs/refdoc/ko/api/ExTextEditor.md#setdocument)로 문서 내용을 읽습니다. |
| `Dialog sampleDialog` | `title`은 **카메라 설정**입니다. 화면 안에 자식 위젯과 함께 표시됩니다. `btnApply`의 `onClick`에는 `applyClicked`가 지정되어 있습니다. | [ExXmlDialog](../libex2/exux/exxmldialog.h)의 `open()`으로 모달 세션을 시작해주세요. `accept()`는 1, `reject()`는 0을 `onChange`의 `dialogFinished`에 전달합니다. |

`ExDoc::load("extkbldr/ui/widgets.xml", parent)`가 성공하면 GUI 스레드에서 아래 코드를
한 번 실행해주세요.
왼쪽 열의 **확인**을 누르면 숨겨 둔 대화상자가 열리고 `btnApply`로 포커스가 이동합니다.
**적용**을 누르면 선택한 카메라 이름이 첫 프레임을 기다리는 영역에 나타납니다.
문서를 언로드할 때까지 연결한 위젯을 유지해주세요.

```cpp
#include <exbuilder.h>

bool connectGallery(ExDoc& doc) {
    auto* list = doc.get<ExXmlListView>("viewFiles");
    auto* preview = doc.get<ExXmlSurface>("previewSurface");
    auto* dialog = doc.get<ExXmlDialog>("sampleDialog");
    auto* apply = doc.get<ExXmlButton>("btnApply");
    if (!list || !preview || !dialog || !apply) return false;

    dialog->setVisible(false);
    const int show = doc.bind("okClicked", [dialog, apply](ExBasic&, int32) {
        dialog->open(apply);
    });
    const int accept = doc.bind("applyClicked", [dialog](ExBasic&, int32) {
        dialog->accept();
    });
    const int done = doc.bind("dialogFinished", [list, preview](ExBasic&, int32 accepted) {
        if (!accepted) return;
        const char* name = list->view().getItemText(list->getSelected());
        if (name) preview->setPlaceholder(name);
    });
    return show == 1 && accept == 1 && done == 1;
}
```

## 입력과 포커스

편집기의 테스트 모드, 미리보기와 생성 앱은 같은 위젯을 사용합니다.
앱에서 `ExHost::onKey`에 연결한 수신자가 `consumed`를 설정하면 그 키의 처리가 끝납니다.
그 밖의 키는 `ExFocusScope`가 포커스를 가진 위젯부터 부모 방향으로 전달합니다.

| 조작 | 동작 |
|---|---|
| `Tab`, `Shift+Tab` | 표시 중이고 입력 가능한 위젯 사이를 순환합니다. 대화상자가 열리면 그 안에서만 이동합니다. |
| `Enter`, `Space` | 포커스를 받은 버튼이나 선택 위젯을 실행합니다. |
| 방향키, `Home`, `End` | 슬라이더, 스핀박스, 탭과 목록의 값을 바꿉니다. 목록에서는 `PageUp`과 `PageDown`도 지원합니다. |
| 콤보 목록에서 `Enter`, `Esc` | 선택을 확정하거나 취소합니다. |
| 대화상자에서 `Esc` | 위젯이 먼저 처리하지 않은 경우 대화상자를 닫고 이전 포커스를 복원합니다. |

[ExTextField](../libex2/exux/extextfield.h)는 기본적으로 한 줄을 편집합니다.
여러 줄을 편집하려면 `<TextField multiline="true">`로 지정합니다.
안내 문구는 `<Label wrap="true">`로 지정하면 너비에 맞춰 줄을 바꿉니다.

```xml
<TextField id="txtName" x="20" y="60" w="208" h="36" placeholder="이름 입력" onChange="nameChanged"/>
```

한 줄 입력란에서는 `Enter`를 누르거나 포커스를 옮기면 변경된 텍스트를 확정합니다.
여러 줄 입력란에서는 `Enter`로 줄을 바꾸고 포커스를 옮기면 확정합니다.
`Esc`는 마지막 확정값을 복원합니다.
C++에서 `onCommit`이 `false`를 반환하면 변경을 거부합니다.
확정 후 `onChange`의 정수 인자는 0이며 문자열은 `txtName->getText()`로 읽습니다.

## 생성 코드 사용

빌더와 런타임 라이브러리에는 [MPL-2.0](../../LICENSE)을 적용합니다.
새로 생성하는 C++ 파일과 Makefile에는 ExTk 템플릿의 [MIT 고지](../../LICENSE-MIT)를 넣습니다.
사용자가 작성한 코드와 XML, 리소스의 이용 조건은 그대로 유지됩니다.
기존 사용자 파일을 다시 사용할 때는 고지를 자동으로 추가하지 않습니다.

단일 화면을 기존 앱에 넣으려면 `--main`을 생략합니다.

```sh
out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/demo.xml -o out/demo-code
```

| 파일 | 내용 | 재생성 시 |
|---|---|---|
| `demo_ui.h/.cpp` | `class DemoUi`: 위젯 멤버, `build()`, 빈 가상 핸들러 | 기존 생성 파일만 갱신하므로 직접 수정하지 않습니다. |
| `demo.h/.cpp` | `class Demo : public DemoUi`의 핸들러 구현 | 기존 구현을 유지하고 핸들러 선언과 새 함수를 갱신 |

기존 프로젝트를 옮길 때는 `demo.h`와 `demo.cpp`의 이벤트 핸들러 선언과 정의에서
첫 번째 인자 타입을 `ExBasic&`로 맞춥니다.
이미지의 `src`와 `fit`을 다루는 코드에서는 `doc.get<ExLabel>("preview")`처럼 위젯을 조회합니다.
사용자 코드에서는 위젯 이벤트를 `ExEvent::Click`처럼 표기합니다.
XML의 `onClick` 등 이벤트 속성은 그대로 두고 `gen`을 다시 실행합니다.
기반 클래스의 헤더를 직접 포함한 곳은 `<exbasic.h>`로 바꿉니다.

`libex2/exux/`의 헤더와 생성 헤더는 `__파일명_h__` 형식의 인클루드 가드를 씁니다.
`demo_ui.h`는 `__demo_ui_h__`, `demo.h`는 `__demo_h__`를 사용합니다.
프로젝트의 `settings-demo_project.h`처럼 파일명에 하이픈이 있으면 가드에서 밑줄로 바꿉니다.

`Demo` 객체는 화면을 사용하는 동안 유지합니다.
`resDir`에는 XML 문서가 있던 디렉터리를 전달합니다.
생성한 `build()`는 선언한 리소스를 읽지 못하면 위젯을 유지하고 `false`를 반환합니다.
위젯을 만들거나 ID를 설정하지 못하면 생성 중인 트리를 파괴하고 위젯 멤버를 `nullptr`로
초기화한 뒤 `false`를 반환합니다.

```cpp
#include "demo.h"

bool setupDemo(Demo& ui, ExWidget* parent, const std::string& resDir) {
    if (!ui.build(parent, resDir)) return false;
    ui.sldBright->setValue(50);
    return true;
}

// demo.cpp에 생성된 핸들러 본문을 작성합니다.
void Demo::applyClicked(ExBasic&, int32) {
    prgDownload->setValue(0);
}
```

`--main`을 지정하면 Linux용 진입점과 Makefile도 생성됩니다.
빌더는 실행 파일의 상위 디렉터리에서 `libex2/exux/exbuilder.h`와 `libex2/extk/extk2.h`가
함께 있는 소스 트리를 찾습니다.
외부 `OUTDIR`에서는 컴파일할 때 지정한 소스 트리를 사용합니다.
생성된 Makefile을 다른 위치에서 사용할 때는 `EXTK`에 `extk-1.2/`의 절대 경로를 지정해주세요.
`CONF`, `MACH`, `RELEASE_BUILD`로 빌드 구성을 선택합니다.
표준 빌드의 라이브러리 경로는 디버그가 `$(EXTK)/out/dbg/`, 릴리스가 `$(EXTK)/out/rel/`입니다.
별도 경로의 라이브러리를 쓸 때는 `OUTDIR`에 그 디렉터리를 지정해주세요.
생성 앱의 실행 파일은 예제의 `out/demo-ui/`처럼 생성된 Makefile을 실행한 디렉터리에 만들어집니다.

새 Makefile은 `.<이름>.build/`에 오브젝트와 의존성 파일, 빌드 설정과 실행 파일의
`cksum` 결과를 저장합니다.
실행 파일 경로에 빌드 기록과 다른 파일이 있으면 빌드와 `clean`을 중단합니다.
실행 파일을 직접 수정했다면 다른 경로로 옮긴 뒤 다시 빌드해주세요.

같은 디렉터리에서 X11과 fb0을 전환하면 실행 파일 이름은 유지하고 다시 빌드합니다.
`.cpp.o.d` 파일은 소스별로 직접 또는 간접 참조한 헤더를 기록합니다.
헤더가 바뀌면 참조한 소스만 다시 컴파일하고, 링크 옵션만 바뀌면 다시 링크합니다.
설정과 입력 파일이 그대로이면 `make -q -f demo.mk`는 종료 코드 `0`을 반환합니다.

생성한 Makefile은 `EXTK_LIB`에 `$(OUTDIR)/libexux$(SUFFIX).a`를,
`EX2_LIB`에 `$(OUTDIR)/libex2$(SUFFIX).a`를 지정합니다.
GNU Make 4.2 이상에서는 정적 라이브러리 옆의 `.a.abi` 파일을 읽습니다.
두 파일의 화면 구성, 아키텍처, 디버그·릴리스, PPOLL과 RTTI 설정을 비교합니다.
앱에서 PPOLL과 RTTI를 지정하지 않으면 라이브러리 설정을 따릅니다.
설정이 충돌하거나 설정 파일이 한쪽에만 있으면 빌드를 중단합니다.
이전 버전처럼 두 파일이 모두 없으면 직접 라이브러리와 같은 조건을 지정해주세요.

기존 `.mk`에는 사용자 설정이 있을 수 있어 빌더가 그대로 둡니다.
새 규칙을 쓰려면 다른 디렉터리에 `gen --main`으로 생성한 파일과 비교해 병합해주세요.

Linux에서 생성한 C++17 코드를 `extk-1.2/`에서 직접 컴파일할 때는
`-Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux`를 지정합니다.
X11 빌드에는 `-DCONF_X11`을 추가합니다.
[생성한 Makefile](src/projectgen.cpp)에 맞춰 같은 구성의 `libexux`, `libex2` 정적
라이브러리와 시스템 라이브러리를 순서대로 링크합니다.
실제 예시는 [test/gen_main.cpp](test/gen_main.cpp)에 있습니다.
런타임 로드와 위젯 입력 처리 예시는 [test/widgets_main.cpp](test/widgets_main.cpp)에 있습니다.

## 런타임 로드 (코드 생성 없이)

`ExDoc`의 소멸자가 위젯 트리를 해제하므로 문서 객체를 화면과 함께 유지합니다.
`unload()`는 부모가 윈도우에서 분리된 뒤에도 트리를 파괴합니다.
`buildIsolated()`는 윈도우에 연결된 부모가 필요합니다.
`load()`와 `build()`는 분리된 부모도 허용하며 화면을 완성한 뒤 공유 리소스를 교체합니다.

모델이나 부모가 유효하지 않거나 위젯 생성에 실패하면 이전 화면을 유지합니다.
`report()`는 마지막으로 시도한 문서 경로와 진단을 표시합니다.
교체 도중 콜백이 같은 문서에 다시 빌드나 해제를 요청하면 나중 요청이 우선합니다.
이때 중단된 빌드는 `false`를 반환합니다.

`find()`와 `get<T>()`는 자동으로 붙인 ID와 실행 중 추가한 자식도 찾습니다.
빈 ID와 트리에서 분리되거나 파괴된 자식은 제외합니다.
XML을 읽을 때와 실행 중에 ID를 바꿀 때 같은 화면 안의 중복 ID를 거부합니다.
분리된 위젯을 다시 연결해서 같은 ID가 생기면 루트부터 자식 순서대로 깊이 우선 탐색해
처음 만난 위젯을 선택합니다.
`ExBasic::setId()`가 실패하면 이름과 ID를 유지하고 `false`를 반환합니다.
연속으로 `--set`을 적용할 때는 앞에서 바꾼 ID를 다음 인자에 사용합니다.

XML 로더와 생성한 C++ 코드는 일반 속성을 모두 설정한 뒤 처음으로 배치합니다.
[선택 행 예제](test/selection.xml)의 `ListBox`는 `selected`와 `fontSize` 순서에 관계없이
`seven`을 표시합니다.
기존 생성 화면에는 `gen`을 다시 실행해 변경된 초기화 순서를 적용해주세요.

```cpp
#include <exbuilder.h>

bool loadDemo(ExDoc& doc, ExWidget* parent) {
    if (!doc.load("extkbldr/ui/demo.xml", parent)) return false;
    auto* slider = doc.get<ExSlider>("sldBright");
    auto* progress = doc.get<ExProgressBar>("prgDownload");
    if (!slider || !progress) return false;
    slider->setValue(50);
    return doc.bind("applyClicked", [progress](ExBasic&, int32) {
        progress->setValue(0);
    }) > 0;
}
```

## 위젯 추가

1. `<exux2.h>`를 포함하고 [ExBasic](../libex2/exux/exbasic.h)을 상속한 클래스에
   `EX_DECLARE_CLASS(MyWidget)`를 선언합니다.
2. `paint()`에서는 위젯 상태를 읽고 지정된 영역에만 그립니다.
   위젯 조작은 `onInput()`이나 타이머에서 합니다.
3. `ExProp` 테이블을 만듭니다.
   [exbasic.cpp](../libex2/exux/exbasic.cpp)의 `EX_P_*` 매크로를 참고하면 됩니다.
4. `const ExClass MyWidget::klass`를 정의합니다.
   `MyWidget::create()`를 구현하고 `create` 필드에 생성 함수를 등록합니다.
   생성 코드에서 다른 이름의 함수를 호출해야 하면 `cppFactory`에 그 이름을 지정합니다.
   기본값은 `"create"`입니다.
5. `main()`에서 `ExRegistry::add(&MyWidget::klass)`를 호출합니다.

이렇게 하면 check, preview, render, gen, classes가 새 위젯을 자동으로 인식합니다.

## 현재 제약

- **레이아웃:** 절대 좌표와 고정 오프셋 앵커를 지원합니다.
  자동 Row/Column/Grid/Flex 배치는 아직 없습니다.
  Group은 자식 위젯을 담는 컨테이너이며 자식 위젯을 자동으로 배치하지 않습니다.
- **스타일:** 위젯별 색과 테마(`ExTheme`)만 있습니다.
  스타일 클래스나 상태별 스타일은 없습니다.
- **enabled 상속:** 컨테이너에 `enabled="false"`를 주면 자식 위젯의 입력은 막히지만, 자식은 흐리게
  표시되지 않습니다.
- **GUI 빌더:** X11에서 같은 부모의 위젯끼리 다중 선택할 수 있습니다.
  콜백은 단일 선택으로 편집합니다.
  리소스 파일 경로는 선택한 파일 경로 그대로 저장되며 기존 리소스의 경로 교체 UI는 아직 없습니다.
- **프로젝트**에 모듈을 추가하거나 삭제하고 시작 모듈을 지정하려면 프로젝트 XML을 편집해주세요.
  네이티브 다중 윈도우와 생성 앱의 Menu 모듈은 아직 없습니다.
  빌드 및 실행은 호스트 Linux X11만 지원하며 교차 빌드와 디버거는 통합하지 않습니다.
- **생성된 앱:** 이 저장소에서 검증한 윈도우 백엔드는 Linux X11입니다.
  프레임버퍼 대상에서는 `main()`을 직접 작성해야 합니다.
- **Image 위젯:** `radius`를 지정해도 이미지 자체는 둥근 모서리로 잘리지 않습니다.
