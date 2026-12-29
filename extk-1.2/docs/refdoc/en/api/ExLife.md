# ExLife class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExLife.md)

Issue tokens that track the receiver’s lifetime. Calling `invalidate()` expires all tokens issued so far.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExLife`](#exlife) · [`weak`](#weak) · [`invalidate`](#invalidate)

## ExLife

Create an `ExLife` object to manage tokens that bind callbacks or timers to the lifetime of an ordinary object.

**Synopsis**

```cpp
#include <extk2.h>

ExLife() noexcept = default;
```

**Library**

`libec2` / `libex2`

**Description**

Store this object as a member of the receiver. It creates its lifetime state on the first call to `weak()` and cannot be copied or moved. Destruction unlinks listeners, so destroy the object in the event loop that manages the receiver. To unlink callbacks before other teardown work, call `invalidate()` at the start of the receiver's destructor.

**Returns**

No return value.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExLife::invalidate`](ExLife.md#invalidate) · [Examples](#examples)

## weak

Issue a token that observes the current lifetime.

**Synopsis**

```cpp
#include <extk2.h>

ExWeakLife weak() const;
```

**Library**

`libec2` / `libex2`

**Description**

The first call allocates the lifetime state. Tokens from the same owner expire together on the next `invalidate()` call or on destruction. Calling this function again after invalidation starts a new lifetime. Earlier tokens remain expired. Obtain the token in the owner's event loop and pass it by value as needed.

**Returns**

An `ExWeakLife` value that owns neither the lifetime owner nor the receiver.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExWeakLife::expired`](ExWeakLife.md#expired) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [Examples](#examples)

## invalidate

Expire all outstanding tokens.

**Synopsis**

```cpp
#include <extk2.h>

void invalidate() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Call in the owner’s event loop. The call disconnects listeners and cancels scheduled and repeating timers bound to this lifetime. Callbacks already running continue to completion. The queue skips pending messages when it checks their tokens. Calling again before issuing a new token has no further effect.

The queue checks apply to [GUI messages](Global.md#expostmessage) sent with a lifetime token. [ExWatch::post()](ExWatch.md#post) keeps only the callback and data addresses, so `invalidate()` cannot cancel those calls. Keep both addresses valid until execution or watch shutdown completes.

**Returns**

No return value.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExTimer::fini`](ExTimer.md#fini) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [Examples](#examples)

## Examples

![Both listeners use the same token. Neither invokes onLayout() after invalidate().](img/ExLife.svg)

Observe layout changes on two widgets with one lifetime token. `watchPair()` starts a fresh session and removes the first registration if the second one fails.

```cpp
#include <extk2.h>

struct LayoutObserver {
    ExLife session;
    bool changed = false;

    uint32 onLayout(ExWidget*, ExCbInfo*) {
        changed = true;
        return Ex_Continue;
    }

    // Observe several widgets with the same token.
    bool watch(ExWidget& widget) {
        return widget.link(session.weak(), this, &LayoutObserver::onLayout,
                              Ex_CbLayout).linked();
    }

    bool watchPair(ExWidget& first, ExWidget& second) {
        stopAll();
        if (watch(first) && watch(second)) return true;
        stopAll();
        return false;
    }

    void stopAll() {
        session.invalidate();
        changed = false;
    }
};
```

Once both listeners are registered, calling `layout()` on either widget sets `changed` to `true`. After `stopAll()`, it stays `false` even if both widgets run layout again. To resume observation, call `watchPair()` to register both listeners again.

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [Back to top](#exlife-class) · [API index](README.md)
