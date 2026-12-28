# [libex2-05] ExWidget 계층 트리 구조와 STL 컨테이너 성능 비교

[English](en/libex2-05.md)

[전체 목록](README.md) · 게시글 13 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=13) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-04.html) · [이전 글](libex2-04.md) · [다음 글](libex2-06.md)

## 개요

서로 겹친 버튼 A, B, C를 차례로 붙이면 C가 맨 앞에 보입니다. 이제 `A.toFront()`를 호출하면 A가 두 버튼을 덮습니다. 이때 [ExWidget](../../../libex2/exwidget.h)은 형제의 연결 순서를 바꿉니다. 버튼을 새로 만들거나 그림을 복사할 필요가 없습니다.

libex2는 각 위젯에 포인터를 두고 형제들을 **침입형(intrusive) 원형 이중 연결 리스트**로 묶습니다. 연결과 순회 방법을 살펴보고, 같은 트리를 `std::list`, `std::vector`, `std::set`, `std::map`으로 만들었을 때와 비교한 측정 결과를 정리합니다.

**핵심 요약**

- 형제가 원형 이중 연결 리스트로 묶여 있어 부모는 `childHead` 하나로 첫 자식과 마지막 자식을 모두 O(1)에 찾습니다.
- `toFront()` 같은 Z 순서 변경은 연결 순서만 바꾸며, 형제를 넣고 빼도 다른 위젯 포인터는 그대로 유효합니다.
- 286개 노드로 시험한 `ExWidget`의 세 순회 방식 중 재귀가 가장 빨랐습니다. 127,551개 노드로 비교한 전체 방식 중에서는 `std::vector`가 가장 빨랐습니다.

**목차**

