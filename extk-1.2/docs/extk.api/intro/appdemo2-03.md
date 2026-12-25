# [appdemo2-03] 프로그램 시작과 입력 메시지

[전체 목록](README.md) · [게시글 10](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=10)

## 개요

앱을 열고 **F4**를 누르면 리스트뷰 데모가 열립니다. 팝업이 열린 동안에도 제목 표시줄의 시계는 계속 움직입니다.
**Esc**를 한 번 누르면 리스트뷰 팝업만 닫히고, 한 번 더 누르면 앱이 종료됩니다.
이 세 가지 동작을 따라가며 메인 스레드의 `WatchApp`이 입력과 타이머, 그리기를 어떤 순서로 처리하는지 살펴보겠습니다.

**핵심 요약**

- 메인 스레드의 `WatchApp` 하나가 GUI를 맡아 매 주기 메시지 처리, 타이머 실행, 화면 갱신, I/O 대기를 반복합니다.
- 모달 팝업은 같은 watch에서 안쪽 루프를 돌리므로 팝업이 열려 있어도 시계와 그리기가 멈추지 않습니다.
- X11 이벤트와 evdev 터치, 합성 입력은 모두 libex2 메시지 큐를 거쳐 같은 윈도우 필터에 도착합니다.

## 1. 첫 화면에서 입력 경로 확인하기

### Linux X11에서 실행하기

X 서버에 연결할 수 있는 Linux x86-64 터미널에서 `extk-1.2/appdemo2`로 이동한 뒤 실행해주세요.
`CONF_X11=y`를 지정하면 같은 출력 방식을 사용하는 `libextk`와 `libex2`도 함께 빌드합니다.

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

## 2. 메인 스레드에서 윈도우를 준비하는 순서

![ExApp 초기화부터 플랫폼별 출력 준비, 윈도우 생성, 첫 화면 표시와 종료 후 자원 정리까지의 순서](img/appdemo2-03-01-lifecycle.svg)

`WatchApp`은 [ExWatch를 상속한 클래스](../../../appdemo2/src/watch.h)입니다. 이 예제에서는 메인 스레드 하나가
GUI 작업을 맡습니다. [Linux의 `main()`과 Windows의 `WinMain()`](../../../appdemo2/src/appdemo2.cpp)은 `ExApp::init()`에
`&gWatchApp`을 넘깁니다. [ExInitProcess()](../../../libex2/exthread.cpp)가
`exWatchMain`, `exWatchDisp`, `exWatchLast`에 이 객체를 지정합니다. 따라서 이 앱에서
`ExMainLoop()`가 사용하는 watch와 `ExTimer::init(nullptr, …)`가 선택하는 watch가 같습니다.

[앱 진입점](../../../appdemo2/src/appdemo2.cpp) · [장치 초기화](../../../appdemo2/src/watch.cpp)

### 각 단계에서 어떤 자원을 준비할까요?

| 단계 | 호출 | 준비되는 상태 |
| --- | --- | --- |
| 1 | `InputRecording::prepare()` → `initEnv()` → `initRes()` | 녹화 경로를 보관하거나 재생 파일을 읽고 검사합니다. 이어서 설정과 글꼴, 이미지, 스킨, 문구를 준비합니다. |
| 2 | `gWatchApp.startup()` | `ExWatch::init(16UL, 0UL)`로 I/O 감시를 준비하고 플랫폼별 장치와 명령 입력을 연결합니다. |
| 3 | `gWatchApp.enter()` → `cmdline_callback_list.add()` | GUI Watch의 뮤텍스를 잠그고 명령을 해석할 콜백을 등록합니다. |
| 4 | `gLcdOut.init()` → `beginEnvSession()` | 출력 경로를 준비하고 이후 설정 변경을 비교할 기준값을 저장합니다. |
| 5 | `run_window()` → `window.start()` | 출력 콜백과 필터를 연결하고 메인 윈도우, 위젯 캔버스, 위젯 트리를 만듭니다. |
| 6 | `ExApp::mainWnd = &window` | 이후 메시지를 받을 메인 윈도우가 정해집니다. X11에서는 연결 감시를 시작합니다. 모든 환경에서 요청한 입력 녹화·재생을 시작합니다. |
| 7 | `window.flush()` → `ExMainLoop()` | 첫 프레임을 그린 뒤 메시지와 타이머를 처리합니다. |

