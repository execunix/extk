# ExTextInput 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTextInput.md)

운영체제 입력기와 내장 자판은 같은 이벤트를 사용해 조합 중인 글자를 표시하고 입력을 확정하거나 취소합니다. 입력 대상은 확정 전까지 원문을 유지합니다.

[libex2/exux/extextinput.h](../../../../libex2/exux/extextinput.h) · [libex2/exux/extextinput.cpp](../../../../libex2/exux/extextinput.cpp)

[`ExTextInput`](#extextinput) · [`ExTextInputTarget`](#extextinputtarget) · [`ExInputMethod`](#exinputmethod) · [`character`](#character)

## ExTextInput

**Synopsis**

```cpp
#include <exux2.h>

struct ExTextInput {
    enum Type { Preedit, Commit, Cancel };
    Type type;
    std::string text;
    size_t cursor = 0;
};
```

**Library**

`libexux` → `libex2`

**Description**

`text`에는 UTF-8을 사용합니다. `cursor`는 조합 문자열 안에서 0부터 세는 UTF-8 바이트 위치입니다. 예를 들어 “한”의 끝은 3입니다. 입력 도중에는 조합 문자열을 저장, 검색이나 실행 취소 내역에 추가하지 말아주세요.

**Value**

| `type` | 처리 방법 |
| --- | --- |
| `Preedit` | 조합 표시 전체를 `text`로 바꾸고 원문과 선택을 유지합니다. |
| `Commit` | 선택 영역을 `text`로 한 번 교체하고 조합 표시를 지웁니다. 조합 표시 없이도 받을 수 있습니다. |
| `Cancel` | 조합 표시를 지우고 원문과 선택을 복원합니다. |

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExHost::dispatchTextInput`](ExHost.md#dispatchtextinput) · [`ExHangulInput::dispatch`](ExHangulInput.md#dispatch) · [예제](#examples)

## ExTextInputTarget

**Synopsis**

```cpp
#include <exux2.h>

virtual ~ExTextInputTarget() = default;
virtual bool acceptsHostInput() const;
virtual bool textInput(const ExTextInput& input) = 0;
virtual ExRect textCursorRect() const = 0;
static ExTextInputTarget* focused(ExWidget& boundary);
```

**Arguments**

`input`은 현재 처리할 이벤트입니다. `boundary`는 포커스를 찾을 위젯 트리의 루트입니다.

**Library**

`libexux` → `libex2`

**Description**

컴파일러 RTTI를 끈 구성에서 `focused()`는 `ExTextField`, [ExTextEditor](ExTextEditor.md)와 두 위젯의 파생 클래스만 찾습니다. 다른 사용자 편집기는 `target` 함수로 지정합니다.

사용자 편집기는 이 인터페이스를 구현해주세요. 기본적으로 `acceptsHostInput()`은 `true`입니다. 별도 입력 경로를 사용할 때는 `false`를 반환하고 [ExHost::textTarget](ExHost.md#dispatchtextinput)에 대상 선택 함수를 지정할 수 있습니다. 모달 대화상자가 열려 있으면 기본 탐색 범위는 대화상자 안으로 제한됩니다.

`focused()`는 [ExFocusScope::available()](ExFocusScope.md#available)로 포커스 대상과 조상의 표시 및 입력 상태를 검사합니다. 대상에는 `Ex_Selectable` 또는 `Ex_FocusRender`가 있어야 합니다. `acceptsHostInput()`이 `false`이면 자동 탐색 결과에서 제외됩니다.

[여러 줄 입력란](ExTextField.md#setmultiline)에서는 자동 줄바꿈과 세로 스크롤을 반영한 커서 좌표를 사용합니다.

**Returns**

`textInput()`은 이벤트를 처리하면 `true`를 반환합니다. `textCursorRect()`는 후보창을 배치할 때 사용하는 커서 사각형을 윈도우의 클라이언트 좌표로 반환합니다. `focused()`는 입력을 받을 수 있는 포커스 대상 또는 `nullptr`을 반환합니다. 반환된 객체는 호출자가 소유하지 않습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExTextField`](ExTextField.md) · [`ExFocusScope`](ExFocusScope.md) · [예제](#examples)

## ExInputMethod

**Synopsis**

```cpp
#include <exux2.h>

ExInputMethod();
~ExInputMethod();
void open(ExWindow& window);
void update();
void close();
std::function<ExTextInputTarget*()> target;
```

**Arguments**

`window`는 네이티브 윈도우입니다. 대상을 선택하는 `target` 함수가 없거나 이 함수가 `nullptr`을 반환하면 `ExTextInputTarget::focused()`로 입력 대상을 찾습니다.

**Library**

`libexux` → `libex2`

**Description**

`ExHost`가 입력기 수명을 관리합니다. 자체 윈도우를 사용하는 앱에서는 윈도우마다 입력기를 두고 네이티브 윈도우를 만든 뒤 `open()`을 호출해주세요. 포커스나 커서 위치가 바뀌면 `update()`를 호출해주세요. 대상이 바뀌면 이전 조합을 취소합니다. 윈도우나 디스플레이 연결을 해제하기 전에 `close()`를 호출해주세요.

`open()`은 기존 입력 컨텍스트를 먼저 닫습니다. `update()`는 대상의 주소가 같아도 이전 객체의 수명이 끝났으면 새 대상으로 전환합니다. 소멸자도 `close()`를 호출하지만 X11에서는 디스플레이 연결이 유효한 동안에 닫아야 합니다.

**Returns**

세 함수 모두 반환값이 없습니다. 조합 표시와 후보창 위치 지원은 운영체제 입력기에 따라 달라집니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`character`](#character) · [`ExHost`](ExHost.md) · [예제](#examples)

## character

**Synopsis**

```cpp
#include <exux2.h>

std::string character(uint32 value);
#ifdef WIN32
bool filterWin32(uint32 message, WPARAM wp, LPARAM& lp);
#elif defined(CONF_X11)
bool filterX11(void* event);
std::string lookupX11(void* event, unsigned long& keysym);
#endif
```

**Arguments**

`value`는 Windows의 UTF-16 코드 단위 또는 Linux의 유니코드 스칼라 값입니다. `filterX11()`에는 `XEvent*`를, `lookupX11()`에는 `XKeyEvent*`를 전달해주세요. Windows에서는 윈도우 메시지와 두 매개변수를 전달해주세요.

**Library**

`libexux` → `libex2`

**Description**

- X11에서는 일반 이벤트를 처리하기 전에 `filterX11()`을 호출해주세요. 처리되지 않은 키 입력은 `lookupX11()`로 읽습니다. 이 함수는 XIM 확정 문자열이 길면 버퍼를 늘려 다시 읽습니다. 결과는 `ExKey::text`처럼 한 경로로만 전달해주세요.
- Windows에서는 `filterWin32()`가 `GCS_RESULTSTR`을 `Commit`으로 전달합니다. 처리되지 않은 메시지의 기본 처리에는 변경된 `lp`를 사용해주세요. 일반 `WM_CHAR`는 `character()`로 변환합니다.

**Returns**

필터가 `true`를 반환하면 같은 이벤트를 다시 처리하지 말아주세요. `lookupX11()`은 `keysym`을 설정하며 키를 뗄 때는 빈 문자열을 반환합니다. `character()`는 UTF-8을 반환하며 상위 서로게이트만 받았거나 잘못된 값이면 빈 문자열을 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExInputMethod`](#exinputmethod) · [`ExHost::dispatchKey`](ExHost.md#dispatchkey) · [예제](#examples)

## Examples

![선택한 글을 조합 중에는 유지하고 한을 확정할 때 교체합니다. 취소하면 처음 선택으로 돌아갑니다.](img/ExTextInput.svg)

입력란에 임시로 “하”를 표시한 뒤 “한”을 확정합니다. 조합 도중에는 `getText()`가 원문을 반환합니다.

```cpp
#include <exux2.h>

bool compose(ExTextField& field) {
    const std::string before = field.getText();
    if (!field.textInput({ExTextInput::Preedit, "하", 3})) return false;
    if (field.getText() != before) return false;
    return field.textInput({ExTextInput::Commit, "한"});
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [페이지 처음](#extextinput-구조체) · [API 색인](README.md)
