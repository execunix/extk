# ExTextField 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTextField.md)

한 줄 또는 여러 줄의 UTF-8 텍스트를 편집합니다. 한글을 조합하거나 여러 줄에 걸쳐 선택한 글자를 바꿀 수 있습니다. `ExTextField`는 [ExBasic](ExBasic.md)을 상속하고 [ExTextInputTarget](ExTextInput.md#extextinputtarget)을 구현합니다.

[libex2/exux/extextfield.h](../../../../libex2/exux/extextfield.h) · [libex2/exux/extextfield.cpp](../../../../libex2/exux/extextfield.cpp)

[`create`](#create) · [`setText`](#settext) · [`setMultiline`](#setmultiline) · [`moveCaret`](#movecaret) · [`textInput`](#textinput) · [`commit`](#commit)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExTextField() noexcept;
static ExTextField* create(ExWidget* parent);
bool isFocused() const noexcept;
void setFocused(bool on);
```

**Arguments**

`parent`는 입력란의 부모입니다. `on`은 입력란의 포커스 표시 상태입니다.

**Library**

`libexux` → `libex2`

**Description**

`create()`는 부모에 입력란을 붙이고 그리기와 포커스 처리를 연결합니다. `setGeometry()`로 배치한 뒤 [giveFocus()](ExWindow.md#givefocus)로 키보드 포커스를 요청해주세요. `setFocused()`는 입력란 내부 상태만 갱신합니다. 포커스를 얻으면 커서가 끝으로 이동하고, 잃으면 조합 표시를 지운 뒤 변경 내용을 검증합니다.

생성자는 배경색(`bg`)을 `ExTheme::get().surface`로, 테두리 두께(`borderWidth`)를 `1`로, 모서리 반경(`radius`)을 `ExTheme::get().radius`로 초기화합니다. XML의 `<TextField>`에서도 각 속성을 생략하면 이 기본값을 사용합니다.

**Returns**

`create()`는 위젯 트리가 관리하는 입력란을 반환합니다. `isFocused()`는 포커스 상태를 반환합니다. `setFocused()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`setText`](#settext) · [`commit`](#commit) · [예제](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(const std::string& v);
const std::string& getText() const noexcept;
void setPlaceholder(const std::string& v);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`v`는 UTF-8 문자열입니다. 여러 줄을 표시하려면 [`setMultiline(true)`](#setmultiline)를 호출해주세요.

**Library**

`libexux` → `libex2`

**Description**

`setText()`는 현재 내용과 편집을 취소할 때 복원할 값을 함께 지정합니다. 현재 내용과 같은 문자열을 전달해도 복원할 값을 갱신하고, 선택과 조합 표시를 지운 뒤 커서를 끝으로 옮깁니다. 잘못된 UTF-8이면 기존 상태를 유지합니다. 본문과 조합 문자열이 모두 비어 있을 때만 안내 문구를 표시합니다.

입력란은 포커스가 없을 때도 한 줄 또는 여러 줄의 배치 결과를 보관합니다. 본문, 안내 문구, 조합 문자열, 여러 줄 설정, 글꼴 설정이나 표시 영역의 크기가 달라지면 다시 배치합니다. 그리기와 포인터 위치 계산에 같은 배치 결과를 사용합니다.

**Returns**

조회 함수는 필드가 보유한 문자열의 참조를 반환합니다. `getText()`에는 편집한 내용이 들어 있으며 조합 중인 문자열은 제외됩니다. 설정 함수는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`textInput`](#textinput) · [`commit`](#commit) · [예제](#examples)

## setMultiline

**Synopsis**

```cpp
#include <exux2.h>

bool isMultiline() const noexcept;
void setMultiline(bool on);
```

**Arguments**

`on`이 `true`이면 여러 줄을 편집합니다. 기본값은 `false`입니다.

**Library**

`libexux` → `libex2`

**Description**

여러 줄 모드에서는 Enter를 누르면 커서 위치에 LF를 삽입합니다. [ExTextLayout::Block](ExTextLayout.md)이 입력란 너비에 맞춰 공백을 우선해 줄을 바꾸고, 입력란은 커서가 보이도록 스크롤합니다. 자동 줄바꿈은 원문에 개행을 추가하지 않습니다. XML에서는 `<TextField multiline="true"/>`로 설정합니다.

한 줄 모드에서는 Enter로 입력값을 검증합니다. 두 모드 모두 포커스를 잃으면 입력값을 검증합니다. 모드를 바꿔도 입력 내용과 복원할 값은 유지됩니다.

**Returns**

`isMultiline()`은 여러 줄 모드이면 `true`를 반환합니다. `setMultiline()`은 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`moveCaret`](#movecaret) · [`textInput`](#textinput) · [`commit`](#commit) · [예제](#examples)

## moveCaret

**Synopsis**

```cpp
#include <exux2.h>

void moveCaret(int dir, bool extend = false);
void home(bool extend = false);
void end(bool extend = false);
void selectAll();
bool clipboard(char32_t command);
void insert(const std::string& s);
void backspace();
void erase();
uint32 onKeyDown(uint32 key, bool extend = false);
```

**Arguments**

`dir`은 왼쪽이면 −1, 오른쪽이면 +1입니다. `extend`로 선택 영역을 늘립니다. `s`는 삽입할 UTF-8 문자열입니다. `key`는 `VK_LEFT` 같은 가상 키입니다.

**Library**

`libexux` → `libex2`

**Description**

`←`와 `→`는 화면에 표시된 순서대로 글자 경계를 따라 이동합니다. 여러 줄 모드에서 `↑`와 `↓`는 한 줄씩, `Page Up`과 `Page Down`은 입력란 높이만큼 이동합니다. `Home`과 `End`는 화면에 표시된 현재 줄의 왼쪽 끝과 오른쪽 끝으로 이동합니다. `home()`과 `end()`를 직접 호출하면 원문의 처음과 끝으로 이동합니다.

선택 영역을 늘리려면 `Shift`를 누른 채 이동 키를 누르거나 포인터로 드래그해주세요. `ExHost`에서는 `Ctrl+A`로 전체를 선택합니다. `extend`가 꺼져 있으면 좌우 이동 시 선택이 해제되고 커서가 이동 방향 쪽 끝으로 이동합니다.

`clipboard(command)`는 [시스템 클립보드](ExClipboard.md)에서 `U'c'`로 복사하고 `U'x'`로 잘라내며 `U'v'`로 붙여 넣습니다. `ExHost`에서는 각 문자와 `Ctrl`을 함께 누릅니다. X11에서 응답 전에 포커스나 선택, 본문이 달라지면 붙여 넣지 않습니다.

`insert()`는 첫 널 문자 앞까지의 유효한 문자열로 선택 영역을 교체합니다. 한 줄 모드에서는 첫 CR이나 LF 앞에서 멈춥니다. `backspace()`와 `erase()`는 선택이 있으면 선택 부분을, 없으면 각각 이전 또는 다음 글자를 지웁니다. 조합 중에는 삭제를 입력기에서 먼저 처리합니다.

문자를 삽입하거나 삭제하면 양쪽 글자가 새로 결합할 수 있습니다. 이때 [글자 경계](ExTextLayout.md#exgraphemeboundaries)를 다시 찾아 커서가 조합된 글자 안에 남지 않도록 합니다.

**Returns**

`clipboard()`는 명령을 처리하거나 읽기 요청을 시작하면 `true`를 반환합니다. `onKeyDown()`은 처리한 키에 `Ex_Break`를, 상위 처리기로 넘길 키에 `Ex_Continue`를 반환합니다. 나머지 함수는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExTextLayout`](ExTextLayout.md) · [`ExHost::dispatchKey`](ExHost.md#dispatchkey) · [예제](#examples)

## textInput

**Synopsis**

```cpp
#include <exux2.h>

bool acceptsHostInput() const override;
bool textInput(const ExTextInput& input) override;
ExRect textCursorRect() const override;
```

**Arguments**

`input`은 조합 표시, 확정 또는 취소 이벤트입니다.

**Library**

`libexux` → `libex2`

**Description**

`Preedit`은 선택 영역 자리에 조합 표시와 밑줄을 그립니다. `Cancel`이나 조합 중의 Esc는 표시를 지웁니다. `Commit`은 선택을 한 번 교체합니다. 입력란 검증이나 `Change` 이벤트는 이후 [commit()](#commit)에서 처리합니다.

`Cancel`이나 빈 문자열은 조합 표시만 지웁니다. 나머지 입력은 전체 문자열의 UTF-8을 먼저 검사합니다. 한 줄 모드에서는 CR, LF, 널 문자를 제한하고 여러 줄 모드에서는 널 문자만 제한합니다. `Preedit`에 제한된 문자가 있으면 거부합니다. `Commit`은 처음 제한된 문자 앞까지만 삽입하고, 그 앞에 문자가 없으면 `false`를 반환합니다.

조합 문자열과 뒤쪽 자모가 한 글자로 합쳐지면 조합 끝의 커서는 합쳐진 글자 뒤에 표시합니다. 커서와 밑줄, 입력기 후보창 위치는 같은 배치 결과를 사용합니다.

**Returns**

`acceptsHostInput()`의 기본값은 `true`입니다. `textInput()`은 처리하면 `true`, 잘못된 UTF-8 등 입력을 처리할 수 없으면 `false`를 반환합니다. `textCursorRect()`는 조합 커서와 가로·세로 스크롤을 반영한 윈도우 내부 사각형을 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExTextInput`](ExTextInput.md) · [`ExHangulInput`](ExHangulInput.md) · [예제](#examples)

## commit

**Synopsis**

```cpp
#include <exux2.h>

bool commit();
void revert();
std::function<bool(const std::string&)> onCommit;
```

**Arguments**

`onCommit`에는 편집한 문자열을 검사하는 함수를 지정해주세요. `true`를 반환하면 승인합니다.

**Library**

`libexux` → `libex2`

**Description**

값이 바뀌면 포커스를 잃거나 `commit()`을 호출할 때 검증합니다. 한 줄 모드에서는 Enter를 눌러도 검증합니다. 승인하면 복원할 값을 갱신하고 `ExEvent::Change`를 한 번 보냅니다. 거절하거나 `revert()`를 호출하면 이전 값으로 돌아갑니다. 조합 중이 아닌 상태에서 변경이 없으면 Esc를 대화상자로 넘깁니다.

`setFocused(false)`만 호출하면 조합 표시가 지워지고 선택이 해제됩니다. 검증까지 실행하려면 실제로 다른 위젯에 포커스를 넘기거나 `commit()`을 호출해주세요. `onCommit` 안에서 포커스를 옮기더라도 같은 변경을 중복 검증하지 않습니다. 콜백이 입력란을 파괴하면 반환 후 `Change` 이벤트를 보내지 않습니다.

**Returns**

`commit()`은 거절 시 `false`, 승인하거나 변경이 없으면 `true`를 반환합니다. `revert()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`setText`](#settext) · [`ExDialog`](ExDialog.md) · [예제](#examples)

## Examples

![선택한 글을 조합 중에는 유지하고 한을 확정할 때 교체합니다. 취소하면 처음 선택으로 돌아갑니다.](img/ExTextInput.svg)

부모 위젯을 초기화한 뒤 `addName()`을 호출해주세요. 입력란에서 “홍길동”을 지우고 빈 상태로 Enter를 누르면 입력값 검사를 통과하지 못해 “홍길동”이 다시 나타납니다.

```cpp
#include <exux2.h>

ExTextField* addName(ExWidget& parent) {
    auto* field = ExTextField::create(&parent);
    field->setGeometry(12, 12, 200, 36);
    field->setText("홍길동");
    field->setPlaceholder("이름");
    field->onCommit = [](const std::string& name) { return !name.empty(); };
    return field;
}
```

여러 줄 입력란에서는 Enter가 새 줄을 만듭니다. 아래 예제에서 두 줄을 편집한 뒤 다른 위젯으로 포커스를 옮기면 값을 확정합니다.

```cpp
#include <exux2.h>

ExTextField* addNotes(ExWidget& parent) {
    auto* field = ExTextField::create(&parent);
    field->setGeometry(12, 60, 260, 100);
    field->setMultiline(true);
    field->setText("First line\nSecond line");
    return field;
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [페이지 처음](#extextfield-클래스) · [API 색인](README.md)
