# ExXmlDialog 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExXmlDialog.md)

XML의 `<Dialog>`는 자식 위젯을 담는 [ExContainer](ExContainer.md)입니다. 편집할 때는 화면 안에 그대로 표시하고, 사용자 응답을 받을 때는 [open()](#open)으로 비동기 모달 세션을 시작합니다.

[libex2/exux/exxmldialog.h](../../../../libex2/exux/exxmldialog.h) · [libex2/exux/exxmldialog.cpp](../../../../libex2/exux/exxmldialog.cpp) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp) · [`<Dialog>`](../../../../extkbldr/WIDGETS.md#dialog-exxmldialog)

[`create`](#create) · [`setTitle`](#settitle) · [`open`](#open) · [`isActive`](#isactive) · [`accept`](#accept) · [`setVisible`](#setvisible)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlDialog* create(ExWidget* parent);
static const ExClass klass;
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 대화상자를 담을 부모 위젯입니다.

**Library**

`libextk` → `libex2`

**Description**

부모에 대화상자를 붙입니다. [setGeometry()](ExContainer.md#setgeometry)로 영역을 정하고 안에 버튼이나 입력란을 배치합니다. 모달로 열 때만 표시하려면 처음에 [setVisible(false)](#setvisible)를 호출합니다.

**Returns**

`create()`는 새 대화상자의 포인터를 반환하고 `uiClass()`는 `&ExXmlDialog::klass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setTitle`](#settitle) · [`open`](#open) · [`ExXmlButton`](ExXmlButton.md) · [예제](#examples)

## setTitle

**Synopsis**

```cpp
#include <exux2.h>

void setTitle(const std::string& text);
const std::string& getTitle() const noexcept;
```

**Arguments**

`text`는 대화상자에 표시할 제목입니다.

**Library**

`libextk` → `libex2`

**Description**

XML의 `title` 속성에 대응하는 제목을 저장하고 다시 그리기를 요청합니다. 제목은 대화상자 위쪽 최대 32픽셀 영역에 그리므로 자식 위젯은 그 아래에 배치합니다.

**Returns**

`setTitle()`은 반환값이 없습니다. `getTitle()`은 제목 문자열의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`create`](#create) · [`ExContainer::setGeometry`](ExContainer.md#setgeometry) · [예제](#examples)

## open

**Synopsis**

```cpp
#include <exux2.h>

bool open(ExWidget* initialFocus = nullptr);
```

**Arguments**

`initialFocus`는 처음 포커스를 받을 위젯입니다. `nullptr`이거나 포커스를 받을 수 없으면 포커스 범위에서 다음 대상을 찾습니다.

**Library**

`libextk` → `libex2`

**Description**

원래 부모 아래에 [모달 배경](ExDialog.md#createbackdrop)을 만들고 대화상자와 자식을 함께 옮긴 다음 [openInline()](ExDialog.md#open)으로 세션을 시작합니다. 사용자 응답은 [ExEvent::Change](ExBasic.md#exevent)로 받습니다.

부모와 대화상자가 살아 있으면 세션이 끝날 때 대화상자를 숨기고 원래 부모의 마지막 자식으로 되돌린 뒤 완료 이벤트를 보냅니다.

**Returns**

세션을 시작하면 `true`를 반환합니다. 부모나 윈도우가 없거나, 대화상자가 이미 열려 있거나 비활성 상태이면 `false`를 반환합니다. 배경을 만들지 못하거나 세션을 시작하지 못해도 `false`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`isActive`](#isactive) · [`accept`](#accept) · [`setVisible`](#setvisible) · [예제](#examples)

## isActive

**Synopsis**

```cpp
#include <exux2.h>

bool isActive() const;
```

**Arguments**

인자가 없습니다.

**Library**

`libextk` → `libex2`

**Description**

모달 배경의 수명과 [ExDialog::isActive()](ExDialog.md#isactive)를 확인합니다. 같은 윈도우에서 다른 대화상자를 그 위에 열면 아래쪽 대화상자의 세션은 유지되지만 입력을 받지 않습니다.

**Returns**

이 대화상자의 모달 배경이 현재 활성 상태이면 `true`, 그 밖에는 `false`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`open`](#open) · [`accept`](#accept) · [예제](#examples)

## accept

**Synopsis**

```cpp
#include <exux2.h>

void accept();
void reject();
```

**Arguments**

인자가 없습니다.

**Library**

`libextk` → `libex2`

**Description**

활성 세션에서 `accept()`는 확인으로, `reject()`는 취소로 종료합니다. `onChange` 처리기는 확인 시 `1`, 취소 시 `0`을 받습니다. [isActive()](#isactive)가 `false`이면 두 함수 모두 아무 동작도 하지 않습니다.

**Returns**

두 함수 모두 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`open`](#open) · [`isActive`](#isactive) · [`ExBasic::on`](ExBasic.md#on) · [예제](#examples)

## setVisible

**Synopsis**

```cpp
#include <exux2.h>

void setVisible(bool show) override;
```

**Arguments**

`show`가 `true`이면 표시하고 `false`이면 숨깁니다.

**Library**

`libextk` → `libex2`

**Description**

`setVisible(true)`는 대화상자를 표시할 뿐 모달 세션을 시작하지 않습니다. 모달 배경이 살아 있을 때 `setVisible(false)`를 호출하면 [배경을 숨겨](ExDialog.md#setvisible) 세션을 취소합니다.

**Returns**

반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`open`](#open) · [`accept`](#accept) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [예제](#examples)

## Examples

표시 중인 윈도우의 부모 위젯에 대화상자를 만들고 버튼 두 개를 연결합니다.

```cpp
#include <exux2.h>

ExXmlDialog* addQuestion(ExWidget& parent) {
    auto* dialog = ExXmlDialog::create(&parent);
    dialog->setGeometry(16, 16, 224, 96);
    dialog->setVisible(false);
    dialog->setTitle("Save changes?");
    auto* save = ExXmlButton::create(dialog);
    save->setGeometry(8, 40, 100, 40);
    save->setText("Save");
    save->on(ExEvent::Click, [dialog](ExBasic&, int32) { dialog->accept(); });
    auto* cancel = ExXmlButton::create(dialog);
    cancel->setGeometry(116, 40, 100, 40);
    cancel->setText("Cancel");
    cancel->on(ExEvent::Click, [dialog](ExBasic&, int32) { dialog->reject(); });
    dialog->on(ExEvent::Change, [dialog](ExBasic&, int32 result) {
        dialog->setTitle(result ? "Confirmed" : "Canceled");
    });
    return dialog;
}
```

반환된 대화상자에서 `open()`을 호출하고 `Save` 또는 `Cancel`을 누릅니다. 다시 `open()`을 호출하면 이전 응답에 따라 제목이 `Confirmed` 또는 `Canceled`로 표시됩니다.
