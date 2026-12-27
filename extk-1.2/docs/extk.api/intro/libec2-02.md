# [libec2-02] ExCallback의 구조와 호출 순서

[전체 목록](README.md) · 게시글 02 · [이전 글](libec2-01.md) · [다음 글](libec2-03.md)

## 개요

콜백 네 개를 2, 3, 1, 9 순서로 등록했는데 호출은 1, 3, 2, 9 순서로 일어납니다. 다시 호출하면 9는 빠집니다. 이 글에서는 이런 순서를 정하는 규칙과, 함수와 데이터를 한 객체에 저장하는 [`ExCallback`](../../../libex2/excallback.h)의 구조를 살펴봅니다.

타이머와 I/O 알림, 게시한 작업, 위젯 리스너가 모두 이 구조를 사용합니다. QNX Photon과 Qt에서 참고한 점과 위젯에 적용하는 방법은 [ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md)에서 확인하면 됩니다.

**핵심 요약**

- `ExCallback` 객체 하나에 일반 함수와 데이터, 멤버 함수와 수신자, 작은 캡처 람다 중 하나를 저장합니다.
- 우선순위 값이 작을수록 먼저 호출합니다. 값이 같으면 나중에 등록한 콜백부터 실행합니다.
- 콜백이 `Ex_Remove`를 반환하면 등록을 스스로 해제하고, `Ex_Break`를 반환하면 나머지 호출을 멈춥니다.

**목차**

