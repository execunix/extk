# [libex2-02] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교

[English](en/libex2-02.md)

[전체 목록](README.md) · 게시글 10 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=10) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-01.html) · [이전 글](libex2-01.md) · [다음 글](libex2-03.md)

## 개요

`libex2`에서 버튼을 눌렀다 놓으면 위젯에 연결한 콜백이 실행됩니다. 이 글은 [`ExCallback`](../../../libex2/excu/excallback.h)의 설계 배경과 위젯에서 쓰는 방법을 다룹니다. ExCallback을 설계할 때는 **QNX Photon 위젯 라이브러리의 콜백 모델**과 **Qt의 Signal/Slot**을 참고해 임베디드 환경에 맞게 호출 방식을 정했습니다.

버튼을 눌렀을 때 포커스를 옮기고, 같은 버튼 위에서 놓았을 때만 동작을 실행하려면 두 시점을 구분해야 합니다. 앞부분에서 Photon, Qt와 설계를 비교하고 뒷부분에서 한 리스너가 누름과 활성화를 어떻게 구분하는지 살펴봅니다.

**핵심 요약**

- `ExCallback`으로 멤버 함수를 위젯에 직접 연결하고, 반환 코드로 다음 콜백을 호출할지 정할 수 있습니다.
- 설정 대화상자의 필터가 Enter 키를 처리해도 그 자리에서 게시한 새 명령은 별도로 전달됩니다.
- `Ex_CbActivate`에 등록한 리스너 하나가 누름·해제·활성화를 모두 받고, `info->type`으로 동작을 구분합니다.

**목차**

