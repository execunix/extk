# [appdemo2-01] 소개와 사용법

[English](en/appdemo2-01.md)

[전체 목록](README.md) · 게시글 18 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=18) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-09.html) · [이전 글](appdemo-03.md)

## 개요

**appdemo2**는 `appdemo`의 장치 처리 구조에 `libexux`의 공용 위젯을 더한 UX 예제입니다.
`libex2`가 입력과 그리기를 처리하고 `libexux`가 버튼, 리스트뷰와 대화상자를 제공합니다.
카운터가 0이 되면 **Reset** 버튼이 비활성화됩니다. 이때 **+**를 한 번 누르면 어떤 표시가 함께 바뀔까요?
버튼 상태를 확인한 뒤 리스트뷰에서 항목을 선택하는 키 입력을 녹화합니다. 녹화한 입력을 재생해 같은 항목이 선택되는지 확인합니다.

**핵심 요약**

- 카운터가 0이면 더 줄어들지 않고 초기화 버튼이 비활성화됩니다. 토글은 이전 상태를 유지합니다.
- 리스트뷰에서 선택한 행과 키보드 포커스가 있는 버튼은 다를 수 있습니다. Enter를 누르면 포커스가 있는 버튼이 동작합니다.
- `capture`로 저장한 PNG에는 한 시점의 화면이 남습니다. `--record`로 녹화한 입력은 `--replay`로 새 앱에서 다시 실행할 수 있습니다.

**목차**

