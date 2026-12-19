# appdemo2 소개와 사용법

**appdemo2**는 `appdemo`의 장치 처리 구조를 바탕으로 만든 libex2 GUI 예제입니다.
버튼을 눌러 카운터를 바꿔 보고, 리스트뷰에서 항목을 선택하는 과정을 녹화해 다시 재생해 보겠습니다.

![야간 스킨과 한국어를 적용한 위젯 페이지입니다. 왼쪽은 메뉴, 오른쪽은 카운터와 입력 실습 영역이며 아래에는 상태 바가 있습니다.](img/02-01-main.png)

처음 실행하면 **영어 메뉴와 야간 스킨**이 보입니다.
위 그림처럼 한국어로 바꾸려면 [3절의 설정 방법](#주간-스킨과-한국어-적용하기)을 따라 하세요.
위젯이 입력을 받아 화면을 그리기까지의 흐름은 [libex2 API 사용 패턴 목차](README.md)에서 이어서 살펴보실 수 있습니다.

- **설치와 첫 실행** · [카운터 확인](#1-첫-화면에서-카운터-확인하기) · [플랫폼별 빌드와 실행](#2-플랫폼별-빌드와-실행)
- **화면 조작** · [메뉴와 키보드](#3-메뉴와-키보드로-화면-이동하기) · [위젯과 애니메이션](#4-위젯과-애니메이션-조작하기) · [리스트뷰와 사용자 편집기](#5-리스트뷰와-사용자-편집기-사용하기)
- **자동화** · [명령으로 화면 조작하기](#6-명령으로-화면-조작하기) · [입력 녹화와 재생](#7-입력-녹화와-재생)
- **성능과 구현** · [부분 갱신과 반투명 팝업의 비용](#8-부분-갱신과-반투명-팝업의-비용) · [libex2 사용 패턴](#9-소스에서-확인할-libex2-사용-패턴) · [소스 파일 찾기](#기능별-소스-파일-찾기)

## 1. 첫 화면에서 카운터 확인하기

Linux x86-64의 X11 데스크톱에서 저장소를 내려받은 폴더로 이동하세요.
Debian과 Ubuntu에서 필요한 [개발 패키지](../../../README.md#빌드-linux)를 설치했다면 다음 세 줄로 시작할 수 있습니다.

```sh
cd extk-1.2/appdemo2
make CONF_X11=y -j"$(nproc)"
../out/appdemo2_x11_x64.bin
```

1. 왼쪽에서 **Widgets**를 선택하거나 F1을 누르세요.
   카운터의 초기값은 40입니다.
2. **+** 버튼을 짧게 한 번 누르세요.
   값이 41로 바뀌고 막대가 조금 길어집니다.
   길게 누르면 값이 계속 올라갑니다.
3. F2를 눌러 태엽 로봇을 확인하고, F4로 리스트뷰를 열어 보세요.
   Esc로 팝업을 닫고 F1로 돌아오세요.

![영어로 표시한 위젯 페이지에서 더하기 버튼을 한 번 누른 뒤 카운터가 41로 바뀌었습니다.](img/00-02-counter.png)

시계는 오른쪽 위에, 상태 바는 창 아래에 있습니다.
버튼을 누른 뒤 입력이 전달되는 과정은 [1장 프로그램 시작과 입력 메시지](01-app-lifecycle-and-input.md)에서, 화면 구성과 크기 조절은 [2장 위젯 트리와 레이아웃](02-widget-tree-layout.md)에서 확인하세요.

## 2. 플랫폼별 빌드와 실행

### Linux에서 빌드 대상 고르기

다음 명령은 `extk-1.2/appdemo2/` 기준입니다.
같은 환경의 libex2도 함께 빌드됩니다.
`extk-1.2/`에서는 `make appdemo2 CONF_X11=y`로 X11 빌드를 시작하세요.
산출물은 기본적으로 `extk-1.2/out/`에 생기며 `OUTDIR`로 경로를 바꿀 수 있습니다.

| 대상 | 빌드 명령 | 실행 파일 |
| --- | --- | --- |
| X11 | `make CONF_X11=y` | `appdemo2_x11_x64.bin` |
| fb0 | `make` | `appdemo2_fb0_x64.bin` |
| i.MX6 | `make CONF_SDK=MX6` | `appdemo2_fb0_arm.bin` |
| 공유 X11 | `make CONF_X11=y LINK_LIBEX2_AR=n` | `appdemo2_x11_x64_shared.bin` |

X11은 키보드와 마우스 입력을, fb0는 evdev 터치 입력을 받습니다.
i.MX6는 32비트 ARMv7용입니다.
공유 빌드는 실행 파일 옆의 `libex2_x11_x64.so`를 사용합니다.
`RELEASE_BUILD=y`를 추가하면 `-O2`로 최적화하고 일반 `dprint` 로그를 뺍니다.
오브젝트 폴더와 실행 파일 이름에 `_rel`이 붙어 개발용 빌드와 함께 둘 수 있습니다.
`make release CONF_X11=y`는 빌드 후 `strip`까지 실행합니다.

**i.MX6**에서는 먼저 호스트에 설치한 SDK의 환경을 적용하세요.
다음은 설치 경로의 예입니다.

```sh
. /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
make CONF_SDK=MX6 -j"$(nproc)"
```

보드에서는 실행 파일 옆에 `res/`를 두고 같은 폴더에서 `./appdemo2_fb0_arm.bin`을 실행합니다.
원격 디버깅에는 `./deploy-remote-arm.sh <보드 IP> appdemo2_fb0_arm.bin`을 사용하세요.
이 스크립트는 전송 후 기존 배포 경로의 앱과 디버거를 종료합니다.
다른 프로세스가 명령 FIFO를 쓰면 설치를 중단합니다.

### Linux 패키지 설치하기

`extk-1.2/`에서 다음 명령을 실행하면 appdemo2에 필요한 실행 파일, 나눔고딕 두 파일과 정보 페이지 이미지를 설치합니다.
공유 빌드로 설치하면 libex2도 함께 복사됩니다.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64.bin
```

설치 경로는 `PKGDIR`로 지정하세요.
다른 예제까지 함께 설치하려면 `extk-1.2/`에서 `make install CONF_X11=y`를 실행합니다.

### Windows에서 빌드하고 실행하기

| 개발 환경 | 솔루션 | 도구 집합 |
| --- | --- | --- |
| Visual Studio 2022 | [extk-1.2-x64.sln](../../build-vs2022/extk-1.2-x64.sln) | v143 |
| Visual Studio 2026 | [extk-1.2-vs2026.sln](../../build-vs2026/extk-1.2-vs2026.sln) | v145 |

1. 솔루션을 열고 `Debug | x64`를 선택하세요.
   솔루션 탐색기에서 `appdemo2`를 시작 프로젝트로 지정합니다.
2. F7로 빌드하세요.
   솔루션에서 libex2, cairo, freetype, libpng, libz, libpixman도 빌드합니다.
   한글이 깨지지 않도록 `/utf-8` 옵션을 유지하세요.
3. F5로 실행해 **+** 버튼을 한 번 누르세요.
   1절과 같이 41이 표시되면 Alt+F4로 닫으세요.

Visual Studio 2022 개발자 명령 프롬프트에서는 `extk-1.2/`에서 다음 명령으로 빌드할 수 있습니다.

```bat
msbuild build-vs2022\extk-1.2-x64.sln -t:appdemo2 -p:Configuration=Debug -p:Platform=x64 -m
```

**기존 실행 기록**에 따르면 2026년 12월 12일 Windows 11 Pro와 Visual Studio 2022 Community 17.14의 Debug x64 빌드에서 실패 0개, 최신 상태 10개였습니다.
디버그 출력에 `wil::ResultException` 알림이 있었으며 카운터가 41로 바뀐 뒤 정상 종료했습니다(종료 코드 0).

### PowerShell에서 로그 확인하기

저장소 루트에서 프로젝트 폴더로 이동해 실행하세요.
2026 버전은 `build-vs2022`를 `build-vs2026`으로 바꾸세요.
실행 파일은 프로젝트의 `x64\<구성>\`에 있습니다.

```powershell
Set-Location .\extk-1.2\build-vs2022\appdemo2
.\x64\Debug\appdemo2.exe
```

창을 닫은 뒤 같은 폴더에서 아래 예제를 실행하세요.
첫 실행에서는 도움말과 로그 설정을 콘솔로 보고, 두 번째 실행에서는 표준 출력과 표준 오류를 파일로 모읍니다.
입력 리다이렉션은 `cmd.exe`에서 처리합니다.

```powershell
@('help', 'dp', 'quit') | Set-Content -Encoding ascii stdin-test.actions
cmd.exe /d /c 'x64\Debug\appdemo2.exe < stdin-test.actions'
cmd.exe /d /c 'x64\Debug\appdemo2.exe < stdin-test.actions > appdemo2.log 2>&1'
Get-Content -Encoding utf8 .\appdemo2.log
```

### 창 크기와 설정 파일 확인하기

- **창 크기**는 설정을 읽을 때 [640×360 이상으로 보정합니다](../src/env.cpp#L608).
  창 크기를 바꾸면 캔버스를 교체하고 페이지와 팝업을 다시 배치합니다.
  Windows에서는 `wnd.w`와 `wnd.h`를 창 안쪽 크기로 지정하며 [창 테두리를 보정하는 과정](../src/view/wndmain.cpp#L705)에서 실제 크기가 달라질 수 있습니다.
  `fb0_rotate`는 프레임버퍼 출력에만 적용됩니다.
- **설정 파일**은 작업 폴더의 `appdemo2.ini`입니다.
  저장할 때 `appdemo2.ini.lock`을 잠그고 최신 파일에 변경분을 합친 뒤 임시 파일로 교체합니다.
  Linux는 `flock`과 `rename`, Windows는 `LockFileEx`와 `MoveFileEx`를 사용합니다.
  Windows는 시작할 때도 같은 잠금으로 읽습니다.
  변경 없이 종료하면 파일이 유지됩니다.
- **글꼴과 이미지**는 `appdemo/res`를 재사용합니다.
  Linux는 작업 폴더, Windows는 실행 파일 폴더에서 시작해 `res`와 상위 경로의 `res`, `appdemo/res`를 차례로 찾습니다.
  이미지가 보이지 않으면 [리소스 경로](../src/res.cpp#L288)부터 확인하세요.

## 3. 메뉴와 키보드로 화면 이동하기

### 주간 스킨과 한국어 적용하기

기본 스킨은 Night(야간), 표시 언어는 English(영어)입니다.
왼쪽 **Settings**에서 **Day**와 **한국어**를 선택하고 **Save**를 누르세요.
저장에 성공하면 배경이 밝아지고 메뉴가 한국어로 바뀝니다.
작업 폴더의 `appdemo2.ini`에 스킨(`ui.theme`)과 언어(`ui.language`)가 기록됩니다.

첫 그림처럼 한국어 메뉴에 야간 스킨을 적용하려면 **설정**에서 **야간**을 선택하고 **저장**을 누르세요.
저장 대신 **취소**나 Esc를 누르면 주간 스킨이 유지됩니다.

### 페이지 전환과 팝업 열기

| 왼쪽 메뉴 | 단축키 또는 명령 | 화면에서 확인할 동작 |
| --- | --- | --- |
| Widgets · 위젯 | F1 | 버튼과 입력 필터를 시험합니다. |
| Toy Animation · 장난감 애니메이션 | F2 | 태엽 로봇의 속도를 조절합니다. |
| About · 정보 | F3 | 본문 안에서 이미지를 끌어 보세요. |
| Demos · 데모 | 삼각형이 있는 행 클릭 | 하위 메뉴를 펼치거나 접습니다. |
| Demos → List demo | F4 또는 `list` | 리스트뷰 데모를 엽니다. |
| Edit users · 사용자 편집 | `user` | 사용자 리스트뷰에서 프로필을 관리합니다. |
| Settings · 설정 | `settings` | 스킨과 표시 언어를 바꿉니다. |
| Quit · 종료 | `widget menu/menu_7` | 정보 페이지의 종료 버튼과 같은 확인 팝업을 엽니다. |

[WgtMenu::entries](../src/view/wgtmenu.cpp#L16)에서 `depth=1`인 행은 바로 위 그룹을 접으면 숨겨지고 포커스 순회에서도 빠집니다.
페이지 전환은 `WM_COMMAND`와 `CMD_PAGE_SHOW`로, 팝업은 `WM_APP_SHOW`와 팝업 번호로 요청합니다.

방향키나 Tab, Shift+Tab으로 포커스를 옮기고 Enter나 Space로 실행하세요.
Home은 현재 페이지의 메뉴 행으로 돌아갑니다.
팝업이 열리면 키 입력은 팝업으로 전달됩니다.
제목을 끌어 팝업을 옮겨 보세요.
패널 뒤 화면이 약 5% 비칩니다.

**Esc**는 열린 팝업을 닫거나 임시 입력 필터를 해제합니다.
둘 다 없으면 앱이 바로 종료됩니다.

## 4. 위젯과 애니메이션 조작하기

### 입력 필터를 켜기 전과 후 비교하기

F1을 누르고 마우스를 움직이거나 화면을 터치하세요.
포인터를 따라다니는 원은 마지막 입력 후 약 1초 안에 사라집니다.

1. `+`를 짧게 한 번 누르면 카운터가 1 올라갑니다.
   1절에 이어 실습하시면 41에서 42로, 앱을 새로 시작하셨다면 40에서 41로 바뀝니다.
   길게 누르면 자동 반복됩니다.
2. **터치 영역**에서 작은 버튼과 점선 사이를 눌러 보세요.
   입력 횟수가 올라갑니다.
   [setSelect(ExBox)](../src/view/wgtpages.cpp#L377)로 입력 영역을 `layout()`에서 정한 버튼 크기보다 넓혔기 때문입니다.
3. **입력 필터 설치**를 누르고 다시 `+`를 누르세요.
   창 기준 좌표만 표시되고 카운터는 그대로입니다.
4. **입력 필터 해제**나 Esc로 복원하세요.
   페이지를 바꾸거나 팝업을 열어도 [필터](../src/view/wgtpages.cpp#L255)가 해제됩니다.

`widget PageWidgets/hit_target`은 입력 횟수를 올리고 `widget PageWidgets/input_filter`는 필터를 켜거나 끕니다.
[3장](03-widget-events-focus.md)에서 이름 명령과 좌표 입력을 비교합니다.

### 태엽 로봇의 재생 상태 확인하기

![태엽 로봇이 20Hz로 틱당 6도씩 움직이고 무대 아래에 정지, 느리게, 빠르게 버튼이 보입니다.](img/05-04-animation.png)

F2를 누르고 **빠르게**를 한 번 누르면 틱당 6도가 8도로 바뀝니다.
**느리게**와 **빠르게**는 50ms마다 더하는 각도를 조절합니다.
다른 페이지에서는 [로봇 타이머](05-resources-timers.md)가 멈춥니다.
**정지**를 누르고 F1을 거쳐 F2로 돌아오면 **시작**을 누를 때까지 멈춰 있습니다.

## 5. 리스트뷰와 사용자 편집기 사용하기

### 스크롤과 선택 구분하기

F4로 리스트뷰 데모를 열고 첫 행 **01 시스템 정보** 위에서 휠을 아래로 한 눈금 굴려 보세요.

![리스트뷰에 04 화면 회전부터 10 유선 LAN 주소까지 일곱 행이 보이고 선택한 항목은 없습니다.](img/08-03-list-after.png)

첫 행이 **04 화면 회전**으로 바뀌어도 선택한 항목은 없습니다.
`WgtList`는 행 위젯 7개로 샘플 36개 중 `offset + 행 ID`에 해당하는 항목을 표시합니다.
스크롤하면 `offset`을 바꾸고 행과 스크롤 트랙만 다시 그립니다.

| 조작 | 결과 |
| --- | --- |
| 행을 누르기 / 끌기 | 누르면 선택하고 한 행 이상 끌면 선택을 바꾸지 않고 스크롤합니다. |
| [마우스 휠](08-custom-event-handler.md) | Windows와 X11에서 한 눈금에 세 행씩 이동합니다. |
| 트랙 누르기 / 손잡이 끌기 | 누른 위치로 건너뛰거나 손잡이를 따라 이동합니다. |
| 위·아래 버튼 | 한 행씩 이동하고 길게 누르면 반복합니다. 아래 버튼은 누른 채 끌 수도 있습니다. |
| 위·아래 방향키, PgUp/PgDn, Home/End | 선택을 옮기고 선택한 항목이 보이도록 스크롤합니다. |
| Tab, 좌우 방향키 | 확인과 취소 사이에서 포커스를 옮깁니다. Enter나 Space로 실행하세요. |

항목을 골라 확인하면 `WgtListPopup::askModal()`이 선택한 인덱스를 반환합니다.
선택 없이 확인하거나 취소하면 `-1`을 반환합니다.
결과는 상태 바에서 확인하세요.

### 사용자 이름 입력과 두 단계 저장

**사용자 편집** 메뉴에서 **추가**를 누르세요.
사용자 리스트뷰 위에 편집기가 열립니다.
F6을 한 번 누르고 화면 자판에서 ㅎ, ㅏ, ㄴ, ㄱ, ㅡ, ㄹ을 차례로 눌러 보세요.

![사용자 리스트뷰 위에 열린 편집기에서 두벌식으로 ‘한글’을 입력한 모습입니다.](img/06-03-user-edit.png)

그림처럼 ‘한글’이 표시됩니다.
이름은 영문, 숫자, 한글 등 최대 32자입니다.
역할 버튼으로 운영자(Operator)와 관찰자(Observer)를 전환합니다.

| F6으로 바꾸는 모드 | 입력 방법 |
| --- | --- |
| English | 일반 영문 자판으로 입력합니다. |
| 두벌식 | X11 키보드에서는 `gksrmf`로 ‘한글’을 입력합니다. Shift로 된소리와 ㅒ, ㅖ를 입력합니다. |
| 천지인 | ㅣ, ㆍ, ㅡ로 모음을 조합합니다. 같은 자음 키를 빠르게 다시 누르면 자음이 바뀝니다. X11의 숫자 키 1~9와 0도 사용할 수 있습니다. **확정**으로 조합을 마칩니다. |

Windows의 물리 키보드 입력(`WM_CHAR`)은 시스템 코드 페이지의 영향을 받습니다.
한글은 화면 자판으로 입력하세요.
Tab과 Shift+Tab으로 필드와 버튼을 옮겨 다니세요.
Backspace는 조합 중인 자모부터 지웁니다.

1. 편집기에서 **저장**하면 새 행이 생깁니다.
   취소나 Esc는 해당 프로필의 편집만 버립니다.
2. 사용자 리스트뷰에서 최대 100명을 관리합니다.
   행을 선택해 **편집**하거나 **삭제**하세요.
3. 사용자 리스트뷰에서 **저장**하면 `appdemo2.ini`에 UTF-8로 기록됩니다.
   취소나 Esc는 이번 변경을 모두 버립니다.

이전 형식의 단일 프로필은 첫 행에 표시되며 그대로 저장해도 여러 사용자용 형식으로 바뀝니다.
다른 인스턴스와의 저장 충돌이 상태 바에 표시되면 사용자 리스트뷰를 다시 열고 최신 데이터에서 편집하세요.
[6장](06-filters-and-modals.md)에서 두 단계의 저장과 충돌 처리 과정을 확인할 수 있습니다.

## 6. 명령으로 화면 조작하기

Linux x86-64의 X11 환경에서 `extk-1.2/appdemo2`로 이동하세요.

```sh
printf '%s\n' 'page 2' 'capture about.png' 'quit' |
    ../out/appdemo2_x11_x64.bin
```

표준 입력(`stdin`)으로 정보 페이지 열기, 캡처, 종료를 요청했습니다.
기존 파일을 덮어쓰지 않으므로 `about.png`가 이미 있으면 `capture` 명령에 다른 파일 이름을 지정하세요.
**앱을 시작한 터미널**에서 `capture: saved about.png`를 확인하고 파일을 열어 보세요.

![Linux FIFO, Windows 명명 파이프와 표준 입력에서 읽은 명령을 타이머가 한 줄씩 꺼내 콜백이나 GUI 메시지 큐로 전달하는 과정](img/07-01-command-queue.svg)

[WatchApp::read_commands()](../src/watch.cpp#L79)는 줄바꿈까지 읽은 명령을 `pending_commands`에 넣습니다.
타이머는 [GUI 메시지 큐의 여유를 확인](../src/watch.cpp#L114)하고 한 번에 한 줄씩 실행합니다.
팝업을 여는 `click` 다음 줄에 `capture`를 쓰면 GUI가 클릭을 처리한 뒤 열린 팝업까지 저장합니다.

### 실행 중인 앱에 연결하기

Linux에서 앱을 열어 둔 뒤 다른 터미널에서 설정 창을 열고 캡처한 뒤 닫아 보세요.

```sh
if [ -p /tmp/appdemo2.fifo ]; then
    printf '%s\n' 'settings' 'capture settings view.png' 'key esc' > /tmp/appdemo2.fifo
fi
```

`-p`로 FIFO인지 확인하세요.
경로가 없을 때 `>`로 바로 쓰면 일반 파일이 생겨 FIFO 생성을 막습니다.
읽는 앱이 없으면 쓰기가 대기할 수 있습니다.

Windows에서는 다른 PowerShell 창에서 앱의 프로젝트 폴더로 이동하세요.
[appdemo2ctl.ps1](../../build-vs2022/appdemo2/appdemo2ctl.ps1)은 여러 줄을 명명 파이프 `\\.\pipe\appdemo2`에 한 번에 보냅니다.

```powershell
.\appdemo2ctl.ps1 'page 1' 'capture anim.png'
```

스크립트 실행이 제한되면 `cmd.exe`에서 아래 예제 중 하나를 사용하세요.
첫 줄의 `1`과 `>` 사이에는 공백을 넣어야 숫자가 페이지 인자로 전달됩니다.
명령 파일은 BOM 없는 UTF-8로 저장하세요.

```bat
rem 실행 중인 앱에 한 줄 보내기
echo page 1 > \\.\pipe\appdemo2

rem 명령 파일을 읽는 새 앱 실행
x64\Debug\appdemo2.exe < stdin-test.actions

rem 여러 줄을 새 앱으로 전달
(echo page 2 & echo capture about.png & echo quit) | x64\Debug\appdemo2.exe
```

FIFO와 명명 파이프는 각각 한 인스턴스만 사용할 수 있습니다.
추가 앱은 표준 입력으로 제어하세요.
응답은 앱의 표준 출력에 기록됩니다.
앱을 종료하면 만든 FIFO와 명명 파이프도 사라집니다.

### 명령 선택하기

| 명령 | 확인할 동작 |
| --- | --- |
| `help` | 사용 가능한 명령을 출력합니다. |
| `page <n>` | 0 위젯, 1 장난감 애니메이션, 2 정보 페이지로 이동합니다. |
| `about`, `list` | 정보 대화상자 또는 리스트뷰 데모를 엽니다. |
| `user`, `settings` | 사용자 리스트뷰 또는 스킨·언어 설정을 엽니다. |
| `capture <경로>` | 현재 창의 캔버스를 새 PNG로 저장합니다. |
| `enum` | 위젯 이름과 부모 기준 위치, 크기를 출력합니다. |
| `widget [activate] <경로>` | 위젯의 활성화 콜백을 호출합니다. |
| `widget focus <경로>` | 해당 위젯으로 키보드 포커스를 옮깁니다. |
| `key <이름 또는 숫자>` | 창의 키 처리기로 합성 입력을 보냅니다. |
| `click <x> <y>` | 같은 좌표에서 누르고 뗍니다. |
| `drag <x1> <y1> <x2> <y2>` | 시작점에서 누르고 8회 이동한 뒤 끝점에서 뗍니다. |
| `quit`, `halt` | `quit`은 `WM_QUIT`으로 정상 종료를 요청하고 `halt`는 watch에 즉시 중단을 요청합니다. |

[키 이름](../src/appdemo2.cpp#L225)은 `up`, `down`, `left`, `right`, `tab`, `shift+tab`, `home`, `end`, `pgup`, `pgdn`, `backspace`, `delete`, `enter`, `space`, `esc`, `f1`~`f4`, `f6`입니다.
10진수로 `key 115`를 보내도 `key f4`와 같습니다.

### 좌표로 리스트뷰 조작하기

창의 클라이언트 영역 왼쪽 위가 `(0, 0)`입니다.
기본 800×480 창에서 다음 명령을 보내면 리스트뷰를 위로 훑고 마지막 항목을 선택한 뒤 확정합니다.
상태 바에서 `36`으로 시작하는 항목을 확인하세요.

```sh
[ -p /tmp/appdemo2.fifo ] &&
    printf '%s\n' 'list' 'drag 362 280 362 100' 'key end' 'key enter' > /tmp/appdemo2.fifo
```

`click`과 `drag`는 창 좌표로 [포인터 메시지](../src/message.cpp#L213)를 만들므로 evdev 좌표 보정을 거치지 않습니다.
합성 드래그는 이동 제한을 해제해 여덟 표본을 모두 보냅니다.

### 이름으로 스킨과 언어 바꾸기

`enum`에서 확인한 위젯 이름을 `/`로 이어 경로를 만듭니다.
트리 전체에서 유일한 이름은 단독으로도 쓸 수 있습니다.
[위젯 명령 처리기](../src/widgetcommand.cpp#L148)는 현재 보이고 사용할 수 있는 위젯을 찾습니다.
모달이 열리면 맨 앞 팝업 안에서만 조작하세요.

아래 네 줄을 `settings.actions`로 저장하세요.
실행하면 작업 디렉터리의 `appdemo2.ini`에 주간 스킨과 한국어 설정이 반영됩니다.

```text
widget menu/menu_6
widget WgtSettings/settings_day
widget WgtSettings/settings_korean
widget WgtSettings/settings_save
```

Linux에서는 두 방법 중 하나로 실행하고 한국어 메뉴를 확인하세요.

```sh
# 실행 중인 앱
[ -p /tmp/appdemo2.fifo ] && cat settings.actions > /tmp/appdemo2.fifo
# 새 앱
../out/appdemo2_x11_x64.bin < settings.actions
```

Windows에서는 위 네 줄을 프로젝트 폴더에 저장하세요.
PowerShell의 `Set-Content -Encoding ascii`로 만들어도 됩니다.

```powershell
Get-Content -Encoding utf8 settings.actions | .\appdemo2ctl.ps1
# 또는 새 앱
cmd.exe /d /c 'x64\Debug\appdemo2.exe < settings.actions'
```

### 캡처와 로그 확인하기

[LcdOut::capturePng()](../src/lcdout.cpp#L388)는 `window.flush()`로 그리기를 반영하고 현재 캔버스 크기로 저장합니다.
`capture settings view.png`처럼 경로에 공백이 있어도 그대로 적으세요.
상대 경로는 앱의 작업 디렉터리가 기준입니다.
기존 파일이 있으면 표준 오류로 알리고 다음 명령을 처리하므로 저장 메시지와 새 파일을 함께 확인하세요.

| 로그 명령 | 출력 또는 설정 |
| --- | --- |
| `dp` 또는 `dprint` | 전체 상세도와 항목별 레벨을 조회합니다. |
| `dp <level>` | 현재 실행의 `dprint_verbose`를 변경합니다. |
| `dp evt [level]`, `dp fps [level]` | Debug에서 입력 이벤트와 화면 전송 영역을 각각 확인합니다. |
| `dp msg [level]` | 앱 정의 메시지와 `WM_COMMAND`의 번호, `wParam`, `lParam`을 봅니다. |
| `dp cbtrk [level]` | 창 필터, 핸들러와 위젯 콜백의 함수 이름, 대상과 호출 유형을 봅니다. |

`help`, `enum`, `dp` 조회와 메시지·콜백 추적은 Debug와 Release에서 모두 지원합니다.
로그 레벨의 절댓값이 전체 상세도 이하면 출력합니다.
기본 상세도는 Debug 3, Release 0이며 항목별 기본 레벨은 9입니다.
`dp msg`처럼 항목만 쓰면 레벨이 0이 됩니다.
항목별 변경은 정상 종료 시 INI에 저장되므로 실습 후 원래 값으로 돌려놓으세요.
버튼 자동 반복 시 원래 입력 메시지의 수명이 끝날 수 있어 콜백 추적 중에는 길게 누르지 마세요.

## 7. 입력 녹화와 재생

### 리스트뷰 선택 과정 녹화하기

Linux X11과 fb0에서 `--record FILE`로 시작하면 [창 필터에 도착한 입력](../src/inputrecording.cpp#L139)을 새 파일에 기록합니다.
X11 마우스의 왼쪽 버튼·이동·휠, 키와 문자, fb0 터치와 명령으로 합성한 `key`·`click`·`drag`가 대상입니다.
기존 파일을 덮어쓰지 않으므로 `demo.inputs`가 없는 곳에서 시작하세요.

```sh
printf '%s\n' 'key f4' 'key end' 'key enter' 'quit' |
    ../out/appdemo2_x11_x64.bin --record demo.inputs
cat demo.inputs
../out/appdemo2_x11_x64.bin --replay demo.inputs
```

`appdemo2-input-v1` 헤더 아래에 첫 입력부터의 경과 시간(ms), 이벤트 종류, 두 매개변수, 창 좌표와 플래그가 기록됩니다.
직접 녹화할 때는 실행 파일에 `--record demo.inputs`만 붙여 실행하고 창을 닫거나 FIFO로 `quit`을 보내세요.

### 재생 결과 확인하기

`--replay FILE`은 원래 순서와 시간 간격에 맞춰 입력을 한 건씩 보냅니다.
리스트뷰에서 End와 Enter로 확정한 `36`번 항목을 상태 바에서 확인하세요.
`quit`은 녹화되지 않아 창이 열려 있습니다.
앱을 닫는 키를 녹화했다면 재생 중에도 종료됩니다.

좌표 입력은 같은 창 크기와 초기 화면에서 재생하세요.
`list`, `page`, `widget`처럼 동작을 직접 요청하는 명령은 `settings.actions`처럼 별도 파일에 보관하세요.
명령 처리와 녹화 형식은 [7장](07-command-automation.md)에서 다룹니다.

## 8. 부분 갱신과 반투명 팝업의 비용

설정 팝업 뒤에서 시계가 바뀌면 창 전체를 다시 그릴까요? **다시 그리는 영역**과 **화면에 전송하는 사각형**을 비교해 보세요.

![1142×622 창에서 시계와 상태 표시를 그리는 면적은 2.42%이고 두 영역을 감싼 X11 전송 사각형은 24.52%입니다.](img/04-03-damage.svg)

[시계와 상태 표시](../src/view/wndmain.cpp#L205)는 창의 오른쪽 위와 아래에 있습니다.
두 곳을 그리는 면적은 200×44 + 280×30으로 17,200픽셀입니다.
X11에는 두 곳 사이를 포함해 280×622, 총 174,160픽셀을 보냅니다.

### 반투명 위젯은 어디까지 다시 그릴까요?

[불투명도](../src/res.cpp#L86)는 팝업 패널이 95%, 바깥의 어두운 배경이 55%입니다.
[패널 자리](../src/view/drawing.cpp#L109)에는 어두운 배경을 칠하지 않고 패널을 바로 합성합니다.
리스트뷰의 선택 행과 About 이미지에도 알파를 적용합니다.
합성 범위는 다음과 같이 정합니다.

1. [`ExWidget::damage()`](../../libex2/exwidget.cpp#L518)는 위젯의 가시 영역을 캔버스 갱신 영역에 합칩니다.
   배치나 표시 상태가 바뀌면 [컬링 단계](../../libex2/exrender.cpp#L114)에서 변경 전후 영역을 반영하고, 앞 위젯의 [불투명 영역](../../libex2/exwidget.cpp#L589)을 뒤 위젯의 가시 영역에서 뺍니다.
2. [`ExRender`](../../libex2/exrender.cpp#L207)는 일반 위젯의 가시 영역과 갱신 영역이 겹치지 않으면 그리기 콜백을 건너뜁니다.
   [`ExCairo`](../../libex2/excairo.cpp#L1276)는 콜백에 전달된 사각형들로 [`cairo_clip()`](https://www.cairographics.org/manual/cairo-cairo-t.html#cairo-clip)을 설정합니다.
   그 안에서만 반투명 위젯과 아래 레이어를 합성합니다.
3. Linux의 [`LcdOut::onFlush()`](../src/lcdout.cpp#L195)는 갱신 영역을 감싼 사각형을 X11에서는 [`XPutImage()`](../src/lcdout.cpp#L54)로 보내고, fb0에서는 [매핑한 메모리에 복사합니다](../src/lcdout.cpp#L235).

팝업을 열거나 닫으면 창 전체의 어두운 배경이 바뀝니다.
[제목을 끌 때](../src/view/popupdrag.cpp#L89)도 [창 크기의 팝업 위젯](../src/view/wndmain.cpp#L163)을 재배치하므로 전체가 갱신될 수 있습니다.
[X11 노출 이벤트](../src/lcdout.cpp#L71)에서는 마지막 프레임 전체를 다시 보내기도 합니다.

Windows의 [`ExWindow::onExFlush()`](../../libex2/exwindow.cpp#L367)는 그리기 뒤 갱신 영역이 비어 [GDI 클립을 설정하지 않고](../../libex2/excanvas.cpp#L99) `SetDIBitsToDevice()`에 캔버스 전체 크기를 넘깁니다.
`dp fps` 로그는 그리기 뒤 남은 갱신 영역의 경계만 표시합니다.

### X11에서 한 번에 얼마나 그렸을까요?

두 측정 모두 extk 배포 저장소에 appdemo2를 추가하기 전에 진행했습니다.
첫 측정은 커서 표시 기능 추가 전의 Night 스킨 디버그 빌드를 별도 Xvfb에서 1142×622(710,324픽셀)로 실행했습니다.

- **그리기 면적**은 임시 빌드의 [`ExRender::render()`](../../libex2/exrender.cpp#L249)에서 그리기 직전 겹치지 않는 갱신 사각형들의 면적을 합산했습니다.
- **전송 면적**은 [`onFlush: clip` 로그](../src/lcdout.cpp#L220)의 너비와 높이를 곱했습니다.
  X11 디버그 빌드에서 FIFO나 표준 입력으로 `dp fps 0`을 보내 확인하세요.

| 동작 한 번 | 그리기 면적(px) | X11 전송 크기(px) |
| --- | ---: | ---: |
| 대기 중 시계·상태 표시 갱신 | 17,200 (2.42%) | 280×622 (24.52%) |
| 설정의 Day 버튼 위로 포인터 이동 | 6,400 (0.90%) | 160×40 (0.90%) |
| 반투명 리스트뷰 팝업에서 휠 한 번 | 106,776 (15.03%) | 476×231 (15.48%) |
| 토이 애니메이션 단독 프레임 | 339,648 (47.82%) | 928×366 (47.82%) |
| 설정 열기·닫기 또는 제목 드래그로 이동 | 710,324 (100%) | 1142×622 (100%) |

설정 팝업을 띄운 2.2초 동안 시계와 상태 표시는 두 번 갱신됐고 면적은 팝업이 없을 때와 같았습니다.
제목을 잡고 60ms 간격으로 네 지점을 지나자 매번 창 전체가 갱신됐습니다.

[토이 애니메이션](../src/view/wgtpages.cpp#L594)을 2.2초 동안 관찰하니 무대(`stage`)만 갱신한 프레임이 43회였습니다.
시계도 함께 바뀐 프레임에서는 갱신 영역의 합집합이 50.24%, 전송 경계가 83.71%였습니다.

### X11에서 CPU 사용률은 얼마나 달라졌을까요?

두 번째 측정은 **960×600** 창에서 진행했습니다.
전송 면적은 창 면적 대비 전송 한 건당 평균입니다.

| 항목 | 측정 조건 |
| --- | --- |
| 호스트 | `xmtlinux5`, Ryzen 5 7535U(x86-64) |
| 앱과 화면 | Cairo 1.18.0, 디버그 빌드(`-O0`), Xvfb 21.1.12, 1024×768×24 |
| 장면 | 팝업 대기는 `settings`, 애니메이션은 `page 1`, 함께 볼 때는 `page 1` 다음 `settings` |
| 측정 구간 | 장면 전환 후 0.8초를 기다리고 5초씩 3회 측정 |
| 전송 | `XPutImage()` 호출마다 너비와 높이 기록 |

CPU 사용률은 `/proc/<PID>/task/<TID>/schedstat`에서 스레드별 실행 시간 증가분을 더해 경과 시간으로 나눴습니다.
논리 CPU 한 개를 100%로 계산했습니다.
앱과 Xvfb는 각각 중앙값을, 합계는 매회 두 사용률을 더한 뒤 중앙값과 범위(최소–최대)를 구했습니다.

| 장면 | 앱 CPU | Xvfb CPU | 합계 CPU (범위) | 평균 전송 면적 |
| --- | ---: | ---: | ---: | ---: |
| 95% 설정 팝업 대기 | 0.11% | 0.06% | **0.18%** (0.16–0.18%) | 29.17% |
| 애니메이션만 재생 | 3.49% | 1.62% | **5.11%** (5.11–5.13%) | 43.82% |
| 애니메이션 + 95% 패널, 부분 갱신 | 4.57% | 1.59% | **6.15%** (5.86–6.32%) | 43.82% |
| 애니메이션 + 100% 패널, 부분 갱신 | 4.48% | 1.60% | **6.03%** (5.98–6.17%) | 43.82% |
| 애니메이션 + 95% 패널, 전체 갱신 | 7.01% | 2.83% | **9.84%** (9.81–9.90%) | 96.63% |

- **갱신 범위**를 비교하려고 [애니메이션 타이머](../src/view/wgtpages.cpp#L597)의 `stage.damage()`를 `getWindow()->damage()`로 바꿔 매 틱마다 창 전체를 갱신했습니다.
  애니메이션 장면은 각각 5초 동안 105회 전송했고 전체 갱신 조건에서는 100회가 창 전체였습니다.
  같은 95% 패널에서 부분 갱신으로 평균 전송 면적은 **약 55%**, 합계 CPU 중앙값은 **약 37%** 줄었습니다.
- **불투명도**는 [`modal_pane.a`](../src/res.cpp#L88)만 95%에서 100%로 바꾸고 바깥 배경은 55%로 유지했습니다.
  부분 갱신에서 평균 전송 면적은 둘 다 43.82%이고 합계 CPU 측정 범위가 겹쳐 성능 차이를 단정하기 어렵습니다.

CPU 비교는 위 X11 환경의 앱과 Xvfb 프로세스에 한정됩니다.
출력 경로별 차이는 [4장](04-rendering-damage.md)을 참고하세요.

## 9. 소스에서 확인할 libex2 사용 패턴

### 그리기와 출력

- [`ExDrawFunc(this, &C::onDraw)`](../../libex2/excallback.h#L141)에서 `onDraw`의 두 번째 인자는 `const ExWgtRes*` 또는 `ExWgtRes*`입니다.
  콜백마다 `ExCairo` 하나를 만들면 생성자가 `cairo_save()`, 소멸자가 `cairo_restore()`를 호출합니다.
- Linux의 `flushFunc`에서는 `render()` 전에 `!updateRgn->empty()` 또는 `Ex_Rebuild | Ex_Exposed | Ex_Damaged` 플래그로 갱신 여부를 확인합니다.
  컬링으로 영역이 커질 수 있고 그리기 뒤에는 사각형 수만 0이 됩니다.
  전송 범위는 렌더링 뒤 `updateRgn->extent`를 화면 경계로 잘라 구합니다.
- [X11 이벤트 감시](../src/appdemo2.cpp#L485)는 메인 창을 만든 뒤 같은 `WatchApp`에 등록합니다.
  `Expose`를 `WM_PAINT`로 전달하면 `paintFunc`가 마지막 프레임을 다시 보냅니다.

### 콜백과 메시지 수명

- `addListener(this, &C::m, type)`에는 `uint32 m(W*, ExCbInfo*)` 형태의 함수를 등록합니다.
  계속 처리, 중단, 등록 해제에 각각 `Ex_Continue`, `Ex_Break`, `Ex_Remove`를 씁니다.
- 창 메시지는 `addFilter()`와 `addHandler()`로 처리합니다.
  `WM_SIZE`는 크기가 바뀔 때만 재배치하므로 [`WM_CREATE` 필터](../src/view/wndmain.cpp#L683)에서 `window->layout(ar)`로 처음 배치하고 `Ex_Break | Ex_Remove`를 반환합니다.
- [`Ex_CbButRepeat`](../../libex2/exwindow.cpp#L447)에서는 이전 메시지의 수명이 끝났을 수 있으므로 **`cbinfo->exmsg`를 역참조하지 마세요.**
- [evdev](../src/watch.cpp#L446)는 원시 좌표와 접촉 상태를 유지하다가 `SYN_REPORT`에서 좌표를 보정합니다.
  필드를 채운 뒤 `ExEmitMessage(&em)`를 호출하면 큐에 메시지를 복사하고 GUI watch를 깨웁니다.

### 드래그와 타이머

- 리스트뷰의 행과 스크롤 바는 `Ex_CbButPress`에서 `setCapture(widget)`로 위젯 밖의 이동과 놓기까지 받습니다.
  `Ex_CbButRelease`에서 `setCapture(nullptr)`로 해제합니다.
  손잡이 그리기와 끌기에는 같은 [`scrollThumbRect()`](../src/view/wgtlist.cpp#L57)를 써서 위치가 어긋나지 않게 합니다.
- [모달 제목 드래그](../src/view/popupdrag.cpp#L115)도 포인터를 캡처합니다.
  패널과 자식 위젯을 함께 옮기고, 창 크기가 바뀌면 패널이 창을 벗어나지 않도록 위치를 다시 제한합니다.
- `ExTimer::init(nullptr, this, &C::onTimer)`의 `nullptr`은 [`exWatchLast`](../../libex2/extimer.h#L44)를 선택합니다.
  appdemo2에서는 `ExInitProcess`가 지정한 GUI watch입니다.
- [커서 표시](../src/view/cursorfeedback.cpp#L90)는 포인터 메시지를 관찰한 뒤 원래 처리로 넘깁니다.
  `ExTimer`로 약 650ms 유지하고 약 350ms 동안 알파를 낮춥니다.
  이동에는 `setPos()`, 페이드에는 `damage()`를 씁니다.
- [위젯 페이지의 임시 입력 필터](../src/view/wgtpages.cpp#L297)는 `ExWindow::addFilter()`로 설치하고 `removeFilter()`로 해제합니다.
  녹화와 커서 표시가 임시 필터보다 먼저 입력을 관찰합니다.

### 기능별 소스 파일 찾기

한글 레이블이나 색상을 바꾸려면 `res.cpp`의 `Res::Strings`와 `Res::Colors`를 살펴보세요.
화면을 그릴 때는 현재 언어와 스킨에 맞는 `res.s`와 `res.c`를 참조합니다.

```text
appdemo2/
  Makefile              빌드 규칙 (mkcore/config.mk, mkcore/depend.mk 사용)
  doc/                  유형별 libex2 API 사용 패턴과 흐름도
  deploy-remote-arm.sh  타깃 보드에 실행 파일과 리소스를 배포한 뒤 gdbserver 실행
  deploy-local-x86.sh   호스트에서 실행 중인 인스턴스 정리
  .vscode/              빌드 태스크, GDB 설정, IntelliSense 설정
  src/
    appdemo2.h/.cpp     앱 식별 매크로, 시그널 핸들러, 기동/종료, 실행 옵션과 명령
    env.h/.cpp          전역 환경값(Env), ini 로드/저장
    res.h/.cpp          폰트/색/이미지/문자열 리소스
    message.h/.cpp      WM_COMMAND id, 사용자 콜백 타입, 터치 보정, 입력 메시지 발행
    watch.h/.cpp        WatchApp(gui watch), X11·evdev·명령 입력 처리
    inputrecording.h/.cpp 입력 이벤트 녹화 파일과 타이머 기반 재생
    widgetcommand.h/.cpp 위젯 이름으로 활성화 및 포커스 명령 실행
    lcdout.h/.cpp       캔버스 출력과 PNG 캡처, 창 크기 변경 시 캔버스 교체
    osal/osal.h         플랫폼 헤더 묶음과 Windows용 POSIX 대체 정의
    view/
      cursorfeedback.h/.cpp 포인터 위치 표시와 타이머 페이드
      drawing.h/.cpp      공통 그리기 도우미(패널, 버튼, 메뉴 항목, 리스트뷰 행,
                          스크롤 바, 텍스트, 게이지)
      hangulinput.h/.cpp  두벌식·천지인 입력과 한글 조합
      popupdrag.h/.cpp    모달 제목 드래그와 화면 안에서의 위치 제한
      wgtbutton.h/.cpp    WgtButton (Ex_Selectable / Ex_AutoHighlight / Ex_FocusRender)
      wgtmenu.h/.cpp      WgtMenu, 표로 정의한 2단 메뉴
      wgtlist.h/.cpp      WgtList, 스크롤 가능한 리스트뷰
      wgtlistpopup.h/.cpp WgtListPopup, 리스트뷰를 담은 모달 대화상자
      wgtpages.h/.cpp     본문 페이지 3개 (위젯, 애니메이션, 정보)
      wgtpopup.h/.cpp     모달 메시지 상자 (ExModalBlock / ExModalUnblock)
      wgtsettings.h/.cpp  스킨과 언어를 선택하는 모달 대화상자
      wgtuseredit.h/.cpp  이름과 역할을 편집하는 모달 대화상자
      wgtuserlistpopup.h/.cpp 사용자 프로필 리스트뷰와 추가·편집·삭제
      wndmain.h/.cpp      메인 윈도우, 레이아웃, 포커스 이동, 메시지 필터/핸들러
```

[appdemo2 실행 안내](../README.md) · [목차](README.md) · [다음 · 프로그램 시작과 입력 메시지](01-app-lifecycle-and-input.md)
