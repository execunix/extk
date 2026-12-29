# ExMsgFifo API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExMsgFifo.md)

메시지를 순서대로 저장합니다. 수신자의 수명 토큰이 만료된 메시지는 건너뜁니다. 설정에 따라 연속된 포인터 이동 메시지를 하나로 합칠 수 있습니다.

[libex2/extk/exmessage.h](../../../../libex2/extk/exmessage.h) · [libex2/extk/exmessage.cpp](../../../../libex2/extk/exmessage.cpp)

[`post`](#post) · [`seekMessage`](#seekmessage) · [`getMessage`](#getmessage) · [`filter`](#filter)

[ExWatch::post()](ExWatch.md#post)는 지정한 워치에 콜백과 데이터의 주소를 보냅니다. GUI 스레드에 [ExMsg](ExMsg.md#exmsg) 값을 보내고 `exWatchDisp`를 깨울 때는 [ExPostMessage()](Global.md#expostmessage)를 사용합니다.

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

내부 잠금으로 보호하는 256칸짜리 큐입니다. 마지막 메시지와 새 메시지가 모두 병합을 허용한 `WM_MOUSEMOVE`이고, 양쪽 모두 수명 토큰과 `data`, `collector`가 없으며 `hwnd`, `emitter`, `wParam`, `flag`가 같을 때만 마지막 값을 새 메시지로 교체합니다. 토큰을 지정하면 만료된 메시지를 조회와 인출에서 건너뜁니다. 이 함수는 이벤트 루프를 깨우지 않습니다.

`size()`, `empty()`, `spare()`, `is_full()`은 만료된 메시지를 제외하고 계산합니다. 실제 저장 공간이 가득 차면 새 메시지를 거절하기 전에 만료된 항목을 정리합니다. `clear()`는 모든 메시지와 수명 토큰을 버립니다. 각 연산은 내부에서 잠급니다. 여러 연산을 한 번에 보호하려면 `enter()`와 `leave()`를 짝지어 사용합니다.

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

그리기나 입력 재생처럼 모든 좌표가 필요한 경우에는 `queue.post(move)`를 사용합니다. 큐에 더 넣을 수 없으면 `post()`가 `false`를 반환합니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exmsgfifo-api) · [API 색인](README.md)
