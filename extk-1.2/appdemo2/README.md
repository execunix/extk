# appdemo2

[English](README.en.md)

appdemo2는 [libex2와 libexux](../libex2/exux/README.md)를 함께 사용하는 UX 예제입니다.
`libex2`가 입력과 그리기를 처리하고 `libexux`가 리스트뷰와 대화상자 등 공용 위젯을 제공합니다.
왼쪽 2단 메뉴에서 페이지를 선택하면 본문이 바뀝니다.
본문의 버튼으로 카운터를 조절하거나 애니메이션을 재생할 수 있습니다.
화면 위쪽에는 시계가 보이고 아래쪽에는 상태 정보가 표시됩니다.

| 환경 | 입력 | 부분 갱신 |
| --- | --- | --- |
| Linux X11 | 키보드와 마우스 | 변경한 사각형을 `XPutImage()`로 전송합니다. |
| Linux fb0 | evdev 터치 | 클립과 픽셀을 함께 회전해 매핑한 프레임버퍼에 복사합니다. |
| Windows | 키보드와 마우스 | `WM_PAINT`에서 갱신 영역을 `SetDIBitsToDevice()`로 전송합니다. |

[appdemo2 소개와 사용법](../docs/extk.api/intro/appdemo2-01.md)에 따라 예제를 실행해보면 됩니다.
[실습 목차](../docs/extk.api/intro/appdemo2-02.md)에서 위젯 구성, 입력, 그리기, 타이머,
모달 대화상자와 자동화에 쓰이는 libex2와 libexux 코드와 흐름도를 확인하면 됩니다.

## 디렉터리

```
appdemo2/
  Makefile              빌드 규칙 (mkcore/config.mk, mkcore/depend.mk 사용)
  win32.mk              MSYS2 MINGW64 빌드 규칙
  deploy-remote-arm.sh  타깃 보드에 실행 파일과 리소스를 배포한 뒤 gdbserver 실행
  deploy-local-x86.sh   호스트에서 실행 중인 인스턴스 정리
  .vscode/              빌드 태스크, GDB 설정, IntelliSense 설정
  src/
    appdemo2.h/.cpp     앱 식별 매크로, 시그널 핸들러, 기동/종료, 실행 옵션과 명령
    env.h/.cpp          전역 환경값(Env), ini 로드/저장
    res.h/.cpp          폰트/색/이미지/문자열 리소스
    message.h/.cpp      WM_COMMAND id, 사용자 콜백 타입, 터치 보정, 입력 메시지 발행
    watch.h/.cpp        WatchApp의 명령 입력과 WatchGui의 GUI 처리
    inputrecording.h/.cpp 입력 이벤트 녹화 파일과 타이머 기반 재생
    widgetcommand.h/.cpp 위젯 이름으로 활성화 및 포커스 명령 실행
    lcdout.h/.cpp       캔버스 출력과 PNG 캡처
    osal/osal.h         플랫폼 헤더 묶음
    view/
      cursorfeedback.h/.cpp 포인터 위치 표시와 페이드
      drawing.h/.cpp      공통 그리기 도우미(패널, 버튼, 메뉴 항목, 리스트뷰 행,
                          스크롤바, 텍스트, 게이지)
      popupdrag.h/.cpp    모달 제목 드래그와 화면 안에서의 위치 제한
      wgtbutton.h/.cpp    WgtButton, ExButton에 앱 스킨 적용
      wgtmenu.h/.cpp      WgtMenu, 표로 정의한 2단 메뉴
      wgtlist.h/.cpp      WgtList, ExListView에 앱 스킨 적용
      wgtlistpopup.h/.cpp WgtListPopup, 리스트뷰를 담은 모달 대화상자
      wgtpages.h/.cpp     본문 페이지 3개 (위젯, 애니메이션, 정보)
      wgtpopup.h/.cpp     모달 메시지 상자 (ExDialog)
      wgtsettings.h/.cpp 스킨과 언어를 선택하는 모달 대화상자
      wgtuseredit.h/.cpp  이름과 역할을 편집하는 모달 대화상자
      wgtuserlistpopup.h/.cpp 사용자 프로필 목록과 추가·편집·삭제
      wndmain.h/.cpp      메인 윈도우, 레이아웃, 포커스 이동, 메시지 필터/핸들러
```

`res.cpp`의 `Res::Colors` 초기화 값은 Day/Night 스킨에 사용합니다.
`Res::Strings` 초기화 값은 영어·한국어 메뉴, 상태 메시지, 팝업 문구, 리스트뷰 샘플을 제공합니다.
그리기와 레이블 갱신에는 현재 선택된 `res.c`와 `res.s`를 참조합니다.

## 메뉴

메뉴는 `WgtMenu::entries[]` 표에서 정의합니다.
`depth`가 1이면 바로 위 그룹의 하위 항목이고, 그룹 줄을 누르면 하위 항목이 열리거나 닫히면서 아래
줄들이 따라 움직입니다.
닫힌 하위 항목은 숨김 상태라 포커스 순회에서도 빠집니다.
페이지를 바꾸면 메뉴에서 선택 표시가 바뀐 행만 다시 그립니다.
그룹을 열거나 닫으면 펼침 표시와 위치, 크기 또는 표시 여부가 바뀐 행을 갱신합니다.

```
Widgets        depth 0, 페이지 0
Toy Animation  depth 0, 페이지 1
About          depth 0, 페이지 2
Demos          depth 0, 그룹 (열기/닫기, 오른쪽에 삼각형 표시)
  List demo    depth 1, 모달 리스트뷰 데모 열기
Edit users     depth 0, 사용자 프로필 열기
Settings       depth 0, 스킨과 언어 설정 열기
Quit           depth 0, 종료 확인 열기
```

