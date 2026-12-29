# ExGate class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExGate.md)

When the sender calls `invoke()`, the gate delivers the event to the connected listener. The gate holds one callback bound to the receiver’s lifetime.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExGate`](#exgate) · [`link`](#link) · [`linked`](#linked) · [`unlink`](#unlink) · [`block`](#block) · [`invoke`](#invoke) · [`ExGateOf`](#exgateof)

## ExGate

Create an empty gate.

**Synopsis**

```cpp
#include <extk2.h>

ExGate() noexcept;
~ExGate() noexcept;
ExGate(const ExGate&) = delete;
ExGate& operator=(const ExGate&) = delete;
```

**Library**

`libec2` / `libex2`

**Description**

A gate is the single-listener counterpart of a listener list. The sender owns it as a member and calls it with `invoke()`. The gate keeps its address while linked, so it cannot be copied or moved. Destroying the gate unlinks its callback, and an `invoke()` still running reports that the gate is gone. [ExIoHandle](ExIoHandle.md#link) keeps its receiver, and [ExStream](ExStream.md#linkframer) its framer, in a gate.

**Returns**

No return value.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExGate::link`](#link) · [`ExGate::invoke`](#invoke) · [`ExLink`](ExLink.md) · [Examples](#examples)

## link

Link the callback, replacing the previous one.

**Synopsis**

```cpp
#include <extk2.h>

template <typename A, typename B, typename C>
ExLink link(A* receiver, uint32 (A::*method)(B*, C*));

template <typename A, typename B, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(B*, C*));

ExLink link(const ExWeakLife& life, const ExCallback& callback);
```

**Arguments**

- `life` — Token that ends the link when it expires. The first form uses `receiver->lifetime()`.
- `receiver` — Object whose member function handles the call.
- `method` — Member function that receives the sender as `B*` and the argument as `C*`.
- `callback` — Callback to link, such as an [ExCallback](ExCallback.md#excallback) built from a function and its data.

**Library**

`libec2` / `libex2`

**Description**

The gate holds one callback. A new link replaces the previous one, whose handles then report `false` from `linked()`. The link ends when the token expires, when `unlink()` is called on the gate or any copy of the handle, or when the callback returns `Ex_Remove`.

The gate stores only the call information for free and member functions. For [inline captures](ExCallback.md#bind), the gate borrows the original object. `callback.reset()` fails while the link exists. Destroying the capture owner removes the link.

**Returns**

Returns an `ExLink` for the new connection. If `receiver`, `method`, or `callback` is null or the token has expired, the gate keeps the previous connection and returns an empty handle.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExGate::unlink`](#unlink) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExLife::weak`](ExLife.md#weak) · [Examples](#examples)

## linked

Check whether the gate holds a callback.

**Synopsis**

```cpp
#include <extk2.h>

bool linked() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Becomes `false` when the link ends for any of the reasons listed under [`link`](#link).

**Returns**

`true` while a callback is linked, also when the gate is [blocked](#block).

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExGate::link`](#link) · [`ExLink::linked`](ExLink.md#linked)

## unlink

Drop the callback.

**Synopsis**

```cpp
#include <extk2.h>

void unlink() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

Handles returned by `link()` report `false` from `linked()` afterwards. Calling it on an empty gate does nothing. The callback may call it while it runs.

**Returns**

No return value.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExGate::link`](#link) · [`ExLink::unlink`](ExLink.md#unlink)

## block

Stop calls without dropping the link.

**Synopsis**

```cpp
#include <extk2.h>

bool block() noexcept;
void unblock() noexcept;
bool blocked() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

While the gate is blocked, `invoke()` returns `true` without running the callback. The gate discards calls that arrive during this time. Blocking preserves the connection, so `linked()` continues to return `true`. The connection ends when the receiver’s lifetime expires. The gate stores the blocked state, which persists across `unlink()` and a subsequent `link()`. A callback can block its own gate. The gate records only whether it is blocked. For nested calls, save the return value of `block()` and call `unblock()` only if the gate was previously unblocked.

**Returns**

`block()` returns `true` if the gate was blocked already. `blocked()` returns the current state.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExGate::invoke`](#invoke) · [`ExGate::linked`](#linked)

## invoke

Call the callback.

**Synopsis**

```cpp
#include <extk2.h>

bool invoke(const void* source, const void* argument);
```

**Arguments**

- `source` — Sender passed to the callback as its first argument.
- `argument` — Argument passed to the callback as its second argument.

**Library**

`libec2` / `libex2`

**Description**

Does nothing if the gate is empty or [blocked](#block). The callback may link another callback, unlink, or destroy the gate together with the sender that owns it. If it returns `Ex_Remove` and did not link another callback, the gate unlinks it. Nested calls are allowed.

**Returns**

`false` if the call destroyed the gate. Return at once in that case and do not touch the sender. Returns `true` otherwise, including for an empty or blocked gate.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExIoHandle::link`](ExIoHandle.md#link) · [`ExCallback`](ExCallback.md#excallback) · [Examples](#examples)

## ExGateOf

Check the types of a gate's callbacks, and link lambdas.

**Synopsis**

```cpp
#include <extk2.h>

template <typename S, typename C>
class ExGateOf : public ExGate {
public:
    template <typename A, typename B, typename D>
    ExLink link(A* receiver, uint32 (A::*method)(B*, D*));
    template <typename A, typename B, typename D>
    ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(B*, D*));
    template <typename F>
    ExLink link(const ExWeakLife& life, F&& function);
    bool invoke(S* source, C* argument);
};
```

**Arguments**

- `S` — Sender type that `invoke()` passes first.
- `C` — Argument type that `invoke()` passes second.
- `life` — Token that ends the link when it expires. An `ExLife` passed here is converted to its token.
- `function` — Function object, such as a lambda or a plain function, called with `S*` and `C*`. Move-only function objects are accepted.

**Library**

`libec2` / `libex2`

**Description**

A member function must accept a pointer of type `S*` or a pointer to a base class of `S`, followed by `C*`. Either pointer may refer to a `const` object. A signature mismatch fails at compile time. The gate binds a function object to `life`. Pass the captured object’s lifetime as `life` to prevent calls after that object is gone. The function object can return an `Ex_` code such as `Ex_Remove`. The gate treats a call with no return value as `Ex_Continue`. A function object that returns `bool` fails to compile because `true` would mean `Ex_Remove`. Report the result in a field of the argument, such as [`ExHostKey::consumed`](ExHost.md#input-gates). Passing a null function pointer leaves the current callback in place. A running lambda that links another callback stays alive until it returns. The gate allocates storage for a lambda on the heap once when it links the lambda and destroys the lambda when it unlinks it. Blocking, `linked()`, and `unlink()` work as in [ExGate](#exgate). The [input gates of ExHost](ExHost.md#input-gates) use this class. When a member function takes a pointer to a base class of `S`, the gate also stores a lambda to convert the pointer.

**Returns**

`link()` returns an `ExLink` as [`link`](#link) does. `invoke()` returns as [`invoke`](#invoke) does.

**Classification**

Lifetime management. Use in the owner's event loop.

**See also**

[`ExGate::link`](#link) · [`ExGate::block`](#block) · [`ExHost`](ExHost.md#input-gates)

## Examples

The sensor reports changes to one gauge. When the gauge receives a negative value, it returns `Ex_Remove` to disconnect itself. If you reconnect the gauge and then destroy it, the gate has no listener left.

```cpp
#include <extk2.h>
#include <cstdio>

// A sender with one listener.
struct Sensor {
    ExGate changed;
    int value = 0;

    void set(int next) {
        value = next;
        if (!changed.invoke(this, &value)) {
            return; // the listener destroyed this sensor
        }
    }
};

struct Gauge {
    ExLife life;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onChanged(Sensor*, int* value) {
        std::printf("value %d\n", *value);
        return (*value < 0) ? Ex_Remove : Ex_Continue;
    }
};

int main() {
    Sensor sensor;
    {
        Gauge gauge;
        const ExLink link = sensor.changed.link(&gauge, &Gauge::onChanged);
        sensor.set(1);
        sensor.set(-1); // Ex_Remove unlinks the gauge
        std::printf("linked %d\n", link.linked() ? 1 : 0);
        (void)sensor.changed.link(&gauge, &Gauge::onChanged);
    } // destroying the gauge unlinks it
    sensor.set(2);
    std::printf("gate %d\n", sensor.changed.linked() ? 1 : 0);
    return 0;
}
```

The program prints `value 1`, `value -1`, `linked 0`, and `gate 0`.

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [Back to top](#exgate-class) · [API index](README.md)
