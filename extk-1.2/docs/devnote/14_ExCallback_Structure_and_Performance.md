# ExCallback 구조와 성능 평가

[English](en/14_ExCallback_Structure_and_Performance.md)

[개발 노트 목록](README.md) · [ExCallback API](../refdoc/ko/api/ExCallback.md) · [ExLink API](../refdoc/ko/api/ExLink.md) · [측정 코드](callback/probe.cpp) · [측정 기록](callback/results.txt)

2026-12-24 · `dev-test`의 `534132c` 기준 · Linux x86-64 호스트에서 측정했습니다. 본문과 측정 코드는 당시의 `connect()`와 `ExConnection`을 사용합니다. 현재는 [ExWidget::link()](../refdoc/ko/api/ExWidget.md#link)와 [ExLink](../refdoc/ko/api/ExLink.md)를 사용합니다. 소스 링크는 같은 역할을 맡는 현재 코드를 가리킵니다. 구현과 비용이 어떻게 달라졌는지는 [침입형 리스트와 고정 풀 설계](10_ExListenerList_Intrusive_List_Review.md)에서 확인하면 됩니다.

> **현재 API와의 차이** · 이 글의 `connect()`, `ExConnection`과 성능 수치는 침입형 목록을 적용하기 전의 기록입니다. 현재는 [ExWidget::link()](../refdoc/ko/api/ExWidget.md#link)와 [ExLink](../refdoc/ko/api/ExLink.md)를 사용합니다. 직접 등록과 풀 복사의 비용은 [고정 풀 측정](10_ExListenerList_Intrusive_List_Review.md#6-등록과-호출-비용)에서 확인하면 됩니다. 3.3절의 실행 예제는 현재 API에 맞췄습니다.

`appdemo2`의 설정 팝업에서 **저장** 버튼을 한 번 클릭해도 `WgtSettings::onActivate()`는 여러 번 실행됩니다. 버튼을 누를 때와 놓을 때도 같은 함수가 호출됩니다. 설정은 클릭이 확정될 때 한 번만 승인합니다. 이 버튼을 예로 들어 콜백 등록부터 호출까지의 흐름과 송신자 또는 수신자가 먼저 사라졌을 때의 해제 절차를 살펴봅니다.

**평가 결론** — 수신자가 먼저 사라질 수 있는 위젯에는 당시의 수명 관리 API인 `connect()`를 권했습니다. 측정 호스트에서 같은 수신자에 연결을 추가할 때 `connect()`는 `addListener()`보다 한 건당 88 B를 더 요청했습니다. 두 방식 모두 같은 코드로 콜백을 실행했습니다. [호스트 측정](#62-호출-시간과-분포)에서 리스너 한 개를 호출한 시간은 `connect()`가 10.52 ns, `addListener()`가 10.49 ns로 차이가 측정 변동 범위 안에 있었습니다. 당시에는 수명 관리와 중첩 호출 규칙을 유지하면서 함수 포인터를 변환해 호출하는 방식의 이식성을 우선 검토하자고 제안했습니다.

---
## 목차

- [1. 적용 범위와 선택 기준](#1-적용-범위와-선택-기준)
    - [1.1. 설정 버튼에서 확인할 동작](#11-설정-버튼에서-확인할-동작)
    - [1.2. 등록 방법과 수명](#12-등록-방법과-수명)
- [2. ExCallback과 연결 구조](#2-excallback과-연결-구조)
    - [2.1. 콜백 값과 등록 항목](#21-콜백-값과-등록-항목)
    - [2.2. connect와 소유 관계](#22-connect와-소유-관계)
    - [2.3. 명시적 해제와 자동 해제](#23-명시적-해제와-자동-해제)
- [3. Ex_CbActivate 호출 과정](#3-ex_cbactivate-호출-과정)
    - [3.1. 포인터 입력과 클릭 판정](#31-포인터-입력과-클릭-판정)
    - [3.2. 리스너 선택과 멤버 함수 호출](#32-리스너-선택과-멤버-함수-호출)
    - [3.3. 직접 호출과 키보드 입력](#33-직접-호출과-키보드-입력)
- [4. 실행 순서와 중첩 호출](#4-실행-순서와-중첩-호출)
    - [4.1. 우선순위와 반환값](#41-우선순위와-반환값)
    - [4.2. 순회 중 등록과 해제](#42-순회-중-등록과-해제)
- [5. 콜백 시스템 비교](#5-콜백-시스템-비교)
    - [5.1. QNX Photon과 Qt 6](#51-qnx-photon과-qt-6)
    - [5.2. 타입 검사와 이식성](#52-타입-검사와-이식성)
    - [5.3. 상위 위젯과 스레드 간 전달](#53-상위-위젯과-스레드-간-전달)
- [6. 호출 시간과 메모리 측정](#6-호출-시간과-메모리-측정)
    - [6.1. 실험 조건과 집계 방법](#61-실험-조건과-집계-방법)
    - [6.2. 호출 시간과 분포](#62-호출-시간과-분포)
    - [6.3. 객체 크기와 동적 할당](#63-객체-크기와-동적-할당)
    - [6.4. 목록 길이와 시간 복잡도](#64-목록-길이와-시간-복잡도)
- [7. 재현과 회귀 검사](#7-재현과-회귀-검사)
    - [7.1. 호스트에서 측정하기](#71-호스트에서-측정하기)
    - [7.2. 수명과 재진입 시험](#72-수명과-재진입-시험)
    - [7.3. 기존 회귀 검사와 검증 범위](#73-기존-회귀-검사와-검증-범위)
- [8. 종합 평가와 개선 순서](#8-종합-평가와-개선-순서)
    - [8.1. 항목별 평가](#81-항목별-평가)
    - [8.2. 개선 우선순위](#82-개선-우선순위)

---
## 1. 적용 범위와 선택 기준

### 1.1. 설정 버튼에서 확인할 동작

`appdemo2`에서 설정 팝업을 열고 아래 순서대로 조작하면 [등록한 함수](../../appdemo2/src/view/wgtsettings.cpp#L134-L154)가 어느 단계에서 동작을 결정하는지 구분할 수 있습니다.

| 조작 | 예상 결과 | 확인할 코드 |
| --- | --- | --- |
| 저장 버튼을 누른 채 유지합니다. | 눌린 상태가 표시됩니다. 반복 통지가 와도 승인하지 않습니다. | [버튼 그리기](../../appdemo2/src/view/drawing.cpp#L363-L407) · [반복 통지](../../libex2/extk/exwindow.cpp#L733-L745) |
| 누른 채 버튼 밖의 빈 곳으로 옮겨 놓습니다. | 눌린 상태가 풀리고 설정 팝업은 열린 채로 남습니다. | [해제 좌표와 취소 검사](../../libex2/extk/exwproc.cpp#L287-L314) |
| 저장 버튼 위에서 눌렀다가 같은 버튼 위에서 놓습니다. | 활성 상태인 팝업이 `accept()`를 호출합니다. | [WgtSettings::onActivate()](../../appdemo2/src/view/wgtsettings.cpp#L89-L101) |
| 팝업을 다시 열고 저장 버튼에 포커스를 둔 뒤 Space를 누릅니다. | 포인터 누름과 해제 없이도 같은 승인 코드가 실행됩니다. | [키 처리](../../appdemo2/src/view/wgtsettings.cpp#L110-L124) · [포커스된 위젯 활성화](../../libex2/extk/exfocus.cpp#L100-L110) |

측정 당시 `WgtSettings::init()`은 각 버튼에 `connect()`로 활성화 콜백을 등록했습니다. 현재는 `WgtSettings::onActivate()`를 호출하는 콜백 `activate`를 만들고 각 버튼에 `tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)`로 등록합니다. 여섯 버튼이 같은 함수를 사용하므로 수신자는 `widget`으로 어느 버튼인지, `info->type`으로 어느 입력 단계인지 구분합니다. [설정 저장을 결정하는 코드](../../appdemo2/src/view/wgtsettings.cpp#L89-L101)는 팝업이 활성 상태인지도 검사합니다.

위 표는 앱의 소스에서 확인할 수 있는 동작입니다. [6장의 성능 측정](#6-호출-시간과-메모리-측정)은 화면 표시와 장치 입력을 제외하고 `ExWidget::invokeListener()`를 직접 호출합니다.

### 1.2. 등록 방법과 수명

| 필요한 동작 | 선택할 API | 해제와 사용 범위 |
| --- | --- | --- |
| 버튼과 수신자가 서로 다른 시점에 사라질 수 있습니다. | [ExWidget::connect()](../refdoc/ko/api/ExWidget.md#link) | 수신자 수명에 연결합니다. 중간에 등록 한 건만 끊으려면 반환된 `ExConnection`을 보관합니다. |
| 멤버 함수의 수신자가 위젯이 아닌 일반 객체입니다. | `connect(life.weak(), receiver, method, type)` | 수신자가 [ExLifetime](../refdoc/ko/api/ExLife.md)을 소유합니다. 명시적으로 넘긴 토큰은 수신자가 유효한 동안에만 살아 있어야 합니다. |
| 등록과 수명을 직접 관리할 수 있거나 일반 함수와 데이터를 함께 전달합니다. | [ExWidget::addListener()](../refdoc/ko/api/ExWidget.md#addlistener) | 수신자나 데이터가 먼저 사라질 수 있다면 유효한 동안에 등록을 직접 제거합니다. |
| 일반 위젯 없이 타입별 콜백을 모읍니다. | [ExListenerList](../refdoc/ko/api/ExCallback.md#exlistenerlist) | 독립 목록의 `add()`와 `remove()`를 사용합니다. 위젯의 수명 추적 기능과 구분합니다. |
| 타이머가 수신자보다 오래 남을 수 있습니다. | [ExTimer::initBound()](../../libex2/excu/extimer.h#L128-L143) | 수명 만료 시 [타이머의 `fini()`](../../libex2/excu/extimer.cpp#L319-L345)를 호출합니다. |

`connect()`와 `addListener()`가 같은 목록에 섞일 수 있다는 점에 주의합니다. [위젯의 `removeListener(type, prio)`](../../libex2/extk/exwidget.h#L377-L379)는 관리 여부와 관계없이 타입과 우선순위가 일치하는 첫 항목 한 건을 제거합니다. 같은 조건으로 여러 건을 등록한 뒤 특정 연결만 바꾸려면 그 연결의 `disconnect()`를 호출합니다.

---
## 2. ExCallback과 연결 구조

### 2.1. 콜백 값과 등록 항목

`ExWidget`의 `Listener`는 `ExCallback`을 상속하고, `ExCallback`은 `ExPolyFunc<uint32, const void*, const void*>`를 상속합니다. 각 단계가 보관하는 정보와 용도가 다릅니다.

| 구성 요소 | 저장하는 정보 | 사용하는 시점 |
| --- | --- | --- |
| [ExPolyFunc](../../libex2/excu/excallback.h#L65-L144) | `data`, `func` 또는 `vfunc`, 빌드에 따라 `invoker` | 일반 함수와 멤버 함수의 호출 방식을 정합니다. |
| [ExCallback](../../libex2/excu/excallback.h#L320-L369) | 수신자와 멤버 함수 또는 일반 함수와 데이터로 위 필드를 초기화합니다. | 함수의 두 인자와 `uint32` 반환값을 공통 형식으로 다룹니다. |
| [ExWidget::Listener](../../libex2/extk/exwidget.h#L323-L324) | `type`, `prio`, `flag`, `mask`, `binding` | 같은 함수를 두 번 등록해도 각 항목의 우선순위, 제거 여부, 연결을 따로 관리합니다. 현재 순회에서는 `mask`를 읽지 않습니다. |
| [ExWidget::ListenerList](../../libex2/extk/exwidget.h#L323-L324) | `std::list<Listener>`, `influx`, `change` | 송신 위젯 하나의 등록 순서와 중첩 호출 상태를 관리합니다. |

예를 들어 `button.connect(&panel, &Panel::onButton, Ex_CbActivate)`에서 `data`는 `&panel`을, `func`는 변환한 멤버 함수 포인터를 담습니다. `&button`과 이벤트 정보는 이벤트가 올 때 송신자가 넘깁니다. `ExCallback`을 복사해도 `panel`의 수명은 늘어나지 않습니다.

### 2.2. connect와 소유 관계

![송신자의 Listener가 Link를 소유하고 수신자의 ExLifetime이 State를 소유합니다. State 안의 핸들과 사용자가 보관한 핸들은 같은 Link를 약하게 참조합니다.](img/14-01-connection-ownership.svg)

[도식 원본](img/14-01-connection-ownership.svg)

[ExWidget::connect()](../../libex2/extk/exwidget.h#L330-L353)와 [ExConnection::bind()](../../libex2/excu/exlink.cpp#L45-L57)를 호출 순서대로 보면 수명 관리에 필요한 비용이 언제 발생하는지 알 수 있습니다.

1. 토큰을 생략하면 `receiver->lifetime()`을 사용합니다. [ExLifetime::weak()](../../libex2/excu/exlink.cpp#L23-L30)는 수명 상태가 없을 때만 `State`를 만듭니다. 한 수신자에 여러 송신자가 연결돼도 같은 수명 상태를 공유할 수 있습니다.
2. 송신자가 `Ex_Destroyed` 상태이거나 수신자 또는 메서드가 `nullptr`이면 빈 핸들을 반환합니다. 만료된 토큰도 `bind()`에서 걸러지므로 리스너가 남지 않습니다.
3. `Listener`에 콜백, 타입, 우선순위를 넣고 `Link`를 만듭니다. `Link::context`는 송신자의 `listenerList`를 가리키고 `remove`는 이 목록에서 지정한 연결을 제거하는 함수입니다.
4. 수신자의 `State::connections`에 약한 핸들 하나를 추가합니다. `Link::position`에 그 항목의 반복자를 보관하고 `receiver`에는 `State`의 약한 참조를 둡니다.
5. 송신자의 목록에 `Listener`를 삽입하고 호출자에게 같은 `Link`를 가리키는 `ExConnection`을 돌려줍니다. 등록을 유지하는 강한 참조는 `Listener::binding`에 남습니다.

핸들을 버려도 등록은 유지됩니다. 핸들을 복사하면 하나의 등록을 공유하며 어느 복사본에서든 해제할 수 있습니다. 같은 함수로 `connect()`를 다시 호출하면 별도의 등록이 생깁니다. 이전 연결이 필요 없다면 핸들을 덮어쓰기 전에 `disconnect()`로 끊습니다.

### 2.3. 명시적 해제와 자동 해제

[ExConnection::connected()](../../libex2/excu/exlink.cpp#L59-L62)는 `Link`가 남아 있고 `context`가 유효하며 수신자 토큰이 만료되지 않았는지 확인합니다. 순회 도중 등록한 항목도 이 세 조건을 만족하면 `true`입니다. 실제 호출을 시작하는 시점은 [4.2절](#42-순회-중-등록과-해제)의 규칙을 따릅니다.

| 해제 계기 | 처리 순서와 결과 |
| --- | --- |
| [핸들의 `disconnect()`](../../libex2/excu/exlink.cpp#L64-L73) | `link.lock()`으로 호출 동안 `Link`를 유지합니다. `context`를 먼저 비워 중복 해제를 막은 뒤 저장해 둔 `remove`를 호출합니다. 처음 성공하면 `true`, 빈 핸들이거나 이미 끊겼으면 `false`입니다. |
| [송신자 목록에서 제거](../../libex2/excu/excallback.h#L756-L766) | `binding.get()`이 지정한 `Link`의 주소와 같은 항목을 찾습니다. 순회 중이면 `binding`을 놓고 `fRemoved`를 표시합니다. 순회 밖에서는 항목을 바로 지웁니다. |
| [마지막 강한 참조 소멸](../../libex2/excu/exlink.cpp#L32-L43) | `~Link()`가 `receiver.lock()`으로 수신자의 `State`를 얻으면 저장한 `position`으로 연결 목록의 한 항목을 지웁니다. 다른 복사본의 `connected()`도 `false`입니다. |
| [수신자의 수명 만료](../../libex2/excu/exlink.cpp#L11-L21) | `invalidate()` 또는 `ExLifetime` 소멸로 마지막 강한 참조가 사라지면 `~State()`가 등록된 핸들을 순회하며 해제합니다. 이때 `~Link()`는 이미 소멸 중인 `State`의 강한 참조를 얻지 못하므로 순회 중인 목록을 다시 지우지 않습니다. |

**위젯 하나가 송신자이면서 수신자일 때는 순서가 중요합니다.** [ExWidget::destroy()](../../libex2/extk/exwidget.cpp#L383-L442)는 파괴할 하위 트리의 위젯들에 `Ex_Destroyed`를 설정하고 수명을 무효화합니다. 그다음 각 위젯에서 `onWidgetDestroyed()`와 `Ex_CbDestroyed` 통지를 마치고 `listenerList.disconnect(nullptr)`로 남은 관리 연결을 일괄 정리합니다.

따라서 위젯이 자기 자신을 수신자로 연결한 등록은 파괴 통지 전에 이미 끊어집니다. 하위 트리 밖에서 살아 있는 관찰자는 통지를 받을 수 있습니다. `disconnect(nullptr)`는 `binding`이 없는 일반 리스너를 건너뜁니다. 명시적 `destroy()` 없이 C++ 객체가 소멸할 때도 [위젯 소멸자](../../libex2/extk/exwidget.cpp#L151-L153)가 수명을 무효화하고 멤버 목록이 소멸하면서 등록을 정리합니다. 같은 주소에서 위젯을 다시 초기화해도 이전 토큰과 연결은 되살아나지 않습니다.

---
## 3. Ex_CbActivate 호출 과정

### 3.1. 포인터 입력과 클릭 판정

`Ex_CbActivate`에는 두 가지 의미가 있습니다. 등록할 때는 **호출할 리스너를 고르는 타입**이고, 콜백 안에서 `info->type`의 값으로 받으면 **최종 활성화 단계**를 뜻합니다. [윈도우 메시지 처리기](../../libex2/extk/exwproc.cpp#L452-L470)는 필터에서 메시지를 소비하지 않으면 `procWndEvent()`를 호출합니다. 이 함수에서 `invokeListener()`에 넘기는 첫 번째 인자와 `info->type`을 따로 보면 동작이 분명해집니다.

![한 리스너에 누름과 해제가 차례로 전달됩니다. 같은 위젯에서 해제하고 입력이 취소되지 않은 경우에만 최종 활성화가 전달됩니다.](img/14-02-activation.svg)

[도식 원본](img/14-02-activation.svg)

| 입력 | `invokeListener()`의 첫 인자 | `info->type` | 처리 내용 |
| --- | --- | --- | --- |
| 포인터 진입·이탈 | `Ex_CbActivate` | `Ex_CbPtrEnter`, `Ex_CbPtrLeave` | [이전 위젯과 새 위젯](../../libex2/extk/exwproc.cpp#L34-L59)의 진입 상태를 바꿉니다. |
| 이동 | `Ex_CbActivate` | `Ex_CbPtrMove` | [캡처 또는 좌표로 찾은 위젯](../../libex2/extk/exwproc.cpp#L181-L208)에 전달합니다. |
| 누름 | `Ex_CbActivate` | `Ex_CbButPress` | [누른 위젯을 기록](../../libex2/extk/exwproc.cpp#L240-L261)하고 `Ex_ButPressed`를 설정합니다. 콜백 후에도 대상이 유지되면 반복 타이머를 시작합니다. |
| 반복 | `Ex_CbActivate` | `Ex_CbButRepeat` | [누른 위젯과 포인터가 들어간 위젯이 같을 때](../../libex2/extk/exwindow.cpp#L733-L745) 반복 횟수를 `subtype`에 넣습니다. |
| 해제 | `Ex_CbActivate` | `Ex_CbButRelease` | [반복을 멈추고](../../libex2/extk/exwproc.cpp#L287-L306) 처음 누른 위젯의 `Ex_ButPressed`를 지운 뒤 그 위젯에 알립니다. |
| 최종 활성화 | `Ex_CbActivate` | `Ex_CbActivate` | [해제 조건을 통과하면](../../libex2/extk/exwproc.cpp#L307-L314) `subtype`에 누적 반복 횟수를 담아 한 번 더 호출합니다. |

해제 콜백이 누른 대상을 바꿀 수도 있습니다. 그래서 해제 처리에서 돌아온 뒤에도 누른 대상이 유지됐는지 확인하고, 해제 위치의 `getSelectable(pt)` 결과와 비교합니다. 두 대상이 같은 유효한 위젯이고 메시지에 `Ex_PtrCancelled`가 없을 때만 최종 활성화를 보냅니다. 취소된 해제는 버튼 안의 좌표를 담고 있어도 클릭으로 세지 않습니다.

### 3.2. 리스너 선택과 멤버 함수 호출

예를 들어 `Panel`의 `onButton(ExWidget*, ExCbInfo*)`을 버튼에 연결했다고 가정합니다. 최종 활성화 한 번이 수신자까지 도달하는 순서는 다음과 같습니다.

1. [ExWidget::invokeListener()](../../libex2/extk/exwidget.h#L380-L387)가 `listenerList.invoke(exWatchDisp, type, this, cbinfo)`를 호출합니다. 이 시점의 `this`는 송신자인 `&button`입니다.
2. [ExWidget::ListenerList::invoke()](../../libex2/excu/excallback.cpp#L259-L279)가 다음 반복자를 먼저 확보합니다. `fRemoved` 또는 `fHoldOff`가 있거나 `cb.type != type`이면 건너뜁니다. 여기서 비교하는 값은 `invokeListener()`의 첫 인자입니다.
3. `r = cb(object, cbinfo)`가 [ExPolyFunc::operator()](../../libex2/excu/excallback.h#L306-L317)를 호출합니다. Linux x86-64 GCC 구성에서는 [`invoker`가 가리키는 `thisfunc`](../../libex2/excu/excallback.h#L94-L108)가 저장된 객체와 멤버 함수 포인터를 사용합니다. 일반 함수는 `funcptr`를 거칩니다. i.MX8 대상 보드 빌드의 호출 경로는 [5.2절](#52-타입-검사와-이식성)에서 확인하면 됩니다.
4. 원래 타입으로 표현하면 `panel.onButton(&button, cbinfo)`에 해당합니다. 멤버 함수 안의 `this`는 수신자 `&panel`이고 첫 인자는 송신자 `&button`입니다. 호출이 끝나면 반환값으로 다음 항목을 계속 실행할지 정합니다.

**반복 호출 경로에는 `ExConnection::connected()` 검사나 `weak_ptr::lock()`이 없습니다.** `addListener()`와 `connect()`가 같은 목록에서 같은 함수 호출 코드를 사용합니다. 수명 만료 시 리스너를 제거하거나 삭제 표시를 해 두기 때문에 순회 시 플래그 검사로 걸러낼 수 있습니다. 이 동작은 등록, 호출, 해제와 수명 무효화를 [소유자의 이벤트 루프에서 처리하는 조건](../../libex2/excu/exlink.h#L15-L30)에 의존합니다.

### 3.3. 직접 호출과 키보드 입력

이 절의 C++17 예제는 현재 API인 `link()`, `linked()`, `unlink()`를 사용합니다. 입력 장치 없이 누름, 해제, 최종 활성화를 차례로 전달합니다. 리스너가 세 번 실행돼도 클릭 횟수는 한 번만 늘어납니다. 복사한 핸들로 연결을 끊은 뒤에는 두 횟수 모두 그대로입니다.

```cpp
#include <extk2.h>
#include <cassert>

struct Panel : ExWidget {
    int calls = 0;
    int clicks = 0;

    uint32 onButton(ExWidget*, ExCbInfo* info) {
        ++calls;
        if (info->type == Ex_CbActivate) ++clicks;
        return Ex_Continue;
    }
};

int main() {
    ExWidget button;
    Panel panel;
    button.init(nullptr);
    panel.init(nullptr);

    const auto link = button.link(&panel, &Panel::onButton, Ex_CbActivate);
    const auto copy = link;
    ExCbInfo info(Ex_CbButPress);
    button.invokeListener(Ex_CbActivate, &info);
    button.invokeListener(Ex_CbActivate, info.set(Ex_CbButRelease, 0U));
    button.invokeListener(Ex_CbActivate);
    assert(panel.calls == 3 && panel.clicks == 1);

    const bool removed = copy.unlink();
    assert(removed && !link.linked());
    button.invokeListener(Ex_CbActivate);
    assert(panel.calls == 3 && panel.clicks == 1);
    panel.destroy();
    button.destroy();
}
```

인자를 하나만 주면 `invokeListener(type)`이 [`ExCbInfo(type)`](../../libex2/excu/excallback.h#L22-L43)을 만듭니다. `subtype`은 0이고 `exmsg`와 `data`는 `nullptr`입니다. 위 예제는 좌표 판정이나 눌림 상태 변경 없이 리스너를 호출합니다. 실제 입력 메시지를 읽는 콜백에서는 먼저 `info->exmsg`를 확인하고, 호출이 끝난 후에도 쓸 값은 별도로 복사합니다.

[ExDialog::onKeyDown()](../../libex2/exux/exdialog.cpp#L349-L374)은 Enter나 Space를 받으면 [ExFocusScope::activate()](../../libex2/extk/exfocus.cpp#L100-L110)로 활성화할 수 있는 포커스 대상에 최종 단계만 전달합니다. 이때 `exmsg`는 키 메시지를 가리킵니다. Enter에서 포커스 대상을 활성화할 수 없으면 기본 버튼도 시도합니다. 클릭 처리에 포인터 누름 이력을 필수 조건으로 넣으면 이 경로가 막힙니다.

---
## 4. 실행 순서와 중첩 호출

### 4.1. 우선순위와 반환값

[insertCallback()](../../libex2/excu/excallback.cpp#L189-L208)은 새 값보다 작은 `prio`를 가진 항목만 지나쳐 삽입합니다. 범위는 0~255, 기본값은 5입니다. 작은 값부터 실행되며 같은 값이면 최근 등록이 먼저입니다. 예를 들어 A(5), B(3), C(5) 순서로 등록하면 B → C → A 순서로 호출됩니다.

설정 팝업에서는 기본 우선순위로 화면 콜백을 등록한 뒤 테마와 언어 버튼을 그룹에 추가합니다. [그룹 연결](../../libex2/exux/exbutton.h#L29-L39)의 우선순위는 3이므로 [그룹의 선택 처리](../../libex2/exux/exbuttongroup.cpp#L88-L99)가 화면 콜백보다 먼저 실행됩니다. 그룹은 `isEnabled()`가 참일 때만 선택을 바꿉니다. [ExButton](../../libex2/exux/exbutton.h#L11-L27)은 비활성 상태에서도 입력 통지를 받을 수 있으므로 명령 실행 전에 `isEnabled()`를 확인해주세요.

| [반환값](../../libex2/excu/extypes.h#L58-L74) | 값 | [위젯 리스너에서의 효과](../../libex2/excu/excallback.cpp#L259-L279) |
| --- | ---: | --- |
| `Ex_Continue` | `0x00` | 다음 리스너로 진행합니다. |
| `Ex_Remove` | `0x01` | 현재 등록의 연결을 놓고 삭제를 표시한 뒤 다음 항목으로 진행합니다. |
| `Ex_Break` | `0x02` | 현재 목록의 나머지 호출을 중단하고 등록은 유지합니다. |
| `Ex_End` | `0x03` | `Ex_Remove`와 `Ex_Break`를 함께 적용합니다. |
| `Ex_Halt` | `0x80` | 일반 제거 처리보다 먼저 검사합니다. 담당 `ExWatch`가 있으면 종료 상태를 설정하고 순회를 끝냅니다. 없으면 `Ex_End` 비트를 더해 반환합니다. |

`Ex_Break`의 영향 범위는 호출자가 반환값을 어떻게 처리하는지에 달려 있습니다. [윈도우 필터](../../libex2/extk/exwproc.cpp#L456-L466)에서 반환하면 기본 처리와 핸들러를 건너뜁니다. [버튼 해제](../../libex2/extk/exwproc.cpp#L296-L310)에서는 리스너의 반환값을 버리므로 `Ex_CbButRelease`에서 `Ex_Break`를 반환해도 이어지는 최종 활성화까지 취소되지는 않습니다.

### 4.2. 순회 중 등록과 해제

[InvocationGuard](../../libex2/excu/excallback.h#L682-L698)는 같은 목록에 들어올 때마다 `influx`를 늘리고 나올 때 줄입니다. `change`는 목록 정리가 필요한지 기록합니다. 다음 예는 같은 목록의 A가 실행 중에 자신의 연결과 다음 항목 B를 끊고 D를 추가한 뒤 한 번 더 호출하는 경우입니다. 원래 항목 C는 `Ex_Continue`를 반환한다고 가정합니다.

| 단계 | `influx` | 목록 상태와 실행 결과 |
| --- | ---: | --- |
| 바깥 호출이 A를 실행합니다. | 1 | A, B, C 순서입니다. 이미 다음 항목 B를 가리키는 반복자를 확보했습니다. |
| A가 자신과 B를 끊고 D를 등록합니다. | 1 | A와 B에 `fRemoved`, D에 `fHoldOff`가 설정됩니다. 현재 실행 중인 A는 계속됩니다. |
| A가 같은 목록을 중첩 호출합니다. | 2 | A, B, D를 건너뛰고 C만 실행합니다. |
| 안쪽 호출이 끝나고 A가 `Ex_Continue`를 반환합니다. | 1 | 바깥 순회도 B와 D를 건너뜁니다. C는 바깥 호출에서 한 번 더 실행됩니다. |
| 가장 바깥 호출이 끝납니다. | 0 | `finishInvocation()`이 A와 B를 지우고 D의 보류를 풉니다. 다음 호출부터 C와 D가 우선순위에 따라 실행됩니다. |

콜백이 예외를 던져도 가드가 소멸하면서 이 정리 절차를 실행합니다. 순회 중 해제 규칙 덕분에 다음 반복자가 유효하므로 호출할 때마다 목록을 복사할 필요가 없습니다. 10번 글에서 이후 변경된 [목록별 등록 방식](10_ExListenerList_Intrusive_List_Review.md#2-목록과-등록-항목이-관리하는-값)과 [목록 복사를 금지한 이유](10_ExListenerList_Intrusive_List_Review.md#33-목록-복사를-금지한-이유)를 확인할 수 있습니다.

**재진입까지 막으려면 중첩 호출 전에 `disconnect()`를 실행합니다.** `Ex_Remove`는 콜백에서 돌아온 뒤 적용됩니다. 또한 클릭 한 번만 처리할 목적이라면 먼저 `info->type == Ex_CbActivate`를 확인해야 합니다. 누름이나 포인터 진입에서 바로 `Ex_Remove`를 반환하면 클릭이 확정되기 전에 등록이 사라집니다.

---
## 5. 콜백 시스템 비교

### 5.1. QNX Photon과 Qt 6

[ExCallback 설계 문서](../extk.api/intro/libex2-02.md)에서 참고한 두 API를 위젯 입력 처리 관점에서 비교합니다. Photon은 일반 위젯 콜백, Qt는 함수 포인터 문법으로 연결한 Signal/Slot, `libex2`는 `ExWidget`의 리스너를 기준으로 합니다. 아래 비교는 공개 API와 구현의 차이를 다룹니다. 실행 시간을 측정한 대상은 `libex2`의 두 등록 방식입니다.

| 항목 | QNX Photon | Qt 6 | libex2 |
| --- | --- | --- | --- |
| 등록 단위 | [PtAddCallback()](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptaddcallback.html)으로 위젯의 지정된 목록에 함수와 데이터를 넣습니다. | [QObject::connect()](https://doc.qt.io/qt-6/qobject.html#connect)에 송신자, 시그널, 수신자와 슬롯을 줍니다. | `addListener()`나 `connect()`로 송신 위젯의 공통 목록에 타입을 지정해 등록합니다. |
| 전달 정보 | 위젯, `void*` 사용자 데이터, `PtCallbackInfo_t*`를 받습니다. [PtBasic](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_widget_ref/ptbasic.html)은 누름(`Pt_CB_ARM`), 버튼 밖에서 놓음(`Pt_CB_DISARM`), 버튼 위에서 놓음(`Pt_CB_ACTIVATE`), 누른 채 반복(`Pt_CB_REPEAT`)을 서로 다른 콜백 목록으로 나눕니다. | 각 시그널이 인자 목록을 정합니다. [버튼](https://doc.qt.io/qt-6/qabstractbutton.html#signals)은 `pressed()`, `released()`, `clicked(bool)`를 구분합니다. | 송신 위젯과 `ExCbInfo`를 받습니다. 하나의 등록 타입으로 여러 입력 단계를 관찰할 수 있습니다. |
| 타입 검사 | C 함수 원형은 고정되며 `void*`가 가리키는 데이터의 타입은 작성자가 맞춥니다. | [함수 포인터 문법](https://doc.qt.io/qt-6/signalsandslots.html)으로 연결하면 시그널과 슬롯의 인자 호환성을 컴파일할 때 검사합니다. | 템플릿과 `static_assert`로 멤버 함수와 인자의 상속 관계를 검사합니다. 실제로 전달되는 객체의 타입은 검사하지 않습니다. |
| 호출 순서 | 일반 등록 API에 숫자 우선순위 인자가 없습니다. | [같은 시그널에 직접 연결한 슬롯](https://doc.qt.io/qt-6/signalsandslots.html#signals)은 연결 순서로 호출합니다. | 작은 우선순위부터, 같은 값이면 나중에 등록한 항목부터 호출합니다. |
| 후속 호출 제어 | [PtInvokeCallbackType()](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_wid_build/libs/ptinvokecallbacktype.html)은 목록의 처리 결과로 `Pt_CONTINUE`, `Pt_HALT`, `Pt_END`를 돌려주고, `Pt_END`이면 호출한 쪽이 이벤트를 소비합니다. [위젯 콜백](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_widget_ref/ptcallback_t.html)은 리소스 설명에 따로 정해지지 않았으면 `Pt_CONTINUE`를 반환합니다. | 일반 슬롯의 반환값으로 다음 슬롯 실행을 중단하는 규칙은 없습니다. | `Ex_Break`, `Ex_Remove`를 각각 또는 함께 적용합니다. |
| 개별 해제와 수명 | [PtRemoveCallback()](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptremovecallback.html)은 함수와 데이터가 일치하는 첫 항목을 지웁니다. 사용자 데이터의 수명을 관리해야 합니다. | `QMetaObject::Connection`으로 해제합니다. [QObject 소멸](https://doc.qt.io/qt-6/qobject.html#dtor.QObject) 시 관련 연결을 정리합니다. | `ExConnection`은 등록 한 건을 식별합니다. `connect()`는 수신자 토큰 만료와 송신자 파괴에 대응합니다. |
| 호출 대상과 빌드 | 정해진 C 함수 원형과 데이터 포인터를 사용합니다. | 멤버 함수, 함수 객체와 캡처 람다를 지원합니다. `Q_OBJECT` 클래스의 메타 객체 코드는 [moc](https://doc.qt.io/qt-6/moc.html)로 만듭니다. | 별도 코드 생성 없이 멤버 함수를 연결합니다. 일반 함수나 캡처 없는 람다는 `addListener()`에 데이터와 함께 전달할 수 있습니다. |

여러 처리기가 같은 입력을 순서대로 검사하고 필요하면 후속 처리를 멈추는 동작에는 `libex2`의 우선순위와 반환 코드가 유용합니다. 클릭만 처리하려면 Photon과 Qt처럼 누름, 해제, 활성화를 서로 다른 콜백 목록이나 시그널로 나누는 편이 더 명확합니다. 이벤트마다 인자 타입이 다르면 Qt처럼 시그널마다 인자를 정하는 방식이 유리합니다.

### 5.2. 타입 검사와 이식성

[등록 템플릿](../../libex2/extk/exwidget.h#L330-L376)은 수신자와 멤버 함수의 관계를 검사하고, 첫 인자의 클래스가 `ExWidget` 계열인지, 두 번째가 `ExCbInfo` 계열인지 확인합니다. 실제로 전달할 객체가 그 파생 클래스인지까지 검사하지는 않습니다. 예를 들어 `ExButton*`을 받는 메서드는 상속 관계 검사를 통과하지만, 순수한 `ExWidget` 인스턴스에 연결하면 그 객체를 `ExButton`으로 사용할 수 없습니다. 여러 종류의 위젯을 함께 받는 함수에서는 공통 기반 타입을 쓰는 편이 안전합니다.

측정 당시 [ExCallback의 생성자](../../libex2/excu/excallback.h#L363-L367)는 실제 멤버 함수 포인터를 `Any::*` 형식으로 변환하고, 일반 함수 포인터도 공통 원형으로 변환했습니다. 당시 호출 경로는 플랫폼 설정에 따라 두 가지로 나뉘었습니다. 현재 [ExPolyFunc](../../libex2/excu/excallback.h)는 등록 당시의 포인터 타입을 복원해 `std::invoke`로 호출합니다.

| 구성 | `EX2CONF_DISABLE_STDCALL` | 멤버 함수 | 일반 함수 |
| --- | :---: | --- | --- |
| `_MSC_VER`와 `STDCPP_EABI`가 없는 빌드(이번 Linux x86-64 GCC 측정) | 1 | `invoker`가 가리키는 [`thisfunc`](../../libex2/excu/excallback.h#L94-L98)가 `Any::*` 타입으로 호출합니다. | `funcptr`가 공통 원형 `uint32 (*)(void*, const void*, const void*)`로 호출합니다. |
| MSVC, ARM·AArch64 GCC(`STDCPP_EABI`) | 0 | [`operator()`](../../libex2/excu/excallback.h#L306-L317)가 `Any::*` 타입으로 직접 호출합니다. | 같은 공용체에 넣은 일반 함수 포인터를 멤버 함수 포인터로 호출합니다. 수신 객체가 첫 인자 자리로 전달된다는 호출 규약에 의존합니다. |

i.MX8 교차 빌드(`_a64`)는 [Makefile](../../libex2/target-ar/Makefile#L40)이 `STDCPP_EABI`를 정의하므로 두 번째 행의 경로를 씁니다. `addListener()`에 넘긴 일반 함수와 캡처 없는 람다도 이 경로로 호출됩니다. [6장의 측정](#6-호출-시간과-메모리-측정)은 첫 번째 행의 경로입니다.

C++에서 다른 멤버 함수 포인터 타입으로 [변환 후 원래 타입으로 되돌릴 때의 보장](https://eel.is/c++draft/expr.reinterpret.cast)은 변환된 타입을 그대로 사용한 호출에까지 적용되지 않습니다. [함수 호출 규칙](https://eel.is/c++draft/expr.call)은 호출에 사용한 타입과 정의된 타입이 호출 호환성을 만족하도록 요구합니다. 두 경로 모두 원래 타입이 아닌 변환된 타입으로 호출하므로 이 문제는 호스트 빌드에도 해당합니다. `invoker`는 멤버 함수와 일반 함수를 구분할 뿐 원래 타입을 복원하지 않습니다. 호스트에서 정상 실행됐다는 결과만으로 다른 컴파일러, 최적화 설정, 다중·가상 상속에서도 동일한 동작을 보장할 수 없습니다.

우선 검토할 대안은 **등록할 때 원래 멤버 함수 포인터의 타입을 보존하고, 그 타입으로 컴파일한 호출 함수에서 수신자와 인자를 복원하는 방식**입니다. 실제 송신자의 타입을 제한하는 문제는 호출 함수만 바꿔도 남습니다. 두 개선안을 나누어 검토하고 공개 타입 크기, 등록당 할당, 호출 비용과 기존 코드 호환성을 각각 비교해야 합니다.

### 5.3. 상위 위젯과 스레드 간 전달

XML `<Button>`이 만드는 `ExXmlButton`은 `ExBasic`을 직접 상속합니다. [ExXmlButton::onInput()](../../libex2/exux/exbasic.cpp#L652-L660)은 누름, 해제, 최종 활성화를 `ExEvent::Press`, `ExEvent::Release`, `ExEvent::Click`으로 구분합니다. [ExBasic::on()](../../libex2/exux/exbasic.h#L84-L90)은 캡처 람다를 받을 수 있는 [`std::function`](../../libex2/exux/exbasic.h#L32-L35)을 이벤트별로 한 개씩 저장합니다. 같은 이벤트에 다시 등록하면 이전 핸들러를 교체합니다. 여러 리스너의 순서와 개별 연결이 필요할 때는 측정 당시 `connect()`를 사용했고 현재는 [ExWidget::link()](../refdoc/ko/api/ExWidget.md#link)를 사용합니다.

C++ `ExButton`도 `ExLabel`을 거쳐 `ExBasic::on()`을 상속합니다. 다만 [ExButton::init()](../../libex2/exux/exbutton.cpp#L30-L39)은 [XML 위젯의 입력 리스너](../../libex2/exux/exbasic.cpp#L108-L126)를 등록하지 않으므로 클릭해도 `ExEvent::Click`이 자동으로 발생하지 않습니다. 설정 팝업의 [WgtButton](../../appdemo2/src/view/wgtbutton.h)은 `ExButton`을 상속합니다. 팝업은 `Ex_CbActivate` 리스너에서 `info->type`을 확인해 최종 활성화에만 응답합니다.

Qt의 [QueuedConnection](https://doc.qt.io/qt-6/qt.html#ConnectionType-enum)은 수신자 스레드의 이벤트 루프에서 슬롯을 실행합니다. `libex2`에서는 `invokeListener()`를 호출한 스레드에서 리스너가 동기적으로 실행됩니다. 작업 스레드가 GUI를 갱신해야 한다면 GUI 스레드에서 미리 얻은 토큰과 함께 [`ExPostMessage(msg, life)`](../../libex2/extk/exmessage.h#L326-L329)를 사용합니다. [전송 실패](../../libex2/extk/exmessage.cpp#L209-L217)를 확인하고, 메시지에 주소로 넘긴 데이터의 수명도 별도로 관리합니다. [큐에서 메시지를 꺼낼 때](../../libex2/extk/exmessage.cpp#L45-L59) 토큰이 만료된 항목은 건너뜁니다. 이 토큰은 포인터가 가리키는 데이터의 수명을 연장하지 않습니다.

---
## 6. 호출 시간과 메모리 측정

### 6.1. 실험 조건과 집계 방법

수명 추적이 호출 한 번의 시간과 등록 한 건의 메모리에 주는 영향을 확인했습니다. 등록 중의 메모리 할당과 등록을 마친 목록의 호출 시간은 따로 측정했습니다.

| 조건 | 설정 |
| --- | --- |
| 호스트 | Intel Xeon Gold 5420+, Linux x86-64, 논리 CPU 14 고정 |
| 빌드 | GCC 14.2.0, libstdc++, C++17, `-O2`, `CONF_X11=n`, `RELEASE_BUILD=y`, 정적 `libex2_fb0_x64.a` |
| 비교 대상 | [두 송신자에 각각 등록](callback/probe.cpp#L87-L100)한 `addListener()`와 `connect()`입니다. 수신자도 분리하고 같은 멤버 함수, 같은 타입과 기본 우선순위를 사용했습니다. |
| 호출 본문 | [Receiver::handle()](callback/probe.cpp#L46-L52)이 `info->type`을 검사해 정수 카운터를 늘리고 `Ex_Continue`를 반환합니다. 한 목록의 1개 또는 8개가 모두 실행됩니다. |
| 호출 경로 | `invoker`를 거치는 호스트 빌드의 경로입니다. i.MX8 `_a64` 빌드는 [다른 경로](#52-타입-검사와-이식성)를 쓰므로 이 수치를 그대로 적용하지 않습니다. |
| 시간 단위 | `std::chrono::steady_clock`으로 잰 구간 경과 시간을 500,000으로 나눈 **`invokeListener()` 한 번당 ns**입니다. |
| 반복 방법 | [측정 루프](callback/probe.cpp#L101-L124)에서 방식별 50만 회씩 두 구간을 예열하고 21개 구간을 측정합니다. 각 구간에서 두 방식의 실행 순서를 번갈아 바꿉니다. |
| 집계 방법 | 실행마다 21개 구간의 중앙값을 구합니다. 같은 실행 파일을 새 프로세스로 5회 실행해 얻은 중앙값 5개의 중앙값을 대표값으로 씁니다. |

예열까지 포함해 각 수신자의 카운터가 `23 × 500,000 × 리스너 수`인지 확인합니다. 8개 조건에서 측정한 한 번의 호출에는 여덟 콜백이 모두 들어갑니다. 등록, 해제, 입력 메시지 전달, 좌표 검색, 화면 그리기는 이 시간에 포함되지 않습니다.

현재 [측정 코드](callback/probe.cpp)는 최초 측정 뒤에 출력 서식과 단언문을 정리한 판입니다. 측정 방법은 바꾸지 않았고, [재검증 기록](callback/results.txt#L55-L125)은 이 코드로 얻었습니다. 객체 크기와 할당 결과는 최초 측정과 같았습니다.

### 6.2. 호출 시간과 분포

[측정 기록](callback/results.txt#L19-L53)의 실행별 중앙값을 같은 행에서 비교합니다. 모든 수치의 단위는 ns/회입니다.

| 실행 | 1개 · `addListener` | 1개 · `connect` | 8개 · `addListener` | 8개 · `connect` |
| --- | ---: | ---: | ---: | ---: |
| 1 | 10.45 | 10.33 | 55.72 | 55.62 |
| 2 | 12.39 | 12.76 | 50.27 | 50.19 |
| 3 | 10.52 | 10.38 | 50.25 | 50.19 |
| 4 | 10.44 | 10.52 | 50.39 | 50.22 |
| 5 | 10.49 | 10.62 | 37.20 | 37.07 |
| **중앙값** | **10.49** | **10.52** | **50.27** | **50.19** |

두 방식의 대표값 차이(`connect` − `addListener`)는 1개에서 +0.03 ns, 8개에서 −0.08 ns입니다. 1개 조건에서는 실행마다 어느 쪽이 짧은지가 달라졌습니다. 최초 측정의 8개 조건에서는 다섯 번 모두 `connect()` 쪽이 0.06~0.17 ns 짧았지만, [재검증](callback/results.txt#L55-L125)에서는 다섯 번 중 세 번 `connect()` 쪽이 길었습니다. 두 방식 모두 실행에 따라 약 37~56 ns까지 함께 변했습니다. 이 자료만으로 일정한 속도 우위를 주장하거나 두 방식이 모든 상황에서 동일하다고 판단하기는 어렵습니다.

이 실험에서 확인한 실용적인 결론은 **반복 호출 비용을 줄이려고 수명 추적을 포기할 근거가 약하다**는 점입니다. 호출 도중 빈번하게 연결을 교체하거나 여러 타입이 섞인 긴 목록을 검색하는 경우는 별도 측정이 필요합니다.

### 6.3. 객체 크기와 동적 할당

[측정 도구](callback/probe.cpp#L15-L44)는 단일 스레드에서 일반 `operator new(std::size_t)`에 전달된 요청 횟수와 크기를 기록합니다. [위젯 초기화를 마치고](callback/probe.cpp#L60-L85) 작업별로 카운터를 초기화합니다. 다음 값은 [다섯 번 모두 같았습니다](callback/results.txt#L10-L17).

| 측정 구간 | 요청 횟수 | 요청 크기 합계 | 요청 순서와 해석 |
| --- | ---: | ---: | --- |
| `addListener()` 한 건 | 1회 | 72 B | 송신자의 목록 노드 72 B |
| 수명 상태가 없는 수신자에 `connect()` 한 건 | 4회 | 200 B | `State` 40 B → `Link` 56 B → 수신자 목록 노드 32 B → 송신자 목록 노드 72 B |
| 수명 상태를 재사용해 `connect()` 한 건 추가 | 3회 | 160 B | `Link` 56 B → 수신자 목록 노드 32 B → 송신자 목록 노드 72 B |
| 두 연결 중 한 건 `disconnect()` | 0회 | 0 B | 새로 요청한 메모리가 없습니다. 해제한 바이트 수는 측정하지 않았습니다. |
| `addListener()` 리스너 한 개를 10,000회 호출 | 0회 | 0 B | 카운터만 갱신합니다. |
| `connect()` 리스너 한 개를 10,000회 호출 | 0회 | 0 B | 동일한 카운터 코드를 실행합니다. |

`sizeof(ExCallback)`은 32 B, `sizeof(ExWidget::Listener)`는 56 B, `sizeof(ExConnection)`은 16 B입니다. `Listener`가 이미 콜백 값과 `binding`을 포함하고 그 항목이 송신자 목록 노드에 들어갑니다. 따라서 이 크기들을 72 B에 다시 더하면 중복 계산입니다. `State`와 `Link`의 요청 크기에는 이 빌드의 `make_shared`가 함께 할당한 참조 관리 공간도 포함됩니다.

이 크기는 `invoker` 필드가 있는 호스트 빌드의 값입니다. [`STDCPP_EABI` 빌드](#52-타입-검사와-이식성)에는 이 필드가 없으므로 64비트 대상에서는 `ExCallback` 24 B, `Listener` 48 B, 송신자 목록 노드 64 B로 줄어든다고 계산됩니다. 대상 보드에서 측정하지 않은 값입니다. `State`, `Link`, 수신자 목록 노드는 콜백 값을 담지 않으므로 `connect()`가 `addListener()`보다 한 건당 더 요청하는 크기는 같습니다.

수신자 한 개에 여덟 건을 등록하는 상황을 예로 들면, 수명 상태가 아직 없는 수신자에서 시작할 때 요청 크기의 예상 합계는 `addListener()`가 `8 × 72 = 576 B`, `connect()`가 `40 + 8 × 160 = 1,320 B`입니다. 차이는 744 B입니다. 이 값은 한 건씩 측정한 결과로 계산했습니다. 다른 코드가 이미 `lifetime()`을 호출했다면 첫 등록에서도 40 B를 다시 요청하지 않습니다.

할당자 내부 관리 공간, 정렬에 따른 여유 공간, 스택, 직접 호출한 `malloc`은 집계하지 않았습니다. 총 요청량과 프로세스의 실제 메모리 점유량은 구분해야 합니다. `disconnect()`에서 새 요청이 0회였다는 사실로 해제 시간이나 메모리 단편화 정도를 알 수는 없습니다.

### 6.4. 목록 길이와 시간 복잡도

`N`은 **송신 위젯의 전체 리스너 수**입니다. 이번에 호출할 타입과 다른 항목도 포함합니다. 아래는 사용자 콜백 본문과 할당자 내부 비용을 제외하고 소스에서 분석한 최악의 목록 처리 비용입니다.

| 연산 | 비용 | 근거 |
| --- | --- | --- |
| `addListener()`, `connect()` | O(N) | [우선순위 삽입 위치](../../libex2/excu/excallback.cpp#L189-L208)를 찾습니다. 같은 우선순위만 있으면 맨 앞에 삽입할 수 있습니다. |
| `invokeListener()` | O(N) | [목록을 순회](../../libex2/excu/excallback.cpp#L259-L279)하며 타입과 플래그를 검사합니다. |
| `connected()` | O(1) | 핸들의 `Link`와 수신자 상태를 확인합니다. |
| 개별 `disconnect()` | O(N) | [송신자 목록에서](../../libex2/excu/excallback.h#L756-L766) `Link`가 일치하는 항목을 찾습니다. |
| `~Link()`의 수신자 목록 정리 | O(1) | [저장한 반복자](../../libex2/excu/exlink.cpp#L32-L43)로 그 항목 한 건을 지웁니다. |
| `finishInvocation()` | O(1) 또는 O(N) | 중첩 호출 복귀 또는 변경이 없을 때는 즉시 반환합니다. 변경된 가장 바깥 호출에서만 전체 목록을 정리합니다. |

수신자 하나에 같은 송신자의 리스너가 많이 연결돼 있으면 수신자 소멸 시 개별 해제가 반복됩니다. 예를 들어 같은 우선순위로 N건을 등록하면 수신자는 등록 순서대로 해제하고 송신자 목록은 최근 등록부터 검색합니다. 순회 밖에서 이 N건만 해제할 때 비교하는 항목 수의 합은 `N + (N − 1) + … + 1`이므로 최악 O(N²)입니다. 이 분석은 [송신자에서 한 번에 끊는 `disconnect(nullptr)`](../../libex2/excu/excallback.h#L756-L766)와 구분해야 합니다. 대량 해제 시간은 이번 실험에서 재지 않았습니다.

---
## 7. 재현과 회귀 검사

### 7.1. 호스트에서 측정하기

당시의 `ExConnection`과 위젯 리스너를 제공하는 `534132c` 기준 소스가 필요합니다. 현재 헤더로는 이 측정 코드를 그대로 빌드할 수 없습니다. Linux x86-64 호스트의 `extk-1.2/`에서 실행합니다. Bash, GNU Make, GCC, `pkg-config`, Python 3가 필요합니다. [스크립트](callback/run.sh)는 GTK 3, Cairo, FreeType, Pixman, libpng, libjpeg, Fontconfig 등의 개발 패키지를 사용합니다. CPU를 지정할 때는 `taskset`도 필요합니다.

```sh
bash docs/devnote/callback/run.sh 14
```

14는 측정 호스트에서 사용한 논리 CPU 번호입니다. 다른 호스트에서는 허용된 CPU 번호를 사용하면 됩니다. `bash docs/devnote/callback/run.sh`처럼 인자를 생략하면 CPU를 고정하지 않습니다. 스크립트는 임시 `OUTDIR`에 코어 정적 라이브러리를 한 번 빌드한 뒤 수명 시험과 측정 프로그램을 각각 컴파일합니다. 측정 결과를 표준 출력으로 보내고 임시 디렉터리를 정리합니다. 저장소의 [측정 기록](callback/results.txt)은 덮어쓰지 않습니다.

출력에서 `n`은 리스너 수, `managed=0`은 `addListener()`, `managed=1`은 `connect()`입니다. `min`, `median`, `max`는 한 프로세스에서 측정한 21개 구간의 최솟값, 중앙값, 최댓값입니다. 마지막 네 줄의 `median of medians`를 [6.2절](#62-호출-시간과-분포)의 마지막 행과 비교하면 됩니다.

본문에는 최초 측정 결과를 유지했습니다. [같은 조건의 재검증](callback/results.txt#L55-L125)에서는 `addListener()`와 `connect()` 순서로 리스너 한 개일 때 각각 10.44 ns와 10.44 ns, 여덟 개일 때 50.33 ns와 50.51 ns였습니다. 다만 리스너 한 개일 때 실행별 중앙값은 8.14~17.64 ns로 최초 측정보다 변동이 컸습니다. 객체 크기, 할당 횟수와 요청 크기는 최초 측정과 일치했습니다. 처리 시간은 호스트의 실행 상태에 따라 변하므로 이 숫자를 회귀 검사의 고정 합격선으로 쓰지 않습니다.

### 7.2. 수명과 재진입 시험

같은 스크립트로 [수명 시험](callback/lifetime.cpp)을 별도 프로세스에서 실행했습니다. 세 경우 모두 단언문을 통과했습니다.

| 시험 | 관찰 결과 | 판단 |
| --- | --- | --- |
| [자기 자신과 외부 수신자를 `Ex_CbDestroyed`에 연결](callback/lifetime.cpp#L63-L80) | 자기 자신은 0회, 외부 수신자는 1회 실행됐습니다. `destroy()`가 돌아온 뒤에는 두 핸들이 모두 끊겼습니다. | 자기 수명 무효화, 파괴 통지, 남은 관리 연결 해제 순서를 확인했습니다. |
| [최초 진입에서 한 번 중첩 호출한 뒤 `Ex_Remove` 반환](callback/lifetime.cpp#L47-L60) | 바깥 호출과 안쪽 호출을 합쳐 2회 실행됐습니다. 이후 호출에서는 0회입니다. | 안쪽 호출이 시작되는 시점에는 바깥 호출의 반환값이 아직 없습니다. |
| [중첩 호출 직전에 `disconnect()` 실행](callback/lifetime.cpp#L82-L101) | 바깥 호출만 1회 실행됐습니다. 중첩 호출과 이후 호출에서는 0회입니다. | 현재 함수는 끝까지 실행되며 같은 등록으로 다시 들어오지 않습니다. |

### 7.3. 기존 회귀 검사와 검증 범위

같은 Linux 호스트의 `extk-1.2/`에서 아래 명령으로 fb0 릴리스 구성의 회귀 검사를 실행했습니다. 기존 출력 디렉터리와 구분하기 위해 임시 경로를 사용합니다.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    make -s -C libex2/exux CONF_X11=n RELEASE_BUILD=y OUTDIR="$work/out" -j10 test
)
```

실행 결과는 `libex2 + libextk tests passed`였습니다. 이 검토와 직접 관련된 검사는 다음과 같습니다.

- [등록과 수명](../../libex2/exux/tests/connection.cpp#L117-L165)은 핸들 복사, 중복 등록, 다음 항목 해제, 송수신자 소멸, 같은 주소에서 재초기화를 확인합니다.
- [중첩 중 등록](../../libex2/exux/tests/connection.cpp#L167-L180)은 현재 호출과 중첩 호출에서 새 항목을 보류하는지 확인합니다. [예외 시험](../../libex2/exux/tests/connection.cpp#L595-L619)은 공통 가드의 정리 동작을 독립 `ExCallbackList`에서 확인합니다.
- [입력 시험](../../libex2/exux/tests/test.cpp#L373-L452)은 반복 횟수, 해제 좌표가 버튼 안인 취소 입력, 정상 활성화와 누름 도중 대상 변경을 검사합니다.
- [메시지 수명](../../libex2/exux/tests/connection.cpp#L621-L647)과 [타이머 수명](../../libex2/exux/tests/connection.cpp#L730-L817)은 수신자 소멸 또는 토큰 무효화 뒤의 동작을 검사합니다.

여기까지는 Linux 호스트에서 코어와 메모리 캔버스를 사용한 검증입니다. Windows, X11 윈도우와 실제 ARM 보드의 화면·터치 입력은 이번 측정에 포함하지 않았습니다. i.MX8 `_a64` 빌드는 콜백 호출 경로와 객체 크기도 호스트와 다르므로([5.2절](#52-타입-검사와-이식성)) 대상 보드에서 따로 측정해야 합니다. 다른 플랫폼에서 검증할 때는 호출 규약, 컴파일러, 표준 라이브러리, 포인터 크기, 최적화 설정과 CPU 조건도 함께 기록해야 합니다.

---
## 8. 종합 평가와 개선 순서

### 8.1. 항목별 평가

임베디드 GUI에서 화면을 초기화할 때 소수의 리스너를 등록하고 한 이벤트 루프에서 반복 호출하는 상황을 기준으로 평가했습니다. 등급은 설계 판단입니다. A+는 이 사용 방식에서 특히 유용한 기능, A는 유지할 강점, B 계열은 적용 조건이나 보완할 점이 있는 항목, C+는 우선 검토할 이식성 문제를 뜻합니다.

| 항목 | 등급 | 근거와 적용 조건 |
| --- | :---: | --- |
| 아키텍처 | A | 콜백 값, 목록의 실행 상태, 연결 수명을 분리해 기존 호출 경로를 공유합니다. |
| 호출 효율 | A | 이번 호스트의 두 조건에서 수명 추적에 따른 일관된 시간 증가를 관찰하지 못했습니다. 대상 보드의 직접 호출 경로는 측정하지 않았습니다. |
| 객체 수명 관리 | A | 양쪽의 소멸 순서를 처리합니다. 일반 객체의 명시적 토큰은 수신자 수명에 맞춰 관리해야 합니다. |
| 중첩 호출 | A | 순회 중 해제와 등록을 구별하며 예외 경로에서도 가드가 정리합니다. |
| 이벤트 제어 | A+ | 숫자 우선순위와 반환값으로 순서, 제거, 중단을 따로 결정할 수 있습니다. |
| API 사용 편의성 | B+ | 멤버 함수 연결은 간단합니다. 최종 클릭을 판정하는 방법과, 같은 우선순위에서는 나중에 등록한 리스너가 먼저 호출된다는 점을 알아야 합니다. |
| 메모리 효율 | B | 같은 수신자에 추가로 등록할 때도 두 건의 추가 할당이 발생합니다. 크기는 호스트 빌드에서 측정한 값입니다. |
| 타입 안전성 | B− | 상속 관계를 검사하지만 송신자와 이벤트 정보의 실제 파생 타입은 호출자가 맞춰야 합니다. |
| 플랫폼 이식성 | C+ | 변환된 타입으로 호출하는 방식은 표준이 보장하지 않습니다. 대상 보드 빌드는 일반 함수까지 멤버 함수 포인터로 호출하므로 호출 규약에도 의존합니다. |
| 스레드 간 활용 | B− | 메시지 전달과 수명 토큰을 조합할 수 있습니다. 전달 방식과 데이터 수명은 앱이 정합니다. |

### 8.2. 개선 우선순위

아래는 검토 제안이며, 공개 API와 제품 구현은 바꾸지 않았습니다.

| 순위 | 개선 후보 | 채택 전에 확인할 사항 |
| ---: | --- | --- |
| 1 | 원래 타입을 보존하는 `ExPolyFunc` 호출 방식 | 멤버 함수, 일반 함수, 다중·가상 상속, 지원 컴파일러에서 결과를 비교합니다. 콜백 크기와 바이너리 호환성도 확인합니다. |
| 2 | 실제 송신자와 이벤트 정보의 타입 검사 강화 | 잘못된 파생 타입 조합을 거부하고 기존의 기반 클래스 인자와 여러 위젯이 공유하는 리스너는 계속 허용할 수 있는지 시험합니다. |
| 3 | 일반 `ExButton`에 클릭 전용 연결 제공 | 누름과 반복에서는 실행되지 않고 취소된 해제는 무시하며 키보드 활성화도 한 번만 전달하는지 확인합니다. |
| 4 | 관리 연결의 할당 횟수 절감 | 실제 보드에서 화면 생성·파괴 횟수, 지연과 최대 메모리를 먼저 측정합니다. 노드 통합이나 풀 적용 시 수명과 할당 실패 처리도 검토합니다. |
| 5 | 개별 해제 시 송신자 목록 검색 단축 | 긴 목록에서 대량 해제가 실제 지연을 일으키는 경우 송신자 반복자 보관을 검토합니다. 순회 중 삭제, 재등록과 반복자 무효화 조건을 시험합니다. |
| 6 | 캡처 람다를 받는 연결 지원 | 기존 `ExBasic::on()`으로 충분한 범위를 확인합니다. 여러 리스너를 지원할 경우 캡처 객체의 보관 위치와 수명, 해제 시점부터 정합니다. |

[10번 글의 침입형 목록 실험](10_ExListenerList_Intrusive_List_Review.md#71-독립-목록에서-시험한-범위)은 독립 `ExListenerList`에서 호출자 소유 노드를 시험한 기록입니다. 그때는 등록 비용을 줄이는 대신 순회 위치를 보정하는 비용이 늘었습니다. 이번 검토의 대상은 `ExWidget::ListenerList`이므로 두 실험의 시간을 직접 비교할 수 없습니다.

**측정 당시에는 위젯 사이의 연결에 `connect()`를 사용하고 목록의 지연 정리와 수명 추적 방식을 유지하도록 권했습니다.** 입력을 자주 받는다는 이유만으로 일반 등록으로 바꿀 필요는 없습니다. 호출 계층은 이후 [등록 당시의 타입을 복원하는 방식](10_ExListenerList_Intrusive_List_Review.md#12-호출-형식과-캡처의-소유권)으로 바뀌었습니다. 목록 구조를 평가할 때는 대상 보드에서 등록·해제 비용과 호출 비용을 따로 측정해야 합니다.

[목차로 돌아가기](#목차) · [개발 노트 목록](README.md)
