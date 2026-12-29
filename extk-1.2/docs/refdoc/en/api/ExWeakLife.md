# ExWeakLife class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExWeakLife.md)

Check whether a token has expired without keeping the receiver alive.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExWeakLife`](#exweaklife) · [`expired`](#expired)

## ExWeakLife

Create an expired token or obtain a token for the current lifetime from an `ExLife` object.

**Synopsis**

```cpp
#include <extk2.h>

ExWeakLife() noexcept;
ExWeakLife(const ExLife& life);
```

**Arguments**

- `life` — The `ExLife` object that issues the token.

**Library**

`libec2` / `libex2`

**Description**

The default constructor creates an expired token. The second constructor is the same as [`life.weak()`](ExLife.md#weak) and is implicit, so an `ExLife` can be passed wherever a token is expected, such as [`ExGateOf::link`](ExGate.md#exgateof). Like `weak()`, it may allocate the lifetime's state, so convert on the owner's thread.

**Returns**

No return value.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExWeakLife::expired`](#expired)

## expired

Check whether the lifetime token has expired.

**Synopsis**

```cpp
#include <extk2.h>

bool expired() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

A default-constructed token is expired. Tokens also expire when the owner calls `invalidate()` or is destroyed. Copying or querying a token does not extend the owner's lifetime. The owner can disappear immediately after this call, so worker threads should pass the token to `ExPostMessage()` and avoid accessing the receiver directly.

**Returns**

`true` if the token has expired, or `false` if its lifetime is still active.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`ExPostMessage`](Global.md#expostmessage) · [Examples](#examples)

## Examples

![On the GUI thread, call damage() only if the widget’s lifetime token has not expired.](img/ExWeakLife.svg)

Save the widget and its lifetime token together for a deferred redraw. If the widget is destroyed before `run()` executes on the GUI thread, the expired token causes the request to be skipped.

```cpp
#include <extk2.h>

// Create and run this on the GUI thread.
struct DeferredRedraw {
    ExWeakLife life;
    ExWidget* target;

    explicit DeferredRedraw(ExWidget& widget)
        : life(widget.lifetime()), target(&widget) {}

    void run() const {
        if (!life.expired()) {
            target->damage();
        }
    }
};
```

After opening the window, create the callback on the GUI thread with `auto send = makeResultPoster(window)`. Copy the callback to a worker and call `send(42)`. When the window receives `WM_COMMAND`, `wParam` contains command ID `1002`, and `lParam` contains the result `42`.

If posting fails, `send()` returns `false`. If the window is destroyed after posting, the queue skips the message. Finish posting before the GUI event loop exits.

```cpp
#include <extk2.h>

auto makeResultPoster(ExWindow& window) {
    return [handle = window.getHwnd(), life = window.lifetime()](int32 result) {
        if (handle == None) return false;
        return ExPostMessage(ExMsg(handle, WM_COMMAND, 1002U, result), life);
    };
}
```

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [Back to top](#exweaklife-class) · [API index](README.md)
