# AppDemo 소프트웨어 상세 설계서

[실행 안내](../docs/refdoc/ko/app/appdemo.md) · [메시지 API](../docs/refdoc/ko/api/Global.md#onxeventsample) ·
[Cairo API](../docs/refdoc/ko/api/ExCairo.md) · [검증 절차](#11-검증-절차)

## 1. 목적과 범위

AppDemo는 `libex2`로 윈도우를 만들고 위젯, 메뉴, 포커스, 모달 대화상자와 부분 갱신을 시연합니다.
기본 윈도우에서 하단의 두 번째 버튼 `btns0-1`을 누르면 오른쪽 패널이 나타납니다.
`btns0-2` 또는 `btns0-3`을 길게 눌러 이동시켜 보세요.
왼쪽 패널의 `btns1-5`로 그리기 영역을 표시할 수 있습니다.

이 문서는 [appdemo 소스](src/)와 [libex2 코어](../libex2/)에서 확인한 동작과 제약을 기록합니다.
Linux X11과 프레임버퍼(fb0) 경로를 구분합니다.
Windows에만 있는 동작은 별도로 표시합니다.
제품별 메뉴 기능, 설정 저장 정책과 성능 목표는 [확인할 항목](#10-요구사항과-확인할-항목)에
남겼습니다.

## 2. 실행 환경과 구성

### 2.1 호스트 빌드

Linux x86-64 호스트의 `extk-1.2`에서 다음 명령을 실행하세요.
상위 [Makefile](../Makefile)은 같은 구성의 `libex2`를 먼저 준비합니다.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

| 설정 | 동작 |
| --- | --- |
| `CONF_X11=y` | X 서버의 24비트 또는 32비트 TrueColor 화면을 사용합니다. 표시용 XImage는 픽셀당 32비트입니다. |
| `CONF_X11=n` | 기본 구성입니다. 화면은 `/dev/fb0`, 터치는 `/dev/input/event2`를 사용합니다. |
| `LINK_LIBEX2_AR=y` | [앱 Makefile](Makefile)의 기본값입니다. 정적 링크 파일명에는 `_a`가 붙습니다. `n`이면 공유 라이브러리를 사용합니다. |
| 디버그 / 릴리스 | C++17로 빌드합니다. 기본값은 `out/dbg`와 `-O0 -g`입니다. `RELEASE_BUILD=y` 또는 릴리스 배리언트에서는 `out/rel`과 `-O2`를 사용합니다. 두 구성 모두 `_DEBUG`와 `DPRINT`를 정의합니다. |

### 2.2 i.MX8 교차 빌드

별도 셸에서 `extk-1.2`로 이동한 후 SDK를 설정하세요.
기본 정적 링크 결과는 `out/dbg/appdemo_fb0_a64_a.bin`입니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n appdemo
```

### 2.3 초기 설정

[initEnv()](src/env.cpp)는 기본값을 설정하고 작업 디렉터리의 `ex2demo.ini`가 있으면 설정을 읽은 뒤
로캘을 적용합니다.
기본 윈도우 크기는 800×480입니다.
X11의 표시 버퍼는 1280×720입니다.
fb0에서는 드라이버가 보고한 해상도와 한 줄의 바이트 수를 사용합니다.
설정 파일의 `wnd.x=5`, `wnd.y=5`와 별도로 X11의 [윈도우 생성 코드](src/view/wndmain.cpp)는 초기
위치를 (0, 100)으로 요청합니다.
윈도우 관리자가 실제 위치를 정할 수 있습니다.
Windows에서는 위치와 표시 상태를 프로필에서 읽습니다.

## 3. 모듈과 스레드

![X11 소켓과 Xlib 대기열에서 받은 입력을 GUI 메시지로 처리하고 그리기 후 다시 확인하는 경로](img/x11-events.svg)

| 객체와 소스 | 역할 |
| --- | --- |
| [app_main_proc()](src/appdemo.cpp) | 초기화 순서, 신호와 명령 콜백, 메인 루프와 종료를 관리합니다. |
| [gWatchApp](src/watch.cpp) | 메인 스레드에서 GUI 메시지, 타이머, 표준 입력과 FIFO를 처리합니다. X11 연결 또는 fb0의 터치 장치를 감시합니다. |
| [gWatchDev](src/watch.h) · [gWatchdog](src/wdmgr.cpp) | 장치 스레드에서 워치독 갱신 타이머를 실행합니다. X11 연결은 GUI 스레드 한 곳에서 읽습니다. |
| [gWatchMap](src/watch.h) | 별도 스레드에서 시연용 타이머를 실행합니다. `gWatchNet`은 선언되어 있지만 이 앱의 시작 절차에서 실행하지 않습니다. |
| [gWndMain](src/view/wndmain.cpp) | `ExApp::mainWnd`로 등록됩니다. 위젯 트리와 메뉴, 키 탐색, 백버퍼 및 뷰어를 관리합니다. |
| [gLcdOut](src/lcdout.cpp) | 윈도우의 캔버스에서 출력 표면으로 픽셀을 복사하고 X11 또는 fb0로 표시합니다. |
| [env](src/env.h) · [res](src/res.cpp) | 표시 장치, 터치 보정과 로그 설정 및 글꼴·이미지·색상 리소스를 관리합니다. |

## 4. 시작과 종료

1. [main()](src/appdemo.cpp)이 `ExApp::init()`을 호출합니다.
   콜백 시연과 Linux 신호 설정을 거쳐 환경과 리소스를 초기화합니다.
2. [WatchApp::startup()](src/watch.cpp)이 별도 GUI 스레드를 만들지 않고 입출력 감시기를 준비합니다.
   X11에서는 `ExApp::initX11()`이 연결과 윈도우 관리자용 원자를 준비한 뒤 앱이 직접 콜백을
   등록합니다.
3. [LcdOut::init()](src/lcdout.cpp)이 출력 메모리와 Cairo 표면을 연결합니다.
   감시기 시작 또는 출력 초기화에 실패하면 준비한 자원을 정리하고 `EXIT_FAILURE`를 반환합니다.
4. GUI 잠금을 얻고 장치·지도 스레드와 워치독을 시작합니다.
   명령 콜백을 등록하고 메인 윈도우의 `flushFunc`에 `LcdOut::onFlush()`를 연결합니다.
5. [WndMain::start()](src/view/wndmain.cpp)가 위젯과 캔버스를 구성합니다.
   윈도우를 표시하고 최초 갱신 후 [ExMainLoop()](../libex2/exwatch.cpp)에서 메시지, 타이머, 화면
   갱신, 입출력 대기를 반복합니다.
6. 종료 시 남은 윈도우를 파괴하고 지연 해제 대상을 수거합니다.
   터치 기록, 워치독, 출력 표면, Map·Dev·GUI Watch 순으로 정리합니다.
   리소스를 해제하고 환경을 저장한 뒤 Linux에서 `sync()`와 `ExApp::fini()`를 호출합니다.

정상 종료 요청의 반환값은 0입니다.
메인 윈도우를 시작하지 못한 경우에도 공통 정리 경로를 거칩니다.
리소스 개별 로드 실패와 설정 저장 실패는 종료 코드에 반영되지 않을 수 있습니다.

## 5. 화면과 위젯

### 5.1 메인 화면

[WndMain::onLayout()](src/view/wndmain.cpp)은 높이 36픽셀의 제목 영역과 30픽셀의 메뉴 영역을 먼저
배치합니다.
본문에는 하단·왼쪽·오른쪽 패널과 글리프 변형을 보여 주는 `toy` 위젯이 있습니다.
오른쪽 패널은 처음에 숨겨져 있습니다.
배경과 하단 패널, 백버퍼 뷰어는 드래그할 수 있습니다.
하단 패널은 별도 캔버스를 사용합니다.

### 5.2 버튼과 동작

| 대상 | 동작 |
| --- | --- |
| 하단 `btns0-0` | 위젯을 앞뒤 양방향으로 열거하고 로그를 출력합니다. |
| 하단 `btns0-1` | 오른쪽 `panes[2]`의 표시 상태를 전환합니다. |
| 하단 `btns0-2`, `btns0-3` | 오른쪽 패널을 각각 왼쪽과 오른쪽으로 10픽셀씩 옮깁니다. 누르고 있으면 반복합니다. |
| 하단 `btns0-4` | `Ex_Halt`를 반환해 종료를 요청합니다. |
| 왼쪽 `btns1-0` | 왼쪽 패널의 25ms 이동 타이머를 켜거나 끕니다. |
| 왼쪽 `btns1-1` | 450×300 크기의 [WgtSetup](src/view/wgtsetup.cpp)을 엽니다. |
| 왼쪽 `btns1-2` | Windows에서 커서를 1초 간격으로 이동시키거나 원위치로 돌립니다. |
| 왼쪽 `btns1-3` | [WndTest](src/view/wndtest.cpp) 객체를 생성합니다. 별도 네이티브 윈도우를 표시하는 호출은 Windows 분기에 있습니다. |
| 왼쪽 `btns1-4`, `btns1-5` | 각각 반복 입력 로그를 출력하거나 다시 그린 영역의 경계 표시를 전환합니다. |
| 오른쪽 `btns2-0`∼`btns2-5` | 버튼 그리기와 포커스를 시연합니다. 별도의 명령 처리는 연결되어 있지 않습니다. |

### 5.3 키보드와 메뉴

방향키와 `Tab`은 포커스 표를 따라 이동합니다.
`Shift+Tab`은 역방향입니다.
`Home`과 `Backspace`는 왼쪽 패널의 첫 버튼으로 이동합니다.
일반 `Space`, `Enter` 및 숫자 키패드의 대응 키로 선택한 위젯을 활성화합니다.
메인 윈도우에서 `Esc`를 누르면 앱 종료를 요청합니다.

[WgtMenu](src/view/wgtmenu.cpp)는 File, Edit, View, Window, Help와 하위 항목을 관리합니다.
포인터와 방향키, `Home`, `End`, `Tab`, `Shift+Tab`으로 탐색할 수 있습니다.
메뉴가 열려 있을 때 `Esc`는 팝업을 닫습니다.
팝업 애니메이션은 33ms 타이머를 사용합니다.
`File → Exit`가 종료 명령에 연결되어 있으며 다른 시연 항목에는 제품별 처리가 없습니다.

### 5.4 모달과 보조 윈도우

[WgtSetup](src/view/wgtsetup.cpp)은 반투명 배경, 드래그 가능한 제목, 닫기 버튼과 세 개의 탭·페이지를
표시합니다.
열기 직후 500ms 대기하고 대기 중인 포인터 메시지를 걸러 내는 시험 코드가 있습니다.
`close` 또는 `Esc`를 누르면 오버레이를 파괴하고 `ExModalUnblock()`으로 중첩 루프를 종료합니다.
탭별 설정을 저장하는 기능은 없습니다.
Windows의 `WndTest`에는 버튼 다섯 개가 있으며 마지막 버튼이 윈도우를 닫습니다.

## 6. 입력과 이벤트 전달

### 6.1 X11 콜백

[WatchApp::startup()](src/watch.cpp)은 X11 연결의 파일 디스크립터를 GUI Watch에 등록합니다.
[onXeventSample()](../libex2/exapp.cpp)은 Xlib 이벤트를 [ExMsg](../libex2/exmessage.h)로 변환합니다.
이벤트의 윈도우 ID를 유지하므로 보조 윈도우의 입력이 메인 윈도우로 전달되지 않습니다.
`appdemo2`와 `EtHost`는 각각 전용 입력기를 사용합니다.
같은 연결에 두 번째 X11 리더를 등록하지 마세요.

| X11 이벤트 | 메시지와 처리 규칙 |
| --- | --- |
| `KeyPress`, `KeyRelease` | 영문, 숫자, 탐색 키, 기능 키, 기호와 숫자 키패드 입력을 `WM_KEYDOWN`, `WM_KEYUP`으로 전달합니다. `lParam`에는 Shift·Ctrl·Alt 및 반복·뗌 상태를 담습니다. |
| XIM 문자 확정 | `XFilterEvent()`를 거쳐 입력기가 확정한 UTF-8을 읽습니다. 버퍼가 작으면 늘려 다시 읽고, 출력 가능한 유니코드 문자마다 `WM_CHAR`를 게시합니다. 조합 중인 문자열을 편집기에 표시하는 기능은 [EtTextInput](../docs/refdoc/ko/api/EtTextInput.md)에서 제공합니다. |
| `MappingNotify` | 키보드 매핑을 새로 읽습니다. |
| `ButtonPress`, `ButtonRelease` | 버튼 1·2·3은 각각 왼쪽·가운데·오른쪽 버튼입니다. `pt`와 `lParam`에 윈도우 기준 좌표를 담습니다. |
| 휠 버튼 4∼7 | 누름만 처리합니다. 세로는 `WM_MOUSEWHEEL`, 가로는 `WM_MOUSEHWHEEL`입니다. `wParam`의 상위 16비트에 한 눈금당 위·오른쪽은 +120, 아래·왼쪽은 −120을 넣습니다. |
| `MotionNotify`, `EnterNotify`, `LeaveNotify` | 이동과 진입은 `WM_MOUSEMOVE`, 이탈은 `WM_MOUSELEAVE`입니다. 연속된 이동은 윈도우, 버튼, 수정 키 상태가 같을 때만 합칩니다. |
| `FocusIn`, `FocusOut` | `WM_SETFOCUS`와 `WM_KILLFOCUS`를 전달합니다. 포커스를 잃거나 윈도우가 숨겨지면 캡처를 풀고 눌린 버튼에 `Ex_PtrCancelled`가 설정된 뗌을 전달해 오작동을 막습니다. |
| `Expose`, `GraphicsExpose` | 마지막 통지에서 `WM_PAINT`를 한 번 게시합니다. 윈도우를 다시 그려 노출된 부분을 복원합니다. |
| `ResizeRequest`, `ConfigureNotify` | 서버가 실제로 적용한 위치와 크기를 각각 `WM_MOVE`의 `pt`와 `WM_SIZE`의 `sz`로 보냅니다. 첫 통지 후에는 바뀐 값만 보냅니다. 같은 윈도우에서 연속으로 받은 구성 통지는 마지막 값으로 합칩니다. |
| `MapNotify`, `UnmapNotify` | `WM_SHOWWINDOW`로 표시 상태를 갱신합니다. 숨겨진 동안에는 이미지 전송을 건너뜁니다. |
| `ClientMessage` | `WM_PROTOCOLS`와 32비트 형식을 확인합니다. `WM_TAKE_FOCUS`는 표시 가능한 윈도우에 포커스를 요청하고 `WM_DELETE_WINDOW`는 해당 윈도우에 `WM_CLOSE`를 보냅니다. |
| `DestroyNotify` | 서버가 이미 제거한 윈도우를 GUI 스레드에서 분리합니다. 같은 윈도우에 파괴 요청을 다시 보내지 않습니다. |

[ExMsgFifo](../libex2/exmessage.cpp)의 용량은 256개입니다.
큐가 가득 차면 현재 이벤트의 남은 메시지를 보관하고 다음 호출에서 먼저 보냅니다.
화면 전송 중 Xlib로 이동한 입력에는 소켓 통지가 다시 오지 않을 수 있습니다.
[LcdOut::onFlush()](src/lcdout.cpp)는 전송 후 `onXeventSample(exWatchDisp, nullptr)`로 대기열을 다시
확인합니다.

[DefWndProc()](../libex2/exwproc.cpp)는 윈도우 핸들과 수명을 검사하고 필터, 기본 처리, 핸들러 순으로
전달합니다.
필터가 `Ex_Break`를 반환하면 기본 닫기 처리를 취소할 수 있습니다.
[ExWindow](../libex2/exwindow.cpp)는 메인 윈도우가 파괴될 때 `WM_QUIT`를 게시합니다.

### 6.2 fb0 터치

[WatchApp::startup()](src/watch.cpp)은 32비트 화면의 행 간격과 메모리 크기를 확인합니다.
장치 정보 조회나 메모리 매핑이 실패하면 초기화를 중단합니다.
터치 범위는 `ABS_X/Y`를 먼저 조회하고 유효한 범위가 없으면 `ABS_MT_POSITION_X/Y`를 확인합니다.

[WatchApp::on_ev2dev()](src/watch.cpp)가 비차단 방식으로 절대 좌표와 멀티터치 위치를 읽습니다.
`BTN_TOUCH`의 누름과 뗌은 왼쪽 버튼 메시지에 대응합니다.
[EmitPtrEvent()](src/message.cpp)는 좌표를 보정하고 이동·누름·뗌을 GUI 큐에 전달합니다.
장치별 회전, 축 반전과 원시 좌표 범위는 실제 패널에서 확인해야 합니다.

### 6.3 명령과 워치독

Linux에서는 표준 입력과 `/tmp/appdemo.fifo`로 명령을 받습니다.
한 번에 최대 511바이트를 읽고 공백으로 나눕니다.
빈 줄은 직전 명령을 반복합니다.
시작할 때 같은 경로에 파일이나 FIFO가 있으면 그대로 두고 표준 입력만 사용합니다.
종료할 때는 직접 만든 FIFO가 같은 경로에 남아 있을 때만 삭제합니다.

| 명령 | [처리 결과](src/appdemo.cpp) |
| --- | --- |
| `enum` | 위젯 트리와 표시 플래그를 출력합니다. |
| `dp`, `dprint` | 출력 수준을 조회하거나 변경합니다. `gps`와 `pkt` 인자도 지원합니다. |
| `scrcap` | `WM_COMMAND`에 `CMD_SCREEN_CAPTURE`를 실어 보냅니다. 앱에서 이 명령으로 파일 저장까지 완료하는 코드는 확인되지 않습니다. |
| `halt` | GUI Watch에 정지를 요청합니다. |

[워치독](src/wdmgr.cpp)은 `/dev/watchdog`를 열고 제한 시간 설정에 성공하면 1초마다
`WDIOC_KEEPALIVE`를 호출합니다.
`_DEBUG`가 정의된 경우 5,000초, 그 밖에는 5초를 요청합니다.
실제 지원 값은 장치에 따라 달라집니다.
장치를 열지 못해도 데모는 계속 실행됩니다.

## 7. 렌더링과 Cairo 래퍼

1. 위젯의 `damage()`가 변경 영역을 기록합니다.
   [ExRender](../libex2/exrender.cpp)는 [ExCanvas](../libex2/excanvas.cpp)에 위젯을 그립니다.
2. [ExCairo](../libex2/excairo.h)는 그리기 콜백에서 캔버스의 문맥을 빌리고 클리핑과 그리기 상태를
   관리합니다.
3. [LcdOut::onFlush()](src/lcdout.cpp)는 `render(painted)`로 실제 그린 영역을 받습니다.
   영역이 비어 있으면 전송을 건너뜁니다.
   변경이 있으면 외접 사각형으로 클립하고 필요하면 회전한 뒤 출력 표면에 합성합니다.
4. X11에서는 `cr_surface_flush()`로 Cairo의 변경을 반영한 뒤 `XPutImage()`로 갱신 영역을 전송합니다.
   회전한 화면은 전체 이미지를 전송합니다.
   `XFlush()`로 X 요청을 내보냅니다.
   fb0에서는 출력 표면이 매핑한 장치 메모리를 사용합니다.

X11 윈도우는 640×360부터 1280×720까지 조절할 수 있습니다.
윈도우 관리자가 크기 힌트를 따르지 않으면 윈도우 필터가 범위 안의 크기를 다시 요청합니다.
기본 갱신 주기는 글리프 애니메이션이 50ms, 백버퍼가 25ms입니다.
타이머 주기와 실제 화면 표시 주기는 다를 수 있습니다.

[excairo.cpp](../libex2/excairo.cpp)는 Cairo의 공용 API를 `cr_*` 이름으로 제공합니다.
표면과 장치, PNG 스트림, 기록 표면, 패턴과 메시, 글꼴과 글리프, 클러스터와 행렬 처리를 포함합니다.
기존 7인자 `cr_scaled_font_text_to_glyphs()`와 클러스터를 받는 10인자 형식을 모두 사용할 수
있습니다.
Cairo 1.18 전용 API는 `CR_VERSION`으로 구분합니다.
경로, 클립 목록과 글리프의 구조체 배치를 맞추기 위해 라이브러리와 앱을 같은 헤더로 다시 빌드하세요.

## 8. 파일과 자원 수명

| 자원 | 사용과 정리 |
| --- | --- |
| `ex2demo.ini` | 실행 디렉터리에서 읽고 정상 종료할 때 윈도우, 로그, 회전과 로캘 설정을 저장합니다. |
| [res/font](res/font/) | NanumGothic, NanumGothicBold, NanumSquareB, NanumSquareEB를 읽습니다. |
| [res/img](res/img/) | `S01090.bmp`와 `S01051.PNG`를 읽습니다. Linux에서는 `../../res`, `../res`, `res` 순으로 찾습니다. |
| XImage | 화면 출력 코드가 픽셀 버퍼를 할당합니다. Cairo 문맥과 표면을 해제하고 버퍼를 반환한 뒤 `data`를 비워 XImage의 이중 해제를 막습니다. |
| X11 입력기 | 포커스가 바뀌면 기존 입력 문맥을 해제합니다. 디스플레이 연결을 닫기 전에 입력 문맥과 입력기를 정리합니다. |

## 9. 제약과 운영 시 주의점

- 윈도우 좌표와 캔버스, 픽셀당 비트 수와 행 간격이 일치해야 합니다.
  X11의 24비트 색 깊이는 XImage의 픽셀당 저장 비트 수와 다를 수 있습니다.
- 앱의 작업 디렉터리 경로 버퍼는 64바이트입니다.
  글꼴이나 이미지가 보이지 않으면 `res.path` 로그와 작업 경로를 확인하세요.
- 두 빌드 구성 모두 디버그 출력을 포함합니다.
  성능 측정 시 빌드 구성, 로그 수준, 해상도와 표시 장치를 기록하세요.

## 10. 요구사항과 확인할 항목

| 식별자 | 현재 구현에서 확인한 기능 | 관련 검증 |
| --- | --- | --- |
| FR-01 | 환경·리소스 초기화와 GUI 루프 시작 | VT-01, VT-02, VT-09 |
| FR-02 | 제목·메뉴·패널·시연 콘텐츠 표시 | VT-01, VT-03, VT-12 |
| FR-03 | 패널 이동과 애니메이션 제어 | VT-05, VT-10 |
| FR-04 | 포인터·키보드 입력, 포커스와 모달 처리 | VT-03, VT-04, VT-06, VT-07, VT-11 |
| FR-05 | 터치 장치와 FIFO 명령 | VT-02, VT-08 |
| FR-06 | 워치독 갱신 | VT-10 |
| FR-07 | 종료 시 윈도우·장치 정리와 환경 저장 | VT-09, VT-11 |

제품 적용 시에는 메뉴별 명령과 설정 적용 범위, 지원 장치와 화면 회전, FIFO 운영 정책과 복수 인스턴스
지원 여부를 결정해야 합니다.
허용 입력 지연, 메모리 한도, 장치 복구와 데이터 보존 기준은 제품 요구사항에 따라 정해야 합니다.

## 11. 검증 절차

Linux x86-64 호스트의 `extk-1.2`에서 실행하세요.
X11 시험은 Xvfb와 xauth를 사용합니다.

```sh
make -C libextk CONF_X11=n test
make -C libextk CONF_X11=y test
xvfb-run -a -s '-screen 0 1680x1050x24' make -C libextk CONF_X11=y test-x11
```

| 식별자 | 조작과 예상 결과 |
| --- | --- |
| VT-01 | 기본 설정으로 실행하고 제목·메뉴·두 패널·배경을 확인하세요. |
| VT-02 | 설정 파일 복사본에서 윈도우 크기와 로캘을 바꾸고 재실행하세요. 회전과 터치 보정은 보드에서 확인하세요. |
| VT-03 | 배경, 하단 패널, 백버퍼 뷰어를 끌어 이동하세요. |
| VT-04 | 방향키와 양방향 Tab, Space, Enter를 눌러 포커스와 활성화를 확인하세요. |
| VT-05 | 오른쪽 패널의 표시·이동과 왼쪽 패널의 타이머 시작·중지를 확인하세요. |
| VT-06 | 메뉴에서 키 탐색과 Esc 닫기, File → Exit 종료를 확인하세요. |
| VT-07 | Setup을 열고 닫기 버튼 또는 Esc로 원래 화면으로 돌아오는지 확인하세요. |
| VT-08 | 터미널 또는 FIFO에서 `enum`, `dp`, 빈 줄과 `halt`를 한 줄씩 전달하세요. |
| VT-09 | 접속할 수 없는 `DISPLAY`를 지정하고 실패 반환과 FIFO 정리를 확인하세요. |
| VT-10 | 실기에서 장시간 실행하며 CPU, 메모리, 갱신률, 입력 지연과 워치독 동작을 측정하세요. |
| VT-11 | [X11 시험](../libextk/tests/x11/events.cpp)으로 두 윈도우의 입력 대상, 휠 방향, 포커스 취소, 큐 포화, 닫기 거부와 외부 파괴를 검사합니다. |
| VT-12 | [Cairo 시험](../libextk/tests/cairo.cpp)과 [문자·경로 시험](../libextk/tests/utf8.cpp)으로 픽셀, PNG 스트림 오류, 행렬·패턴, 글리프와 한글 파일 경로를 확인합니다. |

호스트에서는 Xvfb에서 윈도우 크기 변경, 숨김·복원과 종료를 확인했습니다.
i.MX8용 X11과 fb0 실행 파일은 교차 빌드했으며 AArch64 QEMU에서 Cairo와 X11 이벤트 시험을
통과했습니다.
실제 보드의 화면·터치·워치독과 Windows의 AppDemo 실행은 별도 확인 대상입니다.
