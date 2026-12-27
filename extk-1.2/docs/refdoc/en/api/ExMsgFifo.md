# ExMsgFifo API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExMsgFifo.md)

Queue messages in order, track receiver lifetimes, and coalesce pointer movements.

[libex2/exmessage.h](../../../../libex2/exmessage.h) · [libex2/exmessage.cpp](../../../../libex2/exmessage.cpp)

[`post`](#post) · [`seekMessage`](#seekmessage) · [`getMessage`](#getmessage) · [`filter`](#filter)

## post

Copy a message into the specified queue or update the last pointer movement.

**Synopsis**

```cpp
#include <ex2.h>

bool post(const ExMsg& em, bool mergeMoves = false, const ExWeakLife* context = nullptr);
```

**Arguments**

- `em` — Complete message to copy into the queue. The caller must keep referenced data alive until processing finishes because the queue copies only the pointers.
- `mergeMoves` — Set to `true` to coalesce consecutive `WM_MOUSEMOVE` messages that meet the merge criteria. The default is `false`.
- `context` — Address of an optional lifetime token. The queue copies the token value. Pass `nullptr` to skip lifetime checks.

**Library**

`libex2`

**Description**

An internal lock protects the 256-slot queue. The new message replaces the last one only if both are `WM_MOUSEMOVE` messages that allow merging, neither has a lifetime token, `data`, or `collector`, and their `hwnd`, `emitter`, `wParam`, and `flag` fields match. With a token, both lookup and retrieval skip expired messages. This function does not wake the event loop.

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
#include <ex2.h>

ExMsg* seekMessage(const size_t seek = 0UL);
```

**Arguments**

- `seek` — Index among messages whose receivers are still alive. Index `0` selects the first message that `getMessage()` would retrieve now.

**Library**

`libex2`

**Description**

Expired entries still occupy slots, so fewer messages may be visible than the queue contains. Entries marked `WM_NULL` by `filter()` count toward the index. The internal lock is released on return, allowing other threads to modify the queue. Copy any value you need while holding the queue lock.

**Returns**

A non-owning pointer to the message in the queue, or `nullptr` if there is no valid message at index `seek`.

**Classification**

Message queue. The internal lock is held only during queue access.

**See also**

[`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [Examples](#examples)

## getMessage

Discard expired entries at the front of the queue and retrieve the next message.

**Synopsis**

```cpp
#include <ex2.h>

ExMsg* getMessage(ExMsg* const em = nullptr);
```

**Arguments**

- `em` — Caller-owned buffer for a copy of the retrieved message. Pass `nullptr` to skip the copy. If no message is available, the buffer remains unchanged.

**Library**

`libex2`

**Description**

While holding the queue lock, the function skips entries with expired receiver tokens and removes the first valid entry. It may return a `WM_NULL` message marked by a filter. The returned pointer refers to a freed slot that another producer can immediately overwrite. Process the copy in `em`.

**Returns**

The address of the slot that held the retrieved message, or `nullptr` if no valid messages remain.

**Classification**

Message queue. The internal lock is held only during queue access.

**See also**

[`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [Examples](#examples)

## filter

Invalidate pending messages in a specified range of message numbers.

**Synopsis**

```cpp
#include <ex2.h>

uint32 filter(const int32 msg_min, const int32 msg_max);

uint32 filter(int32 msg_min, int32 msg_max, HWND hwnd);
```

**Arguments**

- `msg_min` — Lowest message number to invalidate, inclusive.
- `msg_max` — Highest message number to invalidate, inclusive.
- `hwnd` — Target window handle. Omit this argument to select all windows. Passing `None` explicitly has no effect.

**Library**

`libex2`

**Description**

Call on the GUI thread with `exWatchDisp` locked. If the handle specifies the main window, the filter also includes messages whose `hwnd` is `None`. The internal queue changes only the message number to `WM_NULL`. Each entry occupies its slot until retrieval, and GUI dispatch skips `WM_NULL`.

On Windows, the filter releases the internal queue lock and keeps `exWatchDisp` locked while calling `PeekMessageW()` to remove matching native messages. The window procedure may run on the same GUI thread during the call. If the filter receives `WM_QUIT` outside the specified range, it reposts the quit request and stops filtering.

**Returns**

The number of matching messages in the internal queue. On Windows, the total also includes messages removed from the operating system queue.

**Classification**

Message queue. The internal lock is held only during queue access.

**See also**

[`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [Examples](#examples)

## Examples

![The first two moves merge at (30, 40). The move after the button release stays separate.](img/ExMsgFifo.svg)

Post two pointer moves, a button release, and one more move to a local queue. Enable merging only for moves and read each message into the caller's own `copy`.

```cpp
#include <ex2.h>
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
    while (queue.getMessage(&copy)) {
        std::printf("%s (%d, %d)\n",
                    copy.message == WM_MOUSEMOVE ? "move" : "up",
                    copy.pt.x, copy.pt.y);
    }
}
```

The output, in order, is `move (30, 40)`, `up (30, 40)`, and `move (50, 60)`. The first two moves collapse into the latest position. The move after the release stays separate.

Use `queue.post(move)` when drawing or replaying input requires every sample. `post()` returns `false` if the queue cannot accept another message.

[Build and run this example](README.md#run-standalone-examples) · [connection.cpp](../../../../libextk/tests/connection.cpp) · [test.cpp](../../../../libextk/tests/test.cpp) · [Back to top](#exmsgfifo-api) · [API index](README.md)
