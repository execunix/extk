# ExMsgFifo 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExMsgFifo.md)

메시지를 순서대로 저장합니다. 수신자의 수명 토큰이 만료된 메시지는 건너뜁니다. 설정에 따라 연속된 포인터 이동 메시지를 하나로 합칠 수 있습니다.

[libex2/extk/exmessage.h](../../../../libex2/extk/exmessage.h) · [libex2/extk/exmessage.cpp](../../../../libex2/extk/exmessage.cpp)

[`capacity`](#capacity) · [`enter`](#enter) · [`post`](#post) · [`seekMessage`](#seekmessage) · [`getMessage`](#getmessage) · [`filter`](#filter) · [`clear`](#clear)

[ExWatch::post()](ExWatch.md#post)는 지정한 워치에 콜백과 데이터의 주소를 보냅니다. GUI 스레드에 [ExMsg](ExMsg.md#exmsg) 값을 보내고 `exWatchDisp`를 깨울 때는 [ExPostMessage()](Global.md#expostmessage)를 사용합니다.

## capacity

**Synopsis**

```cpp
#include <extk2.h>

size_t capacity() const;
size_t size() const;
size_t spare() const;
bool empty() const;
bool is_full() const;
```

**Library**

`libex2`

**Description**

수신자의 [수명 토큰](ExWeakLife.md#expired)이 만료된 메시지는 개수에서 빠집니다. 조회만으로 내부 칸을 비우지는 않습니다. `post()`는 실제 칸이 모두 찼을 때 만료 항목을 정리한 뒤 남은 공간을 사용합니다. `getMessage()`는 앞쪽의 만료 항목을 건너뛰면서 제거합니다.

호출 사이에 다른 스레드가 게시하거나 수신자가 사라질 수 있습니다. 남은 칸 수를 미리 확인했더라도 게시 결과는 [`post()`](#post)의 반환값으로 판단합니다.

**Returns**

`capacity()`는 고정 용량 `256`, `size()`는 유효한 메시지 수, `spare()`는 `capacity() - size()`입니다. `empty()`는 유효한 메시지가 없으면, `is_full()`은 256칸 모두 유효하면 `true`입니다.

**Classification**

메시지 큐. 큐 객체가 살아 있는 동안 여러 스레드에서 사용할 수 있습니다.

**See also**

[`post`](#post) · [`getMessage`](#getmessage) · [`clear`](#clear) · [예제](#examples)

## enter

**Synopsis**

```cpp
#include <extk2.h>

bool enter() const;
bool leave() const;
```

**Library**

`libex2`

**Description**

`post()`, `getMessage()`, `seekMessage()` 등은 각각 큐에 잠금을 겁니다. 조회한 위치를 다른 스레드가 바꾸기 전에 다음 연산을 해야 할 때만 큐의 [재귀 뮤텍스](ExMutex.md#lock)를 직접 잠급니다. 성공한 `enter()`마다 같은 스레드에서 `leave()`를 한 번씩 호출합니다.

잠금은 수신자의 수명을 연장하지 않습니다. 다른 스레드의 작업 완료를 기다리거나 `filter()`로 운영체제 메시지를 처리하기 전에 잠금을 풀어주세요.

**Returns**

잠금 획득이나 해제에 성공하면 `true`, 실패하면 `false`입니다. 소유하지 않은 잠금을 풀려고 하면 진단 검사가 실행됩니다.

**Classification**

메시지 큐. 큐 객체가 살아 있는 동안 여러 스레드에서 사용할 수 있습니다.

**See also**

[`capacity`](#capacity) · [`seekMessage`](#seekmessage) · [`getMessage`](#getmessage) · [예제](#examples)

## post

지정한 메시지 큐에 메시지 값을 복사하거나 마지막 이동 메시지를 갱신합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool post(const ExMsg& em, bool mergeMoves = false);
bool post(const ExMsg& em, const ExWeakLife& receiver);
```

**Arguments**

- `em` — 복사해서 게시할 완성된 메시지입니다. 포인터가 가리키는 데이터는 복사하지 않으므로 사용이 끝날 때까지 호출자가 수명을 유지합니다.
- `mergeMoves` — `true`이면 조건이 맞는 연속된 `WM_MOUSEMOVE`를 병합합니다. 기본값은 `false`입니다.
- `receiver` — 수신자의 수명 토큰입니다. 큐는 토큰을 복사하고 이 메시지의 이동 병합을 비활성화합니다.

**Library**

`libex2`

**Description**

지역 큐의 `post()`는 메시지를 저장하고 이벤트 루프를 깨우지 않습니다. GUI로 보낼 때는 [`ExPostMessage()`](Global.md#expostmessage)를 사용합니다. 수신자 토큰을 지정한 메시지는 이동 병합에서 제외하며 토큰이 만료되면 [`size()`](#capacity), 조회와 인출에서 건너뜁니다.

새 메시지와 큐 끝의 메시지가 모두 병합을 허용한 `WM_MOUSEMOVE`이고 수명 토큰, `data`, `collector`가 없을 때 `hwnd`, `emitter`, `wParam`, `flag`를 비교합니다. 네 값이 모두 같으면 큐가 가득 차도 마지막 메시지 전체를 새 값으로 교체합니다. 중간의 누름이나 뗌을 `filter()`로 제거해 이동 메시지가 다시 큐 끝에 남더라도 다음 이동과 합치지 않습니다.

**Returns**

추가 또는 병합에 성공하면 `true`입니다. 토큰이 이미 만료되었거나 병합할 수 없고 빈칸도 없으면 `false`입니다.

**Classification**

메시지 큐. 내부 잠금은 큐 접근 동안만 유지됩니다.

**See also**

[`ExPostMessage`](Global.md#expostmessage) · [`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [예제](#examples)

## seekMessage

큐에서 메시지를 꺼내지 않고 지정한 순서의 메시지를 조회합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool seekMessage(ExMsg& em, size_t index = 0) const;
```

**Arguments**

- `em` — 메시지를 복사할 호출자 소유의 객체입니다. 실패하면 값을 바꾸지 않습니다.
- `index` — 만료된 수신자의 메시지를 제외한 순번입니다. `0`은 `getMessage()`가 현재 꺼낼 첫 메시지입니다.

**Library**

`libex2`

**Description**

큐를 잠근 상태에서 만료된 항목을 건너뛰고 `index` 위치의 메시지를 `em`에 복사합니다. 조회 후 다른 스레드가 큐를 바꿔도 이미 복사한 메시지 값은 유지됩니다. 포인터가 가리키는 객체의 수명은 연장되지 않습니다.

**Returns**

복사에 성공하면 `true`, 지정한 순번에 유효한 메시지가 없으면 `false`를 반환합니다.

**Classification**

메시지 큐. 내부 잠금은 큐 접근 동안만 유지됩니다.

**See also**

[`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [예제](#examples)

## getMessage

큐 앞에서 만료된 항목을 버리고 다음 메시지를 하나 꺼냅니다.

**Synopsis**

```cpp
#include <extk2.h>

bool getMessage(ExMsg& em);
```

**Arguments**

- `em` — 메시지를 복사할 호출자 소유의 객체입니다. 실패하면 값을 바꾸지 않습니다.

**Library**

`libex2`

**Description**

큐를 잠근 상태에서 앞쪽의 만료된 메시지를 버리고 첫 유효 메시지를 `em`에 복사한 뒤 제거합니다. 직접 게시한 `WM_NULL`은 일반 메시지와 같은 순서로 꺼냅니다.

**Returns**

메시지를 꺼내면 `true`, 유효한 메시지가 없으면 `false`입니다.

**Classification**

메시지 큐. 내부 잠금은 큐 접근 동안만 유지됩니다.

**See also**

[`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::filter`](ExMsgFifo.md#filter) · [`ExMsgFifo::post`](ExMsgFifo.md#post) · [예제](#examples)

## filter

지정한 번호 범위에 속하는 대기 메시지를 제거합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint32 filter(int32 msg_min, int32 msg_max);

uint32 filter(int32 msg_min, int32 msg_max, HWND hwnd);
```

**Arguments**

- `msg_min` — 무효화할 메시지 번호의 하한입니다. 이 값도 포함합니다.
- `msg_max` — 무효화할 메시지 번호의 상한입니다. 이 값도 포함합니다.
- `hwnd` — 대상 윈도우의 핸들입니다. 생략하면 모든 윈도우를 대상으로 합니다. 명시적으로 `None`을 넘기면 아무 작업도 하지 않습니다.

**Library**

`libex2`

**Description**

GUI 스레드에서 `exWatchDisp`를 잠근 상태로 호출합니다. 지정한 핸들이 메인 윈도우의 핸들과 일치하면 `hwnd`가 `None`인 메시지도 포함합니다. 조건에 맞는 메시지와 만료된 항목을 즉시 제거하고 나머지 메시지의 순서와 수명 토큰을 유지합니다.

Windows에서는 내부 큐의 잠금을 푼 뒤 `exWatchDisp`의 잠금을 유지한 채 `PeekMessageW()`로 운영체제 큐에서 대상 메시지를 제거합니다. 이때 같은 GUI 스레드에서 윈도우 프로시저가 실행될 수 있습니다. 지정한 범위 밖의 `WM_QUIT`를 받으면 다시 게시하고 필터링을 마칩니다.

**Returns**

조건에 맞아 제거된 유효 메시지 수입니다. 만료된 항목은 제외합니다. Windows에서는 운영체제 큐에서 제거한 메시지도 더합니다.

**Classification**

메시지 큐. 내부 잠금은 큐 접근 동안만 유지됩니다.

**See also**

[`ExMsgFifo::seekMessage`](ExMsgFifo.md#seekmessage) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [예제](#examples)

## clear

**Synopsis**

```cpp
#include <extk2.h>

void clear();
```

**Library**

`libex2`

**Description**

큐에 남은 메시지와 수명 토큰을 모두 버리고 깨우기 알림을 다시 보낼 수 있는 상태로 되돌립니다. 메시지가 가리킨 객체는 호출자가 관리합니다. Windows의 운영체제 메시지 큐에는 영향을 주지 않습니다. 특정 번호나 윈도우의 메시지만 제거하려면 [`filter()`](#filter)를 사용합니다.

**Returns**

반환값이 없습니다.

**Classification**

메시지 큐. 큐 객체가 살아 있는 동안 여러 스레드에서 사용할 수 있습니다.

**See also**

[`capacity`](#capacity) · [`filter`](#filter) · [`ExPostMessage`](Global.md#expostmessage) · [예제](#examples)

## Examples

![앞의 두 이동은 좌표 (30, 40)으로 합쳐집니다. 버튼을 놓은 뒤의 이동은 별도 메시지로 남습니다.](img/ExMsgFifo.svg)

지역 큐에 포인터 이동 두 건, 버튼 뗌 한 건, 이동 한 건을 차례로 넣습니다. 이동 메시지에만 병합을 허용하고 수신할 때는 호출자가 소유한 `copy`에 메시지를 복사합니다.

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

출력 순서는 `move (30, 40)`, `up (30, 40)`, `move (50, 60)`입니다. 처음 두 이동은 최신 좌표 하나로 합쳐집니다. 버튼을 뗀 뒤의 이동은 별도 메시지로 남습니다.

그리기나 입력 재생에 모든 좌표가 필요하면 `queue.post(move)`를 사용합니다. 큐에 더 넣을 수 없으면 `post()`가 `false`를 반환합니다.

다음 예제는 첫 메시지를 보낸 뒤 수신자 토큰을 무효화합니다. 두 번째 메시지에는 토큰을 지정하지 않습니다.

```cpp
#include <extk2.h>

int main() {
    ExMsgFifo queue;
    ExLife receiver;
    const auto token = receiver.weak();
    if (!queue.post(ExMsg(None, WM_APP, 10U), token)) return 1;
    if (!queue.post(ExMsg(None, WM_APP, 20U))) return 2;
    receiver.invalidate();
    if (queue.size() != 1 || queue.spare() != 255) return 3;
    if (queue.post(ExMsg(None, WM_APP, 30U), token)) return 4;
    ExMsg copy;
    return queue.getMessage(copy) && copy.wParam == 20U && queue.empty() ? 0 : 5;
}
```

유효한 메시지는 한 건이고 남은 용량은 255칸입니다. 만료된 토큰으로 다시 게시하면 실패합니다. `getMessage()`가 첫 항목을 건너뛰고 `20`을 꺼내면 종료 코드는 `0`입니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exmsgfifo-클래스) · [API 색인](README.md)
