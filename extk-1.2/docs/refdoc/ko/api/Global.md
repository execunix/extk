# 전역 함수와 상수

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/Global.md)

메시지를 게시하고 메인 이벤트 루프를 시작하거나 종료를 요청합니다.

[libex2/extk/exmessage.h](../../../../libex2/extk/exmessage.h) · [libex2/extk/exapp.h](../../../../libex2/extk/exapp.h) · [libex2/extk/exmessage.cpp](../../../../libex2/extk/exmessage.cpp) · [libex2/extk/exapp.cpp](../../../../libex2/extk/exapp.cpp) · [libex2/excu/exwatch.cpp](../../../../libex2/excu/exwatch.cpp) · [libex2/extk/exmodal.cpp](../../../../libex2/extk/exmodal.cpp)

[`onXeventSample`](#onxeventsample) · [`Ex_PtrCancelled`](#ex_ptrcancelled) · [`ExMainLoop`](#exmainloop) · [`ExQuitMainLoop`](#exquitmainloop) · [`ExPostMessage`](#expostmessage) · [`ExEmitMessage`](#exemitmessage) · [`ExEmitPtrMsg`](#exemitptrmsg) · [`PostMessage`](#postmessage) · [`ExPeekMessage`](#expeekmessage)

단조 시각은 [`ExGetTickCount()`](ExWatch.md#gettick)로 읽고 종료 비트는 [`ExIsHalt()`](ExCallback.md#excallbackret)로 검사합니다.

## onXeventSample

**Synopsis**

```cpp
#include <extk2.h>
#ifdef CONF_X11
uint32 onXeventSample(void* data, const epoll_event* ev);
#endif
```

**Arguments**

- `data`는 연결을 읽는 `ExWatch`의 주소입니다.
- `ev`는 X11 소켓의 준비 통지입니다. Xlib가 읽어 둔 입력을 처리할 때는 `nullptr`을 전달해주세요.

**Library**

`libex2` · Linux `CONF_X11=y` · Xlib

**Description**

[appdemo](../app/appdemo.md)는 `exWatchDisp`에 X11 연결을 한 번 등록합니다.
[등록 코드](../../../../appdemo/src/watch.cpp)와 [표시 코드](../../../../appdemo/src/lcdout.cpp)가 같은 콜백을 사용합니다.
Xlib가 소켓을 먼저 읽으면 추가 통지 없이도 대기열에 입력이 남을 수 있습니다. 윈도우를 표시하거나 화면을 전송한 후에도 콜백을 호출해주세요.
[ExHost](ExHost.md)와 appdemo2처럼 전용 리더를 둔 연결에는 중복 등록하지 말아주세요.

메시지는 대상 윈도우 ID를 유지합니다. `WM_KEYDOWN`과 `WM_KEYUP`의 `lParam`에는 `Ex_KeyModShift`, `Ex_KeyModCtrl`, `Ex_KeyModAlt`를 조합합니다.
XIM이 확정한 출력 가능한 문자마다 `WM_CHAR`를 보냅니다. 휠은 세로 `WM_MOUSEWHEEL`과 가로 `WM_MOUSEHWHEEL`을 구분합니다.
`pt`는 윈도우의 클라이언트 영역을 기준으로 한 좌표입니다. `wParam`의 상위 16비트를 부호 있는 정수로 읽으면 위쪽과 오른쪽은 +120, 아래쪽과 왼쪽은 −120입니다.
`WM_CLOSE` 필터가 `Ex_Break`를 반환하면 닫기 요청을 취소합니다. 실제로 파괴된 윈도우의 `DestroyNotify`는 취소할 수 없습니다.

**Returns**

일반 처리와 대상이 다른 통지는 `Ex_Continue`를 반환합니다. 연결의 `EPOLLERR` 또는 `EPOLLHUP`에서는 종료를 요청하고 `Ex_Halt`를 반환합니다.
메시지 큐가 가득 차면 그 입력의 남은 메시지를 보관했다가 다음 호출에서 먼저 게시합니다.

**Classification**

Linux X11의 단일 이벤트 리더에서 사용합니다. 윈도우 필터와 위젯 콜백은 GUI 스레드에서 실행합니다.

**See also**

[`ExApp::initX11`](ExApp.md#initx11) · [`ExApp::finiX11`](ExApp.md#finix11) · [ExPostMessage](#expostmessage) · [ExWindow::showWindow](ExWindow.md#showwindow) · [AppDemo 설계서](../../../../appdemo/SDD.md) · [예제](#examples)

## Ex_PtrCancelled

취소된 포인터 동작의 뗌 메시지를 표시하는 비트입니다.

**Synopsis**

```cpp
#include <extk2.h>

constexpr uint32 Ex_PtrCancelled = 1U;
```

**Library**

`libex2`

**Description**

입력 드라이버가 제스처를 취소할 때 뗌 메시지에 `msg.flag |= Ex_PtrCancelled`를 적용합니다. 누른 위젯이 있으면 `Ex_CbActivate`에 등록된 리스너로 `Ex_CbButRelease`를 전달합니다. 원래 버튼 위에서 떼도 최종 클릭인 `info->type == Ex_CbActivate` 이벤트는 생략합니다.

**Value**

`ExMsg::flag`에 쓰는 값 `1U`입니다.

**Classification**

이벤트 상수.

**See also**

[`ExPostMessage`](Global.md#expostmessage) · [`ExWindow::setCapture`](ExWindow.md#setcapture) · [예제](#examples)

## ExMainLoop

화면 이벤트 루프를 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

int32 ExMainLoop();
```

**Library**

`libex2`

**Description**

단일 스레드 GUI에서는 Main Watch가, [`ExApp::runGui()`](ExApp.md#rungui) 실행 중에는 별도 GUI 스레드의 워치가 `exWatchDisp`를 맡습니다. GUI를 담당하는 워치만 [모달 루프](ExWatch.md#beginmodal)에 진입할 수 있으며 `ExMainLoop()`도 깊이 한 단계를 사용합니다. 다른 워치에서 `guiloop()`을 직접 호출하면 메시지를 꺼내지 않고 `EXIT_FAILURE`를 반환합니다.

`runGui()`의 콜백은 이미 `exWatchDisp`를 잠근 상태입니다. 이 안에서 윈도우를 준비하고 `ExMainLoop()`를 호출합니다. 각 단계에서 정지나 모달 응답을 확인하고, 계속 실행할 때만 다음 단계로 넘어갑니다.

1. 메시지를 최대 64개 처리합니다. 일반 윈도우 메시지는 필터, 기본 처리, 핸들러 순으로 전달합니다. `WM_NULL`과 `WM_ExEvWake`는 꺼낸 뒤 건너뜁니다.
2. 만료된 타이머의 콜백을 최대 64회 실행합니다.
3. `ExApp::mainWnd`가 있으면 그 객체의 [`flush()`](ExWindow.md#flush)와 [`ExApp::collect()`](ExApp.md#collect)를 차례로 호출합니다. 다른 `ExWindow`는 앱에서 직접 갱신합니다.
4. 내부 큐에 항목이 남았으면 대기 시간 0으로 입출력을 확인합니다. 그 밖에는 다음 타이머까지 기다리되 메인 윈도우에서 프레임을 폐기했다면 [재시도 대기 시간](ExWindow.md#flush)을 넘기지 않습니다. 워치는 대기할 때 잠금을 풀고 콜백을 실행하기 전에 다시 잠급니다.

Windows에서는 내부 큐가 계속 차 있어도 여덟 번째 처리 기회마다 네이티브 큐를 먼저 확인합니다. `PeekMessageW()`, `DispatchMessageW()`와 `DefWindowProcW()`가 윈도우 이동이나 크기 조절을 처리하는 동안에는 `exWatchDisp`의 잠금을 유지합니다.

`WM_QUIT`를 받거나 콜백이 `Ex_Halt`를 반환하면 워치가 정지합니다. 이 상태에서 다시 진입하면 이벤트를 처리하지 않고 돌아옵니다.

**Returns**

메인 루프에서 직접 처리한 `WM_QUIT`의 `wParam`을 `int32`로 반환합니다. 일반적인 종료 요청은 `EXIT_SUCCESS`이며 콜백의 `Ex_Halt`로 끝나면 `0`을 반환합니다. 워치가 이미 정지했거나 모달 깊이 한도를 초과해 [루프를 등록](ExWatch.md#beginmodal)할 수 없으면 `EXIT_FAILURE`를 반환합니다.

**Classification**

이벤트 루프. GUI 스레드에서 사용합니다.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExApp::collect`](ExApp.md#collect) · [`ExQuitMainLoop`](Global.md#exquitmainloop) · [`ExWatch::runModal`](ExWatch.md#beginmodal) · [`ExWindow::flush`](ExWindow.md#flush) · [예제](#examples)

## ExQuitMainLoop

메인 이벤트 루프에 종료를 요청합니다.

**Synopsis**

```cpp
#include <extk2.h>

void ExQuitMainLoop();
```

**Library**

`libex2`

**Description**

[`ExApp::runGui()`](ExApp.md#rungui) 실행 중에는 `WM_QUIT`를 게시하지 않고 [`exWatchDisp->setHalt()`](ExWatch.md#sethalt)로 GUI 루프와 그 안의 모달 루프에 정지를 요청합니다. Main Watch에서도 호출할 수 있습니다. 통신 큐와 메시지 큐가 가득 차도 대기를 깨우며, 실행 중인 콜백은 반환할 때까지 계속됩니다.

단일 스레드 GUI에서는 GUI 스레드에서 호출해주세요. Windows에서는 `PostQuitMessage(EXIT_SUCCESS)`로 `WM_QUIT`를 게시합니다. Linux에서는 `ExEmitMessage(WM_QUIT, EXIT_SUCCESS)`로 내부 큐에 게시합니다. 큐가 가득 차서 게시에 실패하면 `exWatchDisp->setHalt()`로 정지를 요청합니다.

**Returns**

반환값이 없습니다.

**Classification**

이벤트 루프. 두 스레드 구성에서는 MainThread와 GUI Thread에서 호출할 수 있습니다.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`ExEmitMessage`](Global.md#exemitmessage) · [예제](#examples)

## ExPostMessage

완성한 메시지를 GUI 큐에 복사하고 필요하면 `exWatchDisp`를 깨웁니다. [ExApp::runGui()](ExApp.md#rungui)를 실행하는 동안 `exWatchDisp`는 GUI 스레드의 워치를 가리킵니다.

**Synopsis**

```cpp
#include <extk2.h>

bool ExPostMessage(const ExMsg& em, bool mergeMoves = false);

bool ExPostMessage(const ExMsg& em, const ExWeakLife& receiver);
```

**Arguments**

- `em` — 복사해서 게시할 완성된 메시지입니다. 포인터가 가리키는 데이터는 복사하지 않으므로 사용이 끝날 때까지 호출자가 수명을 유지합니다.
- `mergeMoves` — `true`이면 조건이 맞는 연속된 `WM_MOUSEMOVE`를 병합합니다. 기본값은 `false`입니다.
- `receiver` — GUI 스레드에서 미리 받아 둔 수신자의 수명 토큰입니다. 수신 객체를 소유하지 않으며 메시지의 대상 윈도우를 지정하지 않습니다.

**Library**

`libex2`

**Description**

`exWatchDisp`가 유효한 동안 작업 스레드에서도 호출할 수 있습니다. 수신자 토큰을 넘기면 이동을 병합하지 않습니다. 토큰이 나중에 만료되면 큐에서 메시지를 꺼낼 때 건너뜁니다. 중간 이동을 보존해야 하는 드래그나 입력 재생에는 병합을 끕니다.

큐가 비워질 때까지 연속 게시와 이동 병합은 알림 하나를 공유합니다. 사용자 정의 루프에서는 다시 대기하기 전에 메시지를 모두 꺼냅니다. 기본 루프는 한 번에 최대 64건을 처리하고 처리 한도에 도달하면 다시 알립니다.

Windows에서도 내부 큐는 `pt`와 `flag`를 포함한 메시지를 그대로 전달합니다. 키를 재생할 때는 문자 입력에 해당하는 `WM_CHAR`도 별도로 게시해주세요. 네이티브 키 입력에만 `TranslateMessage()`를 적용합니다.

Windows의 네이티브 `WM_CHAR`에서 UTF-16 서로게이트 쌍은 윈도우별로 합쳐 필터와 핸들러에 유니코드 코드 포인트 하나로 전달합니다. 짝이 없는 하위 서로게이트는 `U+FFFD`로 바꾸며 포커스를 잃으면 대기 중인 상위 서로게이트를 버립니다. 직접 게시할 때는 `wParam`에 코드 포인트를 넣어주세요.

병합하려면 큐 끝의 메시지와 새 메시지 모두 병합을 허용한 `WM_MOUSEMOVE`여야 합니다. 양쪽 모두 수명 토큰, `data`, `collector`가 없고 `hwnd`, `emitter`, `wParam`, `flag`가 같아야 합니다. 이 경우 큐가 가득 차도 마지막 항목을 새 메시지 전체로 교체합니다. 대상 핸들과 수명 토큰은 작업 스레드를 시작하기 전에 GUI 스레드에서 얻어주세요.

**Returns**

`exWatchDisp`가 없거나 수신자 토큰이 이미 만료되었거나 큐에 추가할 수도 병합할 수도 없으면 `false`입니다. 큐가 새 메시지를 받거나 마지막 이동을 교체하면 `true`입니다. 이후 수신자가 사라지면 콜백은 실행되지 않을 수 있습니다.

게시가 끝난 뒤 워치를 깨우지 못해도 이미 저장한 메시지는 큐에 남고 `true`를 반환합니다. Linux의 `EAGAIN`은 깨우기가 이미 대기 중인 것으로 처리합니다. 그 밖의 깨우기 실패는 워치에 종료를 요청하므로 같은 메시지를 중복 게시하지 않습니다.

**Classification**

메시지 게시. `exWatchDisp`가 유효한 동안 작업 스레드에서도 호출할 수 있습니다.

**See also**

[`PostMessage`](Global.md#postmessage) · [`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [`ExEmitMessage`](Global.md#exemitmessage) · [예제](#examples)

## ExEmitMessage

완성한 메시지나 메시지 번호와 인자를 전역 GUI 큐에 게시합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool ExEmitMessage(const ExMsg& em);

bool ExEmitMessage(int32 message, uint32 wParam, int64 lParam = 0LL);
```

**Arguments**

- `em` — 복사할 메시지입니다. 포인터가 가리키는 데이터의 수명은 호출자가 관리합니다.
- `message`는 메인 윈도우로 전달할 메시지 번호입니다. 이 오버로드는 윈도우 핸들을 `None`으로 설정합니다.
- `wParam`은 메시지별 의미를 갖는 32비트 부호 없는 인자입니다.
- `lParam`은 메시지별 의미를 갖는 64비트 부호 있는 인자입니다. 기본값은 `0`입니다.

**Library**

`libex2`

**Description**

이동 병합과 수명 검사 없이 `ExPostMessage()`로 게시합니다.

일반 메시지의 `hwnd`가 `None`이면 전달 시점의 `ExApp::mainWnd`를 사용합니다. 등록된 메인 윈도우 핸들이 없으면 윈도우로 전달되지 않습니다. 앱 전용 메시지 번호는 `WM_APP + 1`처럼 기존 번호와 겹치지 않게 정해주세요. 갱신이 잦으면 256칸 큐가 찰 수 있습니다. 최신 값을 별도로 동기화해 보관하고 처리 대기 중인 알림을 하나만 유지해주세요.

**Returns**

게시하면 `true`, `exWatchDisp`가 없거나 큐에 빈칸이 없으면 `false`입니다.

**Classification**

메시지 게시. `exWatchDisp`가 유효한 동안 작업 스레드에서도 호출할 수 있습니다.

**See also**

[`ExPostMessage`](Global.md#expostmessage) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [예제](#examples)

## ExEmitPtrMsg

메인 윈도우에 포인터 위치와 그 입력의 보조 키 상태를 함께 전달합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y);

bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers);
```

**Arguments**

- `message` — 포인터 누름, 뗌 또는 이동 메시지 번호입니다.
- `pt_x` — 윈도우 기준 가로 픽셀 좌표입니다.
- `pt_y` — 윈도우 기준 세로 픽셀 좌표입니다.
- `pointerModifiers` — `Ex_PtrModShift`와 `Ex_PtrModCtrl`을 비트 OR로 조합합니다. 3인자 형식은 0을 사용합니다.

**Library**

`libex2`

**Description**

`pt`와 `lParam`에 좌표를 기록하고 `wParam`에 보조 키를 넣습니다. 취소 여부는 별도로 `ExMsg::flag`의 `Ex_PtrCancelled`로 표시합니다.

터치 입력이나 포인터 동작을 재생할 때 `WM_MOUSEMOVE`, `WM_LBUTTONDOWN`, `WM_LBUTTONUP`을 순서대로 게시합니다. `lParam`에는 `MAKELPARAM(pt_x, pt_y)`, `time`에는 `ExGetTickCount() / 1000U`의 하위 32비트가 들어갑니다. 오른쪽·가운데 버튼 메시지는 기본 위젯 입력 처리로 전달되지 않으므로 윈도우 필터나 핸들러에서 받아주세요.

**Returns**

게시하면 `true`, `exWatchDisp`가 없거나 큐에 빈칸이 없으면 `false`입니다.

**Classification**

메시지 게시. `exWatchDisp`가 유효한 동안 작업 스레드에서도 호출할 수 있습니다.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExEmitMessage`](Global.md#exemitmessage) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [예제](#examples)

## PostMessage

Linux에서 지정한 윈도우로 보낼 메시지를 비동기로 게시합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef __linux__
bool PostMessage(HWND hwnd, int32 message, uint32 wparam = 0U, int64 lparam = 0LL);
#endif
```

**Arguments**

- `hwnd` — 수신 윈도우 핸들입니다. `None`이면 일반 메시지를 전달할 때 메인 윈도우를 사용합니다.
- `message` — 게시할 메시지 번호입니다.
- `wparam`, `lparam` — 메시지에 담을 부호 없는 32비트 값과 부호 있는 64비트 값입니다. 둘 다 기본값은 `0`입니다.

**Library**

`libex2`

**Description**

Linux에서는 `ExMsg(hwnd, message, wparam, lparam)`을 만들어 `ExPostMessage()`로 복사하고 즉시 돌아옵니다. 이동 병합과 수명 검사는 사용하지 않습니다. 윈도우 파괴 시 대기 중인 메시지를 취소하려면 `ExPostMessage()`에 수신자 수명 토큰을 넘겨주세요.

Windows의 `PostMessage()`는 운영체제 API이며 네이티브 큐에 게시합니다. 두 플랫폼에서 같은 내부 큐 동작이 필요하면 `ExPostMessage()`를 사용해주세요.

**Returns**

Linux에서 큐에 넣으면 `true`입니다. `exWatchDisp`가 없거나 큐가 가득 차면 `false`입니다. 게시한 메시지가 처리될 때까지 기다리지 않습니다.

**Classification**

메시지 게시. `exWatchDisp`가 유효한 동안 작업 스레드에서도 호출할 수 있습니다.

**See also**

[`ExWindow::getHwnd`](ExWindow.md#gethwnd) · [`ExApp::mainWnd`](ExApp.md#mainwnd) · [`ExPostMessage`](Global.md#expostmessage) · [`ExPeekMessage`](Global.md#expeekmessage) · [예제](#examples)

## ExPeekMessage

기다리지 않고 다음 메시지 하나를 큐에서 제거해 가져옵니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
bool ExPeekMessage(MSG& msg);
#endif
#ifdef __linux__
bool ExPeekMessage(ExMsg& em);
#endif
```

**Arguments**

- `msg` — Windows에서 결과를 받을 `MSG` 객체입니다.
- `em` — Linux에서 결과를 받을 `ExMsg` 객체입니다.

**Library**

`libex2`

**Description**

사용자 정의 루프에서만 직접 호출해주세요. 내부 큐에서 수신자 토큰이 만료된 항목은 건너뜁니다. 꺼낸 메시지는 자동으로 윈도우에 전달되지 않습니다. 꺼낸 메시지가 `WM_QUIT`인지 확인해주세요. [`ExQuitMainLoop()`](#exquitmainloop)는 메시지 없이도 정지를 요청할 수 있으므로 다시 대기하기 전에 `ExIsHalt(exWatchDisp->getHalt())`도 확인해주세요. 제거하지 않고 내부 큐를 살피려면 `exMsgList.seekMessage(copy)`를, 번호 범위로 제거하려면 `exMsgList.filter()`를 사용해주세요. 다시 대기하기 전에 큐를 비웁니다.

Windows에서는 내부 메시지의 `hwnd`, `message`, `wParam`, `lParam`, `time`, `pt`를 복사합니다. `None`은 메인 윈도우가 있으면 그 핸들로 바뀌며 `ExMsg::flag` 등은 보존되지 않습니다. 내부 큐가 비면 `exWatchDisp`의 잠금을 유지한 채 `PeekMessageW(..., PM_REMOVE)`를 호출합니다. 이 호출이 반환되기 전에 같은 GUI 스레드에서 윈도우 프로시저가 실행될 수 있습니다.

**Returns**

메시지를 꺼내면 `true`, 메시지가 없으면 `false`입니다.

**Classification**

메시지 처리. GUI 스레드에서 `exWatchDisp`를 잠근 상태로 호출해주세요.

**See also**

[`ExMainLoop`](Global.md#exmainloop) · [`PostMessage`](Global.md#postmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [예제](#examples)

## Examples

`ExApp::initX11()` 호출과 `exWatchDisp` 초기화를 모두 마친 뒤 `registerReader()`를 한 번 호출해주세요.

```cpp
#include <extk2.h>

#ifdef CONF_X11
bool registerReader(ExWatch& gui)
{
    Display* const display = ExApp::x11.display;
    static ExCallback reader(+[](void*, ExWatch* watch, const epoll_event* ev) -> uint32 {
        return onXeventSample(watch, ev);
    }, static_cast<void*>(nullptr));
    if (!display || !gui.ioAdd(reader, ConnectionNumber(display)))
        return false;
    (void)onXeventSample(&gui, nullptr);
    return true;
}
#endif
```

![작업 스레드가 진행률 25를 게시합니다. GUI 스레드에서 ExWindow가 여전히 유효할 때만 메시지를 처리합니다.](img/Global.svg)

작업 스레드가 진행률을 보내고 GUI 스레드가 `ExWindow`를 갱신합니다. `ProgressWindow`를 초기화하고 `showWindow()`가 성공한 뒤 GUI 스레드에서 `auto target = window.connectProgress()`를 한 번 호출합니다. 작업 스레드에는 `target`을 값으로 복사해 전달합니다.

```cpp
#include <extk2.h>
#include <cstdio>

constexpr uint32 progressCommand = 1001U;

struct ProgressTarget {
    HWND hwnd;
    ExWeakLife life;

    bool post(uint32 percent) const {
        if (hwnd == None || percent > 100) return false;
        ExMsg msg(hwnd, WM_COMMAND, progressCommand, percent);
        return ExPostMessage(msg, life);
    }
};

struct ProgressWindow : ExWindow {
    uint32 percent = 0;

    ProgressTarget connectProgress() {
        addFilter(this, &ProgressWindow::onProgress);
        return {getHwnd(), lifetime()};
    }

    uint32 onProgress(ExWindow*, ExCbInfo* info) {
        const ExMsg* msg = info->exmsg;
        if (!msg || msg->message != WM_COMMAND || msg->wParam != progressCommand)
            return Ex_Continue;
        if (msg->lParam >= 0 && msg->lParam <= 100) {
            percent = static_cast<uint32>(msg->lParam);
            std::printf("progress=%u%%\n", percent);
            damage();
        }
        return Ex_Break;
    }
};
```

작업 스레드에서 `target.post(25)`를 호출하면 GUI가 메시지를 처리할 때 `progress=25%`를 출력하고 다시 그리기를 요청합니다. `target.post(101)`은 큐에 넣기 전에 `false`를 반환합니다.

`post()`가 `true`를 반환해도 수신 전에 `ExWindow`가 파괴되면 큐가 메시지를 건너뜁니다. 작업 스레드에서 반환값을 확인하고 GUI 이벤트 루프가 종료되기 전에 게시 작업을 마칩니다.

**Linux에서 게시한 메시지를 직접 꺼내기**

다른 생산자가 없고 큐가 비어 있는 테스트에서만 실행해주세요. `exWatchDisp`를 초기화하고 잠근 뒤 메인 루프에 들어가기 전에 호출합니다.

```cpp
#include <extk2.h>

#ifdef __linux__
bool testQueueCopy() {
    constexpr int32 request = WM_APP + 2;
    if (!PostMessage(None, request, 7U, 42LL)) return false;
    ExMsg copy(None);
    if (!ExPeekMessage(copy)) return false;
    return copy.message == request && copy.wParam == 7U &&
           copy.lParam == 42LL && !ExPeekMessage(copy);
}
#endif
```

첫 호출에서 인자를 복사하고 두 번째 호출에서 빈 큐를 확인하면 `true`입니다. 테스트가 꺼낸 메시지는 윈도우로 전달되지 않습니다.

**포인터 이동과 앱 알림 게시하기**

메인 윈도우를 등록한 뒤 입력 장치에서 얻은 좌표를 보냅니다.

```cpp
#include <extk2.h>

bool postSample(int32 x, int32 y, uint32 sequence) {
    if (!ExEmitPtrMsg(WM_MOUSEMOVE, x, y, Ex_PtrModShift)) return false;
    return ExEmitMessage(WM_APP + 3, sequence);
}
```

`true`이면 두 메시지를 모두 게시했습니다. 두 번째 게시가 실패해도 앞선 이동은 큐에 남거나 이미 처리됐을 수 있습니다.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [dialog.cpp](../../../../libex2/exux/tests/dialog.cpp) · [페이지 처음](#전역-함수와-상수) · [API 색인](README.md)
