# extkbldr: extk UI 빌더

위젯 팔레트에서 GUI 요소를 골라 화면에 배치하고, 속성을 편집하고, 콜백을 연결한 뒤
C++ 코드를 생성하는 GUI 앱 빌더입니다. 같은 문서(XML)를 명령줄에서 검증하고 렌더링하고 코드로 만들 수도 있습니다.
프로젝트는 시작 화면과 창 내부 대화상자를 함께 편집할 수 있으며, Linux X11에서는 생성 앱을 빌드해 별도 창으로 실행할 수 있습니다. 위젯과 프로퍼티 리플렉션은 [libextk](../libextk/README.md)에 있습니다.

![extkbldr GUI 빌더](doc/editor.png)

```
extkbldr [ui.xml] ──▶ GUI 빌더: 팔레트 → 배치 → 속성/콜백 편집 → 저장 → 코드 생성
ui/demo.xml ──check──▶ 오류/경고 (파일:줄)
            ──preview─▶ X11 창, 저장하면 자동 재로드
            ──render──▶ PNG (헤드리스, CI용)
            ──gen─────▶ demo_ui.h/.cpp (생성) + demo.h/.cpp (사용자 코드)
project.xml ──build-run──▶ 검증 → 코드 생성 → 컴파일 → 별도 창 실행 (Linux X11)
앱 실행 중 ──EtDoc::load()──▶ 재컴파일 없이 XML을 직접 로드
```

## 빌드

```sh
cd extk-1.2
make CONF_X11=y -j"$(nproc)"          # 호스트 X11
make -C extkbldr CONF_X11=y test       # 디스플레이 없이 회귀 테스트
# 프레임버퍼 구성은 GUI 창 대신 check, render, gen, edit --snapshot 사용
make CONF_X11=n -j"$(nproc)"
make -C extkbldr CONF_X11=n test
```

x86-64에서 X11 산출물은 `out/extkbldr_x11_x64.bin`, `out/libextk_x11_x64.a`이며, 프레임버퍼 구성은 이름에 `_fb0_x64`가 붙습니다. X11 빌드의 `test`는 `build-run --build-only`와 재생성 시 사용자 코드 보존, 컴파일 실패 시 실행 중단도 검사합니다.

X11 세션에서 `make -C extkbldr CONF_X11=y test-x11`을 실행하면 실제 창과 캔버스가 함께 크기를 바꾸고, 연속으로 들어온 포인터 이벤트마다 Shift·Ctrl 상태가 따로 전달되는지 확인합니다. `DISPLAY`가 설정되어 있어야 하며 창 관리자가 테스트의 크기 변경 요청을 허용해야 합니다.

### Windows (Visual Studio)

`build-vs2026/extk-1.2-vs2026.sln`을 열고 `extkbldr` 프로젝트를 빌드합니다(x64 Debug/Release).
`libextk`(정적 라이브러리)와 `extkbldr`(콘솔 앱) 프로젝트가 솔루션에 들어 있고, libex2·cairo 등 기존 라이브러리 프로젝트에 의존합니다.

```bat
build-vs2026\extkbldr\x64\Debug\extkbldr.exe extkbldr\ui\demo.xml
```

- 같은 소스를 조건 컴파일합니다. 플랫폼별 파일은 아래 표와 같고, 해당하지 않는 플랫폼에서는 빈 파일로 컴파일되므로 Makefile과 프로젝트 모두 전체 파일을 그대로 나열합니다.
- 컴파일 옵션: `/utf-8`(소스의 한글 문자열), C++17, `WIN32` 정의.
- Windows에서 GUI 빌더, check, render, gen, classes를 쓸 수 있습니다. 단일 화면의 자동 다시 로드 `preview`는 X11 전용이므로 빌더의 테스트 모드를 쓰세요. 프로젝트 `preview`는 `EtHost`에서 동작하도록 구현했지만 이 작업에서 Windows 실행은 검증하지 않았습니다.
- 코드 생성은 `.mk`를 만들지 않습니다. 단일 화면은 생성된 `<이름>_ui.cpp`, `<이름>.cpp`, `<이름>_main.cpp`를, 프로젝트는 `<이름>_project.cpp`와 `<이름>_main.cpp`를 Visual Studio 프로젝트에 추가합니다. `libextk.lib`, `libex2.lib` 및 cairo 관련 라이브러리를 링크합니다(`extkbldr.vcxproj` 참고).