메뉴 항목은 페이지를 바꿀 때 `WM_COMMAND`에 `CMD_PAGE_SHOW`를 담아 보냅니다.
팝업을 열 때는 `WM_APP_SHOW`에 `POPUP_LIST`, `POPUP_USER_EDIT`, `POPUP_SETTINGS`,
`POPUP_QUIT_ASK` 중 하나를 담아 보냅니다.
메뉴 맨 아래의 `Quit`(`종료`)과 정보 페이지의 종료 버튼은 같은 확인 팝업을 엽니다.
`widget menu/menu_7`로도 이 항목을 실행할 수 있습니다.

## 설정

왼쪽 `Settings` 또는 `설정` 메뉴에서 Day/Night 스킨과 English/한국어 표시 언어를 선택합니다.
기본값은 Night와 English입니다.
Save를 누르면 선택한 스킨과 언어가 화면에 바로 반영됩니다.
앱은 실행 디렉터리의 `appdemo2.ini`에 `ui.theme`과 `ui.language`를 저장합니다.
Cancel이나 Esc를 누르면 변경 사항이 취소됩니다.

## 위젯 데모

- **터치 영역**에서 작은 버튼 바깥의 점선 안쪽을 눌러도 입력 횟수가 올라갑니다.
  버튼의 배치는 `layout()`으로 정하고, `ExWidget::setSelect(ExBox)`로 터치 판정 영역을 확장합니다.
  `widget PageWidgets/hit_target`는 같은 활성화 콜백을 실행합니다.
  [터치 영역 설정](src/view/wgtpages.cpp)
- **입력 필터 설치**를 누르면 윈도우에 임시 필터를 등록합니다.
  위젯 페이지에서 버튼을 누르면 필터가 누름을 가로채고 윈도우 기준 좌표를 표시합니다.
  **입력 필터 해제** 또는 Esc로 원래 입력 방식을 복원합니다.
  다른 페이지로 이동하거나 팝업을 열면 필터가 자동으로 해제됩니다.
  `widget PageWidgets/input_filter`로도 필터를 켜고 끌 수 있습니다.
  [필터 구현](src/view/wgtpages.cpp)

## 토이 애니메이션

F2로 태엽 로봇을 열고 **Start/Stop**으로 재생을, **Slower/Faster**로 속도를 조절해보면 됩니다.
다른 페이지로 이동하면 재생이 멈춥니다.
직접 정지한 로봇은 돌아와도 멈춰 있습니다.

[로봇 페이지](src/view/wgtpages.cpp)에서 무대의 자식은
[ExSurface](../libex2/exux/exsurface.h)입니다.
메인 스레드는 경과 시간을 50ms 단위로 나눠 현재 위상을 계산합니다.
작업 스레드는 GUI 스레드에서 받은 다음 자세와 색상의 복사본으로 로봇과 그림자를 그립니다.
GUI 스레드는 현재 위상에 맞는 프레임만 표시하고, 그 프레임이 아직 없으면 무대에 직접 그립니다.
[프레임 교체 과정](../docs/extk.api/intro/appdemo2-07.md)과
[갱신 면적 측정](../docs/extk.api/intro/appdemo2-11.md)에서 자세한 내용을 확인하면 됩니다.

## 사용자 편집

왼쪽 `사용자 편집`(`Edit users`) 메뉴에서 최대 100명의 프로필을 관리할 수 있습니다.
새 프로필을 만들려면 Add를, 기존 프로필을 바꾸려면 행을 선택한 뒤 Edit를 눌러주세요.
두 경우 모두 이름과 역할을 지정하는 편집기가 열립니다.
프로필을 삭제하려면 행을 선택한 뒤 Delete를 눌러주세요.

| 화면 | Save | Cancel 또는 Esc |
| --- | --- | --- |
| 프로필 편집기 | 변경 사항을 현재 행에 반영합니다. | 현재 행의 편집을 취소합니다. |
| 사용자 리스트뷰 | 목록을 `appdemo2.ini`에 UTF-8로 저장합니다. | 목록에서 아직 저장하지 않은 변경 사항을 모두 취소합니다. |

이전 형식의 설정에 사용자가 한 명이면 첫 번째 행에 그 프로필을 표시합니다.
리스트뷰에서 Save를 누르면 수정하지 않은 프로필도 현재 목록 형식으로 저장합니다.

여러 인스턴스에서 사용자 목록을 편집하면 [저장 코드](src/env.cpp)가 세 목록을 대조합니다.
디스크의 최신 목록이 편집 전 목록과도, 저장하려는 목록과도 다르면 저장을 중단하고
상태 표시줄에 충돌 메시지를 표시합니다.
사용자 리스트뷰를 다시 열면 최신 목록에서 편집을 이어갈 수 있습니다.

표시 이름에는 영문, 숫자, 한글 등을 입력할 수 있습니다.
이름 길이는 유니코드 코드 포인트 기준으로 최대 32개입니다.
역할 버튼을 누르면 Operator와 Observer 사이를 전환합니다.

- **English**는 일반 영문 키보드입니다.
- **두벌식**은 [ExHangulInput](../libex2/exux/exhangulinput.h)을 사용합니다.
  영문 키보드에서 `gkrry`는 ‘학교’, Shift를 사용한 `gkRy`는 ‘하꾜’가 됩니다.
- **운영체제의 한국어 입력기**를 쓰려면 앱에서 English를 선택한 뒤 운영체제의 입력 언어를
  한국어로 바꿔주세요.
  X11과 Windows에서 조합 중인 문자열은 미리보기로 표시하고, 확정한 글자만 편집 중인 이름에
  삽입합니다.
- **천지인**은 `ㅣ`, `ㆍ`, `ㅡ`로 모음을 조합합니다.
  같은 자음 키를 빠르게 다시 누르면 자음이 바뀝니다.
  `확정`(`Commit`)을 누르면 현재 글자의 조합을 마칩니다.
  X11 키보드의 1–0도 화면 숫자 키 순서에 대응합니다.

Tab과 Shift+Tab으로 필드와 버튼 사이에서 포커스를 옮기고 F6으로 입력 모드를 바꿉니다.
Backspace는 조합 중인 자모부터 지웁니다.

