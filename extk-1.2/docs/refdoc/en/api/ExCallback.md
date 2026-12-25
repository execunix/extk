# ExCallback API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCallback.md)

Connect callbacks, interpret their arguments, and control input dispatch.

[libex2/excallback.h](../../../../libex2/excallback.h) · [libex2/extypes.h](../../../../libex2/extypes.h) · [libex2/excallback.cpp](../../../../libex2/excallback.cpp) · [libex2/exwproc.cpp](../../../../libex2/exwproc.cpp) · [libex2/exapp.h](../../../../libex2/exapp.h)

[`ExCallback`](#excallback) · [`ExCallbackList`](#excallbacklist) · [`ExListenerList`](#exlistenerlist) · [`ExDrawFunc`](#exdrawfunc) · [`ExFlushFunc`](#exflushfunc) · [`ExNotify`](#exnotify) · [`ExCbInfo`](#excbinfo) · [`ExCallbackType`](#excallbacktype) · [`ExCallbackRet`](#excallbackret) · [`Ex_CbActivate`](#ex_cbactivate)

## ExCallback

Wrap a filter, handler, timer, or tree traversal callback.

**Synopsis**

```cpp
#include <ex.h>

ExCallback() noexcept;
template <typename A, typename B, typename C>
ExCallback(uint32 (*f)(A*, B*, C*), A* d) noexcept;
template <typename A, typename B, typename C>
ExCallback(A* d, uint32 (A::*f)(B*, C*)) noexcept;
```

**Arguments**

- `f` — Free function, static member function, or pointer to a member function.
- `d` — First argument of a free function or the receiver for a member function.

**Library**

`libex2`

**Description**

The wrapper stores the target and function pointer without allocating memory or extending the receiver lifetime. Use `link()` for lifetime-bound listeners and `initBound()` for timers.

Pass a mutable receiver pointer. With no data, declare a `void*` first argument and pass `static_cast<void*>(nullptr)` for template deduction. Unary `+` converts a captureless lambda to a function pointer. Pass additional state through `d`.

**Returns**

Constructors have no return value.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExCbInfo`](#excbinfo) · [`ExCallbackRet`](#excallbackret) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [Examples](#examples)

## ExCallbackList

Invoke callbacks in priority order without filtering by event type.

**Synopsis**

```cpp
#include <ex.h>

ExCallbackList() noexcept;
ExCallbackList(const ExCallbackList&) = delete;
ExCallbackList& operator=(const ExCallbackList&) = delete;

void add(const ExCallback& cb, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(uint32 (*f)(A*, B*, C*), A* d, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(A* d, uint32 (A::*f)(B*, C*), uint8 prio = 5U);
void remove(const ExCallback& cb);
template <typename B, typename C>
uint32 invoke(B* object, C* cbinfo);
size_t size() const;
```

**Arguments**

- `cb`, `f`, `d` — An [ExCallback](#excallback) value or a function with its receiver or data pointer.
- `prio` — Priority. The default is 5.
- `object`, `cbinfo` — The two arguments passed to each callback.

**Library**

`libex2`

**Description**

`ExCallbackList` cannot be copied or moved. Pass it by reference as `ExCallbackList&`. You can copy an `ExCallback` value and register it in several lists. The caller manages the receiver’s lifetime.

`invoke()` calls callbacks synchronously, starting with the lowest priority number. Ties favor the newest registration. In this order, `remove(cb)` removes the first entry matching the function and receiver or data pointer. Additions and removals during dispatch follow the same deferral rules as [ExListenerList](#exlistenerlist).

**Returns**

`add()` and `remove()` return no value. `size()` counts all registrations, including pending changes. `invoke()` returns the last callback’s result, or `Ex_Continue` if no callback ran. If the result has the `Ex_Halt` bit, `invoke()` also sets the `Ex_End` bits.

**Classification**

Linux and Windows. Register, invoke, and remove callbacks on the same thread for each list.

**See also**

[`ExCallback`](#excallback) · [`ExListenerList`](#exlistenerlist) · [`ExCallbackRet`](#excallbackret)

## ExListenerList

Register and invoke callbacks by event type. Remove one registration, all registrations of a type, or the entire contents of the list.

**Synopsis**

```cpp
#include <ex.h>

ExListenerList() noexcept;
ExListenerList(const ExListenerList&) = delete;
ExListenerList& operator=(const ExListenerList&) = delete;

void add(const ExCallback& cb, uint32 type, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(uint32 (*f)(A*, B*, C*), A* d, uint32 type, uint8 prio = 5U);
template <typename A, typename B, typename C>
void add(A* d, uint32 (A::*f)(B*, C*), uint32 type, uint8 prio = 5U);

size_t remove();
size_t remove(uint32 type);
bool remove(uint32 type, uint8 prio);
bool remove(uint32 type, const ExCallback& cb);

template <typename B, typename C>
uint32 invoke(uint32 type, B* object, C* cbinfo);
size_t size() const;
```

**Arguments**

- `type`, `prio` — Event type and priority. The default priority for registration is 5.
- `cb`, `f`, `d` — An [ExCallback](#excallback) value or a function with its receiver or data pointer.
- `object`, `cbinfo` — Sender and callback information. Use an `ExObject` type for `B` and an `ExCbInfo` type for `C`.

**Library**

`libex2`

**Description**

`ExListenerList` cannot be copied or moved. Pass it by reference as `ExListenerList&`.

`add()` copies the callback without extending the receiver’s lifetime. `invoke()` calls callbacks of the specified type synchronously. Lower priority numbers come first. Ties favor the newest registration. `remove()` searches in the same order.

**Migration** — Previously, `remove(type)` removed one registration at priority 5. Use `remove(type, 5U)` to keep that behavior. Now `remove(type)` removes all registrations of that type.

Entries added during dispatch (`fHoldOff`) can be marked for removal even though they cannot run until the outermost `invoke()` returns. Dispatch and removal both skip entries marked for removal (`fRemoved`). The list erases them when the outermost call ends.

You can register the same callback more than once. An explicit `remove(…)` call and a callback’s `Ex_Remove` return value act independently. If both target the same registration, only one entry is removed. If a callback removes another registration and returns `Ex_Remove`, its own registration is removed too.

**Returns**

| Call | Registrations removed | Return value |
| --- | --- | --- |
| `remove()` | All registrations of all types | Number removed |
| `remove(type)` | All registrations of this type | Number removed |
| `remove(type, prio)` | First match by type and priority | `true` on removal, otherwise `false` |
| `remove(type, cb)` | First match by type, function, and receiver or data pointer | `true` on removal, otherwise `false` |

During dispatch, the result counts only entries newly marked for removal by this call. `size()` includes entries awaiting activation or deletion. `invoke()` returns the last callback’s result, or `Ex_Continue` if no callback ran. If the result has the `Ex_Halt` bit, `invoke()` also sets the `Ex_End` bits.

**Classification**

Linux and Windows. Register, invoke, and remove callbacks on the same thread for each list.

**See also**

[`ExCallbackList`](#excallbacklist) · [`ExCallbackRet`](#excallbackret) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [Examples](#examples)

## ExDrawFunc

Bind a drawing function to a widget’s `drawFunc`.

**Synopsis**

```cpp
#include <ex.h>

ExDrawFunc() noexcept;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(void (*f)(A*, B*, C*, D*), A* d) noexcept;
template <typename A, typename B, typename C, typename D>
ExDrawFunc(A* d, void (A::*f)(B*, C*, D*)) noexcept;
```

**Arguments**

- `f` — Free function, static member function, or pointer to a member function.
- `d` — First argument of a free function or the receiver for a member function.

**Library**

`libex2`

**Description**

Use an `ExCanvas` type for `B`, exactly `ExWgtRes` or `const ExWgtRes` for `C`, and an `ExRegion` type for `D`. Test registration with `if (widget->drawFunc)`. Clip drawing to the supplied damage region.

**Returns**

Constructors have no return value.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExCairo::ExCairo`](ExCairo.md#excairo) · [`ExRender::render`](ExRender.md#render) · [`ExFlushFunc`](#exflushfunc) · [Examples](#examples)

## ExFlushFunc

Bind the window’s `flushFunc` and `paintFunc`.

**Synopsis**

```cpp
#include <ex.h>

ExFlushFunc() noexcept;
template <typename A, typename W>
ExFlushFunc(void (*f)(A*, W*, const ExRegion*), A* d) noexcept;
template <typename A, typename W>
ExFlushFunc(A* d, void (A::*f)(W*, const ExRegion*)) noexcept;
```

**Arguments**

- `f` — Free function, static member function, or pointer to a member function.
- `d` — First argument of a free function or the receiver for a member function.

**Library**

`libex2`

**Description**

The callback receives a window followed by an update region. Both are borrowed. See [ExWindow::flush](ExWindow.md#flush) for the presentation sequence.

**Returns**

Constructors have no return value.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExDrawFunc`](#exdrawfunc) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWindow::paint`](ExWindow.md#paint) · [Examples](#examples)

## ExNotify

Wrap an I/O callback for a watch.

**Synopsis**

```cpp
#include <ex.h>

ExNotify() noexcept;
template <typename A, typename B>
ExNotify(uint32 (*f)(A*, B*), A* d) noexcept;
template <typename A, typename B>
ExNotify(A* d, uint32 (A::*f)(B*)) noexcept;
```

**Arguments**

- `f` — Free function, static member function, or pointer to a member function.
- `d` — First argument of a free function or the receiver for a member function.

**Library**

`libex2`

**Description**

`ioAdd()` and `ioMod()` store callbacks taking an `epoll_event`. Unregister before releasing the receiver.

**Returns**

Constructors have no return value.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExWatch::ioMod`](ExWatch.md#iomod) · [`ExWatch::ioDel`](ExWatch.md#iodel) · [Examples](#examples)

## ExCbInfo

Describe the event that triggered a callback.

**Synopsis**

```cpp
#include <ex.h>

uint32 type;
uint32 subtype;
ExMsg* exmsg;
void* data;

ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr) noexcept;
```

**Arguments**

- `t, s` — Event `type` and more specific `subtype`.
- `e, d` — Source message `exmsg` and optional payload `data`. Either pointer can be null.

**Library**

`libex2`

**Description**

Listeners, filters, handlers, and timers receive this as their last argument. Copy needed values before returning. Copying the structure does not copy the objects its pointers refer to.

| `type` | `subtype` and `data` |
| --- | --- |
| `Ex_CbLayout` | `Ex_LayoutInit` and an `ExRect*` to the new area. |
| `Ex_CbGotFocus`, `Ex_CbLostFocus` | `1` for the direct target, `0` for ancestors. `data` is the new focus widget or `nullptr`. |
| `Ex_CbTimer` | `data` is the expired `ExTimer*`. |
| Application-defined type | Set by the caller of `invokeListener()`. |

**Returns**

Constructors have no return value.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExCallbackType`](#excallbacktype) · [`ExMsg`](ExMsg.md) · [`ExWindow::giveFocus`](ExWindow.md#givefocus) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [Examples](#examples)

## ExCallbackType

Select the listener category and identify the delivered event.

**Synopsis**

```cpp
#include <ex.h>

enum class ExCallbackType : uint32;
const uint32 Ex_CbActivate = static_cast<uint32>(ExCallbackType::Ex_CbActivate);
const uint32 Ex_CbUser = static_cast<uint32>(ExCallbackType::Ex_CbUser);
```

**Library**

`libex2`

**Description**

| Category | Registration and delivery |
| --- | --- |
| `Ex_CbActivate` | Register once with `addListener()` for pointer movement, press, repeat, release, and click. Inspect `type` to distinguish them. |
| `Ex_CbGotFocus`, `Ex_CbLostFocus` | A widget enters or leaves the focus path. |
| `Ex_CbLayout`, `Ex_CbDestroyed` | Layout and destruction notifications. |
| `Ex_CbKeyPress`, `Ex_CbKeyRepeat`, `Ex_CbKeyRelease` | A window calling `ExFocusScope::dispatchKey()` sends these from the focused widget toward the root. |
| `Ex_CbFilter`, `Ex_CbHandler` | Register with the window’s `addFilter()` and `addHandler()`. |
| `Ex_CbTimer` | Configure with `init()`, `initBound()`, or `setup()` on the timer. |
| `Ex_CbEnumEnter`, `Ex_CbEnumLeave` | `enumBackToFront()` and `enumFrontToBack()` report entering and leaving each node. |

`Ex_CbRealized` and `Ex_CbUnrealized` belong to the deprecated realization path. The default dispatcher does not automatically send `Ex_CbBlocked`, `Ex_CbHotkey`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbDND`, `Ex_CbException`, or `Ex_CbInput`.

**Value**

Allocate custom events starting at `Ex_CbUser` (`0x100U`).

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExCbInfo`](#excbinfo) · [`Ex_CbActivate`](#ex_cbactivate) · [`ExFocusScope::dispatchKey`](ExFocusScope.md#dispatchkey) · [`ExWidget::addListener`](ExWidget.md#addlistener) · [Examples](#examples)

## ExCallbackRet

Use return flags to control further processing.

**Synopsis**

```cpp
#include <ex.h>

enum class ExCallbackRet : uint32;
inline bool ExIsHalt(const uint32 r);
```

**Arguments**

- `r` — Return code or watch flags.

**Library**

`libex2`

**Description**

| Code | Listener, filter, or handler | Timer |
| --- | --- | --- |
| `Ex_Continue` (`0x00`) | Call the next callback. | Continue if a repeat interval is set. |
| `Ex_Remove` (`0x01`) | Remove this registration and continue. | Stop automatic repeats. |
| `Ex_Break` (`0x02`) | Skip remaining callbacks. | Stop automatic repeats. |
| `Ex_End` (`0x03`) | Remove this registration and skip the rest. | Stop automatic repeats. |
| `Ex_Halt` (`0x80`) | Request shutdown of the associated watch. | Stop the timer’s watch. |

A filter returning the `Ex_Break` bit also skips default processing and handlers. On tree entry, `Ex_Discard` (`0x01`) skips the subtree and the node’s leave callback. I/O dispatch checks `Ex_Halt` first, followed by `Ex_Remove`.

**Returns**

`ExIsHalt(r)` returns `true` if the halt bit is set. Test for a break with `(r & Ex_Break) != 0U`.

**Classification**

Linux and Windows. The registration target determines the callback thread and lifetime.

**See also**

[`ExWindow::addFilter`](ExWindow.md#addfilter) · [`ExTimer::start`](ExTimer.md#start) · [`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExWidget::invokeListener`](ExWidget.md#invokelistener) · [Examples](#examples)

## Ex_CbActivate

Track input from pointer press through release.

**Synopsis**

```cpp
#include <ex.h>

// ExApp
static uint32 double_click_time;
static uint32 double_click_distance;

// exapp.h
extern uint32 ex_but_timer_default_initial;
extern uint32 ex_but_timer_default_repeat;
```

**Library**

`libex2`

**Description**

Dispatch proceeds through filters, default processing, and handlers. Pointer listeners run during default processing. An `Ex_CbActivate` listener on an `Ex_Selectable` widget receives the following `ExCbInfo::type` values.

| Input | Event sequence |
| --- | --- |
| `WM_MOUSEMOVE` | A target change produces `Ex_CbPtrLeave` and `Ex_CbPtrEnter` before `Ex_CbPtrMove`. |
| `WM_LBUTTONDOWN` | Call `setCapture()` during `Ex_CbButPress` to drag the widget. |
| Held button | `Ex_CbButRepeat` fires while the pressed and entered widgets match. `subtype` counts repeats and `exmsg` points to a copy of the press message. |
| `WM_LBUTTONUP` | `Ex_CbButRelease` precedes `Ex_CbActivate` when released over the pressed widget. The activation subtype is the total repeat count. |

Releasing elsewhere or canceling with `Ex_PtrCancelled`, for instance on focus loss, suppresses the final click. Copy any needed fields from the repeat message during the callback.

**Value**

Repeats default to 250 ms initially and 100 ms thereafter. Both double-click thresholds default to zero. For two presses on the same window and widget, the second message becomes `WM_LBUTTONDBLCLK` when the elapsed time is below `double_click_time` (microseconds, `300000U` for 0.3 seconds) and the sum of horizontal and vertical distances is below `double_click_distance` in pixels.

**Classification**

Linux and Windows. Dispatch input on the GUI thread.

**See also**

[`ExWindow::setCapture`](ExWindow.md#setcapture) · [`ExWindow::onRepeatBut`](ExWindow.md#onrepeatbut) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [`ExMsg`](ExMsg.md) · [Examples](#examples)

## Examples

First remove the priority 1 registration for `a`. At priority 5, the more recent registration for `b` is removed first. Invoke the two remaining registrations for `a`, then remove both entries of that type and the one entry of the other type. The program returns 0 on success.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <ex.h>

struct Observer {
    int calls = 0;
    uint32 onEvent(ExWidget*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
};

int main() {
    Observer a, b;
    const ExCallback cb(&a, &Observer::onEvent);
    constexpr uint32 type = Ex_CbUser;
    ExListenerList list;
    list.add(cb, type, 1U);
    list.add(cb, type);
    list.add(&b, &Observer::onEvent, type);
    list.add(cb, type, 7U);
    list.add(&b, &Observer::onEvent, type + 1U);

    if (!list.remove(type, cb)) return 1;
    if (!list.remove(type, 5U)) return 2;
    ExWidget sender;
    ExCbInfo info(type);
    list.invoke(type, &sender, &info);
    if (a.calls != 2 || b.calls != 0) return 3;
    if (list.remove(type) != 2U) return 4;
    return list.remove() == 1U ? 0 : 5;
}
```

Change the widget state only on the first click. Dispatch `Ex_CbActivate` twice to verify that the listener unregisters itself. Expect `first=1 second=0`.

```cpp
#include <ex.h>
#include <cstdio>

static uint32 onFirstClick(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue;
    }
    wgt->setFlags(Ex_Set);
    wgt->damage();
    return Ex_Remove;
}

void listenOnce(ExWidget* wgt) {
    wgt->addListener(onFirstClick, static_cast<void*>(nullptr), Ex_CbActivate);
}

int main() {
    ExWidget item;
    item.init(nullptr, "item");
    listenOnce(&item);
    ExCbInfo click(Ex_CbActivate);
    item.invokeListener(Ex_CbActivate, &click);
    const bool first = item.getFlags(Ex_Set) != 0;
    item.setFlags(Ex_Set, 0U);
    item.invokeListener(Ex_CbActivate, &click);
    const bool second = item.getFlags(Ex_Set) != 0;
    std::printf("first=%d second=%d\n", first, second);
    item.destroy();
    return first && !second ? 0 : 1;
}
```

Use these fragments on the GUI thread. Attach `trackFocus()` to a leaf input widget. When focus moves to a child, the parent can stay on the focus path without receiving `Ex_CbLostFocus`. Check `window->getFocused()` for the direct target. `notifySelection()` synchronously passes an application-defined selection index.

```cpp
#include <ex.h>

static uint32 onFocus(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->subtype == 1U) {
        const bool got = (cbinfo->type == Ex_CbGotFocus);
        wgt->setFlags(Ex_Highlighted, got ? Ex_BitTrue : 0U);
        wgt->damage();
    }
    return Ex_Continue;
}

void trackFocus(ExWidget* wgt) {
    wgt->addListener(onFocus, static_cast<void*>(nullptr), Ex_CbGotFocus);
    wgt->addListener(onFocus, static_cast<void*>(nullptr), Ex_CbLostFocus);
}

constexpr uint32 Ex_CbSelectionChanged = Ex_CbUser + 10U;

void notifySelection(ExWidget* list, int32* index) {
    ExCbInfo cbinfo(Ex_CbSelectionChanged, 0U, nullptr, index);
    (void)list->invokeListener(Ex_CbSelectionChanged, &cbinfo);
}
```

Call `Draggable::attach()` on one widget. Keeping the offset from the widget origin prevents a jump at the start of a drag. `link()` removes the listener if the receiver expires first.

```cpp
#include <ex.h>

struct Draggable {
    ExLife life;
    ExPoint grab = ExPoint(0);

    uint32 onEvent(ExWidget* wgt, ExCbInfo* cbinfo) {
        ExWindow* wnd = wgt->getWindow();
        if (!wnd || !cbinfo->exmsg) return Ex_Continue;
        const ExPoint pt = cbinfo->exmsg->pt;
        if (cbinfo->type == Ex_CbButPress) {
            grab = pt - wgt->area.u.pt;
            wnd->setCapture(wgt);
        } else if ((cbinfo->type == Ex_CbPtrMove) && (wnd->getPressed() == wgt)) {
            wgt->setPos(pt - grab);
        } else if (cbinfo->type == Ex_CbButRelease) {
            wnd->setCapture(nullptr);
        }
        return Ex_Continue;
    }
    void attach(ExWidget* wgt) {
        wgt->setFlags(Ex_Selectable);
        wgt->link(life.weak(), this, &Draggable::onEvent, Ex_CbActivate);
    }
};
```

Attach a `Chart` as a drawing callback. Call `detach()` before destroying it because `drawFunc` does not track its receiver.

```cpp
#include <ex.h>

class Chart {
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        ExCairo cr(canvas, damage);
        cr.fill_rect_rgba(ExCairo::Rect(wgt->calcRect()), ExCairo::Color(.1, .1, .1));
    }
public:
    void attach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc(this, &Chart::onDraw);
    }
    static void detach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc();
    }
};
```

[Build and run](README.md#run-standalone-examples) · [Top](#excallback-api) · [API index](README.md)
