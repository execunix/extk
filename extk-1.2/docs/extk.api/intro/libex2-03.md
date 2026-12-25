# [libex2-03] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교

[전체 목록](README.md) · [게시글 03](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=3) · [이전 글](libex2-02.md) · [다음 글](libex2-04.md)

## 개요

extk의 GUI 라이브러리 libex2는 화면을 사각형 위젯으로, 동작을 콜백으로 표현합니다. 이 글은 그 콜백 체계의 중심인 [`ExCallback`](../../../libex2/excallback.h)을 다룹니다. ExCallback은 **QNX Photon 위젯 라이브러리의 콜백 모델**과 **Qt의 Signal/Slot**을 참고해, 두 방식의 장점을 임베디드 환경에 맞게 가볍게 옮긴 것입니다.

[appdemo](../../../appdemo/src/view/wndmain.cpp)에서 `btns0-1` 버튼을 누르면 포커스가 옮겨 가고, 같은 버튼 위에서 놓으면 오른쪽 패널 `pan2`가 나타나거나 사라집니다. 두 동작은 모두 `WndMain::onActBtns()`에서 처리합니다. 앞부분에서 Photon, Qt와 설계를 비교하고, 뒷부분에서 한 리스너가 두 동작을 어떻게 구분하는지 살펴보겠습니다.

**핵심 요약**

- ExCallback은 Photon에서 위젯별·타입별 콜백 목록과 반환 코드에 따른 체인 제어를, Qt에서 멤버 함수 연결과 컴파일 타임 타입 검사를 가져왔습니다.
- 우선순위, `Ex_Remove`를 이용한 자기 제거, 수명을 추적하는 연결 덕분에 호출 순서와 해제 시점을 예측할 수 있습니다.
- `Ex_CbActivate`에 등록한 리스너 하나가 누름·해제·활성화를 모두 받고, `cbinfo->type`으로 동작을 구분합니다.

**목차**