1. [트리 구조](#1-트리-구조)
2. [연결과 분리](#2-연결과-분리)
3. [순회: 뒤에서 앞, 앞에서 뒤](#3-순회-뒤에서-앞-앞에서-뒤)
4. [API 정리](#4-api-정리)
5. [STL 컨테이너로 만든다면](#5-stl-컨테이너로-만든다면)
6. [측정 방법](#6-측정-방법)
7. [순회 성능](#7-순회-성능)
8. [Z 순서 변경과 부모 바꾸기](#8-z-순서-변경과-부모-바꾸기)
9. [장단점 정리](#9-장단점-정리)
10. [개선 여지와 주의할 점](#10-개선-여지와-주의할-점)

## 1. 트리 구조

[ExWidget의 연결 멤버](../../../libex2/exwidget.h)는 네 개입니다. `parent`는 부모, `childHead`는 첫 자식, `broNext`와 `broPrev`는 각각 화면 앞쪽과 뒤쪽의 이웃을 가리킵니다.

![부모 P의 첫 자식 A에서 B와 C를 거쳐 A로 돌아오는 두 방향의 형제 링크](img/libex2-05-01-sibling-ring.svg)

형제들은 **원형** 이중 연결 리스트를 이룹니다. 마지막 형제의 `broNext`는 첫 형제를, 첫 형제의 `broPrev`는 마지막 형제를 가리킵니다. 그래서 부모는 `childHead` 하나만 가지고도 마지막 자식을 O(1)에 찾습니다.

[공개 접근자](../../../libex2/exwidget.h)로 읽을 때는 목록의 경계에서 멈춥니다. 그림의 부모 P를 `parent`에 넘겨보면 됩니다.

```cpp
#include <ex2.h>
#include <cassert>

void checkSiblings(ExWidget& parent) {
    auto* a = parent.getChildHead();
    auto* c = parent.getChildTail();
    assert(a && c && a != c);
    assert(!a->getBroPrev() && !c->getBroNext());
    a->toFront();
    assert(parent.getChildTail() == a);
    assert(c->getBroNext() == a);
}
```

- 형제 목록의 **순서가 곧 Z 순서**입니다. 머리(head)가 화면 뒤쪽, 꼬리(tail)가 화면 앞쪽입니다.
- 모든 위젯이 연결 포인터 32바이트(64비트 기준)를 가집니다. 따로 할당하는 노드나 컨테이너는 없습니다.
- 자식이 하나뿐이면 `broNext`와 `broPrev`가 자기 자신을 가리킵니다.

## 2. 연결과 분리

[`attachTail()`](../../../libex2/exwidget.cpp)은 화면 맨 앞에, `attachHead()`는 맨 뒤에 자식을 붙입니다. 다른 부모로 옮길 때는 `unlinkParent()`가 이전 `ExWindow`에서 `vanish()`로 입력 상태와 다시 그릴 영역을 정리합니다. 이때 포커스 콜백이 위젯을 파기하거나 다른 곳으로 옮기면 기존 이동 절차를 중단합니다. 같은 부모에서 `toFront()`나 `toBack()`으로 순서만 바꾸면 입력 상태를 유지하면서 지나친 형제와 겹치는 영역을 검사합니다.

위 예제에서 A를 맨 앞으로 옮기면 순서가 B, C, A로 바뀝니다. [`unlinkParent()`](../../../libex2/exwidget.cpp)는 마지막 프레임에서 A와 B가 겹친 부분, A와 C가 겹친 부분을 합쳐 부모에게 갱신을 요청합니다. 이미 맨 앞인 A에 다시 `toFront()`를 호출하면 바로 돌아옵니다.

![panel을 분리할 때와 파기할 때 item의 부모와 수명에 생기는 차이](img/libex2-05-02-detach.svg)

`detachParent()`는 자손의 연결을 유지합니다. `detachAll()`은 자신과 부모의 연결을 포함해 하위 트리의 연결을 모두 끊습니다. 두 함수 모두 위젯을 파기하지 않습니다. 다음 예제에서는 분리한 패널을 나중에 파기하면 자식도 함께 파기되는지 확인합니다. `panel.detachAll()`을 먼저 호출하면 `item`은 더 이상 패널의 자손이 아니므로 따로 파기해야 합니다.

```cpp
#include <ex2.h>
#include <cassert>

int main() {
    ExWidget first, second, panel, item;
    first.init(nullptr, "first");
    second.init(nullptr, "second");
    panel.init(&first, "panel");
    item.init(&panel, "item");
    const auto life = item.lifetime();
    second.attachTail(&panel);
    assert(panel.getParent() == &second && item.getParent() == &panel);
    panel.detachParent();
    assert(!panel.getParent() && !life.expired());
    panel.destroy();
    assert(life.expired() && item.getParent() == nullptr);
    assert(panel.destroy() == 1U);
    first.destroy();
    second.destroy();
}
```

[`destroy()`](../../../libex2/exwidget.cpp)는 자손부터 `Ex_Destroyed`를 설정하고 수명을 무효화하며 트리에서 분리합니다. 하위 트리를 모두 분리한 뒤 `onWidgetDestroyed()`와 `Ex_CbDestroyed`를 호출하고 관리되는 연결을 정리합니다. `create()`로 만든 `Ex_FreeMemory` 위젯은 `ExApp::collect()`에서 해제합니다. 예제처럼 `init()`으로 직접 초기화한 객체의 메모리는 소유자가 관리합니다.

## 3. 순회: 뒤에서 앞, 앞에서 뒤

[렌더러](../../../libex2/exrender.cpp)는 두 방향 순회를 모두 씁니다([ExRender 글](libex2-04.md) 참고).

- **앞 → 뒤** 순서로 노출 영역과 불투명 영역을 한 번의 순회에서 계산합니다. 자식을 tail에서 head로 방문한 뒤 부모의 불투명 영역을 더합니다.
- **뒤 → 앞** 순서로 그립니다. 부모를 먼저 그리고 자식을 head에서 tail로 방문합니다.

순회 방법은 세 가지입니다.

![루트 P와 두 자식 A와 B, A의 자식 X와 Y를 순회할 때 next와 prev, 앞에서 뒤로 열거하는 콜백의 호출 순서](img/libex2-05-03-traversal.svg)

### 3.1 재귀 (ExRender가 쓰는 방식)

다음 함수는 가지를 건너뛰지 않을 때의 순서를 보여 줍니다. 그리기 순서에서는 자식보다 먼저, 불투명 영역을 합치는 순서에서는 자식 처리를 마치고 나서 현재 위젯을 방문합니다.

```cpp
#include <ex2.h>

void walk(ExWidget& w, bool frontFirst, void (*visit)(ExWidget&)) {
    if (frontFirst) {
        for (auto* c = w.getChildTail(); c; c = c->getBroPrev())
            walk(*c, true, visit);
        visit(w);
    } else {
        visit(w);
        for (auto* c = w.getChildHead(); c; c = c->getBroNext())
            walk(*c, false, visit);
    }
}
```

`getBroNext()`와 `getBroPrev()`는 원형 리스트가 한 바퀴 돌았는지를 부모의 head/tail과 비교해 판정하고, 끝이면 `nullptr`을 돌려줍니다.

### 3.2 반복자: next() / prev()

부모 포인터를 이용해 **스택 없이** 전위 순회와 그 역순을 할 수 있습니다.

그림에서 A의 하위 트리만 순회한다면 `A.last()`인 Y까지 방문합니다. `Y.next()`는 B이므로 부분 트리를 순회할 때는 마지막 위젯을 정해야 합니다. 이 경계를 넘으면 `next()`나 `prev()`는 다른 가지로 이동할 수 있습니다.

```cpp
#include <ex2.h>

int countSubtree(ExWidget& root, bool reverse) {
    ExWidget* const last = root.last();
    ExWidget* const end = reverse ? &root : last;
    int n = 0;
    for (ExWidget* w = reverse ? last : &root; w;
         w = reverse ? w->prev() : w->next()) {
        ++n;
        if (w == end) break;
    }
    return n;
}
```

[기존 호환용 API](../../../libex2/exwidget.h)인 `realize()`도 이 범위를 전위 순회하며 보이는 위젯 중 아직 처리하지 않은 위젯에 `Ex_Realized`를 설정한 뒤 `Ex_CbRealized`를 보냅니다. `unrealize()`는 역순으로 돌며 숨긴 위젯이라도 리얼라이즈된 상태라면 해제합니다. 두 함수 모두 시작 위젯이 이미 요청한 상태이면 1, 순회를 마치면 0을 반환합니다.

### 3.3 콜백 열거: enumBackToFront / enumFrontToBack

[`enumBackToFront()`와 `enumFrontToBack()`](../../../libex2/exwidget.cpp)는 위젯에 들어갈 때 `Ex_CbEnumEnter`, 나올 때 `Ex_CbEnumLeave`를 보냅니다. 두 함수 모두 부모에 먼저 들어가고 자식을 모두 처리한 뒤 부모에서 나옵니다. 형제를 방문하는 방향만 다릅니다. 따라서 `enumFrontToBack()`에서 `prev()`와 같은 순서를 얻으려면 **나올 때** 처리해주세요.

- 진입 콜백에서 `Ex_Discard`를 반환하면 자손과 그 위젯의 나가기 콜백을 모두 건너뜁니다.
- 진입이나 나가기 콜백에서 `Ex_Break`를 반환하면 그 위젯에서 순회를 중단합니다.
- 하위 트리 하나만 열거하려면 시작과 끝 인자로 같은 위젯을 넘겨주세요. 부모 포인터를 사용하므로 재귀 호출이 필요 없습니다.

진입 콜백에서 `subtype`을 한 번씩 늘리면 루트를 포함한 하위 트리의 위젯 수를 구할 수 있습니다. [콘솔 명령으로 위젯 수를 확인하는 예](appdemo-03.md#위젯-수-확인하기)에도 같은 방식이 쓰입니다.

```cpp
#include <ex2.h>

static uint32 onEnter(void*, const ExWidget*, ExCbInfo* info) {
    if (info->type == Ex_CbEnumEnter) ++info->subtype;
    return Ex_Continue;
}

int countByCallback(ExWidget& root) {
    ExCbInfo info(0U);
    ExCallback cb(&onEnter, static_cast<void*>(nullptr));
    ExWidget::enumBackToFront(&root, &root, cb, &info);
    return info.subtype;
}
```

## 4. API 정리

| 분류 | API | 복잡도 |
| --- | --- | --- |
| 연결 | `init(parent, …)`, `attachHead(child)`, `attachTail(child)` | 링크 변경 O(1), 이전 상태 정리 별도 |
| 분리 | `detachParent()`, `detachAll()` | 링크 변경 O(1). `detachAll()`은 매번 `last()`로 내려가므로 일자형 트리에서 최악 O(n²) |
| Z 순서 | `toFront()`, `toBack()` | 지나치는 형제 수와 영역 연산에 따라 달라짐 |
| 부모, 윈도우 | `getParent()`, `getWindow()` | O(1) / O(깊이) |
| 자식, 형제 | `getChildHead()`, `getChildTail()`, `getBroNext()`, `getBroPrev()` | O(1) |
| 전위 순회 | `next()`, `prev()`, `last()` | 한 단계 최악 O(깊이), 전체 순회 O(n) |
| 열거 | `enumBackToFront()`, `enumFrontToBack()` | O(n) |
| 좌표로 찾기 | `getPointOwner(pt)`, `getSelectable(pt)` | O(n) |
| 디버그 | `dumpBackToFront()`, `dumpFrontToBack()` | O(n) |

## 5. STL 컨테이너로 만든다면

같은 트리를 STL로 만들면 부모마다 자식 컨테이너를 하나씩 두게 됩니다. 비교 대상은 다음 네 가지입니다. 메모리는 64비트 환경의 예시이며 STL 구현과 빌드 옵션에 따라 달라집니다. 표의 연결 비용에는 `ExWindow`의 영역 계산과 포커스 처리를 포함하지 않았습니다.

| 구조 | 자식 보관 | 자기 자신 떼기 | 맨 앞으로 | 메모리 |
| --- | --- | --- | --- | --- |
| **ExWidget** (침입형) | 위젯 안의 링크 | 링크 변경 O(1) | 링크 변경 O(1) | 위젯당 링크 32B, 별도 노드 없음 |
| `std::list<W*>` | 리스트 노드 | 자기 iterator를 저장하면 O(1) | O(1) (`splice`) | 부모당 24B + 자식당 노드(힙) |
| `std::vector<W*>` | 연속 배열 | O(n) (찾기 + 지우기) | O(n) (`rotate`) | 부모당 24B + 자식당 8B, 재할당 |
| `std::set<W*, z순>` | 레드-블랙 트리, Z 순서 값을 키로 | iterator로 지우면 분할 상환 O(1) | O(log n) (지우고 새 키로 다시 넣기) | 부모당 48B + 자식당 RB 노드(힙) |
| `std::map<z, W*>` | 레드-블랙 트리 | iterator로 지우면 분할 상환 O(1) | O(log n) | 부모당 48B + 자식당 RB 노드(힙) |

set/map은 형제 순서를 정렬 키(Z 값)로 표현해야 합니다. 맨 앞으로 보낼 때마다 새 키(`++counter`)를 주면 언젠가 넘치고, 맨 뒤로 보내려면 반대 방향 키가 필요하므로 키를 다시 매기는 처리가 따로 있어야 합니다.

## 6. 측정 방법

- 7~8절의 시간은 노드 크기를 측정 당시 `ExWidget`과 같은 **536바이트**로 맞춘 결과입니다. 현재 헤더로 확인한 `sizeof(ExWidget)`은 x86-64 Linux, GCC 13.3, C++17, X11 디버그 구성에서 **592바이트**입니다.
- **ExWidget**은 libex2의 실제 클래스를 `-O2`로 빌드해 썼습니다. 여기에 **순수 침입형**을 하나 더 넣었습니다. ExWidget과 같은 4포인터 알고리즘에서 `vanish()` 같은 부수 처리만 뺀 것입니다.
- 트리는 두 가지입니다.
  - GUI 규모: 1 + 5 + 5×8 + 5×8×6 = 노드 286개 (캐시에 들어감), 2만 번 반복
  - 큰 트리: 1 + 50 + 50² + 50³ = 노드 127,551개 (캐시에 안 들어감), 5번 반복
- 순회는 뒤→앞(B2F, 전위 순회)과 그 정확한 역순인 앞→뒤(F2B)를 따로 쟀습니다.
- 환경: x86-64 Linux, GCC `-O2`, 3회 중 최솟값입니다. 실행마다 약 ±20%의 편차가 있어 **2배 이상 차이**를 중심으로 비교합니다.

## 7. 순회 성능

노드 하나를 방문하는 데 걸린 시간(ns)입니다.

![GUI 규모에서 ExWidget 재귀와 네 STL 컨테이너로 뒤에서 앞으로, 앞에서 뒤로 순회한 노드당 시간](img/libex2-05-04-traversal-times.svg)

| 구조 / 방법 | GUI 규모 B2F | GUI 규모 F2B | 큰 트리 B2F | 큰 트리 F2B |
| --- | --- | --- | --- | --- |
| ExWidget 재귀 (ExRender 방식) | 2.44 | 2.59 | 24.2 | 24.1 |
| ExWidget `next()` / `prev()` | 3.46 | 3.73 | 25.5 | 26.4 |
| ExWidget `enum*` (콜백) | 5.91 | 6.97 | 26.7 | 27.8 |
| 순수 침입형 재귀 | 2.10 | 2.16 | 18.2 | 19.4 |
| 순수 침입형 `seekNext` / `seekPrev` | 2.32 | 2.67 | 35.7 | 38.2 |
| `std::list` | 2.14 | 2.18 | 22.7 | 19.2 |
| `std::vector` | 2.14 | 2.19 | **15.6** | **16.6** |
| `std::set` (z 키) | 4.06 | **8.47** | 100.9 | 91.0 |
| `std::map` (z 키) | 4.70 | **8.21** | 84.0 | 84.6 |

### 방향에 따른 차이

- GUI 규모에서 **ExWidget 재귀 순회**는 노드당 뒤에서 앞으로 2.44ns, 앞에서 뒤로 2.59ns가 걸렸습니다. 첫 자식과 마지막 자식을 모두 O(1)에 찾고 각 방향의 형제 링크를 따라갑니다.
- `std::list`와 `std::vector`도 두 방향의 시간이 비슷했습니다.
- `std::set`은 4.06ns에서 8.47ns로, `std::map`은 4.70ns에서 8.21ns로 늘었습니다. 역방향 반복자가 원소를 참조할 때 기반 반복자의 복사본을 한 칸 뒤로 옮기는 동작이 비용에 영향을 줄 수 있습니다.

### 방법에 따른 차이 (ExWidget)

- GUI 규모에서 ExWidget의 세 가지 방법 중 **재귀**가 가장 빨랐습니다. [ExRender](../../../libex2/exrender.cpp)도 이 방식을 씁니다.
- [`next()`와 `prev()`](../../../libex2/exwidget.h)는 헤더에서 각각 [`seekNext()`와 `seekPrev()`](../../../libex2/exwidget.cpp)를 호출합니다. GUI 규모에서 재귀보다 약 40% 오래 걸렸지만 큰 트리에서는 차이가 작았습니다.
- **콜백 열거**는 GUI 규모에서 재귀의 약 2.4~2.7배 걸렸습니다. 진입과 나가기 두 시점에 동작을 지정할 수 있어 트리 출력에 편리합니다.
- 큰 트리에서 순수 침입형 `seekNext`와 `seekPrev`는 재귀보다 오래 걸렸습니다. 형제 목록의 끝을 확인할 때 부모의 `childHead`를 읽는 과정이 관련될 수 있지만 이 표만으로 캐시 미스의 영향을 확인하기는 어렵습니다.

### 큰 트리

큰 트리에서는 자식 포인터를 연속된 메모리에 저장하는 `std::vector`가 가장 빨랐습니다. 침입형과 list는 비슷하고, set/map의 시간은 vector의 약 5~6.5배였습니다.

## 8. Z 순서 변경과 부모 바꾸기

무작위로 고른 잎 위젯을 형제 중 맨 앞으로 보내거나(`toFront`), 다른 부모로 옮기는 연산을 100만 번 했을 때 연산 1회당 시간(ns)입니다.

| 구조 | GUI 규모 toFront (형제 6개) | GUI 규모 부모 바꾸기 | 큰 트리 toFront (형제 50개) | 큰 트리 부모 바꾸기 |
| --- | --- | --- | --- | --- |
| ExWidget | 18.7 | 22.4 | 272 | 274 |
| 순수 침입형 | 19.2 | 22.1 | 224 | 247 |
| `std::list` | **13.8** | **18.0** | 231 | 324 |
| `std::vector` | 29.9 | 43.8 | 551 | 623 |
| `std::set` (z 키) | 70.1 | 105.4 | 2087 | 3004 |
| `std::map` (z 키) | 75.3 | 100.3 | 1521 | 2277 |

- 측정 당시에는 침입형과 `std::list`가 비슷했습니다. 두 구조 모두 위치를 알고 있을 때 링크를 일정한 횟수만큼 바꿉니다.
- **`std::vector`**는 ExWidget에 비해 약 1.6~2.3배 걸렸습니다. 자기 위치를 찾고 뒤를 당기는 O(n) 작업이 있습니다.
- **`std::set`과 `std::map`**은 ExWidget에 비해 약 3.7~11배 걸렸습니다. 맨 앞으로 보내려면 지우고(노드 해제) 새 키로 다시 넣어야(노드 할당, O(log n) 비교, 균형 맞추기) 합니다. 이 구현에서 set은 비교할 때 다른 위젯 객체의 Z 값을 읽습니다.
- 현재 `ExWidget`에서는 다시 그릴 영역과 입력 상태도 처리합니다. 실제 화면에서의 부모 변경 비용은 가려진 면적과 포커스 상태에 따라서도 달라집니다.

## 9. 장단점 정리

### 장점

1. **형제 목록에 별도 노드가 필요 없습니다.** 위젯에 들어 있는 링크를 사용합니다.
2. **연결 위치를 바로 찾습니다.** 위젯 포인터만으로 이웃에 접근합니다. 영역 계산이나 파기할 위젯 목록에는 추가 메모리가 들 수 있습니다.
3. **양방향 접근이 대칭입니다.** 첫 자식과 마지막 자식을 모두 O(1)에 찾습니다.
4. **재귀 없이 순회할 수 있습니다.** `next()`/`prev()`와 `enum*`가 추가 메모리 O(1)로 깊은 트리도 순회합니다.
5. **포인터가 무효화되지 않습니다.** 형제를 넣고 빼도 다른 위젯 포인터는 그대로 유효합니다.

### 단점

1. **큰 트리 순회는 vector보다 느립니다.** 큰 위젯 객체를 하나씩 건너뛰며 읽으므로 캐시 효율이 낮습니다.
2. **자식 수나 n번째 자식을 바로 얻을 수 없습니다.** 목록이나 그리드처럼 인덱스로 접근하는 위젯에서는 불리합니다.
3. **연결 상태를 직접 관리합니다.** 원형 리스트의 끝을 부모의 head와 비교해 판정하므로 실수하기 쉽습니다.
4. **표준 반복자를 따로 준비해야 합니다.** `next()`만으로는 `std::find_if`에 전달할 반복자 범위를 만들 수 없습니다.
5. **잎 위젯도 링크를 가집니다.** 64비트에서 32바이트이며 당시 측정한 객체 크기의 약 6%입니다.

> 화면 성능을 비교할 때는 트리만 순회하는 시간과 영역 계산, 콜백, 실제 그리기 시간을 구분해 측정해주세요.

## 10. 개선 여지와 주의할 점

| 항목 | 내용 |
| --- | --- |
| `next()`/`prev()` 인라인 | `seekNext()`/`seekPrev()`를 헤더로 옮기면 재귀 방식에 가까운 속도가 나올 것으로 예상합니다. (측정하지 않음) |
| `detachParent()` 비용 | 숨긴 직후에도 이전 화면의 영역을 복구해야 할 수 있습니다. 분리할 때 `vanish()` 처리를 임의로 생략하지 말아주세요. |
| 조상 탐색 | `getWindow()`, `isVisible()`, `getBox()`는 매번 조상을 따라 올라갑니다(O(깊이)). 자주 부르는 곳에서는 결과를 캐시하는 것이 효과적입니다. |
| 루트에서 형제 조회 | 부모가 없으면 `getBroNext()`와 `getBroPrev()` 모두 `nullptr`을 반환합니다. |
| 순회 중 수정 | 콜백에서 다른 위젯까지 파기할 수 있습니다. 가능하면 순회를 끝낸 뒤 변경하고, 보관한 대상은 `lifetime()`으로 유효성을 확인해주세요. |

## 마치며

형제를 원형 이중 연결 리스트로 묶으면 Z 순서나 부모를 바꿔도 살아 있는 위젯의 주소가 유지됩니다. 이번 시험에서 노드 127,551개를 순회하는 데 걸린 시간은 `std::vector`가 가장 짧았습니다. 실제 화면에서는 순회와 영역 계산, 그리기에 걸리는 시간을 나눠 비교하면 됩니다.

다음 글에서는 이 라이브러리와 예제를 만드는 mkcore 빌드 시스템을 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/exwidget.h`, `exwidget.cpp`)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [[libex2-04] ExRender의 영역 기반 컬링과 Opaque/Transparent 그리기 최적화](libex2-04.md)
- 라이선스: GPL-2.0+