| 기능 | Linux (X11) | Linux (프레임버퍼) | Windows |
|---|---|---|---|
| 창, 입력 (`EtHost`) | `ethost_x11.cpp` (XIM 한글 입력) | `ethost_none.cpp` (Headless만) | `ethost_w32.cpp` (IME 한글 입력, WM_CHAR) |
| 파일/경로/프로세스 (`etplat.h`) | `etplat_posix.cpp` | `etplat_posix.cpp` | `etplat_w32.cpp` |
| 파일 대화상자 (`filedlg.h`) | `filedlg_posix.cpp` (zenity/kdialog) | 없음(경로 입력란) | `filedlg_w32.cpp` (공용 파일 대화상자) |
| `preview` | 단일 화면 자동 다시 로드 및 프로젝트 실행 | 창 미리보기 미지원 | 프로젝트 실행 경로만 제공 |
| `build-run` | 호스트 프로젝트 빌드 및 실행 | 미지원 | 미지원 |

## GUI 빌더

```sh
out/extkbldr_x11_x64.bin                        # 새 문서 (현재 디렉터리의 untitled.xml)
out/extkbldr_x11_x64.bin extkbldr/ui/demo.xml   # 기존 문서 열기 (없는 경로면 그 이름으로 새 문서)
```

창 구성:

| 영역 | 역할 |
|---|---|
| 메뉴바 | 파일·편집·보기·위젯·정렬·빌드 명령을 찾는 곳. Linux X11에서는 프로젝트를 빌드해 별도 앱으로 실행할 수 있습니다 |
| 도구 모음 | 파일·Undo/Redo·복제·삭제·z-order·정렬·수평분배·격자/스냅·코드 생성·테스트, 반응형 미리보기 크기, 문서 경로 |
| 위젯 팔레트 | 배치할 위젯 종류를 고릅니다(다시 누르면 해제) |
| 위젯 트리 | 계층을 표시하며 클릭으로 선택합니다. X11에서는 Shift·Ctrl+클릭으로 다중 선택합니다 |
| 캔버스 | 여러 선택 위젯을 함께 이동·크기 조절합니다. 드래그를 다른 보이는 컨테이너에 놓으면 부모를 변경하고, 앵커 연결선을 표시합니다 |
| 속성 탭 | 단일 위젯의 속성 또는 다중 선택의 공통 속성. flags는 항목별 토글, 앵커는 가장자리 버튼으로 편집합니다 |
| 콜백 탭 | 위젯이 지원하는 이벤트(onClick 등)에 핸들러 이름을 적습니다. + 를 누르면 `btnOkClicked`처럼 이름을 제안해 넣습니다. 문서의 콜백 함수 목록과 코드 생성 버튼도 여기 있습니다 |
| 리소스 탭 | 폰트·이미지 파일을 등록/제거하고 기본 폰트를 지정합니다. 선택한 리소스가 위젯 속성 콤보에 나타납니다 |
| 상태 줄 | 결과와 오류, 드래그 중 좌표/크기, 테스트 모드의 이벤트 로그 |

조작:

