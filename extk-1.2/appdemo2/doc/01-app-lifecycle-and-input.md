# 프로그램 시작과 입력 메시지

앱을 열고 **F4**를 누르면 리스트뷰 데모가 열립니다. 팝업이 열린 동안에도 제목 표시줄의 시계는 계속 움직입니다.
**Esc**를 한 번 누르면 리스트뷰 팝업만 닫히고, 한 번 더 누르면 앱이 종료됩니다.
이 세 가지 동작을 따라가며 메인 스레드의 `WatchApp`이 입력과 타이머, 그리기를 어떤 순서로 처리하는지 살펴보겠습니다.

## 1. 첫 화면에서 입력 경로 확인하기

### Linux X11에서 실행하기

X 서버에 연결할 수 있는 Linux x86-64 터미널에서 `extk-1.2/appdemo2`로 이동한 뒤 실행하세요.
`CONF_X11=y`를 지정하면 같은 출력 방식을 사용하는 `libex2`도 함께 빌드합니다.

```sh
make CONF_X11=y -j"$(nproc)"
../out/appdemo2_x11_x64.bin
```

| 순서 | 조작 | 예상 결과 | 확인할 함수 |
| --- | --- | --- | --- |
| 1 | 처음 실행합니다. | 위젯 페이지가 보이고 첫 메뉴가 포커스를 받습니다. | [WndMain::start](../src/view/wndmain.cpp#L621) |
| 2 | F4를 누릅니다. | 리스트뷰 팝업이 열리고 확인 버튼에 포커스가 갑니다. | [WndMain::onFilter](../src/view/wndmain.cpp#L384) |
| 3 | 2초 동안 기다립니다. | 팝업이 열린 상태에서 시계가 갱신됩니다. | [WndMain::onClock](../src/view/wndmain.cpp#L205) |
| 4 | Esc를 한 번 누릅니다. | 팝업이 닫히고 이전 포커스가 복원됩니다. | [WgtListPopup::askModal](../src/view/wgtlistpopup.cpp#L293) |
| 5 | 메인 화면에서 Esc를 누릅니다. | 앱이 종료되고 터미널로 돌아옵니다. | [종료 요청](../src/view/wndmain.cpp#L386) |

### 다른 환경에서 따라가기

Windows에서는 [Visual Studio 빌드 안내](../README.md#windows-빌드)에 따라 `appdemo2`를 시작한 뒤 같은 키를 누르세요.
Linux fb0 빌드는 터치와 명령 입력을 사용합니다. 키보드가 없는 장치에서는
[명령과 입력 자동화](07-command-automation.md)의 방법으로 `key f4`와 `key esc`를 보내면 됩니다.

## 2. 메인 스레드에서 창을 준비하는 순서

![ExApp 초기화부터 플랫폼별 출력 준비, 창 생성, 첫 화면 표시와 종료 후 자원 정리까지의 순서](img/01-01-lifecycle.svg)

`WatchApp`은 [ExWatch를 상속한 클래스](../src/watch.h#L20)입니다. 이 예제에서는 메인 스레드 하나가
GUI 작업을 맡습니다. Linux의 `main()`과 Windows의 `WinMain()`은 모두 `ExApp::init()`에
`&gWatchApp`을 넘깁니다. [ExInitProcess()](../../libex2/exthread.cpp#L337)가
`exWatchMain`, `exWatchDisp`, `exWatchLast`에 이 객체를 지정합니다. 따라서 이 앱에서
`ExMainLoop()`가 사용하는 watch와 `ExTimer::init(nullptr, …)`가 선택하는 watch가 같습니다.

[플랫폼별 진입점](../src/appdemo2.cpp#L683) · [Linux 초기화](../src/watch.cpp#L722) · [Windows 초기화](../src/watch.cpp#L875)

### 각 단계에서 어떤 자원을 준비할까요?

| 단계 | 호출 | 준비되는 상태 |
| --- | --- | --- |
| 1 | `initEnv()` → `initRes()` | 설정을 읽고 폰트, 이미지, 스킨과 문구를 준비합니다. |
| 2 | `gWatchApp.startup()` | `ExWatch::init(16UL, 0UL)`로 I/O 감시를 준비하고 플랫폼별 장치와 명령 입력을 연결합니다. |
| 3 | `gWatchApp.enter()` → `add_cmdline_callbacks()` | GUI watch의 뮤텍스를 잠그고 명령을 해석할 콜백을 등록합니다. |
| 4 | `gLcdOut.init()` → `beginEnvSession()` | 출력 경로를 준비하고 이후 설정 변경을 비교할 기준값을 저장합니다. |
| 5 | `run_window()` → `window.start()` | 출력 콜백과 필터를 연결하고 메인 창, 위젯 캔버스, 위젯 트리를 만듭니다. |
| 6 | `ExApp::mainWnd = &window` | 이후 메시지를 받을 메인 창이 정해집니다. X11 연결 감시와 Linux 입력 녹화·재생을 이때 시작합니다. |
| 7 | `window.flush()` → `ExMainLoop()` | 첫 프레임을 그린 뒤 메시지와 타이머를 처리합니다. |

`ExWatch::init()`의 두 번째 인자는 새로 생성할 스레드의 스택 크기입니다. 여기서는 `0UL`을 넘겨 현재 스레드에서 실행합니다.
`enter()`와 `leave()`는 이 watch의 잠금을 제어합니다. I/O를 기다리는 동안에는 잠금을 풀고, 대기가 끝나면 다시 잠급니다.

[앱 초기화](../src/appdemo2.cpp#L536) · [Linux ExWatch::init](../../libex2/exwatch.cpp#L330) · [Windows ExWatch::init](../../libex2/exwatch_w32.cpp#L242) · [잠금과 깨우기](../../libex2/exwatch.h#L189)

### 위젯 캔버스와 출력 장치 구별하기

세 환경 모두 [WndMain::start()](../src/view/wndmain.cpp#L629)에서 위젯을 그릴 `ExCanvas`를 만듭니다.
그 캔버스의 픽셀을 화면에 내보내는 방식은 환경마다 다릅니다.

| 환경 | `startup()`의 작업 | `LcdOut`과 화면 출력 |
| --- | --- | --- |
| Linux X11 | X 서버에 연결하고 창의 최소 크기를 640×360으로 맞춥니다. | [XImage와 픽셀을 공유하는 Cairo 표면](../src/lcdout.cpp#L89)을 만들고 `XPutImage()`로 전송합니다. |
| Linux fb0 | [프레임버퍼](../src/watch.cpp#L610)를 메모리에 매핑합니다. 터치 장치를 열 수 없으면 명령 입력으로 계속 진행합니다. | [장치의 행 바이트 수](../src/lcdout.cpp#L271)를 사용해 매핑된 메모리 위에 Cairo 표면을 만듭니다. |
| Windows | GUI watch, 명명 파이프와 리디렉션된 표준 입력을 준비합니다. | [LcdOut::init()](../src/lcdout.cpp#L511)은 별도 표면을 할당하지 않습니다. [ExWindow::onExFlush()](../../libex2/exwindow.cpp#L367)가 캔버스를 GDI로 보냅니다. |

### X11 연결을 나중에 등록하는 이유

[run_window()](../src/appdemo2.cpp#L465)에서 `window.start()`를 호출하기 전에 `flushFunc`를 설정하고
X11 창 구성 필터와 크기 변경 필터를 등록합니다. 다음은 창 생성 직후의 코드입니다.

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

[WatchApp::on_x11()](../src/watch.cpp#L240)은 시작하자마자 `ExApp::mainWnd->getHwnd()`로 대상 창을 찾습니다.
따라서 [startX11Events()](../src/watch.cpp#L383)를 호출할 때는 창 핸들과 `mainWnd`가 모두 준비되어 있어야 합니다.
이 함수는 `ioAdd()`로 X11 연결을 등록한 직후 `on_x11(nullptr)`를 한 번 호출해 창을 만드는 동안
Xlib에 쌓인 이벤트까지 처리합니다.

## 3. GUI 이벤트 루프 한 바퀴 따라가기

![메시지 배달, 만료 타이머 실행, 화면 갱신과 지연 정리, 입출력 대기를 반복하는 GUI 루프](img/01-02-event-loop.svg)

[ExMainLoop()](../../libex2/exapp.cpp#L97)는 `exWatchDisp->guiloop()`을 호출합니다.
[guiloop()](../../libex2/exwatch.cpp#L416)은 `ExModalCtrl` 한 개를 만들고
[modalBlock()](../../libex2/exwatch.cpp#L458)에 넘깁니다. 반복문은 이 함수 안에 있습니다.

| 순서 | 실행 지점 | F4를 누른 예에서 일어나는 일 |
| --- | --- | --- |
| 1 | [dispatch(ctrl)](../../libex2/exwatch.cpp#L423) | 큐에 도착한 키 메시지를 꺼냅니다. 창 필터가 F4를 받아 리스트뷰 데모를 엽니다. |
| 2 | `timerset.invoke(tickCount)` | 실행 시각이 된 타이머를 호출합니다. 시계 타이머는 표시할 문자열과 다시 그릴 영역을 갱신합니다. |
| 3 | `mainWnd->flush()` → `ExApp::collect()` | 메인 창이 있으면 그리기를 반영하고 [정리를 미룬 창과 위젯](../../libex2/exapp.cpp#L161)을 처리합니다. |
| 4 | `iomuxmap.invoke(waittick)` | 다음 타이머 시한이나 입력을 기다립니다. 준비된 I/O 콜백이 발행한 메시지는 다음 배달 단계로 넘어갑니다. |

Linux에서는 [파일 디스크립터 대기](../../libex2/exwatch.cpp#L227)를 사용합니다.
Windows에서는 [MsgWaitForMultipleObjectsEx()](../../libex2/exwatch_w32.cpp#L170)로 창 메시지와 I/O 핸들을 함께 기다립니다.
한 콜백에서 오래 걸리는 작업을 수행하면 뒤에 있는 타이머와 화면 갱신도 그만큼 늦어집니다.

### 리스트뷰 팝업이 열려 있어도 시계가 움직이는 이유

F4를 처리하는 도중 `WgtListPopup::askModal()`이 `ExModalBlock(&ctrl)`을 호출합니다.
바깥쪽 키 처리 함수는 리스트뷰 팝업의 응답을 기다리고, 안쪽 루프가 **같은 watch**에서 위 네 단계를 실행합니다.
첫 Esc는 `ExModalUnblock()`으로 안쪽 루프의 제어 객체만 종료합니다. 팝업이 닫히면 바깥쪽 키 처리가 이어집니다.
[메시지 필터와 모달 팝업](06-filters-and-modals.md)에서 중첩된 사용자 편집창의 경우도 확인해 보세요.

## 4. 장치 입력이 창에 도착하는 경로

![Linux 장치 입력과 합성 포인터의 libex2 큐, Windows 네이티브 메시지 큐가 창 프로시저로 연결되는 경로](img/01-03-input-routing.svg)

같은 F4를 눌러도 Linux X11에서는 앱이 키 심벌을 가상 키로 바꿔 내부 큐에 넣고,
Windows에서는 운영체제가 창 메시지를 전달합니다. 두 경우 모두 창 필터는 `WM_KEYDOWN`과 `VK_F4`를 확인합니다.

### 입력에 따라 어떤 메시지가 만들어질까요?

| 입력 | 변환 | 창에서 확인할 값 |
| --- | --- | --- |
| [X11 키보드](../src/watch.cpp#L254) | 지원하는 키 심벌은 `WM_KEYDOWN`과 `WM_KEYUP`으로 보냅니다. Ctrl·Alt 없이 입력한 출력 가능 단일 ASCII 문자는 `WM_CHAR`로도 보냅니다. | `wParam`에 가상 키 또는 문자 코드가 들어갑니다. 키 메시지는 Shift 여부를 `lParam`에 담습니다. |
| [X11 포인터](../src/watch.cpp#L272) | 왼쪽 버튼의 누름·뗌을 보존하고 연속된 이동은 최신 좌표로 합칩니다. | `pt`는 창 좌표입니다. 휠은 `WM_APP_LIST_WHEEL`의 `lParam`에 위로 −3행, 아래로 +3행을 담습니다. |
| [fb0 터치](../src/watch.cpp#L446) | `SYN_REPORT`에서 축과 접촉 상태를 비교해 누름·이동·뗌으로 변환합니다. | [TouchCalib()](../src/message.cpp#L137)가 패널 축을 화면 픽셀로 환산하고 축 교환과 반전을 적용합니다. |
| [Windows 창 메시지](../../libex2/exwproc.cpp#L433) | 창 프로시저에서 네이티브 메시지를 `ExMsg`로 구성합니다. | 일반 포인터와 달리 휠은 화면 좌표로 들어옵니다. [전용 필터](../src/view/wndmain.cpp#L266)가 창 좌표로 바꿉니다. |
| [합성 입력](../src/appdemo2.cpp#L294) | `click`은 누름과 뗌을, `drag`는 그 사이에 이동 8개를 추가해 보냅니다. | [EmitPtrEvent()](../src/message.cpp#L213)에 창 좌표를 직접 넘깁니다. 합성 드래그는 이동 제한을 끕니다. |

### 큐에 넣을 때와 꺼낼 때

[포인터 메시지 구성](../src/message.cpp#L170)에서 `pt`, `lParam`, `time`을 채운 뒤 호출하는 함수입니다.

```cpp
ExMsg* ExEmitMessage(const ExMsg* const em)
{
    ExMsg* emref = exMsgList.emitMessage(em);
    (void)exWatchDisp->wakeup();
    return emref;
}
```

[ExMsgFifo::emitMessage()](../../libex2/exmessage.cpp#L56)는 구조체를 내부 큐에 복사합니다.
[ExEmitMessage()](../../libex2/exmessage.cpp#L115)는 watch를 깨운 뒤 결과를 반환합니다.
반환값이 `nullptr`이면 큐가 가득 차서 발행에 실패한 것입니다. 성공은 큐에 들어갔다는 뜻이며 창 콜백의 실행 결과는 나중에 결정됩니다.

| 환경 | 메시지를 꺼내는 순서 | 창에 전달하는 방법 |
| --- | --- | --- |
| Linux | [PostMessage()](../../libex2/exmessage.cpp#L143)와 `ExEmitMessage()` 모두 `exMsgList`에 넣습니다. | `ExPeekMessage()`가 꺼낸 `ExMsg`를 [DefWndProc()](../../libex2/exwproc.cpp#L397)에 직접 넘깁니다. |
| Windows | [ExPeekMessage()](../../libex2/exmessage.cpp#L152)가 `exMsgList`를 먼저 확인합니다. 내부 큐가 비면 Win32 `PeekMessage()`를 호출합니다. | 내부 큐의 메시지도 Win32 `MSG`로 바꾸고 `TranslateMessage()`와 `DispatchMessage()`를 거쳐 창으로 보냅니다. |

Windows에서 명령으로 보낸 `key`는 Win32 `PostMessage()`를 사용하고 `click`과 `drag`는 `exMsgList`를 사용합니다.
`hwnd`가 `None`인 내부 메시지는 메인 창이 등록되어 있으면 그 창으로 전달됩니다.
이때 Linux는 창 프로시저에서, Windows는 `ExPeekMessage()`에서 대상 핸들을 채웁니다.

창을 찾은 뒤에는 [창 필터 → 기본 처리 → 창 핸들러](../../libex2/exwproc.cpp#L444) 순서로 진행합니다.
필터가 `Ex_Break`를 반환하면 그 메시지의 다음 처리는 생략됩니다.
예를 들어 F4는 `WndMain::onFilter()`가 직접 처리합니다. `list` 명령은 `WM_APP_SHOW`를 발행하고
[WndMain::onHandler()](../src/view/wndmain.cpp#L451)가 받아 같은 `openPopup()`에 도착합니다.

## 5. 종료 요청과 자원 정리

| 동작 | 처리 방식 | 종료 범위 |
| --- | --- | --- |
| 리스트뷰 데모에서 Esc | [ExModalUnblock()](../../libex2/exapp.cpp#L85)이 현재 모달에 결과를 돌려줍니다. | 현재 리스트뷰 팝업 |
| 일반 화면에서 Esc 또는 `quit` | [ExQuitMainLoop()](../../libex2/exapp.cpp#L113)가 Linux에서는 `WM_QUIT`를 발행하고 Windows에서는 `PostQuitMessage()`를 호출합니다. | [WM_QUIT 처리](../../libex2/exwatch.cpp#L438) 시 GUI watch 전체 |
| `halt` | [setHalt()](../../libex2/exwatch.cpp#L356)가 중단 플래그를 설정하고 watch를 깨웁니다. | GUI watch 전체 |

[앱의 정리 코드](../src/appdemo2.cpp#L563)는 다음 순서를 지킵니다.

1. Linux에서는 녹화 스트림을 닫고 재생 타이머를 해제합니다.
2. 출력 장치와 watch가 유효한 동안 `window->destroy()`와 `ExApp::collect()`를 호출하고 창 객체를 해제합니다.
3. `gWatchApp.leave()` 후 `gLcdOut.fini()`, `gWatchApp.cleanup()`, `finiRes()`를 호출합니다. fb0에서는 Cairo 표면을 먼저 해제하고 이후에 프레임버퍼 매핑을 해제합니다.
4. 성공적으로 끝났으면 `saveEnv()`로 변경된 항목을 최신 INI에 합칩니다. [ExApp::fini()](../../libex2/exapp.cpp#L172)가 프로세스 정리를 마칩니다.

## 6. 실습으로 메시지 경로 비교하기

앞에서 빌드한 X11 실행 파일에 다음 명령을 한 번에 보내세요. 명령 처리가 빨라서 화면이 잠깐 보일 수 있습니다.
터미널의 `enum` 출력으로 각 단계에서 리스트뷰 팝업이 표시되는지 확인합니다.

```sh
printf '%s\n' 'key f4' 'enum' 'key esc' 'enum' 'list' 'enum' 'key esc' 'quit' |
    ../out/appdemo2_x11_x64.bin
```

`WgtListPopup` 행의 표시는 첫 번째 `enum`에서 `[*]`, 두 번째에서 `[ ]`, 세 번째에서 다시 `[*]`입니다.
키 입력과 명령이 서로 다른 경로로 들어와 같은 리스트뷰 팝업을 열었다는 것을 확인할 수 있습니다.
[enum 출력 코드](../src/appdemo2.cpp#L204)는 각 위젯 자체의 표시 플래그를 출력하므로 자식만 보고 상위 팝업의 상태를 판단하지 마세요.

| 증상 | 먼저 확인할 곳 |
| --- | --- |
| X11 창이 뜨지 않습니다. | [X11 연결](../../libex2/exapp.cpp#L257)에서 `DISPLAY`, 화면 깊이 24 또는 32, TrueColor 지원 여부를 확인하세요. |
| fb0에서 화면만 보입니다. | [장치 경로](../src/watch.cpp#L159)가 실제 터치 장치와 맞는지, [축 조회](../src/watch.cpp#L662)가 성공하는지 확인하세요. |
| X11 창 크기 변경이나 다시 그리기가 예상과 다릅니다. | [ConfigureNotify·Expose 변환](../src/watch.cpp#L298)과 [그리기와 부분 갱신](04-rendering-damage.md)을 따라가세요. |
| 휠 방향이나 터치 취소 동작이 궁금합니다. | [특수 이벤트 처리기](08-custom-event-handler.md)에서 휠 좌표 변환과 [터치 취소 메시지](../src/message.cpp#L227)를 확인하세요. |

[이전 · appdemo2 소개와 사용법](00-intro-usage.md) · [목차](README.md) · [다음 · 위젯 트리와 레이아웃](02-widget-tree-layout.md)
