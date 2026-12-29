# ExTextField 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTextField.md)

한 줄 입력란에서 한글을 조합하거나 선택한 글자를 바꿉니다. `ExTextField`는 [ExBasic](ExBasic.md)을 상속하고 [ExTextInputTarget](ExTextInput.md#extextinputtarget)을 구현합니다.

[libex2/exux/extextfield.h](../../../../libex2/exux/extextfield.h) · [libex2/exux/extextfield.cpp](../../../../libex2/exux/extextfield.cpp)

[`create`](#create) · [`setValue`](#setvalue) · [`moveCaret`](#movecaret) · [`textInput`](#textinput) · [`commit`](#commit)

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

`libextk` → `libex2`

**Description**

`create()`는 부모에 입력란을 붙이고 그리기와 포커스 처리를 연결합니다. `setGeometry()`로 배치한 뒤 [giveFocus()](ExWindow.md#givefocus)로 키보드 포커스를 요청해주세요. `setFocused()`는 입력란 내부 상태만 갱신합니다. 포커스를 얻으면 커서가 끝으로 이동하고, 잃으면 조합 표시를 지운 뒤 변경 내용을 검증합니다.

생성자는 배경색(`bg`)을 `ExTheme::get().surface`로, 테두리 두께(`borderWidth`)를 `1`로, 모서리 반경(`radius`)을 `ExTheme::get().radius`로 초기화합니다. XML의 `<TextField>`에서도 각 속성을 생략하면 이 기본값을 사용합니다.

**Returns**

`create()`는 위젯 트리가 관리하는 입력란을 반환합니다. `isFocused()`는 포커스 상태를 반환합니다. `setFocused()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`setValue`](#setvalue) · [`commit`](#commit) · [예제](#examples)

## setValue

**Synopsis**

```cpp
#include <exux2.h>

void setValue(const std::string& v);
void setText(const std::string& v);
const std::string& getText() const noexcept;
void setPlaceholder(const std::string& v);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`v`는 한 줄 UTF-8 문자열입니다.

**Library**

`libextk` → `libex2`

**Description**

`setValue()`와 `setText()`는 현재 내용과 취소 시 복원할 값을 함께 지정합니다. 잘못된 UTF-8이면 기존 값을 유지합니다. 입력과 조합 표시가 모두 비어 있을 때만 안내 문구를 표시합니다.

**Returns**

조회 함수는 필드가 보유한 문자열의 참조를 반환합니다. `getText()`에는 편집한 내용이 들어 있으며 조합 중인 문자열은 제외됩니다. 설정 함수는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`textInput`](#textinput) · [`commit`](#commit) · [예제](#examples)

## moveCaret

**Synopsis**

```cpp
#include <exux2.h>

void moveCaret(int dir, bool extend = false);
void home(bool extend = false);
void end(bool extend = false);
void selectAll();
void insert(const std::string& s);
void backspace();
void erase();
uint32 onKeyDown(uint32 key, bool extend = false);
```

**Arguments**

`dir`은 왼쪽이면 −1, 오른쪽이면 +1입니다. `extend`로 선택 영역을 늘립니다. `s`는 삽입할 UTF-8 문자열입니다. `key`는 `VK_LEFT` 같은 가상 키입니다.

**Library**

`libextk` → `libex2`

**Description**

좌우 방향키와 삭제 키는 글자 경계를 따릅니다. Shift를 누르고 방향키나 Home, End를 사용하거나 포인터로 드래그해 선택해주세요. `ExHost`에서는 Ctrl+A로 전체를 선택합니다. `extend`가 꺼져 있으면 좌우 이동은 기존 선택에서 이동 방향 쪽 끝으로 이동합니다.

`insert()`는 첫 줄바꿈이나 널 문자 앞까지의 유효한 문자열로 선택을 교체합니다. `backspace()`와 `erase()`는 선택이 있으면 선택 부분을, 없으면 각각 이전 또는 다음 글자를 지웁니다. 조합 중에는 삭제를 입력기에서 먼저 처리합니다.

문자를 삽입하거나 삭제하면 양쪽 글자가 새로 결합할 수 있습니다. 이때 [글자 경계](ExTextLayout.md#exgraphemeboundaries)를 다시 찾아 커서가 조합된 글자 안에 남지 않도록 합니다.

**Returns**

`onKeyDown()`은 처리한 키에 `Ex_Break`를, 상위 처리기로 넘길 키에 `Ex_Continue`를 반환합니다. 나머지 함수는 반환값이 없습니다.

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

`libextk` → `libex2`

**Description**

`Preedit`은 선택 영역 자리에 조합 표시와 밑줄을 그립니다. `Cancel`이나 조합 중의 Esc는 표시를 지웁니다. `Commit`은 선택을 한 번 교체합니다. 입력란 검증이나 `Change` 이벤트는 이후 [commit()](#commit)에서 처리합니다.

`Cancel`이나 빈 문자열은 조합 표시만 지웁니다. 나머지 입력은 전체 문자열의 UTF-8을 먼저 검사합니다. `Preedit`에 CR, LF 또는 널 문자가 있으면 거부합니다. `Commit`은 이 문자들 중 처음 나타난 문자 앞까지만 삽입하고, 그 앞에 문자가 없으면 `false`를 반환합니다.

**Returns**

`acceptsHostInput()`의 기본값은 `true`입니다. `textInput()`은 처리하면 `true`, 잘못된 UTF-8 등 입력을 처리할 수 없으면 `false`를 반환합니다. `textCursorRect()`는 조합 커서와 가로 스크롤을 반영한 윈도우 내부 사각형을 반환합니다.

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

`libextk` → `libex2`

**Description**

Enter나 포커스 이탈로 값이 달라진 입력란을 검증합니다. 승인하면 복원할 값을 갱신하고 `ExEvent::Change`를 한 번 보냅니다. 거절하거나 `revert()`를 호출하면 이전 값으로 돌아갑니다. 조합 중이 아닌 상태에서 변경이 없으면 Esc를 대화상자로 넘깁니다.

`setFocused(false)`만 호출하면 조합 표시가 지워지고 선택이 해제됩니다. 검증까지 실행하려면 실제로 다른 위젯에 포커스를 넘기거나 `commit()`을 호출해주세요. `onCommit` 안에서 포커스를 옮기더라도 같은 변경을 중복 검증하지 않습니다. 콜백이 입력란을 파괴하면 반환 후 `Change` 이벤트를 보내지 않습니다.

**Returns**

`commit()`은 거절 시 `false`, 승인하거나 변경이 없으면 `true`를 반환합니다. `revert()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`setValue`](#setvalue) · [`ExDialog`](ExDialog.md) · [예제](#examples)

## Examples

![선택한 글을 조합 중에는 유지하고 한을 확정할 때 교체합니다. 취소하면 처음 선택으로 돌아갑니다.](img/ExTextInput.svg)

부모 위젯을 초기화한 뒤 `addName()`을 호출해주세요. 입력란에서 “홍길동”을 지우고 빈 상태로 Enter를 누르면 입력값 검사를 통과하지 못해 “홍길동”이 다시 나타납니다.

```cpp
#include <exux2.h>

ExTextField* addName(ExWidget& parent) {
    auto* field = ExTextField::create(&parent);
    field->setGeometry(12, 12, 200, 36);
    field->setValue("홍길동");
    field->setPlaceholder("이름");
    field->onCommit = [](const std::string& name) { return !name.empty(); };
    return field;
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [페이지 처음](#extextfield-클래스) · [API 색인](README.md)