`ExWatch::init()`의 두 번째 인자는 새로 생성할 스레드의 스택 크기입니다. 여기서는 `0UL`을 넘겨 현재 스레드에서 실행합니다.
`enter()`와 `leave()`는 이 watch의 잠금을 제어합니다. I/O를 기다리는 동안에는 잠금을 풀고, 대기가 끝나면 다시 잠급니다.

[앱 초기화](../../../appdemo2/src/appdemo2.cpp) · [ExWatch::init](../../../libex2/exwatch.cpp) · [잠금과 깨우기](../../../libex2/exwatch.h)

### 위젯 캔버스와 출력 장치 구별하기

환경과 관계없이 [WndMain::start()](../../../appdemo2/src/view/wndmain.cpp)가 위젯을 그릴 `ExCanvas`를 만듭니다.
그 캔버스의 픽셀을 화면에 내보내는 방식은 환경마다 다릅니다.

| 환경 | `startup()`의 작업 | `LcdOut`과 화면 출력 |
| --- | --- | --- |
| Linux X11 | X 서버에 연결하고 윈도우의 최소 크기를 640×360으로 맞춥니다. | [XImage와 픽셀을 공유하는 Cairo 표면](../../../appdemo2/src/lcdout.cpp)을 만들고 `XPutImage()`로 전송합니다. |
| Windows | 명명된 파이프와 리디렉션한 표준 입력을 감시합니다. | [WM_PAINT 처리기](../../../appdemo2/src/lcdout.cpp)에서 윈도우의 갱신 영역에 맞춰 캔버스를 전송합니다. |
| Linux fb0 | [프레임버퍼](../../../appdemo2/src/watch.cpp)를 메모리에 매핑합니다. 터치 장치를 열 수 없으면 명령 입력으로 계속 진행합니다. | [장치의 행 바이트 수](../../../appdemo2/src/lcdout.cpp)를 사용해 매핑된 메모리 위에 Cairo 표면을 만듭니다. |

### X11 연결을 나중에 등록하는 이유

[run_window()](../../../appdemo2/src/appdemo2.cpp)에서 `window.start()`를 호출하기 전에 `flushFunc`를 설정하고
X11 윈도우 구성 필터와 크기 변경 필터를 등록합니다. 다음은 윈도우 생성 직후의 코드입니다.

```cpp
if (window.start() != 0) {
    return EXIT_FAILURE;
}
ExApp::mainWnd = &window;
#ifdef CONF_X11
if (!gWatchApp.startX11Events()) {
    return EXIT_FAILURE;
}
#endif // CONF_X11
```

[WatchApp::on_x11()](../../../appdemo2/src/watch.cpp)은 시작하자마자 `ExApp::mainWnd->getHwnd()`로 대상 윈도우를 찾습니다.
따라서 [startX11Events()](../../../appdemo2/src/watch.cpp)를 호출할 때는 윈도우 핸들과 `mainWnd`가 모두 준비되어 있어야 합니다.
이 함수는 `ioAdd()`로 X11 연결을 등록한 직후 `on_x11(nullptr)`을 한 번 호출해 윈도우를 만드는 동안
Xlib에 쌓인 이벤트까지 처리합니다.

화면을 출력하는 동안에도 Xlib가 입력을 미리 읽으면 `epoll`이 새 입력을 알리지 않을 수 있습니다.
그래서 [blit_x11()](../../../appdemo2/src/lcdout.cpp)은 `XFlush()` 직후 [drainBufferedX11Events()](../../../appdemo2/src/watch.cpp)를 호출해 Xlib 버퍼에 남은 이벤트를 처리합니다.

## 3. GUI 이벤트 루프 한 바퀴 따라가기

![메시지 배달, 만료 타이머 실행, 화면 갱신과 지연 정리, 입출력 대기를 반복하는 GUI 루프](img/appdemo2-03-02-event-loop.svg)

[ExMainLoop()](../../../libex2/exapp.cpp)는 `exWatchDisp->guiloop()`을 호출합니다.
[guiloop()](../../../libex2/exwatch.cpp)은 `ExModalCtrl` 한 개를 만들고
[modalBlock()](../../../libex2/exwatch.cpp)에 넘깁니다. 반복문은 이 함수 안에 있습니다.