1. [ExPolyFunc: 데이터와 함수 포인터](#1-expolyfunc-데이터와-함수-포인터)
2. [콜백 객체와 호출 대상의 수명](#2-콜백-객체와-호출-대상의-수명)
3. [함수 포인터와 캡처를 호출하는 방식](#3-함수-포인터와-캡처를-호출하는-방식)
4. [코어에서 쓰는 콜백 타입](#4-코어에서-쓰는-콜백-타입)
5. [반환 코드](#5-반환-코드)
6. [호출 순서와 우선순위](#6-호출-순서와-우선순위)
7. [네 가지 연결 형태](#7-네-가지-연결-형태)

## 1. ExPolyFunc: 데이터와 함수 포인터

![멤버 함수는 객체와 메서드를, 일반 함수는 데이터와 함수를 저장하고 호출 시 object와 info를 전달하는 두 경로](img/libec2-02-01-binding.svg)

[ExPolyFunc](../../../libex2/excallback.h)의 첫 번째 템플릿 인자는 함수 원형이고, 두 번째 인자 `Bytes`는 캡처를 저장할 공간의 크기입니다. 기본값은 0입니다. 아래는 일반 함수와 멤버 함수를 연결하는 특수화에서 공개 선언 일부만 발췌한 것입니다.

```cpp
template <typename Signature, size_t Bytes = 0>
class ExPolyFunc;

template <typename R, typename... Args>
class ExPolyFunc<R(Args...), 0> {
public:
    template <typename A, typename... T>
    ExPolyFunc(A* data, R (A::*f)(T...)) noexcept;
    template <typename A, typename... T>
    ExPolyFunc(R (*f)(A*, T...), A* data) noexcept;
    R operator()(Args... args) const;
};
```

하나의 저장 형식으로 두 가지 연결을 모두 받습니다.

| 생성 형태 | 호출 모양 | 쓰는 곳 |
| --- | --- | --- |
| `ExCallback(obj, &Class::method)` | `obj->method(object, cbinfo)` | 멤버 함수 연결 |
| `ExCallback(func, data)` | `func(data, object, cbinfo)` | 함수 + 데이터 연결, 정적 함수, 캡처 없는 람다 |

인자 순서가 반대인 점(**객체가 먼저면 멤버 함수, 함수가 먼저면 일반 함수**)으로 두 형태를 구분합니다.

## 2. 콜백 객체와 호출 대상의 수명

- **등록:** `ExCallback`은 목록 연결 정보를 직접 보관하므로 복사하거나 이동할 수 없습니다. 같은 함수를 여러 목록에 등록하려면 등록마다 별도 객체를 준비합니다.
- **복사:** `copy.tryCopyFrom(member)`는 비어 있는 객체에 호출 대상만 복사합니다. 등록 상태는 복사하지 않습니다. 복사할 수 없는 캡처이거나 호출 중이면 실패하므로 반환값을 확인해주세요.
- **확인과 해제:** `if (cb)`는 호출 대상이 있는지, `cb.registered()`는 목록에 등록돼 있는지 확인합니다. `cb.unbind()`는 호출 대상을 유지한 채 목록 등록만 해제합니다.
- **수명:** 함수에 넘긴 데이터와 수신자는 마지막 호출이 끝날 때까지 유효해야 합니다. `link()`로 연결한 리스너는 `ExLink`로 따로 해제할 수 있습니다.

수신자의 수명이 끝날 때 타이머를 자동으로 취소하는 방법은 [수신자의 수명과 타이머](libec2-04.md#2-수신자의-수명과-타이머)에서 확인하면 됩니다.

## 3. 함수 포인터와 캡처를 호출하는 방식

일반 함수와 멤버 함수를 등록할 때는 수신자 주소와 원래 타입의 함수 포인터를 저장합니다. 호출할 때는 타입별 연산 테이블에서 호출 함수를 찾아 `std::invoke()`로 실행합니다.

| 호출 대상 | 비교 방법 |
| --- | --- |
| 일반 함수 또는 멤버 함수 | 연산 테이블, 수신자 주소와 함수 포인터가 모두 같은지 비교합니다. |
| `bind()`로 저장한 캡처 | 같은 콜백 객체인지 비교합니다. 캡처한 값이 같아도 별도 객체이면 다릅니다. |

> `ExCallback`의 캡처 저장 공간은 `4 * sizeof(void*)`바이트입니다. 이는 캡처 용량이며 객체 전체 크기는 정렬 조건과 목록 연결 정보 등에 따라 달라집니다.

## 4. 코어에서 쓰는 콜백 타입

| 타입 | 시그니처 | 용도 |
| --- | --- | --- |
| `ExCallback` | `uint32 (A*, B*, C*)` | 타이머, `ExCallbackList`, `ExListenerList` |
| `ExCallback` | `uint32 (A*, ExWatch*, const T*)` | `ExWatch::post()`로 게시한 작업 |
| `ExCallback` | `uint32 (A*, ExWatch*, const epoll_event*)` | fd I/O 알림 (`ExWatch::ioAdd`) |
| `ExHookProc` | `uint32 (A*, uint32)` | Watch 스레드 시작, 처리, 종료 훅 |
| `ExThread::Proc` | `uint32 (A*, B*)` | 스레드 본체 |

[타이머 실행기](../../../libex2/extimer.cpp)는 `ExCbInfo(Ex_CbTimer, 0, nullptr, timer)`를 전달합니다. 코어에는 GUI 메시지가 없으므로 `exmsg`는 항상 비어 있습니다.

`ExThread::Proc`은 [exthread.h](../../../libex2/exthread.h)에서 원래 타입의 함수 포인터를 별도로 보관합니다. 나머지 타입은 `ExPolyFunc`을 상속합니다.

## 5. 반환 코드

체인으로 호출하는 콜백은 `uint32`를 반환하며 다음 값을 조합합니다.

| 값 | 의미 |
| --- | --- |
| `Ex_Continue` (0x00) | 다음 콜백으로 계속 전달 |
| `Ex_Remove` (0x01) | 이 콜백을 목록에서 제거 (일회성 콜백) |
| `Ex_Break` (0x02) | 이벤트를 소비하고 남은 콜백 호출 중단 |
| `Ex_End` (0x03) | `Ex_Remove \| Ex_Break` |
| `Ex_Halt` (0x80) | 위젯, 타이머 콜백 등에서는 담당 Watch의 종료 요청. 독립 목록에서는 체인을 끝내고 호출자에게 반환. `ExIsHalt(r)`로 검사 |

`return Ex_Break | Ex_Remove;`처럼 조합할 수 있습니다. 타이머에서는 `Ex_Remove`나 `Ex_Break`를 반환하면 다음 자동 반복을 생략합니다. 타이머 객체는 그대로 남습니다. [독립 콜백 목록](../../../libex2/excallback.cpp)은 `Ex_Halt`를 받으면 `Ex_End` 비트를 더해 반환하며 Watch를 직접 중지하지 않습니다.

## 6. 호출 순서와 우선순위

독립 콜백 목록은 `ExCallbackList`와 타입별로 나눈 `ExListenerList`를 씁니다. 메서드는 `add()`, `remove()`, `invoke()`, `size()`입니다. [콜백 목록](../../../libex2/excallback.cpp)은 다음 규칙을 따르며, 위젯 리스너와 윈도우 필터에도 같은 규칙을 적용합니다.

- 등록 함수의 마지막 인자 `prio`(0~255, 기본값 5)가 **작을수록 먼저** 호출됩니다.
- 우선순위가 같으면 **나중에 등록한 콜백이 먼저** 호출됩니다.
- 제거를 요청한 항목은 즉시 건너뜁니다. 순회 중이라면 가장 바깥쪽 호출이 끝날 때 목록에서 분리합니다.
- 같은 목록의 순회 중 추가한 항목에는 `fHoldOff` 표시를 합니다. 중첩 호출에서도 건너뛰며 가장 바깥쪽 호출이 끝나야 활성화됩니다.

아래 코드는 같은 우선순위의 등록 순서와 자기 제거를 두 번의 호출로 확인합니다.

![2, 3, 1, 9 순서로 등록한 콜백을 처음에는 1, 3, 2, 9 순서로 호출하고 9가 스스로 제거된 뒤에는 1, 3, 2만 호출합니다.](img/libec2-02-02-priority.svg)

```cpp
#include <excore.h>
#include <cassert>

struct Step {
    int id;
    uint32 run(int* order, ExCbInfo*) {
        *order = *order * 10 + id;
        return id == 9 ? Ex_Remove : Ex_Continue;
    }
};

int main() {
    Step first{1}, old{2}, recent{3}, once{9};
    ExCallbackList list;
    list.add(&old, &Step::run);
    list.add(&recent, &Step::run);
    list.add(&first, &Step::run, 1U);
    list.add(&once, &Step::run, 9U);
    ExCbInfo ci(0U);
    int order = 0;
    list.invoke(&order, &ci);
    assert(order == 1329 && list.size() == 3);
    order = 0;
    list.invoke(&order, &ci);
    assert(order == 132);
}
```

Linux x86-64에서 코드를 `/tmp/priority.cpp`로 저장한 뒤 `extk-1.2/`에서 실행해주세요. 두 검사를 모두 통과하면 검사 오류 없이 정상 종료합니다.

```sh
make -j"$(nproc)" libec2
g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2 /tmp/priority.cpp \
    out/dbg/libec2_linux_x64.a -pthread -o /tmp/priority
/tmp/priority
```

## 7. 네 가지 연결 형태

### 멤버 함수, 정적 함수와 일반 함수

멤버 함수, 정적 함수, 일반 함수를 한 예제에서 비교합니다. `tryCopyFrom()`으로 멤버 함수의 호출 대상을 복사한 뒤 세 콜백이 같은 카운터를 갱신하는지 확인합니다. 네 번째 형태인 람다는 이어서 살펴봅니다.

```cpp
#include <excore.h>
#include <cassert>

struct CbTest {
    int calls = 0;
    uint32 onTest1(ExTimer*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
    static uint32 onTest2(CbTest* self, ExTimer*, ExCbInfo*) {
        ++self->calls;
        return Ex_Continue;
    }
};

static uint32 onTimer4(int* total, ExTimer*, ExCbInfo*) {
    ++*total;
    return Ex_Continue;
}

int main() {
    CbTest receiver;
    ExTimer timer;
    ExCbInfo info(Ex_CbTimer, 0U, nullptr, &timer);
    ExCallback member(&receiver, &CbTest::onTest1);
    ExCallback copy;
    if (!copy.tryCopyFrom(member)) return 1;
    ExCallback empty;
    assert(copy == member && !empty);

    ExCallbackList list;
    if (!list.add(copy, 9U)) return 1;
    list.add(&CbTest::onTest2, &receiver, 9U);
    list.add(&onTimer4, &receiver.calls, 9U);
    list.invoke(&timer, &info);
    assert(receiver.calls == 3);
}
```

위 예제의 `timer`는 호출할 때 넘기는 대상입니다. `start()`로 예약하지 않아도 `list.invoke()`를 부르면 그 자리에서 세 콜백이 실행됩니다.

### 람다

캡처 없는 람다는 함수 포인터로 바뀌므로 쓸 수 있습니다. 타이머의 등록 함수에는 `void*` 데이터를 받는 전용 오버로드가 있어 람다를 바로 넘길 수 있습니다. `ExCallbackList`에는 함수 포인터 변수에 담거나 `+`를 붙여 넘깁니다.

```cpp
int32 data = 0x1234;
ExCallbackList cblist;
uint32 (*func_ptr)(int32*, ExTimer*, ExCbInfo*) =
    [](int32* data, ExTimer* t, ExCbInfo* ci)->uint32 { return 0U; };
cblist.add(func_ptr, &data);
cblist.add(+[](int32* d, ExTimer* t, ExCbInfo* c)->uint32 { return 0U; }, &data);   // + 사용
```

캡처가 있는 람다는 빈 `ExCallback cb;`를 준비한 뒤 [`cb.bind<ExTimer, ExCbInfo>(fn)`](../../refdoc/ko/api/ExCallback.md#bind)으로 객체 안에 저장합니다. 두 타입은 호출할 때 넘기는 인자와 일치해야 합니다. [캡처 예제](../../refdoc/ko/api/ExCallback.md#examples)에서 저장 용량과 등록 결과를 확인하는 방법을 볼 수 있습니다.

## 마치며

등록할 때 정한 우선순위로 실행 순서를 바꾸고, 반환 코드로 등록과 전달을 제어할 수 있습니다. 등록마다 별도 객체를 두면 같은 함수를 여러 목록에서 써도 하나씩 해제할 수 있습니다.

다음 글에서는 이 콜백을 한 스레드에서 차례로 실행하는 `ExWatch`를 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excallback.h`, `excallback.cpp`)
- [[libex2-02] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md)
- [ExCallback 레퍼런스](../../refdoc/ko/api/ExCallback.md)
- 라이선스: GPL-2.0+
