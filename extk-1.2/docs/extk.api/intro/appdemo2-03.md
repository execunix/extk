# [appdemo2-03] 프로그램 시작과 입력 메시지

[English](en/appdemo2-03.md)

[전체 목록](README.md) · 게시글 20 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=20) · [블로그 원문](https://www.execunix.net/2026/12/extk-12-app-examples.html)

## 개요

앱에서 **F4**를 누르면 리스트뷰 데모가 열립니다. 팝업을 띄워 둔 동안에도 제목 바의 시계는 계속 움직입니다.
**Esc**를 한 번 누르면 리스트뷰 팝업만 닫히고, 한 번 더 누르면 앱이 종료됩니다.
이 세 가지 동작을 따라가며 메인 스레드에서 읽은 명령과 GUI 스레드에서 받은 키 입력이 같은 팝업을 여는 과정을 살펴봅니다.

**핵심 요약**

- Main Watch가 읽은 `key f4` 명령과 키보드의 F4 입력은 GUI 스레드의 같은 윈도우 필터에서 리스트뷰 데모를 엽니다.
- 모달 팝업이 열려 있어도 같은 GUI 스레드에서 중첩 루프가 실행되므로 시계가 계속 갱신됩니다.
- X11 이벤트와 evdev 터치, 합성 입력은 모두 libex2 메시지 큐를 거쳐 같은 윈도우 필터에 도착합니다.

## 1. 첫 화면에서 입력 경로 확인하기

### Linux X11에서 실행하기

X 서버에 연결할 수 있는 Linux x86-64 터미널에서 `extk-1.2/appdemo2/`로 이동한 뒤 실행해주세요.
`CONF_X11=y`를 지정하면 같은 출력 방식을 사용하는 `libexux`와 `libex2`도 함께 빌드합니다.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

| 순서 | 조작 | 예상 결과 | 확인할 함수 |
| --- | --- | --- | --- |
| 1 | 처음 실행합니다. | 위젯 페이지가 보이고 첫 메뉴가 포커스를 받습니다. | [WndMain::start](../../../appdemo2/src/view/wndmain.cpp) |
| 2 | F4를 누릅니다. | 리스트뷰 팝업이 열리고 확인 버튼에 포커스가 갑니다. | [WndMain::onFilter](../../../appdemo2/src/view/wndmain.cpp) |
| 3 | 2초 동안 기다립니다. | 팝업이 열린 상태에서 시계가 갱신됩니다. | [WndMain::onClock](../../../appdemo2/src/view/wndmain.cpp) |
| 4 | Esc를 한 번 누릅니다. | 팝업이 닫히고 이전 포커스가 복원됩니다. | [WgtListPopup::askModal](../../../appdemo2/src/view/wgtlistpopup.cpp) |
| 5 | 메인 화면에서 Esc를 누릅니다. | 앱이 종료되고 터미널로 돌아옵니다. | [종료 요청](../../../appdemo2/src/view/wndmain.cpp) |

### 다른 환경에서 따라가기

Linux fb0 빌드는 터치와 명령 입력을 사용합니다. 키보드가 없는 장치에서는
[명령과 입력 자동화](appdemo2-09.md)의 방법으로 `key f4`와 `key esc`를 보내면 됩니다.

## 2. 메인 스레드에서 명령 입력을 준비하고 GUI 스레드에서 윈도우 만들기

![메인 스레드에서 설정과 리소스를 준비하고 GUI 스레드에서 윈도우를 표시한 뒤 두 스레드가 합류해 자원을 정리하는 순서](img/appdemo2-03-01-lifecycle.svg)

[`WatchApp`과 `WatchGui`](../../../appdemo2/src/watch.h)는 모두 `ExWatch`를 상속합니다.
[Linux의 `main()`과 Windows의 `WinMain()`](../../../appdemo2/src/appdemo2.cpp)은 `ExApp::init()`에 `&gWatchApp`을 넘깁니다.
[ExModule::init()](../../../libex2/excu/exmodule.cpp)은 이 Main Watch를 메인 스레드에 연결합니다.
[ExApp::runGui()](../../../libex2/extk/exapp.cpp)가 실행되는 동안 `exWatchMain`은 `gWatchApp`을, `exWatchDisp`와 `exWatchLast`는 `gWatchGui`를 가리킵니다.
메인 스레드는 표준 입력과 명령용 FIFO 또는 파이프를 읽고, GUI 스레드는 `ExMainLoop()`에서 명령과 화면 입력을 처리합니다.

[앱 진입점](../../../appdemo2/src/appdemo2.cpp) · [장치 초기화](../../../appdemo2/src/watch.cpp)

### 각 단계에서 어떤 자원을 준비할까요?

| 단계 | 호출 | 준비되는 상태 |
| --- | --- | --- |
| 1 | [`InputRecording::prepare()`](../../../appdemo2/src/inputrecording.cpp) → `gWatchApp.runApp()` | 메인 스레드가 `gWatchGui.recording`에 녹화 경로를 복사하거나 재생 파일을 읽고 검사합니다. 준비에 실패하면 `runApp()`을 호출하지 않습니다. |
| 2 | `init(16U, 0U)` → `initEnv()` → `initRes()` → [`WatchApp::startup()`](../../../appdemo2/src/watch.cpp) | 메인 스레드에서 Main Watch를 초기화하고 설정과 리소스를 불러온 뒤 명령 입력을 감시할 콜백과 타이머를 등록합니다. |
| 3 | `ExApp::runGui()` → `gWatchGui.runGui()` | GUI 스레드에서 [`WatchGui::startup()`](../../../appdemo2/src/watch.cpp)으로 장치를 준비하고 `cmdline_callback_list.add()`로 명령 콜백을 등록합니다. |
| 4 | `gLcdOut.init()` → `beginEnvSession()` | 출력 경로를 준비하고 장치에서 읽은 값을 반영해 `initEnv()`에서 기록한 설정 비교 기준을 갱신합니다. |
| 5 | `run_window()` → `window.start(gWatchApp)` | 출력 콜백과 필터를 연결하고 메인 윈도우, 위젯 캔버스, 위젯 트리를 만듭니다. `WndMain`의 표시 타이머를 Main Watch에 등록합니다. |
| 6 | `ExApp::mainWnd = &window` | 이후 메시지를 받을 메인 윈도우가 정해집니다. X11에서는 연결 감시를 시작합니다. 모든 환경에서 요청한 입력 녹화·재생을 시작합니다. |
| 7 | `window.flush()` → `ExMainLoop()` | 첫 프레임을 그린 뒤 메시지와 타이머를 처리합니다. |

`WatchApp::runApp()`에서 호출하는 `init(16U, 0U)`의 두 번째 인자 `0U`는 현재 스레드에서 실행한다는 뜻입니다. Main Watch의 잠금을 풀어 둔 상태로 `ExApp::runGui()`를 호출합니다.
`ExApp::runGui()`는 `gWatchGui`를 초기화하고 GUI 스레드에서 이 워치의 잠금을 잡은 채 진입 함수로 넘긴 람다를 실행합니다. 람다는 `gWatchGui.runGui()`를 호출합니다. 각 워치는 I/O를 기다리는 동안 자신의 잠금을 풀었다가 대기가 끝나면 다시 잠급니다.

[앱 초기화](../../../appdemo2/src/appdemo2.cpp) · [ExWatch::init](../../../libex2/excu/exwatch.cpp) · [잠금과 깨우기](../../../libex2/excu/exwatch.h)

### 위젯 캔버스와 출력 장치 구별하기

환경과 관계없이 [WndMain::start()](../../../appdemo2/src/view/wndmain.cpp)가 위젯을 그릴 `ExCanvas`를 만듭니다.
그 캔버스의 픽셀을 화면에 내보내는 방식은 환경마다 다릅니다.

| 환경 | `WatchGui::startup()`의 작업 | `LcdOut`과 화면 출력 |
| --- | --- | --- |
| Linux X11 | X 서버에 연결하고 윈도우의 최소 크기를 640×360으로 맞춥니다. | [`XImage`의 픽셀 버퍼](../../../appdemo2/src/lcdout.cpp)에 Cairo 표면이나 `ExglPresenter`를 연결하고 `XPutImage()`로 전송합니다. |
| Windows | 저장한 윈도우 크기로 화면 크기와 입력 범위를 설정합니다. | [WM_PAINT 처리기](../../../appdemo2/src/lcdout.cpp)에서 윈도우의 갱신 영역에 맞춰 캔버스를 전송합니다. |
| Linux fb0 | [프레임버퍼](../../../appdemo2/src/watch.cpp)를 메모리에 매핑합니다. 터치 장치를 열 수 없으면 명령 입력으로 계속 진행합니다. | [장치의 행 바이트 수](../../../appdemo2/src/lcdout.cpp)에 맞춰 매핑된 메모리에 Cairo 표면이나 `ExglPresenter`를 연결합니다. |

### X11 연결을 나중에 등록하는 이유

[run_window()](../../../appdemo2/src/appdemo2.cpp)에서 `window.start(gWatchApp)`를 호출하기 전에 `flushFunc`를 설정하고
X11 윈도우 구성 필터와 크기 변경 필터를 등록합니다. 다음은 윈도우 생성 직후의 코드입니다.

```cpp
if (window.start(gWatchApp) != 0) {
    return EXIT_FAILURE;
}
ExApp::mainWnd = &window;
#ifdef CONF_X11
if (!gWatchGui.startX11Events()) {
    return EXIT_FAILURE;
}
#endif // CONF_X11
```

[WatchGui::on_x11()](../../../appdemo2/src/watch.cpp)은 시작하자마자 `ExApp::mainWnd->getHwnd()`로 대상 윈도우를 찾습니다.
따라서 [startX11Events()](../../../appdemo2/src/watch.cpp)를 호출할 때는 윈도우 핸들과 `mainWnd`가 모두 준비되어 있어야 합니다.
이 함수는 `ioAdd()`로 X11 연결을 등록한 직후 `on_x11(this, nullptr)`을 한 번 호출해 윈도우를 만드는 동안
Xlib에 쌓인 이벤트까지 처리합니다.

화면을 출력하는 동안에도 Xlib가 입력을 미리 읽으면 `epoll`이 새 입력을 알리지 않을 수 있습니다.
그래서 [blit_x11()](../../../appdemo2/src/lcdout.cpp)은 `XFlush()` 직후 [drainBufferedX11Events()](../../../appdemo2/src/watch.cpp)를 호출해 Xlib 버퍼에 남은 이벤트를 처리합니다.

## 3. GUI 이벤트 루프 한 바퀴 따라가기

[첫 화면에서](#1-첫-화면에서-입력-경로-확인하기) F4를 누르고 Esc를 누르기까지 2초 동안 어떤 함수가 실행될까요?
제목 바의 시계는 팝업이 열린 동안에도 움직이고, 팝업이 닫히면 상태 바에 선택을 취소했다는 문구가 남습니다.

![F4를 처리하던 GUI 스레드가 안쪽 모달 루프에서 Main Watch가 읽은 시각을 표시합니다. Esc로 팝업을 닫으면 이전 포커스를 복원하고 바깥쪽 키 처리로 돌아갑니다.](img/appdemo2-03-02-event-loop.svg)

[ExMainLoop()](../../../libex2/extk/exapp.cpp)에서 시작한 바깥쪽 루프가 F4를 전달하면 [WndMain::onFilter()](../../../appdemo2/src/view/wndmain.cpp)가 `openPopup(POPUP_LIST)`를 호출합니다.
[WgtListPopup::askModal()](../../../appdemo2/src/view/wgtlistpopup.cpp)이 호출하는 [ExDialog::exec(gWatchGui, &btn_ok)](../../../libex2/exux/exdialog.cpp)는 `beginModal()`로 별도의 `ExModalCtrl`을 등록합니다.
이어서 확인 버튼에 포커스를 주고 **같은 GUI 스레드**에서 [runModal()](../../../libex2/extk/exmodal.cpp)을 한 번 더 호출합니다.
한 주기의 처리 순서와 메시지·타이머의 처리 한도는 [libex2의 기본 루프와 GUI 루프](libex2-03.md#1-기본-루프와-gui-루프)에서 확인하면 됩니다.

### 리스트뷰 팝업이 열려 있어도 시계가 움직이는 이유

메인 스레드의 [WndMain::onDisplay()](../../../appdemo2/src/view/wndmain.cpp)는 1초마다 시각을 읽습니다.
Linux에서는 [WatchGui::postFrame()](../../../appdemo2/src/watch.cpp)으로, Windows에서는 [`WM_APP_FRAME`](../../../appdemo2/src/view/wndmain.cpp)으로 GUI 스레드에 새 표시 값이 있음을 알립니다.
F4 처리가 끝나기 전에도 안쪽 루프에서 이 알림을 받을 수 있습니다. [presentFrame()](../../../appdemo2/src/view/wndmain.cpp)이 최신 시각을 꺼내 `onClock()`에 넘기면 제목 바의 시계와 상태 표시가 갱신됩니다.

Esc를 누르면 [ExDialog::onKeyDown()](../../../libex2/exux/exdialog.cpp)이 [취소 버튼의 콜백](../../../appdemo2/src/view/wgtlistpopup.cpp)을 호출합니다.
`reject()`를 거쳐 `gWatchGui.endModal()`이 안쪽 루프에 응답하면 `exec()`가 팝업을 숨기고 이전 포커스가 유효한지 확인해 복원합니다.
이제 `askModal()`이 `-1`을 반환하고, 바깥쪽의 [WndMain::showListDemo()](../../../appdemo2/src/view/wndmain.cpp)가 상태 바에 취소 결과를 표시합니다.
[메시지 필터와 모달 팝업](appdemo2-08.md)에서 사용자 리스트뷰 위에 편집기를 열 때의 동작도 확인하면 됩니다.

두 스레드가 입력을 기다리는 방법은 운영체제에 따라 다릅니다.
Linux에서는 [파일 디스크립터](../../../libex2/excu/exwatch.cpp)를 기다립니다. [Windows](../../../libex2/excu/exwatch_w32.cpp)에서 Main Watch는 `WaitForMultipleObjects()`로 이벤트 핸들을 기다립니다. GUI 스레드는 `MsgWaitForMultipleObjectsEx()`로 핸들과 윈도우 메시지를 함께 기다립니다.
Windows에서 윈도우를 옮기거나 크기를 조절하는 동안 GUI 루프가 지연돼도 Main Watch는 명령을 읽고 표시할 값을 계산합니다. GUI 스레드는 루프가 다시 진행될 때 그 명령을 실행합니다. 이동·크기 조절 중에도 Windows가 `WM_APP_FRAME`을 배달하면 GUI 스레드가 시계와 로봇, 커서 표시를 갱신합니다.

## 4. 장치 입력이 윈도우에 도착하는 경로

![X11 이벤트와 evdev 터치, 합성 입력이 libex2 메시지 큐를 거쳐 윈도우 프로시저로 연결되는 과정](img/appdemo2-03-03-input-routing.svg)

X11에서 F4를 누르거나 표준 입력으로 `key f4` 명령을 보내보면 됩니다. 두 경우 모두 윈도우 필터가 `WM_KEYDOWN`과 `VK_F4`를 확인합니다.

### 입력에 따라 어떤 메시지가 만들어질까요?

| 입력 | 변환 | 윈도우에서 확인할 값 |
| --- | --- | --- |
| [X11 키보드](../../../appdemo2/src/watch.cpp) | 지원하는 키 심벌은 `WM_KEYDOWN`과 `WM_KEYUP`으로 보냅니다. [XIM 입력기](../../../libex2/exux/extextinput.cpp)가 반환한 UTF-8 확정 문자열은 유니코드 문자마다 `WM_CHAR`로 보냅니다. | `wParam`에 가상 키 또는 문자 코드가 들어갑니다. 키 메시지는 Shift 여부를 `lParam`에 담습니다. |
| [X11 포인터](../../../appdemo2/src/watch.cpp) | 왼쪽 버튼의 누름·뗌을 보존하고 연속된 이동은 최신 좌표로 합칩니다. | `pt`는 윈도우 좌표입니다. 휠은 `WM_APP_LIST_WHEEL`의 `lParam`에 위로 −3행, 아래로 +3행을 담습니다. |
| [Windows 키보드와 휠](../../../appdemo2/src/view/wndmain.cpp) | 녹화 전에 Shift 상태와 휠 좌표를 변환합니다. IME가 전달한 조합과 확정 문자열은 [이름 입력란](../../../appdemo2/src/view/wgtuseredit.cpp)에 보냅니다. | 키 메시지의 `lParam`은 Shift 상태를, `WM_APP_LIST_WHEEL`의 `lParam`은 이동할 행 수를 담습니다. |
| fb0 터치 | `SYN_REPORT`에서 축과 접촉 상태를 비교해 누름·이동·뗌으로 변환합니다. | [TouchCalib()](../../../appdemo2/src/message.cpp)가 축 교환과 반전을 적용한 물리 좌표를 화면 회전에 맞춰 논리 좌표로 역변환합니다. |
| [합성 입력](../../../appdemo2/src/appdemo2.cpp) | `click`은 누름과 뗌을, `drag`는 그 사이에 이동 8개를 추가해 보냅니다. | [EmitPtrEvent()](../../../appdemo2/src/message.cpp)에 윈도우 좌표를 직접 넘깁니다. 합성 드래그는 이동 제한을 끕니다. |

### 큐에 넣을 때와 꺼낼 때

[X11 포인터 처리기](../../../appdemo2/src/watch.cpp)는 같은 윈도우의 연속된 `MotionNotify`를 **X11 이벤트를 읽는 단계에서** 마지막 좌표로 합칩니다. 윈도우 좌표를 담은 메시지는 `ExPostMessage(em)`으로 보내므로 GUI 큐에서 다시 합치지 않습니다.
[터치와 합성 포인터 처리기](../../../appdemo2/src/message.cpp)는 `ExPostMessage(em, throttle)`로 전송합니다.
터치와 합성 드래그에는 `false`를 넘겨 연속된 이동을 합치지 않습니다. `click`은 [기본값](../../../appdemo2/src/message.h)인 `true`를 쓰지만 누름과 뗌만 보내므로 합칠 이동이 없습니다.

[메시지 큐](../../../libex2/extk/exmessage.cpp)는 메시지를 복사하고 `exWatchDisp`가 가리키는 `gWatchGui`를 깨웁니다. 큐가 빌 때까지 후속 메시지는 같은 알림을 사용합니다.
[ExPostMessage()](../../refdoc/ko/api/Global.md#expostmessage)의 반환값은 게시 성공 여부입니다. 윈도우 콜백의 실행 결과는 나중에 결정됩니다.

큐가 가득 차면 [`WatchGui::postX11()`](../../../appdemo2/src/watch.cpp)이 현재 X11 이벤트에서 아직 보내지 못한 메시지를 `x11_pending`에 보관합니다. 다음 호출에서 이 메시지부터 보냅니다. [`LcdOut::onFlush()`](../../../appdemo2/src/lcdout.cpp)는 그릴 영역이 없어도 대기 중인 메시지와 Xlib에 남은 입력을 확인합니다.

[ExWatch::dispatch()](../../../libex2/extk/exmodal.cpp)가 메시지를 꺼내는 방식은 플랫폼마다 다릅니다.

- Linux에서는 [ExPeekMessage(msg)](../../refdoc/ko/api/Global.md#expeekmessage)가 내부 큐에서 다음 메시지를 꺼내 `msg`에 복사합니다.
- Windows에서는 `exMsgList.getMessage(msg)`로 내부 메시지의 `pt`와 취소 플래그를 보존합니다. 매 여덟 번째 차례에는 `PeekMessageW()`로 운영체제 큐를 먼저 확인하고, 비어 있으면 내부 메시지를 처리합니다. 다른 차례에도 내부 큐가 비면 운영체제 큐를 확인합니다. `WM_QUIT` 이외의 네이티브 메시지에는 `TranslateMessage()`와 `DispatchMessageW()`를 호출합니다.

일반 내부 메시지는 [DefWndProc()](../../../libex2/extk/exwproc.cpp)가 처리합니다. `hwnd`가 `None`이면 등록된 메인 윈도우를 사용합니다.

윈도우를 찾은 뒤에는 [윈도우 필터 → 기본 처리 → 윈도우 핸들러](../../../libex2/extk/exwproc.cpp) 순서로 진행합니다.
필터가 `Ex_Break`를 반환하면 그 메시지의 다음 처리는 생략됩니다.
예를 들어 F4는 `WndMain::onFilter()`가 직접 처리합니다. `list` 명령은 `WM_APP_SHOW`를 발행하고
[WndMain::onHandler()](../../../appdemo2/src/view/wndmain.cpp)가 받아 같은 `openPopup()`에 도착합니다.

## 5. 종료 요청과 자원 정리

| 동작 | 처리 방식 | 종료 범위 |
| --- | --- | --- |
| 리스트뷰 데모에서 Esc | [ExDialog](../../../libex2/exux/exdialog.cpp)가 현재 모달 루프를 종료하고 이전 포커스를 복원합니다. | 현재 리스트뷰 팝업 |
| 일반 화면에서 Esc 또는 `quit` | [ExQuitMainLoop()](../../../libex2/extk/exapp.cpp)가 `gWatchGui.setHalt()`를 호출합니다. | GUI 루프 전체 |
| `halt` | [setHalt()](../../../libex2/excu/exwatch.cpp)를 `gWatchGui`에 직접 호출합니다. | GUI 루프 전체 |

[앱의 정리 코드](../../../appdemo2/src/appdemo2.cpp)는 다음 순서를 지킵니다.

1. `run_window()`를 벗어날 때 [`WndMain::stopDisplay()`](../../../appdemo2/src/view/wndmain.cpp)가 Main Watch의 잠금을 잡고 표시 타이머를 해제합니다. 이어 [InputRecording::finish()](../../../appdemo2/src/inputrecording.cpp)에서 녹화 스트림을 닫고 재생 타이머를 해제합니다.
2. 출력 장치와 `gWatchGui`가 유효한 동안 `window->destroy()`와 `ExApp::collect()`를 호출하고 윈도우 객체를 해제합니다. 이때 [로봇 페이지](../../../appdemo2/src/view/wgtpages.cpp)의 작업 스레드도 종료합니다.
3. 고정 풀과 명령 목록에 등록이 남아 있으면 종료 코드를 `EXIT_FAILURE`로 설정합니다. GUI 스레드에서 `gLcdOut.fini()`와 [`WatchGui::cleanup()`](../../../appdemo2/src/watch.cpp)을 호출합니다. fb0에서는 Cairo 표면을 해제하거나 `ExglPresenter`를 초기화한 뒤 프레임버퍼 매핑을 해제합니다.
4. `WatchGui::runGui()`가 반환하면 Main Watch가 멈춥니다. 메인 스레드는 `ExApp::runGui()`에서 GUI 스레드와 합류한 뒤 [`WatchApp::cleanup()`](../../../appdemo2/src/watch.cpp)과 [`finiRes()`](../../../appdemo2/src/res.cpp)로 명령 입력과 리소스를 정리합니다. 앱이 정상적으로 종료될 때만 `saveEnv()`로 변경한 항목을 최신 INI 파일에 반영합니다. 이어서 `gWatchApp.fini()`로 Main Watch를 정리하고 [ExApp::fini()](../../../libex2/extk/exapp.cpp)로 프로세스 정리를 마칩니다.

## 6. 실습으로 메시지 경로 비교하기

앞에서 빌드한 X11 실행 파일에 다음 명령을 한 번에 보내주세요. 명령이 빠르게 처리되므로 팝업은 잠깐만 보일 수 있습니다.
터미널의 `enum` 출력으로 각 단계에서 리스트뷰 팝업이 표시되는지 확인합니다.

```sh
printf '%s\n' 'key f4' 'enum' 'key esc' 'enum' 'list' 'enum' 'key esc' 'quit' |
    ../out/dbg/appdemo2_x11_x64_a.bin
```

`WgtListPopup` 행의 표시는 첫 번째 `enum`에서 `[*]`, 두 번째에서 `[ ]`, 세 번째에서 다시 `[*]`입니다.
키 입력과 명령은 서로 다른 경로로 같은 리스트뷰 팝업을 엽니다.
[enum 출력 코드](../../../appdemo2/src/appdemo2.cpp)는 각 위젯 자체의 표시 플래그를 출력하므로 자식만 보고 상위 팝업의 상태를 판단하지 말아주세요.

| 증상 | 먼저 확인할 곳 |
| --- | --- |
| X11 윈도우가 뜨지 않습니다. | [X11 연결](../../../libex2/extk/exapp.cpp)에서 `DISPLAY`, 화면 깊이 24 또는 32, TrueColor 지원 여부를 확인해주세요. |
| fb0에서 화면만 보입니다. | [장치 경로](../../../appdemo2/src/watch.cpp)가 실제 터치 장치와 맞는지, [축 조회](../../../appdemo2/src/watch.cpp)가 성공하는지 확인해주세요. |
| X11 윈도우 크기 변경이나 다시 그리기가 예상과 다릅니다. | [ConfigureNotify·Expose 변환](../../../appdemo2/src/watch.cpp)과 [그리기와 부분 갱신](appdemo2-06.md)을 따라가주세요. |
| 휠 방향이나 터치 취소 동작이 궁금합니다. | [특수 이벤트 처리기](appdemo2-10.md)에서 휠 좌표 판정과 [터치 취소 메시지](../../../appdemo2/src/message.cpp)를 확인해주세요. |

## 마치며

Main Watch가 명령을 읽는 동안 GUI 스레드는 입력, 타이머, 그리기를 차례로 처리합니다. 팝업의 응답을 기다리는 동안에도 GUI 루프의 처리 순서는 유지됩니다.
입력에 반응이 없다면 메시지 큐, 윈도우 필터, 위젯 순으로 확인해 어느 단계에서 전달이 멈췄는지 찾을 수 있습니다.
다음 글에서는 입력을 받는 위젯 트리와 레이아웃을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · libex2 API 사용 패턴](appdemo2-02.md) · [목차](appdemo2-02.md#목차) · [다음 · 위젯 트리와 레이아웃](appdemo2-04.md)