| 입력 | 동작 |
|---|---|
| 메뉴가 열린 상태에서 `↑` `↓` `←` `→` / `Enter` / `Esc` | 항목 또는 메뉴 사이 이동 / 선택한 명령 실행 / 메뉴 닫기 |
| 팔레트 선택 후 캔버스 드래그 | 그 크기로 배치합니다. 클릭만 하면 기본 크기로 배치합니다. 누른 지점의 가장 안쪽 컨테이너(Panel/Group/Screen)에 들어갑니다 |
| 위젯 클릭 / Shift·Ctrl+클릭 (X11) | 다른 위젯을 클릭하면 단일 선택. Shift·Ctrl+클릭은 같은 부모의 위젯을 선택에 추가하거나 뺍니다 |
| 선택 위젯 드래그 | 함께 이동. 다른 컨테이너에 놓으면 재부모화 |
| 핸들 드래그 | 선택 영역 크기 조절(구성 위젯도 비율에 맞춰 조정) |
| 방향키 (Shift: 10px) | 선택 위젯 이동 |
| 위젯 → 너비 맞추기 / 높이 맞추기 | 같은 부모의 위젯을 둘 이상 선택한 뒤, 처음 선택한 위젯의 너비 또는 높이를 나머지에 적용합니다. 위치와 다른 축의 크기는 유지되며 한 번에 실행 취소할 수 있습니다 |
| `Ctrl+Shift+L/R/T/B` | 왼쪽/오른쪽/위쪽/아래쪽 정렬 |
| `Ctrl+Shift+E/M` | 가로/세로 중앙 정렬 |
| `Ctrl+Shift+H/V` | 수평/수직 간격 분배(3개 이상 선택) |
| 미리보기 `100%/75%/50%` | 문서 크기를 유지한 채 라이브 Screen 크기를 바꿔 앵커 재배치 확인. 100%가 아니면 캔버스 드래그 생성/이동/크기 조절이 잠기며, 선택/속성 조회와 직접 속성 편집은 가능합니다 |
| `격자/스냅` | 캔버스 격자 표시와 4px 스냅을 함께 켜거나 끕니다 |
| `Delete` | 삭제 |
| `PageUp` / `PageDown` | 앞으로 / 뒤로 |
| `Esc` | 배치 취소, 또는 부모 위젯 선택 |
| `Tab`, `↑` `↓` | 속성 입력란 사이 이동 (입력 중 `Enter` 적용, `Esc` 취소) |
| `Ctrl+Z` / `Ctrl+Y` | 실행 취소 / 다시 실행 |
| `Ctrl+S` / `Ctrl+Shift+S` | 저장 / 다른 이름으로 저장 |
| `Ctrl+O` / `Ctrl+N` | 열기 / 새 문서 |
| `Ctrl+D` | 복제 |
| `Ctrl+G` | 코드 생성 |
| `Ctrl+T` | 테스트 모드 전환 |
| 마우스 휠 | 속성 패널, 위젯 트리 스크롤 |

- **입력 검증:** 잘못된 값(정수 범위, 색 형식, anchor 이름, 예약어 id, 중복 id, 지원하지 않는 이벤트)은 적용되지 않고 상태 줄에 이유가 표시됩니다. 문서는 항상 유효한 상태로 유지됩니다.
- **여러 위젯의 앵커:** 가장자리 버튼의 파란 배경은 모두 켜짐, 파란 테두리는 일부만 켜짐을 뜻합니다. 누르면 선택한 가장자리만 모두 켜거나 끄고 나머지 가장자리는 유지합니다. `Ctrl+Z` 한 번으로 이 변경 전체를 되돌릴 수 있습니다.
- **X11 원시 입력:** X11 빌드의 `EtHost::onX11Event(const void*)` 가상 핸들러는 `const XEvent*`를 받아 키 누름/해제, 버튼 누름/해제, 포인터 이동·진입·이탈 등 원시 이벤트를 처리할 수 있습니다. `false`를 반환하면 XIM과 기본 입력 처리를 계속하고 `true`를 반환하면 해당 이벤트를 소비합니다. 이 포인터는 콜백 실행 중에만 유효합니다. 빌더의 다중 선택은 마지막 원시 이벤트가 아닌 각 클릭의 Shift·Ctrl 상태를 따릅니다.
- **한글 입력:** 입력기(XIM, 예: ibus/fcitx의 XIM 모드)가 실행 중이면 조합된 한글이 입력됩니다.
- **테스트 모드:** 캔버스의 위젯이 실제로 동작합니다. 이벤트가 발생하면 `[테스트] btnOk.onClick value=0 → btnOkClicked()`처럼 상태 줄에 표시됩니다. 편집으로 돌아가면 문서 상태로 복원됩니다.
- **파일 열기/저장:** zenity(없으면 kdialog)가 있으면 파일 대화상자로 고릅니다. 대화상자가 열려 있는 동안에도 빌더 창은 계속 그려집니다. 둘 다 없으면 위쪽 경로 입력란에 경로를 적고 열기/저장을 누릅니다.
- **새 문서:** `untitled.xml`(이미 있으면 `untitled2.xml` …)이라는 이름으로 시작합니다. 처음 저장할 때 파일 대화상자에서 이름을 정하고, 대화상자가 없으면 그 이름 그대로 저장합니다. 저장하지 않은 문서에서 코드 생성을 누르면 먼저 이름을 정한 뒤 이어서 코드를 생성합니다.
- **저장되지 않은 변경:** 제목 표시줄에 `*`가 붙습니다. 새 문서/열기/창 닫기는 한 번 더 눌러야 변경 사항을 버립니다.
- **저장 형식:** 문서의 XML을 그대로 다시 씁니다. 속성 순서는 정리되고, XML 주석은 저장하면 사라집니다.

