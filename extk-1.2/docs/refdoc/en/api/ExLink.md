# ExLink class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExLink.md)

Check whether a listener is still connected or disconnect that listener.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExLink`](#exlink) · [`linked`](#linked) · [`unlink`](#unlink)

## ExLink

Create an empty handle with no listener.

**Synopsis**

```cpp
#include <extk2.h>

ExLink() noexcept = default;
```

**Library**

`libec2` / `libex2`

**Description**

You can assign the result of `link()` later. The handle is copyable, and all copies refer to the same registration. Destroying or overwriting a handle leaves the listener registered. Call `unlink()` to remove the registration.

**Returns**

No return value.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExButton::linkGroup`](ExButton.md#linkgroup) · [`ExLink::linked`](ExLink.md#linked) · [`ExLink::unlink`](ExLink.md#unlink) · [Examples](#examples)

## linked

Check whether the listener associated with this handle is still linked.

**Synopsis**

```cpp
#include <extk2.h>

bool linked() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Query the handle in the owner’s event loop. All copies report `false` when the registration ends or the receiver’s lifetime token expires. A listener registered during [list dispatch](ExCallback.md#exlistenerlist) waits for the outermost call to return before it can run. A replacement [gate](ExGate.md#invoke) target can run on the next nested invocation.

**Returns**

`true` if the registration and receiver token are both valid. Returns `false` for an empty or unlinked handle.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExLink::unlink`](ExLink.md#unlink) · [Examples](#examples)

## unlink

Unlink the listener associated with this handle.

**Synopsis**

```cpp
#include <extk2.h>

bool unlink() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Call on any copy in the owner's event loop, including from a running callback. Dispatch skips an unlinked listener if its turn has not yet arrived, and nested calls also skip it. A callback already in progress runs to completion. If the list is being traversed, removal of the entry waits until the outermost call returns.

**Returns**

`true` if this call unlinked the listener, or `false` if the handle was empty or already unlinked.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExLink::linked`](ExLink.md#linked) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [Examples](#examples)

## Examples

![After the counter switches to the second widget, activating the first no longer increments it.](img/ExLink.svg)

`ClickCounter` counts activations of one `ExWidget` at a time. `observe()` unlinks the previous listener before linking the next one, so observing the same widget twice never counts a single activation twice.

```cpp
#include <extk2.h>

struct ClickCounter {
    uint32 clicks = 0;
    ExLife life;
    ExLink link;

    uint32 onClick(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate) {
            ++clicks;
        }
        return Ex_Continue;
    }

    // Switch the widget to observe on the GUI thread.
    bool observe(ExWidget& source) {
        link.unlink();
        link = source.link(life.weak(), this, &ClickCounter::onClick, Ex_CbActivate);
        return link.linked();
    }

    bool stop() { return link.unlink(); }
};
```

Start with two initialized widgets. Call `observe(first)` and then `first.invokeListener(Ex_CbActivate)`. The value of `clicks` is now `1`. Call `observe(second)` and invoke the listener once on each widget. Only the second widget increments `clicks`, bringing it to `2`. Two consecutive calls to `stop()` return `true` and then `false`.

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [Back to top](#exlink-class) · [API index](README.md)
