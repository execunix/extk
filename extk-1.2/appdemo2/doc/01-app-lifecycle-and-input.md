# 프로그램 시작과 입력 메시지

appdemo2는 메인 스레드의 `WatchApp` 하나로 장치 입력, 메시지 배달, 타이머, 화면 출력을 처리한다. Linux X11 빌드는 X 서버 연결을 감시하고, Linux fb0 빌드는 evdev 터치를 입력으로 사용할 수 있다. Windows는 운영체제의 창 메시지를 받는다. 각 플랫폼의 입력은 `ExMsg`로 창 필터와 위젯에 전달된다.
[Linux WatchApp 초기화](../src/watch.cpp#L722) · [Windows WatchApp 초기화](../src/watch.cpp#L875) · [GUI watch 선언](../src/watch.h#L20)

## 1. 초기화 순서와 자원 수명

```mermaid
flowchart TD
    Entry["프로그램 진입점에서 ExApp::init 호출"] --> Resources["환경과 리소스 읽기"]
    Resources --> Watch["WatchApp::startup으로 장치와 입력 감시 준비"]
    Watch --> Lock["gWatchApp.enter로 GUI watch 진입"]
    Lock --> Output["LcdOut::init으로 출력 표면 준비"]
    Output --> Window["WndMain::start로 창과 위젯 트리 생성"]
    Window --> MainWindow["ExApp::mainWnd 등록"]
    MainWindow --> Inputs["해당하는 경우 X11 이벤트 연결 및 Linux 녹화·재생 시작"]
    Inputs --> Loop["첫 flush 후 ExMainLoop 실행"]
    Loop --> Cleanup["입력 기록이 있으면 닫고 창, 출력, watch, 리소스 차례로 정리"]
```

- Linux의 `main()`과 Windows의 `WinMain()`은 각각 `ExApp::init()`을 통해 메인 스레드의 GUI watch를 연결한다. `WatchApp::startup()`은 `ExWatch::init(16UL, 0UL)`로 I/O 감시를 준비한다. 두 번째 인자 0은 별도 watch 스레드를 만들지 않는 설정이다. [플랫폼별 앱 초기화](../src/appdemo2.cpp#L683) · [Linux ExWatch::init](../../libex2/exwatch.cpp#L330) · [Windows ExWatch::init](../../libex2/exwatch_w32.cpp#L242)
- 앱은 환경과 리소스를 읽고 watch에 진입한 뒤 출력 경로를 준비한다. `run_window()`는 `ExFlushFunc`로 출력 콜백을 연결한 상태에서 창을 생성한다. Linux X11에서는 `ExApp::mainWnd`를 등록한 뒤 `ioAdd()`로 X11 연결 파일 디스크립터를 감시한다. 창 생성 중 Xlib에 쌓인 이벤트도 등록 직후 처리한다. [앱 초기화](../src/appdemo2.cpp#L536) · [창 시작](../src/appdemo2.cpp#L465) · [X11 감시 등록](../src/watch.cpp#L383)
- `ExQuitMainLoop()`는 Linux에서 `WM_QUIT`를 발행하고 Windows에서는 `PostQuitMessage()`를 호출한다. 디스패처가 `WM_QUIT`를 받으면 watch 루프를 종료한다. Linux에서는 진행 중인 녹화·재생을 정리한다. 두 플랫폼 모두 출력과 watch가 살아 있는 동안 위젯 트리를 `destroy()`하고 `ExApp::collect()`를 호출한 뒤 출력, watch, 리소스를 해제한다. 정상 종료 때 저장할 변경이 있으면 해당 항목을 최신 INI에 합친다. [종료 요청](../../libex2/exapp.cpp#L113) · [WM_QUIT 처리](../../libex2/exwatch.cpp#L438) · [자원 정리](../src/appdemo2.cpp#L563)

## 2. GUI 이벤트 루프

```mermaid
flowchart LR
    Dispatch["큐에 쌓인 메시지 배달"] --> Timers["만료된 ExTimer 콜백 실행"]
    Timers --> Flush["mainWnd의 flush와 ExApp::collect"]
    Flush --> Wait["다음 타이머 시한까지 I/O 대기"]
    Wait --> Ready["I/O가 준비되면 등록된 콜백 실행"]
    Ready --> Dispatch
```

`ExMainLoop()`는 `ExWatch::guiloop()`에서 위 순서를 반복한다. Linux에서는 파일 디스크립터의 입력 콜백이 `ExMsg`를 큐에 넣고, 다음 배달 단계에 `DefWndProc()`가 처리한다. Windows에서는 창 메시지와 I/O 핸들을 함께 기다리며, 큐에서 꺼낸 메시지를 `TranslateMessage()`와 `DispatchMessage()`로 창에 보낸다. 모달 팝업도 같은 watch에서 중첩 루프를 돌기 때문에 대화상자를 열어 둔 상태에서도 타이머, 출력, 명령 입력이 진행된다.
[ExMainLoop](../../libex2/exapp.cpp#L97) · [메시지 배달](../../libex2/exwatch.cpp#L423) · [루프 구현](../../libex2/exwatch.cpp#L458) · [Windows 대기](../../libex2/exwatch_w32.cpp#L170) · [필터와 모달](06-filters-and-modals.md)

## 3. 장치 입력을 ExMsg로 변환

Linux 입력과 합성 명령의 전달 순서는 다음과 같다.

```mermaid
flowchart TD
    X11["X11 키·버튼·이동·휠"] --> XBridge["on_x11에서 창 좌표와 키 코드 변환"]
    Touch["evdev 축·접촉 상태"] --> TouchBridge["SYN_REPORT에서 상태 비교와 좌표 보정"]
    Command["FIFO 또는 표준 입력의 key, click, drag"] --> Synthetic["이미 창 좌표인 합성 입력 구성"]
    XBridge --> Queue["ExMsg 큐에 복사하고 GUI watch 깨우기"]
    TouchBridge --> Queue
    Synthetic --> Queue
    Queue --> Proc["DefWndProc에서 대상 창 찾기"]
    Proc --> Route["윈도우 필터, 기본 처리, 핸들러"]
```

| 입력 경로 | 앱에서 하는 일 | 코드 |
| --- | --- | --- |
| X11 키보드 | 지원하는 X11 키 심벌을 libex2의 가상 키로 변환하고 `WM_KEYDOWN`과 `WM_KEYUP`을 보낸다. 출력 가능한 ASCII 문자는 `WM_CHAR`로 전달한다. | [X11 키 처리](../src/watch.cpp#L254) |
| X11 포인터 | 왼쪽 버튼은 누름·뗌 메시지로 보낸다. 연속 이동은 누름·뗌 순서를 보존하며 최신 좌표로 합친다. 휠은 방향에 따라 ±3행을 담은 `WM_APP_LIST_WHEEL`로 전달한다. | [X11 포인터 처리](../src/watch.cpp#L272) |
| fb0 터치 | `SYN_REPORT` 단위로 접촉 상태와 좌표를 비교해 누름·이동·뗌을 만든다. `TouchCalib()`가 패널 축의 범위를 화면 픽셀로 바꾸고 회전과 반전을 적용한다. 읽기 중단이나 `SYN_DROPPED`로 접촉이 끊기면 취소 플래그와 화면 밖 좌표를 가진 뗌 메시지로 진행 중인 입력을 정리한다. | [evdev 읽기](../src/watch.cpp#L446) · [좌표 보정](../src/message.cpp#L137) · [취소 메시지](../src/message.cpp#L227) |
| Windows 창 메시지 | 네이티브 키·포인터 메시지가 창 프로시저를 거친다. 앱 전용 휠 필터는 `WM_MOUSEWHEEL`의 화면 좌표를 창의 클라이언트 좌표로 바꾼 뒤 목록에 전달한다. | [창 프로시저](../../libex2/exwproc.cpp#L433) · [Windows 휠 필터](../src/view/wndmain.cpp#L266) · [특수 이벤트 처리기](08-custom-event-handler.md) |
| 합성 입력 | `EmitPtrEvent()`에는 창 좌표를 넘긴다. 명령으로 보내는 드래그는 한 번에 전송한 이동 샘플이 유지되도록 이동 제한을 끈다. | [합성 입력 명령](../src/appdemo2.cpp#L294) · [EmitPtrEvent](../src/message.cpp#L213) |

`EmitPtrEvent()`와 `EmitTouchEvent()`는 발행할 포인터 메시지에 `pt`, `lParam`, `time`을 채운다. `ExEmitMessage(&msg)`는 메시지 구조체를 내부 큐에 복사하고 watch를 깨운다. 큐가 가득 차면 반환값이 `nullptr`다. GUI 쪽에서 메시지의 `hwnd`가 `None`이면 `ExApp::mainWnd`의 핸들을 사용한다. 이 규칙을 통해 fb0 터치와 합성 포인터 입력도 같은 창에 도착한다.
[포인터 메시지 구성](../src/message.cpp#L170) · [큐 복사](../../libex2/exmessage.cpp#L56) · [watch 깨우기](../../libex2/exmessage.cpp#L115) · [Linux 창 선택](../../libex2/exwproc.cpp#L397) · [Windows 창 선택](../../libex2/exmessage.cpp#L152)

X11의 `Expose`와 `ConfigureNotify`는 각각 `WM_PAINT`와 `WM_SIZE`로 전달한다. 크기와 백버퍼 처리 흐름은 [그리기와 부분 갱신](04-rendering-damage.md)에서 따라갈 수 있다. [X11 창 이벤트 변환](../src/watch.cpp#L298)

[유형별 문서 목록](README.md) · [다음 문서 · 위젯 트리와 레이아웃](02-widget-tree-layout.md)