| 순서 | 실행 지점 | F4를 누른 예에서 일어나는 일 |
| --- | --- | --- |
| 1 | [dispatch(ctrl)](../../../libex2/exwatch.cpp) | 큐에 도착한 키 메시지를 꺼냅니다. 윈도우 필터가 F4를 받아 리스트뷰 데모를 엽니다. |
| 2 | `timerset.invoke(tickCount)` | 실행 시각이 된 타이머를 호출합니다. 시계 타이머는 표시할 문자열과 다시 그릴 영역을 갱신합니다. |
| 3 | `mainWnd->flush()` → `ExApp::collect()` | 메인 윈도우가 있으면 그리기를 반영하고 [정리를 미룬 윈도우와 위젯](../../../libex2/exapp.cpp)을 처리합니다. |
| 4 | `iomuxmap.invoke(waittick)` | 다음 타이머 시한이나 입력을 기다립니다. 준비된 I/O 콜백이 발행한 메시지는 다음 배달 단계로 넘어갑니다. |

Linux에서는 [파일 디스크립터](../../../libex2/exwatch.cpp)를, Windows에서는 [이벤트 핸들과 윈도우 메시지](../../../libex2/exwatch_w32.cpp)를 기다립니다.
한 콜백에서 오래 걸리는 작업을 하면 뒤에 있는 타이머와 화면 갱신도 그만큼 늦어집니다.

### 리스트뷰 팝업이 열려 있어도 시계가 움직이는 이유

F4를 처리하는 도중 [WgtListPopup::askModal()](../../../appdemo2/src/view/wgtlistpopup.cpp)이 [EtDialog::exec()](../../../libextk/etdialog.cpp)를 거쳐 `ExModalBlock()`을 호출합니다.
바깥쪽 키 처리 함수는 리스트뷰 팝업의 응답을 기다리고, 안쪽 루프가 **같은 watch**에서 위 네 단계를 실행합니다.
첫 Esc는 `ExModalUnblock()`으로 안쪽 루프의 제어 객체만 종료합니다. 팝업이 닫히면 바깥쪽 키 처리가 이어집니다.
[메시지 필터와 모달 팝업](appdemo2-08.md)에서 중첩된 사용자 편집기도 확인하면 됩니다.

## 4. 장치 입력이 윈도우에 도착하는 경로

![X11 이벤트와 evdev 터치, 합성 입력이 libex2 메시지 큐를 거쳐 윈도우 프로시저로 연결되는 과정](img/appdemo2-03-03-input-routing.svg)

X11에서 F4를 누르거나 표준 입력으로 `key f4` 명령을 보내보면 됩니다. 두 경우 모두 윈도우 필터가 `WM_KEYDOWN`과 `VK_F4`를 확인합니다.

### 입력에 따라 어떤 메시지가 만들어질까요?

| 입력 | 변환 | 윈도우에서 확인할 값 |
| --- | --- | --- |
| [X11 키보드](../../../appdemo2/src/watch.cpp) | 지원하는 키 심벌은 `WM_KEYDOWN`과 `WM_KEYUP`으로 보냅니다. [XIM 입력기](../../../libextk/ettextinput.cpp)가 반환한 UTF-8 확정 문자열은 유니코드 문자마다 `WM_CHAR`로 보냅니다. | `wParam`에 가상 키 또는 문자 코드가 들어갑니다. 키 메시지는 Shift 여부를 `lParam`에 담습니다. |
| [X11 포인터](../../../appdemo2/src/watch.cpp) | 왼쪽 버튼의 누름·뗌을 보존하고 연속된 이동은 최신 좌표로 합칩니다. | `pt`는 윈도우 좌표입니다. 휠은 `WM_APP_LIST_WHEEL`의 `lParam`에 위로 −3행, 아래로 +3행을 담습니다. |
| [Windows 키보드와 휠](../../../appdemo2/src/view/wndmain.cpp) | 녹화 전에 Shift 상태와 휠 좌표를 변환합니다. IME가 전달한 조합과 확정 문자열은 [이름 입력란](../../../appdemo2/src/view/wgtuseredit.cpp)에 보냅니다. | 키 메시지의 `lParam`은 Shift 상태를, `WM_APP_LIST_WHEEL`의 `lParam`은 이동할 행 수를 담습니다. |
| fb0 터치 | `SYN_REPORT`에서 축과 접촉 상태를 비교해 누름·이동·뗌으로 변환합니다. | [TouchCalib()](../../../appdemo2/src/message.cpp)가 축 교환과 반전을 적용한 물리 좌표를 화면 회전에 맞춰 논리 좌표로 역변환합니다. |
| [합성 입력](../../../appdemo2/src/appdemo2.cpp) | `click`은 누름과 뗌을, `drag`는 그 사이에 이동 8개를 추가해 보냅니다. | [EmitPtrEvent()](../../../appdemo2/src/message.cpp)에 윈도우 좌표를 직접 넘깁니다. 합성 드래그는 이동 제한을 끕니다. |

