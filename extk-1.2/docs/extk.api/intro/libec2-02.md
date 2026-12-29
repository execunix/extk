# [libec2-02] ExCallback의 구조와 호출 순서

[English](en/libec2-02.md)

[전체 목록](README.md) · 게시글 02 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=2) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) · [이전 글](libec2-01.md) · [다음 글](libec2-03.md)

## 개요

콜백 네 개를 2, 3, 1, 9 순서로 등록해도 1, 3, 2, 9 순서로 실행됩니다. 두 번째 호출부터는 9가 빠집니다. 어떤 규칙이 이 순서를 정할까요? 함수와 데이터를 한 객체에 담는 [`ExCallback`](../../../libex2/excu/excallback.h)의 구조부터 살펴봅니다.

타이머와 I/O 알림, 게시한 작업, 위젯 리스너가 모두 이 구조를 사용합니다. QNX Photon과 Qt에서 어떤 점을 참고해 위젯 콜백을 설계했는지는 [ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md)에서 확인하면 됩니다.

**핵심 요약**

- `ExCallback`은 함수 포인터와 수신자 또는 데이터를 함께 저장하거나, `bind()`로 캡처 람다를 객체 안에 직접 저장합니다.
- 우선순위 값이 작을수록 먼저 호출합니다. 값이 같으면 나중에 등록한 콜백부터 실행합니다.
- 콜백이 `Ex_Remove`를 반환하면 등록을 스스로 해제하고, `Ex_Break`를 반환하면 나머지 호출을 멈춥니다.

**목차**