### 코드 생성

**빌드 → 코드 생성** 또는 도구 모음의 **코드 생성**을 누르면 문서와 같은 디렉터리에 아래 파일이 생깁니다. 저장하지 않은 문서는 먼저 저장합니다. 이 명령은 실제 앱을 빌드하거나 실행하지 않습니다.

| 파일 | 내용 | 다시 생성하면 |
|---|---|---|
| `<이름>_ui.h/.cpp` | 위젯 멤버, `build()`, 빈 가상 핸들러 | 항상 덮어씀 |
| `<이름>.h/.cpp` | 핸들러 override (사용자 코드) | 덮어쓰지 않음. 그 사이 새로 추가한 콜백만 선언과 빈 함수로 덧붙임 |
| `<이름>_main.cpp` | `main()`: `EtHost` 창을 열고 UI를 만든 뒤 실행 | 없을 때만 생성 |
| `<이름>.mk` | 빌드 파일 | 없을 때만 생성 |

```sh
cd ui && make -f main.mk && ./main    # ui/main.xml에서 생성한 앱을 빌드하고 실행
```

콜백 함수 본문은 `<이름>.cpp`에 작성합니다. 빌더에서 콜백을 추가하고 다시 코드를 생성해도 작성한 코드는 유지됩니다.

## QNX PhAB와 비교

QNX Photon Application Builder(PhAB)의 동작은 QNX 6.5.0 SP1 *Photon Programmer's Guide*를 기준으로 비교했습니다.

