# ExHost 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExHost.md)

데스크톱 윈도우를 열고 편집기에 키 입력과 조합 이벤트를 전달합니다. 디스플레이 없이 렌더링하려면 `Headless`를 선택해주세요.

[libex2/exux/exhost.h](../../../../libex2/exux/exhost.h) · [libex2/exux/exhost.cpp](../../../../libex2/exux/exhost.cpp)

[`init`](#init) · [`open`](#open) · [`renderPng`](#renderpng) · [`dispatchKey`](#dispatchkey) · [`dispatchTextInput`](#dispatchtextinput) · [`입력 게이트`](#입력-게이트) · [`onX11Event`](#onx11event) · [`runGui`](#rungui) · [`run`](#run)

## init

**Synopsis**

```cpp
#include <exhost.h>

static void init(ExWatch* watch, int argc, char* argv[]);
```

**Arguments**

- `watch` — 메인 스레드에 등록할 Main Watch입니다. `nullptr`이면 기본 워치를 사용합니다.
- `argc`, `argv` — `main()`의 인자 수와 인자 배열입니다. Linux에서는 종료할 때까지 배열과 문자열을 유지해주세요.

**Library**

`libexux` → `libex2`

**Description**

운영체제에 맞는 인자로 [`ExApp::init()`](ExApp.md#init)을 호출합니다. Linux에서는 `argc`와 `argv`를 전달합니다. Windows에서는 두 인자를 무시하고 `GetCommandLineW()`로 얻은 명령줄을 UTF-8로 변환해 모듈 핸들과 함께 전달합니다.

[`ExHost(argc, argv)`](#open)가 이 함수를 호출한 뒤 Main Watch를 초기화합니다. 이 생성자를 사용하면 `ExHost::init()`을 따로 호출하지 않습니다. 앱에서 직접 호출할 때는 등록한 워치의 [`init()`](ExWatch.md#init)도 호출해주세요.

**Returns**

반환값이 없습니다. 프로세스 초기화에 실패하면 `ExApp::init()`이 프로세스를 중단합니다.

**Classification**

`ExHost`의 정적 멤버 함수입니다. 메인 스레드에서 한 번 호출합니다.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExHost::open`](#open) · [`ExWatch::init`](ExWatch.md#init) · [예제](#examples)

## open

**Synopsis**

```cpp
#include <exhost.h>

ExHost(int argc, char* argv[]);
ExHost();
virtual ~ExHost();
enum Flags : uint32 { Resizable = 1U, Headless = 2U };
bool open(const std::string& title, int32 w, int32 h, uint32 flags = 0U);
ExWindow* window() const noexcept;
bool hasDisplay() const noexcept;
std::string displayName() const;
void setTitle(const std::string& title);
void setBackdrop(uint32 argb);
uint32 getBackdrop() const noexcept;
```

**Arguments**

`argc`와 `argv`는 프로그램 인자입니다. `title`은 널 문자가 없는 UTF-8 제목이며 `w`와 `h`는 양수인 픽셀 크기입니다. `flags`는 윈도우 동작을, `argb`는 배경색을 지정합니다.

**Library**

`libexux` → `libex2`

**Description**

`ExHost(argc, argv)`는 [`ExHost::init()`](#init)을 호출한 뒤 Main Watch를 초기화합니다. 이미 초기화한 앱이나 [`runGui()`](#rungui)의 콜백에서는 기본 생성자를 사용해주세요. X11과 Windows에서는 `Resizable`로 윈도우 크기 변경을 허용합니다. fb0 구성에서는 `Headless`가 필요합니다. 화면이 있는 윈도우의 제목은 [ExWindow::setTitle()](ExWindow.md#settitle)로 전달합니다.

열기 전에 `setBackdrop()`으로 배경색을 지정할 수 있습니다. 열린 뒤에 배경색을 바꾸면 전체 영역을 다시 그리도록 요청합니다. 같은 색을 지정하면 다시 그리지 않습니다.

`setBackdrop()`의 기본 배경색은 `0xFF101010`입니다. [배경 그리기](../../../../libex2/exux/exhost_p.h)는 저장한 색의 RGB 성분을 사용하며 불투명하게 채웁니다. `Headless`에서도 `window()`로 `ExWindow`에 접근할 수 있으며 `hasDisplay()`는 `false`, `displayName()`은 빈 문자열입니다.

**Returns**

`open()`은 성공하면 `true`를 반환합니다. 이미 열려 있거나 인자 또는 윈도우 초기화에 문제가 있으면 `false`를 반환합니다. `window()`는 호스트 소유의 `ExWindow` 또는 `nullptr`을 반환합니다. 나머지 조회 함수는 디스플레이 사용 여부, 이름 또는 배경색을 반환합니다.

**Classification**

`ExHost(argc, argv)`는 메인 스레드에서 한 번만 호출해주세요. 윈도우는 GUI 스레드에서 열고, 헤드리스 작업은 호스트를 만든 스레드에서 실행해주세요.

**See also**

[`renderPng`](#renderpng) · [`run`](#run) · [예제](#examples)

## renderPng

**Synopsis**

```cpp
#include <exhost.h>

bool resizeHeadless(int32 w, int32 h);
bool renderPng(const std::string& path);
ExGateOf<ExHost, ExHostSize> onResize;
```

**Arguments**

`w`와 `h`는 새 크기이고 `path`는 UTF-8 출력 경로입니다.

**Library**

`libexux` → `libex2`

**Description**

EXGL 단독 구성에서 PNG를 읽거나 저장하려면 `CONF_IMM_PNG=y`로 빌드합니다.

`Headless`로 열고 위젯을 배치한 뒤 `renderPng()`를 호출해주세요. 실제 크기가 바뀌면 [`onResize`](#입력-게이트)에 연결한 수신자를 새 크기와 함께 호출합니다. PNG는 현재 표시 영역의 크기로 저장합니다.

크기 변경으로 캔버스를 다시 할당해도 앱이 연결한 `ExCanvas::dc` 포인터는 유지됩니다. 앱에서 이 포인터가 가리키는 객체의 수명을 관리합니다.

현재 크기로 `resizeHeadless()`를 호출하면 이 수신자를 호출하지 않고 `true`를 반환합니다. `renderPng()`는 [`ExWindow::render()`](ExWindow.md#render)를 직접 호출해 변경 영역을 그린 다음 윈도우 크기만큼 잘라 저장합니다. [`onFrame`](#입력-게이트)을 호출하지 않으므로 이미지에 반영할 상태는 `renderPng()`를 호출하기 전에 갱신해주세요. 빈 경로, 잘못된 UTF-8이나 NUL이 포함된 경로는 거부합니다. 저장하기 전에 상위 디렉터리를 만들어주세요. [게임 초기 화면 저장](../app/apptetris.md#x-서버-없이-초기-화면-저장하기)에서 실제 사용 예를 확인할 수 있습니다.

**Returns**

두 함수는 성공하면 `true`를 반환합니다. 헤드리스 `ExWindow`가 열려 있지 않거나 크기 변경 또는 저장에 실패하면 `false`를 반환합니다. `renderPng()`는 렌더링에 실패하면 출력 파일을 열기 전에 `false`를 반환하므로 기존 파일이 유지됩니다. 다시 호출하면 화면 전체를 다시 그립니다.

**Classification**

헤드리스 호스트를 만든 스레드에서 호출해주세요. 별도 GUI 스레드는 필요하지 않습니다.

**See also**

[`open`](#open) · [`buttons.cpp`](README.md#examples) · [예제](#examples)

## dispatchKey

**Synopsis**

```cpp
#include <exhost.h>

bool dispatchKey(const ExKey& key);
static bool dispatchKeyTo(ExWidget& boundary, const ExKey& key);
ExGateOf<ExHost, ExHostKey> onKey;
```

**Arguments**

`key.code`에는 `ExKeyCode`를, `key.mods`에는 `ExModShift`, `ExModCtrl`과 `ExModAlt`의 조합을 사용합니다. `boundary`는 입력 범위의 루트입니다.

**Library**

`libexux` → `libex2`

**Description**

[`onKey`](#입력-게이트)에 연결한 수신자가 `consumed`를 설정하면 전달을 끝냅니다. 단축키는 `key.ch`로 판별해주세요. `Char`의 `key.text`는 여러 글자일 수 있는 확정 UTF-8 문자열입니다. 직접 삽입했다면 `consumed`를 설정해 중복 입력을 막아주세요. 기본 처리는 입력 대상에 문자열을 전달하고 탐색 키를 포커스 범위 안에서 처리합니다. `dispatchKeyTo()`는 호스트 게이트를 거치지 않습니다.

X11에서는 포인터 입력으로 포커스를 옮긴 뒤에 이어지는 키 입력을 전달합니다. 메시지 큐가 가득 차면 호스트가 포인터 메시지를 보관했다가 빈자리가 생기면 다시 넣습니다.

활성 [대화상자](ExDialog.md#active)가 있으면 `dispatchKeyTo()`는 `boundary` 대신 그 대화상자 안에서 포커스를 찾습니다. `Ctrl+A`는 포커스가 있는 [ExTextField](ExTextField.md) 또는 [ExTextEditor](ExTextEditor.md)의 전체 내용을 선택합니다. 대화상자가 없을 때 Tab과 Shift+Tab은 포커스를 옮기고 Enter와 Space는 포커스가 있는 위젯을 활성화합니다. 위젯이 먼저 처리한 키는 다시 실행하지 않습니다.

[ExTextEditor](ExTextEditor.md)에 포커스가 있으면 편집기가 방향키, 들여쓰기, 실행 취소와 클립보드 명령을 처리합니다. `onButton`이 연결되지 않았을 때는 포인터 아래 편집기가 휠을 받아 세 줄씩 이동합니다. [ExTextField](ExTextField.md#movecaret)도 `Ctrl+C`, `Ctrl+X`와 `Ctrl+V`를 처리합니다.

**Returns**

이벤트를 처리하면 `true`를 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`dispatchTextInput`](#dispatchtextinput) · [`ExFocusScope`](ExFocusScope.md) · [예제](#examples)

## dispatchTextInput

**Synopsis**

```cpp
#include <exhost.h>

bool dispatchTextInput(const ExTextInput& input);
static bool dispatchTextInputTo(ExWidget& boundary, const ExTextInput& input);
std::function<ExTextInputTarget*()> textTarget;
```

**Arguments**

`input`은 [조합 이벤트](ExTextInput.md)입니다. `boundary`는 입력 대상 탐색을 시작할 루트입니다.

**Library**

`libexux` → `libex2`

**Description**

포커스와 별도로 텍스트를 받는 편집기는 `textTarget`에서 반환해주세요. `nullptr`을 반환하면 기본 포커스 대상으로 전달합니다. 사용자 지정 대상이 이벤트를 거부하면 다른 곳에 다시 전달하지 않습니다. `dispatchTextInputTo()`는 활성 대화상자 또는 지정한 범위에서 포커스 대상을 찾습니다.

**Returns**

입력 대상이 이벤트를 처리하면 `true`를 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExTextInputTarget`](ExTextInput.md#extextinputtarget) · [`ExTextField`](ExTextField.md) · [예제](#examples)

## 입력 게이트

키, 마우스 버튼, 닫기 요청, 프레임, 크기 변경을 받을 수신자를 연결합니다.

**Synopsis**

```cpp
#include <exhost.h>

struct ExHostKey    { const ExKey& key; bool consumed; };
struct ExHostButton { int button; int32 x; int32 y; };
struct ExHostPoint  { int32 x; int32 y; };
struct ExHostClose  { bool allow; };
struct ExHostFrame  {};
struct ExHostSize   { int32 width; int32 height; };

ExGateOf<ExHost, ExHostKey> onKey;
ExGateOf<ExHost, ExHostButton> onButton;
ExGateOf<ExHost, ExHostPoint> onPointerDown;
ExGateOf<ExHost, ExHostClose> onCloseRequest;
ExGateOf<ExHost, ExHostFrame> onFrame;
ExGateOf<ExHost, ExHostSize> onResize;
ExWeakLife lifetime() const;
```

**Library**

`libexux` → `libex2`

**Description**

각 게이트는 수신자가 하나인 [ExGateOf](ExGate.md#exgateof)입니다. 멤버 함수를 연결하거나, 람다를 그 람다가 쓰는 대상의 수명에 묶어 연결해주세요. 그 수명이 끝나면 연결도 끝나므로 호스트가 이미 소멸한 뷰를 호출하지 않습니다. 수신자는 호스트와 인자를 받고, 결과는 출력 필드에 씁니다.

```cpp
host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) {
    e->consumed = view.key(e->key);
});
```

- `onKey`는 모든 키를 가장 먼저 받습니다. `consumed`를 설정하면 전달을 끝냅니다. 키 전달 순서는 [dispatchKey](#dispatchkey)에서 확인하면 됩니다.
- `onButton`을 연결하면 가운데 버튼(2), 오른쪽 버튼(3), 휠 위·아래(4·5) 입력을 받습니다. 연결하지 않으면 현재 입력 범위 안에서 포인터 아래의 [ExTextEditor](ExTextEditor.md)가 휠 한 칸에 세 줄씩 스크롤합니다. 모달 대화상자가 열려 있으면 그 안의 편집기만 반응합니다.
- `onPointerDown`은 왼쪽 버튼 누름을 전달하기 전에 실행됩니다.
- `onCloseRequest`는 윈도우 관리자가 윈도우를 닫으려 할 때 실행됩니다. `allow`를 `false`로 설정하면 윈도우가 열린 채 남습니다.
- [`ExWindow::flush()`](ExWindow.md#flush)가 호출되면 호스트의 [`onFlushHost()`](../../../../libex2/exux/exhost_p.h)가 `platPresent()`를 호출하기 전에 `onFrame`을 실행합니다. [`renderPng()`](#renderpng)는 이 게이트를 거치지 않습니다.
- `onResize`는 캔버스 크기가 바뀐 뒤 새 크기와 함께 실행됩니다.

`lifetime()`은 호스트가 소멸하면 끝납니다. 호스트나 호스트보다 오래 사는 대상만 쓰는 람다는 이 수명에 묶어주세요. [block()](ExGate.md#block)으로 연결을 유지한 채 게이트를 잠시 막을 수 있습니다.

**Returns**

`lifetime()`은 호스트가 소멸하면 만료되는 토큰을 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExGate`](ExGate.md) · [`dispatchKey`](#dispatchkey) · [`renderPng`](#renderpng)

## onX11Event

**Synopsis**

```cpp
#include <exhost.h>

virtual bool onX11Event(const void* event);
```

**Arguments**

`event`는 호출 중에만 유효한 `const XEvent*`입니다. 호출이 끝난 뒤에도 필요한 값은 미리 복사합니다.

**Library**

`libexux` → `libex2`

**Description**

[X11 백엔드](../../../../libex2/exux/exhost_x11.cpp)는 `XNextEvent()`로 이벤트를 꺼낸 직후, [XIM 필터](ExTextInput.md#character)와 호스트의 기본 처리에 앞서 이 보호 가상 함수를 호출합니다. 키와 마우스 버튼의 누름과 뗌, 포인터 이동과 진입·이탈 등을 원본 이벤트로 구분할 때 `ExHost` 파생 클래스에서 재정의합니다. 조합 입력과 [키 전달](#dispatchkey)을 계속하려면 관찰한 이벤트에 `false`를 반환합니다.

Windows와 디스플레이가 없는 구성에서는 호출하지 않습니다.

**Returns**

`true`를 반환하면 호스트가 그 이벤트의 후속 처리를 건너뜁니다. 기본 구현은 `false`를 반환합니다.

**Classification**

보호 가상 함수. X11의 GUI 스레드에서 실행됩니다.

**See also**

[`ExHost::dispatchKey`](#dispatchkey) · [`ExInputMethod`](ExTextInput.md#exinputmethod) · [예제](#examples)

## runGui

**Synopsis**

```cpp
#include <exhost.h>

static int runGui(std::function<int()> entry);
```

**Arguments**

`entry`는 GUI 스레드에서 호스트를 만들고 윈도우를 열어 이벤트 루프를 실행한 뒤 종료 코드를 반환하는 함수입니다.

**Library**

`libexux` → `libex2`

**Description**

메인 스레드에서 `ExHost app(argc, argv)`로 초기화하고 `ExHost::runGui(entry)`를 호출합니다. Main Watch는 공통 입출력을 처리합니다. [`ExApp::runGui()`](ExApp.md#rungui)는 별도 GUI 스레드에서 그 스레드의 `ExWatch`를 잠근 상태로 `entry`를 호출합니다.

`entry` 안에서 `ExHost host;`로 호스트를 만들고 `open()`과 [`run()`](#run)을 호출해주세요. 윈도우의 입력, 그리기와 타이머는 GUI 스레드에서 처리합니다. `entry`가 끝나기 전에 윈도우와 위젯을 정리해주세요. 이어서 `runGui()`가 GUI 스레드에서 공유 리소스를 해제합니다. 메인 스레드는 GUI 스레드가 끝난 뒤 `app.finish(rc)`로 프로세스를 종료합니다.

**Returns**

GUI 스레드가 끝나면 `entry`의 반환값을 돌려줍니다. `entry`가 비어 있거나 호출 조건을 충족하지 못하거나 GUI 스레드의 `ExWatch`를 시작할 수 없으면 `EXIT_FAILURE`를 반환합니다. `entry`에서 발생한 예외는 GUI 스레드가 끝난 뒤 메인 스레드에서 다시 던집니다.

**Classification**

Main Watch를 초기화한 메인 스레드에서 워치를 잠그지 않은 상태로 한 번 호출해주세요. 윈도우를 열기 전에 호출해야 합니다.

**See also**

[`open`](#open) · [`run`](#run) · [`ExWatch`](ExWatch.md) · [예제](#examples)

## run

**Synopsis**

```cpp
#include <exhost.h>

static int mainLoop();
int run();
void quit(int rc = 0);
void close();
int finish(int rc);
```

**Arguments**

`rc`는 종료 코드입니다.

**Library**

`libexux` → `libex2`

**Description**

윈도우를 연 뒤 `run()`으로 이벤트 루프를 실행하고 `quit()`으로 종료를 요청해주세요. `run()`은 루프가 끝나면 `close()`로 입력기와 윈도우를 해제합니다. `mainLoop()`만 사용하는 앱에서는 호출자가 정리합니다. [`runGui()`](#rungui)의 콜백에서 호출하면 `mainLoop()`는 GUI 스레드가 이미 잠근 `ExWatch`를 사용합니다. 헤드리스 작업을 마쳤거나 초기화에 실패하면 `finish()`를 호출해주세요.

`run()`은 디스플레이가 연결된 윈도우에서만 이벤트 루프를 시작합니다. `Headless`이거나 열지 않은 호스트에서 호출하면 `finish(EXIT_FAILURE)`로 종료 처리를 합니다. `close()`는 입력 처리를 중단한 뒤 위젯을 파괴하고 플랫폼 리소스를 해제하며 반복 호출해도 됩니다. `ExHost(argc, argv)`로 만든 객체를 `finish()` 없이 소멸시키면 소멸자가 `finish(EXIT_FAILURE)`를 호출합니다.

**Returns**

`mainLoop()`는 루프 결과를 반환합니다. 인자 없이 만든 호스트의 `run()`과 `finish()`는 종료 코드를 반환합니다. `ExHost(argc, argv)`로 만든 호스트에서는 두 함수가 `ExApp::fini()`로 프로세스를 종료합니다.

**Classification**

윈도우의 이벤트 루프와 정리는 GUI 스레드에서 처리해주세요. `ExHost(argc, argv)`로 만든 호스트의 `finish()`는 메인 스레드에서 호출해주세요.

**See also**

[`open`](#open) · [`ExMainLoop`](Global.md#exmainloop) · [예제](#examples)

## Examples

X11이나 Windows에서 윈도우를 닫으면 GUI 스레드가 끝나고 메인 스레드가 종료 코드를 받습니다.

```cpp
#include <exhost.h>

int main(int argc, char* argv[]) {
    ExHost app(argc, argv);
    const int rc = ExHost::runGui([] {
        ExHost host;
        if (!host.open("Demo", 800, 480, ExHost::Resizable)) return 1;
        return host.run();
    });
    return app.finish(rc);
}
```

![선택한 글을 조합 중에는 유지하고 한을 확정할 때 교체합니다. 취소하면 처음 선택으로 돌아갑니다.](img/ExTextInput.svg)

열린 윈도우에 입력란을 배치하고 포커스를 준 뒤 호출해주세요. 조합 중인 값은 저장 대상에서 빠지고 확정한 “한”만 입력됩니다.

```cpp
#include <exhost.h>

bool sendSyllable(ExHost& host) {
    if (!host.dispatchTextInput({ExTextInput::Preedit, "하", 3})) return false;
    return host.dispatchTextInput({ExTextInput::Commit, "한"});
}
```

[libex2/exux/exhost.cpp](../../../../libex2/exux/exhost.cpp) · [페이지 처음](#exhost-클래스) · [API 색인](README.md)