- **설치와 첫 실행** · [카운터 확인](#1-첫-화면에서-카운터-확인하기) · [플랫폼별 빌드와 실행](#2-플랫폼별-빌드와-실행)
- **화면 조작** · [메뉴와 키보드](#3-메뉴와-키보드로-화면-이동하기) · [위젯과 애니메이션](#4-위젯과-애니메이션-조작하기) · [리스트뷰와 사용자 편집기](#5-리스트뷰와-사용자-편집기-사용하기)
- **자동화** · [명령으로 화면 조작하기](#6-명령으로-화면-조작하기) · [입력 녹화와 재생](#7-입력-녹화와-재생)
- **성능과 구현** · [부분 갱신과 반투명 팝업의 비용](#8-부분-갱신과-반투명-팝업의-비용) · [libex2 사용 패턴](#9-소스에서-확인할-libex2-사용-패턴) · [소스 파일 찾기](#기능별-소스-파일-찾기)

## 1. 첫 화면에서 카운터 확인하기

Linux x86-64의 X11 데스크톱에서 저장소를 내려받은 폴더로 이동해주세요.
기본 빌드에는 C++17 컴파일러와 GNU Make, X11, Cairo, FreeType, ICU 등의 개발 패키지가 필요합니다.
EXGL로 빌드하려면 아래 `make` 명령에 `CONF_CAIRO=n`을 추가해주세요. 이때 Cairo 개발 패키지는 필요하지 않으며 실행 파일 이름은 같습니다.
아래 명령은 실습 폴더를 새로 만들어 기존 `appdemo2.ini`를 그대로 둡니다.

```sh
cd extk-1.2/appdemo2
make CONF_X11=y -j"$(nproc)"
(
    run_dir=$(mktemp -d ./intro-01.XXXXXX) || exit 1
    cd "$run_dir" || exit 1
    ../../out/dbg/appdemo2_x11_x64_a.bin
)
```

설정 파일이 없으면 영어 메뉴와 야간 스킨으로 시작합니다. Windows에서는 [빌드와 실행 방법](#windows에서-시작하기)을 먼저 확인하면 됩니다.

1. 왼쪽 **Widgets**를 선택하거나 F1을 눌러주세요. 카운터는 40이고 토글은 꺼져 있습니다.
2. **Toggle off**를 한 번 누른 뒤 **Reset**을 눌러주세요. 카운터는 0이 되고 게이지가 비어도 토글은 켜져 있습니다.
3. **−**를 짧게 눌러주세요. 값은 0에 머물고 **Reset**은 계속 비활성 상태입니다.

![카운터가 0이고 게이지가 비어 있습니다. Reset은 흐리게 표시되고 Toggle on은 켜져 있습니다.](img/appdemo2-01-01-reset.png)

이제 **+**를 짧게 한 번 눌러주세요. 카운터가 1이 되면서 게이지의 왼쪽 끝이 채워지고 **Reset**을 다시 누를 수 있습니다.
이때도 **Toggle on**은 그대로입니다. [버튼 처리기](../../../appdemo2/src/view/wgtpages.cpp)에서 카운터와 토글을 따로 관리하기 때문입니다.

## 2. 플랫폼별 빌드와 실행

### Windows에서 시작하기

배포판에는 **Visual Studio 2022·2026** 솔루션이 있습니다. Visual Studio를 사용하지 않는다면 아래 **MSYS2 MINGW64** 명령으로 빌드하면 됩니다.

#### Visual Studio로 배포판 실행하기

[Windows 빌드 안내](../../../appdemo2/README.md#windows에서-빌드하기)에 따라 `extk-1.2/`의 `build-vs2022\extk-1.2-vs2022.sln` 또는 `build-vs2026\extk-1.2-vs2026.sln`을 열어주세요.
`appdemo2`를 시작 프로젝트로 지정하고 `Debug | x64`를 선택한 뒤 F5를 눌러주세요.

기본 설정인 `ExtkUseExternalIcu=false`에서는 Windows 10 버전 1903 이상의 내장 ICU로 글자 경계와 NFC 정규화를 처리합니다. Windows SDK의 `icu.h`와 `icu.lib`가 필요합니다.
외부 ICU를 사용하려면 `EXTK_TEXT_ROOT`에 x64용 ICU 설치 경로를 지정하고 MSBuild에 `/p:ExtkUseExternalIcu=true`를 추가해주세요. 두 ICU 구성 모두 지원하는 FreeType 글꼴은 `libexux`의 HanShape로 배치합니다. 기본값은 Cairo이며 MSBuild에 `/p:CONF_CAIRO=n`을 지정하면 EXGL로 그립니다.

#### MSYS2 MINGW64에서 빌드하기

MSYS2에서는 [공통 빌드 설정](../../../mkcore/extk-win32.mk)에 따라 ICU가 필요합니다.
POSIX 스레드를 지원하는 C++17 컴파일러와 GNU Make, `pkg-config`를 준비해주세요. 같은 MINGW64 환경의 DLL을 `PATH`에서 찾을 수 있어야 합니다.
MINGW64 셸에서 `extk-1.2/`로 이동해 다음 명령을 실행해주세요.

아래 명령은 기본 구성용입니다.
EXGL을 사용하려면 `pkg-config`에서 `cairo`를 빼고 빌드와 테스트의 `make` 명령에
`CONF_CAIRO=n`을 추가해주세요.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C appdemo2 -f win32.mk
./out/dbg/appdemo2_win32_x64_a.exe
```

실행 후 F2를 눌러 태엽 로봇이 움직이는지 확인해주세요. F3에서는 [공용 리소스](../../../appdemo/res/)의 이미지와
[명령 파이프](appdemo2-09.md) 경로를 확인할 수 있습니다.

앱을 닫은 뒤 같은 셸에서 `make -C appdemo2 -f win32.mk test`를 실행하면 글자 배치와 입력기, 윈도우와 명령 파이프를 검사합니다.

### Linux에서 빌드 대상 고르기

다음 명령은 `extk-1.2/appdemo2/` 기준입니다. [Makefile](../../../appdemo2/Makefile)이 libexux와 libex2를 함께 빌드합니다.
기본 출력 경로는 `../out/dbg/`입니다. `make release` 또는 `RELEASE_BUILD=y`를 사용하면 `../out/rel/`에 최적화한 실행 파일이 생깁니다. `release` 타깃은 디버그 심벌도 제거합니다.

| 대상 | 빌드 명령 | 실행 파일 |
| --- | --- | --- |
| X11 | `make CONF_X11=y` | `appdemo2_x11_x64_a.bin` |
| fb0 | `make CONF_X11=n` | `appdemo2_fb0_x64_a.bin` |
| i.MX8 fb0 | `make CONF_SDK=MX8 CONF_X11=n` | `appdemo2_fb0_a64_a.bin` |
| 공유 X11 | `make CONF_X11=y LINK_LIBEX2_AR=n` | `appdemo2_x11_x64.bin` |

기본값인 `LINK_LIBEX2_AR=y`로 빌드하면 libexux와 libex2를 정적으로 링크하고 실행 파일의 확장자 앞에 `_a`를 붙입니다. Linux와 i.MX8에서는 정적으로 링크해도 ICU가 필요합니다.
공유 빌드는 실행 파일 옆의 `libexux_x11_x64.so`와 `libex2_x11_x64.so`를 사용합니다.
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
- **설정 파일**은 앱을 실행한 폴더의 `appdemo2.ini`입니다.
  같은 폴더에서 앱을 두 번 실행하면 두 인스턴스가 [같은 파일에 설정을 저장합니다](appdemo2-07.md#두-인스턴스에서-같은-ini를-수정할-때).
- **글꼴과 이미지**는 `extk-1.2/appdemo/res/`의 리소스를 재사용합니다.
  작업 폴더와 상위 경로의 `res` 및 `appdemo/res`를 [순서대로 검색합니다](../../../appdemo2/src/res.cpp). 찾지 못하면 실행 파일이 있는 폴더에서 [플랫폼별 후보 경로](appdemo2-07.md#글꼴과-이미지를-어디에서-찾을까요)를 확인합니다.
  이미지가 보이지 않으면 [리소스 경로](../../../appdemo2/src/res.cpp)부터 확인해주세요.

## 3. 메뉴와 키보드로 화면 이동하기

### 주간 스킨과 한국어 적용하기

이 절의 언어와 스킨 변경은 선택 사항입니다. 아래 그림과 같은 화면에서 조작하려면 5절까지 영어와 야간 스킨을 유지해주세요.

**Settings**에서 **Day**와 **한국어**를 선택하고 **Save**를 누르면 배경이 밝아지고 메뉴가 한국어로 바뀝니다.
[04편의 메인 화면](appdemo2-04.md#1-화면에서-부모와-자식-찾기)처럼 한국어 메뉴에 야간 스킨을 적용하려면 **설정**에서 **야간**을 선택하고 **저장**을 눌러주세요.
다시 실행했을 때 같은 설정이 적용되는지는 [07편](appdemo2-07.md#팝업의-선택값이-화면에-적용되는-시점)에서 확인하면 됩니다.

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

**Demos**를 접으면 하위 메뉴는 키보드로 이동할 때도 건너뜁니다.
메뉴를 접은 상태에서도 F4로 리스트뷰 데모를 열 수 있습니다.
[메뉴의 표시 상태](appdemo2-04.md#5-메뉴와-페이지의-표시-상태-바꾸기)와 [단축키 처리](../../../appdemo2/src/view/wndmain.cpp)를 비교해보면 됩니다.

방향키나 Tab, Shift+Tab으로 포커스를 옮기고 Enter나 Space로 실행해주세요.
Home은 현재 페이지의 메뉴 행으로 돌아갑니다.
팝업이 열리면 키 입력은 팝업으로 전달됩니다.
제목을 끌어 팝업을 옮겨보면 됩니다.
패널 뒤 화면이 약 5% 비칩니다.

**Esc**는 열린 팝업을 닫거나 임시 입력 필터를 해제합니다.
둘 다 없으면 앱이 바로 종료됩니다.

## 4. 위젯과 애니메이션 조작하기

### 입력 필터를 켜기 전과 후 비교하기

F1을 눌러 위젯 페이지를 열고 **Install input filter**를 선택한 뒤 **+**를 짧게 눌러주세요.
누른 위치의 좌표가 표시되지만 카운터 값은 바뀌지 않습니다.
Esc를 한 번 눌러 필터를 해제하면 다시 버튼을 조작할 수 있습니다.
1절에 이어 **+**를 누르면 1에서 2로 바뀝니다. 앱을 새로 열었다면 40에서 41로 바뀝니다.

**Touch area**에서 작은 버튼과 점선 사이를 눌러보면 버튼 바깥을 눌러도 입력 횟수가 올라갑니다.
[입력 영역](appdemo2-05.md)이 화면에 그린 버튼보다 얼마나 넓은지, [필터가 입력을 어떻게 가로채는지](appdemo2-08.md#2-임시-필터로-누름을-가로채고-해제하기) 확인할 수 있습니다.

### 태엽 로봇의 재생 상태 확인하기

F2를 누른 다음 **Slower**를 네 번 눌러주세요. 무대에 표시되는 틱당 회전 각도는 6도에서 4도, 2도, 1도로 줄어듭니다. 네 번째로 눌러도 1도를 유지합니다.
숫자 옆의 **20 Hz**는 그대로입니다. 속도를 바꿔도 갱신 주기가 일정한 이유는 [로봇 화면과 타이머](appdemo2-07.md#로봇의-속도를-바꾸면-어떤-값이-바뀔까요)에서 확인하면 됩니다.
**Stop**을 누른 뒤 F1로 위젯 페이지를 열었다가 F2로 돌아와도 로봇은 **Start**를 누를 때까지 멈춰 있습니다.

## 5. 리스트뷰와 사용자 편집기 사용하기

### 스크롤과 선택 구분하기

F1로 돌아와 F4로 리스트뷰 데모를 열어주세요.
Home을 누른 다음 아래쪽 방향키를 한 번 누르면 **02 Display settings**가 선택됩니다.
리스트뷰 아래의 **2 / 36**과 **OK** 버튼의 테두리를 함께 확인해주세요.

![첫 일곱 행 중 02 Display settings가 선택됐습니다. 안내 문구에는 2 / 36이 보이고 키보드 포커스는 OK에 있습니다.](img/appdemo2-01-02-selection.png)

Enter를 누르면 **OK**가 동작해 팝업이 닫히고 상태 바에 **List: 02 Display settings**가 표시됩니다.
같은 순서로 항목을 고르고 Esc를 누르면 선택을 취소합니다.
[선택 결과를 표시하는 함수](../../../appdemo2/src/view/wndmain.cpp)는 팝업이 닫힌 뒤 반환된 값으로 상태 바 문구를 정합니다.

| 조작 | 결과 |
| --- | --- |
| 행을 눌렀다 같은 행에서 놓기 | 그 행을 선택합니다. |
| 한 행 높이 이상 끌기, 휠 굴리기, 스크롤 손잡이 끌기 | 선택을 유지한 채 표시 범위를 옮깁니다. [10편의 스크롤 전후 화면](appdemo2-10.md#5-실습으로-휠-동작-검증하기)에서 비교할 수 있습니다. |
| 위·아래 방향키, PgUp/PgDn, Home/End | 선택 항목을 바꾸고 그 항목이 보이도록 스크롤합니다. |
| Tab, 좌우 방향키 | 확인과 취소 사이에서 포커스를 옮깁니다. Enter나 Space로 실행합니다. |

### 사용자 이름 입력과 두 단계 저장

기본 사용자 **Demo User**만 있는 상태에서 왼쪽 **Edit users**를 선택해주세요.

1. **Add**를 누르고 이름에 `MINA`를 입력해주세요.
2. 역할을 **Operator**에서 **Observer**로 바꾼 뒤 편집기의 **Save**를 눌러주세요.
3. 사용자 리스트뷰에 두 번째 행이 생기고 오른쪽 위에 **Observer 2 / 100**이 표시됩니다.

![사용자 리스트뷰에서 새로 추가한 MINA가 선택돼 있고 오른쪽 위에 Observer와 2 / 100이 표시됩니다.](img/appdemo2-01-03-users.png)

이 상태에서 사용자 리스트뷰의 **Cancel**을 누른 뒤 **Edit users**를 다시 열어주세요.
`MINA`가 사라지고 **Demo User** 한 명만 남습니다. 편집기에서 저장한 이름은 아직 리스트뷰 안에만 있었기 때문입니다.
파일에 남기려면 사용자 리스트뷰에서도 **Save**를 눌러야 합니다.
[한글 입력](appdemo2-08.md#5-두벌식으로-사용자-이름-입력하기)과 [저장 충돌 처리](appdemo2-08.md#6-편집기와-사용자-리스트뷰의-저장-동작-구분하기)는 08편에서 확인하면 됩니다.

## 6. 명령으로 화면 조작하기

1절에서 손으로 조작한 버튼을 이번에는 이름으로 실행해봅니다.
기존 앱을 닫고 Linux x86-64의 X11 터미널에서 `extk-1.2/appdemo2/`로 이동해주세요.

```sh
(
    run_dir=$(mktemp -d ./capture-01.XXXXXX) || exit 1
    printf '캡처 파일 %s/intro.png\n' "$run_dir"
    cd "$run_dir" || exit 1
    printf '%s\n' 'widget PageWidgets/btn_toggle' 'widget PageWidgets/btn_reset' \
        'capture intro.png' 'quit' | ../../out/dbg/appdemo2_x11_x64_a.bin
)
```

터미널에 `capture: saved intro.png`가 표시되면 출력된 경로의 파일을 열어주세요.
[1절의 화면](#1-첫-화면에서-카운터-확인하기)과 같이 **Counter: 0 / 100**, **Toggle on**, 비활성화된 **Reset**이 보입니다.

명령을 여러 줄 보내면 [명령 대기열](appdemo2-09.md#3-명령-대기열과-gui-메시지-큐)에서 한 줄씩 실행합니다.
실행 중인 앱에 명령을 보내려면 09편의 [Linux FIFO와 Windows 명명된 파이프](appdemo2-09.md#2-실행-중인-앱에-명령-보내기)와 [명령 목록과 로그 설정](appdemo2-09.md#4-명령과-처리-함수-찾아보기)에서 사용법을 확인하면 됩니다.

## 7. 입력 녹화와 재생

### 리스트뷰 선택 과정 녹화하기

이번에는 5절에서 **02 Display settings**를 고른 키 입력을 녹화합니다.
Linux x86-64의 X11 환경에서 `extk-1.2/appdemo2/`로 이동한 뒤 다음 명령을 실행해주세요.
첫 번째 앱을 닫으면 두 번째 앱이 녹화 파일을 읽습니다.

```sh
(
    run_dir=$(mktemp -d ./record-01.XXXXXX) || exit 1
    cd "$run_dir" || exit 1
    app=../../out/dbg/appdemo2_x11_x64_a.bin
    "$app" --record intro.inputs || exit 1
    "$app" --replay intro.inputs
)
```

1. 첫 번째 앱에서 F4 → Home → 아래쪽 방향키 → Enter 순서로 눌러주세요.
2. 상태 바에서 **02 Display settings**를 확인하고 윈도우 제목 표시줄의 닫기 버튼으로 종료해주세요.
   일반 화면에서 Esc로 종료하면 그 키도 녹화되어 재생 중에 앱이 닫힙니다.

### 재생 결과 확인하기

두 번째 앱에서는 키를 누르지 않아도 리스트뷰가 열렸다 닫히고 상태 바에 02번 항목이 나타납니다.
결과를 확인한 뒤 Esc로 닫아주세요.
[09편의 녹화 실습](appdemo2-09.md#리스트뷰의-마지막-항목-선택하기)에서는 키 입력과 `widget` 명령을 섞어 어느 동작까지 재생되는지 비교합니다.

## 8. 부분 갱신과 반투명 팝업의 비용

앱을 다시 실행해 **Settings**를 열고 제목을 끌어 패널을 오른쪽 위로 옮겨주세요.
처음에는 패널 바깥에 있던 시계가 패널 뒤로 희미하게 보입니다.
포인터 표시가 사라진 뒤에도 시계는 1초마다 바뀝니다.

패널을 옮기면 이전 위치의 화면을 복원하고 새 위치에서 배경과 패널을 합성합니다.
패널이 멈춰 있어도 뒤에서 시각이 바뀌면 겹치는 부분을 다시 그려야 합니다.
[06편의 갱신 영역 그림](appdemo2-06.md#4-시계를-한-번-갱신할-때의-면적-계산)과 [11편의 전송 방식 비교](appdemo2-11.md#7-갱신-영역을-한-번에-전송할-때와-나누어-전송할-때)에서 면적과 전송 횟수를 확인하면 됩니다.

## 9. 소스에서 확인할 libex2 사용 패턴

| 화면에서 확인한 결과 | 먼저 살펴볼 함수 | 관련 설명 |
| --- | --- | --- |
| 카운터가 0이면 초기화를 누를 수 없습니다. | [WgtPageWidgets::addCounter()와 onActivate()](../../../appdemo2/src/view/wgtpages.cpp) | [버튼과 포커스](appdemo2-05.md) |
| 리스트뷰에서 고른 항목이 상태 바에 남습니다. | [WndMain::showListDemo()](../../../appdemo2/src/view/wndmain.cpp) | [팝업이 열려 있어도 시계가 움직이는 이유](appdemo2-03.md#리스트뷰-팝업이-열려-있어도-시계가-움직이는-이유) |
| 설정 패널을 옮겨도 윈도우 안에 머뭅니다. | [PopupDrag::movePane()](../../../appdemo2/src/view/popupdrag.cpp) | [크기 변경과 배치](appdemo2-04.md#4-첫-배치와-윈도우-크기-변경-처리하기) |
| PNG에는 앞서 실행한 명령의 결과가 보입니다. | [LcdOut::capturePng()](../../../appdemo2/src/lcdout.cpp) | [캡처 처리 순서](appdemo2-09.md#7-캡처-요청이-png가-되기까지) |

### 기능별 소스 파일 찾기

한글 레이블이나 색상을 바꾸려면 `res.cpp`의 `Res::Strings`와 `Res::Colors`를 살펴보면 됩니다.
화면을 그릴 때는 현재 언어와 스킨에 맞는 `res.s`와 `res.c`를 참조합니다.

```text
extk-1.2/appdemo2/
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
    watch.h/.cpp        WatchApp의 명령 입력과 WatchGui의 GUI 처리
    inputrecording.h/.cpp 입력 이벤트 녹화 파일과 타이머 기반 재생
    widgetcommand.h/.cpp 위젯 이름으로 활성화 및 포커스 명령 실행
    lcdout.h/.cpp       캔버스 출력과 PNG 캡처, 윈도우 크기 변경 시 캔버스 교체
    osal/osal.h         플랫폼 헤더 모음
    view/
      cursorfeedback.h/.cpp 포인터 위치 표시와 페이드
      drawing.h/.cpp      공통 그리기 도우미(패널, 버튼, 메뉴 항목, 리스트뷰 행,
                          스크롤바, 텍스트, 게이지)
      popupdrag.h/.cpp    모달 제목 드래그와 화면 안에서의 위치 제한
      wgtbutton.h/.cpp    ExButton을 사용하는 WgtButton
      wgtmenu.h/.cpp      WgtMenu, 표로 정의한 2단 메뉴
      wgtlist.h/.cpp      ExListView 기반의 WgtList
      wgtlistpopup.h/.cpp WgtListPopup, 리스트뷰를 담은 모달 대화상자
      wgtpages.h/.cpp     본문 페이지 3개 (위젯, 애니메이션, 정보)
      wgtpopup.h/.cpp     ExDialog 기반의 모달 메시지 상자
      wgtsettings.h/.cpp  스킨과 언어를 선택하는 모달 대화상자
      wgtuseredit.h/.cpp  이름과 역할을 편집하는 모달 대화상자
      wgtuserlistpopup.h/.cpp 사용자 프로필 리스트뷰와 추가·편집·삭제
      wndmain.h/.cpp      메인 윈도우, 레이아웃, 포커스 이동, 메시지 필터/핸들러
```

## 마치며

카운터가 0일 때의 버튼 상태는 PNG로 저장하고, 리스트뷰에서 02번을 선택하는 과정은 입력 파일로 재현했습니다. 이렇게 화면과 입력을 따로 저장하면 앱을 수정한 뒤 같은 입력을 재생해 변경 전후의 화면을 비교할 수 있습니다.
대상 보드가 없어도 개발 PC의 X11 환경이나 Windows에서 화면과 동작을 미리 확인할 수 있습니다. 보드에서는 같은 소스를 fb0용으로 빌드해 실행하면 됩니다.
다음 글에서는 연재의 목차와 함께 입력이 화면 출력으로 이어지는 전체 흐름을 살펴봅니다.
읽어 주셔서 감사합니다.

[appdemo2 실행 안내](../../../appdemo2/README.md) · [목차](appdemo2-02.md#목차) · [다음 · libex2 API 사용 패턴](appdemo2-02.md)
