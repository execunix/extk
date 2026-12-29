# ExGate API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExGate.md)

송신자가 `invoke()`를 호출하면 게이트는 연결된 리스너에게 이벤트를 전달합니다. 게이트는 수신자의 수명에 연결된 콜백 하나를 보관합니다.

[libex2/excu/exlink.h](../../../../libex2/excu/exlink.h) · [libex2/excu/exlink.cpp](../../../../libex2/excu/exlink.cpp)

[`ExGate`](#exgate) · [`link`](#link) · [`linked`](#linked) · [`unlink`](#unlink) · [`block`](#block) · [`invoke`](#invoke) · [`ExGateOf`](#exgateof)

## ExGate

빈 게이트를 만듭니다.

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

게이트는 리스너 목록의 단일 리스너 버전입니다. 송신자가 멤버로 소유하고 `invoke()`로 호출합니다. 연결된 동안 주소가 바뀌면 안 되므로 복사하거나 이동할 수 없습니다. 게이트가 소멸하면 콜백의 연결이 해제되고, 실행 중인 `invoke()`는 게이트가 사라졌음을 알립니다. [ExIoHandle](ExIoHandle.md#link)은 수신자를, [ExStream](ExStream.md#linkframer)은 framer를 게이트에 보관합니다.

**Returns**

반환값이 없습니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExGate::link`](#link) · [`ExGate::invoke`](#invoke) · [`ExLink`](ExLink.md) · [예제](#examples)

## link

이전 콜백을 대신할 콜백을 연결합니다.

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

- `life` — 만료되면 연결을 끝낼 토큰입니다. 첫 번째 형식은 `receiver->lifetime()`을 사용합니다.
- `receiver` — 멤버 함수로 호출을 처리할 객체입니다.
- `method` — 송신자를 `B*`로, 인자를 `C*`로 받는 멤버 함수입니다.
- `callback` — 함수와 데이터로 만든 [ExCallback](ExCallback.md#excallback)처럼 연결할 콜백입니다.

**Library**

`libec2` / `libex2`

**Description**

게이트는 콜백 하나를 보관합니다. 새로 연결하면 이전 콜백을 대신하며, 이전 핸들의 `linked()`는 `false`를 반환합니다. 토큰이 만료되거나, 게이트나 핸들의 복사본에서 `unlink()`를 호출하거나, 콜백이 `Ex_Remove`를 반환하면 연결이 끝납니다.

일반 함수와 멤버 함수는 호출 정보만 보관합니다. [bind](ExCallback.md#bind)로 저장한 캡처는 원래 객체를 참조합니다. 연결이 유지되는 동안 `callback.reset()`은 실패하며 캡처 소유자가 먼저 소멸하면 연결이 해제됩니다.

**Returns**

새 연결의 `ExLink`를 반환합니다. `receiver`, `method`, `callback` 중 하나가 null이거나 토큰이 이미 만료됐으면 이전 연결을 유지하고 빈 핸들을 반환합니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExGate::unlink`](#unlink) · [`ExLink::unlink`](ExLink.md#unlink) · [`ExLife::weak`](ExLife.md#weak) · [예제](#examples)

## linked

게이트에 콜백이 있는지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool linked() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

[`link`](#link)에 적은 이유 중 하나로 연결이 끝나면 `false`가 됩니다.

**Returns**

콜백이 연결되어 있으면 `true`입니다. 게이트가 [막혀](#block) 있어도 마찬가지입니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExGate::link`](#link) · [`ExLink::linked`](ExLink.md#linked)

## unlink

콜백을 버립니다.

**Synopsis**

```cpp
#include <extk2.h>

void unlink() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

이후 `link()`가 반환한 핸들의 `linked()`는 `false`를 반환합니다. 빈 게이트에서 호출하면 아무것도 하지 않습니다. 실행 중인 콜백 안에서도 호출할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExGate::link`](#link) · [`ExLink::unlink`](ExLink.md#unlink)

## block

연결은 유지한 채 호출을 막습니다.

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

게이트가 차단된 동안 `invoke()`는 콜백을 실행하지 않고 `true`를 반환합니다. 이때 들어온 호출은 저장하지 않습니다. 차단해도 연결은 유지되므로 `linked()`는 계속 `true`를 반환합니다. 수신자의 수명이 끝나면 연결은 해제됩니다. 차단 상태는 게이트에 저장되므로 `unlink()`로 연결을 끊고 `link()`로 다시 연결해도 유지됩니다. 콜백이 자신의 게이트를 차단할 수도 있습니다. 게이트는 차단 여부만 기록하므로 중첩해서 사용할 때는 `block()`의 반환값을 저장하고, 이전에 차단되지 않았을 때만 `unblock()`을 호출해주세요.

**Returns**

`block()`은 게이트가 이미 막혀 있었으면 `true`를 반환합니다. `blocked()`는 현재 상태를 반환합니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExGate::invoke`](#invoke) · [`ExGate::linked`](#linked)

## invoke

콜백을 호출합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool invoke(const void* source, const void* argument);
```

**Arguments**

- `source` — 콜백의 첫 번째 인자로 전달할 송신자입니다.
- `argument` — 콜백의 두 번째 인자로 전달할 값입니다.

**Library**

`libec2` / `libex2`

**Description**

게이트가 비어 있거나 [막혀](#block) 있으면 아무것도 하지 않습니다. 콜백은 다른 콜백을 연결하거나, 연결을 해제하거나, 게이트를 소유한 송신자와 함께 게이트를 파괴해도 됩니다. 콜백이 다른 콜백을 연결하지 않고 `Ex_Remove`를 반환하면 게이트가 연결을 해제합니다. 중첩 호출도 가능합니다.

**Returns**

호출 중에 게이트가 파괴됐으면 `false`입니다. 이때는 송신자에 접근하지 말고 바로 반환해주세요. 그 밖에는 비어 있거나 막힌 게이트를 포함해 `true`를 반환합니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExIoHandle::link`](ExIoHandle.md#link) · [`ExCallback`](ExCallback.md#excallback) · [예제](#examples)

## ExGateOf

게이트 콜백의 타입을 검사하고 람다를 연결합니다.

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

- `S` — `invoke()`가 첫 번째로 전달하는 송신자 타입입니다.
- `C` — `invoke()`가 두 번째로 전달하는 인자 타입입니다.
- `life` — 만료되면 연결을 끝내는 토큰입니다. `ExLife`를 넘기면 그 토큰으로 변환합니다.
- `function` — `S*`와 `C*`로 호출할 람다나 일반 함수 같은 함수 객체입니다. 이동만 가능한 함수 객체도 받습니다.

**Library**

`libec2` / `libex2`

**Description**

멤버 함수는 `S*` 또는 `S`의 기반 클래스 포인터와 `C*`를 받아야 합니다. 각 포인터는 `const`를 허용합니다. 시그니처가 맞지 않으면 컴파일에 실패합니다. 게이트는 함수 객체를 `life`에 연결합니다. 캡처한 객체의 수명을 `life`로 지정하면 그 객체가 사라진 뒤에는 함수 객체를 호출하지 않습니다. 함수 객체는 `Ex_Remove` 같은 `Ex_` 코드를 반환할 수 있습니다. 반환값이 없으면 게이트는 `Ex_Continue`로 처리합니다. `true`를 `Ex_Remove`로 해석할 수 있으므로 `bool`을 반환하는 함수 객체는 컴파일할 수 없습니다. 결과는 [`ExHostKey::consumed`](ExHost.md#입력-게이트)처럼 인자의 필드에 기록합니다. 널 함수 포인터를 넘기면 기존 콜백이 유지됩니다. 실행 중인 람다가 다른 콜백을 연결해도 그 람다는 반환할 때까지 유지됩니다. 게이트는 람다를 연결할 때 힙에 저장 공간을 한 번 할당하고, 연결을 해제하면 람다를 소멸시킵니다. 호출 차단과 `linked()`, `unlink()`의 동작은 [ExGate](#exgate)와 같습니다. [ExHost의 입력 게이트](ExHost.md#입력-게이트)가 이 클래스를 사용합니다. 멤버 함수가 `S`의 기반 클래스 포인터를 받으면 게이트는 포인터를 변환하는 람다도 같은 방식으로 저장합니다.

**Returns**

`link()`는 [`link`](#link)처럼 `ExLink`를 반환합니다. `invoke()`의 반환값은 [`invoke`](#invoke)와 같습니다.

**Classification**

수명 관리. 소유자의 이벤트 루프에서 사용합니다.

**See also**

[`ExGate::link`](#link) · [`ExGate::block`](#block) · [`ExHost`](ExHost.md#입력-게이트)

## Examples

센서 값이 바뀌면 계기 하나에 알립니다. 계기는 음수 값을 받으면 `Ex_Remove`를 반환해 연결을 끊습니다. 다시 연결한 뒤 계기가 소멸하면 게이트에는 리스너가 남지 않습니다.

```cpp
#include <extk2.h>
#include <cstdio>

// 리스너가 하나인 송신자
struct Sensor {
    ExGate changed;
    int value = 0;

    void set(int next) {
        value = next;
        if (!changed.invoke(this, &value)) {
            return; // 리스너가 이 센서를 파괴했습니다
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
        sensor.set(-1); // Ex_Remove가 gauge의 연결을 해제합니다
        std::printf("linked %d\n", link.linked() ? 1 : 0);
        (void)sensor.changed.link(&gauge, &Gauge::onChanged);
    } // gauge가 소멸하면 연결이 해제됩니다
    sensor.set(2);
    std::printf("gate %d\n", sensor.changed.linked() ? 1 : 0);
    return 0;
}
```

프로그램은 `value 1`, `value -1`, `linked 0`, `gate 0`을 출력합니다.

[connection.cpp](../../../../libex2/exux/tests/connection.cpp) · [페이지 처음](#exgate-api) · [API 색인](README.md)
