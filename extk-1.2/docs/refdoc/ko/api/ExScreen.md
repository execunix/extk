# ExScreen 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExScreen.md)

`ExScreen`은 XML 문서의 루트인 [ExContainer](ExContainer.md)입니다. 한 윈도우에 여러 화면을 붙일 때는 화면마다 문자열 ID와 리소스를 따로 관리할 수 있습니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [`<Screen>`](../../../../extkbldr/WIDGETS.md#screen-exscreen)

[`create`](#create) · [`createIsolated`](#createisolated) · [`setTitle`](#settitle)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExScreen* create(ExWidget* parent);
static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 화면을 붙일 부모 위젯입니다.

**Library**

`libexux` → `libex2`

**Description**

XML의 `<Screen>`에 대응하는 위젯을 만듭니다. 화면은 부모가 속한 윈도우 안에서 그립니다. 같은 `ExWindow` 안에서 가장 가까운 [ExBasic](ExBasic.md) 계열 조상의 리소스 범위를 상속합니다.

자식이 [setId()](ExBasic.md#setid)로 새 ID를 지정할 때 가장 가까운 화면에서 중복을 검사합니다. 서로 나란히 붙인 두 화면에는 같은 ID를 가진 자식이 있어도 됩니다.

**Returns**

`create()`는 새 화면의 포인터를 반환하고 `uiClass()`는 `&ExScreen::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`createIsolated`](#createisolated) · [`ExBasic::findById`](ExBasic.md#findbyid) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## createIsolated

**Synopsis**

```cpp
#include <exux2.h>

static ExScreen* createIsolated(ExWidget* parent, const std::shared_ptr<ExRes>& scope);
```

**Arguments**

`parent`는 부모 위젯이고 `scope`는 화면에서 사용할 폰트와 이미지의 저장소입니다.

**Library**

`libexux` → `libex2`

**Description**

[create()](#create)로 화면을 만든 다음 상속한 리소스 범위를 `scope`로 바꿉니다. 이후 생성한 자식은 이 범위를 상속합니다. 독립 저장소는 [ExRes::makeIsolated()](ExRes.md#makeisolated)로 만듭니다. 빈 공유 포인터를 넘기면 [전역 저장소](ExRes.md#get)를 사용합니다.

**Returns**

저장소를 공유하는 새 화면의 포인터를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExRes::makeIsolated`](ExRes.md#makeisolated) · [`ExRes::loadImage`](ExRes.md#loadimage) · [`create`](#create) · [예제](#examples)

## setTitle

**Synopsis**

```cpp
#include <exux2.h>

void setTitle(const std::string& v);
const std::string& getTitle() const noexcept;
```

**Arguments**

`v`는 화면 제목으로 저장할 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

`setTitle()`은 XML의 `title` 속성에 대응하는 문자열을 바꿉니다. 초깃값은 빈 문자열입니다. 이미 열린 운영체제 윈도우의 제목을 바꾸려면 [ExHost](ExHost.md)의 `setTitle()`을 사용합니다.

**Returns**

`setTitle()`은 반환값이 없습니다. `getTitle()`은 화면에 저장한 제목의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExHost::open`](ExHost.md#open) · [`ExBasic::setProp`](ExBasic.md#setprop) · [예제](#examples)

## Examples

초기화한 부모 위젯에 독립 저장소를 사용하는 화면을 붙입니다.

```cpp
#include <exux2.h>

ExScreen* addMonitor(ExWidget& parent) {
    auto scope = ExRes::makeIsolated();
    auto* screen = ExScreen::createIsolated(&parent, scope);
    screen->setGeometry(0, 0, 320, 200);
    screen->setTitle("Monitor");
    auto* panel = ExPanel::create(screen);
    panel->setGeometry(8, 8, 304, 184);
    panel->setId("status");
    return screen;
}
```

`addMonitor()`가 반환된 뒤에도 화면과 패널이 저장소를 공유합니다. 반환된 화면에서 `findById("status")`로 패널을 찾을 수 있습니다.