### 큐에 넣을 때와 꺼낼 때

[X11 포인터 처리기](../../../appdemo2/src/watch.cpp)는 같은 윈도우의 연속된 `MotionNotify`를 **X11 이벤트를 읽는 단계에서** 마지막 좌표로 합칩니다. 윈도우 좌표를 담은 메시지는 `ExPostMessage(em)`으로 보내므로 GUI 큐에서 다시 합치지 않습니다.
[터치와 합성 포인터 처리기](../../../appdemo2/src/message.cpp)는 `ExPostMessage(em, throttle)`로 전송합니다.
터치와 합성 드래그에는 `false`를 넘겨 연속된 이동을 합치지 않습니다. `click`은 [기본값](../../../appdemo2/src/message.h)인 `true`를 쓰지만 누름과 뗌만 보내므로 합칠 이동이 없습니다.

[메시지 큐](../../../libex2/exmessage.cpp)는 메시지를 복사하고 GUI Watch를 깨웁니다.
[ExPostMessage()](../../refdoc/ko/api/Global.md#expostmessage)의 반환값은 게시 성공 여부입니다. 윈도우 콜백의 실행 결과는 나중에 결정됩니다.
[ExWatch::dispatch()](../../../libex2/exwatch.cpp)가 메시지를 꺼내는 방식은 플랫폼마다 다릅니다.

- Linux에서는 [ExPeekMessage(&msg)](../../refdoc/ko/api/Global.md#expeekmessage)가 내부 큐에서 다음 메시지를 꺼내 `msg`에 복사합니다.
- Windows에서는 `exMsgList.getMessage(&msg)`로 내부 큐를 먼저 읽어 `pt`와 취소 플래그를 보존합니다. 내부 큐가 비어 있으면 `PeekMessageW()`로 운영체제 큐를 확인합니다. `WM_QUIT` 이외의 네이티브 메시지에는 `TranslateMessage()`와 `DispatchMessageW()`를 호출합니다.

일반 내부 메시지는 [DefWndProc()](../../../libex2/exwproc.cpp)가 처리합니다. `hwnd`가 `None`이면 등록된 메인 윈도우를 사용합니다.

윈도우를 찾은 뒤에는 [윈도우 필터 → 기본 처리 → 윈도우 핸들러](../../../libex2/exwproc.cpp) 순서로 진행합니다.
필터가 `Ex_Break`를 반환하면 그 메시지의 다음 처리는 생략됩니다.
예를 들어 F4는 `WndMain::onFilter()`가 직접 처리합니다. `list` 명령은 `WM_APP_SHOW`를 발행하고
[WndMain::onHandler()](../../../appdemo2/src/view/wndmain.cpp)가 받아 같은 `openPopup()`에 도착합니다.

## 5. 종료 요청과 자원 정리

| 동작 | 처리 방식 | 종료 범위 |
| --- | --- | --- |
| 리스트뷰 데모에서 Esc | [EtDialog](../../../libextk/etdialog.cpp)가 현재 모달 루프를 종료하고 이전 포커스를 복원합니다. | 현재 리스트뷰 팝업 |
| 일반 화면에서 Esc 또는 `quit` | [ExQuitMainLoop()](../../../libex2/exapp.cpp)가 `WM_QUIT`를 발행합니다. | `WM_QUIT` 처리 시 GUI Watch 전체 |
| `halt` | [setHalt()](../../../libex2/exwatch.cpp)가 중단 플래그를 설정하고 watch를 깨웁니다. | GUI Watch 전체 |

[앱의 정리 코드](../../../appdemo2/src/appdemo2.cpp)는 다음 순서를 지킵니다.

1. [InputRecording::finish()](../../../appdemo2/src/inputrecording.cpp)에서 녹화 스트림을 닫고 재생 타이머를 해제합니다.
2. 출력 장치와 watch가 유효한 동안 `window->destroy()`와 `ExApp::collect()`를 호출하고 윈도우 객체를 해제합니다. 이때 [로봇 페이지](../../../appdemo2/src/view/wgtpages.cpp)의 작업 스레드도 종료합니다.
3. `gWatchApp.leave()` 후 `gLcdOut.fini()`, `gWatchApp.cleanup()`, `finiRes()`를 호출합니다. fb0에서는 Cairo 표면을 먼저 해제한 뒤 프레임버퍼 매핑을 해제합니다.
4. 성공적으로 끝났으면 `saveEnv()`로 변경된 항목을 최신 INI에 합칩니다. [ExApp::fini()](../../../libex2/exapp.cpp)가 프로세스 정리를 마칩니다.

## 6. 실습으로 메시지 경로 비교하기

앞에서 빌드한 X11 실행 파일에 다음 명령을 한 번에 보내주세요. 명령이 빠르게 처리되므로 팝업은 잠깐만 보일 수 있습니다.
터미널의 `enum` 출력으로 각 단계에서 리스트뷰 팝업이 표시되는지 확인합니다.

```sh
printf '%s\n' 'key f4' 'enum' 'key esc' 'enum' 'list' 'enum' 'key esc' 'quit' |
    ../out/dbg/appdemo2_x11_x64_a.bin
```

`WgtListPopup` 행의 표시는 첫 번째 `enum`에서 `[*]`, 두 번째에서 `[ ]`, 세 번째에서 다시 `[*]`입니다.
키 입력과 명령이 서로 다른 경로로 들어와 같은 리스트뷰 팝업을 열었다는 것을 확인할 수 있습니다.
[enum 출력 코드](../../../appdemo2/src/appdemo2.cpp)는 각 위젯 자체의 표시 플래그를 출력하므로 자식만 보고 상위 팝업의 상태를 판단하지 말아주세요.

| 증상 | 먼저 확인할 곳 |
| --- | --- |
| X11 윈도우가 뜨지 않습니다. | [X11 연결](../../../libex2/exapp.cpp)에서 `DISPLAY`, 화면 깊이 24 또는 32, TrueColor 지원 여부를 확인해주세요. |
| fb0에서 화면만 보입니다. | [장치 경로](../../../appdemo2/src/watch.cpp)가 실제 터치 장치와 맞는지, [축 조회](../../../appdemo2/src/watch.cpp)가 성공하는지 확인해주세요. |
| X11 윈도우 크기 변경이나 다시 그리기가 예상과 다릅니다. | [ConfigureNotify·Expose 변환](../../../appdemo2/src/watch.cpp)과 [그리기와 부분 갱신](appdemo2-06.md)을 따라가주세요. |
| 휠 방향이나 터치 취소 동작이 궁금합니다. | [특수 이벤트 처리기](appdemo2-10.md)에서 휠 좌표 판정과 [터치 취소 메시지](../../../appdemo2/src/message.cpp)를 확인해주세요. |

## 마치며

한 이벤트 루프가 입력, 타이머, 그리기를 차례로 처리하므로 GUI 상태를 다루는 코드가 한 스레드에 모이고 실행 순서도 예측하기 쉽습니다.
입력이 예상대로 동작하지 않을 때도 메시지 큐, 윈도우 필터, 위젯 순으로 확인하면 원인을 빨리 좁힐 수 있습니다.
다음 글에서는 입력을 받는 위젯 트리와 레이아웃을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · libex2 API 사용 패턴](appdemo2-02.md) · [목차](appdemo2-02.md#목차) · [다음 · 위젯 트리와 레이아웃](appdemo2-04.md)