1. [ExPolyFunc에 함수와 캡처를 저장하는 방법](#1-expolyfunc에-함수와-캡처를-저장하는-방법)
2. [콜백 객체와 호출 대상의 수명](#2-콜백-객체와-호출-대상의-수명)
3. [함수 포인터와 캡처를 호출하는 방식](#3-함수-포인터와-캡처를-호출하는-방식)
4. [코어에서 쓰는 콜백 타입](#4-코어에서-쓰는-콜백-타입)
5. [반환 코드](#5-반환-코드)
6. [호출 순서와 우선순위](#6-호출-순서와-우선순위)
7. [네 가지 연결 형태](#7-네-가지-연결-형태) · [값과 참조 캡처](#값과-참조를-캡처하는-람다) · [이동 전용 캡처](#이동-전용-캡처와-타이머)

## 1. ExPolyFunc에 함수와 캡처를 저장하는 방법

![멤버 함수는 수신자와 메서드를, 일반 함수는 데이터와 함수 포인터를, 캡처 람다는 람다 객체를 저장합니다. 세 경로 모두 호출할 때 object와 info를 받습니다.](img/libec2-02-01-binding.svg)

[ExPolyFunc](../../../libex2/excu/excallback.h)의 첫 번째 템플릿 인자는 함수 원형입니다. 두 번째 인자 `Bytes`는 람다 객체를 저장할 공간의 크기이며 기본값은 0입니다. `Bytes`가 0이면 일반 함수나 멤버 함수를 연결할 수 있습니다. `ExCallback`은 `Bytes`를 `4 * sizeof(void*)`로 지정해 아래 세 경로를 모두 지원합니다.

| 연결 방법 | `ExCallback`이 보관하는 값 | 호출 형태 |
| --- | --- | --- |
| `ExCallback(obj, &Receiver::onEvent)` | 수신자 주소와 멤버 함수 포인터 | `obj->onEvent(object, info)` |
| `ExCallback(handle, data)` | 일반 함수나 정적 멤버 함수의 포인터와 데이터 주소 | `handle(data, object, info)` |
| `cb.bind<ExTimer, ExCbInfo>(fn)` | 캡처한 값을 포함한 람다 객체 | `fn(object, info)` |

예를 들어 누적값에 2를 더하는 일반 함수는 첫 인자 `data`로 누적값의 주소를 받습니다. `[&total, step = 2]`로 캡처한 람다는 `total`을 참조하고 `step`을 값으로 보관합니다. 따라서 호출할 때는 타이머와 콜백 정보만 받으면 됩니다.

## 2. 콜백 객체와 호출 대상의 수명

`ExCallback`은 목록 연결 정보를 직접 보관하므로 복사하거나 이동할 수 없습니다. 한 객체를 한 번에 한 목록에만 등록할 수 있습니다. [등록 방법](../../../libex2/excu/excallback.h)에 따라 목록 항목을 저장하는 위치가 달라집니다.

| `ExCallbackList` 등록 방법 | 저장 위치와 수명 |
| --- | --- |
| `list.add(cb)` | 호출자가 `cb`를 같은 주소에 유지합니다. `cb`의 연결 정보를 사용하므로 노드를 따로 할당하지 않습니다. |
| `list.add(func, data)` 또는 `list.add(obj, &C::method)` | 목록이 노드를 동적으로 할당해 소유합니다. 데이터나 수신자는 호출자가 유지합니다. |
| `list.tryAddCopy(pool, cb)` | 풀의 한 칸에 호출 대상을 복사해 등록합니다. 등록이나 핸들을 사용하는 동안 풀을 유지합니다. 풀이 가득 찼거나 복사할 수 없는 대상이면 빈 핸들을 반환합니다. |

다음은 호출자가 직접 보관하는 `cb`의 상태를 확인하고 바꾸는 방법입니다.

| 확인하거나 바꿀 상태 | 방법 |
| --- | --- |
| 호출 대상이 있는지 확인 | `if (cb)` |
| 목록에 등록됐는지 확인 | `cb.registered()` |
| 호출 대상을 유지하고 목록에서 해제 | `cb.unbind()` 또는 목록 콜백에서 `Ex_Remove` 반환 |
| 저장한 람다를 소멸시키고 객체 비우기 | 등록 해제와 호출이 끝난 뒤 `cb.reset()` |

순회 중에 해제를 요청하면 가장 바깥쪽 호출이 끝날 때까지 `registered()`가 참입니다. 해제를 기다리는 동안이나 타이머가 캡처를 참조하는 동안에는 `reset()`이 실패합니다. 타이머와 연결을 끊는 방법은 [이동 전용 캡처와 타이머](#이동-전용-캡처와-타이머)에서 확인하면 됩니다.

**값으로 캡처한 사본**은 저장한 람다와 함께 소멸합니다. **참조로 캡처한 객체**와 포인터가 가리키는 데이터, 멤버 함수의 수신자는 호출자가 마지막 호출까지 유효하게 유지해야 합니다. 람다를 실행하는 동안에는 그 람다를 보관하는 `ExCallback`도 파괴하면 안 됩니다.

`copy.tryCopyFrom(cb)`는 비어 있는 `copy`에 호출 대상만 복사합니다. 캡처를 복사하려면 람다의 복사 생성과 소멸이 자명하고 복사 생성이 예외를 던지지 않아야 합니다. 실행 중인 캡처와 이동 전용 캡처는 복사할 수 없습니다. 일반 함수와 멤버 함수는 실행 중에도 호출 대상을 복사할 수 있습니다. `tryCopyFrom()`의 반환값으로 복사에 성공했는지 확인해주세요.

수신자의 수명이 끝날 때 타이머를 자동으로 취소하는 방법은 [수신자의 수명과 타이머](libec2-04.md#2-수신자의-수명과-타이머)에서 확인하면 됩니다.

## 3. 함수 포인터와 캡처를 호출하는 방식

일반 함수와 멤버 함수는 등록할 때의 포인터 타입을 유지합니다. 호출할 때는 타입별 연산 테이블에서 호출 함수를 찾아 `std::invoke()`로 실행합니다.

[`bind<S, C>(fn)`](../../refdoc/ko/api/ExCallback.md#bind)으로 연결한 람다는 다음 순서로 처리합니다.

1. **저장** — `fn`을 넘기면 복사하고 `std::move(fn)`을 넘기면 이동할 수 있습니다. `ExCallback`은 내부 저장 공간에 람다 객체를 직접 생성하고 해당 타입의 연산 테이블을 기억합니다.
2. **호출** — 저장한 람다에 `S*`와 `C*`를 전달합니다. 타입을 실행 중에 다시 검사하지 않으므로 `const`를 포함해 실제로 전달할 인자에 맞춰야 합니다.
3. **소멸** — `reset()`이 성공하거나 `ExCallback`이 소멸할 때 연산 테이블을 통해 저장한 람다의 소멸자를 호출합니다.

| 연결 방법 | 두 콜백이 같다고 판단하는 조건 |
| --- | --- |
| 함수 포인터를 받는 생성자 | 연산 테이블, 수신자 또는 데이터 주소, 함수 포인터가 모두 같습니다. |
| `bind()` | 같은 `ExCallback` 객체입니다. 캡처한 값이 같아도 다른 객체이면 다릅니다. |

`ExCallback::capacity`는 포인터 네 개 크기입니다. x64에서는 32바이트이고, 32비트 환경에서 포인터가 4바이트이면 16바이트입니다. 이 값은 람다 객체를 저장할 수 있는 최대 크기입니다. `ExCallback` 전체에는 연산 테이블 포인터와 목록 연결 정보 등도 들어갑니다.

람다 객체가 `ExCallback::capacity`보다 크거나 `alignof(std::max_align_t)`보다 엄격한 정렬을 요구하면 `bind()`를 호출하는 코드가 컴파일되지 않습니다. 저장 공간이 부족해도 힙에 따로 할당하지 않습니다. 캡처한 객체나 람다 본문이 직접 할당하는 메모리는 별개입니다.

## 4. 코어에서 쓰는 콜백 타입

일반 함수의 첫 인자 `A*`는 등록할 때 넘긴 데이터 주소입니다. 멤버 함수는 수신자를 통해, 캡처 람다는 저장한 값을 통해 필요한 데이터에 접근합니다.

| 타입과 연결 방법 | 호출 대상의 원형 | 용도 |
| --- | --- | --- |
| `ExCallback` 일반 함수 | `uint32 (A*, B*, C*)` | 타이머, `ExCallbackList`, `ExListenerList` |
| `ExCallback` 멤버 함수 | `uint32 (B*, C*)` | 수신자 객체의 메서드 |
| `ExCallback::bind<S, C>()` | `R (S*, C*)` | 람다에 상태를 저장하는 콜백 |
| `ExCallback` 일반 함수 | `uint32 (A*, ExWatch*, const T*)` | `ExWatch::post()`로 게시한 작업 |
| `ExCallback` 일반 함수 | `uint32 (A*, ExWatch*, const epoll_event*)` | fd I/O 알림 (`ExWatch::ioAdd`) |
| `ExHookProc` | `uint32 (A*, uint32)` | Watch 스레드 시작, 처리, 종료 훅 |
| `ExThread::Proc` | `uint32 (A*, B*)` | 스레드 본체 |

`bind<S, C>()`에 넘기는 람다의 반환형 `R`은 `uint32`, `ExCallbackRet` 또는 `void`입니다. `ExCallbackRet`은 `uint32`로 변환하고, `void`이면 `Ex_Continue`로 처리합니다. `return 0;`으로 끝내면 반환형이 `int`로 추론되므로 `return Ex_Continue;`를 쓰거나 반환형을 명시해주세요.

예를 들어 타이머 자신을 전달할 때는 `bind<ExTimer, ExCbInfo>()`를 사용합니다. `ExWatch::post()`로 읽기 전용 데이터 `const T*`를 전달하려면 `bind<ExWatch, const T>()`로 연결합니다. [ExWatch](../../../libex2/excu/exwatch.h)는 게시한 콜백과 데이터의 주소만 보관하므로 대기 중인 작업의 호출이 끝날 때까지 두 객체를 유지해주세요.

[타이머 실행기](../../../libex2/excu/extimer.cpp)는 `ExCbInfo(Ex_CbTimer, 0, nullptr, timer)`를 전달합니다. 발신 객체를 따로 지정해도 [`info->timer()`](../../refdoc/ko/api/ExCallback.md#excbinfo)로 만료된 타이머를 확인할 수 있습니다. `ExCbInfo`를 복사해도 타이머의 수명은 늘어나지 않습니다.

`ExThread::Proc`은 [exthread.h](../../../libex2/excu/exthread.h)에서 원래 타입의 함수 포인터를 별도로 보관합니다. `ExCallback`과 [ExHookProc](../../../libex2/excu/exwatch.h)은 `ExPolyFunc`을 상속합니다. GUI에서 쓰는 `ExDrawFunc`와 `ExFlushFunc`는 [excbfunc.h](../../../libex2/extk/excbfunc.h)에 따로 정의합니다.

## 5. 반환 코드

`ExCallback`은 호출 결과를 `uint32`로 전달합니다. 여러 콜백을 차례로 호출할 때는 다음 값으로 호출 순서와 등록 상태를 제어합니다.

| 값 | 의미 |
| --- | --- |
| `Ex_Continue` (0x00) | 다음 콜백으로 계속 전달 |
| `Ex_Remove` (0x01) | 이 콜백을 목록에서 제거 (일회성 콜백) |
| `Ex_Break` (0x02) | 이벤트를 소비하고 남은 콜백 호출 중단 |
| `Ex_End` (0x03) | `Ex_Remove \| Ex_Break` |
| `Ex_Halt` (0x80) | 위젯, 타이머 콜백 등에서는 담당 Watch의 종료 요청. 독립 목록에서는 체인을 끝내고 호출자에게 반환. `ExIsHalt(r)`로 검사 |

`return Ex_Break | Ex_Remove;`처럼 조합할 수 있습니다. 타이머에서는 `Ex_Remove`나 `Ex_Break`를 반환하면 다음 자동 반복을 생략합니다. 타이머 객체는 그대로 남습니다. [독립 콜백 목록](../../../libex2/excu/excallback.cpp)은 `Ex_Halt`를 받으면 `Ex_End` 비트를 더해 반환하며 Watch를 직접 중지하지 않습니다.

## 6. 호출 순서와 우선순위

독립 콜백 목록은 `ExCallbackList`와 타입별로 나눈 `ExListenerList`를 씁니다. 메서드는 `add()`, `remove()`, `invoke()`, `size()`입니다. [콜백 목록](../../../libex2/excu/excallback.cpp)은 다음 규칙을 따르며, 위젯 리스너와 윈도우 필터에도 같은 규칙을 적용합니다.

- 등록 함수의 마지막 인자 `prio`(0~255, 기본값 5)가 **작을수록 먼저** 호출됩니다.
- 우선순위가 같으면 **나중에 등록한 콜백이 먼저** 호출됩니다.
- 제거를 요청한 항목은 즉시 건너뜁니다. 순회 중이라면 가장 바깥쪽 호출이 끝날 때 목록에서 분리합니다.
- 같은 목록의 순회 중 추가한 항목에는 `fHoldOff` 표시를 합니다. 중첩 호출에서도 건너뛰며 가장 바깥쪽 호출이 끝나야 활성화됩니다.

아래 코드는 같은 우선순위의 등록 순서와 자기 제거를 두 번의 호출로 확인합니다.

![2, 3, 1, 9 순서로 등록한 콜백을 처음에는 1, 3, 2, 9 순서로 호출하고 9가 스스로 제거된 뒤에는 1, 3, 2만 호출합니다.](img/libec2-02-02-priority.svg)

```cpp
#include <excu2.h>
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
g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2/excu /tmp/priority.cpp \
    out/dbg/libec2_linux_x64.a -pthread -o /tmp/priority
/tmp/priority
```

## 7. 네 가지 연결 형태

1장에서는 `ExCallback`이 호출 대상을 저장하는 방식에 따라 세 경로로 나눴습니다. 여기서는 코드를 작성할 때 선택할 수 있는 멤버 함수, 정적 멤버 함수, 일반 함수와 람다를 차례로 살펴봅니다. 정적 멤버 함수와 일반 함수는 같은 경로를 사용합니다. 람다는 캡처 유무에 따라 연결 방법이 달라집니다.

### 멤버 함수, 정적 함수와 일반 함수

`tryCopyFrom()`으로 멤버 함수의 호출 대상을 복사한 뒤 세 콜백이 같은 카운터를 갱신하는지 확인합니다.

```cpp
#include <excu2.h>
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

### 캡처 없는 람다

먼저 누적값 `total`의 주소를 따로 넘겨보겠습니다. 캡처 없는 람다는 함수 포인터로 변환할 수 있습니다. `ExCallbackList::add()`와 `ExCallback(func, data)`에서는 함수 포인터 변수에 담거나 아래처럼 `+fn`으로 변환합니다. [`ExTimer::init()`](../../../libex2/excu/extimer.h)에는 첫 인자로 `void*`를 받는 함수 포인터용 오버로드가 있어서 그 원형에 맞는 캡처 없는 람다는 바로 넘길 수 있습니다.

```cpp
#include <excu2.h>
#include <cassert>

int main() {
    int total = 0;
    ExTimer timer;
    ExCbInfo info(Ex_CbTimer, 0U, nullptr, &timer);
    ExCallbackList list;

    const auto fn = [](int* sum, ExTimer*, ExCbInfo*) -> uint32 {
        *sum += 2;
        return Ex_Continue;
    };
    list.add(+fn, &total);
    list.invoke(&timer, &info);
    assert(total == 2);
}
```

### 값과 참조를 캡처하는 람다

이번에는 `total`의 주소를 따로 넘기지 않고 `[&total, step = 2]`로 연결합니다. `total`은 바깥 변수를 참조하고 `step`은 람다 안에 값으로 저장됩니다. `list.invoke()`를 두 번 호출하면 `total = 4`가 출력됩니다.

```cpp
#include <excu2.h>
#include <cstdio>

int main() {
    int total = 0;
    ExTimer timer;
    ExCbInfo info(Ex_CbTimer, 0U, nullptr, &timer);
    ExCallback cb;
    ExCallbackList list;

    auto fn = [&total, step = 2](ExTimer*, ExCbInfo*) {
        total += step;
        return Ex_Continue;
    };
    static_assert(ExCallback::fits<ExTimer, ExCbInfo, decltype(fn)&>());
    if (!cb.bind<ExTimer, ExCbInfo>(fn)) return 1;
    if (!list.add(cb)) return 2;

    list.invoke(&timer, &info);
    list.invoke(&timer, &info);
    std::printf("total = %d\n", total);
    if (total != 4) return 3;

    if (!cb.unbind() || cb.registered() || !cb) return 4;
    if (!cb.reset() || cb) return 5;
}
```

- **컴파일할 때** `fits<ExTimer, ExCbInfo, decltype(fn)&>()`로 크기, 정렬, 생성·소멸 조건과 호출 형식을 확인합니다. `fn`을 이름으로 넘기므로 `decltype(fn)&`로 복사 가능한지도 검사합니다.
- **등록할 때** `bind()`와 `list.add(cb)`의 결과를 각각 확인합니다. 캡처 람다는 함수 포인터로 변환되지 않으므로 `list.add(fn)`으로 직접 등록할 수 없습니다. `bind()`로 빈 `cb`에 저장한 뒤 `cb`를 등록합니다.
- **해제할 때** `unbind()`가 성공하면 목록에서 빠져도 `cb`에 람다가 남습니다. 이어서 `reset()`을 호출하면 람다가 소멸합니다. 참조로 캡처한 `total`은 그대로 남습니다.

`cb`에 호출 대상이 이미 있으면 `bind()`는 `false`를 반환합니다. 등록을 유지한 채 호출 대상을 바꾸려면 [`rebind()`](../../refdoc/ko/api/ExCallback.md#rebind)를 사용합니다. 캡처가 실행 중이거나 타이머가 참조 중일 때는 교체할 수 없습니다. [콜백 풀 예제](../../refdoc/ko/api/ExCallback.md#examples)에서는 복사 가능한 캡처를 두 목록에 등록합니다.

### 이동 전용 캡처와 타이머

카운터의 소유권을 람다에 넘겨보겠습니다. `std::unique_ptr`를 값으로 캡처하면 람다도 이동만 할 수 있습니다. 두 `static_assert`는 이동과 복사 조건을 각각 확인합니다. `std::make_unique`가 카운터를 힙에 할당하고, `ExCallback`은 람다 자체를 내부 공간에 저장합니다.

```cpp
#include <excu2.h>
#include <cstdio>
#include <memory>
#include <utility>

static ExWatch gMain("Main");

int main(int, char* argv[]) {
    ExCallback cb;
    auto tick = [count = std::make_unique<unsigned>(0U)](ExTimer*, ExCbInfo*) {
        std::printf("tick %u\n", ++*count);
        if (*count == 2U) gMain.setHalt();
    };
    static_assert(ExCallback::fits<ExTimer, ExCbInfo, decltype(tick)>());
    static_assert(!ExCallback::fits<ExTimer, ExCbInfo, decltype(tick)&>());
    if (!cb.bind<ExTimer, ExCbInfo>(std::move(tick))) return 1;

    if (!ExInitProcess(&gMain, argv[0])) return 2;
    if (!gMain.init(16U, 0U)) {
        ExFiniProcess();
        return 3;
    }
    gMain.enter();
    ExTimer timer;
    timer.setup(&gMain, cb);
    timer.start(10U, 10U);
    gMain.process();
    timer.fini();
    const bool released = cb.reset();
    gMain.leave();
    gMain.fini();
    ExFiniProcess();
    return released ? 0 : 4;
}
```

[`timer.setup(&gMain, cb)`](../../../libex2/excu/extimer.h)는 `cb`에 저장한 람다를 참조합니다. `timer.start(10U, 10U)`는 첫 지연과 반복 주기를 각각 10ms로 지정합니다. `tick`의 반환형이 `void`이므로 첫 호출 결과를 `Ex_Continue`로 처리해 다음 주기를 예약합니다. 두 번째 호출에서 `gMain.setHalt()`로 루프를 끝냅니다. `timer.stop()`은 예약만 취소하므로 `timer.fini()`로 참조를 해제한 뒤 `cb.reset()`으로 람다와 카운터를 정리합니다.

### 캡처 예제 빌드와 실행

Linux x86-64에서 값과 참조를 캡처하는 예제를 `/tmp/capture.cpp`로, 이동 전용 캡처 예제를 `/tmp/capture_timer.cpp`로 저장한 뒤 `extk-1.2/`에서 실행해주세요.

```sh
make -j"$(nproc)" libec2
for name in capture capture_timer; do
    g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2/excu "/tmp/$name.cpp" \
        out/dbg/libec2_linux_x64.a -pthread -o "/tmp/$name" || exit 1
    "/tmp/$name" || exit 1
done
```

첫 프로그램은 `total = 4`를 출력합니다. 두 번째 프로그램은 `tick 1`과 `tick 2`를 한 줄씩 출력하고 종료합니다.

## 마치며

콜백의 우선순위와 등록 순서가 실행 순서를 정합니다. 함수 포인터로 연결할 때는 수신자나 데이터의 주소를 저장합니다. 캡처 람다를 연결할 때는 `fits()`로 저장 조건을 확인하고 `bind()`로 상태를 담습니다. 목록에서 `unbind()`로 등록을 해제한 뒤에도 호출 대상은 남으므로 같은 콜백을 다시 등록하거나 `reset()`으로 비울 수 있습니다.

다음 글에서는 이 콜백을 한 스레드에서 차례로 실행하는 `ExWatch`를 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excu/excallback.h`, `excallback.cpp`)
- [[libex2-02] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md)
- [ExCallback 레퍼런스](../../refdoc/ko/api/ExCallback.md)
- 라이선스: MPL-2.0
