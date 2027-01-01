# ExWidget class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExWidget.md)

Manage parent–child relationships in the widget tree and each widget’s position, size, visibility, and event listeners.

[libex2/extk/exwidget.h](../../../../libex2/extk/exwidget.h) · [libex2/extk/exwidget.cpp](../../../../libex2/extk/exwidget.cpp)

[`init`](#init) · [`getName`](#getname) · [`getData`](#getdata) · [`create`](#create) · [`getParent`](#getparent) · [`getWindow`](#getwindow) · [`getChildHead`](#getchildhead) · [`getChildTail`](#getchildtail) · [`getBroPrev`](#getbroprev) · [`getBroNext`](#getbronext)

[`attachHead`](#attachhead) · [`attachTail`](#attachtail) · [`detachParent`](#detachparent) · [`detachAll`](#detachall) · [`toFront`](#tofront) · [`toBack`](#toback)

[`next`](#next) · [`prev`](#prev) · [`last`](#last) · [`seekNext`](#seeknext) · [`seekPrev`](#seekprev) · [`seekLast`](#seeklast) · [`enumBackToFront`](#enumbacktofront) · [`enumFrontToBack`](#enumfronttoback)

[`layout`](#layout) · [`setArea`](#setarea) · [`setPos`](#setpos) · [`setSize`](#setsize) · [`getBox`](#getbox) · [`getRect`](#getrect) · [`calcRect`](#calcrect) · [`calcBox`](#calcbox)

[`damage`](#damage) · [`dumpImage`](#dumpimage) · [`isOpaque`](#isopaque) · [`setOpaque`](#setopaque) · [`setOpaqueRegion`](#setopaqueregion) · [`setFlags`](#setflags) · [`getFlags`](#getflags) · [`setSelect`](#setselect) · [`isExtentContainPoint`](#isextentcontainpoint) · [`isSelectable`](#isselectable) · [`getPointOwner`](#getpointowner) · [`getSelectable`](#getselectable)

[`realize`](#realize) · [`unrealize`](#unrealize) · [`setVisible`](#setvisible) · [`isVisible`](#isvisible) · [`isFlagVisible`](#isflagvisible) · [`destroy`](#destroy) · [`onWidgetDestroyed`](#onwidgetdestroyed) · [`lifetime`](#lifetime)

[`link`](#link) · [`addListener`](#addlistener) · [`removeListener`](#removelistener) · [`invokeListener`](#invokelistener)

## init

Set the widget's name, parent, and initial bounds.

**Synopsis**

```cpp
#include <extk2.h>

uint32 init(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
[[nodiscard]] bool bindNameBuffer(char* buffer, size_t capacity) noexcept;
bool setName(const char* text);
```

**Arguments**

- `parent` — Parent widget to attach to. Pass `nullptr` to skip attachment.
- `name` — Name to copy. Pass `nullptr` to use the object's address.
- `area` — Bounds relative to the parent. Pass `nullptr` to retain the current bounds.
- `buffer` — Writable name storage that outlives the widget.
- `capacity` — Byte count including the terminator, from 1 to `UINT32_MAX`.
- `text` — New name or `nullptr` to format the object address.

**Library**

`libex2`

**Description**

Appends the widget to the parent's child list if a parent is supplied. Clears `Ex_Destroyed` and sets `Ex_Exposed` and `Ex_Damaged` to request a region update. Derived class state and data pointers remain unchanged.

A freshly constructed widget has `area` equal to `(0, 0, 0, 0)`. Calling `init()` leaves allocation and ownership with the caller.

**Returns**

`init()` returns `0` on success. If storing the name fails, it returns `1` before attaching the widget or setting its area.

`bindNameBuffer()` returns `true` when it binds a valid buffer before the first name assignment. It returns `false` if the widget already has a name or buffer, or if the arguments are invalid. Once bound, the widget stores names without allocating heap memory.

`setName()` returns `true` when it stores the name. If the buffer cannot hold the name and its terminator or allocation fails, the previous name remains unchanged and the call returns `false`. Read the stored name with [`getName()`](#getname).

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::getParent`](ExWidget.md#getparent) · [`ExWidget::create`](ExWidget.md#create) · [Examples](#examples)

## getName

**Synopsis**

```cpp
#include <extk2.h>

const char* getName() const noexcept;
```

**Library**

`libex2`

**Description**

This member of `ExWgtRes` reads the name stored by [`init()`](#init) or `setName()`. Immediately after `bindNameBuffer()`, the buffer holds an empty string. Copy the text if you need it after the name changes or the widget is destroyed.

**Returns**

A borrowed pointer to the name. If the widget has neither a name nor a buffer, the pointer refers to the string `"(null)"`.

**Classification**

Use on the GUI thread.

**See also**

[`ExWidget::init`](#init) · [`ExWidget::getData`](#getdata) · [Examples](#examples)

## getData

**Synopsis**

```cpp
#include <extk2.h>

void* getData() const noexcept;
void setData(void* p) noexcept;
```

**Arguments**

- `p` — Address of data whose lifetime the caller manages. Pass `nullptr` to clear the pointer.

**Library**

`libex2`

**Description**

The inherited `ExWgtRes::setData()` stores only the address. Replacing the pointer or destroying the widget leaves the original data under the caller’s control. Check whether the toolkit or a composite widget already uses this field. In a Draw callback, use `getData()` only to read the data.

**Returns**

`getData()` returns the last pointer stored, initially `nullptr`. `setData()` returns no value.

**Classification**

Use on the GUI thread.

**See also**

[`ExWidget::getName`](#getname) · [`ExDrawFunc`](ExCallback.md#exdrawfunc) · [Examples](#examples)

## create

Allocate a widget and append it to the parent’s child list.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* create(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
```

**Arguments**

- `parent` — Parent widget. Pass `nullptr` to create a detached widget.
- `name` — Debug name to copy. The default is the object address as text.
- `area` — Parent-relative rectangle. Position and size default to zero.

**Library**

`libex2`

**Description**

Allocates an object with `new ExWidget()`, sets `Ex_FreeMemory`, and calls `init()`. The new widget has its visibility flag set. If attached, it is the frontmost sibling. Assign a drawing callback to `drawFunc`. Only a `DEBUG` build supplies a default callback that draws a diagnostic border.

Calling `destroy()` on the widget or an ancestor schedules the widget for deletion by `ExApp::collect()`. Do not delete it yourself. Use `init()` for a member or local object whose storage you manage.

**Returns**

A pointer to the new widget, or `nullptr` if allocation or `init()` fails.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::init`](ExWidget.md#init) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [Examples](#examples)

## getParent

Find the immediate parent.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getParent() const noexcept;
```

**Library**

`libex2`

**Description**

Reads the current tree relationship. Saving the returned pointer does not extend the parent's lifetime.

**Returns**

The parent widget, or `nullptr` if the widget has no parent.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getWindow`](ExWidget.md#getwindow) · [`ExWidget::init`](ExWidget.md#init) · [Examples](#examples)

## getWindow

Find the window that contains the widget.

**Synopsis**

```cpp
#include <extk2.h>

ExWindow* getWindow() const;
```

**Library**

`libex2`

**Description**

Walks up the tree from this widget until it reaches a disjoint window boundary. Calling this function on a window returns the window itself.

**Returns**

A pointer to the containing window, or `nullptr` if the tree has no window.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getParent`](ExWidget.md#getparent) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [Examples](#examples)

## getChildHead

Find the backmost direct child.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getChildHead() noexcept;

const ExWidget* getChildHead() const noexcept;
```

**Library**

`libex2`

**Description**

`getChildHead()` returns the first child in the list. Repeated calls to `getBroNext()` walk the siblings from back to front in drawing order.

**Returns**

A pointer to the first child, or `nullptr` if there are no children.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::getBroNext`](ExWidget.md#getbronext) · [`ExWidget::attachHead`](ExWidget.md#attachhead) · [Examples](#examples)

## getChildTail

Find the frontmost direct child.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getChildTail() noexcept;

const ExWidget* getChildTail() const noexcept;
```

**Library**

`libex2`

**Description**

`getChildTail()` returns the last child in the list. The last child draws after its siblings and receives the first hit test for pointer input. Use `getBroPrev()` to walk toward the back.

**Returns**

A pointer to the last child, or `nullptr` if there are no children.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getChildHead`](ExWidget.md#getchildhead) · [`ExWidget::getBroPrev`](ExWidget.md#getbroprev) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [Examples](#examples)

## getBroPrev

Find the sibling immediately behind this widget.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getBroPrev() noexcept;

const ExWidget* getBroPrev() const noexcept;
```

**Library**

`libex2`

**Description**

Moves one position in the parent’s child list. Unlike `prev()`, this operation stays at the same level.

**Returns**

A pointer to the sibling immediately behind, or `nullptr` if this widget has no parent or is already at the back.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getBroNext`](ExWidget.md#getbronext) · [`ExWidget::getChildHead`](ExWidget.md#getchildhead) · [`ExWidget::prev`](ExWidget.md#prev) · [Examples](#examples)

## getBroNext

Find the sibling immediately in front of this widget.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getBroNext() noexcept;

const ExWidget* getBroNext() const noexcept;
```

**Library**

`libex2`

**Description**

Moves one position in the parent’s child list. Unlike `next()`, this operation stays at the same level.

**Returns**

A pointer to the sibling immediately in front, or `nullptr` if this widget has no parent or is already at the front.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getBroPrev`](ExWidget.md#getbroprev) · [`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::next`](ExWidget.md#next) · [Examples](#examples)

## attachHead

Attach a child at the back of the sibling order.

**Synopsis**

```cpp
#include <extk2.h>

void attachHead(ExWidget* child);
```

**Arguments**

- `child` — Widget to attach. Passing `nullptr` or a child already in that position has no effect. Never pass this widget or one of its ancestors.

**Library**

`libex2`

**Description**

The first child draws before its siblings. Moving the child also moves its entire subtree. When the parent changes, coordinates and input state follow the same rules as for `attachTail()`.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::getChildHead`](ExWidget.md#getchildhead) · [`ExWidget::toBack`](ExWidget.md#toback) · [`ExWidget::detachParent`](ExWidget.md#detachparent) · [Examples](#examples)

## attachTail

Attach a child at the front of the sibling order.

**Synopsis**

```cpp
#include <extk2.h>

void attachTail(ExWidget* child);
```

**Arguments**

- `child` — Widget to attach. Passing `nullptr` or a child already in that position has no effect. Never pass this widget or one of its ancestors.

**Library**

`libex2`

**Description**

Detaches the child from its old parent and moves its entire subtree. The next render interprets `area` relative to the new parent and recomputes the region. Changing parents releases input state in the old window. Reordering within one parent preserves focus and the current pointer gesture.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::attachHead`](ExWidget.md#attachhead) · [`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::toFront`](ExWidget.md#tofront) · [`ExWidget::detachParent`](ExWidget.md#detachparent) · [Examples](#examples)

## detachParent

Detach this widget from its parent while keeping its subtree intact.

**Synopsis**

```cpp
#include <extk2.h>

void detachParent();
```

**Library**

`libex2`

**Description**

Releases focus, capture, pressed state, and auto-repeat for the subtree in the old window and requests repair of its former area. A widget with no parent stays detached. Reattach it with `attachTail()` or `attachHead()` on the new parent.

Destroying the old window leaves the detached widget alive. Call `destroy()` when done. To hide it temporarily while keeping the parent link, use `setVisible(false)`.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::detachAll`](ExWidget.md#detachall) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## detachAll

Separate this widget and every descendant into individual widgets.

**Synopsis**

```cpp
#include <extk2.h>

void detachAll();
```

**Library**

`libex2`

**Description**

Releases input state for the subtree and marks the old area for repair. Starting with the last descendant and ending with this widget, each node is detached from its parent. No call to `destroy()` is made. Save the pointers you will need to reuse or destroy each node.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::detachParent`](ExWidget.md#detachparent) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## toFront

Move this subtree to the front of its siblings.

**Synopsis**

```cpp
#include <extk2.h>

void toFront();
```

**Library**

`libex2`

**Description**

Calls `attachTail(this)` on the parent. If the widget has no parent or is already at the front, it stays in place. The next render repairs overlaps. Focus and the current pointer gesture are preserved. To reveal a hidden widget, also call `setVisible(true)`.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::toBack`](ExWidget.md#toback) · [`ExWidget::attachTail`](ExWidget.md#attachtail) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## toBack

Move this subtree to the back of its siblings.

**Synopsis**

```cpp
#include <extk2.h>

void toBack();
```

**Library**

`libex2`

**Description**

Calls `attachHead(this)` on the parent. If the widget has no parent or is already at the back, it stays in place. The next render repairs overlaps. Position, size, focus, and the current pointer gesture are preserved.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::toFront`](ExWidget.md#tofront) · [`ExWidget::attachHead`](ExWidget.md#attachhead) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## next

Find the next widget in depth-first order.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* next() noexcept;
```

**Library**

`libex2`

**Description**

Visits the backmost child first, then a sibling in front, then the first available sibling of an ancestor. Hidden widgets participate. To stay in one subtree, stop after visiting the starting widget’s `last()`. Keep the tree intact throughout the walk.

**Returns**

The next widget, or `nullptr` at the end of the tree.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::prev`](ExWidget.md#prev) · [`ExWidget::last`](ExWidget.md#last) · [`ExWidget::getBroNext`](ExWidget.md#getbronext) · [`ExWidget::seekNext`](ExWidget.md#seeknext) · [Examples](#examples)

## prev

Find the preceding widget in depth-first order.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* prev() noexcept;
```

**Library**

`libex2`

**Description**

If there is a sibling immediately behind this widget, visits that sibling’s `last()`. From the first child it moves to the parent. To traverse a subtree in reverse, start at `last()` and stop at the subtree root.

**Returns**

The preceding widget, or `nullptr` at the root.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::next`](ExWidget.md#next) · [`ExWidget::last`](ExWidget.md#last) · [`ExWidget::getBroPrev`](ExWidget.md#getbroprev) · [`ExWidget::seekPrev`](ExWidget.md#seekprev) · [Examples](#examples)

## last

Find the last widget in a depth-first traversal of the subtree.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* last() noexcept;
```

**Library**

`libex2`

**Description**

Follows the frontmost child at each level until it reaches a leaf. Use it as the inclusive end of a `next()` walk or the start of a `prev()` walk.

**Returns**

The last descendant, or this widget if it has no children.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::next`](ExWidget.md#next) · [`ExWidget::prev`](ExWidget.md#prev) · [`ExWidget::getChildTail`](ExWidget.md#getchildtail) · [`ExWidget::seekLast`](ExWidget.md#seeklast) · [Examples](#examples)

## seekNext

Find the next widget in depth-first order relative to a supplied widget.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* seekNext(ExWidget* seek) noexcept;
```

**Arguments**

- `seek` — Widget where the search starts. Do not pass `nullptr`.

**Library**

`libex2`

**Description**

Equivalent to `seek->next()`. The caller’s `seek` pointer remains unchanged.

**Returns**

The next widget, or `nullptr` at the end of the tree.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::next`](ExWidget.md#next) · [`ExWidget::seekPrev`](ExWidget.md#seekprev) · [Examples](#examples)

## seekPrev

Find the preceding widget in depth-first order relative to a supplied widget.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* seekPrev(ExWidget* seek) noexcept;
```

**Arguments**

- `seek` — Widget where the search starts. Do not pass `nullptr`.

**Library**

`libex2`

**Description**

Equivalent to `seek->prev()`. The caller’s `seek` pointer remains unchanged.

**Returns**

The preceding widget, or `nullptr` at the root.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::prev`](ExWidget.md#prev) · [`ExWidget::seekNext`](ExWidget.md#seeknext) · [Examples](#examples)

## seekLast

Find the last widget in a depth-first traversal of the subtree relative to a supplied widget.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* seekLast(ExWidget* seek) noexcept;
```

**Arguments**

- `seek` — Widget where the search starts. Do not pass `nullptr`.

**Library**

`libex2`

**Description**

Equivalent to `seek->last()`. The caller’s `seek` pointer remains unchanged.

**Returns**

The last descendant, or `seek` if it has no children.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::last`](ExWidget.md#last) · [`ExWidget::seekNext`](ExWidget.md#seeknext) · [Examples](#examples)

## enumBackToFront

Visit siblings from back to front, calling a function on entry and exit.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* enumBackToFront(ExWidget* begin, ExWidget* end,
                                  const ExCallback& cb, ExCbInfo* cbinfo);
```

**Arguments**

- `begin` — First widget to visit. Supply a valid pointer.
- `end` — Stop after processing this widget. Pass `begin` for one subtree or `nullptr` to continue up to the root.
- `cb` — Callback receiving the current widget and event information.
- `cbinfo` — Information reused during the walk. Pass `nullptr` to use a temporary object.

**Library**

`libex2`

**Description**

Sets `cbinfo->type` to `Ex_CbEnumEnter` before visiting children and to `Ex_CbEnumLeave` afterward. Even a leaf receives both calls. Hidden widgets participate.

Return `Ex_Continue` to proceed. On entry, `Ex_Discard` skips the descendants and the matching leave call. The `Ex_Break` bit stops the walk immediately in either phase. Do not move or destroy widgets during traversal.

**Returns**

The widget where traversal stopped, or the final widget on normal completion (usually `end`). Record a match separately when searching.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::enumFrontToBack`](ExWidget.md#enumfronttoback) · [`ExWidget::next`](ExWidget.md#next) · [`ExWidget::last`](ExWidget.md#last) · [Examples](#examples)

## enumFrontToBack

Visit siblings from front to back, calling a function on entry and exit.

**Synopsis**

```cpp
#include <extk2.h>

static ExWidget* enumFrontToBack(ExWidget* begin, ExWidget* end,
                                  const ExCallback& cb, ExCbInfo* cbinfo);
```

**Arguments**

- `begin` — First widget to visit. Supply a valid pointer.
- `end` — Stop after processing this widget. Pass `begin` for one subtree or `nullptr` to continue up to the root.
- `cb` — Callback receiving the current widget and event information.
- `cbinfo` — Information reused during the walk. Pass `nullptr` to use a temporary object.

**Library**

`libex2`

**Description**

Starts with the frontmost child and works toward the back. This order is useful for searching overlapping widgets. The parent is entered before its children and left after them. Entry, exit, and stopping rules are the same as for `enumBackToFront()`.

**Returns**

The widget where traversal stopped, or the final widget on normal completion (usually `end`). Record a match separately when searching.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::enumBackToFront`](ExWidget.md#enumbacktofront) · [`ExWidget::next`](ExWidget.md#next) · [`ExWidget::last`](ExWidget.md#last) · [Examples](#examples)

## layout

Apply bounds relative to the parent and invoke the layout callback.

**Synopsis**

```cpp
#include <extk2.h>

uint32 layout(ExRect& ar);
```

**Arguments**

- `ar` — Position and size to apply. Pass a mutable `ExRect` variable.

**Library**

`libex2`

**Description**

Even for a hidden widget, this function first copies the bounds and then invokes `Ex_CbLayout` synchronously. During the call, `ExCbInfo::data` points to `ar`. Position children relative to the parent's local origin. When the callback returns, the function sets `Ex_Exposed` and requests a region update.

The callback receives `Ex_LayoutInit` in `ExCbInfo::subtype`. The current implementation never sends `Ex_LayoutDone`. Call each child’s `layout()` explicitly in the listener. When resizing a window manually, handle canvas `resize()` separately. Calling `layout()` leaves the canvas size unchanged.

**Returns**

The current implementation returns `0`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExLayout::addWidget`](ExLayout.md#addwidget) · [`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::damage`](ExWidget.md#damage) · [`ExWidget::setArea`](ExWidget.md#setarea) · [Examples](#examples)

## setArea

Change the position and size relative to the parent.

**Synopsis**

```cpp
#include <extk2.h>

void setArea(const ExRect& area);
```

**Arguments**

- `area` — New position and size relative to the parent.

**Library**

`libex2`

**Description**

Copies the rectangle into the public `area` member and requests a region update. Writing to `area` directly skips this step. Use `layout()` to notify `Ex_CbLayout` listeners.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::setPos`](ExWidget.md#setpos) · [`ExWidget::setSize`](ExWidget.md#setsize) · [Examples](#examples)

## setPos

Change the top-left position relative to the parent.

**Synopsis**

```cpp
#include <extk2.h>

void setPos(const ExPoint& pos);
```

**Arguments**

- `pos` — New top-left position relative to the parent.

**Library**

`libex2`

**Description**

Moves the subtree without changing its size or sending `Ex_CbLayout`. Read the new position immediately with `getRect()`. The next render updates the origin for `calcRect()` and hit testing.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::setArea`](ExWidget.md#setarea) · [`ExWidget::calcRect`](ExWidget.md#calcrect) · [Examples](#examples)

## setSize

Change the width and height.

**Synopsis**

```cpp
#include <extk2.h>

void setSize(const ExSize& size);
```

**Arguments**

- `size` — New width and height.

**Library**

`libex2`

**Description**

Keeps the top-left corner fixed and requests a region update. No `Ex_CbLayout` callback runs. Adjust child layout and any partial opaque region as needed.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::setArea`](ExWidget.md#setarea) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWidget::setOpaqueRegion`](ExWidget.md#setopaqueregion) · [Examples](#examples)

## getBox

Get the widget's bounds as left, top, right, and bottom edges.

**Synopsis**

```cpp
#include <extk2.h>

ExBox& getBox(ExBox& bx) const;

ExBox getBox() const;
```

**Arguments**

- `bx` — Box that receives the result. Omit this argument to return the box by value.

**Library**

`libex2`

**Description**

Computes the current position as in `getRect()` and converts the rectangle to `(l, t, r, b)` with exclusive right and bottom edges. The coordinates reflect a move immediately.

Place a panel at `(10, 20)` in a window and an 80 × 30 button at `(3, 4)` inside that panel. The button’s offset is added once. Its `getRect()` is `(13, 24, 80, 30)` and its `getBox()` is `(13, 24, 93, 54)`. Try moving the parent in the [widget tree tutorial](../../../extk.api/intro/en/appdemo2-04.md).

**Returns**

A reference to the output object if supplied, otherwise an `ExBox` value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExWidget::calcBox`](ExWidget.md#calcbox) · [Examples](#examples)

## getRect

Get the widget's top-left position, width, and height.

**Synopsis**

```cpp
#include <extk2.h>

ExRect& getRect(ExRect& rc) const;

ExRect getRect() const;
```

**Arguments**

- `rc` — Rectangle that receives the result. Omit this argument to return the rectangle by value.

**Library**

`libex2`

**Description**

The function adds each ancestor's position once to the widget's own position, starting with the parent and stopping before the disjoint window boundary. For a disjoint window itself, it uses the window's position without adding the enclosing panel's offset. For example, a parent at (10, 20) and a child at (3, 4) give a child origin of (13, 24). The result includes obscured areas and uses the logical orientation of the display.

Each call uses the current `area` and includes parts outside the parent. In drawing callbacks, `calcRect()` uses the origin already computed by the renderer.

**Returns**

A reference to the output object if supplied, otherwise an `ExRect` value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getBox`](ExWidget.md#getbox) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExWidget::calcRect`](ExWidget.md#calcrect) · [Examples](#examples)

## calcRect

Get the drawing position and size.

**Synopsis**

```cpp
#include <extk2.h>

ExRect& calcRect(ExRect& rc) const noexcept;

ExRect calcRect() const noexcept;
```

**Arguments**

- `rc` — Output rectangle.

**Library**

`libex2`

**Description**

Inherited from `ExWgtRes`. The `const ExWgtRes*` supplied to `drawFunc` also provides this method. It combines the window-relative origin cached during rendering with the current `area.w` and `area.h`, including parts outside the parent. Use `getRect()` immediately after creation or movement.

**Returns**

A reference to `rc` if provided, otherwise an `ExRect` value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::calcBox`](ExWidget.md#calcbox) · [`ExWidget::getRect`](ExWidget.md#getrect) · [`ExWidget::damage`](ExWidget.md#damage) · [Examples](#examples)

## calcBox

Get the four edges of the drawing rectangle.

**Synopsis**

```cpp
#include <extk2.h>

ExBox& calcBox(ExBox& bx) const noexcept;

ExBox calcBox() const noexcept;
```

**Arguments**

- `bx` — Output rectangle.

**Library**

`libex2`

**Description**

Inherited from `ExWgtRes`. Uses the same origin and size as `calcRect()` to form `(l, t, r, b)` with exclusive right and bottom edges. Coordinates remain window-relative even under a widget with `Ex_HasOwnGC`.

**Returns**

A reference to `bx` if provided, otherwise an `ExBox` value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::calcRect`](ExWidget.md#calcrect) · [`ExWidget::getBox`](ExWidget.md#getbox) · [`ExWidget::damage`](ExWidget.md#damage) · [Examples](#examples)

## dumpImage

Draw a widget and its visible children on a temporary canvas.

**Synopsis**

```cpp
#include <extk2.h>

void dumpImage(ExCanvas* canvas);
```

**Arguments**

- `canvas` — Writable canvas supplied by the caller.

**Library**

`libex2`

**Description**

Call on a visible widget after layout. If the widget has a `drawFunc` callback and a nonempty visible region, the callback receives the canvas and that region. Visible children draw on the same canvas.

`dumpImage()` directly calls `ExDrawFunc` for the widget and its visible children on the supplied canvas, bypassing `ExRender`. Each callback borrows that canvas’s context with [gc()](ExCanvas.md#gc). The caller can save `fbo` as a PNG or use it for other image operations.

**Returns**

No return value.

**Classification**

Linux, Windows. `exWatchDisp`.

**See also**

[`ExDrawFunc`](ExCallback.md#exdrawfunc) · [`damage`](#damage) · [Examples](#examples)

## damage

Request a redraw of the entire widget or a specified region.

**Synopsis**

```cpp
#include <extk2.h>

uint32 damage();

uint32 damage(const ExBox& clip);
```

**Arguments**

- `clip` — Rectangle to update in window coordinates. Convert widget-relative coordinates first.

**Library**

`libex2`

**Description**

The no-argument overload requests that the visible region be added to the update list. Passing `clip` selects the specified region instead. Each canvas on the path maintains its own update region when the widget and its ancestors are visible. If several rectangles are pending, the renderer skips merging rectangles already covered by that canvas. Drawing takes place during rendering.

When the highlight moves between menu items, request updates for the previous and new rows separately. When changing the font size throughout a panel, call `panel.damage(panel.getBox())` before updating the children. Subsequent requests inside that rectangle keep the [ExRegion](ExRegion.md#exregion) compact, which can reduce merge costs and storage use. See [when to group updates on a complex screen](../../../devnote/en/06_ExRender_Performance_Code_Recommendations.md#321-when-to-group-updates-on-a-complex-screen) for a comparison.

Never call `damage()` on any widget from a [drawing callback](ExCallback.md#exdrawfunc). Change widget state and request redraws in an input handler or timer callback.

The first render already paints new widgets. Invalid `clip` rectangles are ignored. The renderer also repaints underlying widgets where needed.

For direct updates from a worker thread, ensure the widget and `exWatchDisp` remain alive. Call `damage()` only after `exWatchDisp->enter()` succeeds, then release the lock with `leave()`. Follow with `wakeup()` to wake a waiting GUI loop immediately.

**Returns**

The no-argument overload returns `uint32(-1)` if the widget's own visibility flag is clear, `1` if either `Ex_Damaged` or `Ex_Exposed` is already set or the visible region is empty, and `0` otherwise. The overload that takes a region always returns `0`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getBox`](ExWidget.md#getbox) · [`ExWindow::render`](ExWindow.md#render) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWidget::calcBox`](ExWidget.md#calcbox) · [Examples](#examples)

## isOpaque

**Synopsis**

```cpp
#include <extk2.h>

bool isOpaque() const noexcept;
```

**Library**

`libex2`

**Description**

This `ExWgtRes` member checks whether the widget declares any opaque area. Calling `setOpaque(false)` leaves the region set by [`setOpaqueRegion()`](#setopaqueregion) intact. Use `getFlags(Ex_Opaque)` to check the whole-widget flag alone.

**Returns**

`true` if `Ex_Opaque` is set or the opaque region is nonempty, otherwise `false`.

**Classification**

Use on the GUI thread.

**See also**

[`setOpaque`](#setopaque) · [`getFlags`](#getflags) · [`ExRender::render`](ExRender.md#render) · [Examples](#examples)

## setOpaque

Declare whether the widget paints its entire area opaquely.

**Synopsis**

```cpp
#include <extk2.h>

void setOpaque(bool set);
```

**Arguments**

- `set` — `true` gives full coverage precedence. `false` restores any previously specified partial coverage.

**Library**

`libex2`

**Description**

With a drawing callback and `true`, the renderer excludes the covered area from drawing behind this widget. Pixel alpha stays unchanged. Gaps in the declared coverage can leave stale pixels. The renderer ignores opacity declarations when `drawFunc` is empty.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::setOpaqueRegion`](ExWidget.md#setopaqueregion) · [`ExWidget::setFlags`](ExWidget.md#setflags) · [`ExWidget::damage`](ExWidget.md#damage) · [Examples](#examples)

## setOpaqueRegion

Declare the part of a widget that is always painted opaquely.

**Synopsis**

```cpp
#include <extk2.h>

void setOpaqueRegion(const ExRegion& op);
```

**Arguments**

- `op` — Region relative to the widget’s top-left corner. Pass an empty `ExRegion` to clear partial coverage.

**Library**

`libex2`

**Description**

Copies the region. The renderer translates it to window coordinates, clips it to the widget extent, and excludes it from drawing behind the widget. For a rounded panel, declare only the solid center strip. Recompute it after resizing because the stored region stays unchanged. `setOpaque(true)` takes precedence.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::setOpaque`](ExWidget.md#setopaque) · [`ExWidget::setSize`](ExWidget.md#setsize) · [`ExWidget::layout`](ExWidget.md#layout) · [Examples](#examples)

## setFlags

Change only the selected widget flags.

**Synopsis**

```cpp
#include <extk2.h>

uint32 setFlags(uint32 masks, uint32 value = Ex_BitTrue) noexcept;
```

**Arguments**

- `masks` — Bits to replace.
- `value` — Value to write at those bit positions. Omit this argument to set the selected bits or pass zero to clear them.

**Library**

`libex2`

**Description**

Bits outside the mask remain unchanged. Focus and the redraw queue are unaffected. Call `damage()` after a visual change. Use `setVisible()` and `setOpaque()` for state changes that require region updates. Control input on an `ExButton` with `setEnabled()`.

| Flag | Effect |
| --- | --- |
| `Ex_Selectable` | Makes the widget a target for pointer and button input. |
| `Ex_AutoHighlight` | Receives pointer input and requests redraws on entry, exit, press, and release. |
| `Ex_FocusRender` | Requests a redraw on focus changes. |
| `Ex_Blocked` | Blocks pointer selection for this widget and its descendants. |
| `Ex_Ghost`, `Ex_Set`, `Ex_Toggle` | The base widget stores the bits. Drawing and event callbacks define their effects. |

**Returns**

The complete set of flags after the change.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::setVisible`](ExWidget.md#setvisible) · [`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExWidget::getFlags`](ExWidget.md#getflags) · [`ExWidget::setOpaque`](ExWidget.md#setopaque) · [`ExWidget::damage`](ExWidget.md#damage) · [Examples](#examples)

## getFlags

Read selected state bits.

**Synopsis**

```cpp
#include <extk2.h>

uint32 getFlags(uint32 masks) const noexcept;
```

**Arguments**

- `masks` — Flags to read, combined with `|`.

**Library**

`libex2`

**Description**

Inherited from `ExWgtRes` and available in drawing callbacks. Test `getFlags(mask) != 0U` for any selected bit and `getFlags(mask) == mask` for all selected bits.

Read `Ex_PtrEntered` for pointer presence, `Ex_ButPressed` for a press, `Ex_Focused` for membership in the focus path, and `Ex_Destroyed` for destruction. The library maintains these bits.

**Returns**

The bitwise AND of the flags and `masks`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::setFlags`](ExWidget.md#setflags) · [`ExWidget::isFlagVisible`](ExWidget.md#isflagvisible) · [`ExWidget::destroy`](ExWidget.md#destroy) · [Examples](#examples)

## setSelect

Set margins on the four sides of the default hit area.

**Synopsis**

```cpp
#include <extk2.h>

void setSelect(const ExBox& box) noexcept;
```

**Arguments**

- `box` — Left, top, right, and bottom margins in pixels.

**Library**

`libex2`

**Description**

On the [Widgets page in appdemo2](../../../../appdemo2/src/view/wgtpages.cpp), press and release outside the small button but inside the dotted outline. The touch count increases. Calling `hit_target.setSelect(ExBox(22, 10, 22, 10))` gives the [28×22 pixel button a 72×42 pixel hit area](../../../extk.api/intro/en/img/appdemo2-05-02-hit-area.svg).

`setSelect(ExBox(l, t, r, b))` replaces all four margins. The default [hit test](#isextentcontainpoint) starts with the nonempty `extent` clipped to the parent. It subtracts `l` and `t` from the left and top edges and adds `r` and `b` to the right and bottom edges. The right and bottom edges are exclusive. Call `setSelect(ExBox(0))` to clear all four margins. The default [`ExBox()`](ExBox.md#exbox) constructor leaves the values uninitialized.

The margins take effect on the next hit test. The call leaves layout, drawing bounds, and the `Ex_Selectable` flag unchanged and requests no redraw. [getSelectable()](#getselectable) tests widgets with `Ex_Selectable` or `Ex_AutoHighlight` starting with the frontmost child. If the margins overlap a neighboring button, the button in front can receive the input.

| Use case | Margins and drawing |
| --- | --- |
| [Menu bar in extkbldr](../../../../extkbldr/src/editwin.cpp) | Extend only the bottom margin to the bottom of the window on open and reset it to zero on close. A separate widget draws the list. |
| [Setup in appdemo](../../../../appdemo/src/view/wgtsetup.cpp) | Recompute the distances to the four window edges when Setup opens or moves, or when the window resizes. When no child matches the pointer position, Setup blocks the click from reaching widgets behind it. |
| [ExComboBox popup](ExComboBox.md#open) | Draw the popup at the size of the list and extend the margins to receive outside clicks. The hit test does not clip the expanded area to the parent again, so the [popup implementation](../../../../libex2/exux/exbasic.cpp) also checks the visible screen bounds. |

The [menu bar example](#extending-input-below-a-menu-bar-while-a-menu-is-open) uses input margins to receive outside clicks. A [dialog backdrop](../../../../libex2/exux/exdialog.cpp) that dims the whole screen needs a widget covering the area it paints.

Before the first render, `extent` is empty. After a move or resize, it can still hold the old bounds. If input must work before the next frame, check the current layout and visible ancestor bounds in [isSelectable()](#isselectable). Call `isSelectContainPoint(pt)` in the override to apply the default margins.

The similarly named [ExListView::setSelect(int32)](ExListView.md#setselect) selects a row by index.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::isSelectable`](ExWidget.md#isselectable) · [`ExWidget::getPointOwner`](ExWidget.md#getpointowner) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [Examples](#examples)

## isExtentContainPoint

**Synopsis**

```cpp
#include <extk2.h>

bool isExtentContainPoint(const ExPoint& pt) const noexcept;
bool isSelectContainPoint(const ExPoint& pt) const noexcept;
```

**Arguments**

- `pt` — Point in window coordinates.

**Library**

`libex2`

**Description**

`isExtentContainPoint()` tests the point against the renderer’s cached `extent`. `isSelectContainPoint()` adjusts that extent by the four margins from [`setSelect()`](#setselect). The default [`isSelectable()`](#isselectable) calls the second function.

Neither test considers occlusion by widgets in front or input-blocking flags. After a move, the old extent can remain until the next [render](ExWindow.md#render). Use [`getSelectable()`](#getselectable) to find the input target in the tree.

**Returns**

Returns `true` when the point lies inside the tested bounds. Both return `false` for an empty `extent`.

**Classification**

Use on the GUI thread.

**See also**

[`setSelect`](#setselect) · [`getPointOwner`](#getpointowner) · [`getSelectable`](#getselectable) · [Examples](#examples)

## isSelectable

Test a point against one widget’s hit area.

**Synopsis**

```cpp
#include <extk2.h>

virtual bool isSelectable(const ExPoint& pt);
```

**Arguments**

- `pt` — Point in logical window coordinates.

**Library**

`libex2`

**Description**

The default implementation calls `isSelectContainPoint(pt)`. It applies the `setSelect()` margins to the `extent` that the renderer clipped to the parent’s bounds. There is no hit before the first render or with an empty extent. Derived classes can override this method for custom shapes.

**Returns**

`true` for a hit. Input flags are checked separately.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getPointOwner`](ExWidget.md#getpointowner) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [`ExWidget::setSelect`](ExWidget.md#setselect) · [Examples](#examples)

## getPointOwner

Find the frontmost widget at a point.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getPointOwner(const ExPoint& pt);
```

**Arguments**

- `pt` — Point in logical window coordinates.

**Library**

`libex2`

**Description**

Skips subtrees with a cleared visibility flag, starting with this widget. Tests children from front to back before testing this widget. A hit on `isSelectable(pt)` counts regardless of `Ex_Selectable`, `Ex_AutoHighlight`, or `Ex_Blocked`. Use `getSelectable()` for input routing.

**Returns**

The first match, or `nullptr` if none was found.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::getSelectable`](ExWidget.md#getselectable) · [`ExWidget::isSelectable`](ExWidget.md#isselectable) · [`ExWidget::setSelect`](ExWidget.md#setselect) · [Examples](#examples)

## getSelectable

Find the frontmost input target at the pointer position.

**Synopsis**

```cpp
#include <extk2.h>

ExWidget* getSelectable(const ExPoint& pt);
```

**Arguments**

- `pt` — Input position converted to the window's logical coordinates.

**Library**

`libex2`

**Description**

Searches the visible subtree from front to back. It checks the first widget at that position with `Ex_Selectable` or `Ex_AutoHighlight` set. If `Ex_Blocked` is set anywhere from that widget to the search root, the search stops without considering widgets behind it.

The default hit test uses the rendered extent and the `setSelect()` margins. Render after creating or moving a widget before testing the new position.

**Returns**

The selectable widget, or `nullptr` if there is no candidate or the frontmost candidate is blocked.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExButton::setEnabled`](ExButton.md#setenabled) · [`ExScreenTransform::toLogical`](ExScreenTransform.md#tological) · [`ExWidget::getPointOwner`](ExWidget.md#getpointowner) · [`ExWidget::setSelect`](ExWidget.md#setselect) · [`ExWidget::isSelectable`](ExWidget.md#isselectable) · [Examples](#examples)

## realize

Notify visible widgets that realization is complete.

**Synopsis**

```cpp
#include <extk2.h>

virtual uint32 realize();
```

**Library**

`libex2`

**Description**

Traverses the subtree starting at this widget. For each visible widget that lacks `Ex_Realized`, it sets the flag and sends `Ex_CbRealized`. Keep the tree structure unchanged during these callbacks.

`realize()` and `unrealize()` are deprecated functions retained for compatibility. Drawing and input work independently of `Ex_Realized`. Use `setVisible()` in new code.

**Returns**

Returns `1` without visiting descendants if this widget is already realized, or `0` after traversal.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::unrealize`](ExWidget.md#unrealize) · [`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## unrealize

Unrealize descendants before their parent.

**Synopsis**

```cpp
#include <extk2.h>

virtual uint32 unrealize();
```

**Library**

`libex2`

**Description**

Traverses the subtree in reverse order, ending at this widget. It clears `Ex_Realized` and sends `Ex_CbUnrealized` to each affected widget without rechecking visibility. Keep the tree structure unchanged during these callbacks.

`unrealize()` remains available for compatibility. To hide a widget, call `setVisible(false)`.

**Returns**

Returns `1` without traversal if this widget is already unrealized, or `0` after traversal.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::realize`](ExWidget.md#realize) · [`ExWidget::destroy`](ExWidget.md#destroy) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## setVisible

Change the widget's own visibility flag and request a display update.

**Synopsis**

```cpp
#include <extk2.h>

virtual void setVisible(bool show);
```

**Arguments**

- `show` — Set to `true` to set `Ex_Visible` or `false` to clear it.

**Library**

`libex2`

**Description**

If the flag already has the requested value, the call has no effect. Hiding the widget clears its previous display region and releases capture, pointer hover, press, and auto-repeat state for the entire subtree. Focus within the subtree moves to the parent. If no parent can receive focus, the window clears focus. Children retain their own visibility flags. With a hidden parent, `isVisible()` remains `false` even after showing the widget. To cancel child dialogs as well, close them explicitly before hiding the parent.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExWidget::isFlagVisible`](ExWidget.md#isflagvisible) · [`ExDialog::setVisible`](ExDialog.md#setvisible) · [Examples](#examples)

## isVisible

Check the widget's visibility, taking its ancestors into account.

**Synopsis**

```cpp
#include <extk2.h>

bool isVisible() const;
```

**Library**

`libex2`

**Description**

Checks `Ex_Visible` from this widget up to the `ExWindow` for which `isClassDisjoint()` returns `true`. This check ignores physical pixels, overlap with other widgets, and input blocking.

**Returns**

Returns `true` if all widgets up to and including the window have their visibility flags set. Returns `false` if any widget on the path is hidden or this widget is detached from a window.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::isFlagVisible`](ExWidget.md#isflagvisible) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [`ExFocusScope::available`](ExFocusScope.md#available) · [Examples](#examples)

## isFlagVisible

Read the widget's own visibility flag.

**Synopsis**

```cpp
#include <extk2.h>

bool isFlagVisible() const noexcept;
```

**Library**

`libex2`

**Description**

Reads only this widget's `Ex_Visible` bit. It can remain set when the parent is hidden or the widget is detached from a window.

**Returns**

Returns `true` if `Ex_Visible` is set or `false` if it is clear.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::isVisible`](ExWidget.md#isvisible) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [Examples](#examples)

## destroy

Detach the widget and its descendants from the tree and send destruction notifications.

**Synopsis**

```cpp
#include <extk2.h>

virtual uint32 destroy();
using Reclaimer = void (*)(void*, ExWidget*) noexcept;
[[nodiscard]] bool setReclaimer(void* owner, Reclaimer fn) noexcept;
```

**Arguments**

- `owner` — First argument to the reclaimer registered by `setReclaimer()`. The owner manages its lifetime.
- `fn` — A `noexcept` function that [`ExApp::collect()`](ExApp.md#collect) calls with the owner and widget pointers. Pass `nullptr` to cancel registration.

**Library**

`libex2`

**Description**

Before detaching from the window, the widget clears input state for itself and its descendants. Focus moves to the parent or clears if the parent is blocked. Even if `detachParent()` runs first, the previous window retains no input references. Reordering within the same parent with `toFront()` or `toBack()` preserves focus and input in progress.

Starting with the children, the function sets `Ex_Destroyed`, invalidates lifetime tokens, and detaches widgets from their parents. Once detachment is complete, each widget runs [`onWidgetDestroyed()`](#onwidgetdestroyed), calls its `Ex_CbDestroyed` listeners, and releases managed links in that order. Required dialog cleanup has already run even if a listener returns `Ex_Break`. Leave deletion of objects marked `Ex_FreeMemory` to a subsequent call to `ExApp::collect()`.

In `Ex_CbDestroyed`, every affected widget returns `nullptr` from `getParent()`. A window still returns itself from `getWindow()`. Clear any external pointers to the widgets and stop timers you manage manually.

Destruction and deferred collection use independent intrusive queues.
For an owner-managed widget, call `setReclaimer(owner, fn)` before destruction.
Registration fails for `Ex_FreeMemory` or widgets already in the destruction or reclamation queue.
A null `fn` cancels the registration.
After destruction, [ExApp::collect()](ExApp.md#collect) removes the registration
and calls `fn(owner, widget)` once.
Keep both objects alive until this call.
Release external listeners and timers before reusing a slot.
The reclaimer must handle any owned resources and prepare the next registration.

**Returns**

The default implementation returns `0` after completing destruction or `1` if `Ex_Destroyed` is already set.
`setReclaimer()` returns `true` on success.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExWidget::setVisible`](ExWidget.md#setvisible) · [`ExDialog::reject`](ExDialog.md#reject) · [`ExWidget::create`](ExWidget.md#create) · [`ExWidget::detachParent`](ExWidget.md#detachparent) · [Examples](#examples)

## onWidgetDestroyed

**Synopsis**

```cpp
#include <extk2.h>

protected:
    virtual void onWidgetDestroyed();
```

**Library**

`libex2`

**Description**

After `destroy()` detaches the entire subtree and invalidates its lifetime tokens, it calls this hook on each widget before running that widget’s `Ex_CbDestroyed` listeners. Override the hook for cleanup that must run even when a listener returns `Ex_Break`.

The base implementation does nothing. Preserve any cleanup an intermediate base class already provides. For example, [`ExDialog`](../../../../libex2/exux/exdialog.cpp) cancels its active session here. Invoking the destructor alone bypasses this hook.

**Returns**

`onWidgetDestroyed()` returns no value.

**Classification**

Protected virtual function for derived classes. Runs on the GUI thread.

**See also**

[`destroy`](#destroy) · [`lifetime`](#lifetime) · [`ExApp::collect`](ExApp.md#collect) · [Examples](#examples)

## lifetime

Get a token that tracks the widget's current lifetime.

**Synopsis**

```cpp
#include <extk2.h>

ExWeakLife lifetime() const;
```

**Library**

`libex2`

**Description**

Call on the GUI thread for an initialized widget. When `destroy()` on the widget or an ancestor marks this widget for destruction, the token expires before the `Ex_CbDestroyed` notification. C++ destruction also expires the token. Reinitializing a widget at the same address leaves the previous token expired.

**Returns**

An `ExWeakLife` for the current lifetime. Before initialization or while `Ex_Destroyed` is set, the result is an empty, expired token.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWeakLife::expired`](ExWeakLife.md#expired) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [`ExPostMessage`](Global.md#expostmessage) · [Examples](#examples)

## link

Register an event listener that is unlinked automatically when the receiver's lifetime ends.

**Synopsis**

```cpp
#include <extk2.h>

template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32(A::*method)(W*, C*), uint32 type, uint8 prio = 5U);

template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32(A::*method)(W*, C*), uint32 type, uint8 prio = 5U);
```

**Arguments**

- `receiver` — Object on which to invoke the member function. The caller retains ownership. Omitting the token selects `receiver->lifetime()`.
- `method` — Receiver's member function that takes the sending widget `W*` and event information `C*`. For `W` and `C`, use `ExWidget` and `ExCbInfo`, respectively, or derived types that match the actual arguments.
- `type` — Event type to register. Only listeners matching the `type` passed to `invokeListener()` run.
- `prio` — Invocation priority in the `uint8` range. Smaller values run first. The default is `5U`.
- `life` — Token that tracks the receiver's lifetime. For a regular object, pass the result of `weak()` on the object's own `ExLife`.

**Library**

`libex2`

**Description**

Call on the GUI thread. The listener is unlinked when the receiver's token expires or the sending widget is destroyed. Ensure that an explicit token expires no later than the receiver. Discarding the handle leaves the listener linked. For equal priorities, the newest registration runs first. Entries added while the same list is being traversed become eligible after the outermost call returns.

Copies of the handle refer to the same registration. Once `unlink()` succeeds on one copy, `linked()` returns `false` on all copies.

**Returns**

An `ExLink` for the registered listener. The handle is empty if the sender is marked `Ex_Destroyed`, `receiver` or `method` is null, or the token has expired.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::lifetime`](ExWidget.md#lifetime) · [`ExLife::weak`](ExLife.md#weak) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [`ExLink::linked`](ExLink.md#linked) · [Examples](#examples)

## addListener

Register a function or member function as a listener for a specified event.

**Synopsis**

```cpp
#include <extk2.h>

bool addListener(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
[[nodiscard]] ExCallbackHandle tryAddListenerCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                      uint32 type, uint8 prio = 5U) noexcept;
bool addListener(ExCallback&&, uint32 type, uint8 prio = 5U) = delete;
void addListener(uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, const uint32 type, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addListener(uint32(*f)(A*, W*, C*), A* d, const uint32 type, const uint8 prio = 5U);

template <typename A, class W, typename C>
void addListener(A* d, uint32(A::*f)(W*, C*), const uint32 type, const uint8 prio = 5U);
```

**Arguments**

- `cb` — An [ExCallback](ExCallback.md#excallback) object supplied by the owner.
- `pool` — [Fixed pool](ExCallback.md#excallbackpool) that stores the copy. Keep it alive until all handle use and active calls have ended.
- `src` — Callback whose target the pool copies. The copy does not extend the lifetime of the receiver or objects referenced by a capture.
- `f` — Valid function pointer or member function pointer. The sender and event information are passed as pointers to `ExWidget` and `ExCbInfo`, respectively, or to derived types matching the actual arguments.
- `d` — First argument to a free function or object on which to invoke a member function. Keep it alive while the listener uses it.
- `type` — Event type to register. Only listeners matching the `type` passed to `invokeListener()` run.
- `prio` — Invocation priority in the `uint8` range. Smaller values run first. The default is `5U`.

**Library**

`libex2`

**Description**

Passing `cb` links the object directly without allocating a node. Overloads taking a function and a receiver or data pointer allocate a node at registration. Call `cb.unbind()` to remove that exact object.

Register on the GUI thread. The listener cannot detect destruction of `d`, so remove it before destroying the object when needed. Multiple registrations with the same type and priority are permitted. The newest runs first. During traversal of the same list, new listeners become eligible after the outermost call returns. Use this function for events that must arrive even after a lifetime token expires, such as the widget's own destruction notification.

A captureless lambda can serve as a free function. The default pointer handler routes entry, exit, motion, presses, releases, repeats, and activation with the `Ex_CbActivate` registration. To observe a press, register for `Ex_CbActivate` and check for `Ex_CbButPress` in `cbinfo->type`. Enable `Ex_Selectable` or `Ex_AutoHighlight` on the target. A window filter or handler can forward key input with `ExFocusScope::dispatchKey()`.

**Returns**

The `ExCallback&` overload returns `true` on success and `false` if the callback is empty, already registered, or pending removal. The function-pointer overloads return no value. [`tryAddListenerCopy()`](ExCallback.md#excallbackpool) copies the target of `src` into `pool` and returns a registration handle, or an empty handle on failure.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExWidget::getSelectable`](ExWidget.md#getselectable) · [Examples](#examples)

## removeListener

Remove the first listener matching the event type and priority.

**Synopsis**

```cpp
#include <extk2.h>

void removeListener(const uint32 type, const uint8 prio = 5U);
```

**Arguments**

- `type` — Event type used to register the listener.
- `prio` — Priority used at registration. Omitting this argument matches only entries with priority `5U`.

**Library**

`libex2`

**Description**

Call on the GUI thread. The search includes entries registered with `addListener()` and `link()`. If several entries match, only the newest is removed. If none match, the call has no effect. During traversal, the entry is marked for removal and skipped from the next invocation onward. To target a specific link, call `unlink()` on its handle.

Function and data pointers are ignored. Reserve a distinct priority to avoid removing another module’s registration. For a one-shot listener, returning `Ex_Remove` removes that exact registration.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::addListener`](ExWidget.md#addlistener) · [`ExWidget::link`](ExWidget.md#link) · [`ExLink::unlink`](ExLink.md#unlink) · [Examples](#examples)

## invokeListener

Invoke listeners of the specified type synchronously in priority order.

**Synopsis**

```cpp
#include <extk2.h>

uint32 invokeListener(const uint32 type);

uint32 invokeListener(const uint32 type, const ExCbInfo* cbinfo);
```

**Arguments**

- `type` — Event type used to select listeners. It may differ from `cbinfo->type`.
- `cbinfo` — Address of event information valid during the call. The callback receives this address directly and must not retain it. Omitting the argument creates a temporary `ExCbInfo(type)`.

**Library**

`libex2`

**Description**

The `type` argument selects the [listener bucket](ExCallback.md#exlistenerlist) for the registered type. For example, `invokeListener(Ex_CbActivate, &info)` calls listeners registered for `Ex_CbActivate` even when `info.type` is `Ex_CbButPress`.

Runs on the GUI thread with this widget as the sender. Smaller priority values run first. Within a priority, the newest registration runs first. `Ex_Continue` advances to the next listener. `Ex_Remove` removes the current listener and continues. `Ex_Break` stops traversal. `Ex_End` removes the current listener and stops traversal. `Ex_Halt` stops traversal and sets the termination status on the dispatching `ExWatch`, if present.

Use a unique event value starting at `Ex_CbUser` for application events. If you omit the argument, the automatically created `ExCbInfo` has `exmsg` set to `nullptr`. Earlier listeners’ return codes are not accumulated.

**Returns**

Returns `Ex_Continue` if no listener ran. Otherwise, the result combines the last listener's return code with the event loop's termination status.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [Examples](#examples)

## Examples

![The panel starts at (10, 20). Adding the child offset of (8, 8) gives (18, 28) in the window.](img/ExWidget.svg)

Lay out a field inside a panel and toggle the field's visibility while its parent is hidden. `layout()` takes a position relative to the parent. `getBox()` reports coordinates relative to the window.

```cpp
#include <extk2.h>
#include <algorithm>
#include <cstdio>

ExBox placeChild(ExWidget& child, int32 width) {
    ExRect bounds(8, 8, std::max(0, width - 16), 32);
    child.layout(bounds);
    return child.getBox();
}

int main() {
    ExWindow window;
    window.init("form", 320, 200);
    ExWidget panel, field;
    const ExRect bounds(10, 20, 160, 60);
    panel.init(&window, "panel", &bounds);
    field.init(&panel, "field");
    const ExBox box = placeChild(field, bounds.w);
    std::printf("box=(%d, %d, %d, %d)\n", box.l, box.t, box.r, box.b);

    panel.setVisible(false);
    field.setVisible(false);
    field.setVisible(!field.isFlagVisible());
    std::printf("flag=%d visible=%d\n", field.isFlagVisible(), field.isVisible());
    panel.setVisible(true);
    std::printf("visible=%d\n", field.isVisible());
    window.destroy();
}
```

Adding the inset `(8, 8)` to the panel origin `(10, 20)` produces `box=(18, 28, 162, 60)`. The last two values are the right and bottom edges.

While the panel is hidden, enabling the field's own visibility gives `flag=1 visible=0`. Showing the panel restores `visible=1`. Use `isFlagVisible()` when toggling the field's own setting.

### Switch pages and position a popup

Place `popup`, a direct child of the window, just below a button. `switchPage()` keeps the old page’s descendants attached to it. Retain that page so you can reattach or destroy it.

```cpp
#include <extk2.h>

void switchPage(ExWidget& frame, ExWidget*& current, ExWidget& page) {
    if (current == &page) return;
    if (current) current->detachParent();
    frame.attachTail(&page);
    current = &page;
}

void showBelow(ExWidget& popup, const ExWidget& button) {
    const ExRect rc = button.getRect();
    popup.setPos(ExPoint(rc.x, rc.bottom()));
    popup.setVisible(true);
    popup.toFront();
}
```

### Count a subtree and find a visible entry

`countWidgets()` includes the root and hidden widgets. Start `findVisible()` at the tree root to skip hidden branches. If an ID occurs more than once, the first match wins, with frontmost siblings visited first. The match is stored separately from the return value of `enumFrontToBack()`.

```cpp
#include <extk2.h>

int32 countWidgets(ExWidget& root) {
    int32 count = 0;
    ExWidget* const end = root.last();
    for (ExWidget* w = &root; w; w = w->next()) {
        ++count;
        if (w == end) break;
    }
    return count;
}

struct Search {
    int32 id;
    ExWidget* match = nullptr;

    uint32 visit(ExWidget* w, ExCbInfo* info) {
        if (info->type != Ex_CbEnumEnter) return Ex_Continue;
        if (!w->isFlagVisible()) return Ex_Discard;
        if (w->id != id) return Ex_Continue;
        match = w;
        return Ex_Break;
    }
};

ExWidget* findVisible(ExWidget& root, int32 id) {
    Search search{id};
    ExWidget::enumFrontToBack(&root, &root, ExCallback(&search, &Search::visit), nullptr);
    return search.match;
}
```

### Install and remove a column layout listener

Give each direct child a 40-pixel row. Call `installColumn()` once. To remove the listener, call `panel.removeListener(Ex_CbLayout, columnPriority)`. Reserve priority 20 for this listener.

```cpp
#include <extk2.h>

constexpr uint8 columnPriority = 20U;

uint32 layoutColumn(void*, ExWidget* panel, ExCbInfo* info) {
    const auto* bounds = static_cast<const ExRect*>(info->data);
    int32 y = 0;
    for (auto* row = panel->getChildHead(); row; row = row->getBroNext()) {
        ExRect rc(0, y, bounds->w, 40);
        row->layout(rc);
        y += rc.h;
    }
    return Ex_Continue;
}

void installColumn(ExWidget& panel) {
    panel.addListener(layoutColumn, nullptr, Ex_CbLayout, columnPriority);
    ExRect bounds = panel.area;
    panel.layout(bounds);
}
```

### A button with a larger touch target

`makeButton()` creates a button whose color changes while pressed. The drawing callback fills the entire widget, so the button declares full opaque coverage. After rendering, its hit area extends eight pixels beyond each edge. Where targets overlap, the frontmost candidate is tested first.

```cpp
#include <extk2.h>
#include <appgl.h>

void drawButton(void*, ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    const bool pressed = w->getFlags(Ex_ButPressed) != 0U;
    const auto color = pressed ? AppGl::Color(.9, .5, .1) : AppGl::Color(.4, .4, .4);
    gl.fill_rect_rgba(AppGl::Rect(w->calcRect()), color);
    gl.restoreDraw();
}

ExWidget* makeButton(ExWidget& parent, const ExRect& bounds) {
    auto* button = ExWidget::create(&parent, "counter", &bounds);
    button->drawFunc = ExDrawFunc(drawButton, static_cast<void*>(nullptr));
    button->setFlags(Ex_Selectable | Ex_AutoHighlight);
    button->setSelect(ExBox(8, 8, 8, 8));
    button->setOpaque(true);
    return button;
}
```

### Extending input below a menu bar while a menu is open

This example assumes a full-width bar at the top of the window with `Ex_Selectable` set and the first render complete. Call the function when opening or closing a menu. In a 480-pixel-high window with a 30-pixel bar, the bottom margin is 450 pixels while open and zero while closed.

```cpp
#include <extk2.h>
#include <algorithm>

void setMenuInput(ExWidget& bar, int32 windowHeight, bool open) noexcept {
    const int32 bottom = open ? std::max(0, windowHeight - bar.area.h) : 0;
    bar.setSelect(ExBox(0, 0, 0, bottom));
}
```

With the menu open and `const ExPoint pt(10, 479);`, `bar.isExtentContainPoint(pt)` returns `false` and `bar.isSelectContainPoint(pt)` returns `true`. After closing, both return `false` for the same point. If the window resizes while the menu stays open, recalculate the margin with the new height.

### Partial coverage and damage at the right edge

Recompute the fully filled center strip of a rounded panel after each layout. `redrawTail()` requests an update at the right edge of a rendered graph, limiting the strip to the graph width.

```cpp
#include <extk2.h>
#include <algorithm>

void updateCoverage(ExWidget& panel, int32 radius) {
    panel.setOpaque(false);
    const ExRect& a = panel.area;
    if (radius < 0 || a.w <= 0 || a.h <= 0 || radius >= a.h - radius) {
        panel.setOpaqueRegion(ExRegion());
        return;
    }
    panel.setOpaqueRegion(ExRegion(ExBox(0, radius, a.w, a.h - radius)));
}

void redrawTail(ExWidget& graph, int32 width) {
    ExBox box = graph.calcBox();
    if (!box.valid() || width <= 0) return;
    box.l = box.r - std::min(width, box.width());
    graph.damage(box);
}
```

### Activation and value changes

Initialize a `Counter` and call `counter.listen(button)`. Intermediate press and release notifications are ignored. Each completed activation increments the value once. A `valueChanged` listener can read `info->data` as a `const int32*` during the call. Calling `counter.destroy()` unlinks the listener.

```cpp
#include <extk2.h>
#include <limits>

constexpr uint32 valueChanged = Ex_CbUser + 1U;

struct Counter : ExWidget {
    uint32 onButton(ExWidget*, ExCbInfo* info) {
        if (info->type != Ex_CbActivate || value == std::numeric_limits<int32>::max())
            return Ex_Continue;
        ++value;
        damage();
        ExCbInfo change(valueChanged, 0U, nullptr, &value);
        return invokeListener(valueChanged, &change);
    }

    ExLink listen(ExWidget& button) {
        return button.link(this, &Counter::onButton, Ex_CbActivate);
    }
};
```

[Build and run this example](README.md#run-standalone-examples) · [connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [Back to top](#exwidget-class) · [API index](README.md)
