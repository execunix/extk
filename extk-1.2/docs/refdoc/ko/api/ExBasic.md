# ExBasic 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExBasic.md)

XML에서 `id="status"`로 선언하거나 C++에서 `setId("status")`로 이름을 붙인 [ExLabel](ExLabel.md)은 화면의 `findById("status")`로 찾을 수 있습니다. `ExBasic`은 [ExWidget](ExWidget.md)에 문자열 ID, 속성 조회와 변경, 앵커 배치와 이벤트 처리를 추가합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [libex2/exux/excore.h](../../../../libex2/exux/excore.h)

[`setId`](#setid) · [`findById`](#findbyid) · [`setProp`](#setprop) · [`setGeometry`](#setgeometry) · [`setAnchor`](#setanchor) · [`setEnabled`](#setenabled) · [`setFont`](#setfont) · [`setBg`](#setbg) · [`drawText`](#drawtext) · [`ExEvent`](#exevent) · [`on`](#on) · [`ExContainer`](#excontainer)

## setId

**Synopsis**

```cpp
#include <exux2.h>

bool setId(const std::string& v);
const std::string& getId() const noexcept;
```

**Arguments**

`v`는 새 문자열 ID입니다. 빈 문자열을 지정하면 ID와 이름을 비웁니다.

**Library**

`libexux` → `libex2`

**Description**

`setId()`는 위젯 이름과 문자열 ID를 함께 바꿉니다. 새 ID가 비어 있지 않고 현재 ID와 다르면 자신부터 가장 가까운 `ExScreen`을 찾아 중복을 검사합니다. 같은 윈도우에 나란히 놓인 서로 다른 화면은 같은 ID를 사용할 수 있습니다. `ExScreen`에 속하지 않은 위젯에는 이 중복 검사를 적용하지 않습니다.

`setName()`만 호출하면 `getId()`는 바뀌지 않습니다. [ExButton](ExButton.md#init)의 정수 `id`와 [버튼 그룹](ExButtonGroup.md#addbutton)의 등록 번호도 별개입니다. XML 문서에서 명시한 ID에는 [문서 로더](ExDoc.md)의 식별자 규칙도 적용됩니다.

**Returns**

`setId()`는 성공하면 `true`를 반환합니다. 문자열에 널 문자가 있거나 ID가 중복되거나 이름을 저장하지 못하면 `false`를 반환하고 이전 이름과 ID를 유지합니다. 고정 이름 버퍼에는 끝의 널 문자까지 들어가야 합니다. `getId()`는 위젯이 소유한 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`findById`](#findbyid) · [`setProp`](#setprop) · [`ExWidget::init`](ExWidget.md#init) · [예제](#examples)

## findById

**Synopsis**

```cpp
#include <exux2.h>

ExBasic* findById(const std::string& wid);
const ExBasic* findById(const std::string& wid) const;
```

**Arguments**

`wid`는 비교할 문자열 ID입니다. 대소문자를 구분합니다.

**Library**

`libexux` → `libex2`

**Description**

현재 위젯부터 자식 순서대로 깊이 우선 탐색합니다. `ExBasic` 계열 자식을 따라가며, XML 대화상자를 열 때 삽입되는 [ExDialog](ExDialog.md)에서는 안쪽 `ExXmlDialog`로 이어서 탐색합니다. 일반 `ExWidget`의 자식까지 임의로 내려가지는 않습니다. 파괴된 위젯은 건너뜁니다.

분리한 자식은 이전 부모에서 찾을 수 없습니다. 다시 연결해 ID가 겹치면 순회 순서가 결과를 결정합니다. `findById("")`는 빈 ID도 비교합니다. 빈 ID를 항상 제외하려면 [ExDoc](ExDoc.md)의 `find()`를 사용합니다.

**Returns**

처음 일치하는 위젯의 포인터를 반환합니다. 읽기 전용 객체에서 호출하면 `const ExBasic*`을 반환합니다. 일치하는 위젯이 없으면 `nullptr`입니다. 반환된 포인터는 위젯의 수명을 연장하지 않습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setId`](#setid) · [`ExDoc`](ExDoc.md) · [예제](#examples)

## setProp

**Synopsis**

```cpp
#include <exux2.h>

virtual const ExClass* uiClass() const;
bool setProp(const char* name, const std::string& text, std::string& err);
bool getProp(const char* name, std::string& out) const;
```

**Arguments**

`name`은 널 문자로 끝나는 속성 이름, `text`는 XML과 같은 형식의 값입니다. `err`는 오류 메시지를, `out`은 조회한 값을 받습니다.

**Library**

`libexux` → `libex2`

**Description**

`uiClass()`가 반환한 [클래스 정보](ExRegistry.md)에서 상속한 속성까지 찾습니다. `setProp()`는 속성 타입과 범위를 검사한 뒤 설정 함수를 호출합니다. `id`는 [setId()](#setid)의 실패도 검사합니다. 리소스 ID를 설정하는 호출은 파일을 읽거나 그 ID가 등록되어 있는지 확인하지 않습니다.

예를 들어 `setProp("fontSize", "18", err)`는 글꼴 크기를 18픽셀로 바꿉니다. `getProp()`는 현재 값을 문자열로 변환하므로 입력 문자열과 표기가 다를 수 있습니다.

**Returns**

두 속성 함수는 성공하면 `true`를 반환합니다. 속성이 없으면 모두 `false`를 반환하고 `getProp()`는 `out`을 유지합니다. `setProp()`는 값 변환이나 ID 변경에 실패해도 `false`를 반환합니다. 실패 원인은 `err`에서 확인하면 됩니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setId`](#setid) · [`ExLabel::createImage`](ExLabel.md#createimage) · [예제](#examples)

## setGeometry

**Synopsis**

```cpp
#include <exux2.h>

virtual void setGeometry(int32 x, int32 y, int32 w, int32 h);
void setX(int32 v);
void setY(int32 v);
void setW(int32 v);
void setH(int32 v);
int32 getX() const noexcept;
int32 getY() const noexcept;
int32 getW() const noexcept;
int32 getH() const noexcept;
```

**Arguments**

`x`, `y`는 부모 기준 위치이고 `w`, `h`는 너비와 높이입니다. `v`는 한 항목을 바꿀 때 쓰는 픽셀 값입니다.

**Library**

`libexux` → `libex2`

**Description**

개별 설정 함수는 나머지 좌표와 크기를 유지한 채 `setGeometry()`를 호출합니다. `ExContainer`의 크기가 바뀌면 자식의 [앵커](#setanchor)를 적용합니다. XML 로더와 [생성 코드](ExCodegen.md)는 `selected`, `fontSize` 등 일반 속성을 먼저 설정하고 나서 첫 배치를 실행합니다.

**Returns**

조회 함수는 현재 위치 또는 크기를 픽셀 단위로 반환합니다. 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setAnchor`](#setanchor) · [`ExLayout`](ExLayout.md) · [예제](#examples)

## setAnchor

**Synopsis**

```cpp
#include <exux2.h>

void setAnchor(uint32 v);
uint32 getAnchor() const noexcept;
```

**Arguments**

`v`는 `ExAnchorLeft`, `ExAnchorRight`, `ExAnchorTop`, `ExAnchorBottom`의 비트 조합입니다. `ExAnchorNone`은 0입니다.

**Library**

`libexux` → `libex2`

**Description**

기본값은 `ExAnchorLeft | ExAnchorTop`입니다. 부모 컨테이너의 크기가 바뀌면 한 축에서 한쪽만 고정한 위젯은 그쪽 여백과 크기를 유지합니다. 양쪽을 고정하면 두 여백을 유지하도록 크기가 바뀝니다. 어느 쪽도 고정하지 않으면 그 축의 위치와 크기를 유지합니다.

부모가 두 여백의 합보다 작아지면 위젯 크기는 0으로 제한됩니다. 다시 넓히면 저장한 여백으로 크기를 복원합니다. 다른 축만 직접 수정해도 이 여백은 남습니다.

**Returns**

`getAnchor()`는 네 가장자리에 해당하는 비트만 반환합니다. `setAnchor()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setGeometry`](#setgeometry) · [`ExGridLayout`](ExGridLayout.md) · [예제](#examples)

## setEnabled

**Synopsis**

```cpp
#include <exux2.h>

void setEnabled(bool v);
bool getEnabled() const noexcept;
bool getVisible() const noexcept;
```

**Arguments**

`v`를 `false`로 지정하면 입력을 차단합니다.

**Library**

`libexux` → `libex2`

**Description**

`setEnabled(false)`는 `Ex_Blocked`를 설정하고 포인터 캡처, 반복 입력과 포커스를 정리합니다. 컨테이너가 차단되면 자식도 입력을 받지 못하지만 자식의 플래그나 표시 색은 그대로입니다. [ExButton::setEnabled()](ExButton.md#setenabled)는 `Ex_Ghost`를 바꾸므로 어떤 타입으로 호출하는지 확인해주세요.

**Returns**

`getEnabled()`는 이 위젯에 `Ex_Ghost`와 `Ex_Blocked`가 모두 없으면 `true`입니다. `getVisible()`은 자신의 표시 플래그를 반환합니다. 조상까지 고려한 입력 가능 여부는 [ExFocusScope](ExFocusScope.md)에서 확인하면 됩니다. `setEnabled()`는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExButton::isEnabled`](ExButton.md#isenabled) · [`ExFocusScope`](ExFocusScope.md) · [예제](#examples)

## setFont

**Synopsis**

```cpp
#include <exux2.h>

void setFont(const std::string& v);
const std::string& getFont() const noexcept;
void setFontSize(int32 v);
int32 getFontSize() const noexcept;
void setFg(uint32 v);
uint32 getFg() const noexcept;
```

**Arguments**

`v`는 함수에 따라 글꼴 리소스 ID, 픽셀 크기 또는 `0xAARRGGBB` 형식의 전경색입니다.

**Library**

`libexux` → `libex2`

**Description**

`ExLabel`에 빈 ID를 지정하면 [기본 글꼴](ExRes.md#font)을 사용합니다. 크기가 양수가 아니거나 전경색이 0이면 각각 테마의 글꼴 크기와 글자색을 사용합니다. XML의 [리스트뷰](ExListView.md#init)는 명시한 속성만 행 글자에 적용하며 크기와 색의 기본값은 14픽셀과 흰색입니다. 설정 함수는 `textStyleChanged()`로 변경을 알립니다.

**Returns**

조회 함수는 설정한 ID, 크기 또는 전경색을 반환합니다. 실제로 대체된 값과 다를 수 있습니다. 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExLabel::setText`](ExLabel.md#settext) · [`ExRes::ensureDefaultFont`](ExRes.md#ensuredefaultfont) · [예제](#examples)

## setBg

**Synopsis**

```cpp
#include <exux2.h>

void setBg(uint32 v);
uint32 getBg() const noexcept;
void setBorderColor(uint32 v);
uint32 getBorderColor() const noexcept;
void setBorderWidth(int32 v);
int32 getBorderWidth() const noexcept;
void setRadius(int32 v);
int32 getRadius() const noexcept;
```

**Arguments**

`v`는 배경색 또는 테두리 색이면 `0xAARRGGBB`, 두께 또는 모서리 반경이면 픽셀 값입니다.

**Library**

`libexux` → `libex2`

**Description**

배경의 알파가 255이고 반경이 0이면 기본 구현은 `ExXmlButton`을 제외하고 `Ex_Opaque`를 설정합니다. 불투명 여부가 바뀌면 가려진 영역을 다시 계산하도록 요청합니다. [Draw 콜백](ExCallback.md#exdrawfunc) 안에서는 이 설정 함수나 `damage()`를 호출하지 않습니다.

**Returns**

조회 함수는 설정한 색이나 픽셀 값을 반환합니다. 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setFont`](#setfont) · [`ExRender`](ExRender.md) · [예제](#examples)

## drawText

**Synopsis**

```cpp
#include <exux2.h>

// protected
void drawText(ExglCtx& gl, std::string_view text, const ExglCtx::Rect& rc,
              ExHAlign ha, ExVAlign va, uint32 argb, float64 px = 0.) const;
```

**Arguments**

`gl`은 `paint()`에 전달된 그리기 객체입니다. `text`는 UTF-8 문자열을 가리키며 호출이 끝날 때까지 원문이 유효해야 합니다. 끝에 널 문자가 없어도 됩니다.

`rc`는 정렬할 사각형입니다. `ha`는 가로 정렬(`ExAlignLeft`, `ExAlignCenter`, `ExAlignRight`)을, `va`는 세로 정렬(`ExAlignTop`, `ExAlignMiddle`, `ExAlignBottom`)을 지정합니다. `argb`는 알파를 포함한 `0xAARRGGBB` 색상입니다. `px`는 글꼴 크기(픽셀)입니다.

**Library**

`libexux` → `libex2`

**Description**

파생 위젯의 `paint()`에서 위젯의 글꼴로 한 줄을 그립니다. `px`가 0 이하면 위젯의 글꼴 크기를 사용하고, 위젯에 크기를 지정하지 않았으면 테마의 기본 크기를 사용합니다. [`ExTextLayout`](ExTextLayout.md#shape)으로 한 줄을 배치한 뒤 `rc` 안에 정렬합니다. 문자열이 비었거나 글꼴을 찾지 못하거나 배치에 실패하면 그리지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

공용 위젯의 `protected` 멤버 함수입니다. GUI 스레드에서 그릴 때 사용합니다.

**See also**

[`setFont`](#setfont) · [`ExTextLayout`](ExTextLayout.md) · [`exDrawText`](AppGl.md#exdrawtext) · [예제](#examples)

## ExEvent

**Synopsis**

```cpp
#include <exux2.h>

enum class ExEvent : uint8 { Click = 0, Change, Press, Release, Max };
inline uint32 ExEventBit(ExEvent ev) noexcept;
const char* exEventAttr(ExEvent ev) noexcept;
const char* exEventCpp(ExEvent ev) noexcept;
bool exEventFromAttr(const char* attr, ExEvent& out) noexcept;
```

**Arguments**

`ev`는 이벤트 종류입니다. `attr`는 널 문자로 끝나는 XML 속성 이름이고 `out`은 변환된 이벤트를 받습니다.

**Library**

`libexux` → `libex2`

**Description**

`Click`, `Change`, `Press`, `Release`는 각각 `onClick`, `onChange`, `onPress`, `onRelease`에 대응합니다. `Max`는 항목 수입니다. `on()`이나 `emit()`에는 유효한 네 값만 전달합니다.

`ExEventBit(ev)`로 이벤트 마스크를 구성하고 `uiClass()->hasEvent(ev)`로 클래스가 지원하는 이벤트를 조회합니다. XML의 `<Button>`은 `ExXmlButton`으로 생성되어 누름, 뗌과 클릭을 전달합니다. C++ [ExButton](ExButton.md)은 `Ex_CbActivate` 리스너를 사용합니다.

**Value**

`ExEventBit()`는 이벤트 번호에 해당하는 한 비트를 반환합니다. 이름 조회 함수는 XML 속성 이름이나 `"ExEvent::Click"` 같은 C++ 이름을 반환하고 범위를 벗어나면 `"?"`를 반환합니다. `exEventFromAttr()`는 이름이 일치하면 `out`을 설정하고 `true`를 반환합니다. 일치하지 않으면 `out`을 유지하고 `false`를 반환합니다.

**Classification**

이벤트 열거형과 변환 함수입니다.

**See also**

[`on`](#on) · [`ExRegistry`](ExRegistry.md) · [예제](#examples)

## on

**Synopsis**

```cpp
#include <exux2.h>

typedef std::function<void(ExBasic& sender, int32 value)> Handler;
typedef std::function<void(ExBasic& sender, ExEvent ev, int32 value)> Hook;
static Hook globalHook;
void on(ExEvent ev, Handler h);
void emit(ExEvent ev, int32 value);
const std::string& getHandlerName(ExEvent ev) const noexcept;
void setHandlerName(ExEvent ev, const std::string& n);
```

**Arguments**

`ev`는 [이벤트 종류](#exevent), `h`는 처리 함수, `value`는 정수 인자입니다. `sender`는 이벤트를 보낸 위젯이고 `n`은 XML에 기록할 핸들러 이름입니다.

**Library**

`libexux` → `libex2`

**Description**

`on()`은 위젯의 이벤트별로 함수 하나를 등록합니다. 다시 호출하면 교체하고 빈 함수를 넘기면 해제합니다. `setHandlerName()`은 이름만 저장합니다. 예를 들어 `ExCheckBox`는 선택 상태가 바뀌면 `Change`에 1 또는 0을 전달합니다.

`emit()`은 파괴된 위젯에서 바로 돌아갑니다. `globalHook`이 있으면 먼저 호출하고 위젯이 살아 있을 때만 현재 핸들러를 호출합니다. 실행 중인 핸들러는 자신을 교체할 수 있습니다. 캡처한 외부 객체의 수명은 호출자가 관리합니다.

**Returns**

`getHandlerName()`은 저장한 이름의 상수 참조를 반환합니다. 나머지 멤버 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExEvent`](#exevent) · [`ExDoc`](ExDoc.md) · [예제](#examples)

## ExContainer

**Synopsis**

```cpp
#include <exux2.h>

// ExContainer
void setGeometry(int32 x, int32 y, int32 w, int32 h) override;

// ExPanel
static ExPanel* create(ExWidget* parent);
static ExPanel* createBound(ExWidget* parent, std::shared_ptr<void> controller);

// ExGroup
static ExGroup* create(ExWidget* parent);

// ExScreen
static ExScreen* create(ExWidget* parent);
static ExScreen* createIsolated(ExWidget* parent, const std::shared_ptr<ExRes>& scope);
const std::string& getTitle() const noexcept;
void setTitle(const std::string& v);
```

**Arguments**

`parent`는 부모 위젯이며 `x`, `y`, `w`, `h`는 부모 기준 위치와 크기입니다. `controller`는 패널에 연결할 객체, `scope`는 화면이 사용할 리소스 저장소, `v`는 화면 제목입니다.

**Library**

`libexux` → `libex2`

**Description**

`ExContainer`의 크기가 바뀌면 자식에 [앵커](#setanchor)를 적용합니다. `ExPanel`은 배경과 테두리를 그릴 수 있고 `ExGroup`은 자식을 묶는 데 씁니다. `createBound()`로 만든 패널은 자식의 파괴 콜백이 실행되는 동안에도 `controller`를 보유합니다. 자식의 포인터를 소유권이 있는 참조로 보관해 순환 참조를 만들지 않도록 주의합니다.

`ExScreen`은 XML 문서의 루트입니다. `createIsolated()`로 [독립 저장소](ExRes.md#makeisolated)를 연결한 뒤 자식을 만들면 자식이 그 범위를 상속합니다. `setTitle()`은 화면의 제목 문자열만 바꿉니다. 운영체제 윈도우의 제목은 [ExHost](ExHost.md#open)에서 따로 정합니다.

**Returns**

생성 함수는 각각 새 패널, 그룹 또는 화면의 포인터를 반환합니다. `getTitle()`은 제목 문자열의 상수 참조를 반환하며 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExContainer`](ExContainer.md) · [`ExPanel`](ExPanel.md) · [`ExGroup`](ExGroup.md) · [`ExScreen`](ExScreen.md) · [`setGeometry`](#setgeometry) · [`ExDoc`](ExDoc.md) · [`ExXmlDialog`](ExXmlDialog.md) · [예제](#examples)

## Examples

GUI 스레드에서 초기화한 `ExWindow`를 `parent`로 전달해주세요. 같은 화면에 두 레이블을 만들고 ID 변경과 앵커 배치를 확인합니다.

```cpp
#include <exux2.h>

bool checkScreen(ExWidget& parent) {
    auto* screen = ExScreen::create(&parent);
    screen->setGeometry(0, 0, 240, 80);
    auto* first = ExLabel::create(screen);
    auto* second = ExLabel::create(screen);
    first->setGeometry(10, 8, 220, 24);
    first->setAnchor(ExAnchorLeft | ExAnchorRight | ExAnchorTop);
    screen->setW(300);

    const ExBasic& root = *screen;
    const bool ok = first->setId("status") && second->setId("hint")
        && !second->setId("status") && second->getId() == "hint"
        && root.findById("status") == first && first->getW() == 280;
    screen->destroy();
    return ok;
}
```

중복된 `status`로 바꾸려는 요청은 실패하고 두 번째 레이블의 ID는 `hint`로 남습니다. 첫 번째 레이블은 양쪽 여백을 10픽셀씩 유지하므로 너비가 280픽셀이 됩니다. 두 조건이 모두 맞으면 `checkScreen()`은 `true`를 반환합니다.

위젯의 글꼴을 준비한 뒤 다음과 같이 `paint()`를 재정의하면 사각형 가운데에 반투명한 흰색으로 `Online`을 표시합니다.

```cpp
#include <exux2.h>

class StatusBadge final : public ExBasic {
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override {
        paintFrame(gl, rc);
        drawText(gl, "Online", rc, ExAlignCenter, ExAlignMiddle, 0xc0ffffffU, 14.);
    }
};
```