## 리스트뷰 데모

`WgtList`는 항목 36개를 표시하는 데 행 위젯 7개를 재사용합니다.
각 행은 `offset + 행 ID`를 인덱스로 사용해 표시할 항목을 고릅니다.
스크롤하면 `offset`이 바뀝니다.
리스트뷰는 보이는 행과 스크롤바를 다시 그립니다.

| 입력 | 동작 |
| --- | --- |
| 행 탭 | 그 행의 항목 선택 |
| 행 끌기 | 항목을 선택하지 않고 리스트뷰를 스크롤합니다. |
| 마우스 휠 | 포인터가 리스트뷰 위에 있을 때 위아래로 스크롤합니다. |
| 스크롤바 트랙 클릭 | 누른 위치로 점프 |
| 스크롤바 손잡이 끌기 | 왼쪽 버튼을 누른 상태에서 스크롤 |
| `^` / `v` 버튼 | 한 줄씩. 누르고 있으면 라이브러리 자동 반복으로 계속 |
| `v` 버튼을 누른 채 끌기 | 포인터 이동 방향으로 스크롤 |
| 위/아래, PgUp/PgDn, Home/End | 선택 이동. 선택이 화면 밖이면 따라 스크롤 |

`WgtListPopup::askModal()`은 선택한 항목의 인덱스를 돌려주고, 취소하면 -1입니다.
결과는 상태 바에 표시됩니다.

## 빌드

Linux의 `extk-1.2/`에서 `make CONF_CAIRO=n appdemo2`는 EXGL을 선택합니다.
`make CONF_CAIRO=y appdemo2`는 기본값인 Cairo를 선택합니다.
두 구성은 같은 실행 파일명을 사용합니다.
Visual Studio에서는 MSBuild에 `/p:CONF_CAIRO=n` 또는 `/p:CONF_CAIRO=y`를 전달합니다.
MSYS2에서는 `make -C appdemo2 -f win32.mk CONF_CAIRO=n`으로 EXGL을 선택합니다.