1. [무엇을 가져왔나: Photon과 Qt](#1-무엇을-가져왔나-photon과-qt)
2. [한눈에 비교](#2-한눈에-비교)
3. [ExCallback의 구조](#3-excallback의-구조)
4. [반환 코드로 체인 제어](#4-반환-코드로-체인-제어)
5. [ExCbInfo](#5-excbinfo)
6. [콜백을 쓰는 곳](#6-콜백을-쓰는-곳)
7. [호출 순서와 우선순위](#7-호출-순서와-우선순위)
8. [사용법 (appdemo 예제)](#8-사용법-appdemo-예제)
9. [주의할 점과 한계](#9-주의할-점과-한계)
10. [정리](#10-정리)

## 1. 무엇을 가져왔나: Photon과 Qt

### QNX Photon에서 가져온 것

Photon의 위젯 콜백은 `int cb(PtWidget_t* widget, void* client_data, PtCallbackInfo_t* cbinfo)` 형태이고, `PtAddCallback(widget, Pt_CB_ACTIVATE, cb, data)`처럼 **위젯마다 콜백 종류별 목록**에 등록합니다. 콜백의 반환값(`Pt_CONTINUE`, `Pt_END`, `Pt_HALT`)으로 이벤트를 계속 넘길지, 여기서 끝낼지를 정합니다. 콜백 정보 구조체에는 이유(`reason`), 세부 이유(`reason_subtype`), 원본 이벤트(`event`), 콜백별 데이터(`cbdata`)가 들어 있습니다.

libex2에서는 다음과 같이 대응합니다.

- 위젯의 리스너 목록에 타입을 지정해 `widget->addListener(f, data, Ex_CbActivate)`로 등록합니다.
- 반환 코드로 체인 제어: `Ex_Continue`, `Ex_Break`, `Ex_Halt` 등
- 콜백 정보 구조체: `ExCbInfo{type, subtype, exmsg, data}`
- 원본 이벤트를 다루는 필터와 핸들러, 모달 루프(`ExModalBlock`), 위젯 플래그(`Ex_Selectable`, `Ex_AutoHighlight`, `Ex_Ghost`, `Ex_Blocked`)의 이름과 의미

### Qt Signal/Slot에서 가져온 것

Qt는 `connect(sender, &Sender::clicked, receiver, &Receiver::onClicked)`처럼 **객체의 멤버 함수를 그대로 연결**하고, 연결할 때 **컴파일러가 타입을 검사**합니다. 스레드 사이에서는 큐 연결(QueuedConnection)로 받는 쪽 스레드에서 슬롯이 실행되게 할 수 있습니다.

libex2가 가져온 것은 다음과 같습니다.

- 멤버 함수 연결: `widget->addListener(this, &MyWnd::onClick, Ex_CbActivate)`. Photon처럼 `void*`를 받아 캐스트하는 정적 함수를 따로 만들 필요가 없습니다.
- 컴파일 타임 타입 검사: 템플릿 생성자와 `static_assert`로 인자 타입을 검사합니다.
- 수신자의 수명을 추적하는 `widget->link(this, &MyWnd::onClick, Ex_CbActivate)`와 `ExTimer::initBound()`도 제공합니다.
- 스레드 간에는 `ExPostMessage()` 등으로 GUI 이벤트 루프에 작업을 보냅니다.

### 가져오지 않은 것

libex2는 Qt의 메타 오브젝트 컴파일러(moc) 없이 템플릿으로 함수를 연결합니다. `ExCallback` 값은 수신자를 소유하지 않습니다. 콜백 목록의 노드, 수명을 처음 관찰할 때 만드는 상태와 관리되는 연결에는 별도의 동적 할당이 있습니다.

## 2. 한눈에 비교

| 항목 | QNX Photon | Qt Signal/Slot | libex2 ExCallback |
| --- | --- | --- | --- |
| 등록 | `PtAddCallback(w, Pt_CB_xxx, f, data)` | `connect(s, &S::sig, r, &R::slot)` | `w->addListener(f, data, type)`, `w->link(obj, &C::m, type)` 등 |
| 호출 대상 | C 함수 + `void*` 데이터 | 멤버 함수, 함수, 람다(캡처 가능), 함수 객체 | 함수 + 데이터, 멤버 함수, **캡처 없는** 람다 |
| 타입 검사 | 없음 (`void*` 캐스트) | 컴파일 타임 (함수 포인터 문법) | 컴파일 타임 (템플릿, `static_assert`) |
| 추가 도구 | 없음 | moc 필요 (`Q_OBJECT`) | 별도 코드 생성 도구 없음 |
| 체인 제어 | 반환값 `Pt_CONTINUE` / `Pt_END` / `Pt_HALT` | 슬롯 반환값으로 다음 슬롯 호출을 중단하지 않음 | 반환값 `Ex_Continue` / `Ex_Break` / `Ex_Remove` / `Ex_Halt` |
| 자기 제거 | `PtRemoveCallback` 호출 | `disconnect` 또는 `Qt::SingleShotConnection`(Qt 6) | **`Ex_Remove` 반환**만으로 제거 |
| 호출 순서 | 우선순위 지정 없음 | 연결한 순서 | **우선순위**(0~255, 작을수록 먼저). 같으면 나중에 등록한 것 먼저 |
| 콜백 정보 | `PtCallbackInfo_t` | 시그널 인자 | `ExCbInfo` (+ 원본 메시지 `ExMsg`) |
| 스레드 간 | Photon 메시지 / 펄스 | QueuedConnection 자동 처리 | `ExPostMessage(msg, life)` 등으로 직접 전달 |
| 객체 소멸 시 | 위젯과 함께 콜백 목록 소멸 | 자동 연결 해제 | `link()`와 `initBound()`는 수신자 수명을 추적. 일반 등록은 직접 정리 |
| 콜백 1개 크기 | 함수 포인터 + 데이터 | 연결 객체(힙) | x86-64 Linux에서 측정한 `ExCallback` 값은 32바이트. 목록과 연결 비용 별도 |

## 3. ExCallback의 구조

### ExPolyFunc: 데이터 + 함수 포인터

![멤버 함수는 객체와 메서드를, 일반 함수는 데이터와 함수를 저장하고 호출 시 object와 info를 전달하는 두 경로](img/libex2-03-01-binding.svg)

[ExPolyFunc](../../../libex2/excallback.h)는 **데이터 포인터**와 **함수 포인터**를 값으로 저장합니다. 아래는 공통 필드와 연산자만 남긴 선언입니다. 빌드 설정에 따라 호출기 포인터도 들어갑니다.

```cpp
template <typename Ret, typename... Arg>
struct ExPolyFunc {
    class Any {};
    typedef Ret (Any::*ThisFunc)(Arg...);    // 멤버 함수 포인터
    typedef Ret (*FuncPtr)(void*, Arg...);   // 일반 함수 포인터
    void* data;
    union { ThisFunc func; FuncPtr vfunc; };
    // 생성자와 플랫폼별 호출기 생략
    Ret operator () (Arg... arg) const;       // 호출
    bool operator == (const ExPolyFunc&) const;   // func와 data가 같으면 같은 콜백
    operator bool () const;                   // 비어 있는지 검사
};
```

하나의 저장 형식으로 두 가지 연결을 모두 받습니다.

| 생성 형태 | 호출 모양 | 쓰는 곳 |
| --- | --- | --- |
| `ExCallback(obj, &Class::method)` | `obj->method(object, cbinfo)` | Qt 슬롯처럼 멤버 함수 연결 |
| `ExCallback(func, data)` | `func(data, object, cbinfo)` | Photon 콜백처럼 함수 + 데이터 연결, 정적 함수, 캡처 없는 람다 |

인자 순서가 반대인 점(**객체가 먼저면 멤버 함수, 함수가 먼저면 일반 함수**)으로 두 형태를 구분합니다.

### 값 타입이라 할 수 있는 것

- **복사와 대입:** `ExCallback cb3 = cb1;`처럼 자유롭게 복사하고 배열이나 구조체 멤버로 둘 수 있습니다.
- **비교:** `removeFilter(ExCallback(this, &MyWnd::onFilter))`처럼 등록할 때와 같은 식으로 필터를 제거할 수 있습니다. `link()`로 만든 개별 연결은 `ExLink`로 구분합니다.
- **빈 콜백 검사:** `if (cb) cb(obj, info);`
- **저장 방식:** 콜백 값에 함수와 수신자 주소를 담습니다. 값을 복사해도 수신자의 수명은 연장되지 않습니다.

### 플랫폼별 호출 방식

함수 포인터를 같은 공용체에 저장하되, 호출 방식은 [`exconfig.h`](../../../libex2/exconfig.h)의 `EX2CONF_DISABLE_STDCALL` 값에 따라 달라집니다.

| 환경 | 방식 |
| --- | --- |
| `_MSC_VER` 또는 `STDCPP_EABI`가 정의된 빌드 | 설정값 0. `data`를 객체 주소로 사용해 멤버 함수 포인터로 호출 |
| 그 밖의 빌드 (예: Linux x86-64 GCC) | 설정값 1. `invoker`에 `thisfunc` 또는 `funcptr`를 저장해 두 종류를 구분합니다. Linux x86-64 GCC에서 측정한 `sizeof(ExCallback)`은 32바이트입니다. |

> 이 방식은 C++ 표준이 보장하는 동작이 아니라, 지원하는 플랫폼별로 맞춘 구현입니다. 새 컴파일러나 아키텍처로 옮길 때는 8.1절처럼 유효한 객체를 두고 멤버 함수와 일반 함수의 호출 결과를 먼저 확인해주세요.

### 시그니처별 콜백 타입

| 타입 | 시그니처 | 용도 |
| --- | --- | --- |
| `ExCallback` | `uint32 (A*, B*, C*)` | 위젯 리스너, 윈도우 필터와 핸들러, 타이머, `ExCallbackList` |
| `ExDrawFunc` | `void (A*, ExCanvas*, const ExWgtRes*, const ExRegion*)` | 위젯 그리기 |
| `ExFlushFunc` | `void (A*, W*, const ExRegion*)` | 윈도우 캔버스를 화면에 출력 |
| `ExNotify` | `uint32 (A*, B*)` | fd I/O 알림 (`ExWatch::ioAdd`) |
| `ExHookProc` | `uint32 (A*, uint32)` | Watch 스레드 시작, 처리, 종료 훅 |
| `ExThread::Proc` | `uint32 (A*, B*)` | 스레드 본체 |

모두 같은 `ExPolyFunc` 위에 만든 것이라 쓰는 법이 같습니다. 새 시그니처가 필요하면 같은 방식으로 하나 더 정의하면 됩니다.

## 4. 반환 코드로 체인 제어

Photon처럼 반환값으로 다음 호출을 제어합니다. 호출한 쪽이 독립 목록인지, 위젯이나 Watch인지에 따라 중단 범위가 달라집니다.

| 반환값 | 값 | 의미 | Photon 대응 |
| --- | --- | --- | --- |
| `Ex_Continue` | 0x00 | 다음 콜백으로 계속 | `Pt_CONTINUE` |
| `Ex_Break` | 0x02 | 현재 목록의 나머지 호출 생략. 등록은 유지 | `Pt_END` |
| `Ex_Remove` | 0x01 | 이 콜백을 제거하고 다음 콜백으로 진행 | - |
| `Ex_End` | 0x03 | `Ex_Remove \| Ex_Break` | - |
| `Ex_Halt` | 0x80 | 위젯이나 타이머에서는 담당 Watch의 종료 요청. 독립 목록에서는 순회를 끝내고 호출자에게 전달 | `Pt_HALT`와 비슷 |

비트 플래그라 `return Ex_Break | Ex_Remove;`처럼 조합할 수 있습니다. 타이머에서는 `Ex_Remove`나 `Ex_Break`를 반환하면 다음 자동 반복을 생략합니다. 타이머 객체는 그대로 남습니다.

**어디까지 중단되는지는 호출자가 결정합니다.** [윈도우 메시지 처리기](../../../libex2/exwproc.cpp)는 윈도우 필터의 `Ex_Break`를 검사해 기본 처리와 핸들러를 건너뜁니다. 반면 버튼을 누를 때는 위젯 리스너 목록의 반환값을 버리고 누름 대상이 여전히 유효한지 검사합니다. [독립 콜백 목록](../../../libex2/excallback.cpp)은 `Ex_Halt`를 받으면 `Ex_End` 비트를 더해 반환하며 Watch를 직접 중지하지 않습니다.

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

[`set(type)`과 `set(type, subtype)`](../../../libex2/excallback.h)은 지정한 필드만 바꿉니다. 이전 메시지와 데이터를 지우려면 `ci.set(type, 0U, nullptr)`처럼 세 번째 인자까지 지정해주세요.

[타이머 실행기](../../../libex2/extimer.cpp)는 `ExCbInfo(Ex_CbTimer, 0, nullptr, timer)`를 전달합니다. 따라서 `exmsg`는 비어 있고 `data`는 타이머를 가리킵니다. 멤버 함수의 첫 인자는 `init()`에서 별도로 지정한 객체가 있으면 그 객체이고, 생략하면 타이머입니다.

## 6. 콜백을 쓰는 곳

| 위치 | 등록 / 제거 | 호출 조건 |
| --- | --- | --- |
| 위젯 리스너 | `link(…)` / `unlink()` 또는 `addListener(…)` / `removeListener(type, prio)` | 지정한 타입으로 리스너 목록을 호출할 때 |
| 윈도우 필터 | `addFilter(…, prio)` / `removeFilter(cb)` | 일반 윈도우 메시지의 기본 처리 **전** (Qt의 이벤트 필터에 해당) |
| 윈도우 핸들러 | `addHandler(…, prio)` / `removeHandler(cb)` | 필터와 기본 처리가 중단되지 않고 `ExWindow`와 핸들이 유효할 때 |
| 타이머 | `init()` 또는 `initBound()` 후 `start()` / `stop()` | 지정한 Watch에서 만료 시 실행 |
| I/O 알림 | `ExWatch::ioAdd(…, fd, events)` / `ioDel(fd)` | Linux fd 이벤트 또는 Windows HANDLE 신호 |
| Watch 훅 | `hookStartup`, `hookProcess`, `hookCleanup` | Watch 스레드 시작, 루프, 종료 |
| 독립 목록 | `ExCallbackList::add` / `remove` / `invoke` | 앱이 직접 `invoke()`할 때 (자체 이벤트 버스) |
| 타입별 독립 목록 | `ExListenerList::add(…, type)` / `invoke(type, …)` | 앱이 직접 호출. 위젯 리스너와 같은 구조 |

콜백 목록 하나에는 `std::list`가 쓰이며, 항목마다 우선순위와 내부 상태 플래그가 붙습니다.

## 7. 호출 순서와 우선순위

[위젯 리스너, 윈도우 필터와 핸들러, 독립 콜백 목록](../../../libex2/excallback.cpp)은 다음 규칙을 따릅니다.

- 등록 함수의 마지막 인자 `prio`(0~255, 기본값 5)가 **작을수록 먼저** 호출됩니다.
- 우선순위가 같으면 **나중에 등록한 콜백이 먼저** 호출됩니다. 그래서 나중에 열린 대화상자의 필터가 기존 윈도우 필터보다 먼저 키 입력을 받습니다.
- 제거한 항목은 즉시 건너뛰고, 실제 목록 노드는 가장 바깥쪽 호출이 끝날 때 지웁니다.
- 같은 목록의 순회 중 추가한 항목에는 `fHoldOff` 표시를 합니다. 중첩 호출에서도 건너뛰며 가장 바깥쪽 호출이 끝나야 활성화됩니다.

아래 코드는 같은 우선순위의 등록 순서와 자기 제거를 두 번의 호출로 확인합니다.

![2, 3, 1, 9 순서로 등록한 콜백을 처음에는 1, 3, 2, 9 순서로 호출하고 9가 스스로 제거된 뒤에는 1, 3, 2만 호출합니다.](img/libex2-03-02-priority.svg)

```cpp
#include <ex.h>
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

Linux x86-64에서 X11용 디버그 정적 라이브러리를 빌드했다면 `extk-1.2`에서 다음과 같이 실행해주세요. 코드는 `/tmp/priority.cpp`로 저장합니다. 두 검사를 모두 통과하면 출력 없이 정상 종료합니다.

```sh
g++ -std=c++17 -DCONF_X11 -Ilibex2 /tmp/priority.cpp out/dbg/libex2_x11_x64.a \
    $(pkg-config --cflags --libs cairo x11 libpng libjpeg freetype2) -pthread -o /tmp/priority
/tmp/priority
```

## 8. 사용법 (appdemo 예제)

아래 예제는 extk 저장소의 `extk-1.2/appdemo`에서 가져와 핵심만 남긴 것입니다.

### 8.1 네 가지 연결 형태

[`poly_test()`](../../../appdemo/src/appdemo.cpp)의 멤버 함수, 정적 함수, 일반 함수 연결과 복사를 한 예제로 묶었습니다. 네 번째 연결 형태인 람다는 다음 절에서 살펴봅니다. 여기서는 수신자 객체를 만들고 호출 결과를 직접 검사합니다.

```cpp
#include <ex.h>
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
    ExCallback copy = member;
    ExCallback empty;
    assert(copy == member && !empty);

    ExCallbackList list;
    list.add(copy, 9U);
    list.add(&CbTest::onTest2, &receiver, 9U);
    list.add(&onTimer4, &receiver.calls, 9U);
    list.invoke(&timer, &info);
    assert(receiver.calls == 3);
}
```

위 예제의 `timer`는 호출할 때 넘기는 대상입니다. `start()`로 예약하지 않아도 `list.invoke()`를 부르면 그 자리에서 세 콜백이 실행됩니다.

### 8.2 람다

캡처 없는 람다는 함수 포인터로 바뀌므로 쓸 수 있습니다. 위젯, `ExWindow`, 타이머의 등록 함수에는 `void*` 데이터를 받는 전용 오버로드가 있어 람다를 바로 넘길 수 있습니다.

```cpp
// WndMain::start() - 람다 리스너
addListener([](void* data, ExWidget* widget, ExCbInfo* cbinfo)->uint32 {
    dprint("%s Activate %d,%d\n", widget->getName(), cbinfo->type, cbinfo->subtype);
    return Ex_Continue; }, this, Ex_CbActivate);

// 람다 타이머 (타이머 자체의 사용자 데이터 u32[]를 상태로 사용)
static ExTimer timerTest;
timerTest.init(&gWatchMap, [](void* d, ExTimer* t, ExCbInfo*)->uint32 {
    dprint("timerTest: %u\n", (t->u32[0])++);
    return Ex_Continue; }, (void*)0);
timerTest.start(1U, 1000U);
```

데이터 타입을 `int32*` 등으로 지정한 람다는 템플릿 인자 추론이 되지 않으므로, 앞에 `+`를 붙이거나 함수 포인터 변수에 담아 넘깁니다.

```cpp
int32 data = 0x1234;
ExCallbackList cblist;
uint32 (*func_ptr)(int32*, ExTimer*, ExCbInfo*) =
    [](int32* data, ExTimer* t, ExCbInfo* ci)->uint32 { return 0U; };
cblist.add(ExCallback(func_ptr, &data));                       // appdemo 방식
cblist.add(+[](int32* d, ExTimer* t, ExCbInfo* c)->uint32 { return 0U; }, &data);   // + 사용
```

> Qt와 달리 **캡처하는 람다는 쓸 수 없습니다.** 상태가 필요하면 데이터 포인터(두 번째 인자)로 넘기거나 멤버 함수를 써주세요.

### 8.3 위젯 리스너: 한 함수로 여러 위젯 처리

![버튼을 누르고 놓을 때의 콜백과 누름 대상이 유지되고 취소되지 않은 경우에만 활성화하는 분기](img/libex2-03-03-activation.svg)

[`WndMain::initBtn()`](../../../appdemo/src/view/wndmain.cpp)은 여러 버튼에 같은 멤버 함수를 연결합니다. `onActBtns()`에서 첫 인자로 버튼을 식별하고 `cbinfo->type`으로 동작을 고릅니다.

```cpp
bool WndMain::initBtn(ExWidget* parent, ExWidget* btn, const char* name) {
    btn->init(parent, name, NULL);
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);
    btn->drawFunc = ExDrawFunc(this, &WndMain::onDrawBtns);
    btn->addListener(this, &WndMain::onActBtns, Ex_CbActivate);
    return true;
}

uint32 WndMain::onActBtns(ExWidget* widget, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbButPress)
        giveFocus(widget);
    if (widget == &btns0[1] && cbinfo->type == Ex_CbActivate) {
        panes[2].setVisible(!panes[2].isFlagVisible());
        return Ex_Continue;
    }
    if (widget == &btns0[4] && cbinfo->type == Ex_CbActivate)
        return Ex_Halt;                         // GUI 루프 종료 요청
    return Ex_Continue;
}
```

`Ex_CbActivate`에 등록한 리스너에는 누름, 이동, 해제, 활성화 등이 들어옵니다. 실제 동작은 `cbinfo->type`으로 구분합니다. 해제 시 `cbinfo->exmsg`가 있으면 `cbinfo->exmsg->flag`의 `Ex_PtrCancelled`로 취소 여부도 확인해주세요. 첫 인자로 파생 위젯 타입을 쓸 때는 등록 대상이 실제로 그 타입인지 확인해야 합니다. 템플릿 검사는 `ExWidget`을 상속했는지까지 확인합니다.

### 8.4 윈도우 필터: 키보드 가로채기

필터는 위젯보다 먼저 원본 메시지를 받습니다. Qt의 `eventFilter()`가 `true`를 반환해 이벤트를 막는 것처럼, `Ex_Break`를 반환하면 위젯까지 가지 않습니다.

```cpp
addFilter(this, &WndMain::onFilter);

uint32 WndMain::onFilter(WndMain* w, ExCbInfo* cbinfo) {
    if (cbinfo->exmsg->message == WM_KEYDOWN) {
        switch (cbinfo->exmsg->wParam) {
        case VK_UP:     moveFocus(Ex_DirUp); break;
        case VK_ESCAPE: ExQuitMainLoop(); return Ex_Halt;
        }
    }
    return Ex_Continue;
}
```

### 8.5 일회성 콜백: Ex_Remove

[첫 배치 필터](../../../appdemo/src/view/wndmain.cpp)는 `WM_CREATE`를 처리한 뒤 `Ex_Remove`로 자신을 제거하고 `Ex_Break`로 이 메시지의 처리를 끝냅니다. 아래는 Linux의 첫 배치 경로입니다.

```cpp
addFilter([](void* data, ExWindow* window, ExCbInfo* cbinfo)->uint32 {
    if (cbinfo->exmsg->message == WM_CREATE) {
        cbinfo->exmsg->lResult = 0;
        ExRect rc(0, 0, env.wnd.w, env.wnd.h);
        (void)window->layout(rc);
        return Ex_Break | Ex_Remove;
    }
    return Ex_Continue; }, this);
```

### 8.6 수신자의 수명과 연결 해제

![패널 파기 전에는 버튼 호출로 count가 1이 되고 파기 후에는 리스너가 해제되어 다시 호출해도 1을 유지합니다.](img/libex2-03-04-link.svg)

버튼보다 먼저 사라질 수 있는 패널은 `link()`로 연결해주세요. 아래 예제는 버튼과 패널이 서로 독립적인 경우를 보여 줍니다. 패널을 파기하면 그 패널의 리스너를 더 이상 호출하지 않습니다.

```cpp
#include <ex.h>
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

`ExLink`를 복사해도 같은 등록을 가리킵니다. 복사본 중 하나에서 `unlink()`를 부르면 그 등록만 해제됩니다. 핸들을 버려도 등록은 유지됩니다. `lifetime()`이 없는 수신자는 `ExLife`를 멤버로 두고 `connect(life.weak(), receiver, method, type)`로 등록할 수 있습니다. 연결 해제와 수명 무효화는 소유한 이벤트 루프에서 처리해주세요.

일반 `addListener()`, `addFilter()`, `addHandler()`는 수신자의 수명을 추적하지 않습니다. appdemo의 `WgtSetup`처럼 부모 윈도우의 필터와 핸들러를 등록했다면 수신자를 파기하기 전에 다음처럼 해제해주세요. 제거 요청 메시지만 큐에 넣으면 실제 처리까지 시간이 걸립니다.

```cpp
window->removeFilter(ExCallback(this, &WgtSetup::onFilter));
window->removeHandler(ExCallback(this, &WgtSetup::onHandler));
```

[`WndMain::onFilter()`](../../../appdemo/src/view/wndmain.cpp)는 20번째 호출에서 윈도우 핸들러를 제거하고 40번째 호출에서 다시 등록합니다. 이때 수정하는 핸들러 목록은 지금 순회 중인 필터 목록과 별개입니다.

### 8.7 타이머

```cpp
// 멤버 함수 타이머, 기본 Watch(nullptr) 사용
timerToy.init(NULL, this, &WndMain::onTimerToy, this);   // 마지막 인자: 콜백의 object
timerToy.start(1U, 50U);                                 // 1ms 뒤 시작, 50ms 주기

// 다른 스레드의 타이머: 워치독 갱신 (wdmgr.cpp)
wdtimer.init(&gWatchDev, this, &Watchdog::on_alive);
wdtimer.start(1000U, 1000U);
```

`timerToy`는 기본 Watch에서 실행됩니다. 위 예제의 마지막 인자가 `this`이므로 `onTimerToy()`의 첫 인자는 `WndMain*`입니다. Linux에서 워치독 장치 설정에 성공한 경우에만 [`wdtimer`](../../../appdemo/src/wdmgr.cpp)를 `gWatchDev`에 등록합니다. 다른 스레드에서 GUI에 일을 요청할 때는 메시지를 사용해주세요(8.9).

수신자와 같은 Watch에서 타이머를 쓸 때는 다음과 같이 수명을 연결할 수 있습니다. `initBound()`의 멤버 함수는 첫 인자로 `ExTimer*`를 받습니다. 수신자를 파기하면 이후 반복이 취소됩니다. 콜백 안에서 `stop()`을 호출해도 반복이 취소됩니다.

```cpp
#include <ex.h>

struct Meter : ExWidget {
    ExTimer timer;
    void begin(ExWatch* watch) {
        timer.initBound(watch, this, &Meter::tick);
        timer.start(100U, 100U);
    }
    uint32 tick(ExTimer*, ExCbInfo*) {
        damage();
        return Ex_Continue;
    }
};
```

### 8.8 I/O 알림과 Watch 훅

```cpp
// 표준 입력과 명령 FIFO 감시 (watch.cpp)
ioAdd(this, &WatchApp::on_cmdline, STDIN_FILENO, EPOLLIN);
ioAdd(this, &WatchApp::on_cmdline, app_fifo, EPOLLIN);

// 보조 Watch 스레드의 시작과 종료 훅
hookStartup = ExHookProc(this, &WatchDev::startup);
hookCleanup = ExHookProc(this, &WatchDev::cleanup);
```

### 8.9 스레드 간 전달

GUI 스레드에서 윈도우 핸들과 수명 토큰을 준비해 작업 스레드에 복사해 둡니다. 작업 스레드는 위젯을 직접 읽지 않고 결과를 내부 큐에 넣습니다.

```cpp
#include <ex.h>

bool postResult(HWND hwnd, ExWeakLife life, uint32 command) {
    return ExPostMessage(ExMsg(hwnd, WM_COMMAND, command, 0LL), life);
}
```

`hwnd`와 `life`는 각각 `window->getHwnd()`와 `window->lifetime()`으로 얻습니다. 수명이 만료된 메시지는 전달하지 않습니다. 이 토큰은 메시지의 `lParam`에 담은 임의의 포인터까지 보호하지 않으므로 별도 소유권이 필요한 데이터는 전달 방식을 따로 정해주세요.

### 8.10 ExCallbackList로 만드는 명령 처리기

위젯과 상관없는 콜백 체인도 같은 규칙으로 만들 수 있습니다. Linux용 appdemo는 [표준 입력과 FIFO로 받은 명령](../../../appdemo/src/watch.cpp)을 `ExCallbackList`로 처리합니다. 자기 명령이면 `Ex_Break`로 체인을 끝내고, 아니면 다음 처리기로 넘깁니다. Photon의 콜백 체인 모델을 앱 내부 이벤트 버스로 쓰는 예입니다.

```cpp
ExCallbackList cmdline_callback_list;

static uint32 cmdline_halt(void*, const int32* argc, const char** argv) {
    if (0 == exstrcmp(argv[0], "halt")) {
        gWatchApp.setHalt();
        return Ex_Break;            // 처리 완료
    }
    return Ex_Continue;             // 다음 처리기로
}

cmdline_callback_list.add(cmdline_halt, (void*)0);
cmdline_callback_list.add(cmdline_dprint, (void*)0);
cmdline_callback_list.add(cmdline_coverage, (void*)0);

// 명령 한 줄을 받으면
cmdline_callback_list.invoke(&argc, &argv[0]);
```

[세 명령 처리기](../../../appdemo/src/appdemo.cpp)는 기본 우선순위가 같아 `cmdline_coverage` → `cmdline_dprint` → `cmdline_halt` 순으로 호출됩니다. `halt` 명령으로 GUI 루프가 끝나는 이유는 마지막 처리기가 `gWatchApp.setHalt()`를 호출하기 때문입니다. `Ex_Break`는 그 명령의 목록 순회만 중단합니다.

`ExCallbackList`는 두 인자를 `const void*`로 받습니다. 호출자가 넘긴 `argc`, `argv`의 실제 타입과 수명을 각 처리기의 인자에 맞춰야 합니다.

### 8.11 그리기와 출력 함수

```cpp
btn->drawFunc = ExDrawFunc(this, &WndMain::onDrawBtns);      // 멤버 함수
label1.drawFunc = ExDrawFunc(drawName, (void*)30);             // 함수 + 데이터 (투명도 값)
gWndMain->flushFunc = ExFlushFunc(&gLcdOut, &LcdOut::onFlush); // 다른 객체의 멤버 함수
```

`ExDrawFunc`는 하나만 저장하는 값이므로 대입하면 바뀝니다. 같은 그리기 함수를 여러 위젯이 함께 쓰고, 함수 안에서 `wgtres`로 어느 위젯인지 구분하는 방식이 일반적입니다.

## 9. 주의할 점과 한계

| 항목 | 설명 |
| --- | --- |
| 캡처 람다 불가 | 함수 포인터로 바뀌는 람다만 됩니다. 상태는 데이터 포인터로 넘겨주세요. |
| 수명 관리 | `link()`와 `initBound()`는 수신자 수명을 추적합니다. 일반 등록에서는 수신자와 데이터가 사라지기 전에 직접 해제해주세요. |
| 데이터 포인터 | 함수 + 데이터 형태에서 데이터는 저장할 때 `void*`가 됩니다. 등록할 때 넘긴 타입과 함수가 받는 타입이 맞는지는 작성자가 책임집니다. |
| 위젯 리스너 제거 | `removeListener(type, prio)`는 함수가 아니라 **타입과 우선순위**가 같은 첫 항목을 지웁니다. 한 타입에 여러 리스너를 걸 때는 우선순위를 다르게 주거나 `Ex_Remove`로 스스로 빠지게 해주세요. |
| 호출 중 콜백 추가 | 같은 목록의 가장 바깥쪽 호출이 끝난 후부터 새 콜백을 호출합니다. |
| ABI 의존 | 3절의 호출 방식은 플랫폼별 구현입니다. 새 플랫폼에서는 먼저 시험해주세요. |

## 10. 정리

- **Photon에서:** 위젯별, 타입별 콜백 목록, 반환 코드로 하는 체인 제어, 콜백 정보 구조체, 필터와 핸들러, 모달 루프
- **Qt에서:** 멤버 함수 연결, 컴파일 타임 타입 검사, 스레드마다 따로 돌아가는 이벤트 루프
- libex2는 우선순위, `Ex_Remove`로 하는 자기 제거, 값 비교에 의한 제거와 수명을 추적하는 연결을 제공합니다.

결과적으로 ExCallback은 Qt처럼 편하게 연결하면서도 Photon처럼 단순하고 예측 가능한 콜백 체인을 임베디드 환경에서 가볍게 쓰도록 만든 설계입니다.

## 마치며

ExCallback을 사용하면 Qt처럼 멤버 함수를 바로 연결하면서도 Photon처럼 호출 순서와 반환 코드가 분명한 콜백 체인을 얻을 수 있습니다. 별도의 코드 생성 도구가 필요 없어 빌드 과정이 단순하고, 교차 컴파일 환경에도 그대로 옮길 수 있습니다.

다음 글에서는 콜백을 실행하는 이벤트 루프와 스레드 동기화를 담당하는 `ExWatch`를 살펴봅니다. 끝까지 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excallback.h`, `excallback.cpp`)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [[libex2-02] extk appdemo 예제 사용법 (extk 1.2)](libex2-02.md)
- 라이선스: GPL-2.0+
