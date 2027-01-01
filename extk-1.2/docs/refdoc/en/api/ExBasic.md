# ExBasic class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExBasic.md)

Find an [ExLabel](ExLabel.md) with `findById("status")` on its screen after declaring `id="status"` in XML or calling `setId("status")` in C++. `ExBasic` extends [ExWidget](ExWidget.md) with string IDs, property access, edge anchors, and event handling.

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

`v` is the new string ID. An empty string clears the ID and the name.

**Library**

`libexux` → `libex2`

**Description**

`setId()` updates both the widget name and the string ID. If the new ID is nonempty and differs from the current ID, the search for duplicates starts at the nearest `ExScreen`, including the widget itself if it is a screen. Separate sibling screens in one window can reuse an ID. A widget outside any `ExScreen` skips this duplicate check.

Calling `setName()` alone leaves `getId()` unchanged. The integer `id` of [ExButton](ExButton.md#init) and the ID registered with a [button group](ExButtonGroup.md#addbutton) are independent. Explicit XML IDs also follow the [document loader’s](ExDoc.md) identifier rules.

**Returns**

`setId()` returns `true` on success. An embedded NUL, a duplicate ID, or failure to store the name returns `false` and preserves both previous values. A fixed name buffer must include space for the terminating NUL. `getId()` returns a const reference to the widget’s string.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`findById`](#findbyid) · [`setProp`](#setprop) · [`ExWidget::init`](ExWidget.md#init) · [Examples](#examples)

## findById

**Synopsis**

```cpp
#include <exux2.h>

ExBasic* findById(const std::string& wid);
const ExBasic* findById(const std::string& wid) const;
```

**Arguments**

`wid` is the case-sensitive string ID to match.

**Library**

`libexux` → `libex2`

**Description**

A depth-first search checks this widget first, then its children in order. It follows `ExBasic` children and crosses the [ExDialog](ExDialog.md) inserted for an open XML dialog to reach the inner `ExXmlDialog`. It skips destroyed widgets and does not descend through arbitrary `ExWidget` intermediaries.

A detached child no longer appears under its previous parent. If reattaching a widget introduces a duplicate ID, traversal order determines the result. `findById("")` can match an empty ID. Use `find()` on [ExDoc](ExDoc.md) to exclude empty IDs.

**Returns**

The first matching widget, or `nullptr` if none matches. Calling the const overload returns `const ExBasic*`. The pointer does not extend the widget’s lifetime.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setId`](#setid) · [`ExDoc`](ExDoc.md) · [Examples](#examples)

## setProp

**Synopsis**

```cpp
#include <exux2.h>

virtual const ExClass* uiClass() const;
bool setProp(const char* name, const std::string& text, std::string& err);
bool getProp(const char* name, std::string& out) const;
```

**Arguments**

`name` is a NUL-terminated property name. `text` uses the XML value syntax. `err` receives a diagnostic and `out` receives the formatted property value.

**Library**

`libexux` → `libex2`

**Description**

The [class descriptor](ExRegistry.md) returned by `uiClass()` includes access to inherited properties. `setProp()` checks the property’s type and range before calling its setter. For `id` it also checks [setId()](#setid) for failure. Assigning a resource ID neither loads a file nor verifies that the resource exists.

For example, `setProp("fontSize", "18", err)` sets the font size to 18 pixels. `getProp()` formats the current value, so the spelling can differ from the input.

**Returns**

Both property functions return `true` on success. An unknown name returns `false` and leaves `out` unchanged for `getProp()`. `setProp()` also returns `false` for invalid values or a failed ID change. Read `err` when `setProp()` fails.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setId`](#setid) · [`ExLabel::createImage`](ExLabel.md#createimage) · [Examples](#examples)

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

`x` and `y` locate the widget within its parent. `w` and `h` specify width and height. `v` changes one of these values in pixels.

**Library**

`libexux` → `libex2`

**Description**

Each single-value setter calls `setGeometry()` while preserving the other coordinates and dimensions. Resizing an `ExContainer` applies its children’s [anchors](#setanchor). The XML loader and [generated code](ExCodegen.md) set ordinary properties such as `selected` and `fontSize` before the first layout.

**Returns**

The getters return the current coordinates or dimensions in pixels. The setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setAnchor`](#setanchor) · [`ExLayout`](ExLayout.md) · [Examples](#examples)

## setAnchor

**Synopsis**

```cpp
#include <exux2.h>

void setAnchor(uint32 v);
uint32 getAnchor() const noexcept;
```

**Arguments**

`v` combines the bits `ExAnchorLeft`, `ExAnchorRight`, `ExAnchorTop`, and `ExAnchorBottom`. `ExAnchorNone` is zero.

**Library**

`libexux` → `libex2`

**Description**

The default is `ExAnchorLeft | ExAnchorTop`. When the parent container changes size, a single anchor on an axis preserves that margin and the widget’s size. Opposing anchors resize the widget to preserve both margins. With neither edge anchored, the position and size on that axis remain unchanged.

If the parent shrinks below the sum of both margins, the size clamps to zero. Enlarging the parent restores the size from the saved margins. Editing only the other axis preserves these margins.

**Returns**

`getAnchor()` returns only the four edge bits. `setAnchor()` returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setGeometry`](#setgeometry) · [`ExGridLayout`](ExGridLayout.md) · [Examples](#examples)

## setEnabled

**Synopsis**

```cpp
#include <exux2.h>

void setEnabled(bool v);
bool getEnabled() const noexcept;
bool getVisible() const noexcept;
```

**Arguments**

Set `v` to `false` to block input.

**Library**

`libexux` → `libex2`

**Description**

`setEnabled(false)` sets `Ex_Blocked` and releases capture, repeat, and focus. A blocked container prevents its children from receiving input without changing their flags or colors. [ExButton::setEnabled()](ExButton.md#setenabled) changes `Ex_Ghost`, so the type used to call the setter matters.

**Returns**

`getEnabled()` returns `true` when this widget has neither `Ex_Ghost` nor `Ex_Blocked`. `getVisible()` returns its own visibility flag. See [ExFocusScope](ExFocusScope.md) for input eligibility including ancestors. `setEnabled()` returns no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExButton::isEnabled`](ExButton.md#isenabled) · [`ExFocusScope`](ExFocusScope.md) · [Examples](#examples)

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

`v` specifies a font resource ID, a size in pixels, or a foreground color in `0xAARRGGBB` format.

**Library**

`libexux` → `libex2`

**Description**

An empty ID selects the [default font](ExRes.md#font) for `ExLabel`. A nonpositive size and a zero foreground color select the theme’s font size and text color, respectively. The XML [list view](ExListView.md#init) applies only specified properties to row text, with defaults of 14 pixels and white. Setters signal the change with `textStyleChanged()`.

**Returns**

Getters return the configured ID, size, or color. Fallbacks used for drawing can differ. Setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExLabel::setText`](ExLabel.md#settext) · [`ExRes::ensureDefaultFont`](ExRes.md#ensuredefaultfont) · [Examples](#examples)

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

`v` is a background or border color in `0xAARRGGBB` format, or a border width or corner radius in pixels.

**Library**

`libexux` → `libex2`

**Description**

The base implementation sets `Ex_Opaque` for a background alpha of 255 and a zero radius, except on `ExXmlButton`. A change in opacity requests recomputation of the obscured area. Keep these setters and `damage()` outside [draw callbacks](ExCallback.md#exdrawfunc).

**Returns**

Getters return the configured color or pixel value. Setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`setFont`](#setfont) · [`ExRender`](ExRender.md) · [Examples](#examples)

## drawText

**Synopsis**

```cpp
#include <exux2.h>

// protected
void drawText(ExglCtx& gl, std::string_view text, const ExglCtx::Rect& rc,
              ExHAlign ha, ExVAlign va, uint32 argb, float64 px = 0.) const;
```

**Arguments**

`gl` is the drawing object passed to `paint()`. `text` refers to UTF-8 bytes that must remain valid for the duration of the call. The text needs no null terminator.

`rc` is the alignment rectangle. `ha` specifies horizontal alignment (`ExAlignLeft`, `ExAlignCenter`, or `ExAlignRight`), and `va` specifies vertical alignment (`ExAlignTop`, `ExAlignMiddle`, or `ExAlignBottom`). `argb` is a color including alpha in `0xAARRGGBB` format. `px` is the font size in pixels.

**Library**

`libexux` → `libex2`

**Description**

Call `drawText()` from a derived widget’s `paint()` to draw a single line in the widget’s font. If `px` is zero or negative, the function uses the widget’s font size or the theme default if the widget has no size set. The function lays out the line with [`ExTextLayout`](ExTextLayout.md#shape) and aligns it within `rc`. It draws nothing if the text is empty, the font is unavailable, or layout fails.

**Returns**

No return value.

**Classification**

Protected member of the common widget base class. Use when painting on the GUI thread.

**See also**

[`setFont`](#setfont) · [`ExTextLayout`](ExTextLayout.md) · [`exDrawText`](AppGl.md#exdrawtext) · [Examples](#examples)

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

`ev` identifies the event. `attr` is a NUL-terminated XML attribute name. `out` receives the matching event.

**Library**

`libexux` → `libex2`

**Description**

`Click`, `Change`, `Press`, and `Release` correspond to `onClick`, `onChange`, `onPress`, and `onRelease`. `Max` counts the entries. Pass only the four valid event values to `on()` and `emit()`.

Use `ExEventBit(ev)` to build an event mask and `uiClass()->hasEvent(ev)` to query support. XML `<Button>` creates an `ExXmlButton` that reports presses, releases, and clicks. A C++ [ExButton](ExButton.md) uses an `Ex_CbActivate` listener.

**Value**

`ExEventBit()` returns the bit at the event’s index. The name functions return the XML attribute or a C++ spelling such as `"ExEvent::Click"`, or `"?"` for an out-of-range value. `exEventFromAttr()` sets `out` and returns `true` on a match. Otherwise it leaves `out` unchanged and returns `false`.

**Classification**

Event type and conversion functions.

**See also**

[`on`](#on) · [`ExRegistry`](ExRegistry.md) · [Examples](#examples)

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

`ev` selects an [event](#exevent), `h` supplies its handler, and `value` is the integer payload. `sender` is the emitting widget. `n` is the handler name for XML.

**Library**

`libexux` → `libex2`

**Description**

`on()` stores one handler per event on each widget. Another call replaces it, and an empty handler removes it. `setHandlerName()` stores only the name. For example, `ExCheckBox` passes 1 or 0 with `Change` when its checked state changes.

`emit()` returns immediately on a destroyed widget. On a live widget, `emit()` calls `globalHook` first if set. The current handler runs only if the widget survives the hook. A running handler can replace itself. The caller manages the lifetimes of captured objects.

**Returns**

`getHandlerName()` returns a const reference to the stored name. The other member functions return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExEvent`](#exevent) · [`ExDoc`](ExDoc.md) · [Examples](#examples)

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

`parent` is the parent widget. `x`, `y`, `w`, and `h` specify position and size within it. `controller` is an object to retain with a panel, `scope` is the screen’s resource registry, and `v` is the screen title.

**Library**

`libexux` → `libex2`

**Description**

Resizing an `ExContainer` applies [anchors](#setanchor) to its children. Use `ExPanel` for a background and border, or `ExGroup` to group children. A panel created with `createBound()` retains `controller` while child destruction callbacks run. Avoid ownership cycles when retaining references to children.

`ExScreen` is the root of an XML document. Create it with `createIsolated()` and an [isolated registry](ExRes.md#makeisolated) before creating children so they inherit its scope. `setTitle()` updates only the screen title string. Set the native window title separately with [ExHost](ExHost.md#open).

**Returns**

The factories return pointers to the new panel, group, or screen. `getTitle()` returns a const reference to the title. The setters return no value.

**Classification**

Common widgets. Use on the GUI thread.

**See also**

[`ExContainer`](ExContainer.md) · [`ExPanel`](ExPanel.md) · [`ExGroup`](ExGroup.md) · [`ExScreen`](ExScreen.md) · [`setGeometry`](#setgeometry) · [`ExDoc`](ExDoc.md) · [`ExXmlDialog`](ExXmlDialog.md) · [Examples](#examples)

## Examples

Pass an initialized `ExWindow` as `parent` on the GUI thread. This example creates two labels on one screen and checks renaming and anchor layout.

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

The duplicate `status` request fails, leaving the second label’s ID as `hint`. The first label keeps 10 pixels on each side and grows to 280 pixels wide. `checkScreen()` returns `true` when all checks pass.

With the widget’s font loaded, this `paint()` override draws `Online` in translucent white at the center of the rectangle.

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
