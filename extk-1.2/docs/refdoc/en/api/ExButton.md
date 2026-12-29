# ExButton class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExButton.md)

Display an image and text on a button and enable or disable it.

[libex2/exux/exbutton.h](../../../../libex2/exux/exbutton.h) · [libex2/exux/exbutton.cpp](../../../../libex2/exux/exbutton.cpp)

The [inheritance chain](ClassHierarchy.md#libextk) is [ExWidget](ExWidget.md) → [ExBasic](ExBasic.md) → [ExLabel](ExLabel.md) → `ExButton`. `ExButton` inherits image and text rendering from `ExLabel`. Set `src` to draw text over an image or leave it empty to show only the text.

In C++, initialize an `ExButton` and link a listener to [Ex_CbActivate](ExCallback.md#ex_cbactivate). [The XML `<Button>` tag](ClassHierarchy.md#palette-and-xml-tags) creates an [`ExXmlButton`](#exxmlbutton), which derives directly from `ExBasic` and handles clicks with `onClick`.

By default, the button uses EXGL to center its label. Without a font, the label is invisible. Set the default font before drawing, as in the [PNG example](README.md#examples). When using a [bitmap pack](../app/appdemo.md#exgl), load it with `exglLoadFonts()` and check coverage with `exglHasGlyphs()` before starting any drawing threads.

[`init`](#init) · [`create`](#create) · [`getText`](#gettext) · [`setText`](#settext) · [`getSrc`](#getsrc) · [`setSrc`](#setsrc) · [`getFit`](#getfit) · [`setFit`](#setfit) · [`setEnabled`](#setenabled) · [`isEnabled`](#isenabled) · [`linkGroup`](#linkgroup) · [`ExXmlButton`](#exxmlbutton)

## init

Initialize a C++ button and register its default drawing function.

**Synopsis**

```cpp
#include <exux2.h>

uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
```

**Arguments**

- `parent` — The parent widget. Pass `nullptr` to initialize the button without a parent.
- `name` — The widget name. The button copies the string. If you pass `nullptr`, it uses its address as the name.
- `text` — The text to display. The button copies the string and treats `nullptr` as an empty string.
- `id` — The widget's integer ID. It defaults to `0` and is independent of the ID assigned by a button group.

**Library**

`libextk` → `libex2`

**Description**

[ExBasic::initBasic()](../../../../libex2/exux/exbasic.cpp) calls [ExWidget::init()](ExWidget.md#init). The button inherits the resource scope of its nearest `ExBasic` ancestor in the same `ExWindow`. It can use the document’s fonts and images even when an intervening widget such as [ExListView](ExListView.md) derives directly from `ExWidget`. The shared `drawFunc` calls [ExButton::paint()](../../../../libex2/exux/exbutton.cpp), which draws the background, image, and text in that order.

The button sets `Ex_Selectable`, `Ex_AutoHighlight`, and `Ex_FocusRender`. The string ID returned by [`getId()`](ExBasic.md#setid) starts as the widget name. The integer `button.id` stores the supplied `id` argument. Set the position and size when laying out the parent's children. To use the application's skin, replace `drawFunc` after initialization. Reinitializing a destroyed button does not restore its group membership.

`init()` copies the name into the initial string ID. If several buttons on one `ExScreen` share that name, assign unique IDs with [setId()](ExBasic.md#setid) and check the result.

**Returns**

The result of `ExWidget::init()`, which returns `0` on success or `1` if it cannot store the name.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButton::create`](#create) · [`ExButton::setText`](ExButton.md#settext) · [`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExButtonGroup::addButton`](ExButtonGroup.md#addbutton) · [Examples](#examples)

## create

Allocate a C++ button under a parent widget.

**Synopsis**

```cpp
#include <exux2.h>

static ExButton* create(ExWidget* parent);
```

**Arguments**

- `parent` — The parent widget. Pass `nullptr` to create the button without a parent.

**Library**

`libextk` → `libex2`

**Description**

Calls `init(parent, "ExButton", "")` on a new button and sets `Ex_FreeMemory`. After the parent destroys the button or you call [destroy()](ExWidget.md#destroy), `ExApp::collect()` reclaims the memory. Do not delete the button directly.

The base of `ExButton::klass` is `ExLabel::klass`. The XML registry has no entry for `ExButton`. The XML `<Button>` tag creates an `ExXmlButton`.

**Returns**

An `ExButton*` on success or `nullptr` if `init()` fails. Failure to allocate the object throws `std::bad_alloc`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButton::init`](#init) · [Widget hierarchy](ClassHierarchy.md#libextk) · [Examples](#examples)

## getText

Get the button label.

**Synopsis**

```cpp
#include <exux2.h>

const char* getText() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

The pointer refers to the internal buffer of a `std::string` owned by the button. Do not free it. To keep the string, copy it before changing the label or reinitializing the button.

**Returns**

A read-only, null-terminated string, or an empty string if the button has no label. The return type is `const char*` for `ExButton::getText()` and `const std::string&` for `ExLabel::getText()`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButton::setText`](ExButton.md#settext) · [`ExButton::init`](ExButton.md#init) · [Examples](#examples)

## setText

Change the button label.

**Synopsis**

```cpp
#include <exux2.h>

void setText(const char* text);
void setText(const std::string& v);
```

**Arguments**

- `text` — The string to copy. `nullptr` specifies an empty string.
- `v` — The string passed to the overload inherited from `ExLabel`.

**Library**

`libextk` → `libex2`

**Description**

The `const char*` overload replaces the text and requests a redraw only if the text changes. Both overloads update the same label and preserve the button size and image settings.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButton::getText`](ExButton.md#gettext) · [`ExButton::init`](ExButton.md#init) · [Examples](#examples)

## getSrc

Get the image resource ID.

**Synopsis**

```cpp
#include <exux2.h>

const std::string& getSrc() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

Inherited from `ExLabel`. The image resource ID is independent of the button’s integer `id`.

**Returns**

A read-only reference to the string stored by the widget. The default is an empty string.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExLabel::setSrc`](#setsrc) · [`ExLabel::getFit`](#getfit) · [Examples](#examples)

## setSrc

Choose an image to draw behind the text.

**Synopsis**

```cpp
#include <exux2.h>

void setSrc(const std::string& v);
```

**Arguments**

- `v` — An image ID registered in the widget’s resource scope. An empty string clears the selection.

**Library**

`libextk` → `libex2`

**Description**

Inherited from `ExLabel`. Load the file with `ExRes::loadImage()`, then pass its registered ID. After `setSrc("")`, `ExButton` and the XML `<Label>` widget display only text. An `ExLabel` created by the XML `<Image>` tag draws a placeholder if no image is available.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExLabel::getSrc`](#getsrc) · [`ExLabel::setFit`](#setfit) · [Examples](#examples)

## getFit

Get the image fit mode.

**Synopsis**

```cpp
#include <exux2.h>

int32 getFit() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

Inherited from `ExLabel`. The mode controls the position and size of the image independently of text alignment.

**Returns**

The current fit mode. The default is `ExFitContain`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExLabel::setFit`](#setfit) · [`ExLabel::getSrc`](#getsrc) · [Examples](#examples)

## setFit

Position and scale the image within the widget.

**Synopsis**

```cpp
#include <exux2.h>

void setFit(int32 v);
```

**Arguments**

- `v` — A mode defined in [ExFit](../../../../libex2/exux/exbasic.h).

**Library**

`libextk` → `libex2`

**Description**

Inherited from `ExLabel`. The widget clips the image to its bounds. In XML, set the `fit` attribute on `<Image>` and `<Label>`.

| C++ | XML | Placement |
| --- | --- | --- |
| `ExFitNone` | `none` | Place the image at its original size in the upper left. |
| `ExFitStretch` | `stretch` | Scale the width and height independently to fill the widget. |
| `ExFitContain` | `contain` | Scale the entire image to fit, preserve its aspect ratio, and center it. |
| `ExFitCenter` | `center` | Center the image at its original size. |

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExLabel::getFit`](#getfit) · [`ExLabel::setSrc`](#setsrc) · [Examples](#examples)

## setEnabled

Enable or disable the button.

**Synopsis**

```cpp
#include <exux2.h>

void setEnabled(bool enable);
```

**Arguments**

- `enable` — `true` clears `Ex_Ghost` and `false` sets it.

**Library**

`libextk` → `libex2`

**Description**

Calls `damage()` after setting the state. This function leaves `Ex_Blocked` unchanged, so a blocked button remains disabled even if you pass `true`. Listeners on disabled buttons may still receive pointer events. Check `isEnabled()` before executing a command.

`ExButton::setEnabled()` changes `Ex_Ghost`. [ExBasic::setEnabled()](ExBasic.md#setenabled) and `setProp("enabled", …)` change `Ex_Blocked`. Both setters are nonvirtual, so the type used for the call determines which flag changes.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButton::isEnabled`](ExButton.md#isenabled) · [`ExButtonGroup::setCheckedId`](ExButtonGroup.md#setcheckedid) · [Examples](#examples)

## isEnabled

Determine whether the button is enabled from its own flags.

**Synopsis**

```cpp
#include <exux2.h>

bool isEnabled() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

Checks only `Ex_Ghost` and `Ex_Blocked` on the button. To check ancestor state, visibility, and focus eligibility as well, specify a scope with `ExFocusScope::available()`.

**Returns**

`true` if both flags are clear, or `false` if either is set.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExFocusScope::available`](ExFocusScope.md#available) · [Examples](#examples)

## linkGroup

Register the activation listener that manages this button’s group membership.

**Synopsis**

```cpp
#include <exux2.h>

template <typename A>
ExLink linkGroup(const ExWeakLife& life, A* receiver,
                          uint32(A::*method)(ExWidget*, ExCbInfo*));
```

**Arguments**

- `life` — A token that expires no later than the receiver’s lifetime.
- `receiver` — The object that manages the group. The button does not own it.
- `method` — A member function of the receiver that accepts the button and callback information.

**Library**

`libextk` → `libex2`

**Description**

Use [ExButtonGroup::addButton()](ExButtonGroup.md#addbutton) in an application. Use `linkGroup()` when implementing custom group behavior. Each button can have one live group link. To link another group, unlink the existing registration or invalidate its lifetime token first.

The function calls [ExWidget::link()](ExWidget.md#link) with `Ex_CbActivate` and priority `3U`. Discarding the handle leaves the registration active. The same listener can run during several phases of a press and release. Check `info->type == Ex_CbActivate` and the button’s enabled state before committing a selection.

**Returns**

Returns an `ExLink` handle for the registered listener on success. Returns an empty handle if a live group link already exists, the button has been destroyed, the token has expired, or either `receiver` or `method` is null. An existing link remains active.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExLink::linked`](ExLink.md#linked) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`ExButtonGroup::addButton`](ExButtonGroup.md#addbutton) · [Examples](#examples)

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

`parent` is the button’s parent widget. `v` contains its UTF-8 caption.

**Library**

`libextk` → `libex2`

**Description**

The XML tag `<Button>` creates an [ExXmlButton](../../../../libex2/exux/exbasic.h). It derives directly from [ExBasic](ExBasic.md) and centers the caption from its `text` property. For an image and a caption together, use the C++ `ExButton` derived from [ExLabel](ExLabel.md).

The [input handler](../../../../libex2/exux/exbasic.cpp) maps `Ex_CbButPress`, `Ex_CbButRelease`, and `Ex_CbActivate` to `ExEvent::Press`, `ExEvent::Release`, and `ExEvent::Click`, respectively. Each carries the integer 0. Canceled activation skips the click. Register a handler with [on()](ExBasic.md#on) or specify `onPress`, `onRelease`, and `onClick` names in XML.

**Returns**

`create()` returns a pointer to the new `ExXmlButton`. `getText()` returns a const reference to its stored string. `setText()` returns no value.

**Classification**

Shared widgets. Use on the GUI thread.

**See also**

[`ExXmlButton`](ExXmlButton.md) · [`ExBasic::setEnabled`](ExBasic.md#setenabled) · [`ExEvent`](ExBasic.md#exevent) · [`ExDoc`](ExDoc.md) · [Examples](#examples)

## Examples

![Activation changes Confirm to Confirmed and disables the button. reset() enables it again.](img/ExButton.svg)

Call `setup()` once after initializing the parent. `setup()` returns `false` if button initialization or listener registration fails. Each confirmation changes only the label and enabled state, so the listener stays registered.

```cpp
#include <exux2.h>

// Store this button as a member of its parent and allow a single confirmation.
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

The label stays `Confirm` while the button is pressed. Completing the click changes it to `Confirmed` and removes the button from focus traversal. Call `reset()` at the start of the next operation to enable confirmation again.

For a custom group, let the receiver manage the lifetime token. Call `observer.attach(button)` twice on a button with no group. Only the first handle is linked. Activating the button records its ID in `lastId`. Calling `observer.life.invalidate()` unlinks every group listener registered with that lifetime.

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

The next example uses the same image on a label and a button that share the default resource scope. Initialize both widgets, set the default font, and pass an image file path to `showPhoto()`. Calling `button.setSrc("")` removes the image from just the button.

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

[focus.cpp](../../../../libex2/exux/tests/focus.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exbutton-class) · [API index](README.md)
