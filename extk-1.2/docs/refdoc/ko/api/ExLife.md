# ExLife 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExLife.md)

수신자의 수명 토큰을 발급합니다. `invalidate()`를 호출하면 발급한 토큰이 한꺼번에 만료됩니다.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExLife`](#exlife) · [`weak`](#weak) · [`invalidate`](#invalidate)

## ExLife

`ExLife` 객체를 만들어 수명 토큰을 관리합니다. 이 토큰으로 콜백이나 타이머를 일반 객체의 수명에 연결할 수 있습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExLife() noexcept = default;
```

**Library**

`libec2` / `libex2`

**Description**

수신 객체의 멤버로 두고 처음 `weak()`를 호출할 때 수명 상태를 생성합니다. 복사하거나 이동할 수 없습니다. 소멸할 때 연결 해제가 일어나므로 수신자를 관리하는 이벤트 루프에서 소멸시킵니다. 소멸 과정에서 콜백이 먼저 끊겨야 한다면 소멸자 시작 시 `invalidate()`를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExLife::invalidate`](ExLife.md#invalidate) · [예제](#examples)

## weak

현재 수명을 관찰하는 토큰을 발급합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWeakLife weak() const;
```

**Library**

`libec2` / `libex2`

**Description**

처음 호출할 때 수명 상태를 할당합니다. 같은 소유자에서 받은 토큰은 다음 `invalidate()` 또는 소멸 시 함께 만료됩니다. 무효화한 뒤 다시 호출하면 새 수명이 시작되며 이전 토큰은 계속 만료된 상태입니다. 소유자의 이벤트 루프에서 발급해 필요한 곳에 값으로 전달합니다.

**Returns**

소유자나 수신 객체를 소유하지 않는 `ExWeakLife` 값입니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExWeakLife::expired`](ExWeakLife.md#expired) · [`ExLife::invalidate`](ExLife.md#invalidate) · [`ExWidget::link`](ExWidget.md#link) · [`ExTimer::initBound`](ExTimer.md#initbound) · [예제](#examples)

## invalidate

현재 발급된 토큰을 모두 만료시킵니다.

**Synopsis**

```cpp
#include <extk2.h>

void invalidate() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

소유자의 이벤트 루프에서 호출합니다. 이 수명에 등록한 리스너의 연결을 끊고 연결된 타이머의 예약과 반복을 취소합니다. 이미 실행 중인 콜백은 끝까지 실행합니다. 큐에 남은 메시지는 토큰을 검사할 때 건너뜁니다. 새 토큰을 발급하기 전에 다시 호출해도 추가로 바뀌는 상태는 없습니다.

이 규칙은 수명 토큰을 함께 보낸 [GUI 메시지](Global.md#expostmessage)에 적용됩니다. [ExWatch::post()](ExWatch.md#post)는 콜백과 데이터의 주소만 보관하므로 `invalidate()`로 취소할 수 없습니다. 실행이 끝나거나 워치를 정리할 때까지 두 주소를 유효하게 유지합니다.

**Returns**

반환값이 없습니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExTimer::fini`](ExTimer.md#fini) · [`ExMsgFifo::getMessage`](ExMsgFifo.md#getmessage) · [예제](#examples)

## Examples

![first와 second가 같은 토큰을 사용합니다. invalidate() 후에는 어느 쪽도 onLayout()을 호출하지 않습니다.](img/ExLife.svg)

두 위젯의 배치 변화를 같은 수명 토큰으로 관찰합니다. `watchPair()`는 등록을 새로 시작하고 두 번째 연결이 실패하면 첫 번째 연결까지 해제합니다.

```cpp
#include <extk2.h>

struct LayoutObserver {
    ExLife session;
    bool changed = false;

    uint32 onLayout(ExWidget*, ExCbInfo*) {
        changed = true;
        return Ex_Continue;
    }

    // 같은 토큰으로 여러 위젯을 관찰합니다.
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

등록 후 두 위젯 중 하나에서 `layout()`을 호출하면 `changed`가 `true`로 바뀝니다. `stopAll()` 후에는 두 위젯을 다시 배치해도 `false`로 남습니다. 다시 관찰하려면 `watchPair()`로 두 리스너를 새로 등록합니다.

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [페이지 처음](#exlife-클래스) · [API 색인](README.md)
