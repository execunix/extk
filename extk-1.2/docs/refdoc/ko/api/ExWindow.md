# ExWindow 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExWindow.md)

최상위 윈도우를 표시하고 전체 화면 모드를 전환합니다. 포인터 캡처, 키보드 포커스, 화면 갱신도 관리합니다.

[libex2/extk/exwindow.h](../../../../libex2/extk/exwindow.h) · [libex2/extk/exwindow.cpp](../../../../libex2/extk/exwindow.cpp) · [libex2/extk/exwproc.cpp](../../../../libex2/extk/exwproc.cpp) · [libex2/excu/excallback.cpp](../../../../libex2/excu/excallback.cpp)

[ExWidget](ExWidget.md)을 상속합니다.

[`create`](#create) · [`init`](#init) · [`showWindow`](#showwindow) · [`hideWindow`](#hidewindow) · [`setTitle`](#settitle) · [`showFullScreen`](#showfullscreen) · [`isFullScreen`](#isfullscreen) · [`getHwnd`](#gethwnd) · [`destroy`](#destroy) · [`getCapture`](#getcapture) · [`getEntered`](#getentered) · [`setCapture`](#setcapture) · [`render`](#render) · [`flush`](#flush) · [`paint`](#paint) · [`addFilter`](#addfilter) · [`removeFilter`](#removefilter) · [`addHandler`](#addhandler) · [`removeHandler`](#removehandler) · [`exmsg`](#exmsg) · [`repeatMsg`](#repeatmsg) · [`onRepeatBut`](#onrepeatbut) · [`giveFocus`](#givefocus) · [`moveFocus`](#movefocus) · [`getFocused`](#getfocused)

## create

`ExWindow` 객체를 할당하고 초기화합니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExWindow* create(const char* name, int32 w, int32 h);
```

**Arguments**

- `name` — 복사할 UTF-8 이름입니다. Windows와 X11에서는 최초 윈도우 제목으로도 사용합니다.
- `w`, `h` — 윈도우 내부의 논리 폭과 높이입니다. 단위는 픽셀입니다.

**Library**

`libex2`

**Description**

새 `ExWindow`에 `Ex_FreeMemory`를 설정하고 `init()`을 호출합니다. 사용이 끝나면 `destroy()`를 호출해주세요. 이후 `ExApp::collect()`가 객체를 해제하므로 직접 `delete`하지 말아주세요. 멤버 변수나 파생 클래스처럼 호출자가 보관하는 `ExWindow`는 `init()`으로 초기화합니다.

`create()`는 `ExWindow` 객체만 준비합니다. 운영체제의 윈도우를 표시하려면 `canvas`에 `ExCanvas`를 연결하고 초기화한 다음 `showWindow()`를 호출합니다. Linux에서는 `showWindow()`를 호출하기 전에 `flushFunc`도 설정해주세요. `ExWindow`는 연결된 캔버스를 소유합니다.

**Returns**

성공하면 새 `ExWindow`를 가리키는 포인터를 반환합니다. 객체를 할당하지 못하거나 `init()`이 실패하면 `nullptr`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::init`](ExWindow.md#init) · [`ExCanvas::init`](ExCanvas.md#init) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::destroy`](ExWindow.md#destroy) · [`ExApp::collect`](ExApp.md#collect) · [예제](#examples)

## init

최상위 위젯을 원점에 지정한 크기로 초기화합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 init(const char* name, int32 w, int32 h);
```

**Arguments**

- `name` — `ExWindow`의 이름입니다. Windows와 X11에서는 이 UTF-8 문자열을 초기 윈도우 제목으로도 사용합니다.
- `w` — 논리 화면의 폭입니다.
- `h` — 논리 화면의 높이입니다.

**Library**

`libex2`

**Description**

부모 없이 `ExWidget::init()`을 호출하고 `Ex_Rebuild`를 설정합니다. 이 단계에서는 네이티브 윈도우나 캔버스를 만들지 않습니다. 윈도우 생성 메시지를 받을 필터와 핸들러는 `showWindow()` 또는 `showFullScreen()`을 처음 호출하기 전에 등록해주세요.

**Returns**

성공하면 `0`, 이름을 저장하지 못하면 `1`을 반환합니다.
호출자가 준비한 버퍼 사용 방법은 [ExWidget::init](ExWidget.md#init)에서 확인하면 됩니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::create`](ExWindow.md#create) · [`ExWidget::init`](ExWidget.md#init) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::showFullScreen`](ExWindow.md#showfullscreen) · [`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [예제](#examples)

## showWindow

윈도우를 생성하거나 이미 등록한 윈도우를 표시합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
bool showWindow(DWORD dwExStyle, DWORD dwStyle,
                int32 x = CW_USEDEFAULT, int32 y = CW_USEDEFAULT);
#else
bool showWindow(ulong type, int32 x = 0, int32 y = 0);

bool showWindow(ulong type, int32 x, int32 y, bool legacyResize);
#endif

bool showWindow();
```

**Arguments**

- `dwExStyle`, `dwStyle` — Windows의 확장 스타일과 윈도우 스타일입니다. 기본 데스크톱 윈도우에는 `0UL`과 `WS_OVERLAPPEDWINDOW`를 사용합니다.
- `type` — Linux에서 처음 생성할 때 `0UL`을 전달합니다.
- `x` — X11 또는 Windows에서 윈도우의 가로 위치입니다. fb0에서는 무시합니다.
- `y` — X11 또는 Windows에서 윈도우의 세로 위치입니다. fb0에서는 무시합니다.
- `legacyResize` — 3인자 호출은 `true`를 사용합니다. X11에서 가변 윈도우를 직접 관리하는 호스트만 `false`를 전달합니다.

**Library**

`libex2`

**Description**

Windows에서는 `init()`에 지정한 크기를 클라이언트 영역으로 사용합니다. 윈도우 테두리와 제목 표시줄 크기를 계산한 뒤 유니코드 윈도우를 생성합니다.

X11에서 `legacyResize`가 `false`이면 `ResizeRedirectMask`와 최초 `WM_SIZE`를 생략합니다. 이 경우 호스트가 최초 캔버스 크기를 정하고 `ConfigureNotify`를 처리합니다. fb0는 이 옵션을 무시합니다.

Linux 기본 경로에서는 GUI 이벤트 루프 환경을 준비한 뒤 인자가 있는 형식을 호출합니다. 핸들을 등록하고 `WM_CREATE`를 동기 처리한 다음 수명 토큰과 함께 최초 `WM_SIZE`를 큐에 넣습니다. 크기 게시에 실패하면 등록을 취소하고 핸들을 지웁니다. 인자 없는 형식은 X11에서 기존 윈도우를 매핑하며 fb0에서는 추가 작업이 없습니다.

인자가 있는 형식은 윈도우를 처음 만들 때 한 번만 호출해주세요. fb0에서는 핸들을 따로 지정하지 않으면 `ExWindow`의 주소를 사용합니다. X11 일반 윈도우의 기본 `WM_SIZE` 처리는 최소 640×360을 적용합니다. 전체 화면과 fb0에는 이 제한이 없습니다. 크기가 이미 맞으면 `WM_SIZE`에서 `Ex_CbLayout`을 보내지 않으므로 첫 배치가 필요하면 `WM_CREATE` 처리 중 `layout()`을 직접 호출해주세요.

**Returns**

Windows에서는 윈도우 크기 계산, 생성, 핸들 연결 또는 화면 갱신에 실패하면 `false`를 반환합니다. 처음 표시하기 전 윈도우가 숨겨져 있던 상태는 정상입니다. Linux에서는 생성 중 윈도우가 파괴되거나 최초 크기를 게시하지 못하면 `false`를 반환합니다. 인자 없는 형식은 X11 일반 윈도우와 fb0에서 `true`를 반환합니다. X11 전체 화면 윈도우는 다시 표시하며 전체 화면 요청을 보낸 결과를 반환합니다. X 서버의 처리 완료를 기다리지 않습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::hideWindow`](ExWindow.md#hidewindow) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::init`](ExWindow.md#init) · [`ExWindow::showFullScreen`](ExWindow.md#showfullscreen) · [`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExPostMessage`](Global.md#expostmessage) · [`ExWindow::destroy`](ExWindow.md#destroy) · [예제](#examples)

## hideWindow

이미 만든 윈도우를 숨기고 핸들을 유지합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool hideWindow();
```

**Library**

`libex2`

**Description**

Windows에서는 `ShowWindow(hwnd, SW_HIDE)`를 호출합니다. X11에서는 윈도우를 `XUnmapWindow()`로 숨기고 `XFlush()`로 요청을 보냅니다. 다시 표시할 때는 인자 없는 `showWindow()`를 사용해주세요. fb0에서는 화면이 바뀌지 않습니다.

**Returns**

Windows에서는 윈도우가 이전에 보였을 때만 `true`입니다. 숨겨져 있었거나 핸들이 없으면 `false`입니다. X11에서는 연결과 핸들이 있으면 `true`, 없으면 `false`입니다. fb0에서는 항상 `true`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExWindow::destroy`](ExWindow.md#destroy) · [예제](#examples)

## setTitle

이미 만든 윈도우의 제목을 UTF-8 문자열로 변경합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool setTitle(const std::string& title);
```

**Arguments**

- `title` — 윈도우에 표시할 UTF-8 문자열입니다. 빈 문자열을 전달하면 제목을 지웁니다. 중간에 NUL을 넣을 수 없습니다.

**Library**

`libex2`

**Description**

`showWindow()` 또는 `showFullScreen()`으로 윈도우를 만든 뒤 호출해주세요. 제목을 바꿔도 `init()`에 전달한 위젯 이름은 유지됩니다.

| 환경 | 동작 |
| --- | --- |
| X11 | `_NET_WM_NAME`을 `UTF8_STRING`으로 설정합니다. `WM_NAME`에는 윈도우 관리자용으로 변환한 제목을 기록하며, 변환할 수 없으면 UTF-8을 사용합니다. |
| Windows | UTF-8을 UTF-16으로 변환하고 `SetWindowTextW()`를 호출합니다. |
| fb0 | 네이티브 윈도우 제목이 없어 `false`를 반환합니다. |

**Returns**

Windows에서는 제목을 설정하면 `true`를 반환합니다. X11에서는 변경 요청을 보낸 뒤 `true`를 반환하며, 윈도우 관리자가 화면을 갱신할 때까지 기다리지 않습니다. 잘못된 입력, 유효한 윈도우 핸들이 없는 경우 또는 설정 실패 시 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::showWindow`](#showwindow) · [`exValidUtf8`](ExIconv.md#exvalidutf8) · [`exUtf8ToWide`](ExIconv.md#exutf8towide) · [예제](#examples)

## showFullScreen

윈도우를 처음부터 전체 화면으로 표시하거나 기존 윈도우를 전체 화면으로 전환합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool showFullScreen(ulong type = 0UL, ...);
```

**Arguments**

- `type` — 예약된 인자입니다. 생략하거나 `0UL`을 전달해주세요.
- `...` — 추가 인자는 사용하지 않습니다.

**Library**

`libex2`

**Description**

GUI 실행 환경을 준비하고 `init()`으로 `ExWindow`를 초기화해주세요. 아직 윈도우를 만들지 않았다면 이 호출로 생성합니다. 이미 표시했거나 숨겨 둔 윈도우는 같은 핸들로 다시 표시합니다. 전체 화면에서 다시 호출해도 전체 화면이 유지됩니다.

| 플랫폼 | 표시 영역과 처리 방식 |
| --- | --- |
| Windows | 처음 생성할 때는 기본 모니터를, 기존 윈도우를 전환할 때는 그 윈도우가 있는 모니터를 사용합니다. `WS_POPUP` 스타일로 모니터 전체를 채웁니다. 자식 윈도우나 메뉴가 있는 윈도우는 전환할 수 없습니다. |
| X11 | 루트 윈도우 크기를 기준으로 EWMH의 `_NET_WM_STATE_FULLSCREEN`을 요청합니다. 윈도우 관리자가 크기 변경을 비동기로 처리할 수 있습니다. 윈도우 관리자가 없는 환경에서도 테두리 없이 표시합니다. |
| fb0 | `ExApp::smSize`의 폭과 높이가 모두 양수이면 그 값을 논리 크기로 사용합니다. 그렇지 않으면 현재 논리 해상도를 유지합니다. 처음 표시할 때는 `init()`에 지정한 크기를 사용합니다. 화면 회전에 맞춰 폭과 높이를 다시 바꾸지 말아주세요. |

전체 화면을 요청하기 전에 원점이 (0, 0)인 캔버스에 필요한 크기를 확보합니다. 외부 버퍼의 예약 크기가 부족하거나 기본 캔버스에서 할당에 실패하면 기존 버퍼와 배치를 유지하고 `false`를 반환합니다. 필요한 크기를 확보한 뒤 다시 요청할 수 있습니다.

Linux에서 윈도우를 처음 만들 때는 `WM_CREATE`를 처리한 다음 최초 `WM_SIZE`를 큐에 넣습니다. 메시지를 받을 필터와 핸들러는 호출 전에 등록해주세요.

**Returns**

전체 화면 표시 요청을 처리하면 `true`를 반환합니다. 윈도우가 유효하지 않거나 생성 또는 표시 요청에 실패하면 `false`를 반환합니다. X11에서는 `true`를 반환한 뒤에도 윈도우 관리자의 처리가 진행 중일 수 있습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::init`](ExWindow.md#init) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWindow::isFullScreen`](ExWindow.md#isfullscreen) · [`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [예제](#examples)

## isFullScreen

현재 윈도우에 전체 화면 표시를 요청했는지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isFullScreen() const noexcept;
```

**Library**

`libex2`

**Description**

`ExWindow`에 저장된 요청 상태를 읽습니다. 윈도우 관리자에 실제 표시 상태나 승인 여부를 조회하지 않습니다. X11에서 화면 배치를 조정할 때는 실제로 전달된 크기를 사용해주세요.

**Returns**

윈도우가 살아 있고 핸들이 있으며 전체 화면 표시를 요청한 상태이면 `true`를 반환합니다. 전체 화면을 요청하기 전이나 윈도우를 파괴한 뒤에는 `false`를 반환합니다. 윈도우를 숨겨도 요청 상태는 유지됩니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::showFullScreen`](ExWindow.md#showfullscreen) · [`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExWindow::destroy`](ExWindow.md#destroy) · [예제](#examples)

## getHwnd

메시지의 대상 윈도우 핸들을 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

HWND getHwnd() const noexcept;
```

**Library**

`libex2`

**Description**

Windows에서는 등록한 `HWND`를, X11에서는 생성한 윈도우 ID를 사용합니다. fb0에서는 명시한 핸들이 없으면 최초 등록 시 객체 주소로 핸들을 만듭니다. 비동기 작업에는 윈도우가 살아 있는 동안 얻은 핸들과 수명 토큰을 함께 전달해주세요.

**Returns**

저장된 `HWND` 값입니다. 이 값만으로 객체의 생존 여부를 판단할 수 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExPostMessage`](Global.md#expostmessage) · [예제](#examples)

## destroy

`ExWindow`와 하위 위젯을 파괴합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 destroy() override;
```

**Library**

`libex2`

**Description**

현재 메시지 포인터를 비우고 `ExWidget::destroy()`로 트리를 정리합니다. 트리에 연결된 독립 `ExWindow`도 입력 참조를 비우고 각각 `Ex_CbDestroyed` 통지 후 핸들 등록을 해제합니다. X11에서는 서버에 윈도우 파괴를 요청합니다. Windows에서는 `DestroyWindow()`가 보내는 `WM_DESTROY`에서 윈도우를 분리합니다. 이미 수명이 끝난 `ExWindow`에는 메시지 포인터를 다시 연결하지 않습니다.

Linux에서는 핸들을 분리할 때 `WM_DESTROY`를 필터에 보내며 필터가 `Ex_Break`를 반환하지 않으면 핸들러에도 보냅니다. Windows에서는 이 메시지에서 직접 핸들을 분리하고 반환합니다. 두 플랫폼에 공통인 정리 작업은 `Ex_CbDestroyed`에 등록해주세요.

메인 윈도우의 등록된 핸들을 분리하면 `ExApp::mainWnd`를 비웁니다. Windows에서는 `WM_DESTROY` 처리 중에 `PostQuitMessage(EXIT_SUCCESS)`로 `WM_QUIT`를 게시합니다. Linux에서는 [`ExQuitMainLoop()`](Global.md#exquitmainloop)를 호출합니다. [`ExApp::runGui()`](ExApp.md#rungui)로 GUI 스레드를 분리했다면 `exWatchDisp->setHalt()`로 정지를 요청합니다. 단일 스레드에서는 내부 큐에 `WM_QUIT`를 게시하고, 게시에 실패하면 `setHalt()`를 호출합니다.

`create()`로 만든 `ExWindow`는 `ExApp::collect()`에서 해제됩니다. 직접 보관하는 `ExWindow`도 분리 대기 목록에서 빠질 때까지 유효해야 합니다. 핸들이 없는 메인 윈도우를 정리할 때는 직접 `ExApp::mainWnd`를 비워주세요.

**Returns**

새로 파괴한 경우 `0`, 아직 메모리가 유효하며 이미 파괴 표시가 있는 경우 `1`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExApp::collect`](ExApp.md#collect) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWindow::showWindow`](ExWindow.md#showwindow) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [예제](#examples)

## getCapture

현재 `ExWindow`에서 포인터를 캡처한 위젯을 읽습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getCapture() const noexcept;
```

**Library**

`libex2`

**Description**

저장된 대상을 조회합니다. 이 호출은 위치를 새로 검사하거나 포커스를 바꾸지 않습니다.

**Returns**

캡처된 위젯입니다. 대상이 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [예제](#examples)

## getEntered

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getEntered() const noexcept;
ExWidget* getPressed() const noexcept;
```

**Library**

`libex2`

**Description**

[기본 포인터 처리기](../../../../libex2/extk/exwproc.cpp)는 포인터가 다른 위젯으로 넘어가면 먼저 진입 대상을 바꾼 뒤 이전 위젯에 이탈을 알립니다. 이탈 콜백에서 새 대상을 숨기거나 분리하면 진입 통지를 건너뛸 수 있습니다. 캡처 중에는 진입 대상과 포인터 아래의 위젯이 다를 수 있습니다.

누를 때는 `Ex_CbButPress`를 보내기 전에 누른 대상을 기록합니다. 뗄 때는 그 대상에 `Ex_CbButRelease`를 먼저 보냅니다. 콜백 후에도 대상이 유지되고 뗀 위치에서 같은 위젯이 선택되며 [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled)가 꺼져 있어야 `Ex_CbActivate`를 보냅니다.

**Returns**

`getEntered()`는 현재 진입 대상으로 기록된 위젯을, `getPressed()`는 누른 대상으로 기록된 위젯을 반환합니다. 각각 대상이 없으면 `nullptr`입니다. 콜백이 위젯을 숨기거나 파괴할 수 있으므로 호출 뒤에 다시 조회해주세요.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[`getCapture`](#getcapture) · [`setCapture`](#setcapture) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [예제](#examples)

## setCapture

윈도우 내부에서 포인터 이동을 처리할 캡처 대상을 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setCapture(ExWidget* wgt) noexcept;
```

**Arguments**

- `wgt` — 같은 `ExWindow`에 속한 위젯입니다. 해제할 때는 `nullptr`을 넘깁니다.

**Library**

`libex2`

**Description**

캡처 포인터를 저장합니다. 소속과 표시 여부를 직접 검증하지 않으므로 같은 `ExWindow`의 위젯을 전달해주세요. 드래그가 끝나거나 취소될 때 캡처를 해제해주세요. 캡처 대상이나 그 조상을 숨기거나 분리하거나 파괴하면 `ExWindow`가 캡처를 해제합니다.

이 함수와 별개로 Windows에서는 윈도우 프로시저가 왼쪽 버튼을 누르면 운영체제에 마우스 캡처를 요청하고 버튼을 놓으면 해제합니다. 누르는 도중 캡처를 잃으면 `Ex_PtrCancelled` 표시가 있는 `WM_LBUTTONUP`을 전달합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::getCapture`](ExWindow.md#getcapture) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [예제](#examples)

## render

`ExWindow`의 변경된 부분을 백버퍼에 그립니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 render();

uint32 render(ExRegion& painted);
```

**Arguments**

- `painted` — 최종 갱신 영역을 받을 별도의 객체입니다. `canvas->update`와 같은 객체를 사용하지 않습니다.

**Library**

`libex2`

**Description**

초기화한 캔버스가 필요합니다. `ExRender::render()`를 호출합니다. 이동 전과 후 위치가 모두 포함될 수 있으므로 그리기 후 화면에 복사할 영역은 출력 인자에서 읽습니다. 장치 전송은 호출자가 담당합니다.

위치, 크기, 표시 여부나 불투명 설정이 바뀌면 보이는 영역을 다시 계산합니다. 갱신 영역과 겹치는 위젯의 `drawFunc`를 뒤에서 앞으로 호출하며 불투명 위젯에 완전히 가려진 곳은 건너뜁니다. [Draw 콜백](ExCallback.md#exdrawfunc)의 마지막 인자 `damage`가 이번에 그릴 영역입니다. 콜백에서는 현재 위젯과 다른 위젯의 상태를 읽고 그 영역에만 그립니다. 위젯을 조작하거나 [`damage()`](ExWidget.md#damage)를 호출하면 안 됩니다. 상태 변경과 갱신 요청은 입력 처리기나 타이머에서 합니다.

**Returns**

두 형식 모두 성공하면 `0`을 반환합니다. 캔버스가 없거나 루트 버퍼가 준비되지 않았거나 루트의 표시 범위를 담지 못하면 `1`을 반환합니다. 공용 풀 오류, 클리핑 영역의 용량 초과 또는 전용 캔버스 크기 변경 실패로 프레임을 폐기해도 `1`을 반환합니다. 성공한 경우에만 `painted.empty()`로 전송 여부를 판단합니다.
실패하면 `painted`를 비우고 다음 렌더링에서 화면 전체를 다시 계산합니다. 실패한 캔버스의 픽셀을 복사하거나 저장하지 않습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExRender::render`](ExRender.md#render) · [`ExWidget::damage`](ExWidget.md#damage) · [`ExWindow::flush`](ExWindow.md#flush) · [예제](#examples)

## flush

`ExWindow`에 등록한 화면 갱신 함수를 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 flush();
```

**Library**

`libex2`

**Description**

유효한 캔버스와 `flushFunc`가 필요합니다. `ExWindow`와 `canvas->update` 주소를 함수에 전달합니다. 직접 화면을 출력하는 앱에서는 이 함수 안에서 `render(painted)`를 호출한 뒤 결과 영역만 전송할 수 있습니다.

메인 루프는 입력을 기다리기 전에 `ExApp::mainWnd`의 `flush()`를 호출합니다. 메인 윈도우에서 렌더링에 실패하면 새 입력이 없어도 재시도합니다. 연속 실패 시 유휴 대기 상한은 16ms부터 두 배씩 늘어나 최대 1초입니다. 더 이른 타이머와 대기 중인 메시지가 우선합니다. 다른 `ExWindow`는 직접 갱신합니다.
Windows의 기본 `onExFlush()`는 `render(painted)`가 성공하면 갱신 영역을 장치 컨텍스트로 복사합니다. Linux의 기본 함수는 비어 있으므로 화면에 맞는 출력 함수를 지정해주세요.

**Returns**

현재 구현은 `flushFunc` 호출이 끝나면 항상 `0`을 반환합니다. 이 값으로 렌더링이나 화면 전송의 성공 여부를 판단할 수 없습니다. 콜백 안에서 [`render(painted)`](#render)의 반환값을 검사하고, 콜백이 렌더링한 캔버스를 저장하기 전에는 [`frameFailed()`](ExCanvas.md#framefailed)를 확인합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::paint`](ExWindow.md#paint) · [`ExWindow::render`](ExWindow.md#render) · [`ExWidget::damage`](ExWidget.md#damage) · [`ExMainLoop`](Global.md#exmainloop) · [예제](#examples)

## paint

`WM_PAINT`에 대응하는 출력 콜백을 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 paint();
```

**Library**

`libex2`

**Description**

캔버스가 있는 `ExWindow`에서 `WM_PAINT`를 기본 처리할 때 호출합니다. `paintFunc(this, &canvas->update)`로 `ExWindow`와 갱신 영역을 전달합니다. 직접 호출할 때도 유효한 캔버스와 콜백이 필요합니다.

Windows의 기본 `onWmPaint()`는 렌더링에 성공했을 때만 `BeginPaint()`와 `EndPaint()` 사이에 화면을 갱신합니다. Linux의 기본 함수는 비어 있습니다. `paintFunc`와 `flushFunc`는 별도이므로 출력 경로에 맞게 설정해주세요.

**Returns**

현재 구현은 `paintFunc` 호출이 끝나면 항상 `0`을 반환합니다. Windows에서 기본 콜백은 렌더링에 실패해도 `BeginPaint()`와 `EndPaint()`를 짝지어 호출하고 픽셀 전송은 건너뜁니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::render`](ExWindow.md#render) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::addFilter`](ExWindow.md#addfilter) · [예제](#examples)

## addFilter

기본 처리 전에 윈도우 메시지를 받는 필터를 등록합니다.

**Synopsis**

```cpp
#include <extk2.h>

void addFilter(uint32 (*f)(void*, ExWindow*, ExCbInfo*), void* d,
                const uint8 prio = 5U);

template <typename A, class W, typename C>
void addFilter(uint32 (*f)(A*, W*, C*), A* d, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addFilter(A* d, uint32 (A::*f)(W*, C*), const uint8 prio = 5U);

bool addFilter(ExCallback& cb, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddFilterCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint8 prio = 5U) noexcept;
bool addFilter(ExCallback&&, uint8 prio = 5U) = delete;
```

**Arguments**

- `f` — 함수 또는 멤버 함수입니다. `W`는 `ExWidget` 계열, `C`는 `ExCbInfo` 계열로 실제 `ExWindow`와 콜백 정보 타입에 맞아야 합니다.
- `d` — 함수에 넘길 데이터 또는 멤버 함수의 수신 객체입니다. 등록을 해제할 때까지 유효해야 합니다.
- `cb` — 미리 구성한 콜백입니다.
- `pool` — 복사본을 보관하는 [고정 풀](ExCallback.md#excallbackpool)입니다. 모든 핸들의 사용과 진행 중인 호출이 끝날 때까지 유지합니다.
- `src` — 호출 대상을 복사할 원본 콜백입니다. 수신자나 캡처가 참조하는 객체의 수명은 연장되지 않습니다.
- `prio` — 작은 값이 먼저 실행됩니다. 기본값은 `5U`이며 같은 값이면 나중에 등록한 콜백이 먼저 실행됩니다.

**Library**

`libex2`

**Description**

`cb`를 전달하면 목록이 객체를 직접 연결하므로 노드를 할당하지 않습니다. 함수와 수신자 또는 데이터 포인터를 따로 전달하는 오버로드는 등록할 때 노드를 할당합니다. 정확히 한 객체를 지정해 제거하려면 `cb.unbind()`를 호출합니다.

일반 윈도우 메시지는 필터, 기본 처리, 핸들러 순으로 전달됩니다. `cbinfo->type`은 `Ex_CbFilter`입니다. `cbinfo->exmsg`는 콜백 안에서만 사용하고 필요한 필드는 복사해주세요. 입력을 막거나 단축키를 먼저 처리한 뒤 `Ex_Break`를 반환하면 남은 필터와 기본 처리, 핸들러를 건너뜁니다.

`Ex_Continue`는 다음 콜백으로 진행하고 `Ex_Remove`는 현재 등록을 제거한 뒤 진행합니다. `Ex_End`는 제거와 중단을 함께 요청합니다. 같은 목록에 실행 중 추가한 콜백은 가장 바깥 호출이 끝난 뒤부터 실행됩니다.

**Returns**

`ExCallback&`를 받는 오버로드는 등록에 성공하면 `true`, 콜백이 비어 있거나 이미 등록되었거나 해제 대기 중이면 `false`를 반환합니다. 함수 포인터를 받는 등록 함수는 반환값이 없습니다. [`tryAddFilterCopy()`](ExCallback.md#excallbackpool)는 `pool`에 `src`의 호출 대상을 복사하고 등록 핸들을 반환합니다. 실패하면 빈 핸들을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::removeFilter`](ExWindow.md#removefilter) · [`ExWindow::addHandler`](ExWindow.md#addhandler) · [`ExWindow::exmsg`](ExWindow.md#exmsg) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [예제](#examples)

## removeFilter

등록한 윈도우 필터 하나를 제거합니다.

**Synopsis**

```cpp
#include <extk2.h>

void removeFilter(const ExCallback& cb);
```

**Arguments**

- `cb` — 등록할 때와 같은 함수와 데이터 또는 객체를 지정한 콜백입니다.

**Library**

`libex2`

**Description**

목록에서 처음 일치하는 항목만 제거합니다. 일치하는 항목이 없으면 아무 작업도 하지 않습니다. 중복 등록했다면 수신 객체를 해제하기 전에 등록한 횟수만큼 제거해주세요. 목록을 순회 중이면 제거할 항목을 표시해 건너뛰고 가장 바깥 호출이 끝날 때 지웁니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExWindow::removeHandler`](ExWindow.md#removehandler) · [예제](#examples)

## addHandler

기본 처리 후에 윈도우 메시지를 받는 핸들러를 등록합니다.

**Synopsis**

```cpp
#include <extk2.h>

void addHandler(uint32 (*f)(void*, ExWindow*, ExCbInfo*), void* d,
                const uint8 prio = 5U);

template <typename A, class W, typename C>
void addHandler(uint32 (*f)(A*, W*, C*), A* d, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addHandler(A* d, uint32 (A::*f)(W*, C*), const uint8 prio = 5U);

bool addHandler(ExCallback& cb, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddHandlerCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint8 prio = 5U) noexcept;
bool addHandler(ExCallback&&, uint8 prio = 5U) = delete;
```

**Arguments**

- `f` — 함수 또는 멤버 함수입니다. `W`는 `ExWidget` 계열, `C`는 `ExCbInfo` 계열로 실제 `ExWindow`와 콜백 정보 타입에 맞아야 합니다.
- `d` — 함수에 넘길 데이터 또는 멤버 함수의 수신 객체입니다. 등록을 해제할 때까지 유효해야 합니다.
- `cb` — 미리 구성한 콜백입니다.
- `pool` — 복사본을 보관하는 [고정 풀](ExCallback.md#excallbackpool)입니다. 모든 핸들의 사용과 진행 중인 호출이 끝날 때까지 유지합니다.
- `src` — 호출 대상을 복사할 원본 콜백입니다. 수신자나 캡처가 참조하는 객체의 수명은 연장되지 않습니다.
- `prio` — 작은 값이 먼저 실행됩니다. 기본값은 `5U`이며 같은 값이면 나중에 등록한 콜백이 먼저 실행됩니다.

**Library**

`libex2`

**Description**

`cb`를 전달하면 목록이 객체를 직접 연결하므로 노드를 할당하지 않습니다. 함수와 수신자 또는 데이터 포인터를 따로 전달하는 오버로드는 등록할 때 노드를 할당합니다. 정확히 한 객체를 지정해 제거하려면 `cb.unbind()`를 호출합니다.

기본 처리가 메시지를 소비하지 않고 `ExWindow`와 핸들이 유효할 때 `cbinfo->type`이 `Ex_CbHandler`인 콜백을 호출합니다. `WM_PAINT`와 `WM_ERASEBKGND`는 기본 처리에서 끝나므로 필터에서 확인해주세요. `Ex_Break`는 남은 핸들러만 중단합니다.

`cbinfo->exmsg`는 콜백 안에서만 유효합니다. 포커스를 받은 위젯부터 부모 방향으로 키 입력을 전달하려면 필터와 핸들러 중 한 곳에서 `ExFocusScope(*wnd).dispatchKey(*cbinfo->exmsg)`를 호출해주세요.

`Ex_Continue`는 다음 콜백으로 진행하고 `Ex_Remove`는 현재 등록을 제거한 뒤 진행합니다. `Ex_End`는 제거와 중단을 함께 요청합니다. 같은 목록에 실행 중 추가한 콜백은 가장 바깥 호출이 끝난 뒤부터 실행됩니다.

**Returns**

`ExCallback&`를 받는 오버로드는 등록에 성공하면 `true`, 콜백이 비어 있거나 이미 등록되었거나 해제 대기 중이면 `false`를 반환합니다. 함수 포인터를 받는 등록 함수는 반환값이 없습니다. [`tryAddHandlerCopy()`](ExCallback.md#excallbackpool)는 `pool`에 `src`의 호출 대상을 복사하고 등록 핸들을 반환합니다. 실패하면 빈 핸들을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::removeHandler`](ExWindow.md#removehandler) · [`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExEmitMessage`](Global.md#exemitmessage) · [예제](#examples)

## removeHandler

등록한 윈도우 핸들러 하나를 제거합니다.

**Synopsis**

```cpp
#include <extk2.h>

void removeHandler(const ExCallback& cb);
```

**Arguments**

- `cb` — 등록할 때와 같은 함수와 데이터 또는 객체를 지정한 콜백입니다.

**Library**

`libex2`

**Description**

목록에서 처음 일치하는 항목만 제거합니다. 일치하는 항목이 없으면 아무 작업도 하지 않습니다. 중복 등록했다면 수신 객체를 해제하기 전에 등록한 횟수만큼 제거해주세요. 목록을 순회 중이면 제거할 항목을 표시해 건너뛰고 가장 바깥 호출이 끝날 때 지웁니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::addHandler`](ExWindow.md#addhandler) · [`ExWindow::removeFilter`](ExWindow.md#removefilter) · [예제](#examples)

## exmsg

현재 전달 중인 메시지를 가리킵니다.

**Synopsis**

```cpp
#include <extk2.h>

ExMsg* exmsg;
```

**Library**

`libex2`

**Description**

메시지를 전달하는 동안에만 유효합니다. 타이머나 비동기 완료 함수에서 원본 포인터를 사용하지 않습니다. 나중에 필요한 값은 콜백이 끝나기 전에 복사합니다.

**Value**

메시지 포인터입니다. 전달 중인 메시지가 없으면 `nullptr`일 수 있습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::repeatMsg`](ExWindow.md#repeatmsg) · [`ExMsg::ExMsg`](ExMsg.md#exmsg) · [예제](#examples)

## repeatMsg

버튼을 누른 시점의 메시지를 `ExWindow`에 보관합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExMsg repeatMsg{None};
```

**Library**

`libex2`

**Description**

버튼 자동 반복을 시작할 때 누름 메시지를 복사합니다. 반복 콜백은 매번 새 복사본을 받으므로 그 콜백에서 수정한 좌표는 다음 반복에 남지 않습니다.

**Value**

`ExWindow`가 소유하는 `ExMsg` 값입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::onRepeatBut`](ExWindow.md#onrepeatbut) · [`ExWindow::exmsg`](ExWindow.md#exmsg) · [예제](#examples)

## onRepeatBut

버튼 자동 반복 타이머에서 반복 입력을 전달합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 onRepeatBut(ExTimer* timer, ExCbInfo* cbinfo);
```

**Arguments**

- `timer` — 반복을 발생시킨 타이머입니다. 현재 구현은 이 인자를 읽지 않습니다.
- `cbinfo` — 타이머가 전달한 유효한 콜백 정보입니다.

**Library**

`libex2`

**Description**

누른 위젯에 포인터가 계속 올라와 있으면 반복 횟수를 늘립니다. `Ex_CbActivate` 목록에 `Ex_CbButRepeat`와 반복 횟수를 보냅니다. `exmsg`가 가리키는 누름 메시지 사본은 이 호출 안에서만 유효합니다.

**Returns**

리스너를 호출했으면 그 결과, 호출하지 않았으면 `Ex_Continue`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::repeatMsg`](ExWindow.md#repeatmsg) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [예제](#examples)

## giveFocus

`ExWindow` 안의 키보드 포커스를 지정한 위젯으로 옮기거나 해제합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* giveFocus(ExWidget* newFocus);
```

**Arguments**

- `newFocus` — 이 `ExWindow` 또는 여기에 속한 표시 상태의 위젯입니다. 소유권을 넘기지 않습니다. `nullptr`이면 포커스를 해제합니다.

**Library**

`libex2`

**Description**

대상이 숨겨졌거나 파괴됐거나 `Ex_Blocked`가 켜져 있거나 다른 `ExWindow`에 속하면 기존 포커스를 유지합니다. 독립 `ExWindow` 안의 위젯은 그 안에서만 포커스를 받을 수 있습니다. `Ex_Ghost`나 조상의 차단 여부까지 검사하려면 `ExFocusScope::available()`을 먼저 사용합니다. 포커스가 바뀌면 경로의 `Ex_Focused`를 갱신하고 `Ex_FocusRender`가 있는 위젯의 다시 그리기를 요청합니다. `Ex_CbLostFocus` 통지 후 새 대상의 수명과 부모 경로를 다시 검사합니다. 콜백이 대상을 분리하거나 파괴하면 그 위젯에 `Ex_CbGotFocus`를 보내지 않습니다. 유효한 대상이면 포커스 포인터를 바꾸고 `Ex_CbGotFocus`를 통지합니다.

이전 대상에서 부모 방향으로 포커스 상실을 알리고 새 경로에서는 부모에서 대상 방향으로 획득을 알립니다. 공통 조상은 그대로 유지하되 조상 자체가 새 대상이 되면 `Ex_CbGotFocus`를 받습니다. `cbinfo->subtype`은 직접 대상이면 `1`, 경로의 조상이면 `0`입니다. `cbinfo->data`에는 요청한 새 대상이 들어갑니다.

포커스 전환 중에는 스레드마다 노드 256개를 경로 저장소로 사용합니다. 재진입한 호출과 이전·새 경로의 합이 한도를 넘으면 경고를 출력하고 기존 포커스를 유지합니다. 콜백 안에서 `giveFocus()`로 포커스를 바꾸거나 해제하면 그 결과를 유지하고 바깥 전환을 중단합니다.

**Returns**

처리가 끝난 시점에 포커스를 가진 위젯의 비소유 포인터입니다. 포커스가 없으면 `nullptr`입니다. 이동이 거부되면 기존 포인터를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::moveFocus`](ExWindow.md#movefocus) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [`ExFocusScope::available`](ExFocusScope.md#available) · [`ExFocusScope::move`](ExFocusScope.md#move) · [예제](#examples)

## moveFocus

위젯 트리에서 한 단계 이동해 포커스를 요청합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* moveFocus(uint32 dir);
```

**Arguments**

- `dir` — `Ex_DirUp`은 이전 형제, `Ex_DirDown`은 다음 형제, `Ex_DirLeft`는 부모, `Ex_DirRight`는 첫 자식을 선택합니다.

**Library**

`libex2`

**Description**

형제 목록은 순환합니다. 포커스가 없으면 위쪽이나 왼쪽은 `ExWindow` 자체를, 아래쪽이나 오른쪽은 `last()`가 가리키는 트리의 마지막 위젯을 선택합니다. 이 함수는 단순한 구현이라 `giveFocus()`를 한 번만 시도합니다. 숨겨져 있거나 입력이 차단된 후보를 만나도 다음 후보를 찾지 않습니다. 별도의 탐색 순서가 필요하면 `ExFocusScope::move()`를 사용해주세요.

**Returns**

이동 후 실제로 포커스를 가진 위젯입니다. 이동할 수 없으면 기존 포커스가 유지되며 포커스가 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWindow::getFocused`](ExWindow.md#getfocused) · [`ExFocusScope::move`](ExFocusScope.md#move) · [예제](#examples)

## getFocused

`ExWindow`가 현재 포커스 대상으로 기록한 위젯을 조회합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getFocused() const noexcept;
```

**Library**

`libex2`

**Description**

저장된 포인터를 그대로 반환하며 표시 상태나 입력 가능 여부를 다시 검사하지 않습니다. `Ex_CbLostFocus` 콜백에서는 이전 대상을, `Ex_CbGotFocus` 콜백에서는 새 대상을 조회합니다. 포커스 변경이나 파괴가 가능한 콜백 뒤에는 다시 조회합니다.

**Returns**

현재 포커스를 가진 위젯의 비소유 포인터입니다. 포커스가 없으면 `nullptr`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExFocusScope::available`](ExFocusScope.md#available) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [예제](#examples)

## Examples

![숨긴 필드에는 포커스를 줄 수 없습니다. 표시하면 포커스가 이동하고 첫 렌더링에서만 present를 호출합니다.](img/ExWindow.svg)

검색 필드가 포커스를 받을 수 있는지 검사한 뒤 `ExWindow`의 포커스를 옮깁니다. 메모리 캔버스에 두 번 렌더링하고 화면에 전달할 영역이 있을 때만 `present`를 호출합니다.

```cpp
#include <extk2.h>
#include <cstdio>

bool focusSearchField(ExWindow& window, ExWidget& field) {
    if (!ExFocusScope::available(window, &field, Ex_FocusRender)) return false;
    return window.getFocused() == &field || window.giveFocus(&field) == &field;
}

void renderFrame(ExWindow& window, void (*present)(const ExRegion&)) {
    ExRegion painted;
    if (window.render(painted) != 0U) return;
    if (!painted.empty()) present(painted);
}

void present(const ExRegion& r) {
    std::printf("present=%d\n", r.n_boxes);
}

int main() {
    ExWindow window;
    window.init("search", 320, 200);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(320, 200)) return 1;
    ExWidget field;
    const ExRect bounds(8, 8, 160, 32);
    field.init(&window, "query", &bounds);
    field.setFlags(Ex_FocusRender);

    field.setVisible(false);
    std::printf("hidden=%d\n", focusSearchField(window, field));
    field.setVisible(true);
    std::printf("shown=%d\n", focusSearchField(window, field));

    renderFrame(window, present);
    renderFrame(window, present);
    window.destroy();
}
```

숨긴 필드는 `hidden=0`, 다시 표시한 필드는 `shown=1`을 출력합니다. `giveFocus()`는 요청 후 실제로 포커스를 가진 위젯을 반환하므로 대상과 같은지 비교합니다.

첫 프레임에서 `ExWindow` 전체가 갱신되어 `present=1`이 한 번 출력됩니다. 두 번째 프레임에서는 `painted`가 비어 있습니다. 실제 윈도우의 `flushFunc`에서도 이 조건으로 불필요한 화면 복사를 생략할 수 있습니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행)

**전체 화면 표시 요청과 핸들 확인**

다음 함수는 GUI 실행 환경에서 `init()`을 마친 `ExWindow`에 사용해주세요. 처음 호출하면 전체 화면으로 윈도우를 만들고, 기존 윈도우에 호출하면 같은 핸들이 유지되는지 확인합니다.

```cpp
#include <extk2.h>

bool requestFullScreen(ExWindow& window) {
    const auto previous = window.getHwnd();
    if (!window.showFullScreen()) return false;
    return window.isFullScreen() && (!previous || previous == window.getHwnd());
}
```

`requestFullScreen(window)`를 두 번 호출해보면 됩니다. 두 요청 모두 성공하면 두 번 모두 `true`를 반환하고 윈도우 핸들도 유지됩니다. X11에서 이 결과만으로 윈도우 관리자가 크기 변경을 완료했는지는 알 수 없습니다.

**파일을 연 뒤 제목 변경**

X11 또는 Windows에서 이미 표시한 윈도우에 `showFileTitle(window)`를 호출해주세요. 제목 표시줄에는 `한글 문서.xml`이 표시되며, 위젯 이름으로 `ExWindow`를 찾는 기존 코드도 계속 사용할 수 있습니다.

```cpp
#include <extk2.h>

bool showFileTitle(ExWindow& window) {
    return window.setTitle(u8"한글 문서.xml");
}
```

**형제 위젯 사이의 포커스 이동**

윈도우를 표시하지 않고 두 형제 위젯과 `ExWindow`의 수명을 확인합니다. 콜백 밖에서 실행해주세요.

```cpp
#include <extk2.h>

bool testSiblingFocus() {
    ExWindow* window = ExWindow::create("settings", 800, 480);
    ExWidget first, second;
    first.init(window, "first");
    second.init(window, "second");
    const bool moved = window->giveFocus(&first) == &first &&
                       window->moveFocus(Ex_DirDown) == &second;
    window->destroy();
    ExApp::collect();
    return moved;
}
```

`true`이면 두 번째 위젯으로 이동했습니다. `collect()`가 동적으로 만든 `ExWindow`를 해제합니다. 두 위젯은 함수가 끝날 때 소멸합니다.

**입력을 걸러 내고 갱신 메시지 처리하기**

윈도우를 표시하기 전에 `attach()`를 한 번 호출해주세요. 필터는 마우스 메시지를 막고 핸들러는 애플리케이션의 갱신 요청을 처리합니다.

```cpp
#include <extk2.h>

constexpr int32 refreshMessage = WM_APP + 1;

struct WindowActions {
    uint32 filter(ExWindow*, ExCbInfo* info) {
        const int32 id = info->exmsg->message;
        return id >= WM_MOUSEFIRST && id <= WM_MOUSELAST ? Ex_Break : Ex_Continue;
    }

    uint32 handle(ExWindow* window, ExCbInfo* info) {
        if (info->exmsg->message != refreshMessage) return Ex_Continue;
        window->damage();
        return Ex_Break;
    }

    void attach(ExWindow& window) {
        window.addFilter(this, &WindowActions::filter, 0U);
        window.addHandler(this, &WindowActions::handle);
    }

    void detach(ExWindow& window) {
        window.removeFilter(ExCallback(this, &WindowActions::filter));
        window.removeHandler(ExCallback(this, &WindowActions::handle));
    }
};
```

윈도우를 표시한 뒤 `ExPostMessage(ExMsg(window.getHwnd(), refreshMessage), window.lifetime())`가 성공하고 메시지가 전달되면 `damage()`가 다시 그리기를 요청합니다. `ExWindow`와 수신 객체가 유효한 동안 `detach()`로 두 등록을 해제해주세요.

**Linux에서 `ExWindow`에 화면 출력 함수 연결하기**

이 예제에서는 [AppGl](AppGl.md)의 Cairo 구성을 사용합니다. GNU Make로 `appdemo`를 빌드할 때는 `CONF_CAIRO=y`를 지정합니다. 예제를 직접 빌드할 때는 `-DCONF_CAIRO=1`을 지정하고 `appcommon/appgl.cpp`를 함께 컴파일한 뒤 Cairo와 FreeType을 링크해주세요. 출력용 Cairo 컨텍스트의 논리 크기는 초기화한 윈도우 캔버스와 같아야 합니다.

```cpp
#include <extk2.h>
#include <appgl.h>

struct ScreenOutput {
    cairo_t* out;

    void present(ExWindow* window, const ExRegion*) {
        ExRegion painted;
        if (window->render(painted) != 0U) return;
        if (painted.empty()) return;
        const auto image = AppGl::surface(window->canvas->fbo);
        if (cairo_surface_status(image.get()) != CAIRO_STATUS_SUCCESS) return;
        cairo_save(out);
        cairo_set_source_surface(out, image.get(), 0., 0.);
        cairo_paint(out);
        cairo_restore(out);
    }

    void attach(ExWindow& window) {
        window.flushFunc = ExFlushFunc(this, &ScreenOutput::present);
    }
};
```

`ScreenOutput screen{out};`으로 만들고 `screen.attach(window)`를 호출해주세요. 변경이 있는 프레임만 표면 전체를 복사합니다. 콜백을 사용하는 동안 `screen`과 출력 컨텍스트를 유지해주세요.

[x11/fullscreen.cpp](../../../../libex2/exux/tests/x11/fullscreen.cpp) · [screen.cpp](../../../../libex2/exux/tests/screen.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [페이지 처음](#exwindow-클래스) · [API 색인](README.md)
