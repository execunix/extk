# ExMsg struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExMsg.md)

Set the arguments and coordinates for a window message. Use `clear()` to reset the fields before reusing the message.

[libex2/extk/exmessage.h](../../../../libex2/extk/exmessage.h) · [libex2/extk/exmessage.cpp](../../../../libex2/extk/exmessage.cpp)

[`ExMsg`](#exmsg) · [`set`](#set) · [`clear`](#clear)

## ExMsg

Initialize a message or copy an existing one.

**Synopsis**

```cpp
#include <extk2.h>

HWND hwnd;
int32 message;
uint32 wParam;
int64 lParam, lResult;
uint32 time, flag;
ExPoint pt;
ExSize sz;
uint64 u64[2];
ExObject* emitter;
ExObject* collector;
void* data;

ExMsg() noexcept;

ExMsg(HWND hwnd, int32 message = 0, uint32 wParam = 0U, int64 lParam = 0LL) noexcept;

ExMsg(const ExMsg&) noexcept = default;
```

**Arguments**

- `hwnd` — Target window handle. For ordinary messages, `None` selects the main window handle at dispatch time.
- `message` — Message number, such as `WM_COMMAND`.
- `wParam` — Unsigned 32-bit argument.
- `lParam` — Signed 64-bit argument.

**Library**

`libex2`

**Description**

Default construction is equivalent to `ExMsg(None)`. The constructor that takes a target sets the remaining numeric fields, position, size, and `u64` array to zero and initializes pointers to `nullptr`. Copying a message does not extend the lifetime of the data its pointers reference.

| Field | Meaning |
| --- | --- |
| `hwnd`, `message` | Use `None` to route an ordinary message to the main window. Use a `WM_*` value for the message number. |
| `wParam`, `lParam` | Key messages carry a `VK_*` code in `wParam`. The default X11 handler puts `Ex_KeyModShift`, `Ex_KeyModCtrl`, and `Ex_KeyModAlt` in the key’s `lParam`, and `Ex_PtrModShift` and `Ex_PtrModCtrl` in the pointer’s `wParam`. |
| `pt`, `sz` | Window-relative pointer position and window size for `WM_SIZE`. |
| `lResult`, `time`, `flag` | Processing result, timestamp, and status bits. Test `Ex_PtrCancelled` for canceled input. |
| `u64[2]`, `emitter`, `collector`, `data` | `u64[0]` and `u64[1]` store two 64-bit values (16 bytes in total). The queue copies the pointers without taking ownership of the objects. |

The internal queue retains the entire `ExMsg` on Linux and Windows. Converting to a native Windows `MSG` with [ExPeekMessage](Global.md#expeekmessage) transfers only `hwnd`, `message`, `wParam`, `lParam`, `time`, and `pt`.

**Returns**

Constructors have no return value.

**Classification**

Message values. Finish constructing the message before passing it to another thread.

**See also**

[`ExMsg::set`](ExMsg.md#set) · [`ExMsg::clear`](ExMsg.md#clear) · [`ExPostMessage`](Global.md#expostmessage) · [Examples](#examples)

## set

Replace only the target, message number, and two arguments.

**Synopsis**

```cpp
#include <extk2.h>

ExMsg& set(HWND wnd, int32 msg, int32 wpa, int64 lpa) noexcept;
```

**Arguments**

- `wnd` — Target window handle.
- `msg` — Message number.
- `wpa` — Integer to assign to `wParam`.
- `lpa` — Integer to assign to `lParam`.

**Library**

`libex2`

**Description**

`set()` overwrites only `hwnd`, `message`, `wParam`, and `lParam`. It retains `lResult`, `time`, `flag`, position, size, `u64`, and the pointers. It accepts `wpa` as `int32` and stores it in the `uint32` field `wParam`.

A stale `Ex_PtrCancelled` flag can suppress activation on the next button release. When preparing a different input event, call [`clear()`](#clear) first, then set the coordinates and timestamp again.

**Returns**

A reference to this message.

**Classification**

Message values. Finish constructing the message before passing it to another thread.

**See also**

[`ExMsg::clear`](ExMsg.md#clear) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [Examples](#examples)

## clear

Reset all message fields to their defaults.

**Synopsis**

```cpp
#include <extk2.h>

void clear() noexcept;
```

**Library**

`libex2`

**Description**

Sets the target to `None` and zeros the numeric fields and user array. Sets pointers to `nullptr` without freeing the data they referenced.

**Returns**

No return value.

**Classification**

Message values. Finish constructing the message before passing it to another thread.

**See also**

[`ExMsg::ExMsg`](ExMsg.md#exmsg) · [`ExMsg::set`](ExMsg.md#set) · [Examples](#examples)

## Examples

![set() preserves the cancellation flag and point. Calling clear() first resets both.](img/ExMsg.svg)

Create a message that cancels a pointer gesture. On the GUI thread, call `postCancel(window, ExPoint(12, 8))` to post `WM_LBUTTONUP` to the window. With `Ex_PtrCancelled` set, the pressed widget receives `Ex_CbButRelease` and the dispatcher skips the final `Ex_CbActivate` event.

```cpp
#include <extk2.h>
#include <cstdio>

ExMsg cancelRelease(HWND hwnd, ExPoint logical) {
    ExMsg up(hwnd, WM_LBUTTONUP, 0, MAKELPARAM(logical.x, logical.y));
    up.pt = logical;
    up.flag |= Ex_PtrCancelled;
    return up;
}

bool postCancel(ExWindow& window, ExPoint logical) {
    const HWND hwnd = window.getHwnd();
    if (hwnd == None) return false;
    return ExPostMessage(cancelRelease(hwnd, logical), window.lifetime());
}

int main() {
    ExMsg msg = cancelRelease(None, ExPoint(12, 8));
    msg.set(None, WM_LBUTTONUP, 0, 0);
    std::printf("set: cancelled=%d x=%d\n",
                (msg.flag & Ex_PtrCancelled) != 0, msg.pt.x);

    msg.clear();
    msg.set(None, WM_LBUTTONUP, 0, 0);
    std::printf("clear + set: cancelled=%d x=%d\n",
                (msg.flag & Ex_PtrCancelled) != 0, msg.pt.x);
}
```

`main()` checks what survives message reuse without posting to a window. Calling `set()` alone prints `cancelled=1 x=12`. Calling `clear()` before `set()` gives `cancelled=0 x=0`. Supply fresh coordinates for the next input event.

While `exWatchDisp` is active, post a progress report by value using a job identifier and two counters.

```cpp
#include <extk2.h>

bool sendProgress(uint32 job, uint64 done, uint64 total) {
    ExMsg progress(None, WM_APP + 20, job);
    progress.u64[0] = done;
    progress.u64[1] = total;
    return ExPostMessage(progress);
}
```

[Build and run this example](README.md#run-standalone-examples) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exmsg-struct) · [API index](README.md)
