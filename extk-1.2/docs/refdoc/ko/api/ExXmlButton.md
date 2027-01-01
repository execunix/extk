# ExXmlButton 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExXmlButton.md)

XML에서 `<Button>`을 추가하면 [ExBasic](ExBasic.md)을 직접 상속한 `ExXmlButton`이 문구를 가운데에 그립니다. 이미지 위에 문구를 표시하는 C++ 버튼은 [ExButton](ExButton.md)입니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [`<Button>`](../../../../extkbldr/WIDGETS.md#button-exxmlbutton)

[`create`](#create) · [`setText`](#settext)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExXmlButton() noexcept;
static ExXmlButton* create(ExWidget* parent);
static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 버튼을 붙일 부모 위젯입니다.

**Library**

`libexux` → `libex2`

**Description**

생성자는 선택과 자동 강조 플래그를 켭니다. `create()`는 버튼을 동적으로 할당하고 부모에 붙인 뒤 그리기와 입력 처리를 연결합니다. 버튼 영역은 [setGeometry()](ExBasic.md#setgeometry)로 정합니다.

[on()](ExBasic.md#on)으로 `ExEvent::Press`, `ExEvent::Release`, `ExEvent::Click`을 처리합니다. XML 속성은 각각 `onPress`, `onRelease`, `onClick`입니다. 세 이벤트 모두 정수 인자로 0을 전달합니다. 포인터 조작이 취소되면 클릭을 보내지 않습니다.

**Returns**

`create()`는 새 버튼의 포인터를 반환하고 `uiClass()`는 `&ExXmlButton::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setText`](#settext) · [`ExBasic::ExEvent`](ExBasic.md#exevent) · [`ExBasic::on`](ExBasic.md#on) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(const std::string& v);
const std::string& getText() const noexcept;
```

**Arguments**

`v`는 버튼에 표시할 UTF-8 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

`setText()`는 XML의 `text` 속성에 대응하는 문구를 저장하고 다시 그리기를 요청합니다. 글꼴과 글자 크기는 [setFont()](ExBasic.md#setfont)와 `setFontSize()`로 지정합니다.

**Returns**

`setText()`는 반환값이 없습니다. `getText()`는 버튼이 보관한 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`create`](#create) · [`ExBasic::setEnabled`](ExBasic.md#setenabled) · [`ExButton`](ExButton.md) · [예제](#examples)

## Examples

초기화한 부모 위젯에 버튼을 붙이고 클릭 처리기를 등록합니다.

```cpp
#include <exux2.h>

ExXmlButton* addApplyButton(ExWidget& parent) {
    auto* button = ExXmlButton::create(&parent);
    button->setGeometry(12, 12, 112, 40);
    button->setText("Apply");
    button->on(ExEvent::Click, [button](ExBasic&, int32) {
        button->setText("Applied");
        button->setEnabled(false);
    });
    return button;
}
```

`Apply`를 누르면 문구가 `Applied`로 바뀌고 버튼이 비활성화됩니다.
