# ExWeakLife 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExWeakLife.md)

수신자의 수명을 연장하지 않고도 토큰이 만료됐는지 확인할 수 있습니다.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExWeakLife`](#exweaklife) · [`expired`](#expired)

## ExWeakLife

만료된 토큰을 만들거나 `ExLife` 객체에서 현재 수명을 가리키는 토큰을 가져옵니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWeakLife() noexcept;
ExWeakLife(const ExLife& life);
```

**Arguments**

- `life` — 토큰을 발급하는 `ExLife` 객체입니다.

**Library**

`libec2` / `libex2`

**Description**

기본 생성자는 만료된 토큰을 만듭니다. 두 번째 생성자는 [`life.weak()`](ExLife.md#weak)와 같으며 암시적 변환을 허용하므로, [`ExGateOf::link`](ExGate.md#exgateof)처럼 토큰을 받는 곳에 `ExLife`를 바로 넘길 수 있습니다. `weak()`처럼 수명의 상태를 할당할 수 있으므로 소유자의 스레드에서 변환합니다.

**Returns**

반환값이 없습니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExWeakLife::expired`](#expired)

## expired

수명 토큰이 만료되었는지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool expired() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

기본 생성한 토큰과 소유자가 `invalidate()`를 호출했거나 소멸한 토큰은 만료된 상태입니다. 토큰을 복사하거나 조회해도 소유자의 수명은 늘어나지 않습니다. 호출 직후에도 소유자가 사라질 수 있으므로 작업 스레드에서는 수신자에 직접 접근하지 않고 토큰을 `ExPostMessage()`에 전달합니다.

**Returns**

만료되었으면 `true`, 수명이 유지되고 있으면 `false`입니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`ExPostMessage`](Global.md#expostmessage) · [예제](#examples)

## Examples

![GUI 스레드에서 expired()를 검사합니다. 토큰이 유효할 때만 위젯에 damage()를 호출합니다.](img/ExWeakLife.svg)

나중에 다시 그릴 위젯과 수명 토큰을 같은 시점에 저장합니다. GUI 스레드에서 `run()`을 실행하기 전에 위젯을 파괴해도 만료된 토큰을 확인하고 요청을 건너뜁니다.

```cpp
#include <extk2.h>

// 생성과 실행은 모두 GUI 스레드에서 합니다.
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

윈도우를 연 뒤 GUI 스레드에서 `auto send = makeResultPoster(window)`로 전송 함수를 만듭니다. 이 함수를 작업 스레드에 복사하고 `send(42)`를 호출합니다. 윈도우가 `WM_COMMAND`를 받으면 `wParam`은 명령 번호 `1002`, `lParam`은 결과 `42`입니다.

게시 실패 시 `send()`는 `false`를 반환합니다. 게시가 끝나도 윈도우가 파괴되면 큐에서 그 메시지를 건너뜁니다. GUI 루프가 종료되기 전에 작업 스레드의 게시를 마칩니다.

```cpp
#include <extk2.h>

auto makeResultPoster(ExWindow& window) {
    return [handle = window.getHwnd(), life = window.lifetime()](int32 result) {
        if (handle == None) return false;
        return ExPostMessage(ExMsg(handle, WM_COMMAND, 1002U, result), life);
    };
}
```

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [페이지 처음](#exweaklife-클래스) · [API 색인](README.md)
