# ExXmlButton class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExXmlButton.md)

The XML tag `<Button>` creates an `ExXmlButton`, which derives directly from [ExBasic](ExBasic.md) and centers its caption. Use the C++ [ExButton](ExButton.md) to display text over an image.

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

`parent` is the parent widget for the button.

**Library**

`libextk` → `libex2`

**Description**

The constructor enables selection and automatic highlighting. `create()` allocates the button, attaches it to its parent, and connects drawing and input handling. Set the bounds with [setGeometry()](ExBasic.md#setgeometry).

Use [on()](ExBasic.md#on) to handle `ExEvent::Press`, `ExEvent::Release`, and `ExEvent::Click`. Their XML attributes are `onPress`, `onRelease`, and `onClick`, respectively. All three events pass 0 as the integer argument. A canceled pointer gesture does not generate a click.

**Returns**

`create()` returns a pointer to the new button. `uiClass()` returns `&ExXmlButton::klass`.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`setText`](#settext) · [`ExBasic::ExEvent`](ExBasic.md#exevent) · [`ExBasic::on`](ExBasic.md#on) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(const std::string& v);
const std::string& getText() const noexcept;
```

**Arguments**

`v` is the UTF-8 caption for the button.

**Library**

`libextk` → `libex2`

**Description**

`setText()` stores the caption corresponding to the XML `text` attribute and requests a redraw. Set the font and size with [setFont()](ExBasic.md#setfont) and `setFontSize()`.

**Returns**

`setText()` has no return value. `getText()` returns a const reference to the string stored by the button.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`create`](#create) · [`ExBasic::setEnabled`](ExBasic.md#setenabled) · [`ExButton`](ExButton.md) · [Examples](#examples)

## Examples

Attach a button to an initialized parent and register a click handler.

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

Clicking `Apply` changes the caption to `Applied` and disables the button.
