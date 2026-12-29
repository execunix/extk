# ExMsgFifo API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExMsgFifo.md)

Queue messages in order and skip those whose receiver tokens have expired. Optionally merge consecutive pointer movement messages.

[libex2/extk/exmessage.h](../../../../libex2/extk/exmessage.h) · [libex2/extk/exmessage.cpp](../../../../libex2/extk/exmessage.cpp)

[`post`](#post) · [`seekMessage`](#seekmessage) · [`getMessage`](#getmessage) · [`filter`](#filter)

[ExWatch::post()](ExWatch.md#post) sends the addresses of a callback and its data to a specific watch. Use [ExPostMessage()](Global.md#expostmessage) to send an [ExMsg](ExMsg.md#exmsg) by value to the GUI thread and wake `exWatchDisp`.

## post

Copy a message into the specified queue or update the last pointer movement.

**Synopsis**

```cpp
#include <extk2.h>

bool post(const ExMsg& em, bool mergeMoves = false);
bool post(const ExMsg& em, const ExWeakLife& receiver);
```

**Arguments**

- `em` — Complete message to copy into the queue. The caller must keep referenced data alive until processing finishes because the queue copies only the pointers.
- `mergeMoves` — Set to `true` to coalesce consecutive `WM_MOUSEMOVE` messages that meet the merge criteria. The default is `false`.
- `receiver` — Receiver lifetime token. The queue copies the token and disables move merging for this message.

**Library**

`libex2`

**Description**

An internal lock protects the 256-slot queue. The new message replaces the last one only if both are `WM_MOUSEMOVE` messages that allow merging, neither has a lifetime token, `data`, or `collector`, and their `hwnd`, `emitter`, `wParam`, and `flag` fields match. With a token, both lookup and retrieval skip expired messages. This function does not wake the event loop.

`size()`, `empty()`, `spare()`, and `is_full()` exclude expired messages. When all physical slots are occupied, the queue reclaims expired entries before rejecting a new message. `clear()` discards all messages and lifetime tokens. Each operation locks internally. Pair `enter()` with `leave()` to protect a sequence of operations.

**Returns**

Returns `true` if the message was queued or merged. Returns `false` if the token has already expired or the queue is full and merging is impossible.

**Classification**

Message queue. The internal lock is held only during queue access.

**See also**

[`ExPostMessage`](Global.md#expostmessage) · [`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [Examples](#examples)

## seekMessage

Look up a message by position without removing it from the queue.

**Synopsis**

```cpp
#include <extk2.h>

bool seekMessage(ExMsg& em, size_t index = 0) const;
```

**Arguments**

- `em` — Caller-owned destination. A failed operation leaves it unchanged.
- `index` — Index among messages whose receivers are still alive. Index `0` selects the first message that `getMessage()` would retrieve now.

**Library**

`libex2`

**Description**

The queue skips expired entries and copies the message at `index` into `em` under the lock. Later queue changes do not affect the copy. The copy does not extend the lifetime of objects referenced by pointers.

**Returns**

Returns `true` if the copy succeeds or `false` if the specified index has no live message.

**Classification**

Message queue. The internal lock is held only during queue access.

**See also**

[`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [Examples](#examples)

## getMessage

Discard expired entries at the front of the queue and retrieve the next message.

**Synopsis**

```cpp
#include <extk2.h>

bool getMessage(ExMsg& em);
```

**Arguments**

- `em` — Caller-owned destination. A failed operation leaves it unchanged.

**Library**

`libex2`

**Description**

Under the lock, the queue discards expired messages at the head and copies and removes the first live message. Explicitly posted `WM_NULL` messages retain their position in the queue.

**Returns**

Returns `true` if a message was retrieved or `false` if no live message remains.

**Classification**

Message queue. The internal lock is held only during queue access.

**See also**

[`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [Examples](#examples)

## filter

Remove queued messages in the specified range.

**Synopsis**

```cpp
#include <extk2.h>

uint32 filter(int32 msg_min, int32 msg_max);

uint32 filter(int32 msg_min, int32 msg_max, HWND hwnd);
```

**Arguments**

- `msg_min` — Lowest message number to remove, inclusive.
- `msg_max` — Highest message number to remove, inclusive.
- `hwnd` — Target window handle. Omit this argument to select all windows. Passing `None` explicitly has no effect.

**Library**

`libex2`

**Description**

Call on the GUI thread with `exWatchDisp` locked. When the handle matches the main window handle, the filter also matches messages with `hwnd` set to `None`. The queue immediately removes matching messages and expired entries, preserving the order and lifetime tokens of the survivors.

On Windows, the filter releases the internal queue lock and keeps `exWatchDisp` locked while calling `PeekMessageW()` to remove matching native messages. The window procedure may run on the same GUI thread during the call. If the filter receives `WM_QUIT` outside the specified range, it reposts the quit request and stops filtering.

**Returns**

Returns the number of matching live messages removed. Expired entries do not count. On Windows, the total includes messages removed from the native queue.

**Classification**

Message queue. The internal lock is held only during queue access.

**See also**

[`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [Examples](#examples)

## Examples

![The first two moves merge at (30, 40). The move after the button release stays separate.](img/ExMsgFifo.svg)

Post two pointer moves, a button release, and one more move to a local queue. Enable merging only for moves and read each message into the caller's own `copy`.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    ExMsgFifo queue;
    ExMsg move(None, WM_MOUSEMOVE);
    move.pt.set(10, 20);
    if (!queue.post(move, true)) return 1;
    move.pt.set(30, 40);
    if (!queue.post(move, true)) return 1;

    ExMsg up(None, WM_LBUTTONUP);
    up.pt = move.pt;
    if (!queue.post(up)) return 1;
    move.pt.set(50, 60);
    if (!queue.post(move, true)) return 1;

    ExMsg copy;
    while (queue.getMessage(copy)) {
        std::printf("%s (%d, %d)\n",
                    copy.message == WM_MOUSEMOVE ? "move" : "up",
                    copy.pt.x, copy.pt.y);
    }
}
```

The output, in order, is `move (30, 40)`, `up (30, 40)`, and `move (50, 60)`. The first two moves collapse into the latest position. The move after the release stays separate.

Use `queue.post(move)` when drawing or replaying input requires every sample. `post()` returns `false` if the queue cannot accept another message.

[Build and run this example](README.md#run-standalone-examples) · [connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exmsgfifo-api) · [API index](README.md)
