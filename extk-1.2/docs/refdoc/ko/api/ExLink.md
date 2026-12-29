# ExLink 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExLink.md)

리스너 하나가 아직 연결되어 있는지 확인하거나 그 연결을 해제합니다.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExLink`](#exlink) · [`linked`](#linked) · [`unlink`](#unlink)

## ExLink

어떤 리스너에도 연결되지 않은 빈 핸들을 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

ExLink() noexcept = default;
```

**Library**

`libec2` / `libex2`

**Description**

나중에 `link()`의 반환값을 대입해 사용할 수 있습니다. 핸들은 복사할 수 있으며 모든 복사본이 같은 등록을 가리킵니다. 핸들을 지우거나 다른 값으로 덮어써도 기존 리스너는 유지됩니다. 등록 자체를 해제하려면 `unlink()`를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExButton::linkGroup`](ExButton.md#linkgroup) · [`ExLink::linked`](ExLink.md#linked) · [`ExLink::unlink`](ExLink.md#unlink) · [예제](#examples)

## linked

이 핸들이 가리키는 리스너가 연결된 상태인지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool linked() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

소유자의 이벤트 루프에서 조회합니다. 등록이 해제되거나 수신자의 수명 토큰이 만료되면 모든 복사본의 조회 결과가 `false`가 됩니다. [리스너 목록](ExCallback.md#exlistenerlist)을 순회하다 등록한 리스너는 연결 직후에도 가장 바깥쪽 호출이 끝나야 실행됩니다. [게이트](ExGate.md#invoke)의 연결을 바꾸면 중첩 호출부터 새 대상을 사용합니다.

**Returns**

등록이 유지되고 수신자의 토큰도 유효하면 `true`입니다. 빈 핸들이거나 연결이 끝났으면 `false`입니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExLink::unlink`](ExLink.md#unlink) · [예제](#examples)

## unlink

이 핸들에 대응하는 리스너 한 건을 해제합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool unlink() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

소유자의 이벤트 루프에서 어느 복사본으로든 호출할 수 있습니다. 실행 중인 콜백 안에서 호출해도 됩니다. 해제한 리스너는 현재 순회에서 아직 차례가 오지 않았다면 건너뛰며 중첩 호출에서도 실행되지 않습니다. 이미 시작한 콜백은 끝까지 실행됩니다. 같은 목록을 순회 중이면 항목 삭제는 가장 바깥쪽 호출이 끝날 때까지 미룹니다.

**Returns**

이번 호출에서 연결을 해제했으면 `true`입니다. 빈 핸들이거나 이미 해제됐으면 `false`입니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExWidget::link`](ExWidget.md#link) · [`ExLink::linked`](ExLink.md#linked) · [`ExWidget::removeListener`](ExWidget.md#removelistener) · [예제](#examples)

## Examples

![두 번째 위젯으로 연결을 바꾼 뒤에는 첫 번째 위젯을 활성화해도 카운터 값이 늘지 않습니다.](img/ExLink.svg)

이 카운터는 `ExWidget` 하나의 활성화 횟수를 셉니다. `observe()`는 새 위젯에 연결하기 전에 이전 연결을 해제하므로 같은 위젯을 두 번 지정해도 중복 집계하지 않습니다.

```cpp
#include <extk2.h>

struct ClickCounter {
    uint32 clicks = 0;
    ExLife life;
    ExLink link;

    uint32 onClick(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate) {
            ++clicks;
        }
        return Ex_Continue;
    }

    // GUI 스레드에서 관찰할 위젯을 교체합니다.
    bool observe(ExWidget& source) {
        link.unlink();
        link = source.link(life.weak(), this, &ClickCounter::onClick, Ex_CbActivate);
        return link.linked();
    }

    bool stop() { return link.unlink(); }
};
```

초기화한 위젯 두 개로 확인하면 됩니다. `observe(first)`로 연결한 뒤 `first.invokeListener(Ex_CbActivate)`를 호출하면 `clicks`는 `1`이 됩니다. `observe(second)`로 연결을 바꾸고 두 위젯에서 한 번씩 더 호출하면 두 번째 위젯만 집계되어 `clicks`는 `2`가 됩니다. `stop()`을 두 번 연속 호출하면 차례로 `true`와 `false`를 반환합니다.

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [페이지 처음](#exlink-클래스) · [API 색인](README.md)