1. [무엇을 가져왔나: Photon과 Qt](#1-무엇을-가져왔나-photon과-qt)
2. [한눈에 비교](#2-한눈에-비교)
3. [ExCallback의 구조](#3-excallback의-구조)
4. [반환 코드로 체인 제어](#4-반환-코드로-체인-제어)
5. [ExCbInfo](#5-excbinfo)
6. [콜백을 쓰는 곳](#6-콜백을-쓰는-곳)
7. [호출 순서와 우선순위](#7-호출-순서와-우선순위)
8. [사용법](#8-사용법)
9. [주의할 점과 한계](#9-주의할-점과-한계)
10. [정리](#10-정리)

## 1. 무엇을 가져왔나: Photon과 Qt

### QNX Photon에서 가져온 것

Photon의 위젯 콜백은 `int cb(PtWidget_t* widget, void* client_data, PtCallbackInfo_t* cbinfo)` 형태입니다. `PtAddCallback(widget, Pt_CB_ACTIVATE, cb, data)`처럼 **위젯마다 콜백 종류별 목록**에 등록합니다. 콜백의 반환값(`Pt_CONTINUE`, `Pt_END`, `Pt_HALT`)으로 이벤트를 계속 넘길지, 여기서 끝낼지를 정합니다. 콜백 정보 구조체에는 이유(`reason`), 세부 이유(`reason_subtype`), 원본 이벤트(`event`), 콜백별 데이터(`cbdata`)가 들어 있습니다.

libex2에서는 다음과 같이 대응합니다.

- 위젯의 리스너 목록에 타입을 지정해 `widget->addListener(f, data, Ex_CbActivate)`로 등록합니다.
- 반환 코드로 체인 제어: `Ex_Continue`, `Ex_Break`, `Ex_Halt` 등
- 콜백 정보 구조체: `ExCbInfo{type, subtype, exmsg, data}`
- 원본 이벤트를 다루는 필터와 핸들러, 모달 루프(`ExWatch::runModal`), 위젯 플래그(`Ex_Selectable`, `Ex_AutoHighlight`, `Ex_Ghost`, `Ex_Blocked`)의 이름과 의미

### Qt Signal/Slot에서 가져온 것

Qt는 `connect(sender, &Sender::clicked, receiver, &Receiver::onClicked)`처럼 **객체의 멤버 함수를 그대로 연결**하고, 연결할 때 **컴파일러가 타입을 검사**합니다. 스레드 사이에서는 큐 연결(QueuedConnection)로 받는 쪽 스레드에서 슬롯이 실행되게 할 수 있습니다.

libex2가 가져온 것은 다음과 같습니다.

- 멤버 함수 연결: `widget->addListener(this, &MyWnd::onClick, Ex_CbActivate)`. Photon처럼 `void*`를 받아 캐스트하는 정적 함수를 따로 만들 필요가 없습니다.
- 컴파일 타임 타입 검사: 템플릿 생성자와 `static_assert`로 인자 타입을 검사합니다.
- 수신자의 수명을 추적하는 `widget->link(this, &MyWnd::onClick, Ex_CbActivate)`와 `ExTimer::initBound()`도 제공합니다.
- 스레드 간에는 `ExPostMessage()` 등으로 GUI 이벤트 루프에 작업을 보냅니다.

### 가져오지 않은 것

libex2는 Qt의 메타 오브젝트 컴파일러(moc) 없이 템플릿으로 함수를 연결합니다. `ExCallback`은 수신자를 소유하지 않습니다. 호출자가 준비한 콜백을 목록에 직접 연결할 수 있습니다. 함수와 수신자를 넘기는 등록 방식은 목록에서 노드를 할당하며, 수명 추적 상태와 관리되는 연결에도 별도의 메모리가 필요합니다.

## 2. 한눈에 비교

| 항목 | QNX Photon | Qt Signal/Slot | libex2 ExCallback |
| --- | --- | --- | --- |
| 등록 | `PtAddCallback(w, Pt_CB_xxx, f, data)` | `connect(s, &S::sig, r, &R::slot)` | `w->addListener(f, data, type)`, `w->link(obj, &C::m, type)` 등 |
| 호출 대상 | C 함수 + `void*` 데이터 | 멤버 함수, 함수, 람다(캡처 가능), 함수 객체 | 함수 + 데이터, 멤버 함수, 캡처 없는 람다와 고정 저장소에 들어가는 캡처 람다 |
| 타입 검사 | 없음 (`void*` 캐스트) | 컴파일 타임 (함수 포인터 문법) | 컴파일 타임 (템플릿, `static_assert`) |
| 추가 도구 | 없음 | moc 필요 (`Q_OBJECT`) | 별도 코드 생성 도구 없음 |
| 체인 제어 | 반환값 `Pt_CONTINUE` / `Pt_END` / `Pt_HALT` | 슬롯 반환값으로 다음 슬롯 호출을 중단하지 않음 | 반환값 `Ex_Continue` / `Ex_Break` / `Ex_Remove` / `Ex_Halt` |
| 자기 제거 | `PtRemoveCallback` 호출 | `disconnect` 또는 `Qt::SingleShotConnection`(Qt 6) | **`Ex_Remove` 반환**만으로 제거 |
| 호출 순서 | 우선순위 지정 없음 | 연결한 순서 | **우선순위**(0~255, 작을수록 먼저). 같으면 나중에 등록한 것 먼저 |
| 콜백 정보 | `PtCallbackInfo_t` | 시그널 인자 | `ExCbInfo` (+ 원본 메시지 `ExMsg`) |
| 스레드 간 | Photon 메시지 / 펄스 | QueuedConnection 자동 처리 | `ExPostMessage(msg, life)` 등으로 직접 전달 |
| 객체 소멸 시 | 위젯과 함께 콜백 목록 소멸 | 자동 연결 해제 | `link()`와 `initBound()`는 수신자 수명을 추적. 일반 등록은 직접 정리 |
| 콜백 저장 방식 | 함수 포인터 + 데이터 | 연결 객체 | `ExCallback`에 호출 대상과 목록 연결 정보를 함께 저장합니다. |

## 3. ExCallback의 구조

[두 버튼을 한 함수에 연결하는 예제](#83-위젯-리스너-한-함수로-여러-위젯-처리)에서는 `plus`와 `minus`가 각각 리스너를 갖습니다. 두 리스너 모두 `Counter::change()`를 호출하고 같은 `Counter`를 수신자로 사용합니다. 어느 버튼에서 시작한 동작인지는 메서드의 첫 인자 `button`에서 확인할 수 있습니다. 수신자와 버튼은 역할이 다릅니다.

### 시그니처별 콜백 타입

`Counter::change(ExWidget*, ExCbInfo*)`는 `ExCallback`을 통해 버튼과 동작 정보를 받습니다. GUI 빌드에는 위젯을 그리는 `ExDrawFunc`와 윈도우의 갱신 영역을 출력하는 `ExFlushFunc`가 추가됩니다. [두 함수](../../../libex2/extk/excbfunc.h)의 반환형은 `void`입니다. [위젯과 윈도우의 콜백 원형](libex2-01.md#콜백-구조체-종류)에서 세 가지를 비교할 수 있습니다.

일반 함수와 멤버 함수, 캡처 람다의 저장 방식은 [ExPolyFunc](libec2-02.md#1-expolyfunc에-함수와-캡처를-저장하는-방법)에서, 입출력 알림과 스레드 훅의 원형은 [코어에서 쓰는 콜백 타입](libec2-02.md#4-코어에서-쓰는-콜백-타입)에서 확인하면 됩니다.

## 4. 반환 코드로 체인 제어

[윈도우 메시지 처리기](../../../libex2/extk/exwproc.cpp)는 일반 메시지를 필터, 기본 처리, 핸들러 순서로 전달합니다. Photon의 `Pt_CONTINUE`와 `Pt_END`에 대응하는 `Ex_Continue`와 `Ex_Break`를 윈도우 필터에서 반환해보면 차이를 확인할 수 있습니다.

| 필터의 반환값 | 같은 메시지의 다음 처리 | 다음 메시지에서 이 필터 |
| --- | --- | --- |
| `Ex_Continue` | 다음 필터로 넘깁니다. 필터를 모두 통과하면 기본 처리를 시작합니다. | 다시 호출합니다. |
| `Ex_Break` | 남은 필터, 기본 처리와 핸들러를 건너뜁니다. | 다시 호출합니다. |
| `Ex_Remove` | 다음 필터로 넘깁니다. | 등록이 해제됩니다. |
| `Ex_End` | `Ex_Break`와 같이 전달을 중단합니다. | 등록이 해제됩니다. |

버튼 리스너에서 `Ex_Break`를 반환하면 그 리스너 목록의 남은 호출이 중단됩니다. [버튼 누름 처리](../../../libex2/extk/exwproc.cpp)는 리스너를 호출한 뒤 누른 대상이 여전히 유효한지 검사합니다. 반환값을 조합하는 방법과 `Ex_Halt`의 처리 범위는 [콜백 반환 코드](libec2-02.md#5-반환-코드)에서 확인하면 됩니다.

## 5. ExCbInfo

Photon의 `PtCallbackInfo_t`에 해당합니다.

```cpp
struct ExCbInfo {
    uint32  type;     // 콜백 타입 (Ex_CbActivate 등)          ← reason
    uint32  subtype;  // 세부 타입 (예를 들어 Ex_LayoutInit)
    ExMsg*  exmsg;    // 원인이 된 메시지 (좌표, 키 코드 등)    ← event
    void*   data;     // 콜백별 추가 데이터                      ← cbdata
};
```

체인 호출 문법도 있어 임시 객체를 간단히 채워 넘길 수 있습니다.

```cpp
ExCbInfo ci(0);
widget->invokeListener(Ex_CbActivate, &ci(Ex_CbActivate, 0, msg));   // operator()로 채우기
cb(obj, ci.set(Ex_CbUser + 1));                                      // set()은 포인터 반환
```

[`set(type)`과 `set(type, subtype)`](../../../libex2/excu/excallback.h)은 지정한 필드만 바꿉니다. 이전 메시지와 데이터를 지우려면 `ci.set(type, 0U, nullptr)`처럼 세 번째 인자까지 지정해주세요.

타이머가 만료되면 `exmsg`는 비어 있습니다. [두 타이머를 구분하는 예제](#87-타이머)에서는 `info->timer()`로 이번에 만료된 타이머를 찾습니다.

## 6. 콜백을 쓰는 곳

| 위치 | 등록 / 제거 | 호출 조건 |
| --- | --- | --- |
| 위젯 리스너 | `link(…)` / `unlink()` 또는 `addListener(…)` / `removeListener(type, prio)` | 지정한 타입으로 리스너 목록을 호출할 때 |
| 윈도우 필터 | `addFilter(…, prio)` / `removeFilter(cb)` | 일반 윈도우 메시지의 기본 처리 **전** (Qt의 이벤트 필터에 해당) |
| 윈도우 핸들러 | `addHandler(…, prio)` / `removeHandler(cb)` | 필터와 기본 처리가 중단되지 않고 `ExWindow`와 핸들이 유효할 때 |
| 타이머 | `init()` 또는 `initBound()` 후 `start()` / `stop()` | 지정한 워치에서 만료 시 실행 |
| I/O 알림 | `ExWatch::ioAdd(…, fd, events)` / `ioDel(fd)` | Linux fd 이벤트 또는 Windows HANDLE 신호 |
| 워치 훅 | `hookStartup`, `hookProcess`, `hookCleanup` | 워치 스레드 시작, 루프, 종료 |
| 독립 목록 | `ExCallbackList::add` / `remove` / `invoke` | 앱이 직접 `invoke()`할 때 (자체 이벤트 버스) |
| 타입별 독립 목록 | `ExListenerList::add(…, type)` / `invoke(type, …)` | 앱이 직접 호출. 위젯 리스너와 같은 구조 |

[콜백 목록](../../../libex2/excu/excallback.h)은 `ExCallback` 안의 포인터로 노드를 연결합니다. 독립 콜백 목록과 윈도우 필터·핸들러는 각각 버킷 하나를 씁니다. 위젯 리스너는 타입에 따라 네 버킷 중 하나를 고른 뒤 그 안에서 타입 전체를 비교합니다.

## 7. 호출 순서와 우선순위

[appdemo](appdemo-01.md)의 `Setup`을 눌러 설정 대화상자를 열고 Enter 키를 눌러보면 됩니다. 메인 윈도우에서 포커스를 받은 버튼은 실행되지 않습니다. 설정 대화상자의 필터가 키 입력을 먼저 처리하기 때문입니다.

![설정 필터가 Enter 키를 받아 명령 12345를 게시하고 Ex_Break를 반환하면 메인 필터는 같은 키를 받지 않습니다. 게시에 성공한 명령은 별도 메시지로 필터와 기본 처리를 거쳐 설정 핸들러에 전달됩니다.](img/libex2-02-01-enter-command.svg)

1. [`WgtSetup::init()`](../../../appdemo/src/view/wgtsetup.cpp)은 설정 필터를 우선순위 4로 등록합니다. [`WndMain::onFilter()`](../../../appdemo/src/view/wndmain.cpp)의 [기본 우선순위 5](../../../libex2/extk/exwindow.h)보다 먼저 호출됩니다.
2. 대화상자가 열려 있을 때 `WgtSetup::onFilter()`는 `WM_KEYDOWN`의 `wParam`이 `VK_RETURN`이면 `PostMessage()`로 `WM_COMMAND`를 게시하고 `Ex_Break`를 반환합니다. 여기서 끝나는 것은 현재 키 메시지의 처리입니다.
3. 게시에 성공한 명령은 나중에 필터부터 다시 거칩니다. 대화상자가 열린 상태에서 기본 처리까지 통과하면 [`WgtSetup::onHandler()`](../../../appdemo/src/view/wgtsetup.cpp)가 `wParam` 값 12345를 디버그 로그에 남깁니다.

같은 우선순위의 호출 순서와 순회 중에 등록을 바꾸는 규칙은 [호출 순서와 우선순위](libec2-02.md#6-호출-순서와-우선순위)에서 확인하면 됩니다.

## 8. 사용법

위젯을 조작하면 등록한 함수에 위젯의 주소와 `ExCbInfo`가 전달됩니다. 같은 함수를 여러 위젯에 연결해도 두 인자로 어느 위젯에서 어떤 동작이 발생했는지 구분할 수 있습니다.

### 8.1 네 가지 연결 형태

멤버 함수, 정적 함수, 일반 함수와 람다를 연결할 수 있습니다. 화면 없이 실행할 수 있는 예제는 [네 가지 연결 형태](libec2-02.md#7-네-가지-연결-형태)에서 확인하면 됩니다.

### 8.2 람다

버튼을 누르고 놓는 각 단계에서 위젯의 이름과 콜백 종류를 기록하려면 `addListener()`에 캡처 없는 람다를 넘기고 `Ex_CbActivate`를 지정해주세요. 이 예제에서는 첫 인자로 받을 별도 데이터가 없어 `nullptr`를 넘깁니다.

```cpp
#include <extk2.h>
#include <cstdio>

void traceButton(ExWidget& button) {
    button.addListener([](void*, ExWidget* widget, ExCbInfo* info) -> uint32 {
        std::printf("%s %u\n", widget->getName(), static_cast<unsigned>(info->type));
        return Ex_Continue;
    }, nullptr, Ex_CbActivate);
}
```

위 예제의 람다는 함수 포인터로 변환됩니다. 상태를 캡처하려면 `cb.bind<ExWidget, ExCbInfo>(fn)`으로 람다를 저장한 뒤 `button.addListener(cb, Ex_CbActivate)`로 등록합니다. 두 방법은 libec2-02의 [캡처 없는 람다](libec2-02.md#캡처-없는-람다)와 [값과 참조를 캡처하는 람다](libec2-02.md#값과-참조를-캡처하는-람다)에서 비교할 수 있습니다.

### 8.3 위젯 리스너: 한 함수로 여러 위젯 처리

![버튼을 누르고 놓을 때의 콜백과 누름 대상이 유지되고 취소되지 않은 경우에만 활성화하는 분기](img/libex2-02-02-activation.svg)

아래 리스너는 두 버튼 중 어느 쪽을 눌러도 그 버튼으로 포커스를 옮깁니다. 버튼을 활성화했을 때만 값을 바꿉니다. `bind()`는 두 버튼을 초기화한 뒤 한 번 호출합니다.

```cpp
#include <extk2.h>

struct Counter : ExWindow {
    ExWidget plus, minus;
    int value = 0;

    void bind() {
        plus.setFlags(Ex_Selectable);
        minus.setFlags(Ex_Selectable);
        plus.addListener(this, &Counter::change, Ex_CbActivate);
        minus.addListener(this, &Counter::change, Ex_CbActivate);
    }

    uint32 change(ExWidget* button, ExCbInfo* info) {
        if (info->type == Ex_CbButPress)
            giveFocus(button);
        if (info->type == Ex_CbActivate)
            value += button == &plus ? 1 : -1;
        return Ex_Continue;
    }
};
```

`Ex_CbActivate`에 등록한 리스너에는 누름, 이동, 해제, 활성화 등이 들어옵니다. 실제 동작은 `info->type`으로 구분합니다. 해제 시 `info->exmsg`가 있으면 `info->exmsg->flag`의 `Ex_PtrCancelled`로 취소 여부도 확인해주세요. 템플릿은 첫 인자의 타입이 `ExWidget`을 상속했는지만 검사합니다. 파생 타입을 첫 인자로 쓸 때는 리스너를 등록할 위젯이 실제로 그 타입인지 확인해주세요.

**C++ 버튼과 XML 이벤트**

`libexux`의 C++ 버튼 [ExButton](../../../libex2/exux/exbutton.h)은 `ExLabel`을 상속하며 위 예제처럼 `Ex_CbActivate` 리스너를 연결할 수 있습니다. XML의 `<Button>` 태그는 [ExXmlButton](../../../libex2/exux/exbasic.cpp)을 생성합니다. 이 위젯의 `onInput()`은 `Ex_CbButPress`, `Ex_CbButRelease`, `Ex_CbActivate`를 각각 [`ExEvent`](../../../libex2/exux/excore.h)의 `Press`, `Release`, `Click`으로 변환합니다.

[widgets.xml](../../../extkbldr/ui/widgets.xml)의 `btnOk`에는 `onClick="okClicked"`가 지정돼 있습니다. [빌더가 생성한 코드](../../../libex2/exux/excodegen.cpp)는 `on(ExEvent::Click, …)`으로 `void okClicked(ExBasic& sender, int32 value)`를 연결합니다. 버튼을 클릭하면 `value`에 `0`이 전달됩니다. `spnTemp`의 `onChange`는 `ExEvent::Change`에 연결되며 바뀐 온도가 전달됩니다. [ExBasic::on()](../../../libex2/exux/exbasic.h)은 위젯마다 이벤트별로 핸들러 하나를 저장합니다. 같은 이벤트에 다시 등록하면 이전 핸들러를 교체합니다.

### 8.4 윈도우 필터: 키보드 가로채기

필터는 위젯보다 먼저 원본 메시지를 받습니다. Qt의 `eventFilter()`가 `true`를 반환해 이벤트를 막는 것처럼, `Ex_Break`를 반환하면 위젯까지 가지 않습니다.

```cpp
#include <extk2.h>

void blockEscape(ExWindow& window) {
    window.addFilter([](void*, ExWindow*, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_KEYDOWN && info->exmsg->wParam == VK_ESCAPE)
            return Ex_Break;
        return Ex_Continue;
    }, nullptr);
}
```

### 8.5 일회성 콜백: Ex_Remove

필터가 기다리던 메시지를 받았을 때 `Ex_Remove`를 반환하면 그 등록만 해제됩니다. `Ex_Break | Ex_Remove`를 반환하면 현재 메시지의 처리도 여기서 끝납니다. [첫 배치 필터](appdemo-03.md#2-레이아웃-콜백)에서 `WM_CREATE`를 한 번만 처리하는 예를 확인하면 됩니다.

### 8.6 수신자의 수명과 연결 해제

![패널 파기 전에는 버튼 호출로 count가 1이 되고 파기 후에는 리스너가 해제되어 다시 호출해도 1을 유지합니다.](img/libex2-02-03-link.svg)

버튼보다 먼저 사라질 수 있는 패널은 `link()`로 연결해주세요. 아래 예제는 버튼과 패널이 서로 독립적인 경우를 보여 줍니다. 패널을 파기하면 그 패널의 리스너를 더 이상 호출하지 않습니다.

```cpp
#include <extk2.h>
#include <cassert>

struct Panel : ExWidget {
    int count = 0;
    uint32 onButton(ExWidget*, ExCbInfo* ci) {
        if (ci->type == Ex_CbActivate) ++count;
        return Ex_Continue;
    }
};

int main() {
    ExWidget button;
    Panel panel;
    button.init(nullptr, "button");
    panel.init(nullptr, "panel");
    ExLink link = button.link(&panel, &Panel::onButton, Ex_CbActivate);
    button.invokeListener(Ex_CbActivate);
    assert(link.linked() && panel.count == 1);
    panel.destroy();
    button.invokeListener(Ex_CbActivate);
    assert(!link.linked() && panel.count == 1);
    button.destroy();
}
```

`ExLink`를 복사해도 같은 등록을 가리킵니다. 복사본 중 하나에서 `unlink()`를 부르면 그 등록만 해제됩니다. 핸들을 버려도 등록은 유지됩니다. `lifetime()`이 없는 수신자는 `ExLife`를 멤버로 두고 `link(life.weak(), receiver, method, type)`로 등록할 수 있습니다. 연결 해제와 수명 무효화는 소유한 이벤트 루프에서 처리해주세요.

일반 `addListener()`, `addFilter()`, `addHandler()`는 수신자의 수명을 추적하지 않습니다. 수신자를 파기하기 전에 등록을 해제해주세요. 제거 요청 메시지를 큐에 넣기만 하면 실제 해제까지 시간이 걸립니다. [필터와 핸들러를 따로 해제하는 예](appdemo-03.md#6-모달-대화상자)를 참고하면 됩니다.

### 8.7 타이머

한 위젯에 표시와 숨김을 따로 예약하면 두 타이머가 같은 콜백을 호출할 수 있습니다. 첫 인자 `widget`은 두 번 모두 같은 위젯입니다. [`info->timer()`](../../../libex2/excu/excallback.h)를 확인하면 어떤 예약이 만료됐는지 알 수 있습니다.

![show와 hide가 같은 위젯을 전달해 Feedback::onEvent()를 호출합니다. show가 만료되면 hide를 예약하고 hide가 만료되면 루프를 끝냅니다.](img/libex2-02-04-timer-sender.svg)

다음 예제는 Main Watch에서 호출 순서만 검사합니다. 윈도우를 만들거나 위젯을 실제로 표시하고 숨기지는 않습니다. `show`와 `hide`는 각각 한 번만 실행됩니다.

```cpp
#include <extk2.h>
#include <cstdio>

static ExWatch mainWatch("Main");

struct Feedback {
    ExWidget sender;
    ExTimer show, hide;
    int phase = 0;

    uint32 onEvent(ExWidget* widget, ExCbInfo* info)
    {
        if (widget == &sender && phase == 0 && info->timer() == &show) {
            std::puts("same widget: show");
            phase = 1;
            hide.start(10U);
        } else {
            phase = (widget == &sender && phase == 1 && info->timer() == &hide) ? 2 : -1;
            std::printf("same widget: %s\n", phase == 2 ? "hide" : "unexpected");
            mainWatch.setHalt();
        }
        return Ex_Continue;
    }

    bool run()
    {
        show.init(&mainWatch, this, &Feedback::onEvent, &sender);
        hide.init(&mainWatch, this, &Feedback::onEvent, &sender);
        show.start(10U);
        mainWatch.process();
        show.fini();
        hide.fini();
        return phase == 2;
    }
};

int main(int argc, char* argv[])
{
    if (!ExModule::init(&mainWatch, argc > 0 ? argv[0] : "")) return 1;
    bool ok = false;
    if (mainWatch.init(16U, 0U) && mainWatch.enter()) {
        ok = Feedback().run();
        mainWatch.leave();
    }
    mainWatch.fini();
    ExModule::fini();
    return ok ? 0 : 1;
}
```

Linux x86-64에서 위 코드를 `extk-1.2/feedback.cpp`로 저장해주세요. [01편의 X11용 라이브러리](libex2-01.md#1-시작하기-헤더와-앱-골격)를 빌드한 뒤 `extk-1.2/`에서 실행하면 됩니다. 타이머와 메시지 예제에서는 툴킷의 `<extk2.h>`와 `libex2`만 사용합니다.

```sh
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    feedback.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o feedback
./feedback
```

`same widget: show` 다음에 `same widget: hide`가 출력됩니다. [`init()`](../../../libex2/excu/extimer.h)의 네 번째 인자로 넘긴 위젯과 수신자를 해제하기 전에 두 타이머의 `fini()`를 호출합니다. 실제 화면을 바꿀 때는 GUI 스레드에서 처리해주세요. [01편의 시계 위젯](libex2-01.md#8-extimer-타이머)은 `initBound()`로 위젯의 수명과 예약을 연결합니다.

### 8.8 I/O 알림과 Watch 훅

`ioAdd()`에 등록한 콜백은 감시 대상이 준비됐을 때 호출합니다. `hookStartup`과 `hookCleanup`은 워치 스레드가 루프를 시작하기 전과 끝낸 뒤에 호출합니다. [입출력 등록](libec2-03.md#6-감시-대상-등록하기)과 [워치 시험의 시작과 종료 훅](appdemo-02.md#21-워치-시험의-시작과-종료-훅)에서 각각의 호출 순서를 확인하면 됩니다.

### 8.9 스레드 간 전달

작업 스레드가 [메시지를 게시](libex2-01.md#10-메시지-exmsg-exemitmessage)한 뒤 GUI 스레드가 꺼내기 전에 수신자가 사라질 수 있습니다. 다음 예제에서는 두 스레드의 실행 시점에 영향을 받지 않도록 지역 [`ExMsgFifo`](../../../libex2/extk/exmessage.h)에 서로 다른 수명 토큰으로 명령 두 건을 넣고 첫 번째 수명만 끝냅니다.

| 시점 | 첫 번째 칸 | 두 번째 칸 |
| --- | --- | --- |
| 두 건 모두 게시 성공 | 명령 1, 토큰 `a` 유효 | 명령 2, 토큰 `b` 유효 |
| `first.invalidate()` 직후 | 명령 1, 토큰 `a` 만료 | 명령 2, 토큰 `b` 유효 |
| 첫 `getMessage(msg)` | 만료된 항목을 건너뜁니다. | 명령 2를 꺼냅니다. |

```cpp
#include <extk2.h>
#include <cstdio>

static bool checkMessages()
{
    ExMsgFifo queue;
    ExLife first, second;
    const ExWeakLife a = first.weak();
    const ExWeakLife b = second.weak();
    if (!queue.post(ExMsg(None, WM_COMMAND, 1U), a)
        || !queue.post(ExMsg(None, WM_COMMAND, 2U), b))
        return false;
    first.invalidate();
    ExMsg msg;
    if (!queue.getMessage(msg))
        return false;
    const bool empty = !queue.getMessage(msg);
    std::printf("posted: 1 2, delivered: %u, empty=%d\n",
        static_cast<unsigned>(msg.wParam), empty);
    return msg.message == WM_COMMAND && msg.wParam == 2U && empty;
}

int main() {
    return checkMessages() ? 0 : 1;
}
```

Linux x86-64에서 코드를 `extk-1.2/commands.cpp`로 저장하고 [타이머 예제](#87-타이머)와 같은 환경의 `extk-1.2/`에서 실행해주세요.

```sh
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    commands.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o commands
./commands
```

`posted: 1 2, delivered: 2, empty=1`이 출력됩니다. 첫 번째 [`getMessage(msg)`](../../../libex2/extk/exmessage.cpp)가 만료된 항목을 건너뛰고 두 번째 명령을 복사합니다. 다음 호출은 `false`를 반환하며 `msg`를 변경하지 않습니다. `ExMsgFifo::post()`는 메시지를 큐에만 넣습니다. 실제 앱에서 [`ExPostMessage(msg, life)`](libex2-03.md#4-작업-스레드에서-gui에-알리기)를 호출하면 필요할 때 `exWatchDisp`도 깨웁니다. `ExApp::runGui()` 실행 중에는 GUI 스레드에서 메시지를 처리합니다.

### 8.10 ExCallbackList로 만드는 명령 처리기

`ExCallbackList`는 위젯 없이도 쓸 수 있습니다. `invoke()`에 전달한 두 인자는 `const void*`이므로 호출자가 넘긴 데이터의 타입과 수명을 각 처리기에 맞춰야 합니다. [콘솔 명령 처리기](appdemo-03.md#9-콘솔-명령-처리기)에서는 명령을 처리한 콜백이 `Ex_Break`로 호출을 끝냅니다.

### 8.11 그리기와 출력 함수

위젯의 `drawFunc`에는 [ExDrawFunc](../../../libex2/extk/excbfunc.h)를, 윈도우의 `flushFunc`에는 `ExFlushFunc`를 지정합니다. [화면 출력 예제](appdemo-03.md#8-화면-출력-lcdout)에서 두 함수의 연결을 확인하면 됩니다.

위젯마다 `drawFunc`가 하나씩 있습니다. 여러 위젯에서 같은 함수를 쓰려면 각 위젯에 새 `ExDrawFunc`를 대입하고 함수 안에서 `wgtres`로 위젯을 구분합니다.

Draw 콜백에서는 위젯을 조작하면 안 됩니다. 현재 위젯과 다른 위젯의 상태를 읽고 전달받은 영역에만 그립니다. 위젯 이동, 표시 상태 변경, `damage()` 호출은 입력 처리기나 타이머에서 합니다.

## 9. 주의할 점과 한계

| 항목 | 설명 |
| --- | --- |
| 캡처 람다 | `fits()`로 크기와 정렬 등 저장 조건을 확인합니다. 참조로 캡처한 객체는 마지막 호출이 끝날 때까지 유지해주세요. |
| 수명 관리 | `link()`와 `initBound()`는 수신자 수명을 추적합니다. 일반 등록에서는 수신자와 데이터가 사라지기 전에 직접 해제해주세요. |
| 데이터 포인터 | 함수 + 데이터 형태에서 데이터는 저장할 때 `void*`가 됩니다. 등록할 때 넘긴 타입과 함수가 받는 타입이 맞는지는 작성자가 책임집니다. |
| 위젯 리스너 제거 | `removeListener(type, prio)`는 **타입과 우선순위**가 일치하는 첫 항목을 지웁니다. 한 타입에 여러 리스너를 걸 때는 우선순위를 다르게 주거나 `Ex_Remove`로 스스로 빠지게 해주세요. |
| 호출 중 콜백 추가 | 같은 목록의 가장 바깥쪽 호출이 끝난 후부터 새 콜백을 호출합니다. |
| 호출 인자 | `bind<S, C>()`의 두 타입은 `const`를 포함해 실제 호출 인자와 맞춰주세요. |

## 10. 정리

- **Photon에서:** 위젯별, 타입별 콜백 목록, 반환 코드로 하는 체인 제어, 콜백 정보 구조체, 필터와 핸들러, 모달 루프
- **Qt에서:** 멤버 함수 연결, 컴파일 타임 타입 검사, 스레드마다 따로 돌아가는 이벤트 루프
- libex2에서는 우선순위로 실행 순서를 정하고, `Ex_Remove`로 현재 등록을 해제하거나 `link()`로 수신자의 수명을 추적할 수 있습니다.

같은 함수를 여러 곳에서 쓸 때도 등록마다 별도 객체를 두면 다른 등록에 영향을 주지 않고 하나씩 해제할 수 있습니다.

## 마치며

버튼을 누르면 포커스가 이동하고, 버튼을 놓을 때 활성화 조건을 만족하면 카운터 값이 바뀝니다. 두 동작을 처리하는 리스너는 `info->type`으로 누름과 활성화를 구분하고, 반환 코드로 다음 리스너에 입력을 넘길지 정합니다.

다음 글에서는 콜백을 실행하는 이벤트 루프와 스레드 동기화를 담당하는 `ExWatch`를 살펴봅니다. 끝까지 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excu/excallback.h`, `excallback.cpp`, `extk-1.2/libex2/extk/excbfunc.h`)
- [[libec2-02] ExCallback의 구조와 호출 순서](libec2-02.md)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [appdemo의 멤버 위젯과 버튼 만들기](appdemo-03.md#1-멤버-위젯과-버튼-만들기)
- 라이선스: MPL-2.0
