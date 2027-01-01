# ExApp 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExApp.md)

Main Watch를 메인 스레드에 연결합니다. X11 연결과 `ExWindow`의 수명을 관리하고 프로세스를 종료합니다.

[libex2/extk/exapp.h](../../../../libex2/extk/exapp.h) · [libex2/extk/exapp.cpp](../../../../libex2/extk/exapp.cpp) · [libex2/excu/exthread.cpp](../../../../libex2/excu/exthread.cpp) · [libex2/excu/exwatch.cpp](../../../../libex2/excu/exwatch.cpp) · [libex2/extk/exmodal.cpp](../../../../libex2/extk/exmodal.cpp)

[`init`](#init) · [`runGui`](#rungui) · [`mainWnd`](#mainwnd) · [`initX11`](#initx11) · [`finiX11`](#finix11) · [`btnClickTime`](#btnclicktime) · [`collect`](#collect) · [`fini`](#fini)

## init

라이브러리를 초기화하고 현재 스레드를 Main Watch에 등록합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
static void init(ExWatch* self, HINSTANCE hInstance, HINSTANCE hPrevInstance,
                 LPSTR lpCmdLine, int32 nCmdShow);
#endif
#ifdef __linux__
static void init(ExWatch* self, int argc, char* argv[]);
#endif
```

**Arguments**

- `self` — 프로세스 종료까지 유지할 Main Watch입니다. `nullptr`이면 기본 `exWatchMain`을 사용합니다.
- `argc`, `argv` — Linux의 `main()` 인자입니다. `argv[0]`을 읽고 `ExApp::argc`와 `ExApp::argv`를 저장합니다. 배열과 문자열을 계속 유효하게 유지해주세요.
- `hInstance`, `hPrevInstance`, `lpCmdLine`, `nCmdShow` — Windows의 `WinMain()` 인자입니다. 같은 이름의 정적 멤버에 저장합니다.

**Library**

`libex2`

**Description**

메인 스레드에서 라이브러리 사용을 시작할 때 한 번 호출해주세요. [`ExModule::init()`](ExModule.md#init)이 `exWatchMain`, `exWatchDisp`, `exWatchLast`를 같은 워치로 설정합니다. Windows에서는 실행 파일의 전체 경로가 UTF-8로 [511바이트](ExModule.md#max_path)를 넘으면 등록에 실패합니다. 등록에 실패하면 `ExApp::init()`은 프로세스를 중단합니다. 실패를 직접 처리하는 독립 프로그램에서는 `ExModule::init()`의 반환값을 검사해주세요.

Windows에서는 `smSize`에 기본 화면 크기를 넣고 윈도우 클래스를 등록합니다. Linux에서는 `smSize`를 `(0, 0)`으로 초기화합니다. 필요하면 X11이나 프레임버퍼에서 화면 크기를 구해주세요.

GUI 앱은 메인 스레드에서 `exWatchMain->init(16U, 0U)`으로 Main Watch를 준비하고 잠그지 않은 상태에서 [`runGui()`](#rungui)를 호출합니다. 기존 단일 스레드 앱은 `exWatchDisp`를 초기화하고 잠근 뒤 직접 `ExMainLoop()`를 호출할 수 있습니다.

**Returns**

반환값이 없습니다. Windows에서 윈도우 클래스 등록에 실패하면 로그만 남깁니다.

**Classification**

애플리케이션 초기화와 종료. 메인 스레드에서 호출해주세요.

**See also**

[`ExHost::init`](ExHost.md#init) · [`ExApp::initX11`](ExApp.md#initx11) · [`ExApp::mainWnd`](ExApp.md#mainwnd) · [`ExMainLoop`](Global.md#exmainloop) · [`ExApp::fini`](ExApp.md#fini) · [예제](#examples)

## runGui

메인 스레드에서 공통 입출력을 처리하는 동안 별도 스레드에서 GUI를 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

static int32 runGui(ExWatch& gui, int32 (*entry)(void*), void* data = nullptr,
                    size_t maxIomux = 256U);
```

**Arguments**

- `gui` — 초기화하지 않은 별도 워치입니다. 함수가 반환할 때까지 유지해주세요.
- `entry` — GUI 스레드에서 호출할 함수입니다. 윈도우를 생성하고 [`ExMainLoop()`](Global.md#exmainloop)를 실행한 뒤 위젯과 윈도우를 정리하고 종료 코드를 반환합니다.
- `data` — `entry`에 전달할 포인터입니다. 가리키는 객체는 호출이 끝날 때까지 유지해주세요.
- `maxIomux` — `gui`에 등록할 수 있는 입출력 이벤트 수의 상한입니다. 워치를 깨우는 이벤트도 이 한도에 포함됩니다. 플랫폼별 제한은 [`ExWatch::init()`](ExWatch.md#init)에서 확인하면 됩니다.

**Library**

`libex2`

**Description**

[`init()`](#init) 후 메인 스레드에서 `init(max, 0)`으로 Main Watch를 준비합니다. 초기화 직후에는 Main Watch가 잠겨 있지 않습니다. 이후 `enter()`로 잠갔다면 `leave()`로 잠금을 풀어주세요. `gui`에는 Main Watch와 다른 유휴 워치를 지정합니다. 두 워치가 모두 잠겨 있지 않고 어느 쪽에서도 모달 루프를 실행하지 않을 때, `mainWnd`를 지정하기 전에 `runGui()`를 호출합니다.

| 실행 위치 | 담당 워치 | 처리할 작업 |
| --- | --- | --- |
| 메인 스레드 | `exWatchMain` | 콘솔, 파이프, 소켓과 통신 타이머 |
| GUI 스레드 | `exWatchDisp` | 네이티브 이벤트, 위젯, GUI 타이머, 그리기와 모달 루프 |

실행 중 `exWatchDisp`와 기본 대상 `exWatchLast`는 `gui`를 가리킵니다. `runGui()`가 `gui`를 초기화하고 잠근 상태에서 `entry`를 실행하므로 그 안에서 다시 초기화하거나 잠그지 않습니다. GUI를 담당하는 워치만 [모달 루프](ExWatch.md#beginmodal)에 진입할 수 있습니다. 공통 입출력을 등록할 때는 `exWatchMain`을 명시합니다.

다른 워치가 보호하는 값은 [`enter()`](ExWatch.md#enter)와 [`leave()`](ExWatch.md#leave) 사이에서 읽습니다. 특정 스레드에서 실행할 작업은 그 워치의 [`post()`](ExWatch.md#post)로 전달합니다. GUI 입력은 [`ExPostMessage()`](Global.md#expostmessage)로 보냅니다.

`entry`가 반환하면 Main Watch를 깨워 정지합니다. Main Watch가 먼저 멈추면 `gui`에 정지를 요청합니다. 메인 스레드는 GUI 스레드가 종료될 때까지 기다렸다가 이번 실행에서 처리하지 못한 [메시지를 비우고](ExMsgFifo.md#clear) 워치 포인터와 처리 훅을 복원합니다. 메인 스레드에서 장치 등록을 해제하고 Main Watch의 `fini()`를 호출한 뒤 [`ExApp::fini()`](#fini)로 종료합니다.

**Returns**

`entry`의 종료 코드를 반환합니다. 인자나 호출 조건이 잘못됐거나 `gui`를 시작하지 못하면 `EXIT_FAILURE`를 반환합니다. 예외를 지원하는 빌드에서는 메인 스레드가 GUI 스레드의 종료를 기다린 뒤 `entry`에서 발생한 예외를 다시 던집니다.

**Classification**

Linux, Windows. 초기화한 메인 스레드에서 호출합니다.

**See also**

[`ExWatch::init`](ExWatch.md#init) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [`ExHost::runGui`](ExHost.md#rungui) · [예제](#examples)

## mainWnd

기본 메시지 수신 윈도우와 자동 갱신할 윈도우를 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWindow* mainWnd;
```

**Library**

`libex2`

**Description**

`hwnd`가 `None`인 일반 메시지는 전달 시점에 메인 윈도우의 핸들로 보냅니다. 윈도우를 등록하기 전에는 그 메시지를 처리할 윈도우가 없습니다. GUI 루프는 메인 윈도우가 있으면 대기 전에 이 윈도우의 `flush()`와 `ExApp::collect()`를 호출합니다. 첫 갱신 전에 캔버스와 출력 콜백을 준비해주세요. 다른 `ExWindow`는 앱이 직접 갱신합니다.

등록된 메인 윈도우의 핸들을 해제하면 이 포인터를 비우고 종료를 요청합니다. 윈도우 생성이 실패해 핸들이 없으면 애플리케이션에서 포인터를 비운 뒤 윈도우를 파괴해주세요.

**Value**

초깃값은 `nullptr`입니다. `ExWindow`를 소유하지 않는 포인터입니다.

**Classification**

애플리케이션 상태. GUI 스레드에서 설정해주세요.

**See also**

[`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExPostMessage`](Global.md#expostmessage) · [예제](#examples)

## initX11

X 서버에 연결하고 기본 화면 정보를 읽습니다.

**Synopsis**

```cpp
#include <extk2.h>

static bool initX11(ExWatch* watch);
```

**Arguments**

- `watch` — 연결을 관리할 `exWatchDisp`입니다. 실패 시 `finiX11()`에 전달합니다.

**Library**

`libex2`

**Description**

`CONF_X11` 빌드에서는 첫 윈도우를 만들기 전에 호출해주세요. `DISPLAY`가 설정되지 않았으면 `:0.0`에 연결합니다. `ExApp::x11`에 디스플레이, 화면 번호, 색 깊이, 비주얼, 루트 윈도우와 윈도우 관리자 통신에 쓸 아톰을 저장합니다.

연결마다 이벤트 처리기 하나를 `ioAdd()`로 직접 등록해주세요. 기본 처리기는 `onXeventSample()`입니다. 윈도우 표시 등으로 Xlib 내부에 이벤트가 남으면 `onXeventSample(watch, nullptr)`로 처리한 뒤 입력을 기다려주세요.

**Returns**

연결에 성공하면 `true`입니다. 디스플레이를 열 수 없거나 기본 화면이 24비트 또는 32비트 TrueColor가 아니거나 루트 윈도우가 없으면 연결을 정리하고 `false`를 반환합니다. `CONF_X11`이 없으면 연결을 열지 않고 `true`를 반환합니다.

**Classification**

X11 연결 관리. GUI 스레드에서 호출합니다.

**See also**

[`ExApp::init`](ExApp.md#init) · [`onXeventSample`](Global.md#onxeventsample) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExApp::finiX11`](ExApp.md#finix11) · [예제](#examples)

## finiX11

X11 입력을 정리하고 디스플레이 연결을 닫습니다.

**Synopsis**

```cpp
#include <extk2.h>

static bool finiX11(ExWatch* watch);
```

**Arguments**

- `watch` — `initX11()`에 넘긴 `exWatchDisp`입니다. 현재 구현은 워치 등록을 직접 해제하지 않습니다.

**Library**

`libex2`

**Description**

먼저 `watch->ioDel(ConnectionNumber(ExApp::x11.display))`로 등록한 이벤트 처리기를 해제하고 연결을 사용하는 윈도우와 그래픽 자원을 정리해주세요. 연결이 열려 있으면 X11 입력을 정리하고 `XCloseDisplay()`를 호출한 뒤 `display`, `visual`, `root`를 비웁니다. 이후에는 이전 연결의 핸들을 사용하지 말아주세요.

**Returns**

이미 닫혀 있거나 `CONF_X11`이 없는 빌드에서도 `true`를 반환합니다.

**Classification**

X11 연결 관리. GUI 스레드에서 호출합니다.

**See also**

[`ExApp::initX11`](ExApp.md#initx11) · [`onXeventSample`](Global.md#onxeventsample) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExApp::fini`](ExApp.md#fini) · [예제](#examples)

## btnClickTime

**Synopsis**

```cpp
#include <extk2.h>

static uint64 btnClickTime();
static uint32& butRepeatCnt();
static uint32& keyRepeatCnt();
```

**Library**

`libex2`

**Description**

[기본 입력 처리기](../../../../libex2/extk/exwproc.cpp)는 `WM_LBUTTONDOWN`을 처리할 때 `ExMsg::time`의 밀리초 값을 마이크로초로 바꿔 저장합니다. 값이 0이면 `ExGetTickCount()`로 시각을 읽습니다. `btnClickTime()`이 가리키는 시점은 버튼을 누른 때입니다.

버튼 누름 처리가 끝나고 반복 타이머가 시작되면 `butRepeatCnt()`는 0에서 시작합니다. [`onRepeatBut()`](ExWindow.md#onrepeatbut)는 누른 대상과 진입 대상이 같을 때 횟수를 늘립니다. `WM_KEYDOWN`은 처음 누른 키의 횟수를 1로 설정하고 같은 키의 반복 입력마다 늘립니다. `WM_KEYUP`에서 0으로 돌아갑니다.

**Returns**

`btnClickTime()`은 최근 누름 시각을 마이크로초로 반환합니다. `butRepeatCnt()`와 `keyRepeatCnt()`는 각각 버튼과 키의 카운터를 참조로 반환합니다. 이 값은 앱에서 공유하므로 버튼 반복 이벤트별 횟수가 필요하면 콜백의 `subtype`도 확인해주세요.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::repeatMsg`](ExWindow.md#repeatmsg) · [`ExMsg`](ExMsg.md#exmsg) · [예제](#examples)

## collect

분리된 `ExWindow`를 파괴하고 해제를 미룬 위젯의 메모리를 회수합니다.

**Synopsis**

```cpp
#include <extk2.h>

static void collect();
```

**Library**

`libex2`

**Description**

위젯을 회수할 때마다 먼저 분리 대기 중인 모든 `ExWindow`의 `destroy()`를 호출합니다.
두 침입형 큐는 중복 등록을 무시합니다.
`create()`로 만든 객체에는 `Ex_FreeMemory`가 설정되어 있어 수거할 때 삭제합니다.
소유자가 관리하는 위젯은 [회수 함수](ExWidget.md#destroy)를 등록할 수 있습니다.
하위 트리 파괴, X11 윈도우 종료 콜백, 수거 도중에 호출한 `collect()`는 현재 또는 다음 수거 단계에 처리를 맡깁니다.

메인 윈도우가 있으면 GUI 루프가 `flush()` 뒤에 회수합니다. 모달 루프를 빠져나올 때도 회수하므로 중첩 루프를 호출한 뒤에는 위젯의 수명을 다시 확인해주세요. 콜백 안에서 직접 호출하면 실행 중인 객체가 해제될 수 있습니다. 루프 종료 후 남은 `ExWindow`를 파괴한 다음 최종 정리에 사용해주세요.

**Returns**

반환값이 없습니다.

**Classification**

객체 수명 관리. GUI 스레드에서 호출합니다.

**See also**

[`ExWindow::create`](ExWindow.md#create) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExMainLoop`](Global.md#exmainloop) · [`ExWatch::runModal`](ExWatch.md#beginmodal) · [예제](#examples)

## fini

프로세스 전역 자원을 정리하고 애플리케이션을 종료합니다.

**Synopsis**

```cpp
#include <extk2.h>

static void fini(int32 retCode);
```

**Arguments**

- `retCode` — 프로세스 종료 코드입니다. 성공 시 `EXIT_SUCCESS`, 실패 시 `EXIT_FAILURE`를 사용해주세요.

**Library**

`libex2`

**Description**

메인 루프가 끝난 뒤 작업 스레드를 종료하고 파일과 윈도우를 닫아주세요. 남은 위젯을 회수하고 X11 연결 및 각 워치를 정리한 뒤 초기화했던 메인 스레드에서 마지막으로 호출해주세요. 호출 지점의 자동 변수의 소멸자는 실행되지 않습니다.

Windows에서는 `mainWnd`가 남아 있으면 그 윈도우를 파괴하고 `collect()`를 호출한 뒤 `ExModule::fini()`와 `ExitProcess()`를 호출합니다. Linux에서는 `ExModule::fini()`와 `exit()`만 호출하므로 남은 윈도우의 파괴와 회수를 먼저 끝내주세요.

**Returns**

호출한 곳으로 돌아오지 않습니다.

**Classification**

애플리케이션 초기화와 종료. 메인 스레드에서 호출해주세요.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [`ExApp::collect`](ExApp.md#collect) · [`ExApp::finiX11`](ExApp.md#finix11) · [예제](#examples)

## Examples

**윈도우 없이 메인 루프 실행하기**

Linux에서 Main Watch는 공통 입출력을 기다리고 GUI 스레드의 일회성 타이머가 종료를 요청합니다. X 서버나 프레임버퍼 없이 실행할 수 있습니다.

```cpp
#include <extk2.h>

#include <cstdio>
#include <cstdlib>

uint32 stopLoop(void*, ExTimer*, ExCbInfo*) {
    ExQuitMainLoop();
    return Ex_Continue;
}

int32 runDisplay(void*) {
    if (!exWatchDisp->isOwner()) return EXIT_FAILURE;
    ExTimer timer;
    timer.init(exWatchDisp, stopLoop, nullptr);
    timer.start(10U);
    return ExMainLoop();
}

int main(int argc, char* argv[]) {
    ExWatch mainWatch("main"), gui("gui");
    ExApp::init(&mainWatch, argc, argv);
    int32 status = EXIT_FAILURE;
    if (mainWatch.init(16U, 0U)) {
        status = ExApp::runGui(gui, runDisplay);
        (void)mainWatch.fini();
    }
    std::printf("status=%d\n", status);
    ExApp::fini(status);
}
```

약 10 ms 후 타이머가 종료를 요청합니다. 정상적으로 끝나면 `status=0`을 출력합니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행)

**X11 이벤트 처리기 등록과 해제**

초기화하고 잠근 `exWatchDisp`로 `openDisplay(gui)`를 한 번 호출해주세요. 등록에 실패하면 연결도 닫습니다.

```cpp
#include <extk2.h>

#ifdef CONF_X11
bool openDisplay(ExWatch& gui) {
    if (!ExApp::initX11(&gui)) return false;
    const int fd = ConnectionNumber(ExApp::x11.display);
    static ExCallback reader(+[](void*, ExWatch* watch, const epoll_event* ev) -> uint32 {
        return onXeventSample(watch, ev);
    }, static_cast<void*>(nullptr));
    if (gui.ioAdd(reader, fd)) return true;
    (void)ExApp::finiX11(&gui);
    return false;
}

void closeDisplay(ExWatch& gui) {
    if (!ExApp::x11.display) return;
    (void)gui.ioDel(ConnectionNumber(ExApp::x11.display));
    (void)ExApp::finiX11(&gui);
}
#endif
```

성공하면 윈도우를 표시한 뒤 `onXeventSample(&gui, nullptr)`을 호출하고 메인 루프를 시작해주세요. 루프가 끝나면 윈도우를 정리하고 `gui.fini()` 전에 `closeDisplay(gui)`를 호출합니다.

[페이지 처음](#exapp-클래스) · [API 색인](README.md)