| 작업 | PhAB | extkbldr |
|---|---|---|
| 명령 찾기 | 상단 메뉴바에 기능별 명령을 두고, 자주 쓰는 명령은 그 아래 도구 모음에도 둡니다. [PhAB's Environment](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/phab_env.html) | 도구 모음 위에 파일·편집·보기·위젯·정렬·빌드 메뉴를 추가했습니다. [appdemo의 `WgtMenu`](../appdemo/src/view/wgtmenu.cpp)처럼 상단 항목 아래에 팝업을 열고 실행 가능 상태와 단축키를 표시합니다. |
| 위젯 배치와 정리 | 다중 선택, 정렬·분배, 크기 맞추기, 컨테이너 이동, 그룹 편집을 지원합니다. [Creating Widgets in PhAB](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/widgets.html), [Geometry Management](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/geometry.html) | 같은 부모의 다중 선택, 정렬·분배, 드래그로 부모 변경, 앵커를 지원합니다. PhAB처럼 처음 선택한 위젯을 기준으로 너비·높이를 맞출 수 있습니다. `Group`은 자동 배치 컨테이너가 아닙니다. |
| 속성과 콜백 | 리소스와 콜백을 별도 패널에서 편집합니다. 이벤트를 코드 함수뿐 아니라 Dialog·Window·Menu 같은 모듈에 직접 연결할 수 있습니다. [Editing Resources and Callbacks in PhAB](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/resources.html) | 속성·콜백·리소스 탭을 제공합니다. C++ 핸들러 외에도 프로젝트의 `onClick`에서 대화상자를 열고 닫을 수 있습니다. |
| 문서와 앱 구조 | 앱에 여러 Window·Dialog·Menu·Picture 모듈을 두고 각각 편집합니다. Menu는 명령·서브메뉴·구분선·토글 등을 전용 편집기에서 구성합니다. [Working with Modules](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/modules.html) | 단일 `<Screen>`과 시작 Window 및 Dialog를 묶은 `<Project>`를 모두 열 수 있습니다. 대화상자는 한 창 안에 표시되며, 상단 메뉴바는 여전히 **편집기 명령용**입니다. |
| 확인과 빌드 | 화면 모양을 확인하는 Test Mode와 실제 앱을 생성·컴파일·실행하는 Build & Run이 별개입니다. IDE 연동 시에는 IDE가 빌드와 실행을 맡습니다. [PhAB's Environment](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/phab_env.html), [Tutorials](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/tutorls.html) | `Ctrl+T`는 빌더 안에서 시작 화면과 링크를 시험합니다. Linux X11의 **빌드 및 실행**은 프로젝트를 검증·생성·컴파일하고 별도 앱으로 엽니다. |

## 프로젝트와 대화상자

기존 `<Screen>` 파일은 형식을 바꾸지 않습니다. [설정 예제](ui/settings-project/settings-demo.xml)처럼 별도의 XML에 시작 화면과 대화상자를 나열하고 링크를 선언합니다.

```xml
<Project startup="main" title="설정 예제">
  <Window id="main" file="main.xml"/>
  <Dialog id="settings" file="settings.xml"/>
  <Link module="main" widget="btnSettings" event="onClick" action="open" target="settings"/>
  <Link module="settings" widget="btnClose" event="onClick" action="close"/>
</Project>
```

- 프로젝트에는 시작 `Window` 하나와 `Dialog` 하나 이상을 둡니다. 모듈 `file`은 프로젝트 XML 기준 상대 경로이며, 각 화면의 리소스는 그 `<Screen>` 파일 기준으로 찾습니다. 모듈끼리 같은 리소스 ID를 사용해도 서로 덮어쓰지 않습니다.
- `open`은 시작 화면에서 대화상자를 열고, `close`는 현재 대화상자를 닫습니다. 링크의 위젯은 명시적인 `id`와 `onClick` 지원이 필요합니다. 한 위젯의 `onClick`에는 프로젝트 링크와 C++ 핸들러를 동시에 지정하지 않습니다.
- 빌더에서 프로젝트를 열면 **프로젝트** 메뉴에서 편집할 모듈을 고를 수 있습니다. 위젯을 선택하고 **콜백 → 프로젝트 링크**에서 열기 또는 닫기를 지정합니다. `Ctrl+S`는 현재 화면과 링크를 저장합니다. 링크 변경은 화면의 Undo 기록과 별도로 관리되며, 연결된 위젯이 사라지는 화면 Undo/Redo는 링크를 해제한 뒤 실행할 수 있습니다.
- `Ctrl+T`는 현재 편집 중인 모듈과 관계없이 시작 화면부터 테스트합니다. 설정 버튼으로 대화상자를 열고, 닫기 버튼이나 `Esc`로 닫을 수 있습니다. 대화상자는 한 번에 하나만 표시되며 열린 동안 시작 화면에 포인터 입력을 보내지 않습니다.

```sh
cd extk-1.2
proj=extkbldr/ui/settings-project/settings-demo.xml
out/extkbldr_x11_x64.bin check "$proj"
out/extkbldr_x11_x64.bin edit "$proj"
```

프로젝트의 `gen`은 매번 다시 만드는 `<이름>_project.h/.cpp`에 프로젝트와 화면 XML을 포함합니다. `--main`은 사용자용 `<이름>_main.cpp`와 Linux 빌드용 `<이름>.mk`를 생성합니다. 기존 파일은 `--force`를 지정하지 않으면 유지됩니다. 생성 앱을 실행할 때 XML 파일은 필요 없지만 폰트·이미지 파일은 필요합니다. 파일을 옮길 때는 상대 경로 구조를 유지하고 실행 인자로 새 프로젝트 기준 디렉터리를 넘깁니다. 리소스 경로가 `..`을 사용하면 그 경로가 지나가는 모듈 디렉터리도 남겨 둡니다. 절대 경로로 등록한 리소스는 이 인자로 변경되지 않습니다. 일반 C++ 콜백은 생성된 `main`의 `onModule`에서 `doc.bind()`로 연결할 수 있습니다. 단일 `<Screen>`의 기존 C++ 생성 방식은 그대로입니다.

### 빌드 및 실행 (Linux X11)

프로젝트를 열고 **빌드 → 빌드 및 실행**을 선택하면 편집 중인 변경을 저장한 뒤, 프로젝트 검증 → 코드 생성 → `make` 빌드 → 별도 창 실행 순서로 진행합니다. 빌드와 실행 중에도 빌더는 응답합니다. 실패한 단계는 상태 줄에 표시하며, 컴파일러와 앱의 출력은 터미널에 안내되는 로그 파일에서 확인할 수 있습니다. 이전 실행 파일이 있어도 새 컴파일에 실패하면 실행하지 않습니다.

명령줄에서는 [빌드](#빌드)에서 X11용 extk와 extkbldr를 빌드한 뒤 아래처럼 실행합니다.

```sh
cd extk-1.2
proj=extkbldr/ui/settings-project/settings-demo.xml
out/extkbldr_x11_x64.bin build-run "$proj" -o out/settings-demo
# 디스플레이가 없는 환경에서 컴파일까지만 검증
out/extkbldr_x11_x64.bin build-run "$proj" -o out/settings-demo --build-only
```

`-o`를 생략하면 프로젝트 XML이 있는 디렉터리 아래 `build/<이름>/`을 사용합니다. `<이름>_project.h/.cpp`는 갱신하지만 `<이름>_main.cpp`와 `<이름>.mk`는 있으면 그대로 둡니다. 로그는 실행마다 출력 디렉터리의 `build-run.log.*`에 남습니다.

`gen --main`으로 생성한 디렉터리는 `-o`로 재사용할 수 있습니다. `gen`에서 `--name` 또는 `--class`를 지정했다면 `build-run`에도 동일하게 전달하세요. `build-run`은 상위 Make의 `MAKEFLAGS` 등 제어 설정을 이어받지 않고 별도로 빌드합니다. 따라서 상위 Make의 모의 실행 옵션이 컴파일을 건너뛰게 하지 않습니다.

앱의 작업 디렉터리는 출력 디렉터리이고, 기본 리소스 경로는 원래 프로젝트 기준을 유지합니다. 빌드와 앱 실행은 비대화형이며 표준 입력은 즉시 EOF를 반환합니다. 터미널 입력이 필요한 앱은 `--build-only`로 컴파일한 뒤 실행 파일을 터미널에서 직접 실행하세요. 명령줄의 `build-run`은 앱이 끝날 때까지 기다려 종료 코드를 반환합니다. 실행 중 빌더를 닫거나 명령을 중단하면 해당 작업도 종료합니다.

이 기능은 Linux X11의 `<Project>` 전용입니다. 단일 `<Screen>`의 코드 생성과 프로젝트의 빌더 내 **테스트 모드**(`Ctrl+T`)는 기존 방식으로 사용할 수 있습니다.

## 명령

| 명령 | 설명 |
|---|---|
| `extkbldr [edit] [ui.xml 또는 project.xml]` | GUI 빌더를 엽니다. `--snapshot out.png [--select id] [--tab props\|callbacks\|resources] [--arm Widget]`을 주면 디스플레이 없이 빌더 화면을 PNG로 저장합니다 |
| `extkbldr check <파일>` | 화면 또는 프로젝트와 링크를 검증하고 `파일:줄: error/warning:` 형식으로 출력합니다. 오류가 있으면 종료 코드 1 |
| `extkbldr preview <파일> [--outline]` | 미리보기 창을 엽니다. 단일 화면은 저장하면 자동으로 다시 로드됩니다(X11). 프로젝트는 시작 화면과 대화상자 링크를 실행하며 자동 다시 로드는 하지 않습니다 |
| `extkbldr render <파일> -o out.png [--outline]` | 디스플레이 없이 PNG로 렌더링합니다. 프로젝트는 시작 화면을 렌더링합니다 |
| `extkbldr gen <파일> [-o dir] [--name base] [--class Name] [--no-stub] [--main] [--force]` | C++ 코드를 생성합니다. `--main`은 실행 진입점도 만듭니다. 단일 화면의 기존 사용자 스텁에는 새 핸들러만 덧붙입니다(`updated`) |
| `extkbldr build-run <project.xml> [-o dir] [--name base] [--class Name] [--build-only]` | Linux X11 프로젝트를 검증·생성·컴파일·실행합니다. `--build-only`는 앱을 실행하지 않습니다 |
| `extkbldr classes [--md]` | 위젯과 프로퍼티 목록을 출력합니다 ([WIDGETS.md](WIDGETS.md)는 이 출력으로 만든 파일입니다) |

`--set id.prop=value` 옵션은 preview와 render에서 쓸 수 있고, 여러 번 지정할 수 있습니다.
코드를 실행하지 않고 특정 상태를 확인할 때 씁니다.
예: `--set btnStop.enabled=true --set chkBt.checked=true`

단일 화면 `preview` 조작:

| 입력 | 동작 |
|---|---|
| `Esc` | 종료 |
| `o` | 위젯 경계선 표시 전환 |
| `r` | 강제로 다시 로드 |
| 마우스 오른쪽 클릭 | 포인터 아래 위젯의 프로퍼티와 핸들러를 출력 |

이벤트가 발생하면 `[event] btnApply.onClick value=0 -> applyClicked`처럼 로그가 출력됩니다.

프로젝트 `preview`에서는 위젯을 직접 눌러 대화상자 링크를 실행합니다. `Esc`는 대화상자가 열려 있으면 닫고, 열려 있지 않으면 미리보기를 종료합니다.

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
- **좌표와 앵커:** `x y w h`는 부모 기준 좌표입니다. `anchor`는 부모의 가장자리(`left`, `right`, `top`, `bottom`)에 위젯을 고정합니다. 기본값 `left,top`은 기존 절대 배치와 같습니다. 같은 축의 양쪽 가장자리를 지정하면 해당 축으로 늘어나고, `right` 또는 `bottom`만 지정하면 끝 간격을 유지하며 이동합니다. `anchor="none"`은 가장자리를 고정하지 않습니다. 속성 탭에서 모든 앵커를 끄면 `none`이 저장되고, ×를 누르면 기본값으로 돌아갑니다. 크기 조절을 지원하는 `EtHost` 창에서는 창 크기가 바뀔 때 루트 `Screen`이 호스트 캔버스 크기를 따릅니다.
- **리소스:** `<Resources>`는 `<Screen>` 바로 아래에만 둘 수 있습니다. 파일 경로는 문서 위치를 기준으로 합니다.
  - 폰트가 하나도 없으면 다음 순서로 기본 폰트를 찾습니다: `ET_FONT` 환경 변수 → `<문서>/font/NanumGothic.ttf` → 시스템 폰트.
- **색:** `#RGB`, `#RRGGBB`, `#RRGGBBAA` 형식이나 이름(`white`, `transparent` 등)을 씁니다.
- **id:** C++ 식별자여야 합니다(예약어 불가). 생성 코드에서 멤버 이름이 됩니다. id가 없는 위젯은 `label1` 같은 지역 변수가 됩니다.
- **이벤트:** `onClick`, `onChange`, `onPress`, `onRelease` 속성으로 핸들러 이름(C++ 식별자)을 지정합니다. 위젯마다 지원하는 이벤트는 [WIDGETS.md](WIDGETS.md)에 있습니다.
- **항목 목록:** ListBox, ComboBox, TabBar의 `items`는 `|`로 구분합니다(예: `items="자동|수동|예약"`).

## 표준 위젯

| 분류 | 위젯 |
|---|---|
| 컨테이너 | Screen, Panel, Group |
| 표시 | Label, Image, ProgressBar, Gauge |
| 버튼/선택 | Button, CheckBox, RadioButton, Switch, TabBar |
| 값 입력 | Slider, SpinBox |
| 목록 | ListBox, ComboBox |

프로퍼티와 이벤트는 [WIDGETS.md](WIDGETS.md)에 있습니다. [ui/widgets.xml](ui/widgets.xml)은 Group을 포함한 16종을 모두 배치한 갤러리입니다. 빌더에서 미리보기 크기를 바꾸면 상단 Panel의 너비가 바뀌고 탭이 든 Group은 오른쪽 간격을 유지합니다.

위젯의 속성이나 이벤트를 수정한 뒤 레퍼런스를 갱신하려면 `extk-1.2`에서 `out/extkbldr_x11_x64.bin classes --md > extkbldr/WIDGETS.md`를 실행합니다.

- **RadioButton:** 부모가 같고 `group`이 같은 버튼끼리 하나만 선택됩니다. `onChange`는 새로 선택된 버튼에서 값 1로 발생합니다.
- **SpinBox:** -/+ 버튼을 누르고 있으면 반복해서 증감합니다. 값은 `min`~`max`로 제한됩니다.
- **ListBox:** 드래그하면 스크롤하고, 탭하면 선택합니다. `onClick`은 탭할 때마다, `onChange`는 선택이 바뀔 때만 발생합니다.
- **ComboBox:** 탭하면 화면 최상위에 드롭다운 목록이 열립니다. 아래 공간이 부족하면 위로 열립니다. 목록 밖을 탭하면 선택 없이 닫힙니다.
- **Gauge:** 270° 원호 게이지입니다(읽기 전용). `fg`로 원호 색을 지정합니다.

## 생성 코드 사용

`extkbldr gen ui/demo.xml -o src/view`를 실행하면 아래 파일이 만들어집니다.

| 파일 | 내용 | 재생성 시 |
|---|---|---|
| `demo_ui.h/.cpp` | `class DemoUi`: 위젯 멤버, `build()`, 빈 가상 핸들러 | **항상 덮어씀.** 수정 금지 |
| `demo.h/.cpp` | `class Demo : public DemoUi`: 핸들러 override | 파일이 없을 때만 생성. 사용자 코드 |

```cpp
#include "demo.h"

Demo ui;
ui.build(window, resDir);           // resDir: 문서가 있던 디렉터리(리소스 경로의 기준)
ui.sldBright->setValue(50);         // 멤버로 바로 접근

void Demo::applyClicked(EtWidget& sender, int32 value) {
    prgDownload->setValue(0);       // 핸들러 구현은 demo.cpp에 (멤버 직접 사용)
}
```

컴파일하려면 `-I libextk -I libex2`를 추가하고 `libextk*.a`, `libex2*.a`를 링크합니다.
실제 예시는 [test/gen_main.cpp](test/gen_main.cpp)에 있습니다.
런타임 로드와 위젯 입력 처리 예시는 [test/widgets_main.cpp](test/widgets_main.cpp)에 있습니다.

## 런타임 로드 (코드 생성 없이)

```cpp
EtDoc doc;
if (!doc.load("ui/demo.xml", window)) {
    fputs(doc.report().c_str(), stderr);
}
doc.bind("applyClicked", [](EtWidget& w, int32 v) { /* ... */ });
doc.get<EtSlider>("sldBright")->setValue(50);
```

## 위젯 추가

1. `EtWidget`를 상속하고 `ET_DECLARE_CLASS(MyWidget)`를 선언합니다.
2. `paint()`를 구현하고, 입력이 필요하면 `onInput()`도 구현합니다.
3. `EtProp` 테이블을 만듭니다. [etwidget.cpp](../libextk/etwidget.cpp)의 `ET_P_*` 매크로를 참고하세요.
4. `const EtClass MyWidget::klass`를 정의합니다.
5. `main()`에서 `EtRegistry::add(&MyWidget::klass)`를 호출합니다.

이렇게 하면 check, preview, render, gen, classes가 새 위젯을 자동으로 인식합니다.

## 현재 제약

- **레이아웃:** 절대 좌표와 고정 오프셋 앵커를 지원합니다. 자동 Row/Column/Grid/Flex 배치는 아직 없습니다. Group은 현재 자식 컨테이너이며 자동 배치 레이아웃은 아닙니다.
- **스타일:** 위젯별 색과 테마(`EtTheme`)만 있습니다. 스타일 클래스나 상태별 스타일은 없습니다.
- **입력:** libextk에는 텍스트 입력 위젯과 키보드 포커스 이동이 없습니다. 키 입력은 `EtHost::onKey`로 앱에 전달됩니다. 빌더의 입력란은 빌더 내부 위젯입니다.
- **enabled 상속:** 컨테이너에 `enabled="false"`를 주면 자식 위젯의 입력은 막히지만, 자식은 흐리게 표시되지 않습니다.
- **GUI 빌더:** X11에서 같은 부모의 위젯끼리 다중 선택할 수 있습니다. 콜백은 단일 선택으로 편집합니다. 리소스 파일 경로는 선택한 파일 경로 그대로 저장되며 기존 리소스의 경로 교체 UI는 아직 없습니다.
- **프로젝트:** 모듈 추가·삭제와 시작 모듈 지정은 프로젝트 XML을 편집합니다. 네이티브 다중 창과 생성 앱의 Menu 모듈은 아직 없습니다. 빌드 및 실행은 호스트 Linux X11만 지원하며 교차 빌드와 디버거는 통합하지 않습니다.
- **생성된 앱:** `EtHost`는 X11과 Windows를 지원합니다. 프레임버퍼 대상에서는 `main()`을 직접 작성해야 합니다.
- **Windows 빌드:** 이 저장소의 Linux 환경에는 Windows 컴파일러가 없어 Windows 쪽 코드는 Visual Studio에서 아직 컴파일·실행 검증을 하지 못했습니다.
- **Image 위젯:** `radius`를 지정해도 이미지 자체는 둥근 모서리로 잘리지 않습니다.
