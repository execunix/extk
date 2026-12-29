# ExButton 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExButton.md)

버튼에 이미지와 텍스트를 표시하고 버튼을 활성화하거나 비활성화합니다.

[libex2/exux/exbutton.h](../../../../libex2/exux/exbutton.h) · [libex2/exux/exbutton.cpp](../../../../libex2/exux/exbutton.cpp)

[상속 경로](ClassHierarchy.md#libextk)는 [ExWidget](ExWidget.md) → [ExBasic](ExBasic.md) → [ExLabel](ExLabel.md) → `ExButton`입니다. `ExButton`은 `ExLabel`의 이미지와 텍스트 표시 기능을 상속합니다. `src`를 지정하면 이미지 위에 텍스트를 그리고, 생략하면 기존 텍스트만 표시합니다.

C++에서 `ExButton`을 초기화하고 [Ex_CbActivate](ExCallback.md#ex_cbactivate)에 리스너를 연결합니다. [XML의 `<Button>`](ClassHierarchy.md#palette-and-xml-tags)은 `ExBasic`을 직접 상속하는 [`ExXmlButton`](#exxmlbutton)이며 `onClick`으로 클릭을 처리합니다.

버튼은 기본적으로 EXGL로 문구를 가운데에 표시합니다. 글꼴이 없으면 문구가 보이지 않습니다. [PNG 예제](README.md#examples)처럼 그리기 전에 기본 글꼴을 지정해주세요. [비트맵 팩](../app/appdemo.md#exgl)을 사용한다면 그리기 스레드를 시작하기 전에 `exglLoadFonts()`로 팩을 읽고 `exglHasGlyphs()`로 필요한 글자가 모두 있는지 확인합니다.

[`init`](#init) · [`create`](#create) · [`getText`](#gettext) · [`setText`](#settext) · [`getSrc`](#getsrc) · [`setSrc`](#setsrc) · [`getFit`](#getfit) · [`setFit`](#setfit) · [`setEnabled`](#setenabled) · [`isEnabled`](#isenabled) · [`linkGroup`](#linkgroup) · [`ExXmlButton`](#exxmlbutton)

## init

C++ 버튼을 초기화하고 기본 그리기 함수를 등록합니다.

**Synopsis**

```cpp
#include <exux2.h>

uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
```

**Arguments**

- `parent` — 버튼을 붙일 부모 위젯입니다. `nullptr`이면 부모 없이 초기화합니다.
- `name` — 위젯을 식별하는 이름입니다. 문자열을 복사하며 `nullptr`이면 객체 주소를 이름으로 씁니다.
- `text` — 버튼에 표시할 문자열입니다. 내용을 복사하며 `nullptr`이면 빈 문자열을 씁니다.
- `id` — 위젯의 정수 ID입니다. 기본값은 `0`이며 버튼 그룹의 ID와 별개입니다.

**Library**

`libextk` → `libex2`

**Description**

[ExBasic::initBasic()](../../../../libex2/exux/exbasic.cpp)이 [ExWidget::init()](ExWidget.md#init)을 호출합니다. 버튼은 같은 `ExWindow` 안에서 가장 가까운 `ExBasic` 계열 조상의 리소스 범위를 상속합니다. 중간에 [ExListView](ExListView.md)처럼 `ExWidget`을 직접 상속한 위젯이 있어도 문서의 글꼴과 이미지를 사용할 수 있습니다. 공통 `drawFunc`가 [ExButton::paint()](../../../../libex2/exux/exbutton.cpp)를 호출하면 버튼이 배경 위에 이미지와 텍스트를 차례로 그립니다.

버튼은 `Ex_Selectable`, `Ex_AutoHighlight`, `Ex_FocusRender`를 설정합니다. [`getId()`](ExBasic.md#setid)로 읽는 문자열 ID의 초깃값은 위젯 이름이고, `button.id`는 인자로 전달한 정수입니다. 부모 위젯에서 버튼을 배치할 때 위치와 크기를 지정해주세요. 앱의 스킨을 쓰려면 초기화한 뒤 `drawFunc`를 교체해주세요. 파괴한 버튼을 다시 초기화하면 이전 그룹과의 연결은 복원되지 않습니다.

`init()`은 이름을 문자열 ID의 초깃값으로 복사합니다. `ExScreen`에서 이름이 같은 버튼을 여러 개 만들었다면 [setId()](ExBasic.md#setid)로 서로 다른 ID를 지정하고 성공 여부를 확인해주세요.

**Returns**

`ExWidget::init()`의 결과를 반환합니다. 성공하면 `0`, 이름을 저장하지 못하면 `1`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::create`](#create) · [`ExButton::setText`](ExButton.md#settext) · [`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExButtonGroup::addButton`](ExButtonGroup.md#addbutton) · [예제](#examples)

## create

부모 위젯 아래에 C++ 버튼을 동적으로 생성합니다.

**Synopsis**

```cpp
#include <exux2.h>

static ExButton* create(ExWidget* parent);
```

**Arguments**

- `parent` — 버튼을 붙일 부모 위젯입니다. `nullptr`이면 부모 없이 생성합니다.

**Library**

`libextk` → `libex2`

**Description**

새 버튼에 `init(parent, "ExButton", "")`을 호출하고 `Ex_FreeMemory`를 설정합니다. 부모와 함께 파괴하거나 [destroy()](ExWidget.md#destroy)를 호출하면 이후 `ExApp::collect()`에서 메모리를 회수합니다. 버튼을 직접 해제하지 않습니다.

`ExButton::klass`는 `ExLabel::klass`를 기반으로 하며 XML 레지스트리에는 등록되지 않습니다. XML의 `<Button>`은 `ExXmlButton`을 생성합니다.

**Returns**

초기화에 성공하면 `ExButton*`을, `init()`이 실패하면 `nullptr`을 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::init`](#init) · [위젯 계층도](ClassHierarchy.md#libextk) · [예제](#examples)

## getText

버튼에 표시할 문자열을 읽습니다.

**Synopsis**

```cpp
#include <exux2.h>

const char* getText() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

반환된 포인터는 버튼이 소유한 `std::string`의 내부 버퍼를 가리킵니다. 이 포인터를 직접 해제하지 말아주세요. 문구를 바꾸거나 버튼을 다시 초기화한 뒤에도 문자열이 필요하면 미리 복사해주세요.

**Returns**

널 문자로 끝나는 읽기 전용 문자열을 반환합니다. 문구가 없으면 빈 문자열을 반환합니다. `ExButton::getText()`의 반환형은 `const char*`이고, `ExLabel::getText()`의 반환형은 `const std::string&`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::setText`](ExButton.md#settext) · [`ExButton::init`](ExButton.md#init) · [예제](#examples)

## setText

버튼에 표시할 문구를 바꿉니다.

**Synopsis**

```cpp
#include <exux2.h>

void setText(const char* text);
void setText(const std::string& v);
```

**Arguments**

- `text` — 복사할 문자열입니다. `nullptr`은 빈 문자열로 처리합니다.
- `v` — `ExLabel`에서 상속한 오버로드에 전달할 문자열입니다.

**Library**

`libextk` → `libex2`

**Description**

`const char*` 버전은 문구가 달라질 때만 텍스트를 교체하고 다시 그리기를 요청합니다. 두 오버로드는 같은 텍스트를 변경하며 버튼 크기와 이미지 설정을 유지합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::getText`](ExButton.md#gettext) · [`ExButton::init`](ExButton.md#init) · [예제](#examples)

## getSrc

이미지 리소스 ID를 읽습니다.

**Synopsis**

```cpp
#include <exux2.h>

const std::string& getSrc() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

`ExLabel`에서 상속합니다. `getSrc()`는 이미지 리소스 ID를 읽으며 버튼의 정수 `id`와는 별개입니다.

**Returns**

위젯이 보관하는 문자열의 읽기 전용 참조를 반환합니다. 기본값은 빈 문자열입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExLabel::setSrc`](#setsrc) · [`ExLabel::getFit`](#getfit) · [예제](#examples)

## setSrc

텍스트 뒤에 그릴 이미지를 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setSrc(const std::string& v);
```

**Arguments**

- `v` — 위젯의 리소스 범위에 등록된 이미지 ID입니다. 빈 문자열은 이미지 설정을 지웁니다.

**Library**

`libextk` → `libex2`

**Description**

`ExLabel`에서 상속합니다. `ExRes::loadImage()`로 파일을 읽은 뒤 등록한 ID를 전달합니다. `setSrc("")`를 호출하면 `ExButton`과 XML의 `<Label>`은 텍스트만 표시합니다. XML의 `<Image>`로 생성한 `ExLabel`은 이미지가 없으면 빈 이미지 표식을 그립니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExLabel::getSrc`](#getsrc) · [`ExLabel::setFit`](#setfit) · [예제](#examples)

## getFit

이미지 배치 방식을 읽습니다.

**Synopsis**

```cpp
#include <exux2.h>

int32 getFit() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

`ExLabel`에서 상속합니다. 이미지의 위치와 크기를 정하는 설정이며 텍스트 정렬과는 별개입니다.

**Returns**

현재 배치 방식을 반환합니다. 기본값은 `ExFitContain`입니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExLabel::setFit`](#setfit) · [`ExLabel::getSrc`](#getsrc) · [예제](#examples)

## setFit

위젯 안에서 이미지의 위치와 크기를 정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setFit(int32 v);
```

**Arguments**

- `v` — [ExFit](../../../../libex2/exux/exbasic.h)에 정의된 배치 방식입니다.

**Library**

`libextk` → `libex2`

**Description**

`ExLabel`에서 상속합니다. 위젯 영역을 벗어난 부분은 잘립니다. XML에서는 `<Image>`와 `<Label>`의 `fit` 속성으로 지정합니다.

| C++ | XML | 배치 방식 |
| --- | --- | --- |
| `ExFitNone` | `none` | 원본 크기로 왼쪽 위에 놓습니다. |
| `ExFitStretch` | `stretch` | 가로와 세로를 각각 위젯 크기에 맞춥니다. |
| `ExFitContain` | `contain` | 가로세로 비율을 유지하면서 전체 이미지가 들어오도록 크기를 조절해 가운데에 놓습니다. |
| `ExFitCenter` | `center` | 원본 크기로 가운데에 놓습니다. |

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExLabel::getFit`](#getfit) · [`ExLabel::setSrc`](#setsrc) · [예제](#examples)

## setEnabled

버튼의 활성 상태를 설정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setEnabled(bool enable);
```

**Arguments**

- `enable` — `true`이면 `Ex_Ghost`를 해제하고 `false`이면 설정합니다.

**Library**

`libextk` → `libex2`

**Description**

상태를 설정한 뒤 `damage()`를 호출합니다. `Ex_Blocked`는 그대로 두므로 `true`를 넘겨도 차단된 버튼은 계속 비활성 상태입니다. 비활성 버튼의 리스너에도 포인터 이벤트가 전달될 수 있으므로 명령을 실행하기 전에 `isEnabled()`를 확인해주세요.

`ExButton::setEnabled()`는 `Ex_Ghost`를, [ExBasic::setEnabled()](ExBasic.md#setenabled)와 `setProp("enabled", …)`는 `Ex_Blocked`를 바꿉니다. 두 함수는 가상이 아니므로 호출에 사용한 타입에 따라 바뀌는 플래그가 다릅니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::isEnabled`](ExButton.md#isenabled) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [예제](#examples)

## isEnabled

버튼 자체의 플래그로 활성 여부를 확인합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool isEnabled() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

버튼에 설정된 `Ex_Ghost`와 `Ex_Blocked`만 검사합니다. 상위 위젯의 상태와 표시 여부, 포커스를 받을 수 있는지도 확인하려면 `ExFocusScope::available()`을 사용해주세요.

**Returns**

두 플래그가 모두 꺼져 있으면 `true`, 하나라도 켜져 있으면 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExFocusScope::available`](ExFocusScope.md#available) · [예제](#examples)

## linkGroup

버튼의 활성화 리스너 중 하나를 그룹 전용으로 등록합니다.

**Synopsis**

```cpp
#include <exux2.h>

template <typename A>
ExLink linkGroup(const ExWeakLife& life, A* receiver,
                          uint32(A::*method)(ExWidget*, ExCbInfo*));
```

**Arguments**

- `life` — 수신자의 수명 토큰입니다. 수신자가 소멸하기 전에 만료되도록 관리해주세요.
- `receiver` — 그룹 동작을 처리할 객체입니다. 버튼이 소유권을 가져가지 않습니다.
- `method` — 버튼과 콜백 정보를 받는 수신자의 멤버 함수입니다.

**Library**

`libextk` → `libex2`

**Description**

일반 앱에서는 [ExButtonGroup::addButton()](ExButtonGroup.md#addbutton)으로 버튼을 등록해주세요. 그룹 동작을 직접 구현할 때는 `linkGroup()`을 사용할 수 있습니다. 버튼 하나에 유효한 그룹 연결은 한 개입니다. 다른 그룹을 연결하려면 먼저 기존 연결을 해제하거나 수명 토큰을 만료시켜주세요.

이 함수는 [ExWidget::link()](ExWidget.md#link)에 `Ex_CbActivate`와 우선순위 `3U`를 전달합니다. 반환한 핸들을 버려도 등록은 유지됩니다. 눌렀다 놓는 과정에서 같은 리스너가 여러 차례 호출될 수 있으므로 선택을 확정할 때는 `info->type == Ex_CbActivate`와 버튼의 활성 상태를 확인해주세요.

**Returns**

성공하면 등록한 리스너의 `ExLink` 핸들을 반환합니다. 유효한 그룹 연결이 이미 있거나 버튼이 파괴되면 빈 핸들을 반환합니다. 토큰이 만료되거나 `receiver` 또는 `method`가 널이어도 빈 핸들을 반환합니다. 기존 연결은 유지됩니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExLink::linked`](ExLink.md#linked) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`ExButtonGroup::addButton`](ExButtonGroup.md#addbutton) · [예제](#examples)

## ExXmlButton

**Synopsis**

```cpp
#include <exux2.h>

ExXmlButton() noexcept;
static ExXmlButton* create(ExWidget* parent);
void setText(const std::string& v);
const std::string& getText() const noexcept;
```

**Arguments**

`parent`는 버튼을 담을 부모 위젯이고 `v`는 버튼에 표시할 UTF-8 문구입니다.

**Library**

`libextk` → `libex2`

**Description**

XML 태그 `<Button>`은 [ExXmlButton](../../../../libex2/exux/exbasic.h)을 생성합니다. [ExBasic](ExBasic.md)을 직접 상속하며 `text` 속성으로 문구를 가운데에 표시합니다. 이미지와 문구를 함께 표시하려면 [ExLabel](ExLabel.md)을 상속한 C++ `ExButton`을 사용합니다.

[입력 처리기](../../../../libex2/exux/exbasic.cpp)는 `Ex_CbButPress`, `Ex_CbButRelease`, `Ex_CbActivate`를 각각 `ExEvent::Press`, `ExEvent::Release`, `ExEvent::Click`으로 전달합니다. 정수 인자는 모두 0입니다. 취소된 활성화는 클릭으로 전달하지 않습니다. [on()](ExBasic.md#on)으로 처리 함수를 지정하거나 XML에서 `onPress`, `onRelease`, `onClick` 이름을 지정합니다.

**Returns**

`create()`는 새 `ExXmlButton`의 포인터를 반환합니다. `getText()`는 저장한 문자열의 상수 참조를 반환하고 `setText()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExXmlButton`](ExXmlButton.md) · [`ExBasic::setEnabled`](ExBasic.md#setenabled) · [`ExEvent`](ExBasic.md#exevent) · [`ExDoc`](ExDoc.md) · [예제](#examples)

## Examples

![Confirm 버튼을 활성화하면 문구가 Confirmed로 바뀌고 버튼이 비활성화됩니다. reset()으로 다시 활성화할 수 있습니다.](img/ExButton.svg)

부모 위젯을 초기화한 뒤 `setup()`을 한 번 호출해주세요. 버튼 초기화나 리스너 연결에 실패하면 `false`를 반환합니다. 확인을 마칠 때마다 문구와 활성 상태만 바꾸므로 리스너를 다시 등록할 필요가 없습니다.

```cpp
#include <exux2.h>

// 부모의 멤버로 두고 초기화한 뒤 한 번만 확인할 수 있게 합니다.
struct ConfirmButton : ExButton {
    bool setup(ExWidget& parent, ExRect bounds) {
        if (init(&parent, "confirm", "Confirm") != 0U) return false;
        layout(bounds);
        if (link(this, &ConfirmButton::onConfirm, Ex_CbActivate).linked()) return true;
        destroy();
        return false;
    }

    void reset() {
        setText("Confirm");
        setEnabled(true);
    }

    uint32 onConfirm(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && isEnabled()) {
            setText("Confirmed");
            setEnabled(false);
        }
        return Ex_Continue;
    }
};
```

버튼을 누르는 동안에는 `Confirm`을 유지합니다. 클릭이 완료되면 `Confirmed`로 바뀌고 포커스 탐색에서 빠집니다. 다음 작업을 시작할 때 `reset()`을 호출하면 다시 확인할 수 있습니다.

그룹을 직접 구현하려면 다음 예제처럼 수신자가 수명 토큰을 관리해주세요. 그룹에 속하지 않은 버튼에 `observer.attach(button)`을 두 번 호출하면 첫 번째 핸들만 연결됩니다. 버튼을 활성화하면 `lastId`에 버튼 ID가 기록됩니다. `observer.life.invalidate()`를 호출하면 같은 수명으로 등록한 버튼의 그룹 연결이 모두 해제됩니다.

```cpp
#include <exux2.h>

struct ButtonObserver {
    ExLife life;
    int32 lastId = -1;

    uint32 onActivate(ExWidget* sender, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && static_cast<ExButton*>(sender)->isEnabled()) {
            lastId = sender->id;
        }
        return Ex_Continue;
    }

    ExLink attach(ExButton& button) {
        return button.linkGroup(life.weak(), this, &ButtonObserver::onActivate);
    }
};
```

다음 예제에서는 기본 리소스 범위를 공유하는 레이블과 버튼에 같은 이미지를 지정합니다. 두 위젯을 초기화하고 기본 글꼴을 설정한 뒤 `showPhoto()`에 이미지 파일 경로를 전달해주세요. `button.setSrc("")`를 호출하면 버튼에서만 이미지가 사라집니다.

```cpp
#include <exux2.h>
#include <string>

bool showPhoto(ExLabel& label, ExButton& button, const std::string& file, std::string& error) {
    if (!ExRes::get().loadImage("photo", file, error)) return false;
    label.setSrc("photo");
    label.setFit(ExFitContain);
    label.setText("Preview");
    button.setSrc(label.getSrc());
    button.setFit(label.getFit());
    button.setText("Open");
    return true;
}
```

[focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exbutton-클래스) · [API 색인](README.md)