`libexux` 내부의 [HanShape](../libex2/exux/exhanshape.cpp)가 지원하는 FreeType 글꼴로
현대 한글, 라틴 문자와 숫자를 왼쪽에서 오른쪽으로 배치합니다.
두 구성 모두 ICU로 원문의 UTF-8 글자 경계를 구해 표시용 NFC 문자열과 대응시킵니다.
선택한 글꼴에 빠진 글자는 기본 나눔고딕이 그 글자 전체를 지원하면 나눔고딕으로 표시합니다.
Cairo 구성의 [AppTextLayout](src/view/drawing.cpp)은 HanShape가 지원하지 않는 글꼴의 배치를
Cairo에 맡깁니다.
EXGL 구성은 `ExRes`로 글꼴을 읽고 [ExTextLayout](../libex2/exux/extextlayout.cpp)으로 배치합니다.
두 구성 모두 [`ExglText::align()`](../docs/refdoc/ko/api/ExglText.md#align)으로
일반 문구를 정렬할 때 배치한 줄의 이동 폭을 재사용합니다.
Cairo 구성은 앞뒤 공백, 탭, 고정 폭 셀이나 글꼴이 섞인 줄에서 잉크 범위를 사용합니다.
이름 입력란에서는 두 구성 모두 앞 공백을 포함해 클릭 위치와 입력기 커서를 계산합니다.
Debian과 Ubuntu에서는 `libicu-dev`와 `libfreetype-dev`를 준비해주세요.
Cairo 구성에는 `libcairo2-dev`도 필요합니다.

### Windows에서 빌드하기

#### Visual Studio 2022와 2026에서 빌드 및 실행

[Visual Studio 2022](../build-vs2022/extk-1.2-vs2022.sln) 또는
[Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) 솔루션에서 `appdemo2`를 시작 프로젝트로
선택해주세요.
`Debug | x64`로 빌드하면 `libex2`와 `libexux`도 함께 빌드합니다.
F5로 데모를 실행해주세요.

두 솔루션의 기본 설정은 `ExtkUseExternalIcu=false`입니다.
Windows 10 버전 1903 이상에서 [내장 ICU][windows-icu]를 사용합니다.
이 구성에는 Windows SDK의 `icu.h`와 `icu.lib`가 필요합니다.

외부 ICU를 사용하려면 MSBuild에 `/p:ExtkUseExternalIcu=true`를 추가하거나 Visual Studio를
시작하기 전에 환경 변수 `ExtkUseExternalIcu`를 `true`로 설정해주세요.
`EXTK_TEXT_ROOT` 환경 변수나 MSBuild 속성에 `include/unicode/`와 `lib/`가 있는 x64용 ICU 설치
경로를 지정해주세요.
경로를 생략하면 [공통 설정](../mkcore/msvc/extk-text.props)에서 각 솔루션의
`extk/include/unicode/unorm2.h`를 찾아 그 `extk` 디렉터리를 사용합니다.
라이브러리 이름이 `icuuc.lib`, `icuin.lib`와 다르면 `ExtkTextLibraries` 속성을 설정해주세요.
DLL은 `PATH`에서 찾을 수 있어야 합니다.

Visual Studio 2022 개발자 명령 프롬프트에서는 `extk-1.2/`로 이동해 다음 명령으로 빌드할 수 있습니다.

```bat
msbuild build-vs2022\extk-1.2-vs2022.sln -t:appdemo2 -p:Configuration=Debug -p:Platform=x64 -m
```

#### MSYS2 MINGW64

MSYS2 MINGW64 셸에서 `extk-1.2/`로 이동해주세요.
POSIX 스레드를 지원하는 C++17 컴파일러, GNU Make와 `pkg-config`를 준비하고 [win32.mk](win32.mk)의
라이브러리가 같은 환경에서 검색되는지 확인해주세요.

아래 명령은 기본 구성용입니다.
EXGL을 사용하려면 `pkg-config`에서 `cairo`를 빼고 빌드와 테스트의 `make` 명령에
`CONF_CAIRO=n`을 추가해주세요.

두 구성 모두 FreeType DLL이 HarfBuzz를 불러올 수 있습니다.
별도 경로에 FreeType DLL을 빌드하고 패키지를 검사하는 방법은
[배포 의존성](../docs/TEXT-DEPLOY.md)에서 확인하면 됩니다.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C appdemo2 -f win32.mk
./out/dbg/appdemo2_win32_x64_a.exe
```

실행 파일은 `libexux`와 `libex2`를 정적으로 연결합니다.
외부 라이브러리의 DLL은 실행 환경의 `PATH`에서 찾을 수 있어야 합니다.
글꼴과 이미지는 [appdemo/res](../appdemo/res/)를 사용합니다.
앱을 종료한 뒤 같은 셸에서 `make -C appdemo2 -f win32.mk test`를 실행해주세요.
[메시지 처리 시험](../libex2/exux/tests/win32/message.cpp)은 단일 스레드와 두 스레드에서
메시지 조회 중의 잠금 소유권, 대화상자 재진입과 종료 코드 보존을 확인합니다.
[Windows 회귀 시험](../libex2/exux/tests/appdemo2/win32.cpp)은 임시 작업 디렉터리에서 앱을 실행해
윈도우 소유 스레드, 크기 변경, 파이프, 입력 기록, 캡처와 종료를 확인합니다.
실제 이동·크기 조절 중에도 시계가 바뀌는지 확인하려면 다른 appdemo2를 모두 종료한 뒤
같은 셸에서 `make -C appdemo2 -f win32.mk test WIN32_TEST_ARGS=--move-size`를 실행해주세요.
이 선택 시험이 끝날 때까지 마우스 조작은 피해주세요.
명명된 파이프, 표준 입력 리디렉션과 녹화·재생 예제는
[명령과 입력 자동화](../docs/extk.api/intro/appdemo2-09.md)에 있습니다.

### Linux에서 빌드하기

`extk-1.2/`에서 `make appdemo2 CONF_X11=y`로 빌드하거나 `extk-1.2/appdemo2/`에서 아래 표의 명령을
실행합니다.
필요한 `libex2`와 `libexux`는 같은 백엔드와 아키텍처로 함께 빌드됩니다.
표의 산출물 경로는 `extk-1.2/`를 기준으로 합니다.
기본 경로는 `out/dbg/`이고 `make release` 또는 환경 변수·명령줄의 `RELEASE_BUILD=y`는 `out/rel/`을
사용합니다.
디버그와 릴리스의 파일명은 같습니다.
`make OUTDIR=경로`로 지정한 디렉터리를 그대로 사용하므로 두 구성을 함께 보관하려면 서로 다른 경로를
지정합니다.

`appdemo2`의 [Makefile](Makefile)은 기본적으로 두 라이브러리를 정적 링크합니다(`LINK_LIBEX2_AR=y`).
정적 링크 실행 파일은 `_a.bin`으로 끝납니다.
공유 링크(`LINK_LIBEX2_AR=n`)는 아키텍처 뒤에 바로 `.bin`을 붙입니다.
두 방식은 같은 오브젝트 디렉터리를 사용합니다.

| 명령 | 산출물 | 비고 |
| --- | --- | --- |
| `make CONF_X11=y -j$(nproc)` | `out/dbg/appdemo2_x11_x64_a.bin` | 호스트 X11, 개발용 |
| `make -j$(nproc)` | `out/dbg/appdemo2_fb0_x64_a.bin` | 호스트 fb0 백엔드 |
| `make CONF_SDK=MX8 CONF_X11=n -j$(nproc)` | `out/dbg/appdemo2_fb0_a64_a.bin` | i.MX8, AArch64, fb0 |
| `make CONF_X11=y LINK_LIBEX2_AR=n -j$(nproc)` | `out/dbg/appdemo2_x11_x64.bin` | 호스트 X11, 같은 디렉터리의 `libexux_x11_x64.so`와 `libex2_x11_x64.so` 사용 |
| `make CONF_X11=y RELEASE_BUILD=y` | `out/rel/appdemo2_x11_x64_a.bin` | `-O2`, `dprint` 제거 |
| `make CONF_X11=y release` | `out/rel/appdemo2_x11_x64_a.bin` | 위와 같고 strip까지 |
| `make CONF_X11=y LINK_LIBEX2_AR=n release` | `out/rel/appdemo2_x11_x64.bin` | 호스트 X11, 릴리스 공유 라이브러리 사용 |

호스트에서 `make test`로 fb0의 회전 화면에서 왕복 드래그와 탭을 구분하는지 확인합니다.
이 테스트는 메모리 캔버스와 합성 터치 좌표를 사용합니다.
`xvfb-run -a make CONF_X11=y test`는 임시 디렉터리에서 중첩 편집기의 키 입력과 설정 저장·취소를
확인합니다.
두 명령 모두 `LINK_LIBEX2_AR=n`을 추가하면 공유 라이브러리로 검사합니다.

i.MX8 교차 빌드는 호스트와 별도 셸에서 SDK 환경을 적용한 뒤 실행합니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n -j$(nproc)
```

`make install CONF_X11=y`는 `../pkg/bin_x11_x64/`에 실행 파일, 글꼴 두 개, 정보 페이지 이미지를
설치합니다.
공유 빌드에서는 두 공유 라이브러리도 복사합니다.
i.MX8은 SDK 환경에서 `make install CONF_SDK=MX8 CONF_X11=n`을 실행해 `../pkg/bin_fb0_a64/`를
준비합니다.

## 패키지 설치

Linux x86-64에서 `extk-1.2/`로 이동해 다음 명령을 실행해주세요.
`PKGDIR`로 설치 디렉터리를 바꿀 수 있습니다.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

## 실행

### Windows 콘솔에서 로그 보기

Visual Studio 2022에서 `Debug | x64`로 빌드한 뒤 저장소 루트의 PowerShell에서 실행해주세요.
Visual Studio 2026을 사용했다면 경로의 `build-vs2022`를 `build-vs2026`으로 바꿔주세요.

```powershell
Set-Location .\extk-1.2\build-vs2022\appdemo2
.\x64\Debug\appdemo2.exe
```

윈도우를 열어 둔 상태에서 같은 디렉터리의 다른 PowerShell로
`.\appdemo2ctl.ps1 'page 1' 'capture anim.png'`를 실행하면 애니메이션 화면을 저장합니다.
앱을 닫은 후 다음 명령으로 표준 입력을 전달하고 로그를 UTF-8로 확인하면 됩니다.

```powershell
@('help', 'dp', 'quit') | Set-Content -Encoding ascii stdin-test.actions
cmd.exe /d /c 'x64\Debug\appdemo2.exe < stdin-test.actions > appdemo2.log 2>&1'
Get-Content -Encoding utf8 .\appdemo2.log
```

### Linux 호스트와 i.MX8

호스트에서는 `extk-1.2/appdemo2/`에서 실행합니다.

```sh
DISPLAY=:0 ../out/dbg/appdemo2_x11_x64_a.bin
```

i.MX8에서는 앱을 배포한 디렉터리에서 다음 명령을 실행해주세요.
앱은 화면을 fb0에 출력하고 evdev로 입력을 받습니다.

```sh
./appdemo2_fb0_a64_a.bin
```

- 작업 디렉터리의 `appdemo2.ini.lock`을 잠그고 최신 `appdemo2.ini`에 변경한 항목을 합칩니다.
  [저장 코드](src/env.cpp)는 Linux에서 `rename()`, Windows에서 `MoveFileExW()`로 파일을 교체합니다.
- Linux에서는 `/tmp/appdemo2.fifo`를 만든 인스턴스가 종료할 때 FIFO를 지웁니다.
  Windows에서는 `\\.\pipe\appdemo2`를 사용합니다.
  추가 인스턴스는 표준 입력을 리디렉션해 제어해주세요.
- 글꼴과 이미지는 `extk-1.2/appdemo/res/`에서 가져옵니다.
  Linux의 탐색 순서는 `res`, `../res`, `../../res`, `appdemo/res`, `../appdemo/res`,
  `../../appdemo/res`, `../../../appdemo/res`입니다.
  모두 없으면 실행 파일 기준 `res`와 `../../appdemo/res`를 확인합니다.
  Windows에서는 상위 디렉터리 두 곳을 더 확인합니다.
  작업 디렉터리에서 찾지 못하면 실행 파일 디렉터리에서 같은 순서로 다시 검색합니다.
  [리소스 탐색 순서](../docs/extk.api/intro/appdemo2-07.md)에서 전체 경로를 확인하면 됩니다.
  타깃에 배포할 때는 실행 파일 옆에 `res`를 같이 둡니다.
- X11 윈도우의 크기를 바꾸면 캔버스와 화면 백버퍼를 새 크기로 맞추고 페이지와 열린 대화상자를 다시
  배치합니다.
  최소 크기는 640×360입니다.
- fb0에서 `fb0_rotate`가 90° 또는 270°이면 캔버스의 너비와 높이를 맞바꿉니다.
  터치에는 출력의 역변환을 적용합니다.
  PNG는 회전 전 캔버스 기준입니다.

i.MX8 디버깅은 `TARGET_IP`에 보드 IP를 지정한 뒤 `extk-1.2/appdemo2/`에서
`./deploy-remote-arm.sh "$TARGET_IP" appdemo2_fb0_a64_a.bin`으로 시작합니다.
[배포 스크립트](deploy-remote-arm.sh)는 기본적으로 `../out/dbg/`에서 실행 파일을 찾습니다.
릴리스 빌드를 배포하려면 같은 파일명으로
`RELEASE_BUILD=y ./deploy-remote-arm.sh "$TARGET_IP" appdemo2_fb0_a64_a.bin`을 실행합니다.
이때 `../out/rel/`을 사용합니다.
환경 변수 `OUTDIR`를 지정하면 그 경로가 우선합니다.
스크립트는 바이너리와 `appdemo/res` 전송을 마친 뒤 기존 배포 경로의 앱과 디버거를 종료하고 새 파일을
설치합니다.
다른 프로세스가 명령 FIFO를 사용 중이면 설치를 중단합니다.
공유 링크를 선택했다면 `appdemo2_fb0_a64.bin`을 배포하고 같은 빌드의 `libexux_fb0_a64.so`와
`libex2_fb0_a64.so`를 보드의 실행 파일 옆에 둡니다.

## 조작

| 입력 | 동작 |
| --- | --- |
| 화살표, Tab / Shift+Tab | 포커스 이동(런타임에 수집한 포커스 링) |
| Space, Enter | 포커스 위젯 활성화 |
| F1 ~ F3 | 페이지 전환 |
| F4 | 리스트뷰 데모 열기 |
| F6 | 사용자 편집의 입력 모드 전환 |
| Home | 현재 페이지의 메뉴 항목으로 포커스 이동 |
| Esc | 열린 팝업을 닫거나 임시 입력 필터를 해제. 평소에는 종료 |
| 터치/마우스 | 버튼 누름, 길게 누르면 자동 반복 |
| 마우스 이동·클릭 / 터치 | 포인터 위치에 원을 표시한 뒤 마지막 입력에서 약 1초 안에 사라짐 |
| About 이미지 누른 채 끌기 | 이미지가 본문 영역 안에서 이동 |
| 팝업 제목 누른 채 끌기 | 팝업이 윈도우 안에서 이동 |

대화상자가 떠 있으면 모든 키가 대화상자로 갑니다.
리스트뷰 대화상자에서는 위/아래와 PgUp/PgDn, Home/End가 리스트뷰로 전달됩니다.
[메시지 팝업](src/view/wgtpopup.cpp)은 본문을 여러 줄로 나누고 높이를 조절합니다.
윈도우 안에 본문이 다 들어가지 않으면 위아래 방향키로 스크롤합니다.
Home은 처음으로, End는 끝으로 이동합니다.
Enter와 Space는 포커스된 버튼을 실행하고, Esc는 취소합니다.
Tab과 좌우 키는 OK와 취소 사이의 포커스를 이동합니다.
팝업 패널 안에서는 뒤 화면이 약 5% 비칩니다.

## FIFO와 표준 입력 명령

Linux의 FIFO와 Windows의 [명명된 파이프](../docs/extk.api/intro/appdemo2-09.md), 리디렉션한 표준
입력은 같은 명령을 받습니다.
Main Watch(`gWatchApp`)가 입력원별로 명령을 모아 GUI 스레드(`gWatchGui`)에 전달합니다.
GUI 타이머가 한 줄씩 실행하고 마지막 줄까지 처리하면 Main Watch가 그 입력원을 다시 읽습니다.
예를 들어 `click` 다음 줄에 `capture`를 보내면 클릭으로 열린 팝업이 PNG에 담깁니다.
다음은 Linux에서 이미 실행 중인 앱에 명령을 보내는 예입니다.

```
[ -p /tmp/appdemo2.fifo ] && echo 'page 1' > /tmp/appdemo2.fifo
```

| 명령 | 동작 |
| --- | --- |
| `help` | 명령 목록 출력 |
| `page <n>` | 0~2번 페이지로 전환 |
| `about` | 정보 모달 대화상자 표시 |
| `list` | 리스트뷰 데모 대화상자 표시 |
| `user` | 사용자 리스트뷰 열기 |
| `settings` | 스킨과 언어 설정 대화상자 표시 |
| `capture <파일 경로>` | 현재 앱 윈도우를 새 PNG 파일로 저장 |
| `enum` | 위젯 트리와 각 위젯의 기하 정보 출력 |
| `widget [activate] <경로>` | 이름으로 위젯을 찾아 활성화 |
| `widget focus <경로>` | 이름으로 위젯을 찾아 키보드 포커스 이동 |
| `key <이름>` | 합성 키 입력. up, down, left, right, tab, shift+tab, home, end, pgup, pgdn, backspace, delete, enter, space, esc, f1~f4, f6 또는 10진수·16진수 키 코드가 가능합니다. `key down`, `key 40`, `key 0x28`은 같은 입력입니다. |
| `click <x> <y>` | 합성 터치 한 번(누름 + 뗌) |
| `drag <x> <y> <x2> <y2>` | 합성 드래그. 누름 + 이동 8회 + 뗌 |
| `dp`, `dp <level>` | 현재 로그 설정 조회 또는 전체 상세도 변경 |
| `dp evt [level]` | 입력 이벤트와 리스트뷰의 휠 스크롤 추적(디버그) |
| `dp fps [level]` | 출력 클립 추적 (디버그) |
| `dp msg [level]` | `WM_COMMAND`와 앱 정의 메시지 추적 |
| `dp cbtrk [level]` | 콜백과 대상 위젯, 호출 유형 추적 |
| `quit` | `ExQuitMainLoop()`로 GUI 루프 종료 요청 |
| `halt` | `gWatchGui.setHalt()`로 GUI 루프 종료 요청 |

`dprint`는 `dp`와 같은 명령입니다.
전체 상세도는 디버그 3, 릴리스 0이고 항목별 기본 레벨은 9입니다.
항목 이름만 지정하면 레벨을 0으로 설정합니다.
항목별 변경은 INI에 저장되므로 [실습](../docs/extk.api/intro/appdemo2-09.md) 후에는 기존 값을
복원합니다.

`key`/`click`/`drag`는 실제 입력과 같은 경로로 메시지를 넣기 때문에, 키보드도 터치 패널도 없는
보드에서 동작을 확인하거나 데모 진행을 스크립트로 만들 때 씁니다.
`click`과 `drag`에는 논리 화면 좌표를 넣습니다.
evdev의 원시 터치 좌표는 메시지를 보내기 전에 보정합니다.
합성 드래그와 터치 모두 이동 이벤트 병합을 끕니다.

```
if [ -p /tmp/appdemo2.fifo ]; then
    printf '%s\n' 'list' 'drag 362 280 362 100' 'key end' 'key enter' > /tmp/appdemo2.fifo
fi
```

`enum`에 표시되는 위젯 이름을 `/`로 연결하면 1~255바이트의 경로를 지정할 수 있습니다.
위젯 트리에서 이름이 유일하면 이름만 쓸 수도 있습니다.
예를 들어 아래 스크립트는 설정을 열고 Day 스킨과 한국어를 선택한 뒤 저장합니다.
활성화 명령은 포인터 위치와 윈도우 크기에 관계없이 위젯의 기존 동작을 실행합니다.
현재 화면에 보이고 활성화된 위젯만 지정할 수 있습니다.
모달 팝업이 열려 있으면 맨 앞 팝업의 위젯만 조작할 수 있습니다.

```sh
cat > settings.actions <<'EOF'
widget menu/menu_6
widget WgtSettings/settings_day
widget WgtSettings/settings_korean
widget WgtSettings/settings_save
EOF

[ -p /tmp/appdemo2.fifo ] && cat settings.actions > /tmp/appdemo2.fifo
# 또는 새 인스턴스의 표준 입력으로 실행
../out/dbg/appdemo2_x11_x64_a.bin < settings.actions
```

### 명령으로 PNG 캡처

`capture`는 대기 중인 그리기를 반영하고 앱의 캔버스를 PNG로 저장합니다.
X11 윈도우 크기를 바꾼 뒤에는 변경된 크기로 저장됩니다.
상대 경로는 앱의 실행 디렉터리를 기준으로 하고, 공백이 들어간 경로는 명령 뒤에 그대로 씁니다.
새 파일을 만들며 경로가 이미 있으면 오류를 출력합니다.
저장되면 표준 출력에 `capture: saved <파일 경로>`가 표시됩니다.
[PNG 저장 구현](src/lcdout.cpp)

```sh
[ -p /tmp/appdemo2.fifo ] && printf '%s\n' 'widget menu/menu_6' 'capture settings view.png' > /tmp/appdemo2.fifo
printf 'page 2\ncapture about.png\nquit\n' | ../out/dbg/appdemo2_x11_x64_a.bin
```

## 입력 녹화와 재생

Linux와 Windows에서 `--record FILE`로 실행하면 윈도우에 도착한 입력을 새 파일에 기록합니다.
마우스 왼쪽 버튼·이동·휠, 키와 문자, fb0 터치, `key`·`click`·`drag`로 합성한 입력이 포함됩니다.
파일에는 윈도우 기준 좌표와 첫 입력부터의 경과 시간이 기록됩니다.
기존 파일은 덮어쓰지 않습니다.
녹화를 마치려면 윈도우를 닫거나 `quit`을 보내주세요.
다음 예제는 Linux X11의 `extk-1.2/appdemo2/`를 기준으로 합니다.

```sh
../out/dbg/appdemo2_x11_x64_a.bin --record demo.inputs
# UI에서 재현할 동작을 수행한 뒤 앱 종료
../out/dbg/appdemo2_x11_x64_a.bin --replay demo.inputs
```

`--replay`는 저장된 입력을 원래 순서와 간격에 맞춰 앱에 다시 전달합니다.
데모 시연, 사용자 편집 절차, 팝업 드래그 같은 동작을 반복 실행하는 자동화에 쓸 수 있습니다.
좌표 입력을 재현할 때는 녹화와 같은 윈도우 크기와 초기 화면 상태로 시작합니다.
재생이 끝난 뒤에도 윈도우가 열려 있어 마지막 화면을 확인할 수 있습니다.
녹화에 앱을 닫는 키 입력이 들어 있으면 그 입력도 재생됩니다.
`widget`·`page`처럼 동작을 직접 요청하는 명령은 위의 `settings.actions`처럼 별도 스크립트로 저장해
반복 실행합니다.

## 반투명 위젯의 부분 갱신과 부하

appdemo2는 팝업 패널을 불투명도 95%, 패널 바깥의 어두운 배경을 55%로 합성합니다.
리스트뷰 선택 행과 About 이미지에도 알파를 적용합니다.
반복 갱신의 합성 범위는 알파 값과 별개로 libex2가 계산한 변경 영역과 위젯의 가시 영역으로
제한됩니다.
[알파 값 초기화](src/res.cpp) · [팝업 합성](src/view/drawing.cpp)

1. `ExWidget::damage()`는 위젯의 가시 영역을 캔버스 갱신 영역에 합칩니다.
   레이아웃이나 표시 상태가 바뀌면 `ExRender`의 컬링 단계가 변경 전후 영역을 포함하고, 위젯에 불투명
   영역이 지정되어 있으면 그 뒤의 가시 영역을 제외합니다.
   [ExWidget::damage](../libex2/extk/exwidget.cpp) · [ExRender 컬링](../libex2/extk/exrender.cpp) ·
   [불투명 영역 계산](../libex2/extk/exwidget.cpp)
2. 그리기 단계는 변경 영역과 겹치지 않는 위젯의 그리기 콜백을 건너뜁니다.
   Cairo 구성에서 `AppGl`은 콜백에 전달된 영역의 사각형들을 `cairo_clip()`에 적용합니다.
   EXGL 구성에서는 `ExglCtx`가 같은 영역으로 그리기를 제한합니다.
   겹치는 반투명 위젯은 그 클립 안에서만 아래 레이어와 합성됩니다.
   [ExRender 그리기](../libex2/extk/exrender.cpp) · [AppGl 클립](../appcommon/appgl.cpp) ·
   [Cairo 클립 문서](https://www.cairographics.org/manual/cairo-cairo-t.html#cairo-clip)
3. Linux에서 `LcdOut::onFlush()`는 `render(painted)`로 받은 사각형을 복사합니다.
   Cairo는 사각형을 하나의 클립에 합치고 EXGL은 `ExglPresenter`로 각 사각형을 복사합니다.
   X11에서는 각 사각형을 `XPutImage()`로 전송합니다.
   위쪽 시계와 아래쪽 상태 표시만 바뀌면 그 사이의 픽셀은 건너뜁니다.
   [출력 클립](src/lcdout.cpp) · [X11 전송](src/lcdout.cpp) · [시계 갱신](src/view/wndmain.cpp)

팝업을 열거나 닫을 때는 윈도우 전체에 걸친 어두운 배경도 바뀝니다.
제목을 끌 때는 현재 구현이 윈도우 전체 크기의 팝업 위젯을 다시 배치하므로 전체 화면이 갱신될 수
있습니다.
X11 노출 이벤트에서는 준비된 마지막 프레임을 전체 전송하는 경로도 있습니다.
[팝업 레이아웃](src/view/wndmain.cpp) · [제목 드래그](src/view/popupdrag.cpp) ·
[X11 노출 처리](src/lcdout.cpp)

### X11 갱신 면적 확인

[시계와 상태 표시](src/view/wndmain.cpp)만 바뀌면 `dp fps 0`으로 200×44와 280×30 두 클립을 확인할 수
있습니다.
합계는 17,200픽셀입니다.
800×480 윈도우의 4.48%, 1142×622 윈도우의 2.42%에 해당합니다.
한 프레임에 여러 클립이 찍힐 수 있습니다.
[출력 경로와 회전](../docs/extk.api/intro/appdemo2-06.md)과
[장면별 비교 방법](../docs/extk.api/intro/appdemo2-11.md)에서 재현 명령과 계산식을 확인할 수
있습니다.

[setPaneOpaque()](src/view/drawing.cpp)는 완전히 불투명한 부분만 `setOpaqueRegion()`에 등록합니다.
둥근 모서리와 반투명 팝업은 아래쪽을 다시 그려 합성합니다.

## 참고한 libex2 패턴

[WgtButton](src/view/wgtbutton.h)의 상속 순서는
`ExWidget → ExBasic → ExLabel → ExButton → WgtButton`입니다.
[ExButton](../libex2/exux/exbutton.cpp)은 기본적으로 `ExLabel::paintContent()`로 이미지와
텍스트를 그립니다.
[WgtButton::init()](src/view/wgtbutton.cpp)은 그리기 콜백을 교체합니다.
앱의 `onDraw()`는 선택한 그리기 방식으로 버튼 배경과 텍스트를 그립니다.

- `ExDrawFunc(this, &C::onDraw)`로 그리기 콜백을 연결하고 한 번 그릴 때마다 `AppGl`을 하나
  만듭니다.
  Draw 콜백은 위젯 상태를 읽고 전달받은 영역에만 그립니다.
  위젯 조작과 `damage()` 호출은 Draw 콜백 밖에서 처리합니다.
- 버튼마다 `tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)`로 활성화 리스너를
  GUI 스레드의 고정 풀에 복사해 등록합니다.
  콜백은 `Ex_Continue`, `Ex_Break`, `Ex_Remove`를 조합해 반환합니다.
- 메인 윈도우는 `tryAddFilterCopy()`로 필터를 등록하고 `addHandler(mainHandler)`로 핸들러를
  등록합니다.
  `WM_SIZE`는 크기가 바뀔 때만 레이아웃을 돌리므로, 최초 레이아웃은 `WM_CREATE` 필터에서
  `window->layout(rc)`를 호출하고 `Ex_Break | Ex_Remove`를 반환해 스스로 빠집니다.
- `Ex_CbButRepeat`에서 `cbinfo->exmsg`는 최초 누름 메시지의 복사본이며 콜백 안에서만 유효합니다.
- `flushFunc`에서는 `render(painted)`를 호출하고 `painted`가 비어 있으면 전송을 생략합니다.
- X11 이벤트는 메인 윈도우를 만든 뒤 `gWatchGui`에 등록합니다.
  `Expose`는 `WM_PAINT`로 보내고, `paintFunc`는 마지막 프레임을 재전송합니다.
  큐가 가득 차면 [WatchGui::postX11()](src/watch.cpp)이 남은 메시지를 `x11_pending`에 보관합니다.
  다음 X11 이벤트를 읽기 전에 이 메시지부터 다시 보냅니다.
- 터치와 합성 포인터 메시지는 `ExPostMessage(em, throttle)`로 발행합니다.
  큐에서 메시지를 복사하고 GUI 스레드를 깨웁니다.
  큐가 빌 때까지 후속 메시지는 같은 깨우기 알림을 사용합니다.
  evdev는 원시 좌표와 접촉 상태를 유지하고 `SYN_REPORT`에서 보정된 메시지를 발행합니다.
- [`WndMain`](src/view/wndmain.h)의 `displayTimer`는 메인 스레드에서 시각과 로봇 위상,
  커서 불투명도를 계산합니다.
  `window.start(gWatchApp)`에서 전달받은 Main Watch에 이 타이머를 등록합니다.
  GUI 스레드는 알림 하나로 세 항목의 최신 값을 받아 각 위젯에 반영합니다.
  Linux는 `gWatchGui.postFrame()`을, Windows는 `PostMessageW()`와 `WM_APP_FRAME`을 씁니다.
  윈도우를 정리하기 전에 `stopDisplay()`가 Main Watch의 잠금을 잡고 타이머를 해제합니다.
  입력 재생은 `ExTimer::initBound()`로 `exWatchDisp`에 등록합니다.
- 리스트뷰 행과 스크롤바 트랙은 `Ex_CbButPress`에서 `setCapture()`로 포인터를 캡처합니다.
  아래 버튼은 스크롤할 수 있을 때만 캡처하고 위 버튼은 캡처하지 않습니다.
  포인터가 행 밖으로 나가도 같은 위젯이 이동과 뗌 메시지를 받으며, 버튼을 놓으면 캡처를 해제합니다.
- 모달 팝업의 제목을 끌 때도 포인터를 캡처합니다.
  패널과 자식 위젯을 함께 옮깁니다.
  테두리를 포함한 이동 전후의 영역이 겹치면 두 영역을 감싸는 사각형 하나를 다시 그립니다.
  두 영역이 떨어져 있으면 각각 다시 그립니다.
  한 프레임에 여러 번 이동하면 갱신 영역이 여러 띠로 나뉠 수 있습니다.
  이때 패널 전체가 갱신 영역에 들어오면 제목과 안내 문구는 패널 사각형 하나에 그립니다.
  윈도우 크기가 바뀌면 패널 위치를 다시 제한합니다.
- 커서 표시는 포인터 메시지를 읽은 뒤 원래 처리로 넘깁니다.
  연속 입력을 받으면 마지막 입력 시각을 갱신합니다.
  약 650ms 동안 원을 유지하고 약 350ms에 걸쳐 알파를 줄입니다.
  위치 이동에는 `setPos()`, 페이드에는 표시 위젯의 `damage()`를 씁니다.
- 위젯 페이지의 임시 입력 필터는 `tryAddFilterCopy()`로 설치하고 `inputFilter.unbind()`로
  해제합니다.
  녹화와 커서 표시가 입력을 먼저 관찰합니다.
- [ExListView](../libex2/exux/exlistview.cpp)는 스크롤 손잡이를 그리거나 끌 때
  `exScrollThumbRect()`로 손잡이 위치와 크기를 계산합니다.

[windows-icu]: https://learn.microsoft.com/en-us/windows/win32/intl/international-components-for-unicode--icu-
