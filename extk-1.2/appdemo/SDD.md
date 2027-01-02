# appdemo 소프트웨어 상세 설계서

[English](SDD.en.md)

[통합 설계](../docs/devnote/22_Integrated_Design.md) · [appcore 상세 설계](../appcore/SDD.md)

[실행 안내](../docs/refdoc/ko/app/appdemo.md) ·
[appcore 연동 구조](#56-appcore-4채널-통신) ·
[메시지 API](../docs/refdoc/ko/api/Global.md#onxeventsample) ·
[AppGl API](../docs/refdoc/ko/api/AppGl.md) · [검증 절차](#11-검증-절차)

## 1. 목적과 범위

appdemo는 `libex2`로 만든 화면이 사용자 입력에 어떻게 반응하는지 보여 줍니다.
위젯과 메뉴를 조작하면서 포커스 이동, 모달 대화상자 동작과 화면의 부분 갱신을 확인하면 됩니다.
메인 윈도우 아래쪽에서 두 번째 버튼인 `Right Panel`을 누르면 오른쪽 패널이 나타납니다.
`Move Left` 또는 `Move Right`를 길게 눌러 패널을 옮겨보면 됩니다.
왼쪽 패널의 `Draw Trace`로 그리기 영역을 표시할 수 있습니다.
오른쪽 맨 위의 `Run appcore`를 누르면 자체 시험 결과가 메인 윈도우 가운데에 나타납니다.
바로 아래의 `Connect 4`를 누르면 오른쪽 절반에서 네 채널의 TCP 응답이 스크롤됩니다.

이 문서는 [appdemo 소스](src/)와 [libex2 코어](../libex2/)에서 확인한 동작과 제약을 기록합니다.
Linux X11과 프레임버퍼(fb0) 경로를 구분합니다.
Windows에만 있는 동작은 별도로 표시합니다.
제품별 메뉴 기능, 설정 저장 정책과 성능 목표는 [확인할 항목](#10-요구사항과-확인할-항목)에
남겼습니다.

## 2. 실행 환경과 구성

### 2.1 호스트 빌드

Linux x86-64 호스트의 `extk-1.2/`에서 다음 명령을 실행해주세요.
그리기 방식은 앱에서 선택합니다.
두 구성 모두 [extk2.h](../libex2/extk/extk2.h)를 포함하고 EXGL을 내장한 `libex2`를 링크합니다.
`CONF_CAIRO`를 생략하거나 `n`으로 지정하면 [EXGL](EXGL.md)로 빌드하며
실행 파일명에 `_exgl`이 붙습니다.
`CONF_CAIRO=y`를 지정하면 Cairo로 빌드하며 실행 파일명에서 `_exgl`이 빠집니다.
[`make -C appdemo both`](Makefile)는 같은 `libex2`로 두 구성을 차례로 빌드합니다.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

같은 경로에서 `make CONF_X11=y CONF_CAIRO=y appdemo`로 빌드하면 실행 파일은
`out/dbg/appdemo_x11_x64_a.bin`입니다.
Visual Studio 2022·2026에서도 기본값은 EXGL입니다.
MSBuild에서는 `/p:CONF_CAIRO=y`로 Cairo를 선택합니다.

| 설정 | 동작 |
| --- | --- |
| `CONF_X11=y` | X 서버의 24비트 또는 32비트 TrueColor 화면을 사용합니다. 표시용 XImage는 픽셀당 32비트입니다. |
| `CONF_X11=n` | 기본 구성입니다. 화면은 `/dev/fb0`, 터치는 `/dev/input/event2`를 사용합니다. |
| `LINK_LIBEX2_AR=y` | [앱 Makefile](Makefile)의 기본값입니다. 정적 링크 파일명에는 `_a`가 붙습니다. `n`이면 공유 라이브러리를 사용합니다. |
| 디버그 / 릴리스 | C++17로 빌드합니다. 기본값은 `out/dbg`와 `-O0 -g`입니다. `RELEASE_BUILD=y` 또는 릴리스 배리언트에서는 `out/rel`과 `-O2`를 사용합니다. 두 구성 모두 `_DEBUG`와 `DPRINT`를 정의합니다. |

### 2.2 i.MX8 교차 빌드

Linux의 별도 셸에서 `extk-1.2/`로 이동한 후 SDK를 설정해주세요.
Cairo로 정적 링크한 실행 파일은 `out/dbg/appdemo_fb0_a64_a.bin`입니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n CONF_CAIRO=y appdemo
```

### 2.3 초기 설정

[initEnv()](src/env.cpp)는 기본값을 설정하고 작업 디렉터리의 `ex2demo.ini`가 있으면 설정을 읽은 뒤
로캘을 적용합니다.
Linux에서 기존 설정 파일을 읽는 중 오류가 발생하면 파일을 그대로 두고 시작을 중단합니다.
[loadEnv()](src/env.cpp)는 줄 전체를 읽으므로 긴 주석 뒤의 설정도 처리합니다.
숫자 전체가 `int32`로 변환되지 않거나 `wnd.w`와 `wnd.h`가 양수가 아니면 그 값을 무시합니다.
`locale`은 버퍼에 들어가는 유효한 UTF-8 문자열만 사용합니다.
기본 윈도우 크기는 800×480입니다.
X11의 표시 버퍼는 1280×720입니다.
fb0에서는 드라이버가 보고한 해상도와 한 줄의 바이트 수를 사용합니다.
설정 파일의 `wnd.x=5`, `wnd.y=5`와 별도로 X11의 [윈도우 생성 코드](src/view/wndmain.cpp)는 초기
위치를 (0, 100)으로 요청합니다.
윈도우 관리자가 실제 위치를 정할 수 있습니다.
Windows에서는 프로필에서 클라이언트 영역의 위치와 크기, 최대화 여부를 읽습니다.
일반 크기로 시작하면 운영체제의 제목 표시줄과 테두리를 숨깁니다.
최대화 상태로 다시 시작할 때는 복원 버튼을 사용할 수 있도록 제목 표시줄을 표시합니다.

## 3. 모듈과 스레드

![GUI 스레드가 X11 입력을 처리하고 화면을 전송한 뒤 또는 전송을 생략할 때 Xlib 대기열을 다시 확인하는 경로](img/x11-events.svg)

[X11 입력과 화면 갱신 원본 보기](img/x11-events.svg)

| 객체와 소스 | 역할 |
| --- | --- |
| [WatchApp::runApp()과 WatchGui::runGui()](src/appdemo.cpp) | 메인 스레드에서 환경·리소스와 공통 I/O를, GUI 스레드에서 화면 장치와 윈도우·위젯을 초기화하고 정리합니다. |
| [WatchGui gWatchGui](src/watch.cpp) | GUI 스레드에서 윈도우 메시지, 위젯 타이머와 명령 콜백을 처리하고 애니메이션 값을 위젯에 반영합니다. X11 연결 또는 fb0 터치 장치를 감시합니다. |
| [WatchApp gWatchApp](src/watch.h) · [gWatchdog](src/wdmgr.cpp) | 메인 스레드에서 시험 타이머와 `WndMain`이 등록한 애니메이션 타이머를 실행합니다. Linux에서는 표준 입력·FIFO·워치독을, Windows에서는 이벤트와 디렉터리 변경 알림을 처리합니다. |
| [CoreClient](src/coreclient.h) | `APPDEMO_CORE`로 지정한 [appcore 서버](../appcore/SDD.md#5-appdemo-연동)와는 Main Watch에서 통신합니다. `Connect 4`는 `WatchNet`에서 채널마다 별도의 객체를 사용합니다. |
| [WatchNet gWatchNet](src/watchnet.h) | `Connect 4`로 작업 스레드 하나를 시작합니다. `IoMux`에 TCP 소켓 네 개를 등록하고 채널별 송수신과 시간 초과를 처리합니다. |
| [gWatchDev, gWatchMap](src/watch.h) | Linux의 `--watch-pilot`과 `--watch-pilot-batch` 시험에서만 두 작업 스레드를 시작합니다. |
| [CoreTest](src/coretest.cpp) | `appcore`를 인자 없이 실행합니다. 자식별 전용 파이프로 명령을 보내고 표준 출력에서 시험 결과, 서버 포트와 설정 확인을 읽습니다. |
| [WgtCoreTest](src/view/wgtcoretest.cpp) | 메인 윈도우에서 자체 시험을 시작하고 항목별 판정과 합계를 표시합니다. |
| [WgtChannels](src/view/wgtchannels.cpp) | GUI 스레드에서 서버 프로세스 하나를 관리하고 네 채널의 응답과 상태를 반투명 터미널에 표시합니다. |
| [gWndMain](src/view/wndmain.cpp) | `ExApp::mainWnd`로 등록됩니다. 위젯 트리와 메뉴, 키 탐색, 백버퍼와 뷰어를 관리하며 애니메이션 타이머와 최신 값을 보관합니다. |
| [gLcdOut](src/lcdout.cpp) | 윈도우 캔버스의 픽셀을 출력 표면으로 복사해 X11 또는 fb0에 표시합니다. |
| [env](src/env.h) · [res](src/res.cpp) | 표시 장치, 터치 보정과 로그 설정 및 글꼴·이미지·색상 리소스를 관리합니다. |

## 4. 시작과 종료

1. [main() 또는 wWinMain()](src/appdemo.cpp)이 `ExApp::init(&gWatchApp, …)`으로 Main Watch를
   지정합니다.
   GUI 모드에서 `gWatchApp.runApp()`은 `init(16U, 0U)`로 Main Watch를 초기화합니다.
   `initEnv()`와 [initRes()](src/res.cpp)로 환경과 리소스를 준비한 뒤 `startup()`에서
   공통 I/O와 타이머를 등록합니다.
2. 메인 스레드는 Main Watch를 잠그지 않은 상태에서 [ExApp::runGui()](../libex2/extk/exapp.cpp)를
   호출합니다.
   새 GUI 스레드는 `gWatchGui`를 잠그고 `gWatchGui.runGui()`를 실행합니다.
3. Linux에서는 [WatchGui::startup()](src/watch.cpp)이 화면 장치를 엽니다.
   X11에서는 `ExApp::initX11()`로 연결을 열고 입력 콜백을 등록합니다.
   [LcdOut::init()](src/lcdout.cpp)은 EXGL 출력 버퍼를 연결하거나 Cairo 표면을 만듭니다.
   GUI 스레드는 `startup()`과 Linux의 출력 초기화에 성공하면 `gWatchGui.ready`를 설정합니다.
4. GUI 스레드에서 메인 윈도우를 준비합니다.
   Linux에서는 명령 콜백을 등록하고 `flushFunc`에 `LcdOut::onFlush()`를 연결합니다.
5. [`gWndMain->start(gWatchApp)`](src/view/wndmain.cpp)이 위젯과 캔버스를 구성합니다.
   마지막에 `startFrames(app)`을 호출해 글자와 백버퍼 타이머를 시작합니다.
   첫 화면을 그린 뒤 [ExMainLoop()](../libex2/extk/exapp.cpp)에서 메시지, 타이머, 화면
   갱신, 입출력 대기를 반복합니다.
6. `gWndMain->stopFrames()`에서 Main Watch의 잠금을 잡고 애니메이션 타이머를 해제합니다.
   잠금을 푼 뒤 남은 윈도우와 지연 해제 대상을 정리합니다.
   Linux에서는 명령 콜백과 터치 기록, 출력 표면을 정리합니다.
   `gWatchGui.cleanup()`으로 화면 장치를 정리한 뒤 `runGui()`에서 반환합니다.
7. 메인 스레드는 GUI 스레드 종료를 기다린 뒤 `gWatchApp.cleanup()`으로 타이머와 공통 I/O를
   정리하고 `finiRes()`로 글꼴과 이미지를 해제합니다.
   `gWatchGui.ready`가 `true`일 때만 `saveEnv()`를 호출하고 Linux에서는 `sync()`도 호출합니다.
   `gWatchApp.fini()`로 Main Watch를 정리한 뒤 `ExApp::fini()`를 호출합니다.

앱이 정상적으로 종료되면 종료 코드는 0입니다.
`initEnv()`나 `initRes()`가 실패하면 GUI 스레드를 시작하지 않고 `EXIT_FAILURE`를 반환합니다.
`initRes()`가 글꼴이나 이미지를 불러오다 실패하면 이미 확보한 리소스를 해제합니다.
예외를 지원하는 빌드에서 GUI 초기화나 콜백이 예외를 던지면 `WatchGui::runGui()`가
GUI 스레드에서 윈도우와 등록한 콜백, 장치를 정리하고 `EXIT_FAILURE`를 반환합니다.
종료할 때 `saveEnv()`의 결과는 종료 코드에 반영하지 않습니다.

## 5. 화면과 위젯

### 5.1 메인 화면

[WndMain::onLayout()](src/view/wndmain.cpp)은 높이 36픽셀의 제목 영역과 30픽셀의 메뉴 영역을 먼저
배치합니다.
본문에는 하단·왼쪽·오른쪽 패널과 글자를 움직이는 `toy` 위젯이 있습니다.
오른쪽 패널은 처음에 숨겨져 있습니다.
배경과 하단 패널, 백버퍼 뷰어는 드래그할 수 있습니다.
하단 패널은 별도 캔버스를 사용합니다.
EXGL과 Cairo 모두 [하단 패널](src/view/wndmain.cpp)의 초기 크기와 화면 크기를 기준으로
버퍼를 미리 확보합니다.
레이아웃이 바뀌면 EXGL은 `resize()`로 예약 범위 안에서 논리 크기를 조정합니다.
Cairo는 `ensureSize()`로 버퍼를 재사용하고 예약 범위를 넘으면 새로 할당합니다.
두 경로 모두 크기 조정이 실패하면 `Ex_Break`로 패널 배치를 중단합니다.

Windows와 X11에서 제목 위젯을 마우스 왼쪽 버튼으로 끌면 메인 윈도우가 이동합니다.
더블클릭하면 운영체제의 제목 표시줄과 테두리를 표시하거나 숨깁니다.
두 동작은 [WndMain::onTitle()](src/view/wndtitle.cpp)에서 구분합니다.
X11에서는 윈도우 관리자가 표시 상태 변경 요청을 무시할 수 있습니다.
fb0에서는 두 동작을 지원하지 않습니다.

### 5.2 버튼과 동작

[WndMain::initBtn()](src/view/wndmain.cpp)은 [ExWidget 배열](src/view/wndmain.h)의 각 버튼에
`Ex_Selectable`, `Ex_AutoHighlight`와 `Ex_FocusRender`를 설정합니다.
`Ex_CbActivate` 리스너는 GUI 스레드의 `cbpool`에 복사합니다.
[공용 위젯 계층](../docs/extk.api/intro/libex2-05.md#11-위젯-상속-계층도)의 `ExButton`은
`libexux`에서 제공하며 이 앱의 버튼은 `libex2`만으로 구현합니다.

[WndMain::onDrawBtns()](src/view/wndmain.cpp)는 연결된 기능에 맞춰 버튼의 문구를 그립니다.
`enum` 명령과 콜백 로그에서는 위젯 이름으로 구분합니다.

| 패널 | 버튼 문구 | 위젯 이름 | 동작 |
| --- | --- | --- | --- |
| 하단 | `List Widgets` | `btns0-0` | 위젯을 앞뒤 양방향으로 열거하고 로그를 출력합니다. |
| 하단 | `Right Panel` | `btns0-1` | 오른쪽 `panes[2]`의 표시 상태를 전환합니다. |
| 하단 | `Move Left`, `Move Right` | `btns0-2`, `btns0-3` | 오른쪽 패널을 왼쪽이나 오른쪽으로 10픽셀씩 옮깁니다. 누르고 있으면 반복합니다. |
| 하단 | `Exit` | `btns0-4` | `Ex_Halt`를 반환해 종료를 요청합니다. |
| 왼쪽 | `Animate` | `btns1-0` | 왼쪽 패널의 25ms 이동 타이머를 켜거나 끕니다. |
| 왼쪽 | `Setup` | `btns1-1` | 450×300 크기의 [WgtSetup](src/view/wgtsetup.cpp)을 엽니다. |
| 왼쪽 | `Cursor` | `btns1-2` | Windows에서 실제 포인터를 1초 간격으로 앞뒤로 움직입니다. `WndMain`의 `setCursor` 타이머는 GUI 스레드에서 실행합니다. |
| 왼쪽 | `Test Window` | `btns1-3` | [WndTest](src/view/wndtest.cpp) 객체를 생성합니다. Windows에서만 보조 윈도우를 표시하며 하단의 `Close`로 닫습니다. |
| 왼쪽 | `Hold to Log` | `btns1-4` | 누르고 있으면 반복 입력 횟수를 로그에 출력합니다. |
| 왼쪽 | `Draw Trace` | `btns1-5` | 다시 그린 영역의 경계 표시를 전환합니다. |
| 오른쪽 | `Run appcore` | `btns2-0` | 외부 `appcore`의 자체 시험을 실행합니다. |
| 오른쪽 | `Connect 4` / `Disconnect` | `btns2-1` | 로컬 서버 하나에 TCP 연결 네 개를 열거나 닫습니다. |
| 오른쪽 | `btns2-2`∼`btns2-5` | 버튼 문구와 같음 | 버튼 그리기와 포커스를 시연합니다. |

### 5.3 키보드와 메뉴

방향키와 `Tab`은 포커스 표를 따라 이동합니다.
`Shift+Tab`은 역방향입니다.
`Home`과 `Backspace`는 왼쪽 패널의 첫 버튼으로 이동합니다.
일반 `Space`, `Enter` 및 숫자 키패드의 대응 키로 선택한 위젯을 활성화합니다.
메인 화면에서 `Esc`를 누르면 앱 종료를 요청합니다.
appcore 결과 위젯이 열려 있으면 진행 중인 시험을 중지하고 위젯을 닫습니다.

[WgtMenu](src/view/wgtmenu.cpp)는 File, Edit, View, Window, Help와 하위 항목을 관리합니다.
포인터와 방향키, `Home`, `End`, `Tab`, `Shift+Tab`으로 탐색할 수 있습니다.
메뉴가 열려 있을 때 `Esc`는 팝업을 닫습니다.
`WndMain`은 팝업과 하위 메뉴에 타이머를 하나씩 배정해 33ms 간격으로 배경 불투명도를 계산합니다.
팝업을 열 때마다 새 번호를 부여해 닫힌 팝업에 보낼 값은 버립니다.
GUI 스레드는 660ms 뒤에 불투명도가 75%에 이르거나 팝업을 닫으면 갱신을 멈춥니다.
애니메이션을 시작하지 못하면 곧바로 최종 불투명도로 그립니다.
팝업을 열 때 팝업 객체와 항목 배열을 새로 만듭니다.
항목마다 콜백 세 개를 풀에 등록하며, 한 번에 최대 16개 항목을 등록합니다.
등록에 실패하면 새 팝업을 폐기하고 마지막으로 열린 단계에 포커스를 둡니다.
`File → Exit`는 종료 명령을 실행합니다.
다른 시연 항목에는 제품별 처리가 없습니다.

### 5.4 모달과 보조 윈도우

[WgtSetup](src/view/wgtsetup.cpp)은 반투명 배경 위에 청록색 테두리와 두 탭을 그립니다.
제목 표시줄에는 설정 아이콘과 드래그 영역을 나타내는 점무늬를 표시합니다.
오른쪽 위 닫기 버튼은 두 선을 교차해 `×`를 그리며 포인터를 올리면 붉게 강조합니다.
`TCP`와 `Stress Test`는 `WgtPage1`을 공유합니다.
`selectTab()`은 선택한 탭에 따라 조절 버튼 11개 중 4개 또는 7개를 표시합니다.
탭을 바꿔도 설정 위젯과 자식 위젯은 모두 17개입니다.
`F1`과 `F2`는 각각 `TCP`와 `Stress Test`의 첫 항목을 선택합니다.
`F2 → End`는 부하 시험을 켜고 `F2 → Home`은 시험 전의 `TCP` 설정을 복원합니다.
`Esc`는 현재 탭과 설정을 유지한 채 대화상자를 닫습니다.

초기화할 때 필터, 핸들러와 부모의 레이아웃 리스너를 등록합니다.
대화상자 시작 위치는 (300, 200)입니다.
열 때와 제목을 끌 때, 메인 윈도우 크기가 바뀔 때 8픽셀 여백을 두고 위치를 조정합니다.
이 앱에서는 `exWatchDisp`가 가리키는 `gWatchGui`만 [모달 루프](../libex2/extk/exmodal.cpp)에
진입합니다.
Main Watch에서 열기를 요청할 때는 `gWatchGui.post()`로 작업을 전달합니다.
설정 대화상자를 열 때마다 `gWatchGui.beginModal()`로 새 핸들을 받습니다.
`×` 또는 `Esc`를 누르면 `gWatchGui.endModal()`로 응답합니다.
`gWatchGui.runModal()`에서 돌아왔을 때 위젯이 살아 있으면 숨긴 뒤 부모에서 분리합니다.
다음에 열 때 같은 위젯을 다시 사용합니다.
대기 중 위젯이 파괴되면 `gWatchGui.cancelModal()`로 취소합니다.

### 5.5 appcore 자체 시험

Linux x86-64의 X11 환경에서는 [호스트 빌드](#21-호스트-빌드)에 앞서 `extk-1.2/`에서
`make appcore`를 실행해주세요.
Visual Studio에서는 두 프로젝트를 같은 x64 구성으로 빌드해주세요.
하단의 `Right Panel`을 누르면 오른쪽 패널의 첫 두 버튼으로 시험할 수 있습니다.

| 연동 방법 | 실행 주체와 결과 |
| --- | --- |
| [Run appcore](../docs/refdoc/ko/app/appdemo.md#run-appcore) | `appdemo`가 자식 프로세스 하나를 실행하고 자체 시험 12개 판정과 합계를 표시합니다. |
| [Connect 4](#56-appcore-4채널-통신) | `appdemo`가 로컬 서버 하나를 실행하고 채널별 TCP 응답을 표시합니다. |
| [APPDEMO_CORE](../appcore/SDD.md#51-제목-위젯의-tcp-연결) | 사용자가 따로 시작한 서버의 주소와 포트를 지정하면 제목 위젯에 통계가 표시됩니다. 두 버튼과 독립적으로 동작합니다. |

[findAppcore()](src/coretest.cpp)는 `APPDEMO_APPCORE`에 경로가 있으면 그 파일을 사용합니다.
경로를 생략하면 `appdemo` 실행 파일과 같은 디렉터리에서 플랫폼에 맞는 파일을 찾습니다.
Visual Studio에서는 같은 구성의 `appcore` 프로젝트 출력 디렉터리도 확인합니다.

`Run appcore`와 `Connect 4`는 모두 [CoreTest](src/coretest.cpp)로 `appcore`를 인자 없이 실행합니다.
Linux에서는 `posix_spawn()`을, Windows에서는 `CreateProcessW()`를 사용합니다.
자식 프로세스의 표준 입력과 표준 출력에 각각 전용 익명 파이프를 연결합니다.
Linux에서는 `pipe2(O_CLOEXEC)`로 만들고 부모의 명령 쓰기와 결과 읽기를 비차단으로
설정합니다.
Windows에서는 `CreatePipe()`를 사용합니다.
Linux의 `/tmp/appdemo.fifo`는 외부에서 `appdemo`에 명령을 보낼 때 쓰는 별도의 FIFO입니다.

`Run appcore`는 자식의 표준 입력에 `selftest` 한 줄을 쓰고 쓰기 쪽을 닫아 EOF를 전달합니다.
[반투명 결과 위젯](src/view/wgtcoretest.cpp)은 실행할 때만 메인 윈도우에 붙입니다.
GUI 스레드의 타이머가 표준 출력을 읽고 자식 프로세스가 종료됐는지 확인합니다.
시험 중에도 입력과 화면 갱신을 처리하며 같은 버튼을 한 번 더 눌러도 새 프로세스를
시작하지 않습니다.
시험이 60초를 넘기면 프로세스를 중지하고 시간 초과를 알립니다.

[CoreReport](src/corereport.h)는 [자체 시험 목록](../appcore/src/protocol.h)의 12개 항목이
각각 한 번씩 나왔는지 확인합니다.
`SKIP`은 Windows에서 `local`과 `serial`만 허용합니다.
마지막 `SUMMARY`는 한 번만 나와야 하며 판정별 합계와 종료 코드도 일치해야 합니다.
위젯 상단에 판정별 합계를 표시하고 그 아래에 항목별 결과를 두 열로 배치합니다.
시험 중 `Stop` 또는 `Esc`를 누르면 시험을 중지하고 위젯을 닫습니다.
시험이 끝난 뒤에는 `Close` 또는 `Esc`로 닫습니다.

### 5.6 appcore 4채널 통신

오른쪽 두 번째 버튼 [Connect 4](../docs/refdoc/ko/app/appdemo.md#connect-4)를 누르면
버튼 패널의 가로 위치를 저장하고 패널을 터미널 왼쪽으로 옮깁니다.
[WgtChannels](src/view/wgtchannels.cpp)는 메인 윈도우 오른쪽 절반에 반투명 터미널 네 개를
2행 2열로 배치합니다.
터미널 뒤의 애니메이션과 `APPDEMO_CORE`로 지정한 제목 위젯의 TCP 연결은 계속 동작합니다.

![GUI 스레드의 제어 파이프와 두 앱의 WatchNet이 처리하는 네 TCP 연결](../docs/refdoc/ko/app/img/appdemo-appcore.svg)

[연동 구조 원본 보기](../docs/refdoc/ko/app/img/appdemo-appcore.svg)

각 터미널은 같은 서버 포트에 연결한 TCP 소켓 하나에 대응합니다.
GUI 스레드는 전용 파이프로 서버의 시작과 설정을 확인합니다.
[appdemo의 WatchNet](src/watchnet.h)과 [appcore의 WatchNet](../appcore/src/testcase.h)은
각자 한 스레드에서 통신을 담당합니다.
`appdemo`는 클라이언트 소켓 네 개를, `appcore`는 수락한 소켓 네 개를
각자 64칸으로 초기화한 `IoMux`에 등록합니다.
[서버](../appcore/src/test/network.cpp)는 동시에 최대 16개 연결을 처리합니다.

![서버 하나와 네 채널의 연결 및 설정 변경 순서](../docs/refdoc/ko/app/img/appdemo-appcore-sequence.svg)

[4채널 처리 순서 원본 보기](../docs/refdoc/ko/app/img/appdemo-appcore-sequence.svg)

1. GUI 스레드는 `Run appcore`와 같은 경로에서 실행 파일을 찾습니다.
   [CoreTest](src/coretest.cpp)는 `appcore` 하나를 인자 없이 실행한 뒤 전용 파이프로
   `tcp listen 0`을 보냅니다.
   서버는 `127.0.0.1`에서 연결을 기다립니다.
   운영체제가 배정한 포트는 표준 출력 `READY tcp <port>`에서 읽습니다.
   10초 안에 준비되지 않으면 서버를 중지하고 네 터미널에 오류를 표시합니다.
2. 일반 모드에서는 `set <pps> <payload_bytes>`를 한 번 보내고
   `SET tcp <pps> <payload_bytes>` 응답에서 두 값을 확인합니다.
   기본 설정에서는 `set 10 256`을 보내고 `SET tcp 10 256`을 확인합니다.
   설정값이 다르거나 `ERROR`를 받으면 네 채널을 모두 중지합니다.
   설정 확인 응답이 3초 안에 오지 않을 때도 같은 방식으로 처리합니다.
3. 첫 설정을 확인하면 `WatchNet`에서 [CoreClient](src/coreclient.h) 네 개가
   앞서 받은 포트에 각각 연결합니다.
   요청을 보내고 응답의 세션, 순번, 시각, 본문 크기와 내용을 검증합니다.
   일반 모드에서는 한 채널에서 앞선 응답을 받은 뒤 다음 요청을 보냅니다.
   최근 응답 64개의 순번, 데이터 크기와 왕복 시간(µs)을 채널별로 보관합니다.
4. 일반 모드에서 GUI 스레드는 33ms 간격으로 통신 상태를 읽고 변경된 터미널을 갱신합니다.
   [터미널](src/view/wgtchannels.h)은 약 1초마다 수신한 응답 수와 경과 시간으로 초당 수신량을
   계산합니다.
   [WatchNet::syncChannels()](src/watchnet.h)는 한 번의 잠금으로 네 채널에 공통 설정을
   전달하고 최신 통신 상태를 복사합니다.
   `WatchNet::applyChannels()`가 작업 스레드에서 클라이언트 생성과 설정 변경을 처리합니다.
   자식 프로세스 입출력과 그리기 중에는 이 잠금을 잡지 않습니다.
5. `Disconnect`를 누르면 `WatchNet`이 소켓 네 개를 정리하고 작업 스레드를 종료합니다.
   `CoreTest::requestStop()`은 서버에 `halt`를 보내고 명령 파이프의 쓰기 쪽을 닫습니다.
   터미널을 위젯 트리에서 분리하고 패널을 저장한 위치로 돌려놓습니다.
   GUI 타이머가 서버 종료를 확인하므로 버튼 콜백은 서버 종료를 기다리지 않습니다.

[WatchNet의 저장소](src/watchnet.h)는 워치용 I/O 슬롯 64개와 게시 큐 64칸,
네 쌍의 송수신 버퍼와 작업 버퍼 하나로 구성됩니다.
[appdemo](src/watch.cpp)는 이 저장소를 정적으로 확보하고 연결을 다시 시작할 때 재사용합니다.
채널마다 수신 65,536바이트, 송신 131,120바이트를 예약합니다.
같은 작업 스레드에서 순차 실행하는 네 채널이 프레임 65,560바이트를 공유합니다.
`write()`는 반환 전에 보내지 못한 바이트를 그 채널의 출력 링에 복사합니다.
따라서 다음 채널이 작업 버퍼를 덮어써도 대기 중인 데이터는 유지됩니다.
Main Watch의 제목 위젯 연결은 [TitleStorage](src/coreclient.h)를 따로 씁니다.
수신과 송신에 각각 8,192바이트, 프레임에 4,120바이트를 사용합니다.
이 구성은 `Connect 4`의 저장소와 제목 위젯의 버퍼를 미리 준비합니다.
Main Watch와 GUI 스레드의 워치 초기화, 자식 프로세스 실행과 결과 문자열 저장 중에는
별도 할당이 발생할 수 있습니다.

### 5.7 설정 변경과 채널 상태 확인

[Setup의 첫 탭 TCP](src/view/wgtsetup.cpp)에서 네 채널에 공통으로 적용할 값을 선택합니다.
설정을 바꾸면 `WatchNet::pauseStatus()`로 네 채널의 새 요청을 보류합니다.
응답을 기다리는 동안은 `Pending`이고 네 채널 모두 응답을 검증하면 `Verified`입니다.
기존 `pauseChannels()`는 `Verified`일 때만 `true`를 반환합니다.
첫 설정 전에는 보낸 요청이 없으므로 즉시 `Verified`가 됩니다.
초기화에 실패했거나 재시도 중인 채널이 있으면 `Aborted`입니다.
[CoreClient::retry()](src/coreclient.h)는 응답을 확인하지 못한 요청 수에 전송 중 실패한
요청까지 더해 `unverified`에 누적합니다.
재접속하면 새 세션에서 순번을 1부터 시작하지만 이전 미확인 건수는 지우지 않습니다.
미확인 건수가 0보다 크면 설정을 바꿀 때 `Aborted`를 반환합니다.
이때는 네 채널을 중지하고 `set`을 보내지 않습니다.
`Verified`일 때만 `set`을 한 번 보냅니다.
확인 응답 `SET tcp`가 요청과 일치하면 네 채널에서 전송을 재개합니다.
목표 전송률은 `appdemo`가 요청 간격에 적용합니다.
[appcore](../docs/refdoc/ko/app/appcore.md#controls)는 요청의 데이터 크기를 검사하고
`status`와 `stats`에 두 설정값을 표시합니다.
서버 통계의 `pps`는 설정한 목표값이고 터미널의 `pps`는 실제 수신량입니다.

| 항목 | 선택 범위 | 기본값 |
| --- | --- | --- |
| `Target rate` | 채널당 초당 1∼1,000개 중 10단계 | 초당 10개 |
| `Packet size` | [헤더 24바이트](../appcore/src/protocol.h)를 제외한 1∼4,096바이트 중 10단계 | 256바이트 |

`−`와 `+`로 값을 바꿉니다.
키보드에서는 `Tab`, `↑`, `↓`로 항목을 선택하고 `←`, `→`로 한 단계씩 조절합니다.
`Home`과 `End`로 각각 최솟값과 최댓값을 선택합니다.

순서도에 나온 값을 확인하려면 기본값으로 연결한 뒤 `Setup`의 `TCP` 탭을 열어주세요.
`Packet size`의 `+`를 한 번 눌러주세요.
`SET tcp 10 512`를 확인하면 같은 연결에서 초당 10개를 목표로 본문 512바이트를 전송합니다.
네 터미널에서 `512 B`와 하단의 실측 `pps`를 확인해주세요.
터미널이 좁아지면 본문 크기는 터미널 하단에 표시됩니다.

| 터미널 표시 | 의미와 확인할 항목 |
| --- | --- |
| `Connecting` | 서버의 시작, 초기 설정 또는 TCP 연결을 기다리는 중입니다. |
| `TCP`와 포트 번호 | 네 터미널에서 같은 서버 포트가 표시되고 채널별로 응답 순번 `RX`가 늘어나는지 확인합니다. |
| `Retrying` | 연결이나 응답 대기 시간 초과, 송수신 오류 또는 검증 실패로 `ERR`가 증가합니다. 클라이언트가 1초 후 다시 연결합니다. |
| `Stopped` | 터미널의 오류 문구를 확인합니다. 실행 파일이 없으면 `APPDEMO_APPCORE` 경로를, 준비나 설정이 실패하면 [서버 응답](../appcore/SDD.md#52-표준-입력-명령과-4채널-통신)을 확인합니다. |

한 TCP 연결에서 통신 오류가 발생하면 그 채널만 재접속합니다.
서버가 종료되거나 공통 설정 확인에 실패하면 네 터미널에 모두 `Stopped`가 표시됩니다.
원인을 해결한 뒤 `Disconnect`와 `Connect 4`를 차례로 누르면 서버를 다시 시작합니다.

### 5.8 통신과 렌더링 부하 시험

`Setup`에서 [Stress Test](../docs/refdoc/ko/app/appdemo.md#stress-test)를 켜면 제목 위젯에
`appdemo`의 CPU 사용률과 실측 FPS, 네 채널의 수신량, 평균 왕복 시간과 오류 수가 표시됩니다.
네 채널이 연결되지 않은 상태에서도 화면 부하를 시험할 수 있습니다.
`Esc`는 설정 팝업을 닫고 `F2` → `Home`은 설정 팝업에서 부하 시험을 끕니다.

| 적용 대상 | 조절 항목 | 처음 켰을 때 |
| --- | --- | --- |
| 공통 제어 파이프 | `set <pps> <payload_bytes> <window>` | 기존 전송률과 크기, 채널당 동시 요청 8개 |
| `TCP` 탭 | 초당 최대 10,000개 또는 무제한, 본문 최대 65,536바이트 | 켜기 전 값 |
| `Stress Test` 탭 | 채널당 동시 요청 1∼64개, 목표 30·60·120 FPS, 반투명 레이어 0∼32개 | 8개, 60 FPS, 레이어 4개 |

[CoreTest](src/coretest.cpp)는 `SET tcp`의 세 값이 요청과 일치하는지 확인합니다.
`pps`가 0이면 전송률 제한을 해제합니다.
[CoreClient](src/coreclient.h)는 appcore와 같은 [RequestWindow](../appcore/src/protocol.h)에
최대 64건의 전송 시각과 본문 크기를 보관합니다.
세션과 순번이 일치하고 본문 검증까지 마친 응답만 전송 순서대로 처리합니다.
응답 기한은 가장 오래된 미확인 요청을 보낸 시각부터 3초입니다.
`schedule()`은 다음 전송 시각과 응답 기한 중 더 이른 시각까지 남은 시간을
[ExTimer::startUs()](../docs/refdoc/ko/api/ExTimer.md#startus)에 전달합니다.
전송이 보류된 동안에도 응답 기한은 그대로 적용합니다.
`canSend()`는 헤더와 본문을 합친 크기만큼 출력 공간이 남았는지 먼저 확인합니다.
분할 쓰기까지 모두 성공해야 `record()`로 요청을 등록합니다.
응답 검증을 통과하면 `socket.refresh()`를 호출하고 수신 건수와 지연 시간을 갱신합니다.
각 채널은 타이머 콜백 한 번에 프레임을 최대 16개 보냅니다.
한 번의 콜백에서 이미 64 KiB 이상을 보냈으면 다음 호출까지 기다립니다.
전송률을 제한하지 않아도 소켓의 남은 출력 공간과 동시 요청 수의 한도는 지킵니다.
요청의 본문이 64 KiB이면 24바이트 헤더와 본문을 나눠 보내고 수신 쪽도 헤더를 먼저
읽어 입력 버퍼에 본문이 들어갈 공간을 확보합니다.
설정을 바꾸거나 일반 모드로 돌아가면 이미 보낸 요청의 응답을 모두 검증한 뒤
[새 명령](../appcore/SDD.md#53-설정-검증)을 보냅니다.

[WgtChannels](src/view/wgtchannels.cpp)는 파이프를 읽은 뒤 `WatchNet`의 잠금을 잡고
네 채널의 상태를 함께 복사합니다.
그리기와 프로세스 입출력은 잠금을 풀고 처리합니다.
[Main Watch](src/watch.h)는 애니메이션 계산과 `APPDEMO_CORE`로 지정한 연결을
계속 처리합니다.

연속 통신 중에는 `WatchNet`이 입출력 대기에서 바로 돌아와 잠금을 먼저 잡을 수 있습니다.
GUI 스레드가 즉시 잠금을 얻지 못하면 [WatchNet::Guard](src/watchnet.h)가 `readerTurn`을
잡고 `WatchNet`에 `yieldToReader()` 실행을 요청합니다.
`WatchNet`은 자기 잠금을 푼 뒤에만 `readerTurn`을 기다립니다.
GUI 스레드는 `WatchNet`을 잠그는 즉시 `readerTurn`을 풀고, `WatchNet`도 `readerTurn`을
먼저 푼 뒤 자기 잠금을 다시 잡습니다.

[StressMeter](src/view/stressmeter.cpp)는 배경 위에 움직이는 반투명 레이어를 합성합니다.
Windows에서는 고해상도 타이머를 GUI 스레드의 입출력 감시에 등록합니다.
등록하거나 예약할 수 없으면 일반 타이머로 갱신합니다.
`FPS`는 예약한 갱신 중 제목 위젯을 실제로 그린 횟수로 계산합니다.
`APP CPU`는 `appdemo` 프로세스의 CPU 시간을 경과 시간과 논리 프로세서 수로 나눈
백분율입니다.
`RX MiB/s`는 초당 수신한 본문만 집계하고 `RTT ms`는 검증한 응답의 평균 왕복 시간입니다.
`ERR`는 채널별 통신 오류와 클라이언트 초기화 실패 건수의 합계입니다.
공유 서버가 중지되면 1을 더합니다.

## 6. 입력과 이벤트 전달

### 6.1 X11 콜백

[WatchGui::startup()](src/watch.cpp)은 X11 연결의 파일 디스크립터를 `gWatchGui`에 등록합니다.
[onXeventSample()](../libex2/extk/exapp.cpp)은 Xlib 이벤트를
[ExMsg](../libex2/extk/exmessage.h)로 변환합니다.
이벤트의 윈도우 ID를 유지하므로 보조 윈도우의 입력이 메인 윈도우로 전달되지 않습니다.
`appdemo2`와 `ExHost`는 각각 전용 입력기를 사용합니다.
X11 연결 하나에는 이벤트를 읽는 콜백을 하나만 등록해주세요.

| X11 이벤트 | 메시지와 처리 규칙 |
| --- | --- |
| `KeyPress`, `KeyRelease` | 영문, 숫자, 탐색 키, 기능 키, 기호와 숫자 키패드 입력을 `WM_KEYDOWN`, `WM_KEYUP`으로 전달합니다. `lParam`에는 Shift·Ctrl·Alt 상태와 키 반복 여부, 키를 뗐는지를 담습니다. |
| XIM 문자 확정 | `XFilterEvent()`를 거쳐 입력기가 확정한 UTF-8을 읽습니다. 버퍼가 작으면 늘려 다시 읽고, 출력 가능한 유니코드 문자마다 `WM_CHAR`를 게시합니다. 조합 중인 문자열을 편집기에 표시하는 기능은 [ExTextInput](../docs/refdoc/ko/api/ExTextInput.md)에서 제공합니다. |
| `MappingNotify` | 키보드 매핑을 새로 읽습니다. |
| `ButtonPress`, `ButtonRelease` | 버튼 1·2·3은 각각 왼쪽·가운데·오른쪽 버튼입니다. `pt`와 `lParam`에 윈도우 기준 좌표를 담습니다. |
| 휠 버튼 4∼7 | 누름만 처리합니다. 세로는 `WM_MOUSEWHEEL`, 가로는 `WM_MOUSEHWHEEL`입니다. `wParam`의 상위 16비트에 한 눈금당 위·오른쪽은 +120, 아래·왼쪽은 −120을 넣습니다. |
| `MotionNotify`, `EnterNotify`, `LeaveNotify` | 이동과 진입은 `WM_MOUSEMOVE`, 이탈은 `WM_MOUSELEAVE`입니다. 연속된 이동은 윈도우, 버튼, 수정 키 상태가 같을 때만 합칩니다. |
| `FocusIn`, `FocusOut` | `WM_SETFOCUS`와 `WM_KILLFOCUS`를 전달합니다. 포커스를 잃거나 윈도우가 숨겨지면 포인터 캡처를 풀고, 누른 버튼에 `Ex_PtrCancelled`를 설정한 해제 이벤트를 보내 버튼이 실행되지 않도록 합니다. |
| `Expose`, `GraphicsExpose` | 마지막 통지에서 `WM_PAINT`를 한 번 게시합니다. 윈도우를 다시 그려 노출된 부분을 복원합니다. |
| `ConfigureNotify` | 메인 윈도우는 크기 변경 요청을 가로채지 않고 서버가 적용한 위치와 크기를 각각 `WM_MOVE`의 `pt`와 `WM_SIZE`의 `sz`로 받습니다. 첫 통지 후에는 바뀐 값만 받습니다. 같은 윈도우에서 연속으로 받은 구성 통지는 마지막 값으로 합칩니다. |
| `MapNotify`, `UnmapNotify` | `WM_SHOWWINDOW`로 표시 상태를 갱신합니다. 숨겨진 동안에는 이미지 전송을 건너뜁니다. |
| `ClientMessage` | `WM_PROTOCOLS`와 32비트 형식을 확인합니다. `WM_TAKE_FOCUS`는 표시 가능한 윈도우에 포커스를 요청하고 `WM_DELETE_WINDOW`는 그 윈도우에 `WM_CLOSE`를 보냅니다. |
| `DestroyNotify` | 서버가 이미 제거한 윈도우를 GUI 스레드에서 분리합니다. 같은 윈도우에 파괴 요청을 다시 보내지 않습니다. |

[ExMsgFifo](../libex2/extk/exmessage.cpp)의 용량은 256개입니다.
`ExPostMessage()`는 잠금을 잡고 `ExMsg`를 복사하며 큐가 빌 때까지 깨우기 알림을 공유합니다.
[ExWatch::dispatch()](../libex2/extk/exmodal.cpp)는 한 번에 메시지를 최대 64개 처리하고
한도에 이르면 다시 워치를 깨웁니다.
GUI 루프는 이어서 만료된 타이머를 최대 64개 처리합니다.
수신자 수명 토큰을 붙인 항목은 만료되면 버립니다.
큐가 찼을 때는 만료된 항목을 회수하고 나머지 메시지의 순서를 유지합니다.
`ExMsg`에 담긴 포인터가 가리키는 메모리는 송신자가 별도로 관리합니다.
[워치의 게시 큐](../libex2/excu/exwatch.h)는 콜백과 데이터 주소를 보관하는 별도 큐입니다.

큐가 가득 차면 현재 이벤트의 남은 메시지를 보관하고 다음 호출에서 먼저 보냅니다.
화면 전송 중 Xlib로 이동한 입력에는 소켓 통지가 다시 오지 않을 수 있습니다.
[LcdOut::onFlush()](src/lcdout.cpp)는 전송 후 `onXeventSample(exWatchDisp, nullptr)`로
대기열을 다시 확인합니다.
윈도우가 숨겨졌거나 그린 영역이 비어 전송하지 않을 때도 대기열을 확인합니다.

[DefWndProc()](../libex2/extk/exwproc.cpp)는 윈도우 핸들과 수명을 검사하고
필터, 기본 처리, 핸들러 순으로 전달합니다.
필터가 `Ex_Break`를 반환하면 기본 닫기 처리를 취소할 수 있습니다.
[ExWindow](../libex2/extk/exwindow.cpp)는 메인 윈도우가 파괴될 때 `WM_QUIT`를 게시합니다.
X11 서버에서 먼저 윈도우를 없앤 경우에도 종료 필터와 핸들러가 끝나기 전에 위젯을
회수하지 않습니다.
[ExApp::collect()](../libex2/extk/exapp.cpp)는 위젯에 내장한 연결 노드로 윈도우 분리와 위젯
수거를 처리합니다.
수거 시 `create()`로 만든 위젯은 삭제하고 `setReclaimer()`를 등록한 위젯은 소유자가
지정한 함수에 넘깁니다.

### 6.2 fb0 터치

[WatchGui::startup()](src/watch.cpp)은 32비트 화면의 행 간격과 메모리 크기를 확인합니다.
장치 정보 조회나 메모리 매핑이 실패하면 초기화를 중단합니다.
터치 범위는 `ABS_X/Y`를 먼저 조회하고 유효한 범위가 없으면 `ABS_MT_POSITION_X/Y`를 확인합니다.

[WatchGui::on_ev2dev()](src/watch.cpp)는 선택한 두 축과 `BTN_TOUCH` 상태를 읽기 사이에
보존하고 `SYN_REPORT`에서 누름·이동·해제 중 어떤 이벤트를 보낼지 결정합니다.
큐에 빈자리가 있을 때만 비차단 입력 한 건을 읽고 [PostPtrEvent()](src/message.cpp)가
좌표를 보정해 메시지를 넣을 때까지 큐 잠금을 유지합니다.
큐가 가득 차면 다음 메시지 처리 후 `EPOLLIN`에서 읽기를 재개합니다.

`SYN_DROPPED`가 들어오거나 장치 읽기가 끝나면 이미 전달한 누름을 취소합니다.
`Ex_PtrCancelled`를 설정한 해제 이벤트를 받으면 반복 타이머를 멈추고 버튼을 실행하지 않습니다.
입력이 유실되면 다음 `SYN_REPORT`까지 무시한 뒤 축을 다시 조회합니다.
조회에 실패한 축은 새 값이 들어올 때까지 기다립니다.
입력이 끝나거나 읽기 오류로 복구할 수 없으면 감시를 해제하고 장치를 닫습니다.

[터치 기록](src/tools.cpp)과 축 조회는 큐 잠금을 해제한 뒤 처리합니다.
기록을 켠 경우 취소는 `touch up -1 -1`로 저장하고 시각 뒤에 `cancelled`를 덧붙입니다.
`EmitPtrEvent(WM_LBUTTONUP, -1, -1)`는 이 좌표를 화면 안으로 보정하지 않고 취소로 전달합니다.

Linux 호스트의 `extk-1.2/`에서 `bash appdemo/tests/watch_test.sh`를 실행하면
[모달 진입 검사](tests/watch_gui.cpp)와 [합성 터치 검사](tests/touch_gui.cpp)를 실행합니다.
비차단 파이프와 메모리 캔버스로 큐 포화 시 재개, 취소, 반복 중단과 축 복구를 확인합니다.
장치별 회전, 축 반전과 원시 좌표 범위는 실제 패널에서 확인해야 합니다.

### 6.3 명령과 워치독

Linux에서는 표준 입력과 `/tmp/appdemo.fifo`로 명령을 받습니다.
Main Watch가 한 번에 최대 511바이트를 읽고 `gWatchGui.post()`로 GUI 스레드에 전달합니다.
GUI 스레드는 표준 입력을 줄 단위로 조립하고 FIFO에서 한 번 읽은 내용은 한 명령으로 처리합니다.
명령 콜백이 끝나면 메인 스레드에 알려 같은 버퍼에 다음 입력을 받을 수 있게 합니다.
어느 쪽이든 수신 큐가 가득 차면 보낸 쪽의 타이머가 1ms마다 순서대로 다시 전송합니다.
각 입력은 감시를 재개할 때까지 버퍼를 그대로 유지합니다.
표준 입력이 끝나면 줄바꿈이 없는 마지막 명령까지 처리하고 그 입력은 다시 등록하지 않습니다.
Linux 호스트의 `extk-1.2/`에서 `bash appdemo/tests/command_gui.sh`를 실행하면 두 큐가 모두
가득 찼을 때의 재시도와 종료를 [파이프 두 개로 검사](tests/command_gui.cpp)합니다.
빈 줄은 직전 명령을 반복합니다.
시작할 때 같은 경로에 파일이나 FIFO가 있으면 그대로 두고 표준 입력만 사용합니다.
종료할 때는 직접 만든 FIFO가 같은 경로에 남아 있을 때만 삭제합니다.

| 명령 | [처리 결과](src/appdemo.cpp) |
| --- | --- |
| `enum` | 위젯 트리와 표시 플래그를 출력합니다. |
| `dp`, `dprint` | 출력 수준을 조회하거나 변경합니다. `gps`와 `pkt` 인자도 지원합니다. |
| `scrcap` | `WM_COMMAND`에 `CMD_SCREEN_CAPTURE`를 실어 보냅니다. 앱에서 이 명령으로 파일 저장까지 완료하는 코드는 확인되지 않습니다. |
| `cov` | 별도 목록에서 콜백 호출 순서, 함수 교체, 중단과 해제를 검사하고 결과를 출력합니다. |
| `halt` | `gWatchGui.setHalt()`로 GUI 루프에 정지를 요청합니다. |

[워치독](src/wdmgr.cpp)은 `/dev/watchdog`를 열고 제한 시간 설정에 성공하면 1초마다
메인 스레드에서 `WDIOC_KEEPALIVE`를 호출합니다.
`_DEBUG`가 정의된 경우 5,000초, 그 밖에는 5초를 요청합니다.
실제 지원 값은 장치에 따라 달라집니다.
장치를 열지 못해도 데모는 계속 실행됩니다.

## 7. 렌더링과 AppGl

[메인 윈도우](src/view/wndmain.cpp)에서 배경 이미지를 끌면 이미지 밖의 영역을
불투명한 색으로 채웁니다.
[테스트 윈도우](src/view/wndtest.cpp)의 배경과 `Draw Trace` 테두리도 알파를 255로 씁니다.
[메모리 화면 시험](tests/render_fb0.cpp)은 변경 영역 밖의 픽셀이 유지되는지도 확인합니다.

`DemoGl`은 기본 EXGL 구성에서 `ExglCtx`를, Cairo 구성에서 `AppGl`을 가리킵니다.
두 컨텍스트는 `canvas->fbo`에 그립니다.
앱은 `#if CONF_CAIRO` 안에서만 `<appgl.h>`를 포함하고 `cairo_*` 함수를 호출합니다.
Draw 콜백은 위젯 상태를 읽고 전달받은 영역에만 그립니다.
위젯 생성·삭제, 배치·표시·포커스 변경과 `damage()` 호출은 콜백 밖에서 처리합니다.

1. 위젯의 `damage()`가 변경 영역을 기록합니다.
   [ExRender](../libex2/extk/exrender.cpp)는 [ExCanvas](../libex2/extk/excanvas.cpp)에
   위젯을 그립니다.
2. 그리기 콜백은 `ExglCtx` 또는 [AppGl](../appcommon/appgl.h)로 클립과 그리기 상태를 관리합니다.
   EXGL은 `toy`의 각 글자를 미리 만든 비트맵으로 그리고, Cairo는 글리프를 변환해 그립니다.
3. [LcdOut::onFlush()](src/lcdout.cpp)는 `render(painted)`로 실제 그린 영역을 받습니다.
   영역이 비어 있으면 전송을 건너뜁니다.
   변경이 있으면 외접 사각형으로 클립하고 필요하면 회전한 뒤 출력 표면에 합성합니다.
4. EXGL은 [출력 코드](../libex2/exgl/exglpresent.cpp)로 픽셀을 복사합니다.
   EXGL의 공유 영역 풀이 고갈되면 앱을 다시 시작할 때까지 마지막 화면을 유지합니다.
   Cairo 구성은 X11에서 `cairo_surface_flush()`로 변경을 반영합니다.
   두 구성 모두 X11에서는 `XPutImage()`로 갱신 영역을 전송합니다.
   Cairo 구성에서는 화면을 회전하면 전체 이미지를 전송합니다.
   EXGL 구성에서는 출력 코드가 반환한 영역을 전송합니다.
   `XFlush()`로 X 요청을 내보냅니다.
   fb0에서는 출력 표면이 매핑한 장치 메모리를 사용합니다.

[fb0 출력](src/lcdout.cpp)의 `fb0_rotate`는 표시할 픽셀의 회전을 정합니다.
EXGL은 90도 단위 회전만 허용합니다.
Cairo는 fb0에서 90도나 270도로 회전할 때 가로와 세로를 바꿔 회전 중심을 맞춥니다.
[터치 보정](src/message.cpp)은 `tch_rotate`, `tch_flip_h`와 `tch_flip_v`를 따로 적용합니다.
출력 회전과 입력 좌표가 일치하는지는 실제 패널에서 확인해야 합니다.

X11 윈도우는 640×360부터 1280×720까지 조절할 수 있습니다.
윈도우 관리자가 크기 힌트를 따르지 않으면 윈도우 필터가 범위 안의 크기를 다시 요청합니다.
[WndMain](src/view/wndmain.h)은 글자, 팝업, 백버퍼와 패널을 움직이는 타이머를 보관합니다.
각 [ExTimer](../libex2/excu/extimer.h)의 `init()`에 [WatchApp](src/watch.h) 인스턴스를 전달합니다.
메인 스레드는 [sampleToy()](src/view/wndmain.h)에서 경과 시간에 맞춰 표시할 문자열과 글자별
상하 변위, 가로 간격 배율, 불투명도를 계산합니다.
첫 지연은 1ms, 반복 간격은 50ms입니다.
GUI 스레드는 최신 값을 복사한 뒤 Main Watch의 잠금을 풀고 위젯을 갱신합니다.
글자 상태가 바뀔 때만 `toy.damage()`를 호출합니다.
Linux에서는 `gWatchGui.post()`로 세션 번호를 보내고 GUI 루프에서 화면을 갱신합니다.
콜백은 `gWatchGui`에 보관하고 이전 윈도우의 세션 번호로 온 알림은 무시합니다.
Windows에서는 `PostMessageW()`로 `WM_APP_FRAME`과 세션 번호를 보냅니다.
윈도우 필터가 이 알림을 받으면 변경한 내용을 `flush()`로 표시합니다.
알림은 한 건만 대기시키며 게시에 실패하면 1ms 뒤 다시 시도합니다.
백버퍼의 버튼 위치와 배경 오프셋, 왼쪽 패널의 위치는 25ms 단위로 계산합니다.
패널은 y 좌표가 480을 넘거나 0보다 작아지면 방향을 바꿉니다.
다시 시작하거나 레이아웃이 바뀌면 화면에 표시한 위치와 방향을 기준으로 이동을 이어갑니다.
타이머 주기와 실제 화면 표시 주기는 다를 수 있습니다.

아래 설명은 Cairo 구성에만 적용됩니다.
[EXGL 안내](EXGL.md)에서 호환 함수와 도형의 제약을 확인하면 됩니다.

[AppGl](../appcommon/appgl.h)은 Cairo 컨텍스트의 상태를 저장하고 복원합니다.
앱에서 `cairo_*` 함수를 직접 호출하고 [appgl.cpp](../appcommon/appgl.cpp)를
Cairo, FreeType과 함께 링크합니다.

## 8. 파일과 자원 수명

| 자원 | 사용과 정리 |
| --- | --- |
| `ex2demo.ini` | 메인 스레드가 작업 디렉터리에서 읽습니다. GUI 장치와 화면 출력을 준비한 경우에만 GUI 스레드가 끝난 뒤 설정을 저장합니다. |
| `.fonts`와 `.images` | 기본 EXGL 구성은 실행 파일 옆에서 두 팩을 읽습니다. [빌드와 배포](EXGL.md)에서 파일명을 확인하면 됩니다. |
| [res/font](res/font/) | Cairo 구성은 NanumGothic, NanumGothicBold, NanumSquareB, NanumSquareEB를 읽습니다. |
| [res/img](res/img/) | 이미지 팩을 쓰지 않으면 `S01090.bmp`와 `S01051.PNG`를 읽습니다. Linux에서는 `../../res`, `../res`, `res` 순으로 찾습니다. |
| XImage | 화면 출력 코드가 픽셀 버퍼를 할당합니다. 출력 연결을 해제하고 버퍼를 반환한 뒤 `data`를 비워 XImage의 이중 해제를 막습니다. |
| X11 입력기 | 포커스가 바뀌면 기존 입력 문맥을 해제합니다. 디스플레이 연결을 닫기 전에 입력 문맥과 입력기를 정리합니다. |

## 9. 제약과 운영 시 주의점

- 윈도우 좌표와 캔버스, 픽셀당 비트 수와 행 간격이 일치해야 합니다.
  X11의 24비트 색 깊이는 XImage의 픽셀당 저장 비트 수와 다를 수 있습니다.
- Linux에서는 [initEnv()](src/env.cpp)가 작업 디렉터리 경로를 `std::string`에 저장합니다.
  글꼴이나 이미지가 보이지 않으면 `res.path` 로그에서 실제로 선택한 경로를 확인하면 됩니다.
- 두 빌드 구성 모두 디버그 출력을 포함합니다.
  성능 측정 시 빌드 구성, 로그 수준, 해상도와 표시 장치를 기록해주세요.

## 10. 요구사항과 확인할 항목

| 식별자 | 현재 구현에서 확인한 기능 | 관련 검증 |
| --- | --- | --- |
| FR-01 | 환경·리소스 초기화와 GUI 루프 시작 | VT-01, VT-02, VT-09, VT-17 |
| FR-02 | 제목·메뉴·패널·시연 콘텐츠 표시 | VT-01, VT-03, VT-12 |
| FR-03 | 패널 이동과 애니메이션 제어 | VT-05, VT-10, VT-13 |
| FR-04 | 포인터·키보드 입력, 포커스와 모달 처리 | VT-03, VT-04, VT-06, VT-07, VT-11 |
| FR-05 | 터치 장치와 FIFO 명령 | VT-02, VT-08 |
| FR-06 | 워치독 갱신 | VT-10 |
| FR-07 | 종료 시 윈도우·장치 정리와 환경 저장 | VT-09, VT-11, VT-18 |
| FR-08 | 외부 `appcore` 자체 시험 실행과 결과 표시 | VT-14 |
| FR-09 | 로컬 서버 하나와 4채널 TCP 통신, 채널별 응답 표시와 실행 중 설정 변경 | VT-15, VT-16 |
| FR-10 | 두 그리기 구성의 회전 출력과 손상 영역 복구 | VT-17, VT-18 |

제품 적용 시에는 메뉴별 명령과 설정 적용 범위, 지원 장치와 화면 회전, FIFO 운영 정책과 복수 인스턴스
지원 여부를 결정해야 합니다.
허용 입력 지연, 메모리 한도, 장치 복구와 데이터 보존 기준은 제품 요구사항에 따라 정해야 합니다.

## 11. 검증 절차

Linux x86-64 호스트의 `extk-1.2/`에서 실행해주세요.
X11 시험은 Xvfb와 xauth를 사용합니다.

```sh
make -C libex2/exux CONF_X11=n test
make -C libex2/exux CONF_X11=y test
xvfb-run -a -s '-screen 0 1680x1050x24' make -C libex2/exux CONF_X11=y test-x11
make -C appdemo CONF_X11=n RELEASE_BUILD=y both
bash appdemo/tests/render_test.sh out/rel
make RELEASE_BUILD=y appcore
g++ -std=c++17 -fno-rtti -fno-exceptions -DCOUNT_ALLOC \
    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free \
    -Iappdemo/src -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    appdemo/tests/coretest.cpp appdemo/src/coretest.cpp \
    out/rel/libex2_fb0_x64.a -pthread -o out/rel/appdemo_coretest
out/rel/appdemo_coretest
```

[렌더링 시험](tests/render_test.sh)은 위에서 빌드한 EXGL과 Cairo의 fb0 출력 코드를
메모리 버퍼에 연결합니다.
EXGL의 하위 시험에서는 글꼴과 이미지 팩, 비트맵 연산, 영역 용량과 위젯 수명도 확인합니다.

[appcore 연동 시험](tests/coretest.cpp)은 위에서 빌드한 fb0용 EXGL 정적 라이브러리를 사용합니다.
먼저 시각을 지정해 기한 경계에서의 만료, 응답 순서 변경과 중복, 64건 포화, 응답 누락과
이전 세션의 응답 거부를 재현합니다.
이어서 외부 `appcore` 서버 한 개가 같은 포트에서 네 연결의 요청에 응답하는지,
통신 중에 초당 패킷 수와 데이터 크기를 바꿀 수 있는지 확인합니다.
같은 연결에서 초당 10,000개, 무제한·64 KiB·동시 요청 64개와 일반 모드를 차례로 시험하고
각 단계에서 순번과 누적 본문 크기를 대조합니다.
작업 스레드 준비 후 채널 생성, 설정 변경과 재시작 시점의 첫 통신에서 힙 사용을 검사합니다.
응답 대기 중 한 연결이 끊기면 설정 변경을 중단하는지도 확인합니다.
이어서 자체 시험 항목의 중복과 누락, 합계, 잘못된 실행 파일 경로와 포트를 검사합니다.
`READY`와 `SET` 응답이 여러 번에 나뉘어 도착하는 경우와 설정 거절, 응답 불일치도 검사합니다.
화면에서 확인할 항목은 아래의 VT-14와 VT-15에 정리했습니다.

| 식별자 | 조작과 예상 결과 |
| --- | --- |
| VT-01 | 기본 설정으로 실행하고 제목·메뉴·두 패널·배경을 확인해주세요. |
| VT-02 | 설정 파일 복사본에서 윈도우 크기와 로캘을 바꾸고 재실행해주세요. 회전과 터치 보정은 보드에서 확인해주세요. |
| VT-03 | 배경, 하단 패널, 백버퍼 뷰어를 끌어 이동해주세요. Windows와 X11에서는 제목 위젯을 끌어 윈도우를 옮긴 뒤 더블클릭으로 테두리를 전환하고 다시 더블클릭해 원래 상태로 돌아오는지 확인해주세요. |
| VT-04 | 방향키와 양방향 Tab, Space, Enter를 눌러 포커스와 활성화를 확인해주세요. |
| VT-05 | 오른쪽 패널의 표시·이동과 왼쪽 패널의 타이머 시작·중지를 확인해주세요. |
| VT-06 | 메뉴를 열면 배경이 점점 짙어집니다. 키 탐색과 Esc 닫기, File → Exit 종료를 확인해주세요. |
| VT-07 | Setup을 열고 닫기 버튼 또는 Esc로 원래 화면으로 돌아오는지 확인해주세요. |
| VT-08 | 터미널 또는 FIFO에서 `enum`, `dp`, 빈 줄과 `halt`를 한 줄씩 전달해주세요. |
| VT-09 | 접속할 수 없는 `DISPLAY`를 지정하고 실패 반환과 FIFO 정리를 확인해주세요. |
| VT-10 | 실기에서 장시간 실행하며 CPU, 메모리, 갱신율, 입력 지연과 워치독 동작을 측정해주세요. |
| VT-11 | [X11 시험](../libex2/exux/tests/x11/events.cpp)으로 두 윈도우의 입력 대상, 휠 방향, 포커스 취소, 큐 포화, 닫기 거부, 외부 파괴와 종료 콜백 중 `collect()` 재진입을 검사합니다. |
| VT-12 | [Cairo 시험](../libex2/exux/tests/cairo.cpp)과 [문자·경로 시험](../libex2/exux/tests/utf8.cpp)으로 픽셀, PNG 스트림 오류, 행렬·패턴, 글리프와 한글 파일 경로를 확인합니다. |
| VT-13 | [애니메이션 시험](tests/animation.cpp)으로 글자의 정지 구간, 문자열 교체, 팝업의 최종 불투명도, 백버퍼와 패널의 이동 경계를 확인합니다. |
| VT-14 | `Right Panel`과 `Run appcore`를 차례로 눌러 12개 판정과 합계를 확인해주세요. 시험 중 다시 누르기, 중지와 재실행, 실행 파일이 없을 때의 안내를 확인해주세요. |
| VT-15 | `Connect 4`를 누르고 네 터미널에 같은 서버 포트와 채널별 응답이 표시되는지 확인해주세요. `Setup`의 `TCP` 탭에서 전송률과 크기를 바꾸고 `pps`와 `B` 표시를 확인해주세요. `Disconnect`를 누르면 서버가 종료되고 패널 위치가 복원되는지 확인해주세요. |
| VT-16 | `Setup`에서 `F2` → `End`로 부하 시험을 켜고 동시 요청을 64개, 목표를 120 FPS, 레이어를 32개로 설정해주세요. `F1`로 돌아가 무제한 전송과 65,536바이트를 선택한 뒤 `RX MiB/s`와 `ERR`를 확인해주세요. `F2` → `Home`으로 껐을 때 포트와 응답 순번은 유지되고 전송 설정은 복원되는지 확인해주세요. |
| VT-17 | [fb0 회전 시험](tests/render_fb0.cpp)에서 긴 주석 뒤의 `fb0_rotate` 값을 읽고 80×48 메모리 화면을 0°, 90°, 180°, 270°, −90°로 각각 회전합니다. 두 구성에서 빨간 점의 위치와 나머지 픽셀을 확인합니다. |
| VT-18 | [GUI 저장소 시험](tests/gui_storage.cpp)에서 손상 영역 저장소가 넘치면 8×8 전체가 갱신되는지, 하위 트리의 파기 통지가 모두 끝난 뒤에만 소유자에게 위젯이 반환되는지 확인합니다. |

### 11.1 이전 실행 기록

Linux 호스트에서는 Xvfb로 윈도우 크기 변경, 숨김·복원과 종료를 확인했습니다.
EXGL 구성의 800×480 윈도우에서 채널당 초당 10개·256바이트와 초당 1,000개·4,096바이트로
설정해 시험했습니다.
두 조건에서 네 채널 모두 `ERR 0`을 표시했고 연결 종료 후 재시작과 앱 종료도 확인했습니다.

Windows에서는 Visual Studio 2026으로 EXGL 구성의 x64 Debug와 Release를 빌드했습니다.
실제 Windows에서 `appdemo`의 `Run appcore`를 실행해 10개 통과, 2개 건너뜀을 확인했습니다.
건너뛴 항목은 `local`과 `serial`입니다.
네 채널을 연결한 상태에서 전송률과 크기 변경, 윈도우 크기 조절과 자체 시험을 확인했습니다.
연결 해제나 앱 종료 시에는 서버 프로세스 하나와 `WatchNet` 스레드 종료를 확인합니다.

i.MX8용 X11과 fb0 실행 파일은 교차 빌드했으며 AArch64 QEMU에서 Cairo와 X11 이벤트 시험을
통과했습니다.
실제 보드의 화면·터치·워치독은 별도 확인 대상입니다.
