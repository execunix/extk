# 프로그램 시작과 입력 메시지

appdemo2는 메인 스레드의 `WatchApp` 하나로 장치 입력, 메시지 배달, 타이머, 화면 출력을 처리한다. X11 빌드는 X 서버의 연결을 감시하고, fb0 빌드는 프레임버퍼를 열어 evdev 터치를 입력으로 사용할 수 있다. 두 경로에서 들어온 포인터 입력은 같은 윈도우 메시지 형식으로 전달된다.
[WatchApp 초기화](../src/watch.cpp#L720) · [GUI watch 선언](../src/watch.h#L21)

## 1. 초기화 순서와 자원 수명

```mermaid
flowchart TD
    Entry["main에서 ExApp::init 호출"] --> Resources["환경과 리소스 읽기"]
    Resources --> Watch["WatchApp::startup으로 장치와 입력 감시 준비"]
    Watch --> Lock["gWatchApp.enter로 GUI watch 진입"]
    Lock --> Output["LcdOut::init으로 출력 표면 준비"]
    Output --> Window["WndMain::start로 창과 위젯 트리 생성"]
    Window --> MainWindow["ExApp::mainWnd 등록"]
    MainWindow --> Inputs["X11 이벤트 연결 및 녹화 또는 재생 준비"]
    Inputs --> Loop["첫 flush 후 ExMainLoop 실행"]
    Loop --> Cleanup["입력 기록, 창, 출력, watch, 리소스 차례로 정리"]
```

- `ExApp::init(&gWatchApp, argc, argv)`는 `ExInitProcess()`를 호출해 메인 스레드의 GUI watch를 연결한다. `WatchApp::startup()`은 `ExWatch::init(16UL, 0UL)`로 I/O 감시를 준비한다. 두 번째 인자 0은 별도 watch 스레드를 만들지 않는 설정이다. [앱 진입점](../src/appdemo2.cpp#L568) · [메인 watch 연결](../../libex2/exthread.cpp#L337) · [ExWatch::init](../../libex2/exwatch.cpp#L330)
- 앱은 환경과 리소스를 읽고 watch에 진입한 뒤 출력 표면을 초기화한다. `run_window()`는 `ExFlushFunc`로 출력 콜백을 연결한 상태에서 창을 생성한다. X11 연결 파일 디스크립터는 `ExApp::mainWnd`를 등록한 뒤 `ioAdd()`로 감시한다. 창 생성 중 Xlib에 쌓인 이벤트도 등록 직후 처리한다. [앱 초기화](../src/appdemo2.cpp#L460) · [윈도우 시작](../src/appdemo2.cpp#L379) · [X11 감시 등록](../src/watch.cpp#L259)
- 정상 종료를 요청하는 `ExQuitMainLoop()`는 Linux에서 `WM_QUIT`를 보낸다. 디스패처가 이 메시지를 받으면 watch 루프를 종료한다. 앱은 녹화·재생을 정리하고, 출력과 watch가 살아 있는 동안 위젯 트리를 `destroy()`하고 `ExApp::collect()`를 호출한다. 그 뒤 출력, watch, 리소스를 해제한다. 정상 종료 때 저장할 변경이 있으면 해당 항목을 최신 INI에 합친다. [종료 요청](../../libex2/exapp.cpp#L112) · [WM_QUIT 처리](../../libex2/exwatch.cpp#L423) · [자원 정리](../src/appdemo2.cpp#L489)

## 2. GUI 이벤트 루프

```mermaid
flowchart LR
    Dispatch["큐에 쌓인 ExMsg 배달"] --> Timers["만료된 ExTimer 콜백 실행"]
    Timers --> Flush["mainWnd의 flush와 ExApp::collect"]
    Flush --> Wait["다음 타이머 시한까지 I/O 대기"]
    Wait --> Ready["준비된 파일 디스크립터의 콜백 실행"]
    Ready --> Dispatch
```

`ExMainLoop()`는 `ExWatch::guiloop()`에서 위 순서를 반복한다. Linux의 메시지 배달은 `DefWndProc()`를 통과한다. 물리 입력을 읽는 콜백에서 메시지를 큐에 넣으면 다음 배달 단계에서 윈도우가 처리한다. 모달 팝업도 같은 watch에서 중첩 루프를 돌기 때문에 대화상자를 열어 둔 상태에서도 타이머, 출력, 명령 입력이 진행된다.
[ExMainLoop](../../libex2/exapp.cpp#L97) · [루프 구현](../../libex2/exwatch.cpp#L458) · [필터와 모달](06-filters-and-modals.md)

## 3. 장치 입력을 ExMsg로 변환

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
| X11 키보드 | 지원하는 X11 키 심벌을 libex2의 가상 키로 변환하고 `WM_KEYDOWN`과 `WM_KEYUP`을 보낸다. 출력 가능한 ASCII 문자는 `WM_CHAR`로 전달한다. | [X11 키 처리](../src/watch.cpp#L130) |
| X11 포인터 | 왼쪽 버튼은 누름·뗌 메시지로 보낸다. 연속 이동은 누름·뗌 순서를 보존하며 최신 좌표로 합친다. 휠은 방향에 따라 ±3행을 담은 `WM_APP_LIST_WHEEL`로 전달한다. | [X11 포인터 처리](../src/watch.cpp#L148) |
| fb0 터치 | `SYN_REPORT` 단위로 접촉 상태와 좌표를 비교해 누름·이동·뗌을 만든다. `TouchCalib()`가 패널 축의 범위를 화면 픽셀로 바꾸고 회전과 반전을 적용한다. 읽기 중단이나 `SYN_DROPPED`로 접촉이 끊기면 취소 플래그와 화면 밖 좌표를 가진 뗌 메시지로 진행 중인 입력을 정리한다. | [evdev 읽기](../src/watch.cpp#L322) · [좌표 보정](../src/message.cpp#L44) · [취소 메시지](../src/message.cpp#L134) |
| 합성 입력 | `EmitPtrEvent()`에는 창 좌표를 넘긴다. 명령으로 보내는 드래그는 한 번에 전송한 이동 샘플이 유지되도록 이동 제한을 끈다. | [합성 입력 명령](../src/appdemo2.cpp#L214) · [EmitPtrEvent](../src/message.cpp#L120) |

포인터 메시지에는 보내기 전에 `pt`, `lParam`, `time`을 채운다. `ExEmitMessage(&msg)`는 메시지 구조체를 내부 큐에 복사하고 watch를 깨운다. 큐가 가득 차면 반환값이 `nullptr`다. GUI 쪽에서 메시지의 `hwnd`가 `None`이면 `ExApp::mainWnd`의 핸들을 사용한다. 이 규칙을 통해 fb0 터치와 합성 포인터 입력도 같은 창에 도착한다.
[포인터 메시지 구성](../src/message.cpp#L77) · [큐 복사](../../libex2/exmessage.cpp#L56) · [watch 깨우기](../../libex2/exmessage.cpp#L115) · [창 선택](../../libex2/exwproc.cpp#L397)

X11의 `Expose`와 `ConfigureNotify`는 각각 `WM_PAINT`와 `WM_SIZE`로 전달한다. 크기와 백버퍼 처리 흐름은 [렌더링과 부분 갱신](04-rendering-damage.md)에서 따라갈 수 있다. [X11 창 이벤트 변환](../src/watch.cpp#L174)

[유형별 문서 목록](README.md) · [다음 문서 · 위젯 트리와 레이아웃](02-widget-tree-layout.md)
