# ExCallback의 침입형 리스트와 고정 풀 설계

[English](en/10_ExListenerList_Intrusive_List_Review.md)

[개발 노트 목록](README.md) · [ExCallback API](../refdoc/ko/api/ExCallback.md) · [고정 풀 API](../refdoc/ko/api/ExCallback.md#excallbackpool) · [앞 글 · ExImage와 EXGL](09_ExRender_With_ExImage_And_EXGL.md) · [다음 글 · 윈도우 메시지 스레드 설계](11_Window_Message_Thread_Design.md)

2026-12-26 · [excallback.h](../../libex2/excu/excallback.h)와 [excallback.cpp](../../libex2/excu/excallback.cpp) 기준 · WSL Linux x86-64에서 측정했습니다.

`appdemo`에서 **Edit** 메뉴를 연 뒤 **Find and Replace** 하위 메뉴까지 펼치면 항목 11개가 함께 표시됩니다. 각 항목에는 배치, 활성화, 포커스 획득을 처리하는 리스너가 하나씩 필요합니다. 세 함수를 11개 항목에 등록하므로 등록 건수는 총 33건입니다. 메뉴를 닫으면 등록에 썼던 공간을 다시 사용할 수 있습니다. 이때 함수 세 개를 어디에 보관할지와 등록 33건을 어떻게 구별할지가 설계의 출발점입니다.

**설계 결론**

- 주소가 고정된 콜백 한 개를 한 곳에 연결할 때는 소유자가 `ExCallback`을 준비해 직접 등록합니다. 같은 함수를 여러 곳에서 쓸 때는 등록마다 [고정 풀의 슬롯 하나](#4-고정-풀의-용량과-회수)를 사용합니다.
- 위젯과 윈도우는 각자 목록을 소유합니다. 모든 목록이 등록과 해제 코드를 공유하고, 여러 이벤트 타입을 받는 목록은 [네 버킷](#2-목록과-등록-항목이-관리하는-값)으로 순회 범위를 줄입니다.
- [실행 중 호출 대상 교체](#34-실행-중-호출-대상-교체)에는 `rebind()`를 사용합니다. 노드의 위치를 유지한 채 다음 호출부터 새 함수를 실행합니다.
- [호스트 측정](#6-등록과-호출-비용)에서 멤버 함수 한 건을 등록하고 해제하는 데 직접 등록은 6.85 ns, 풀 복사는 12.53 ns, 기존 동적 할당 방식은 25.17 ns가 걸렸습니다. 등록이 끝난 뒤의 호출 비용은 세 방식이 비슷했습니다.

[7장](#7-초기-실험과-복원-기록)에는 독립 `ExListenerList`만 바꿨던 초기 실험과 복원 과정을 남겼습니다. 당시 `Node`와 `attach()`를 사용한 결과는 현재 구현과 측정 조건이 다릅니다.

---
## 1. 한 번만 연결할 때와 여러 번 등록할 때

### 1.1. 저장 공간을 누가 준비하는가

현재 `ExCallback`은 호출 대상과 목록의 연결 정보를 함께 보관합니다. 직접 등록한 객체에는 연결 위치가 한 곳뿐입니다. 다른 목록에 같은 객체를 다시 등록하면 `false`를 반환합니다. 여러 곳에 같은 동작을 등록하려면 호출 대상만 별도 노드에 복사합니다.

| 등록 방법 | 저장 공간과 반환값 | 해제 후 |
| --- | --- | --- |
| `add(cb, …)` | 소유자의 `ExCallback&`을 연결하고 성공 여부를 반환합니다. | `cb.unbind()`로 분리한 뒤 같은 호출 대상을 다시 쓸 수 있습니다. |
| `tryAddCopy(pool, src, …)` | 빈 슬롯에 호출 대상을 복사하고 `ExCallbackHandle`을 반환합니다. | `handle.unbind()`로 그 한 건을 해제하면 정리 시점에 슬롯을 반납합니다. |
| `add(receiver, method, …)` 등 기존 오버로드 | 목록이 `emplace()`에서 `new Owned`로 노드를 만듭니다. | 목록이 노드를 삭제합니다. |

직접 등록과 풀 복사는 콜백 노드를 추가하고 해제할 때 힙을 사용하지 않습니다. [관리형 연결](../refdoc/ko/api/ExLink.md)의 수명 추적 정보, 팝업 위젯 생성, 콜백 본문에서 사용하는 자원은 별도로 계산해야 합니다.

### 1.2. 호출 형식과 캡처의 소유권

[`ExPolyFunc<Signature, Bytes>`](../refdoc/ko/api/ExCallback.md#expolyfunc)가 호출 형식과 캡처 용량을 정합니다. 일반 함수와 멤버 함수 포인터를 등록 당시의 형식으로 복원하고 형식별 호출 함수에서 `std::invoke`를 사용합니다. `bind<S, C>()`에 지정한 송신자와 인자 형식은 `const`까지 실제 호출과 맞아야 합니다.

| 용도 | 저장과 복사 규칙 |
| --- | --- |
| `ExCallback` | 포인터 네 개 크기의 캡처 공간을 둡니다. 목록에 연결할 수 있으므로 복사 생성, 대입, 이동을 막습니다. |
| `ExDrawFunc` | 같은 용량을 쓰며 이동할 수 있습니다. 그리기 캡처는 예외 없이 이동할 수 있어야 합니다. |
| `ExHookProc`, `ExFlushFunc` | `Bytes`가 0입니다. 호출 정보는 복사할 수 있고 참조한 객체의 수명은 연장하지 않습니다. |

`ExCallback`과 `ExDrawFunc`는 비어 있는 객체에서 `tryCopyFrom(src)`로 **호출 대상만** 복사할 수 있습니다. 원본이 목록에 연결돼 있어도 복사할 수 있지만, 실행 중인 캡처는 복사할 수 없습니다. 람다를 복사하려면 복사 생성자가 자명하고 예외를 던지지 않으며 소멸자도 자명해야 합니다. 이동만 가능한 캡처는 직접 등록할 수 있어도 풀 복사는 실패합니다.

값으로 캡처한 상태는 복사본마다 따로 바뀝니다. 포인터나 참조가 가리키는 객체는 계속 공유하므로 소유자가 마지막 호출까지 유지해야 합니다. `unbind()`는 직접 등록한 콜백의 호출 대상을 지우지 않습니다. `reset()`은 목록에서 분리되고 실행과 `ExGate`·타이머의 참조가 모두 끝나야 성공합니다. 타이머는 `stop()`으로 예약만 취소하므로 참조까지 해제할 때는 `fini()`를 사용합니다.

### 1.3. 워치에 전달하는 콜백

[WatchPilot](../../appdemo/src/watchpilot.h)은 채널별 입력과 Main Watch의 완료 통지를 `ExCallback`으로 보관합니다. `worker->ioAdd(channel.input, channel.fd)`는 입력이 준비되면 작업 워치와 이벤트 포인터를 넘깁니다. 작업 워치가 `mainWatch.post(completion, &channel)`을 호출하면 Main Watch는 `completion`에 자신의 주소와 채널 포인터를 전달합니다. 배치에서는 `ExWatch::Post{completion, &channel}`을 사용합니다.

Linux에서 [워치 큐](../refdoc/ko/api/ExWatch.md#post)는 콜백과 데이터의 주소만 복사합니다. 수신 워치에서 함수를 바꾸면 대기 중인 호출도 새 함수를 사용합니다. I/O 슬롯도 콜백 주소를 보관합니다. Linux와 Windows 모두 이미 등록한 I/O 핸들을 `ioAdd()`에 다시 넘기면 실패합니다. 기존 등록을 바꾸려면 `ioMod()`를 사용합니다. 콜백 안에서 등록을 교체하면 이전 호출의 `Ex_Remove`는 새 등록을 해제하지 않습니다.

`registered()`와 `pendingRemoval()`은 목록 상태만 확인합니다. 워치에 빌려준 객체는 송신을 중지하고 I/O 등록과 대기 중인 작업, 실행 중인 호출을 모두 정리한 뒤에 초기화하거나 소멸시켜야 합니다.

### 1.4. 다른 콜백에 처리를 위임할 때

목록에 등록한 A가 B를 직접 호출하면 A를 다시 등록하지 않고 B의 함수만 바꿀 수 있습니다. 같은 입력 형식에 여러 구현을 연결하는 방식입니다. 아래 예제에서 첫 호출은 `subtype`을 1만큼 늘리고, 두 번째 호출은 2만큼 늘립니다.

```cpp
#include <extk2.h>

struct Controller {
    ExCallback action{this, &Controller::step};
    ExCallback entry{this, &Controller::run};

    uint32 step(ExWidget*, ExCbInfo* info) {
        ++info->subtype;
        return Ex_Continue;
    }
    uint32 run(ExWidget* sender, ExCbInfo* info) {
        return action(sender, info);
    }
    bool changeStep() {
        return action.rebind<ExWidget, ExCbInfo>([](ExWidget*, ExCbInfo* info) {
            info->subtype += 2;
            return Ex_Continue;
        });
    }
};
```

그림 위쪽에서 A는 `entry`, B는 `action`입니다. 첫 호출과 두 번째 호출 사이에 `changeStep()`이 성공하면 `run()`은 같은 `action(sender, info)` 호출로 새 람다를 실행합니다.

그림 아래쪽은 [위임 시험](../../appdemo/tests/watch_lambda.cpp)의 `testDelegation()`에서 A와 B를 서로 다른 목록에 등록한 경우입니다. 실선 화살표를 따라 호출하고 점선 화살표를 따라 반환값을 전달합니다. `outer`가 실행한 항목은 A이므로 A의 등록이 해제됩니다.

![목록에서 호출한 A는 B에 처리를 위임합니다. B의 실행 대상을 step에서 람다로 바꿀 수 있습니다. 별도 시험에서 A가 B의 Ex_Remove를 그대로 반환하면 outer에서 A만 제거되고 inner에는 B가 남습니다.](img/10-01-callback-delegation.svg)

[그림 10-01 원본 보기](img/10-01-callback-delegation.svg)

| 호출 | 실행과 반환값 처리 |
| --- | --- |
| A가 `B(sender, info)` 호출 | 현재 스레드에서 B만 실행합니다. B가 비어 있으면 `Ex_Continue`를 반환합니다. |
| A가 B의 `Ex_Remove` 반환 | A를 호출한 목록이 A를 제거합니다. B의 등록은 유지합니다. |
| A가 B의 반환값을 소비하고 `Ex_Continue` 반환 | 두 등록을 모두 유지합니다. 중단이나 종료 요청을 전달할지도 A에서 결정합니다. |
| A가 `watch.post(B, data)` 호출 | Linux에서 수신 워치가 나중에 B를 실행합니다. 송신자는 게시 성공 여부만 받습니다. |

[appkodi 재생 시험](../../appkodi/test/selftest.cpp)은 `onChanged`의 호출 대상을 `dispatch`에 복사한 뒤 `rebind()`로 알림 횟수를 세는 함수를 등록합니다. 이 함수는 `dispatch(sender, data)`를 직접 호출해 기존 처리 결과를 돌려줍니다. 시험을 마치면 `onChanged`에 원래 호출 대상을 복원합니다.

직접 호출에서는 목록의 타입 필터, 우선순위, 삭제 대기 상태를 검사하지 않습니다. 호출자는 두 인자의 실제 형식과 수명을 보장해야 합니다. 실행 중인 캡처는 교체할 수 없고, A와 B가 서로를 무조건 호출하면 스택이 소진됩니다. 다른 스레드에서 실행할 대상은 직접 호출하지 않습니다.

---
## 2. 목록과 등록 항목이 관리하는 값

[`ExCallback::List<BucketCount>`](../../libex2/excu/excallback.h)는 버킷 수로 1, 2, 4, 8처럼 2의 거듭제곱을 받습니다. 각 목록은 버킷마다 첫 노드를 가리키는 포인터를 하나씩 둡니다. 등록 개수와 중첩 호출 상태는 목록 전체에서 공유합니다.

| 목록을 소유하는 곳 | 버킷 수 | 직접 등록 | 풀 복사 |
| --- | ---: | --- | --- |
| [ExCallbackList](../refdoc/ko/api/ExCallback.md#excallbacklist) | 1 | `add(cb, prio)` | `tryAddCopy(pool, src, prio)` |
| [ExListenerList](../refdoc/ko/api/ExCallback.md#exlistenerlist) | 4 | `add(cb, type, prio)` | `tryAddCopy(pool, src, type, prio)` |
| [ExWidget](../../libex2/extk/exwidget.h)의 `ListenerList` | 4 | `addListener(cb, type, prio)` | `tryAddListenerCopy(pool, src, type, prio)` |
| [ExWindow](../../libex2/extk/exwindow.h)의 필터 목록 | 1 | `addFilter(cb, prio)` | `tryAddFilterCopy(pool, src, prio)` |
| `ExWindow`의 핸들러 목록 | 1 | `addHandler(cb, prio)` | `tryAddHandlerCopy(pool, src, prio)` |

리스너의 버킷 번호는 등록과 호출에 넘긴 `type & 3U`입니다. `Ex_CbActivate`로 호출하면서 `cbinfo->type`에 누름이나 놓음 같은 세부 동작을 담아도 검색할 버킷은 같습니다. 네 개는 목록의 시작점 수입니다. 다섯 종류 이상의 타입도 등록할 수 있습니다.

![타입 5로 호출하면 버킷 1에서 타입 1을 건너뛰고 타입 5인 두 노드를 우선순위 순으로 실행합니다.](img/10-02-callback-buckets.svg)

[그림 10-02 원본 보기](img/10-02-callback-buckets.svg)

그림의 타입 1과 5는 하위 두 비트가 같아 버킷 1에 들어갑니다. 호출할 때는 타입 전체를 비교합니다. `prio`가 작을수록 먼저 실행하고 같은 값이면 나중에 등록한 노드를 먼저 실행합니다. 등록할 때는 선택한 버킷에서 삽입 위치를 찾으므로 앞에 놓인 노드가 많을수록 비용이 커집니다.

노드의 `owner`는 소속 목록을 가리키고 `next`는 다음 노드를 가리킵니다. `prevLink`는 자신을 가리키는 포인터의 주소입니다. 첫 노드라면 버킷의 머리 포인터, 그 밖에는 앞 노드의 `next`입니다. 그래서 호출 밖에서 `unbind()`로 한 건을 지정하면 앞 노드를 검색하지 않고 O(1)에 분리합니다.

---
## 3. 중첩 호출에서 추가와 삭제가 보이는 시점

### 3.1. 버킷이 달라도 정리는 한 번만 합니다

`ExCallback::ListBase`는 노드의 `flags`에서 두 종류의 정보를 읽습니다. `fHoldOff`와 `fRemoved`는 지금 실행할 수 있는지, `fOwned`와 `fPooled`는 분리한 노드를 어떻게 처리할지 결정합니다.

| 노드의 소유 표시 | `detach()`로 분리한 뒤의 처리 |
| --- | --- |
| 둘 다 없음 | 직접 등록한 소유자에게 객체가 남습니다. |
| `fOwned` | 목록이 `Owned` 객체를 삭제합니다. |
| `fPooled` | 호출 대상을 비우고 슬롯을 원래 풀에 돌려줍니다. |

`invoke()`가 비어 있지 않은 버킷에 진입하면 `Invocation`이 스택에 `Frame`을 만들고 목록의 `active`에 연결합니다. 각 프레임은 바깥 프레임, 현재 노드, 다음 노드를 기억합니다. 같은 목록의 다른 버킷을 호출해도 프레임은 연결됩니다. 다른 위젯의 목록은 독립적으로 처리합니다.

| 같은 목록에서 일어난 일 | 새 등록 B의 상태 | 관찰할 수 있는 결과 |
| --- | --- | --- |
| 타입 1을 처리하면서 타입 2에 B를 풀 복사합니다. | `fHoldOff` | `size()`와 풀의 `used`가 각각 1 늘어납니다. |
| 이어서 타입 2를 중첩 호출합니다. | `fHoldOff` | 기존 리스너만 실행하고 B는 건너뜁니다. |
| 안쪽에서 B의 핸들로 `unbind()`를 호출합니다. | `fHoldOff`와 `fRemoved` | 핸들이 즉시 무효가 됩니다. 슬롯은 아직 사용 중입니다. |
| 안쪽 호출이 끝납니다. | 두 비트 유지 | 바깥 호출이 남아 있어 슬롯을 재사용할 수 없습니다. |
| 바깥 호출까지 끝납니다. | 분리와 반납 완료 | `size()`와 `used`가 원래 값으로 돌아옵니다. |

변경이 없으면 호출을 마칠 때 프레임만 복원합니다. `changed`가 설정돼 있으면 가장 바깥 호출이 끝날 때 `finish()`가 **호출하지 않은 버킷까지** 한 번씩 훑습니다. `fRemoved`가 있는 노드를 분리하고 남은 노드의 `fHoldOff`를 지웁니다. 직접 등록한 노드도 이 정리가 끝나야 다시 연결할 수 있습니다.

### 3.2. 반환값과 명시적 제거

- [반환 코드](../../libex2/excu/extypes.h) 중 `Ex_Remove`는 방금 실행한 등록을 제거하고, `Ex_Break`는 현재 순회를 끝냅니다. `Ex_End`는 두 동작을 함께 요청합니다. `Ex_Halt` 검사가 먼저이므로 `Ex_Halt | Ex_Remove`를 반환하면 그 반환값으로는 등록이 제거되지 않습니다.
- `ExListenerList::remove()`는 전체, `remove(type)`은 한 타입의 등록을 제거하고 새로 제거한 건수를 반환합니다. `remove(type, prio)`와 `remove(type, cb)`는 순서상 처음 일치한 한 건을 제거합니다. 중복 등록 중 특정 한 건을 고르려면 노드나 핸들의 `unbind()`를 사용합니다.
- 소유자 노드가 소멸해 즉시 분리할 때는 `detach()`가 모든 활성 프레임의 현재·다음 위치를 보정합니다. 실행 중인 캡처나 호출 중인 목록을 파괴해서는 안 됩니다.

### 3.3. 목록 복사를 금지한 이유

예전 `std::list` 구현에서는 실행 중인 목록을 복사하면 중첩 깊이 `influx == 1`까지 복사됐습니다. 원본 호출이 끝나도 복사본의 깊이는 줄지 않아 이후 호출마다 1에서 2로 올라갔다가 1로 돌아왔습니다. 삭제 예정 항목이 남고 새 등록의 보류가 풀리지 않았습니다.

현재 목록은 노드의 `owner`와 `prevLink`가 가리키는 주소도 유지해야 합니다. 목록을 복사하거나 이동할 수 없으므로 함수에는 참조로 전달합니다. 여러 등록에 같은 동작이 필요하면 호출 대상만 복사합니다.

### 3.4. 실행 중 호출 대상 교체

패킷의 헤더를 다 읽었을 때 같은 입력 버퍼에 본문까지 도착해 있을 수 있습니다. 이때 수신 리스너가 `header()`에서 `body()`로 처리 함수를 바꾼 뒤 남은 입력을 바로 처리한다고 가정합니다. `unbind()`를 호출하면 지연 삭제 때문에 같은 노드를 곧바로 등록할 수 없습니다. [`rebind()`](../refdoc/ko/api/ExCallback.md#rebind)는 노드를 그대로 두고 호출 대상만 교체합니다.

![header 함수가 호출 대상을 body로 바꿉니다. 중첩 호출은 body를 실행하고 header로 돌아옵니다. 다음 이벤트도 body를 실행합니다.](img/10-03-callback-rebind.svg)

[그림 10-03 원본 보기](img/10-03-callback-rebind.svg)

아래 예제는 입력이 이어서 도착하는 상황을 `Ex_CbUser`의 중첩 호출로 재현합니다. 그림의 `trace`에서 1은 헤더 처리 시작, 2는 본문 처리, 3은 헤더 함수로 복귀한 시점입니다.

```cpp
#include <extk2.h>

struct Reader {
    ExCallback receive{this, &Reader::header};
    unsigned trace = 0;

    uint32 header(ExWidget* sender, ExCbInfo* info) {
        trace = trace * 10 + 1;
        if (!receive.rebind(this, &Reader::body)) return Ex_Break;
        sender->invokeListener(Ex_CbUser, info);
        trace = trace * 10 + 3;
        return Ex_Continue;
    }

    uint32 body(ExWidget*, ExCbInfo*) {
        trace = trace * 10 + 2;
        return Ex_Continue;
    }
};

bool checkRebind() {
    Reader reader;
    ExWidget sender;
    ExCbInfo info(Ex_CbUser);
    if (!sender.addListener(reader.receive, Ex_CbUser)) return false;
    sender.invokeListener(Ex_CbUser, &info);
    sender.invokeListener(Ex_CbUser, &info);
    return reader.trace == 1232 && reader.receive.unbind();
}
```

`ExPolyFunc`가 일반 함수와 멤버 함수의 포인터를 읽고 수신자를 결정한 뒤 함수를 실행하므로, `header()`는 교체 후에도 원래 수신자에서 끝까지 실행됩니다. 중첩 호출은 같은 노드에서 `body()`를 읽습니다. 바깥 호출로 복귀해도 노드의 호출 대상은 `body()`로 유지됩니다. 같은 순회에서 아직 실행하지 않은 다른 노드의 함수도 미리 바꿀 수 있습니다.

| 교체 대상 | 처리 결과 |
| --- | --- |
| 직접 등록한 노드 | `cb.rebind(this, &Reader::body)`로 바꿉니다. 기존 우선순위와 같은 순위 안에서의 위치도 유지합니다. |
| 풀에 복사한 한 건 | `handle.rebind(this, &Reader::body)`를 사용합니다. 같은 핸들의 복사본도 새 대상을 가리킵니다. 원본과 다른 슬롯에는 영향이 없습니다. |
| 실행을 보류한 새 노드 | 대상은 바뀌지만 `fHoldOff`가 유지돼 최외곽 호출이 끝난 뒤부터 실행합니다. |
| 삭제 예정 노드 | 직접 교체는 실패하고 경고합니다. 풀 핸들은 이미 무효이므로 `false`를 반환합니다. |
| 실행 중인 캡처 | 호출 중인 함수의 저장 공간을 보호하려고 교체를 거부하고 경고를 남깁니다. |
| 게이트나 타이머에 넘긴 대상 | 복사된 일반 함수와 멤버 함수는 그대로입니다. 참조 중인 캡처는 `unlink()` 또는 `fini()`로 참조를 모두 해제한 뒤 교체합니다. |

기존 함수가 교체 후 `Ex_Remove` 또는 `Ex_End`를 반환하면 같은 노드에 새로 등록한 대상도 제거됩니다. 예제에서는 `Ex_Continue`를 반환하므로 다음 이벤트에서도 `body()`를 호출합니다.

캡처를 새로 넣을 때는 `cb.rebind<ExWidget, ExCbInfo>(fn)`을 사용합니다. 새 캡처는 고정 버퍼에 들어가고 예외 없이 생성할 수 있어야 합니다. 풀 핸들로 교체할 때는 전달한 값으로부터의 생성, 복사 생성과 소멸이 모두 자명해야 합니다. 실행 중인 캡처가 자기 자신을 덮어써야 하는 설계라면, 소유자의 멤버 함수에서 상태를 전환하는 방식을 사용할 수 있습니다.

### 3.5. 지연 삭제 중 재사용 경고

`bound()`는 호출 대상이 남아 있는지 알려 줍니다. 목록에서 분리됐는지는 `registered()`로 확인합니다. 다음 표는 직접 등록한 노드에 호출 중 `unbind()`를 요청했을 때의 상태입니다.

| 시점 | `bound()` | `registered()` | `pendingRemoval()` | 가능한 작업 |
| --- | --- | --- | --- | --- |
| 등록 직후 | 참 | 참 | 거짓 | 호출 대상 교체 |
| 삭제를 요청한 뒤 | 참 | 참 | 참 | 최외곽 호출이 끝날 때까지 대기 |
| 최외곽 호출 종료 | 참 | 거짓 | 거짓 | 같은 대상으로 재등록 또는 대상 교체 |
| `reset()` 성공 후 | 거짓 | 거짓 | 거짓 | `bind()`로 새 대상 설정 |

삭제를 예약한 노드에 다시 등록하거나 `bind()`, `reset()`, `rebind()`, `tryCopyFrom()`으로 대상 변경을 시도하면 `false`를 반환합니다. 첫 시도에서 `WARN ExCallback pending-removal`과 연산 이름, 노드와 목록 주소, 이벤트 타입, 우선순위를 출력합니다. 그 뒤에는 `fWarned` 비트로 같은 삭제 기간의 중복 경고를 막습니다. 반복 `unbind()`나 복사 원본으로 읽는 동작에는 이 경고를 내지 않습니다.

---
## 4. 고정 풀의 용량과 회수

### 4.1. 같은 슬롯을 다시 쓸 때 이전 핸들을 구별하는 방법

`ExCallbackPool<ExCallback, N>`은 생성할 때 슬롯 `N`개를 준비하고 빈 슬롯을 `next`로 잇습니다. 등록할 때 맨 앞 슬롯을 꺼내 호출 대상을 복사하고 새 세대 번호를 부여합니다. 해제하면 세대 번호를 0으로 만들고 정리가 끝난 슬롯을 빈 목록의 맨 앞에 돌려놓습니다. 빈 슬롯을 꺼내고 돌려놓는 비용은 각각 O(1)입니다.

`ExCallbackHandle`은 슬롯 주소와 64비트 세대 번호를 함께 보관합니다. 핸들을 복사하면 같은 등록을 가리키고, 핸들을 버려도 등록은 남습니다. 다음 예제에서는 `a`의 자리에 `c`를 등록한 뒤 예전 핸들로 `unbind()`를 다시 호출합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>

int main() {
    struct Sender : ExObject {} sender;
    ExCbInfo info(Ex_CbActivate);
    unsigned total = 0;
    ExCallbackPool<ExCallback, 4> pool("example");
    ExListenerList list;
    ExCallback source;
    if (!source.bind<Sender, ExCbInfo>(
            [&total, n = 0U](Sender*, ExCbInfo*) mutable { total += ++n; }))
        return 1;

    const auto a = list.tryAddCopy(pool, source, info.type);
    const auto b = list.tryAddCopy(pool, source, info.type);
    if (!a || !b) return 2;
    list.invoke(info.type, &sender, &info);
    if (total != 2 || !a.unbind()) return 3;

    const auto c = list.tryAddCopy(pool, source, info.type);
    if (!c || a.unbind() || !source.reset()) return 4;
    list.invoke(info.type, &sender, &info);
    return total == 5 && b.unbind() && c.unbind() && pool.available() == 4 ? 0 : 5;
}
```

첫 호출에서 `a`와 `b`는 각각 자기 `n`을 1로 늘리므로 `total`은 2입니다. `a`를 해제하고 그 자리에 `c`를 넣으면 세대가 바뀌어 `a.unbind()`가 실패합니다. 원본을 비운 뒤에도 `c`는 1, `b`는 2를 더하므로 두 번째 호출 후 `total`은 5입니다.

풀과 연결된 목록은 같은 소유 스레드에서 관리합니다. 핸들은 풀을 빌려 쓰므로 **풀이 소멸한 뒤에는 핸들의 유효성 검사도 할 수 없습니다.** 지연 삭제가 남은 상태에서 풀을 파괴하면 프로그램이 중단됩니다.

### 4.2. Main Watch의 용량과 경고

[appdemo](../../appdemo/src/watch.h)와 [appdemo2](../../appdemo2/src/watch.h)는 `ExWatch`를 직접 상속한 `WatchGui`에 `cbpool`을 하나씩 둡니다. 클래스 정의에서 `ExCallbackPool<ExCallback, 212> cbpool{*this, "cbpool"};`처럼 슬롯 수를 지정합니다. `ExCallbackPool<ExCallback>`의 기본값은 256칸입니다.

| Main Watch | 용량 | 첫 경고 | 다시 경고할 수 있는 사용량 | 풀 크기 |
| --- | ---: | ---: | ---: | ---: |
| appdemo | 212개 | 170개 | 148개 이하 | 20,480 B |
| appdemo2 | 184개 | 148개 | 128개 이하 | 17,792 B |
| 용량 생략 시 | 256개 | 205개 | 179개 이하 | 24,704 B |

WSL Linux x86-64, GCC 13.3에서 슬롯 하나는 `ExCallback` 80 B, 풀 포인터 8 B, 세대 번호 8 B로 총 96 B입니다. 정렬을 포함한 관리 공간은 풀당 128 B입니다. 슬롯 수를 유지하면서 appdemo는 다섯 풀을 하나로 합쳐 512 B, appdemo2는 세 풀을 하나로 합쳐 256 B를 절약했습니다. 별도로 보관하는 핸들은 하나에 16 B입니다.

같은 Main Watch에서 리스너, 필터와 핸들러를 복사 등록하면 같은 풀의 빈 슬롯을 사용합니다. 각 목록의 우선순위와 순회 상태는 독립적입니다. 한 목록에서 슬롯을 모두 쓰면 다른 목록의 복사 등록도 실패합니다. 멤버 콜백을 직접 연결하면 슬롯을 소비하지 않습니다.

Linux에서 [run_window()](../../appdemo/src/appdemo.cpp)는 `WatchGui`의 `ExCallback cbcmdline[4]`를 순회하며 `tryCopyFrom()`으로 각 원소에 `static` 함수의 호출 대상을 설정하고 `cmdline_callback_list.add(command)`로 직접 등록합니다. `dp`와 `dprint`는 두 번째 콜백에서, `enum`과 `scrcap`은 세 번째 콜백에서 처리합니다. 네 번째 `cmdline_coverage`는 `cov`를 입력하면 별도 목록에서 우선순위와 `rebind()`, `Ex_Break | Ex_Remove`, `unbind()`를 검사합니다. 등록 도중 실패하거나 루프를 마치면 각 콜백의 `unbind()`와 `reset()`을 차례로 호출합니다.

풀은 사용량이 용량의 80% 이상이 되는 첫 등록에서 경고를 기록합니다. 70% 이하로 내려가야 다음 경고를 허용합니다. 워치에 연결한 풀은 [ExWatch](../../libex2/excu/exwatch.cpp)가 대기 전이나 종료 시점에 풀별로 경고를 모아 출력합니다. 독립 풀은 즉시 출력합니다.

`stats()`에서 용량 `capacity`, 현재 사용량 `used`, 최대 사용량 `peak`, 누적 실패 횟수 `failures`, 누적 경고 횟수 `warnings`를 읽을 수 있습니다. 빈 슬롯이 없거나 원본이 비었거나 복사할 수 없는 상태이면 `tryAddCopy()`는 실패 횟수를 늘리고 빈 핸들을 반환합니다. 힙에서 추가 슬롯을 확보하지 않습니다.

---
## 5. 팝업 등록과 실패 복구

### 5.1. 메뉴 두 단계를 열고 닫을 때

[WgtMenu::popup()](../../appdemo/src/view/wgtmenu.cpp)은 메뉴 항목마다 `Ex_CbLayout`, `Ex_CbActivate`, `Ex_CbGotFocus` 리스너를 등록합니다. 각 등록 결과를 `ExCallbackBatch`에 넣고 전부 성공해야 `commit()`으로 확정한 뒤 메뉴 항목과 위젯을 연결합니다.

묶음은 한 번에 최대 16개 항목의 등록 48건만 보관합니다. 아래 표는 공유 풀에서 두 메뉴가 차지하는 슬롯만 셉니다.

| 조작 | 추가하거나 반납한 슬롯 | 두 메뉴가 사용 중인 슬롯 |
| --- | ---: | ---: |
| **Edit** 열기 | 7개 항목 × 3건 | 21개 |
| **Find and Replace** 열기 | 4개 항목 × 3건 | 33개 |
| 하위 메뉴 닫기 | 12개 반납 | 21개 |
| **Edit** 닫기 | 21개 반납 | 0개 |

`batch.add()`는 빈 핸들을 받거나 묶음 용량을 초과하면 이번 묶음의 등록을 역순으로 해제합니다. `commit()` 전에 묶음이 소멸해도 같은 처리를 합니다. 각 등록은 성공한 시점에 목록에 들어가므로 등록 도중 이벤트를 호출하지 않아야 합니다.

공유 풀에서도 18칸만 남았을 때 **Edit** 메뉴를 열면 19번째 등록이 실패합니다. 이때 이번에 등록한 18건만 되돌리고 기존 등록은 유지합니다.

### 5.2. 남은 18칸에 21건을 등록하면

아래 로그는 통합 전 48칸짜리 팝업 전용 풀로 진행한 시험입니다. 먼저 30칸을 사용한 뒤 **Edit** 메뉴를 열어 보았습니다. 9건을 추가한 시점에 사용량이 39에 도달해 경고를 기록했습니다. 18건을 추가하면 48칸이 모두 차고, 19번째 등록이 실패합니다. 묶음이 18건을 반납해 기존 30건이 남습니다. 상위 메뉴가 열려 있다면 그 단계에서 계속 조작할 수 있습니다.

```text
WARN ExCallbackPool popup used=39/48 peak=48 failures=1 warnings=1
```

로그의 `used=39`는 경고를 기록한 시점의 사용량입니다. `peak=48`과 `failures=1`은 출력 시점까지의 누적 통계이고, 복구 직후 `stats().used`는 30입니다. 로그 한 줄에서 세 값이 다른 이유입니다.

분리형 구성에서 Xvfb로 Cairo와 EXGL 각각 팝업을 20회, [설정 위젯](../../appdemo/src/view/wgtsetup.cpp)을 3회 열고 닫았습니다. 일반 리스너 사용량은 초기 53개로, 팝업 리스너 사용량은 0개로 돌아왔습니다. 이 시험은 콜백 슬롯의 회수를 확인합니다. `WgtMenu::popup()`은 팝업 객체와 항목 위젯 배열을 여전히 동적으로 할당합니다.

---
## 6. 등록과 호출 비용

### 6.1. 등록 방식에 따른 차이

WSL Linux x86-64에서 Ryzen 7 5700G의 논리 CPU 하나에 실행을 고정했습니다. GCC 13.3, C++17, `-O2 -fno-rtti -fno-exceptions`로 빌드하고 한 차례 예열한 뒤 `steady_clock`으로 11회 측정한 중앙값을 구했습니다. 회당 131,072건을 `ExCallback::List<4>`에 한 건씩 또는 32건씩 등록하고 역순으로 해제했습니다. 타입과 우선순위는 모두 같았습니다. 측정 시간에는 경고 조건을 판단하는 시간을 포함하고 워치가 로그를 출력하는 시간은 제외했습니다.

| 방식 | 단건 등록·해제(ns/쌍) | 32건씩 등록·해제(ns/쌍) | 32건 순회 시 호출(ns/개) |
| --- | ---: | ---: | ---: |
| 소유자 노드 재사용 | 6.85 | 6.32 | 2.81 |
| 기존 `emplace()`와 우선순위 검색 삭제 | 25.17 | 20.98 | 2.91 |
| 풀에 멤버 함수 복사 | 12.53 | 11.90 | 2.85 |
| 풀에 16 B 캡처 복사 | 14.40 | 13.60 | 2.95 |

등록·해제 한 쌍은 한 건을 추가하고 한 건을 제거하는 작업입니다. 32건씩 측정할 때는 등록 후 역순 해제하는 과정을 반복했으며 `ExCallbackBatch`의 비용은 포함하지 않았습니다. 호출 열은 32건을 등록해 둔 상태에서 `invoke()`를 반복한 시간을 실행한 콜백 수로 나눈 값입니다.

멤버 함수를 풀에 복사하면 기존 `emplace()` 방식보다 등록·해제 시간이 단건에서 약 50%, 32건씩 처리할 때 약 43% 줄었습니다. 직접 등록은 호출 대상을 복사하거나 슬롯을 관리할 필요가 없어 가장 빨랐습니다. 같은 버킷에서 앞에 64건을 지나 삽입하는 조건에서는 풀의 단건 등록·해제가 87.65 ns까지 늘었습니다. 용량을 정할 때는 동시 등록 수를, 등록 지연을 줄일 때는 타입 분포와 우선순위를 함께 살펴봐야 합니다.

### 6.2. 네 버킷으로 줄어드는 순회 범위

호출 형식을 `ExPolyFunc`로 통일하기 전에 [메인 윈도우의 등록 조합](../../appdemo/src/view/wndmain.cpp)을 독립 `ExListenerList`에 재현했습니다. 같은 호스트와 컴파일 옵션에서 단일 목록과 네 버킷의 측정 순서를 바꾸어 11회 비교했습니다. 각 조건에서 1만 회 예열 후 100만 회의 스레드 CPU 시간을 측정한 중앙값입니다. 각 콜백은 카운터를 늘리고 `Ex_Continue`를 반환했습니다.

| 등록 구성과 호출 타입 | 단일 목록(ns/호출) | 네 버킷(ns/호출) |
| --- | ---: | ---: |
| 한 건, `Ex_CbActivate` | 5.56 | 5.52 |
| 패널 네 건, `Ex_CbActivate` | 7.13 | 5.38 |
| 메인 윈도우 일곱 건, `Ex_CbActivate` | 10.00 | 8.58 |
| 메인 윈도우 일곱 건, `Ex_CbLayout` | 8.71 | 6.03 |
| 메인 윈도우 일곱 건, `Ex_CbGotFocus` | 8.65 | 5.73 |
| 한 버킷에 여덟 타입이 충돌 | 9.34 | 9.33 |

이 표는 이벤트 한 건을 처리할 때 `invoke()`에 걸린 전체 시간을 보여 줍니다. 타입이 고르게 나뉠 때는 검사할 노드가 줄고, 모두 충돌하면 단일 목록과 차이가 작습니다. 두 표는 구현 시점과 측정 단위가 달라 각 표 안에서 비교해야 합니다. ARM 보드의 실행 시간과 실제 화면 응답 시간은 따로 측정해야 합니다.

### 6.3. 회귀 검사

[watch_lambda.cpp](../../appdemo/tests/watch_lambda.cpp)의 `testCallbackPools()`는 슬롯 재사용, 이전 핸들 거부, 경고 재허용과 고갈을 검사합니다. 등록·해제를 1,000회 반복한 구간에서 일반 `new`와 `delete` 호출은 각각 0회였습니다. [connection.cpp](../../libex2/exux/tests/connection.cpp)의 `testPoolRegistration()`, `testListenerBuckets()`, `testCrossBucketDispatch()`는 위젯과 윈도우 등록, 버킷 충돌과 중첩 호출을 검사합니다.

`testRebind()`에서 직접 등록과 풀 등록을 각각 1,000회 반복했습니다. WSL Linux x86-64의 C++17 빌드에서 함수 교체와 중첩 호출, `Ex_Remove`에 따른 해제를 포함한 이 구간의 일반 `new`와 `delete` 호출은 각각 0회였습니다. `testListenerRebind()`에서는 같은 우선순위의 다음 리스너와 풀 핸들을 교체해도 호출 순서가 유지되는지 확인합니다.

Linux 호스트의 `extk-1.2/`에서 다음 명령으로 기능을 검사합니다. 앞의 시간 측정은 별도의 호스트 실험입니다.

```sh
CONF_EXCEPTIONS=n CONF_RTTI=n bash appdemo/tests/watch_test.sh epoll
make -C libex2/exux CONF_X11=n test
```

---
## 7. 초기 실험과 복원 기록

2026-12-21에 작성한 중첩 호출 관리와 침입형 리스트 실험 기록을 2026-12-26에 합쳤습니다. 이 장의 기존 구현은 `std::list`에 콜백 값을 저장하던 버전이고, 실험판은 독립 `ExListenerList`에만 외부 노드를 연결하던 버전입니다. 당시에는 한두 건을 초기화 때 등록하는 카운터를 시험했습니다. 이번에는 팝업을 열 때마다 수십 건을 등록하고 닫으면 회수하는 사용처를 기준으로 설계를 다시 검토했습니다.

### 7.1. 독립 목록에서 시험한 범위

수동 등록인 `ExWidget::addListener()`도 내부 `std::list`에 항목을 삽입할 때 노드 하나를 할당했습니다. 이 비용을 줄이려고 콜백 값, 등록 항목, 연결 정보를 어디에 두어야 하는지 검토했습니다.

- **콜백 값** — 당시에는 `ExCallback` 값 하나를 여러 목록에 등록하거나 같은 목록에 중복 등록할 수 있었습니다. 각 등록에는 서로 다른 연결 위치가 필요합니다. 공개 콜백 값에 링크를 넣으면 목록 밖에서 쓰는 값도 커지므로 링크는 등록 항목에 두기로 했습니다.
- **목록의 저장 방식** — `ExCallbackList`와 `ExListenerList`를 검토했습니다. 등록 항목에 `next`를 넣어 직접 연결해도 목록이 매번 항목을 생성하면 할당은 남습니다. 호출자가 등록별 저장 공간까지 제공하는 방식을 독립 `ExListenerList`에서 실험했습니다.
- **적용 경계** — 위젯의 `ListenerList`, `ExWindow`의 필터·핸들러 목록, `ExCallbackList`는 그대로 두었습니다. 따라서 실험으로 기존 위젯의 `addListener()`나 `connect()` 비용이 줄어들지는 않았습니다.

### 7.2. 적용부터 복원까지

| 커밋 | 결정과 확인 내용 |
| --- | --- |
| `81fe94e` | 비교 기준인 `develop`입니다. 목록이 등록을 소유하며, 호출 중에는 삭제를 표시하고 가장 바깥 호출이 끝날 때 정리했습니다. |
| `0fdb789` | 기존 `add()`를 유지하고 호출자가 보관하는 `Node`를 `tryAdd()`로 연결했습니다. 중첩 호출 중에도 노드를 분리할 수 있도록 순회 위치를 기록했습니다. `appdemo2` 카운터에 적용했습니다. |
| `4dd2e4c` | 이미 준비된 노드를 연결한다는 의미에 맞춰 `tryAdd()`, `disconnect()`, `inUse()`를 각각 `attach()`, `detach()`, `attached()`로 통일했습니다. 중복 연결, 노드 재사용, 지연 삭제 검사를 보강했습니다. |
| `1cd683d` | 당시 사용법과 측정 결과를 `extk.api/intro/listener.md`에 기록했습니다. 이 시점의 코드를 `develop`과 비교하고 호출 비용이 증가한 원인을 분석했습니다. |
| `36224a9` | 앞의 실험 세 커밋을 함께 되돌렸습니다. 라이브러리, 카운터, 테스트, 문서를 포함한 Git 트리가 `81fe94e`와 일치합니다. |

실험판의 `add()`는 목록이 `new Listener`로 항목을 만들고 제거할 때 직접 해제했습니다. `attach()`는 주소가 고정된 호출자의 `Node`를 연결했습니다. 두 방식은 같은 목록에서 함께 쓸 수 있었습니다. 같은 함수와 우선순위로 중복 등록해도 `node.detach()`로 지정한 한 건만 분리할 수 있었습니다. 노드의 자동 분리는 수신 객체의 수명까지 관리해 주지 않으므로 수신자는 호출이 끝날 때까지 유효해야 했습니다.

#### 7.2.1. appdemo2에서 달라진 점

버튼 입력은 기존 `addListener()`로 받았습니다. 실험판은 카운터 값이 바뀔 때만 별도 목록 `counterEvents`를 호출해 화면 갱신과 로그 기록을 각각 우선순위 1과 5로 실행했습니다. 초깃값 40에서 증가, 초기화, 감소를 차례로 누르면 값은 41 → 0 → 0이 됩니다. 마지막 입력에서는 값이 그대로여서 두 리스너 모두 실행되지 않았습니다.

페이지는 두 노드를 멤버로 보관했습니다. 두 번째 등록이 실패하면 첫 번째를 분리하고, 위젯 종료 시에도 두 등록을 정리해야 했습니다. 복원 후에는 [카운터 처리 함수](../../appdemo2/src/view/wgtpages.cpp#L267)가 화면 갱신을 직접 요청합니다.

### 7.3. 초기 실험의 등록 비용과 호출 비용

#### 7.3.1. 등록 시 할당과 객체 크기

Linux x86-64, GCC 14.2.0, C++17, X11 `-O2`에서 `81fe94e`와 `4dd2e4c`를 비교했습니다. 같은 타입에 우선순위 1과 5로 멤버 함수를 등록하는 동안 일반 `operator new(size_t)` 호출만 셌습니다. `attach()`용 노드는 측정 전에 준비했습니다. 초기 실험 기록을 정리할 때 두 커밋의 소스로 결과를 다시 확인했습니다.

| 구현 | 두 건 등록 시 할당 | 목록 크기 | 호출자가 준비하는 노드 |
| --- | ---: | ---: | ---: |
| 기존 `std::list`의 `add()` | 2회 | 32 B | 없음 |
| 실험판 `add()` | 2회 | 32 B | 없음 |
| 실험판 `attach()` | 0회 | 32 B | 56 B × 2 |

카운터는 원래 값을 직접 갱신했으므로 실험에서 목록 한 개와 노드 두 개를 새로 추가했습니다. `WgtPageWidgets`는 5,840 B에서 5,984 B로, 이 페이지를 포함한 `WndMain`은 66,488 B에서 66,632 B로 커졌습니다. 윈도우 하나에 늘어난 공간은 **총 144 B**입니다. 할당 0회는 새로 추가한 두 건의 등록에 한정되며 기존 버튼의 등록은 그대로 남았습니다.

#### 7.3.2. 등록·해제와 이벤트 한 번의 처리 시간

당시 `81fe94e`와 `1cd683d`의 측정 원자료에서 중앙값을 다시 계산했습니다. Intel Xeon Gold 5420+, Linux x86-64, GCC 14.2.0, C++17, fb0 정적 빌드, `-O2` 조건입니다. 단일 CPU에 고정하고 순서를 바꿔 가며 9회 측정했습니다. 각 구간은 1만 회 예열 후 등록·해제를 75만 회, `invoke()`를 300만 회 반복했습니다.

| 등록 방식 | 두 건 등록 후 두 건 해제 | 한 건 실행 | 두 건 실행 | 두 건 실행 재측정 |
| --- | ---: | ---: | ---: | ---: |
| 기존 `add()` | 68.00 ns | 8.20 ns | 13.24 ns | 13.88 ns |
| 실험판 `add()` | 56.73 ns | 11.39 ns | 17.92 ns | 18.75 ns |
| 실험판 `attach()` | 34.17 ns | 10.84 ns | 17.30 ns | 18.00 ns |

앞의 세 수치는 최초 평가, 마지막 열은 원인 분석 때 같은 방식으로 다시 측정한 값입니다. 실행 시간은 등록을 끝낸 목록에서 `invoke()` **한 번으로 일치하는 콜백을 모두 실행한 시간**입니다. 각 콜백은 카운터만 늘리고 `Ex_Continue`를 반환했습니다.

두 건의 등록·해제를 반복하면 `attach()`의 이점이 컸습니다. 반면 두 건을 모두 실행할 때는 기존보다 이벤트 한 번에 약 4 ns가 더 걸렸습니다. 실험판의 `add()`에서도 증가했으므로 두 등록 방식이 공유하는 호출 코드를 살펴봤습니다. 빈 목록이나 일부 타입 불일치 조건에서는 실험판이 더 빨랐습니다. 이 결과만으로 실제 보드의 화면 응답 시간이나 침입형 리스트 일반의 성능을 판단하기는 어렵습니다.

### 7.4. 초기 실험에서 호출 비용이 늘어난 이유

기존 호출 루프는 다음 반복자를 확보해 두고 현재 항목을 참조해 실행합니다. 호출 중 `remove()`나 `Ex_Remove`는 삭제 표시만 남기므로 다음 반복자는 계속 유효합니다.

실험판에서도 일반 제거는 지연했지만, 외부 노드는 `detach()`나 소멸 직후 저장 공간이 사라질 수 있었습니다. 예를 들어 바깥 호출이 A를 실행하고 B를 다음 항목으로 기억할 때, 안쪽 호출이 B를 파괴하고 A를 분리한 뒤 같은 자리에 새 콜백을 등록할 수 있습니다.

1. **순회 위치 보정** — 호출마다 `Frame`에 현재 항목과 다음 항목을 기록했습니다. 즉시 분리할 때 활성 프레임의 다음 위치를 B의 후속 항목으로 바꾸고, 분리한 A를 가리키는 현재 위치는 비웠습니다. 그래야 복귀 후 B를 읽지 않고 이전 A의 `Ex_Remove`가 새 등록을 제거하지 않습니다.
2. **콜백 값 복사** — 원래 노드가 사라져도 호출 정보를 유지하도록 실행 시 `ExCallback` 값 32 B를 지역 변수에 복사했습니다. 이때 수신 객체를 복사하거나 힙을 할당하지 않습니다.

실제 분리가 없어도 순회 위치를 저장하고 콜백 복귀 후 다음 위치를 다시 읽었습니다. 모든 활성 프레임을 훑는 처리는 노드를 제거할 때만 실행했습니다. 등록 수가 n, 중첩 깊이가 d이면 단방향 목록에서 `detach()`는 최악 O(n + d)입니다. 타입을 검사하며 전체 목록을 순회하는 `invoke()`는 두 구현 모두 O(n)입니다.

당시 원인 분석에서는 목록 소유 두 건이 모두 실행되는 경우를 따로 측정했습니다. 같은 fb0 호스트에서 CPU 7과 16에 각각 고정하고 조건별로 새 프로세스를 23회씩 실행했습니다. 1만 회 예열 후 75만 회 호출하고 각 실험 전후의 실험판 시간 평균을 기준으로 변화율의 중앙값을 구했습니다.

| 진단용 변경 | 호출 시간 변화 | 채택하지 않은 이유 |
| --- | ---: | --- |
| 순회 위치를 지역 포인터로만 유지 | −16.5% | 중첩 호출에서 위치가 바뀌어도 복귀 후 반영할 수 없습니다. |
| 콜백 값 복사를 참조로 변경 | −4.8% | 노드가 사라지면 사용자 정의 호출기가 복귀 후 다시 읽을 값의 수명을 보장할 수 없습니다. |
| 실제로 실행할 항목에서만 순회 위치 기록 | −2.7% | 두 건이 모두 실행되는 조건에서 사분위 범위가 −6.0%부터 +0.5%까지여서 일관된 개선을 확인하기 어려웠습니다. |

이 조건에서는 순회 위치를 관리하는 방식의 영향이 가장 컸습니다. 각 실험에서 생성되는 기계어도 달라지므로 변화율을 합산하거나 약 4 ns의 차이를 비율대로 나눌 수는 없습니다.

### 7.5. 초기 실험을 취소한 이유

최초 적합성 평가에서는 앱과 라이브러리를 함께 다시 빌드해 배포하고 회귀 검사를 보강하는 조건으로 병합을 긍정적으로 검토했습니다. 당시 fb0·X11의 라이브러리와 앱 테스트는 통과했습니다. 이후 호출 비용 분석과 함께 다음 부담을 다시 평가했습니다.

- **배포 호환성** — 목록 크기는 같아도 내부 배치와 인라인 `size()`가 달라졌습니다. Linux x86-64에서 기존 헤더로 빌드한 앱에 실험판 `libex2_fb0_x64.so`를 로드하자 첫 등록 직후 `size()`가 0이었습니다. 헤더와 라이브러리를 같은 버전으로 맞춘 두 조합에서는 모두 1이었습니다.
- **유지보수와 검증** — 목록 소유와 호출자 소유, 지연 삭제와 즉시 분리, 중첩 호출과 노드 재사용을 조합해 검증해야 했습니다. 당시 정규 테스트는 현재·다음 위치 보정 중 한쪽을 생략해도 통과했습니다. 별도로 작성한 중첩 분리 테스트에서 두 실수를 각각 검출했습니다. 실험판은 목록 복사 시 외부 등록도 힙에 복제하고 이동 시 소속을 갱신하는 처리까지 필요했습니다.
- **실제 수요** — 기준 버전에서 독립 목록을 직접 쓰는 C++ 코드는 회귀 테스트에 있었습니다. 카운터는 실험을 위해 사용처를 새로 만든 사례였습니다. 일반 앱에서 초기화 때 등록하는 한두 건을 위해 모든 호출에 즉시 분리 지원을 유지할 근거가 부족했습니다.

복원 후에는 `std::list`를 유지하면서 개별 등록을 식별하는 `Registration` 핸들, 예약 노드를 옮기는 `splice()`, 호출자 버퍼를 쓰는 `std::pmr::list`도 검토했습니다. 각각 핸들 수명, 노드 재사용 시점, 풀 용량과 고갈 처리가 추가됩니다. 단순성을 우선해 이들 방식도 도입하지 않았습니다.

복원 뒤 `ExListenerList`는 `add()`로 등록하고 `remove()`와 `remove(type)`으로 모든 등록 또는 `type`의 모든 등록을, `remove(type, prio)`와 `remove(type, cb)`로 첫 일치 한 건을 제거하도록 바뀌었습니다. 이 제거 방식과 [목록 복사 금지](#33-목록-복사를-금지한-이유)는 복원 이후의 별도 변경입니다. 실험판의 공개 API인 `Node`, `attach()`, `detach()`, `attached()`는 현재도 제공하지 않습니다.

**당시 정한 재검토 조건** — 대상 보드에서 실행 중 힙 할당을 금지해야 하거나, 등록과 해제가 빈번해 실제 지연을 유발하거나, 중복 등록 중 특정 한 건을 식별해 분리해야 할 때 다시 검토합니다. 그때는 실제 등록·해제 횟수와 호출 횟수를 따로 측정하고 중첩 호출 중 노드의 수명 규칙부터 정합니다.

### 7.6. 복원 후 목록 복사 오류 재현

`36224a9`에서 복원한 목록은 호출 깊이와 정리 여부를 각각 `influx`와 `change`로 관리했습니다. 이 구조는 `a4417c7`에서도 확인할 수 있습니다.

호출 중인 목록을 복사하면 복사본에서 제거한 항목이 제때 정리되지 않았습니다. 이 문제를 재현한 뒤 목록의 복사와 이동을 금지했습니다.

#### 7.6.1. 변경 전 재현 결과

Linux x86-64, GCC 14.2, C++17에서 기준 커밋 `36224a9`와 `remove()`만 변경한 구현의 결과가 같았습니다. 복사본에서 유일한 등록을 제거한 뒤 새 콜백을 추가하고 한 번 호출했습니다.

| 복사 시점 | 제거 직후 복사본의 `size()` | 신규 콜백 실행 횟수 |
| --- | ---: | ---: |
| 호출 밖 | 0 | 1 |
| 원본 콜백 실행 중 | 1 | 0 |

#### 7.6.2. 변경 전후 확인 방법

다음 코드를 빈 임시 디렉터리에 `copy.cpp`로 저장해주세요. 목록 복사를 금지한 헤더에서는 두 곳의 `saved = original`이 모두 컴파일 오류가 되어야 합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <excallback.h>
#include <exobject.h>
#include <cstdio>

struct Sender : ExObject {};

struct Probe {
    ExListenerList original, saved;
    int calls = 0;

    uint32 copyList(Sender*, ExCbInfo*) {
        saved = original;
        return Ex_Continue;
    }
    uint32 count(Sender*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
    void run(bool active) {
        Sender sender;
        ExCbInfo info(Ex_CbActivate);
        original.add(this, &Probe::copyList, info.type);
        if (active) {
            original.invoke(info.type, &sender, &info);
        } else {
            saved = original;
        }
        saved.remove(info.type, 5U);
        const auto remaining = saved.size();
        saved.add(this, &Probe::count, info.type);
        saved.invoke(info.type, &sender, &info);
        std::printf("%s size=%zu calls=%d\n", active ? "active" : "idle", remaining, calls);
    }
};

int main() {
    Probe{}.run(false);
    Probe{}.run(true);
}
```

Linux 호스트의 `extk-1.2/`에서 `demo`에 예제를 저장한 디렉터리 경로를 지정해주세요. 현재 헤더로 검사하면 두 대입문에서 삭제된 대입 연산자를 사용했다는 오류가 발생합니다.

```sh
demo=/path/to/example
g++ -std=c++17 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -fsyntax-only "$demo/copy.cpp"
```

위 표의 변경 전 동작을 재현하려면 초기 실험 이력에 `36224a9`가 남아 있어야 합니다. 그 이력이 있는 저장소에서만 다음 명령으로 당시 소스를 임시 디렉터리에 풀어 확인할 수 있습니다.

```sh
demo=/path/to/example
git archive 36224a9 libex2 | tar -x -C "$demo"
g++ -std=c++17 -O2 -I"$demo/libex2" -ffunction-sections -fdata-sections \
    "$demo/copy.cpp" "$demo/libex2/excallback.cpp" -Wl,--gc-sections -o "$demo/copy.bin"
"$demo/copy.bin"
```

### 7.7. 근거 자료와 이력 확인

커밋은 변경 범위와 복원 결과를 보여 줍니다. 취소 이유는 당시 설계 논의와 아래 검토 자료를 종합해 정리했습니다. 측정 파일은 저장소 밖에 보관한 당시 자료입니다.

| 자료 | 확인한 내용 |
| --- | --- |
| `extk-intrusive-listener-81fe94e.md`, `extk-listener-app-81fe94e.md` | 저장 방식 비교와 카운터 적용안 |
| `extk-dev-test-review-1cd683d.md`, 같은 이름의 ZIP 안 `results/abi.log`, `results/perf.csv` | 초기 적합성 평가, 바이너리 혼용 검사, 최초 측정 |
| `extk-invoke-cost-1cd683d.md`, 같은 이름의 ZIP 안 `results/baseline.csv`, `results/median.csv` | 호출 시간 재측정과 원인별 비교 |
| `extk-listener-registration-36224a9.md` | 복원 후 호출자 등록 대안 |

실험 당시의 안내서는 복원과 함께 삭제했습니다. 아래 해시는 초기 실험 당시의 값입니다. `81fe94e`부터 `36224a9`까지의 실험 커밋을 보관한 Linux 환경에서 `extk-1.2/`를 기준으로 다음 명령을 실행하면 작업 파일을 바꾸지 않고 확인할 수 있습니다. 마지막 명령은 두 커밋의 트리가 같으면 출력 없이 종료 코드 0을 반환합니다.

```sh
git log --reverse --oneline 81fe94e..36224a9
git show 1cd683d:extk-1.2/extk.api/intro/listener.md
git diff 81fe94e 4dd2e4c -- libex2/excu/excallback.h libex2/excu/excallback.cpp
git diff --exit-code 81fe94e 36224a9
```

[개발 노트 목록](README.md) · [앞 글](09_ExRender_With_ExImage_And_EXGL.md) · [다음 글](11_Window_Message_Thread_Design.md) · [이전 콜백 구조와 성능 평가](14_ExCallback_Structure_and_Performance.md)
