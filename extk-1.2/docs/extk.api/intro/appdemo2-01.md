# [appdemo2-01] 소개와 사용법

[전체 목록](README.md) · [게시글 08](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=8)

## 개요

**appdemo2**는 `appdemo`의 장치 처리 구조를 바탕으로 만든 libex2와 libextk의 GUI 예제입니다.
버튼을 눌러 카운터를 바꿔 보고, 리스트뷰에서 항목을 선택하는 과정을 녹화해 다시 재생해 보겠습니다.

![야간 스킨과 한국어를 적용한 위젯 페이지입니다. 왼쪽은 메뉴, 오른쪽은 카운터와 입력 실습 영역이며 아래에는 상태 바가 있습니다.](img/appdemo2-04-01-main.png)

작업 폴더에 `appdemo2.ini`가 없으면 **영어 메뉴와 야간 스킨**으로 시작합니다.
위 그림처럼 한국어로 바꾸려면 [3절의 설정 방법](#주간-스킨과-한국어-적용하기)을 따라 해주세요.
위젯이 입력을 받아 화면을 그리기까지의 흐름은 [libex2 API 사용 패턴 목차](appdemo2-02.md)에서 이어서 살펴볼 수 있습니다.

**핵심 요약**

- `appdemo2`는 libex2와 libextk로 만든 GUI 예제로, 같은 소스를 Linux X11·fb0와 Windows에서 빌드합니다.
- 메뉴와 키보드로 화면을 이동하며 버튼과 애니메이션, 리스트뷰, 사용자 편집기를 조작할 수 있습니다.
- 화면은 명령으로도 조작하고 PNG로 캡처할 수 있으며, `--record`와 `--replay`로 입력을 녹화해 재생할 수 있습니다.

- **설치와 첫 실행** · [카운터 확인](#1-첫-화면에서-카운터-확인하기) · [플랫폼별 빌드와 실행](#2-플랫폼별-빌드와-실행)
- **화면 조작** · [메뉴와 키보드](#3-메뉴와-키보드로-화면-이동하기) · [위젯과 애니메이션](#4-위젯과-애니메이션-조작하기) · [리스트뷰와 사용자 편집기](#5-리스트뷰와-사용자-편집기-사용하기)
- **자동화** · [명령으로 화면 조작하기](#6-명령으로-화면-조작하기) · [입력 녹화와 재생](#7-입력-녹화와-재생)
- **성능과 구현** · [부분 갱신과 반투명 팝업의 비용](#8-부분-갱신과-반투명-팝업의-비용) · [libex2 사용 패턴](#9-소스에서-확인할-libex2-사용-패턴) · [소스 파일 찾기](#기능별-소스-파일-찾기)

## 1. 첫 화면에서 카운터 확인하기

Linux x86-64의 X11 데스크톱에서 저장소를 내려받은 폴더로 이동해주세요.
C++17 컴파일러와 Make, X11, Cairo, GTK 3, ICU, HarfBuzz 등의 개발 패키지가 설치된 환경에서 다음 세 줄로 시작할 수 있습니다.

```sh
cd extk-1.2/appdemo2
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

1. 왼쪽에서 **Widgets**를 선택하거나 F1을 눌러주세요.
   카운터의 초기값은 40입니다.
2. **+** 버튼을 짧게 한 번 눌러주세요.
   값이 41로 바뀌고 게이지가 조금 길어집니다.
   길게 누르면 값이 계속 올라갑니다.
3. F2를 눌러 태엽 로봇을 확인하고, F4로 리스트뷰를 열어주세요.
   Esc로 팝업을 닫고 F1로 돌아와주세요.

![영어로 표시한 위젯 페이지에서 더하기 버튼을 한 번 누른 뒤 카운터가 41로 바뀌었습니다.](img/appdemo2-02-02-counter.png)

시계는 오른쪽 위에, 상태 바는 윈도우 아래에 있습니다.
버튼을 누른 뒤 입력이 전달되는 과정은 [03편 프로그램 시작과 입력 메시지](appdemo2-03.md)에서, 화면 구성과 크기 조절은 [04편 위젯 트리와 레이아웃](appdemo2-04.md)에서 확인해주세요.

## 2. 플랫폼별 빌드와 실행

### Windows에서 시작하기

배포판에는 **Visual Studio 2022·2026** 솔루션이 있습니다. 솔루션이 없는 환경에서는 아래 **MSYS2 MINGW64** 명령으로 빌드해주세요.

#### Visual Studio로 배포판 실행하기

[Windows 빌드 안내](../../../appdemo2/README.md#windows에서-빌드하기)에 따라 `extk-1.2`의 `build-vs2022\extk-1.2-x64.sln` 또는 `build-vs2026\extk-1.2-vs2026.sln`을 열어주세요.
`appdemo2`를 시작 프로젝트로 지정하고 `Debug | x64`를 선택한 뒤 F5를 눌러주세요.

기본 설정인 `ExtkUseHarfBuzz=false`에서는 Windows 10 버전 1903 이상의 내장 ICU로 글자 경계와 NFC 정규화를 처리하고 Cairo로 글자를 배치합니다.
Windows SDK의 `icu.h`와 `icu.lib`가 필요합니다. FreeType 글꼴에 HarfBuzz를 사용하려면 FreeType을 지원하는 HarfBuzz와 ICU의 x64 설치 경로를 `EXTK_TEXT_ROOT`로 지정하고 MSBuild에 `/p:ExtkUseHarfBuzz=true`를 추가해주세요.

#### MSYS2 MINGW64에서 빌드하기

MSYS2에서는 [공통 빌드 설정](../../../mkcore/extk-win32.mk)에 따라 HarfBuzz와 ICU가 모두 필요합니다.
POSIX 스레드를 지원하는 C++17 컴파일러와 GNU Make, `pkg-config`를 준비해주세요. 같은 MINGW64 환경의 DLL을 `PATH`에서 찾을 수 있어야 합니다.
MINGW64 셸에서 `extk-1.2`로 이동해 다음 명령을 실행해주세요.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng harfbuzz icu-uc icu-i18n
make -C appdemo2 -f win32.mk
./out/dbg/appdemo2_win32_x64_a.exe
```

실행 후 F2를 눌러 태엽 로봇이 움직이는지 확인해주세요. F3에서는 [공용 리소스](../../../appdemo/res/)의 이미지와
[명령 파이프](appdemo2-09.md) 경로를 확인할 수 있습니다.

앱을 닫은 뒤 같은 셸에서 `make -C appdemo2 -f win32.mk test`를 실행하면 글자 배치와 입력기, 윈도우와 명령 파이프를 검사합니다.

### Linux에서 빌드 대상 고르기

다음 명령은 `extk-1.2/appdemo2/` 기준입니다. [Makefile](../../../appdemo2/Makefile)이 libextk와 libex2를 함께 빌드합니다.
기본 출력 경로는 `../out/dbg/`입니다. `make release` 또는 `RELEASE_BUILD=y`를 사용하면 `../out/rel/`에 최적화한 실행 파일이 생깁니다. `release` 타깃은 디버그 심벌도 제거합니다.

| 대상 | 빌드 명령 | 실행 파일 |
| --- | --- | --- |
| X11 | `make CONF_X11=y` | `appdemo2_x11_x64_a.bin` |
| fb0 | `make CONF_X11=n` | `appdemo2_fb0_x64_a.bin` |
| i.MX8 fb0 | `make CONF_SDK=MX8 CONF_X11=n` | `appdemo2_fb0_a64_a.bin` |
| 공유 X11 | `make CONF_X11=y LINK_LIBEX2_AR=n` | `appdemo2_x11_x64.bin` |

기본값인 `LINK_LIBEX2_AR=y`로 빌드하면 libextk와 libex2를 정적으로 연결하고 실행 파일 이름에 `_a`를 붙입니다. Linux와 i.MX8에서는 이 경우에도 ICU와 HarfBuzz가 필요합니다.
공유 빌드는 실행 파일 옆의 `libextk_x11_x64.so`와 `libex2_x11_x64.so`를 사용합니다.
X11은 키보드와 마우스 입력을, fb0는 evdev 터치 입력을 받습니다.

### Linux 패키지 설치하기

`make install`은 실행 파일과 나눔고딕 글꼴 두 개, 정보 페이지 이미지를 설치합니다. 공유 빌드에서는 두 공유 라이브러리도 함께 복사합니다.
다음은 x86-64의 X11 환경에서 설치한 뒤 실행하는 예입니다.

```sh
make install CONF_X11=y
(cd ../pkg/bin_x11_x64 && ./appdemo2_x11_x64_a.bin)
```

**i.MX8**용으로 교차 빌드할 때는 새 터미널에서 `extk-1.2/appdemo2/`로 이동해 SDK 환경을 적용해주세요. SDK 설치 경로는 환경에 맞게 바꿔주세요.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make install CONF_SDK=MX8 CONF_X11=n -j"$(nproc)"
```

`../pkg/bin_fb0_a64/`의 실행 파일과 `res/`를 보드로 복사한 다음 그 디렉터리에서 `./appdemo2_fb0_a64_a.bin`을 실행해주세요.

### 윈도우 크기와 설정 파일 확인하기

- **윈도우 크기**는 설정을 읽을 때 [640×360 이상으로 보정합니다](../../../appdemo2/src/env.cpp).
  윈도우 크기를 바꾸면 캔버스를 교체하고 페이지와 팝업을 다시 배치합니다.
  `fb0_rotate`는 프레임버퍼 출력에만 적용됩니다.
- **설정 파일**은 작업 폴더의 `appdemo2.ini`입니다.
  저장할 때 `appdemo2.ini.lock`을 잠그고 최신 파일에 변경분을 합친 뒤 임시 파일로 교체합니다.
  Linux에서는 `flock()`과 `rename()`, Windows에서는 `LockFileEx()`와 `MoveFileExW()`를 사용합니다.
  변경 없이 종료하면 파일이 유지됩니다.
- **글꼴과 이미지**는 `appdemo/res`를 재사용합니다.
  작업 폴더와 상위 경로의 `res` 및 `appdemo/res`를 [순서대로 검색합니다](../../../appdemo2/src/res.cpp). 찾지 못하면 실행 파일이 있는 폴더에서 [플랫폼별 후보 경로](appdemo2-07.md#글꼴과-이미지를-어디에서-찾을까요)를 확인합니다.
  이미지가 보이지 않으면 [리소스 경로](../../../appdemo2/src/res.cpp)부터 확인해주세요.

## 3. 메뉴와 키보드로 화면 이동하기

### 주간 스킨과 한국어 적용하기

기본 스킨은 Night(야간), 표시 언어는 English(영어)입니다.
왼쪽 **Settings**에서 **Day**와 **한국어**를 선택하고 **Save**를 눌러주세요.
저장에 성공하면 배경이 밝아지고 메뉴가 한국어로 바뀝니다.
작업 폴더의 `appdemo2.ini`에 스킨(`ui.theme`)과 언어(`ui.language`)가 기록됩니다.

첫 그림처럼 한국어 메뉴에 야간 스킨을 적용하려면 **설정**에서 **야간**을 선택하고 **저장**을 눌러주세요.
저장 대신 **취소**나 Esc를 누르면 주간 스킨이 유지됩니다.

### 페이지 전환과 팝업 열기

| 왼쪽 메뉴 | 단축키 또는 명령 | 화면에서 확인할 동작 |
| --- | --- | --- |
| Widgets · 위젯 | F1 | 버튼과 입력 필터를 시험합니다. |
| Toy Animation · 장난감 애니메이션 | F2 | 태엽 로봇의 속도를 조절합니다. |
| About · 정보 | F3 | 본문 안에서 이미지를 끌어보면 됩니다. |
| Demos · 데모 | 삼각형이 있는 행 클릭 | 하위 메뉴를 펼치거나 접습니다. |
| Demos → List demo | F4 또는 `list` | 리스트뷰 데모를 엽니다. |
| Edit users · 사용자 편집 | `user` | 사용자 리스트뷰에서 프로필을 관리합니다. |
| Settings · 설정 | `settings` | 스킨과 표시 언어를 바꿉니다. |
| Quit · 종료 | `widget menu/menu_7` | 정보 페이지의 종료 버튼과 같은 확인 팝업을 엽니다. |

[WgtMenu::entries](../../../appdemo2/src/view/wgtmenu.cpp)에서 `depth=1`인 행은 바로 위 그룹을 접으면 숨겨지고 포커스 순회에서도 빠집니다.
메뉴에서는 페이지 전환을 `WM_COMMAND`와 `CMD_PAGE_SHOW`로, 팝업을 `WM_APP_SHOW`와 팝업 번호로 요청합니다.
일반 화면에서 F1~F3을 누르면 [윈도우 필터](../../../appdemo2/src/view/wndmain.cpp)가 `showPage()`를, F4를 누르면 `openPopup(POPUP_LIST)`를 직접 호출합니다.

방향키나 Tab, Shift+Tab으로 포커스를 옮기고 Enter나 Space로 실행해주세요.
Home은 현재 페이지의 메뉴 행으로 돌아갑니다.
팝업이 열리면 키 입력은 팝업으로 전달됩니다.
제목을 끌어 팝업을 옮겨보면 됩니다.
패널 뒤 화면이 약 5% 비칩니다.

**Esc**는 열린 팝업을 닫거나 임시 입력 필터를 해제합니다.
둘 다 없으면 앱이 바로 종료됩니다.

## 4. 위젯과 애니메이션 조작하기

### 입력 필터를 켜기 전과 후 비교하기

F1을 누르고 마우스를 움직이거나 화면을 터치해주세요.
포인터를 따라다니는 원은 마지막 입력 후 약 1초 안에 사라집니다.

1. `+`를 짧게 한 번 누르면 카운터가 1 올라갑니다.
   1절에 이어 실습하면 41에서 42로, 앱을 새로 시작했다면 40에서 41로 바뀝니다.
   길게 누르면 자동 반복됩니다.
2. **터치 영역**에서 작은 버튼과 점선 사이를 눌러주세요.
   입력 횟수가 올라갑니다.
   [setSelect(ExBox)](../../../appdemo2/src/view/wgtpages.cpp)로 입력 영역을 `layout()`에서 정한 버튼 크기보다 넓혔기 때문입니다.
3. **입력 필터 설치**를 누르고 다시 `+`를 눌러주세요.
   윈도우 기준 좌표만 표시되고 카운터는 그대로입니다.
4. **입력 필터 해제**나 Esc로 복원해주세요.
   페이지를 바꾸거나 팝업을 열어도 [필터](../../../appdemo2/src/view/wgtpages.cpp)가 해제됩니다.

`widget PageWidgets/hit_target`은 입력 횟수를 올리고 `widget PageWidgets/input_filter`는 필터를 켜거나 끕니다.
[05편](appdemo2-05.md)에서 이름 명령과 좌표 입력을 비교합니다.

### 태엽 로봇의 재생 상태 확인하기

![태엽 로봇이 20Hz로 틱당 6도씩 움직이고 무대 아래에 정지, 느리게, 빠르게 버튼이 보입니다.](img/appdemo2-07-04-animation.png)

F2를 누르고 **빠르게**를 한 번 누르면 틱당 6도가 8도로 바뀝니다.
**느리게**와 **빠르게**는 50ms마다 더하는 각도를 조절합니다.
다른 페이지에서는 [로봇 타이머](appdemo2-07.md)가 멈춥니다.
**정지**를 누르고 F1을 거쳐 F2로 돌아오면 **시작**을 누를 때까지 멈춰 있습니다.

## 5. 리스트뷰와 사용자 편집기 사용하기

### 스크롤과 선택 구분하기

F4로 리스트뷰 데모를 열고 첫 행 **01 시스템 정보** 위에서 휠을 아래로 한 눈금 굴려보면 됩니다.

![리스트뷰에 04 화면 회전부터 10 유선 LAN 주소까지 일곱 행이 보이고 선택한 항목은 없습니다.](img/appdemo2-10-03-list-after.png)

첫 행이 **04 화면 회전**으로 바뀌어도 선택한 항목은 없습니다.
`WgtList`는 [EtListView](../../../libextk/etlistview.cpp)의 행 위젯 7개로 샘플 36개 중 `offset + 행 ID`에 해당하는 항목을 표시합니다.
스크롤하면 `offset`을 바꾸고 행과 스크롤 트랙만 다시 그립니다.

| 조작 | 결과 |
| --- | --- |
| 행을 누르기 / 끌기 | 같은 행에서 눌렀다 놓으면 그 항목을 선택합니다. 한 행 높이 이상 끌면 선택을 바꾸지 않고 스크롤합니다. |
| 마우스 휠 | X11과 Windows에서 한 눈금에 세 행씩 이동합니다. |
| 트랙 누르기 / 손잡이 끌기 | 누른 위치로 건너뛰거나 손잡이를 따라 이동합니다. |
| 위·아래 버튼 | 한 행씩 이동하고 길게 누르면 반복합니다. 아래 버튼은 누른 채 끌 수도 있습니다. |
| 위·아래 방향키, PgUp/PgDn, Home/End | 선택을 옮기고 선택한 항목이 보이도록 스크롤합니다. |
| Tab, 좌우 방향키 | 확인과 취소 사이에서 포커스를 옮깁니다. Enter나 Space로 실행해주세요. |

항목을 골라 확인하면 `WgtListPopup::askModal()`이 선택한 인덱스를 반환합니다.
선택 없이 확인하거나 취소하면 `-1`을 반환합니다.
결과는 상태 바에서 확인해주세요.

### 사용자 이름 입력과 두 단계 저장

**사용자 편집** 메뉴에서 **추가**를 눌러주세요.
사용자 리스트뷰 위에 편집기가 열립니다.
F6을 한 번 누르고 화면 자판에서 ㅎ, ㅏ, ㄴ, ㄱ, ㅡ, ㄹ을 차례로 눌러보면 됩니다.

![사용자 리스트뷰 위에 열린 편집기에서 두벌식으로 ‘한글’을 입력한 모습입니다.](img/appdemo2-08-03-user-edit.png)

그림처럼 ‘한글’이 표시됩니다.
이름에는 영문, 숫자, 한글 등을 최대 32개 유니코드 코드 포인트까지 입력할 수 있습니다.
역할 버튼으로 운영자(Operator)와 관찰자(Observer)를 전환합니다.

| F6으로 바꾸는 모드 | 입력 방법 |
| --- | --- |
| English | 일반 영문 자판으로 입력합니다. |
| 두벌식 | [공용 조합기](../../../libextk/ethangulinput.h)를 사용하며, 영문 키보드에서는 `gksrmf`로 ‘한글’을 입력합니다. Shift로 된소리와 ㅒ, ㅖ를 입력합니다. |
| 천지인 | ㅣ, ㆍ, ㅡ로 모음을 조합합니다. 같은 자음 키를 빠르게 다시 누르면 자음이 바뀝니다. X11의 숫자 키 1~9와 0도 사용할 수 있습니다. **확정**으로 조합을 마칩니다. |

Tab과 Shift+Tab으로 필드와 버튼을 옮겨 다녀주세요.
Backspace는 조합 중인 자모부터 지웁니다. 조합이 끝난 뒤에는 [ICU가 구분한 글자](appdemo2-08.md#5-두벌식으로-사용자-이름-입력하기) 단위로 지웁니다.

1. 편집기에서 **저장**하면 새 행이 생깁니다.
   취소나 Esc는 편집 중인 프로필의 변경만 버립니다.
2. 사용자 리스트뷰에서 최대 100명을 관리합니다.
   행을 선택해 **편집**하거나 **삭제**해주세요.
3. 사용자 리스트뷰에서 **저장**하면 `appdemo2.ini`에 UTF-8로 기록됩니다.
   취소나 Esc는 이번 변경을 모두 버립니다.

이전 형식의 단일 프로필은 첫 행에 표시되며 그대로 저장해도 여러 사용자용 형식으로 바뀝니다.
다른 인스턴스와의 저장 충돌이 상태 바에 표시되면 사용자 리스트뷰를 다시 열고 최신 데이터에서 편집해주세요.
[08편](appdemo2-08.md)에서 두 단계의 저장과 충돌 처리 과정을 확인할 수 있습니다.

## 6. 명령으로 화면 조작하기

Linux x86-64의 X11 환경에서 `extk-1.2/appdemo2`로 이동해주세요.

```sh
printf '%s\n' 'page 2' 'capture about.png' 'quit' |
    ../out/dbg/appdemo2_x11_x64_a.bin
```

표준 입력(`stdin`)으로 정보 페이지 열기, 캡처, 종료를 요청했습니다.
기존 파일을 덮어쓰지 않으므로 `about.png`가 이미 있으면 `capture` 명령에 다른 파일 이름을 지정해주세요.
**앱을 시작한 터미널**에서 `capture: saved about.png`를 확인하고 파일을 열어보면 됩니다.

![FIFO와 표준 입력에서 읽은 명령을 타이머가 한 줄씩 꺼내 콜백이나 GUI 메시지 큐로 전달하는 과정](img/appdemo2-09-01-command-queue.svg)

[WatchApp::read_commands()](../../../appdemo2/src/watch.cpp)는 줄바꿈까지 읽은 명령을 `pending_commands`에 넣습니다.
타이머는 [GUI 메시지 큐의 여유를 확인](../../../appdemo2/src/watch.cpp)하고 한 번에 한 줄씩 실행합니다.
팝업을 여는 `click` 다음 줄에 `capture`를 쓰면 GUI가 클릭을 처리한 뒤 열린 팝업까지 저장합니다.

### 실행 중인 앱에 연결하기

Linux에서 앱을 열어 둔 뒤 다른 터미널에서 설정 팝업을 열고 캡처한 뒤 닫아보면 됩니다.

```sh
if [ -p /tmp/appdemo2.fifo ]; then
    printf '%s\n' 'settings' 'capture settings view.png' 'key esc' > /tmp/appdemo2.fifo
fi
```

`-p`로 FIFO인지 확인해주세요.
경로가 없을 때 `>`로 바로 쓰면 일반 파일이 생겨 FIFO 생성을 막습니다.
읽는 앱이 없으면 쓰기가 대기할 수 있습니다.

FIFO는 한 인스턴스만 사용할 수 있습니다.
추가 앱은 표준 입력으로 제어해주세요.
응답은 앱의 표준 출력에 기록됩니다.
정상 종료하면 앱이 만든 FIFO도 사라집니다.

Windows에서는 [명명된 파이프로 명령 보내기](appdemo2-09.md#windows에서-명명된-파이프로-명령-보내기)를 참고해주세요. 명령을 여러 줄로 작성한 파일은 표준 입력으로 리디렉션할 수 있습니다.

### 명령 선택하기

| 명령 | 확인할 동작 |
| --- | --- |
| `help` | 사용 가능한 명령을 출력합니다. |
| `page <n>` | 0 위젯, 1 장난감 애니메이션, 2 정보 페이지로 이동합니다. |
| `about`, `list` | 정보 대화상자 또는 리스트뷰 데모를 엽니다. |
| `user`, `settings` | 사용자 리스트뷰 또는 스킨·언어 설정을 엽니다. |
| `capture <경로>` | 현재 윈도우의 캔버스를 새 PNG로 저장합니다. |
| `enum` | 위젯 이름과 부모 기준 위치, 크기를 출력합니다. |
| `widget [activate] <경로>` | 위젯의 활성화 콜백을 호출합니다. |
| `widget focus <경로>` | 지정한 위젯으로 키보드 포커스를 옮깁니다. |
| `key <이름 또는 숫자>` | 윈도우의 키 처리기로 합성 입력을 보냅니다. |
| `click <x> <y>` | 같은 좌표에서 누르고 뗍니다. |
| `drag <x1> <y1> <x2> <y2>` | 시작점에서 누르고 8회 이동한 뒤 끝점에서 뗍니다. |
| `quit`, `halt` | `quit`은 `WM_QUIT`으로 정상 종료를 요청하고 `halt`는 Watch에 즉시 중단을 요청합니다. |

[키 이름](../../../appdemo2/src/appdemo2.cpp)은 `up`, `down`, `left`, `right`, `tab`, `shift+tab`, `home`, `end`, `pgup`, `pgdn`, `backspace`, `delete`, `enter`, `space`, `esc`, `f1`~`f4`, `f6`입니다.
10진수로 `key 115`를 보내도 `key f4`와 같습니다.

### 좌표로 리스트뷰 조작하기

윈도우의 클라이언트 영역 왼쪽 위가 `(0, 0)`입니다.
기본 800×480 윈도우에서 다음 명령을 보내면 리스트뷰를 위로 훑고 마지막 항목을 선택한 뒤 확정합니다.
상태 바에서 `36`으로 시작하는 항목을 확인해주세요.

```sh
[ -p /tmp/appdemo2.fifo ] &&
    printf '%s\n' 'list' 'drag 362 280 362 100' 'key end' 'key enter' > /tmp/appdemo2.fifo
```

`click`과 `drag`는 윈도우 좌표로 [포인터 메시지](../../../appdemo2/src/message.cpp)를 만들므로 evdev 좌표 보정을 거치지 않습니다.
합성 드래그는 이동 제한을 해제해 여덟 표본을 모두 보냅니다.

### 이름으로 스킨과 언어 바꾸기

`enum`에서 확인한 위젯 이름을 `/`로 이어 경로를 만듭니다.
트리 전체에서 유일한 이름은 단독으로도 쓸 수 있습니다.
[위젯 명령 처리기](../../../appdemo2/src/widgetcommand.cpp)는 현재 보이고 사용할 수 있는 위젯을 찾습니다.
모달이 열리면 맨 앞 팝업 안에서만 조작해주세요.

아래 네 줄을 `settings.actions`로 저장해주세요.
실행하면 작업 디렉터리의 `appdemo2.ini`에 주간 스킨과 한국어 설정이 반영됩니다.

```text
widget menu/menu_6
widget WgtSettings/settings_day
widget WgtSettings/settings_korean
widget WgtSettings/settings_save
```

Linux에서는 두 방법 중 하나로 실행하고 한국어 메뉴를 확인해주세요.

```sh
# 실행 중인 앱
[ -p /tmp/appdemo2.fifo ] && cat settings.actions > /tmp/appdemo2.fifo
# 새 앱
../out/dbg/appdemo2_x11_x64_a.bin < settings.actions
```

### 캡처와 로그 확인하기

[LcdOut::capturePng()](../../../appdemo2/src/lcdout.cpp)는 `window.flush()`로 그리기를 반영하고 현재 캔버스 크기로 저장합니다.
`capture settings view.png`처럼 경로에 공백이 있어도 그대로 적어주세요.
상대 경로는 앱의 작업 디렉터리가 기준입니다.
기존 파일이 있으면 표준 오류로 알리고 다음 명령을 처리하므로 저장 메시지와 새 파일을 함께 확인해주세요.

| 로그 명령 | 출력 또는 설정 |
| --- | --- |
| `dp` 또는 `dprint` | 전체 상세도와 항목별 레벨을 조회합니다. |
| `dp <level>` | 현재 실행의 `dprint_verbose`를 변경합니다. |
| `dp evt [level]`, `dp fps [level]` | Debug에서 입력 이벤트와 화면 전송 영역을 각각 확인합니다. |
| `dp msg [level]` | 앱 정의 메시지와 `WM_COMMAND`의 번호, `wParam`, `lParam`을 봅니다. |
| `dp cbtrk [level]` | 윈도우 필터, 핸들러와 위젯 콜백의 함수 이름, 대상과 호출 유형을 봅니다. |

`help`, `enum`, `dp` 조회와 메시지·콜백 추적은 Debug와 Release에서 모두 지원합니다.
로그 레벨의 절댓값이 전체 상세도 이하면 출력합니다.
기본 상세도는 Debug 3, Release 0이며 항목별 기본 레벨은 9입니다.
`dp msg`처럼 항목만 쓰면 레벨이 0이 됩니다.
항목별 변경은 정상 종료 시 INI에 저장되므로 실습 후 원래 값으로 돌려놓아주세요.

## 7. 입력 녹화와 재생

### 리스트뷰 선택 과정 녹화하기

Linux X11·fb0와 Windows에서 `--record FILE`로 시작하면 [윈도우 필터에 도착한 입력](../../../appdemo2/src/inputrecording.cpp)을 새 파일에 기록합니다.
X11과 Windows의 마우스 왼쪽 버튼·이동·휠, 키와 문자, fb0 터치와 명령으로 합성한 `key`·`click`·`drag`가 대상입니다.
기존 파일을 덮어쓰지 않습니다. 다음은 Linux X11의 `appdemo2/` 기준입니다. `demo.inputs`가 없는지 확인해주세요.

```sh
printf '%s\n' 'key f4' 'key end' 'key enter' 'quit' |
    ../out/dbg/appdemo2_x11_x64_a.bin --record demo.inputs
cat demo.inputs
../out/dbg/appdemo2_x11_x64_a.bin --replay demo.inputs
```

`appdemo2-input-v1` 헤더 아래에 첫 입력부터의 경과 시간(ms), 이벤트 종류, 두 매개변수, 윈도우 좌표와 플래그가 기록됩니다.
직접 녹화할 때는 실행 파일에 `--record demo.inputs`만 붙여 실행해주세요. 윈도우를 닫거나 Linux의 FIFO 또는 Windows의 명명된 파이프로 `quit`을 보내 녹화를 마쳐주세요.

### 재생 결과 확인하기

`--replay FILE`은 원래 순서와 시간 간격에 맞춰 입력을 한 건씩 보냅니다.
리스트뷰에서 End와 Enter로 확정한 `36`번 항목을 상태 바에서 확인해주세요.
`quit`은 녹화되지 않아 윈도우가 열려 있습니다.
앱을 닫는 키를 녹화했다면 재생 중에도 종료됩니다.

좌표 입력은 같은 윈도우 크기와 초기 화면에서 재생해주세요.
`list`, `page`, `widget`처럼 동작을 직접 요청하는 명령은 `settings.actions`처럼 별도 파일에 보관해주세요.
명령 처리와 녹화 형식은 [09편](appdemo2-09.md)에서 다룹니다.

## 8. 부분 갱신과 반투명 팝업의 비용

설정 팝업 뒤에서 시계가 바뀌면 윈도우 전체를 다시 그릴까요? [시계와 상태 표시](../../../appdemo2/src/view/wndmain.cpp)가 함께 바뀐 순간의 `dp fps 0` 로그를 살펴보면 됩니다.

![1142×622 윈도우에서 시계와 상태 표시를 갱신하면 X11에 두 사각형을 전송합니다. 두 영역의 합은 17,200픽셀입니다.](img/appdemo2-06-03-damage.svg)

시계 200×44와 상태 표시 280×30을 합치면 17,200픽셀입니다.
[X11 출력](../../../appdemo2/src/lcdout.cpp)은 두 사각형을 각각 `XPutImage()`로 보낸 뒤 `XFlush()`를 호출합니다. 전송 면적은 800×480 윈도우의 4.48%, 1142×622 윈도우의 2.42%입니다.

반투명한 패널 아래에서 내용이 바뀌면 겹치는 부분을 다시 합성해야 합니다. 팝업을 옮기면 이전 위치도 복원해야 합니다.
fb0에서 90도나 270도로 회전해 출력할 때는 클립과 픽셀을 함께 회전합니다. 로그에는 회전 전 논리 좌표가 표시됩니다.
출력 경로는 [06편](appdemo2-06.md)에서, 장면별 비교 방법은 [11편](appdemo2-11.md)에서 확인해주세요.

## 9. 소스에서 확인할 libex2 사용 패턴

### 그리기와 출력

- [`ExDrawFunc(this, &C::onDraw)`](../../../libex2/excallback.h)에서 `onDraw`의 두 번째 인자는 `const ExWgtRes*` 또는 `ExWgtRes*`입니다.
  콜백마다 `ExCairo` 하나를 만들면 생성자가 `cairo_save()`, 소멸자가 `cairo_restore()`를 호출합니다.
- [LcdOut::onFlush()](../../../appdemo2/src/lcdout.cpp)는 `window->render(painted)`를 호출합니다.
  컬링을 마친 시점에 [ExRender](../../../libex2/exrender.cpp)가 복사한 `painted`를 화면 경계로 자른 뒤 사각형별로 사용합니다.
- [X11 이벤트 감시](../../../appdemo2/src/appdemo2.cpp)는 메인 윈도우를 만든 뒤 같은 `WatchApp`에 등록합니다.
  `Expose`를 `WM_PAINT`로 전달하면 [LcdOut::onPaint()](../../../appdemo2/src/lcdout.cpp)가 마지막 프레임 전체를 다시 보냅니다. 아직 프레임이 준비되지 않았으면 `onFlush()`로 첫 화면을 그립니다.

### 콜백과 메시지 수명

- `addListener(this, &C::m, type)`에는 `uint32 m(W*, ExCbInfo*)` 형태의 함수를 등록합니다.
  계속 처리, 중단, 등록 해제에 각각 `Ex_Continue`, `Ex_Break`, `Ex_Remove`를 씁니다.
- 윈도우 메시지는 `addFilter()`와 `addHandler()`로 처리합니다.
  `WM_SIZE`는 크기가 바뀔 때만 재배치하므로 [`WM_CREATE` 필터](../../../appdemo2/src/view/wndmain.cpp)에서 `window->layout(ar)`로 처음 배치하고 `Ex_Break | Ex_Remove`를 반환합니다.
- [버튼 반복 처리기](../../../libex2/exwindow.cpp)는 보관해 둔 누름 메시지를 `Ex_CbButRepeat`에 전달합니다. `cbinfo->exmsg`의 내용이 콜백 뒤에도 필요하면 값을 복사해 둬주세요.
- [evdev](../../../appdemo2/src/watch.cpp)는 원시 좌표와 접촉 상태를 유지하다가 `SYN_REPORT`에서 좌표를 보정합니다.
  [메시지 처리기](../../../appdemo2/src/message.cpp)는 이동 표본을 빠뜨리지 않도록 `ExPostMessage(em, false)`로 큐에 넣습니다.

### 드래그와 타이머

- 리스트뷰의 행은 `Ex_CbButPress`에서 `setCapture(widget)`를 호출해 위젯 밖의 이동과 놓기까지 받습니다.
  스크롤할 수 있을 때는 트랙과 아래 버튼도 포인터를 캡처합니다. 위 버튼은 캡처하지 않습니다.
  `Ex_CbButRelease`에서 `setCapture(nullptr)`로 해제합니다.
  손잡이 그리기와 끌기에는 같은 [`etScrollThumbRect()`](../../../libextk/etlistview.cpp)를 써서 위치가 어긋나지 않게 합니다.
- [모달 제목 드래그](../../../appdemo2/src/view/popupdrag.cpp)도 포인터를 캡처합니다.
  패널과 자식 위젯을 함께 옮기고, 윈도우 크기가 바뀌면 패널이 윈도우를 벗어나지 않도록 위치를 다시 제한합니다.
- [시계 타이머](../../../appdemo2/src/view/wndmain.cpp)는 `ExTimer::initBound()`로 윈도우에 연결합니다. 윈도우를 파괴할 때 타이머도 중지됩니다.
- [커서 표시](../../../appdemo2/src/view/cursorfeedback.cpp)는 포인터 메시지를 관찰한 뒤 원래 처리로 넘깁니다.
  `ExTimer`로 약 650ms 유지하고 약 350ms 동안 알파를 낮춥니다.
  이동에는 `setPos()`, 페이드에는 `damage()`를 씁니다.
- [위젯 페이지의 임시 입력 필터](../../../appdemo2/src/view/wgtpages.cpp)는 `ExWindow::addFilter()`로 설치하고 `removeFilter()`로 해제합니다.
  녹화와 커서 표시가 임시 필터보다 먼저 입력을 관찰합니다.

### 기능별 소스 파일 찾기

한글 레이블이나 색상을 바꾸려면 `res.cpp`의 `Res::Strings`와 `Res::Colors`를 살펴보면 됩니다.
화면을 그릴 때는 현재 언어와 스킨에 맞는 `res.s`와 `res.c`를 참조합니다.

```text
appdemo2/
  Makefile              빌드 규칙 (mkcore/config.mk, mkcore/depend.mk 사용)
  win32.mk              MSYS2 MINGW64 빌드 규칙
  deploy-remote-arm.sh  타깃 보드에 실행 파일과 리소스를 배포한 뒤 gdbserver 실행
  deploy-local-x86.sh   호스트에서 실행 중인 인스턴스 정리
  .vscode/              빌드 태스크, GDB 설정, IntelliSense 설정
  src/
    appdemo2.h/.cpp     앱 식별 매크로, 시그널 핸들러, 기동/종료, 실행 옵션과 명령
    env.h/.cpp          전역 환경값(Env), ini 로드/저장
    res.h/.cpp          글꼴/색/이미지/문자열 리소스
    message.h/.cpp      WM_COMMAND id, 사용자 콜백 타입, 터치 보정, 입력 메시지 발행
    watch.h/.cpp        WatchApp(gui watch), X11·evdev·명령 입력 처리
    inputrecording.h/.cpp 입력 이벤트 녹화 파일과 타이머 기반 재생
    widgetcommand.h/.cpp 위젯 이름으로 활성화 및 포커스 명령 실행
    lcdout.h/.cpp       캔버스 출력과 PNG 캡처, 윈도우 크기 변경 시 캔버스 교체
    osal/osal.h         플랫폼 헤더 모음
    view/
      cursorfeedback.h/.cpp 포인터 위치 표시와 타이머 페이드
      drawing.h/.cpp      공통 그리기 도우미(패널, 버튼, 메뉴 항목, 리스트뷰 행,
                          스크롤바, 텍스트, 게이지)
      popupdrag.h/.cpp    모달 제목 드래그와 화면 안에서의 위치 제한
      wgtbutton.h/.cpp    EtButton을 사용하는 WgtButton
      wgtmenu.h/.cpp      WgtMenu, 표로 정의한 2단 메뉴
      wgtlist.h/.cpp      EtListView 기반의 WgtList
      wgtlistpopup.h/.cpp WgtListPopup, 리스트뷰를 담은 모달 대화상자
      wgtpages.h/.cpp     본문 페이지 3개 (위젯, 애니메이션, 정보)
      wgtpopup.h/.cpp     EtDialog 기반의 모달 메시지 상자
      wgtsettings.h/.cpp  스킨과 언어를 선택하는 모달 대화상자
      wgtuseredit.h/.cpp  이름과 역할을 편집하는 모달 대화상자
      wgtuserlistpopup.h/.cpp 사용자 프로필 리스트뷰와 추가·편집·삭제
      wndmain.h/.cpp      메인 윈도우, 레이아웃, 포커스 이동, 메시지 필터/핸들러
```

## 마치며

appdemo2 하나로 위젯 조작부터 명령 자동화, 입력 녹화와 재생까지 extk 앱에서 자주 쓰는 기능을 한자리에서 확인할 수 있습니다.
같은 소스를 개발 PC의 X11이나 Windows에서 먼저 실행하고 대상 보드의 fb0로 옮길 수 있어, 장비가 없을 때도 화면과 동작을 미리 검증하기 좋습니다.
다음 글에서는 연재의 목차와 함께 입력이 화면 출력으로 이어지는 전체 흐름을 살펴봅니다.
읽어 주셔서 감사합니다.

[appdemo2 실행 안내](../../../appdemo2/README.md) · [목차](appdemo2-02.md#목차) · [다음 · libex2 API 사용 패턴](appdemo2-02.md)
