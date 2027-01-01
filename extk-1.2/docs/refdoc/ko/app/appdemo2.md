# appdemo2

[앱 색인](README.md) · [API 색인](../api/README.md) · [사용 예제](#examples) · [구현 따라가기](#구현-따라가기) · [English](../../en/app/appdemo2.md)

`appdemo2`는 `libex2`와 `libexux`의 공용 위젯을 함께 쓰는 UX 예제입니다. 위젯과 대화상자를 조작하면서 입력을 녹화하고 나중에 재생할 수 있습니다. 명령으로 화면을 PNG 파일에 저장할 수도 있습니다.

## 구현 따라가기

| 코드 해설 | 주요 함수 |
| --- | --- |
| [01 · 명령에서 첫 화면까지](appdemo2-01.md) | `WatchApp::runApp()` · `WatchGui::runGui()` · `run_cmdline()` · `queueCapture()` |
| [02 · 포인터 입력과 버튼 반복](appdemo2-02.md) | `onRepeatBut()` · `addCounter()` |
| [03 · 리스트뷰와 모달 포커스](appdemo2-03.md) | `askModal()` · `notifySelect()` |
| [04 · 로봇 애니메이션과 프레임 교체](appdemo2-04.md) | `ExTimer` · `RobotWorker::request()` · `present()` |
| [05 · 한글 이름 편집과 저장 충돌](appdemo2-05.md) | `inputJamo()` · `editProfile()` |
| [06 · 입력 녹화와 재생 검증](appdemo2-06.md) | `scheduleReplay()` · `onReplay()` |

## Synopsis

```text
./out/dbg/appdemo2_x11_x64_a.bin [--record FILE | --replay FILE]
./out/dbg/appdemo2_x11_x64_a.bin --help
./out/dbg/appdemo2_win32_x64_a.exe [--record FILE | --replay FILE]
```

## Options

| 옵션 | 동작 |
| --- | --- |
| `--help` | 윈도우를 열지 않고 사용법을 출력한 뒤 종료합니다. |
| `--record FILE` | 키, 문자, 포인터, 휠 이벤트를 새 파일에 기록합니다. 각 이벤트에는 첫 입력부터 경과한 시간을 함께 기록합니다. 파일이 이미 있으면 앱이 시작되지 않습니다. |
| `--replay FILE` | 기록한 순서와 시간 간격에 맞춰 입력을 재생합니다. 종료 키를 녹화한 경우를 제외하면 재생이 끝나도 윈도우를 유지합니다. |

옵션을 생략하면 일반 대화형 모드로 실행합니다. 녹화와 재생은 한 번에 하나만 지정합니다.
좌표가 포함된 입력은 녹화할 때와 같은 윈도우 크기와 초기 화면에서 재생합니다.
이름 입력 등 문자도 파일에 남으므로 시연용 데이터를 사용합니다.

## Description

왼쪽 메뉴에서 위젯, 애니메이션, 정보 페이지를 전환합니다. **Demos → List demo**에서
리스트뷰를 스크롤하고 항목을 선택한 뒤 확인 버튼을 누르면 상태 바에 결과가 나타납니다.

![List demo에서 36번째 항목 Developer options가 선택되고 스크롤바가 맨 아래에 놓인 화면](img/appdemo2-list.png)

`F4`로 리스트뷰를 열고 `End`를 누르면 마지막 행으로 이동합니다. 리스트뷰 아래의 `36 / 36`은 전체 36행 중 36번째 행을 선택했다는 뜻입니다. `Enter`로 선택을 확정하거나 `Esc`로 취소합니다.

**Settings**에서 스킨과 표시 언어를 선택한 뒤 **Save**를 누르면 저장하고 즉시 적용합니다.
초기 설정은 Night와 English입니다.

**Edit users**에서 최대 100개의 프로필을 관리합니다. 사용자 편집기에서 **Save**를 누르면 변경 사항을 편집한 행에만
적용합니다. 변경 사항을 파일에 저장하려면 사용자 리스트뷰에서도 **Save**를 눌러주세요. 리스트뷰에서 **Cancel**이나
`Esc`를 누르면 리스트뷰를 연 뒤의 변경을 버립니다. 사용자 목록을 수정한 뒤 저장할 때 파일의 최신 목록이
편집 전 목록과 편집본 모두와 다르면 [저장 충돌](appdemo2-05.md)이 발생합니다. 리스트뷰를 다시 열어 최신 목록을 확인해주세요.

[사용자 리스트뷰](../../../../appdemo2/src/view/wgtuserlistpopup.cpp)는 편집본을 `draft`에 보관합니다. [ExListView](../api/ExListView.md#setmodel)는 편집 중인 이름을 모델에서 읽습니다. 리스트뷰를 닫으면 `setModel(nullptr)`로 연결을 끊은 뒤 편집본을 비웁니다. [모달 팝업 실습](../../../extk.api/intro/appdemo2-08.md)에서 저장과 취소를 비교하면 됩니다.

`F2`를 눌러 로봇을 재생한 뒤 정지하거나 속도를 바꿔보면 됩니다. [애니메이션 페이지](../../../../appdemo2/src/view/wgtpages.cpp)는 `ExTimer`로 메인 스레드에서 경과 시간에 맞는 위상을 50 ms 단위로 계산합니다. 작업 스레드는 다음 자세와 색상의 복사본으로 [ExSurface](../api/ExSurface.md)에 로봇을 그립니다. GUI 스레드는 현재 위상에 맞는 프레임만 표시합니다. 첫 화면이나 크기 변경 직후처럼 프레임이 준비되지 않았거나 표시할 틱을 건너뛰면 무대에 현재 자세를 직접 그립니다.

사용자 편집기에서 [내장 자판](../api/ExHangulInput.md)을 두벌식으로 바꾸고 영문 키로 `gkrry`를 입력하면 ‘학교’, `gkRy`를 입력하면 ‘하꾜’가 됩니다. 운영체제의 한국어 입력기는 영문 모드에서 사용해주세요. [공용 입력기](../api/ExTextInput.md)가 XIM과 Windows IME의 조합 중인 글자를 미리 보여 주고 확정된 글자만 이름에 넣습니다. 이름 길이는 유니코드 코드 포인트 32개까지이며 커서 이동과 삭제는 [글자 경계](../api/ExTextLayout.md#exgraphemeboundaries)를 따릅니다.

## Controls

| 입력 | 동작 |
| --- | --- |
| `F1`, `F2`, `F3` | 위젯, 애니메이션, 정보 페이지로 각각 이동합니다. |
| `F4` | 리스트뷰 대화상자를 엽니다. `↑`, `↓`, `Page Up`, `Page Down`, `Home`, `End`로 선택을 이동합니다. |
| `Tab`, `Shift+Tab` | 다음 또는 이전 위젯으로 포커스를 옮깁니다. 리스트뷰 대화상자에서는 확인과 취소 버튼 사이를 이동합니다. |
| `Enter`, `Space` | 포커스가 있는 버튼을 실행합니다. |
| `↑`, `↓`, `Home`, `End` | 메시지 팝업의 본문이 영역을 넘으면 위아래로 스크롤하거나 처음과 끝으로 이동합니다. |
| `F6` | 사용자 편집기에서 영문, 두벌식, 천지인 입력 모드를 전환합니다. |
| `Esc` | 열린 대화상자를 취소하거나 위젯 페이지의 임시 입력 필터를 해제합니다. 일반 화면에서는 확인 없이 종료합니다. |

Linux에서는 표준 입력이나 FIFO로, Windows에서는 리디렉션한 표준 입력이나 로컬 명명된 파이프로 한 줄에 한 명령을 보냅니다. Windows에서는 대화형 콘솔 입력을 읽지 않습니다. 메인 스레드가 명령을 읽고 GUI 스레드가 한 줄씩 실행합니다.
대화상자가 열려 있으면 맨 앞 대화상자에 있는 위젯만 조작할 수 있습니다.

| 명령 | 동작 |
| --- | --- |
| `page 0`, `page 1`, `page 2` | F1, F2, F3에 해당하는 페이지를 표시합니다. |
| `list`, `user`, `settings`, `about` | 리스트뷰, 사용자 편집, 설정, 정보 대화상자를 각각 엽니다. |
| `enum` | 위젯 트리와 부모 기준 좌표를 출력합니다. |
| `dp`, `dp LEVEL` | 로그 설정을 확인하거나 현재 실행의 전체 상세도를 지정합니다. |
| `dp msg [LEVEL]`, `dp cbtrk [LEVEL]` | 앱 메시지와 콜백을 추적합니다. 항목 뒤의 레벨을 생략하면 0으로 설정합니다. |
| `dp evt [LEVEL]`, `dp fps [LEVEL]` | 디버그 빌드에서 입력과 출력 클립을 추적합니다. |
| `widget [activate] PATH`, `widget focus PATH` | 위젯을 활성화하거나 포커스를 옮깁니다. `menu/menu_6`처럼 이름을 `/`로 연결한 1~255바이트 경로를 사용해주세요. |
| `key NAME`, `click X Y`, `drag X1 Y1 X2 Y2` | 키 입력이나 윈도우 좌표 기준의 탭·드래그를 보냅니다. 키 이름과 10진수·16진수 키 코드를 사용할 수 있습니다. `key down`, `key 40`, `key 0x28`은 같은 입력입니다. 이 입력은 녹화에 포함됩니다. `page`와 `widget` 같은 직접 명령은 별도 스크립트로 보관합니다. |
| `capture FILE` | 대기 중인 그리기를 반영한 뒤 윈도우의 캔버스를 새 PNG 파일에 저장합니다. 경로에 공백이 있으면 명령 뒤에 그대로 써주세요. |
| `quit`, `halt` | 정상 종료를 요청합니다. 표준 입력을 파일이나 파이프로 보낼 때는 마지막 줄에 넣어 자동 종료합니다. |

디버그 빌드에서 `dp fps 0`을 지정하면 [출력 처리기](../../../../appdemo2/src/lcdout.cpp)가 `clip` 사각형의 위치와 크기를 기록합니다. 한 프레임에 여러 줄이 나올 수 있습니다. Windows는 각 영역의 갱신을 요청한 뒤 `WM_PAINT`에서 그립니다. [부분 갱신 실습](../../../extk.api/intro/appdemo2-06.md)과 [성능 확인](../../../extk.api/intro/appdemo2-11.md)에서 갱신 범위를 비교하면 됩니다.

페이지 전환 시 [왼쪽 메뉴](../../../../appdemo2/src/view/wgtmenu.cpp)는 선택 표시가 바뀐 행만 갱신합니다. **Demos**를 펼치거나 접으면 화살표와 위치, 크기 또는 표시 여부가 바뀐 행을 다시 그립니다.

## Environment

기본값 `CONF_CAIRO=y`에서는 Cairo로 그립니다. `CONF_CAIRO=n`에서는 EXGL로 그리고, Linux에서 `ExglPresenter`로 갱신 영역을 복사합니다. PNG 캡처는 `n`에서 `ExImage::savePngFd()`를 사용합니다. 두 구성 모두 같은 글꼴 2개와 PNG 이미지를 읽습니다. Linux의 `extk-1.2/`에서 `make CONF_CAIRO=n CONF_X11=y appdemo2`로 EXGL을 선택합니다. MSYS2에서는 `make -C appdemo2 -f win32.mk CONF_CAIRO=n`을 실행하고 Visual Studio에서는 MSBuild에 `/p:CONF_CAIRO=n`을 전달합니다.

- Windows에서는 기본 800×480 클라이언트 영역에 그립니다. 윈도우 크기가 바뀌면 캔버스를 교체합니다. 가려졌던 영역은 `WM_PAINT`에서 마지막 프레임으로 복원합니다. 리스트뷰에서 휠 한 눈금은 세 행이며, 작은 회전량은 한 눈금까지 누적합니다.
- X11 빌드는 `DISPLAY`가 지정한 X 서버에 연결합니다. 변수가 없으면 `:0.0`을 사용합니다. [X11 초기화](../../../../libex2/extk/exapp.cpp)에는 색 깊이가 24비트 또는 32비트인 `TrueColor` 화면이 필요합니다. 기본 윈도우 크기는 800×480이며 최소 크기는 640×360입니다.
- fb0 빌드는 32비트 픽셀을 사용하는 `/dev/fb0`에 읽기·쓰기 권한이 필요합니다. `/dev/input/event2`에서 터치를 읽을 수 없으면 명령으로 조작합니다.
- fb0에서 90도나 270도로 회전하면 논리 화면의 너비와 높이가 바뀝니다. PNG에는 회전하기 전의 캔버스가 저장됩니다.

## Files

| 경로 | 용도 |
| --- | --- |
| `./appdemo2.ini`, `./appdemo2.ini.lock` | 실행한 작업 디렉터리의 설정·프로필 파일과 저장 시 사용하는 잠금 파일입니다. |
| `\\.\pipe\appdemo2` | Windows에서 처음으로 파이프를 연 인스턴스가 UTF-8 명령을 받습니다. 연결을 끊은 뒤 다시 연결할 수 있습니다. |
| `/tmp/appdemo2.fifo` | 이 경로를 생성한 인스턴스가 명령을 읽고 정상 종료할 때 삭제합니다. 경로가 이미 있으면 새 인스턴스는 표준 입력으로 제어합니다. |
| [appdemo/res](../../../../appdemo/res/) | 나눔고딕 글꼴과 정보 화면의 이미지를 제공합니다. [리소스 탐색](../../../../appdemo2/src/res.cpp)은 처음 찾은 디렉터리를 사용합니다. |

### 리소스 탐색 순서

1. 작업 디렉터리 기준으로 `res`, `../res`, `../../res`를 차례로 확인합니다.
2. 같은 위치에서 `appdemo/res`를 찾고, 없으면 상위 디렉터리로 올라갑니다. Linux는 세 단계, Windows는 다섯 단계까지 확인합니다.
3. 찾지 못하면 [`ExModule::getPath()`](../api/ExModule.md#getpath)로 실행 파일의 디렉터리를 구한 뒤 그 위치부터 다시 탐색합니다. Linux는 `res`와 `../../appdemo/res`를 차례로 확인합니다. Windows는 1~2단계를 반복하며 한글이 있는 경로도 유니코드 API로 확인합니다.

[리소스와 타이머 실습](../../../extk.api/intro/appdemo2-07.md)에서 실행 위치에 따라 어떤 글꼴과 이미지를 읽는지 확인해주세요.

## Exit status

- `0`은 정상 종료 또는 도움말 출력을 뜻합니다.
- 잘못된 옵션, 화면 초기화 실패, 녹화·재생 파일 오류 또는 정상 종료 시 설정 저장 실패에는 0이 아닌 값을 반환합니다.

캡처 실패는 표준 오류로만 알리고 앱은 계속 실행합니다. 자동화에서는 종료 코드와 함께
`capture: saved` 메시지 또는 새 PNG 파일의 생성 여부를 확인합니다.

## Examples

각 예제는 `extk-1.2/` 디렉터리에서 시작합니다.

### X11에서 빌드하고 실행하기

x86-64 Linux에서 X11용 실행 파일을 빌드하고 실행합니다. 뒤의 명령 예제도 X 서버에 연결합니다.

```sh
make -C appdemo2 CONF_X11=y
./out/dbg/appdemo2_x11_x64_a.bin
```

공유 라이브러리를 쓰려면 위의 `make` 명령에 `LINK_LIBEX2_AR=n`을 추가하고 `./out/dbg/appdemo2_x11_x64.bin`을 실행합니다.
`make -C appdemo2 install CONF_X11=y`로 실행 파일과 리소스를 `pkg/bin_x11_x64/`에 설치할 수 있습니다. 공유 빌드는 두 공유 라이브러리도 복사합니다.
`make -C appdemo2 release CONF_X11=y` 또는 `RELEASE_BUILD=y`로 빌드하면 같은 파일 이름으로 `out/rel/`에 생성됩니다.
i.MX8용은 [교차 빌드 예제](README.md#imx8-교차-빌드)를 참고해주세요.

### 리스트뷰 화면 저장하기

설정 파일이 없는 임시 디렉터리에서 기본 테마와 언어로 실행합니다. `appdemo/res`를 연결해 글꼴과 이미지를 불러옵니다. 두 번의 `capture` 사이에 `key enter`를 보내 선택을 확정합니다.

```sh
bin="$PWD/out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d)
ln -s "$PWD/appdemo/res" "$work/res"
(
    cd "$work" || exit 1
    "$bin" <<'COMMANDS'
list
key end
capture list.png
key enter
capture selected.png
quit
COMMANDS
)
test -s "$work/list.png" && test -s "$work/selected.png" && printf '%s\n' "$work"
```

두 PNG가 모두 만들어지면 마지막 명령이 저장 디렉터리를 출력합니다. `list.png`에는 [리스트뷰 화면](#description)처럼 `36 Developer options`가 강조됩니다. `selected.png`에서는 리스트뷰가 닫히고 왼쪽 아래 상태 바에 `List: 36 Developer options`가 표시됩니다.

![선택을 확정한 뒤 위젯 페이지 아래에 List: 36 Developer options가 표시된 화면](img/appdemo2-selected.png)

### 키 입력 녹화와 재생

리스트뷰를 열고 마지막 행을 확인하는 키 입력을 녹화한 뒤 재생합니다. `quit` 명령은 녹화되지 않으므로
재생 결과를 확인한 뒤 `Esc`로 종료합니다.

```sh
work=$(mktemp -d)
printf 'key f4\nkey end\nkey enter\nquit\n' |
    ./out/dbg/appdemo2_x11_x64_a.bin --record "$work/demo.inputs"
./out/dbg/appdemo2_x11_x64_a.bin --replay "$work/demo.inputs"
```

### Windows에서 빌드하고 실행하기

Windows에서도 `--record FILE`과 `--replay FILE`을 사용할 수 있습니다. [명령과 입력 자동화 실습](../../../extk.api/intro/appdemo2-09.md)에서 명명된 파이프와 표준 입력을 사용하는 방법을 확인해주세요.

#### Visual Studio 2022와 2026

[Visual Studio 2022](../../../../build-vs2022/extk-1.2-vs2022.sln) 또는 [Visual Studio 2026](../../../../build-vs2026/extk-1.2-vs2026.sln) 솔루션에서 `appdemo2`를 시작 프로젝트로 지정해주세요. `Debug | x64` 또는 `Release | x64`를 선택하고 `F5`를 눌러주세요. 기본 구성은 Windows 10 버전 1903 이상에서 내장 ICU와 Cairo를 사용합니다.

`drawText()`는 Cairo 구성에서 [AppTextLayout](../../../../appdemo2/src/view/drawing.cpp)을, EXGL 구성에서 [ExTextLayout](../api/ExTextLayout.md#shape)을 사용합니다. 두 구성 모두 지원하는 FreeType 글꼴은 `libexux`의 [HanShape](../../../../libex2/exux/exhanshape.cpp)로 배치합니다. Cairo 구성은 지원하지 않는 글꼴의 배치를 Cairo에 맡깁니다. 선택한 글꼴에 빠진 글자는 기본 나눔고딕이 그 글자 전체를 지원하면 나눔고딕으로 표시합니다. [글자 배치 예제](../api/ExTextLayout.md#examples)에서 한글 자모의 원문 경계와 NFC 정규화 결과를 비교할 수 있습니다.

버튼의 문구와 글꼴 설정이 같으면 글리프 배치를 재사용합니다. [리스트뷰 데모](../../../../appdemo2/src/view/wgtlist.cpp)는 스크롤할 때 데이터 인덱스로 행의 배치를 찾습니다. [목록을 갱신하면](../api/ExListView.md#clearrowcache) 저장한 배치를 비웁니다. 이름 입력란은 화면에 표시할 문자열이 같으면 그리기, 포인터 위치 계산과 입력기 커서 배치에 같은 결과를 사용합니다.

두 구성 모두 [`ExglText::align()`](../api/ExglText.md#align)으로 기준선 시작점을 계산합니다. 일반 문구는 [배치한 줄의 이동 폭](../api/ExTextLayout.md#align)으로 정렬합니다. Cairo 구성에서는 앞뒤 공백, 탭, 고정 폭 셀이나 글꼴이 섞인 줄에서 잉크 범위를 사용합니다. 사용자 편집기에서는 앞 공백을 포함한 줄 시작점에서 글자, 클릭 위치와 입력기 커서의 좌표를 계산합니다.

[메시지 팝업](../../../../appdemo2/src/view/wgtpopup.cpp)은 두 구성에서 같은 [문단 배치 규칙](../api/ExTextLayout.md)으로 본문을 줄바꿈합니다. 패널은 본문 높이에 맞춰 윈도우 안에서 커집니다. 제목을 끌면 배치한 줄을 새 위치에 다시 그립니다.

기본 구성은 `ExtkUseExternalIcu=false`이며 Windows SDK의 `icu.h`와 `icu.lib`를 사용합니다. 외부 ICU를 사용하려면 MSBuild에 `/p:ExtkUseExternalIcu=true`를 추가하거나 Visual Studio를 시작하기 전에 환경 변수 `ExtkUseExternalIcu`를 `true`로 설정해주세요. [EXTK_TEXT_ROOT](../../../../mkcore/msvc/extk-text.props)에 `icuuc.lib`와 `icuin.lib`가 들어 있는 x64용 ICU 설치 경로를 지정해주세요. 경로를 생략하면 솔루션의 `extk/include/unicode/unorm2.h`를 찾아 그 `extk` 디렉터리를 사용합니다. 설정을 바꾸면 라이브러리와 앱을 같은 구성으로 다시 빌드해주세요.

#### MSYS2 MINGW64

MSYS2 MINGW64 셸에서 POSIX 스레드를 지원하는 C++17 컴파일러와 GNU Make를 사용해주세요. 같은 환경의 라이브러리와 DLL이 필요합니다. 테스트 전에는 실행 중인 `appdemo2`를 닫아 명령 파이프를 비워 주세요.

아래 명령은 기본 구성용입니다.
EXGL을 사용하려면 `pkg-config`에서 `cairo`를 빼고 빌드와 테스트의 `make` 명령에
`CONF_CAIRO=n`을 추가해주세요.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C appdemo2 -f win32.mk
make -C appdemo2 -f win32.mk test
./out/dbg/appdemo2_win32_x64_a.exe
```

## Classification

GUI 데모 및 입력 자동화 도구입니다. Linux에서는 [Makefile](../../../../appdemo2/Makefile)로 X11 또는 fb0를 선택합니다. Windows에서는 [win32.mk](../../../../appdemo2/win32.mk)로 `libexux`와 `libex2`를 정적으로 연결합니다.

## See also

[appdemo](appdemo.md) · [apptetris](apptetris.md) · [extkbldr](extkbldr.md)

[실행 옵션과 명령](../../../../appdemo2/src/appdemo2.cpp) · [입력 녹화와 재생](../../../../appdemo2/src/inputrecording.cpp) · [화면 캡처](../../../../appdemo2/src/lcdout.cpp) · [개발자 안내서](../../../../appdemo2/README.md) · [실습 안내서](../../../extk.api/intro/appdemo2-02.md)

[ExSurface](../api/ExSurface.md) · [ExFocusScope](../api/ExFocusScope.md) · [ExDialog](../api/ExDialog.md) · [ExListView](../api/ExListView.md) · [ExScreenTransform](../api/ExScreenTransform.md)
