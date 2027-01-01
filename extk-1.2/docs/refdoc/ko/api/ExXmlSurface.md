# ExXmlSurface 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExXmlSurface.md)

XML의 `<Surface>`는 첫 프레임을 표시하기 전까지 안내 문구를 보여 줍니다. `ExXmlSurface`는 [ExBasic](ExBasic.md)을 상속하고 내부 [ExSurface](ExSurface.md)를 통해 프레임을 받습니다.

[libex2/exux/exxmlsurface.h](../../../../libex2/exux/exxmlsurface.h) · [libex2/exux/exxmlsurface.cpp](../../../../libex2/exux/exxmlsurface.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`setGeometry`](#setgeometry) · [`setPlaceholder`](#setplaceholder) · [`producer`](#producer) · [`present`](#present)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlSurface* create(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 새 위젯의 부모입니다.

**Library**

`libexux` → `libex2`

**Description**

외부 위젯을 부모에 붙이고 프레임을 표시할 `ExSurface`를 자식으로 초기화합니다. 안내 문구의 기본값은 빈 문자열입니다. 초기화에 성공하면 [producer()](#producer)로 발행 핸들을 얻을 수 있습니다.

**Returns**

`create()`는 새 `ExXmlSurface`의 포인터를 반환합니다. 내부 위젯을 초기화하지 못하면 `nullptr`를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다. `uiClass()`는 `&ExXmlSurface::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setPlaceholder`](#setplaceholder) · [`producer`](#producer) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## setGeometry

**Synopsis**

```cpp
#include <exux2.h>

void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`x`와 `y`는 부모 기준 왼쪽 위 좌표이며 `w`와 `h`는 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libexux` → `libex2`

**Description**

프레임을 표시하는 자식 위젯은 부모 기준 `(0, 0)`에서 너비와 높이를 외부 위젯에 맞춥니다. 원본 프레임과 표시 영역의 크기가 다르면 프레임을 가로와 세로로 늘리거나 줄여 영역을 채웁니다.

**Returns**

반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExBasic::setGeometry`](ExBasic.md#setgeometry) · [`present`](#present) · [예제](#examples)

## setPlaceholder

**Synopsis**

```cpp
#include <exux2.h>

void setPlaceholder(const std::string& text);
const std::string& getPlaceholder() const noexcept;
```

**Arguments**

`text`는 첫 프레임을 기다리는 동안 표시할 UTF-8 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

문구를 복사하고 갱신을 요청합니다. [present()](#present)가 처음 성공하기 전에는 위젯 중앙에 문구가 보입니다. 그 뒤에는 문구를 바꿔도 프레임 위에 표시하지 않습니다.

**Returns**

`setPlaceholder()`는 반환값이 없습니다. `getPlaceholder()`는 저장한 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`present`](#present) · [예제](#examples)

## producer

**Synopsis**

```cpp
#include <exux2.h>

ExSurface::Producer producer() const noexcept;
```

**Arguments**

인자가 없습니다.

**Library**

`libexux` → `libex2`

**Description**

GUI 스레드에서 핸들을 얻은 뒤 작업 스레드에는 핸들의 복사본만 전달합니다. 작업 스레드는 [publish()](ExSurface.md#producerpublish)의 콜백에서 빌린 이미지 전체에 프레임을 채웁니다. 콜백이 끝나면 이미지 포인터를 보관하거나 다시 사용하지 않습니다.

**Returns**

내부 `ExSurface`의 발행 핸들을 값으로 반환합니다. 위젯을 파괴한 뒤 기존 핸들로 `publish()`를 호출하면 `false`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`present`](#present) · [`ExSurface::producer`](ExSurface.md#producer) · [예제](#examples)

## present

**Synopsis**

```cpp
#include <exux2.h>

bool present();
```

**Arguments**

인자가 없습니다.

**Library**

`libexux` → `libex2`

**Description**

GUI 타이머 등에서 호출하면 가장 최근에 발행한 새 프레임으로 교체하고 다시 그리기를 요청합니다. 처음 교체할 때는 반투명 픽셀 뒤에 안내 문구가 남지 않도록 외부 위젯도 갱신합니다. 새 프레임이 없으면 현재 표시를 유지합니다.

**Returns**

새 프레임을 받아들였으면 `true`, 새 프레임이 없으면 `false`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`producer`](#producer) · [`ExSurface::present`](ExSurface.md#present) · [예제](#examples)

## Examples

GUI 스레드에서 `addPreview(parent)`를 호출합니다. 반환한 `preview`가 유효하면 `preview->producer()`로 얻은 핸들을 작업 스레드에 복사해 `publishBlue()`에 전달합니다.

```cpp
#include <exux2.h>

ExXmlSurface* addPreview(ExWidget& parent) {
    auto* preview = ExXmlSurface::create(&parent);
    if (!preview) return nullptr;
    preview->setGeometry(8, 8, 320, 180);
    preview->setPlaceholder("Waiting for video");
    return preview;
}

bool publishBlue(ExSurface::Producer out) {
    return out.publish(160, 90, [](ExglCtx::Surface* image) {
        return image->fill(0xff2050c0U);
    });
}
```

발행에 성공한 뒤 GUI 타이머에서 `preview->present()`를 호출하면 `Waiting for video`가 사라지고 320×180픽셀 영역이 파란색으로 채워집니다. 새 프레임을 발행하기 전까지 다음 호출은 `false`를 반환합니다.
