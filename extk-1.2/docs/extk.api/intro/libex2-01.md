# [libex2-01] libex2 API 레퍼런스 (extk 1.2)

[전체 목록](README.md) · [게시글 01](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=1) · [다음 글](libex2-02.md)

## 개요

**libex2**는 extk(ExeCUnix Toolkit) 1.2의 핵심 라이브러리로, 임베디드 Linux와 Windows에서 동작하는 경량 C++ GUI 툴킷입니다. 이름 그대로 "*사각형과 콜백의 세계*"를 지향합니다. 화면은 사각형 위젯의 트리로, 동작은 콜백으로 표현합니다. 렌더링은 Cairo, 이벤트 루프는 epoll(Linux)과 Win32 메시지를 기반으로 합니다.

이 문서는 [libex2 공개 헤더](../../../libex2/ex.h)를 기준으로 정리한 API 레퍼런스입니다. 1절에서는 작은 윈도우를 직접 만들고, 이어서 입력 처리와 위젯의 수명, 화면 갱신에 쓰는 API를 살펴봅니다. 각 클래스의 전체 원형과 예제는 [한국어 레퍼런스](../../refdoc/ko/api/)에서 확인해주세요.

**핵심 요약**

- 주요 API는 `ex.h` 하나만 포함하면 쓸 수 있고, `ExApp`이 초기화와 메인 루프를, `ExWindow`가 위젯 트리의 루트와 캔버스를 맡습니다.
- 화면은 `ExWidget`의 트리로 구성하고, 입력과 그리기는 위젯에 등록한 리스너와 `ExDrawFunc`로 처리합니다.
- 타이머는 `ExTimer`로 예약하고, 작업 스레드는 `ExWatch`, `ExMsg`와 동기화 객체로 GUI와 연결합니다.

**목차**

1. [시작하기: 헤더와 앱 골격](#1-시작하기-헤더와-앱-골격)
2. [기본 타입과 반환 코드](#2-기본-타입과-반환-코드)
3. [콜백 시스템: ExCallback, ExCbInfo](#3-콜백-시스템-excallback-excbinfo)
4. [ExApp: 초기화와 메인 루프](#4-exapp-초기화와-메인-루프)
5. [ExWidget: 위젯 트리](#5-exwidget-위젯-트리)
6. [ExWindow: 최상위 윈도우](#6-exwindow-최상위-윈도우)
7. [그리기: ExCanvas, ExCairo, ExDrawFunc](#7-그리기-excanvas-excairo-exdrawfunc)
8. [ExTimer: 타이머](#8-extimer-타이머)
9. [ExWatch / ExThread: 이벤트 루프 스레드](#9-exwatch--exthread-이벤트-루프-스레드)
10. [메시지: ExMsg, ExEmitMessage](#10-메시지-exmsg-exemitmessage)
11. [동기화: ExEvent, ExMutex, ExAutoLock](#11-동기화-exevent-exmutex-exautolock)
12. [기하와 리전: ExPoint, ExRect, ExBox, ExRegion](#12-기하와-리전-expoint-exrect-exbox-exregion)
13. [이미지: ExImage](#13-이미지-eximage)
14. [RTTI 대체: ExObject](#14-rtti-대체-exobject)

## 1. 시작하기: 헤더와 앱 골격

이 글에서 쓰는 libex2의 주요 API는 `ex.h`로 불러옵니다.

```cpp
#include "ex.h"   // exapp.h, excairo.h, exwidget.h, exwindow.h, extimer.h, exwatch.h ...
```

앱의 기본 흐름은 **초기화 → 윈도우와 위젯 생성 → 메인 루프 → 정리**입니다.

![GUI 스레드가 X11 연결을 감시하고 윈도우를 만든 뒤 메시지 전달, 타이머 호출, 화면 갱신과 입력 대기를 반복하는 순서](img/libex2-01-01-x11-loop.svg)

다음 Linux X11 예제는 24/32비트 TrueColor 화면과 호환되는 32비트 픽셀 배치를 가정합니다. 왼쪽 위의 밝은 사각형을 눌렀다 놓으면 종료합니다. 예제는 800×480 캔버스를 유지합니다. 회전이 필요한 화면에서는 [appdemo의 LcdOut](../../../appdemo/src/lcdout.cpp)처럼 변환 과정을 추가해주세요.

```cpp
#include <ex.h>
#include <X11/Xutil.h>

static ExWatch gWatchApp("Gui");

static void flushX11(void*, ExWindow* window, const ExRegion*) {
    ExRegion painted;
    window->render(painted);
    auto& x = ExApp::x11;
    if (!painted.empty()) {
        auto& gc = window->canvas->gc;
        cr_surface_flush(gc.crs);
        XImage* image = XCreateImage(x.display, x.visual, x.depth, ZPixmap, 0,
            reinterpret_cast<char*>(gc.bits), gc.width, gc.height, 32, gc.bpl);
        if (image) {
            if (image->bits_per_pixel == 32 && image->bytes_per_line == gc.bpl) {
                const ExBox& b = painted.extent;
                XPutImage(x.display, window->getHwnd(), DefaultGC(x.display, x.screen),
                          image, b.l, b.t, b.l, b.t, b.width(), b.height());
            }
            image->data = nullptr;    // 픽셀 메모리는 캔버스가 소유
            XDestroyImage(image);
            XFlush(x.display);
        }
    }
    onXeventSample(&gWatchApp, nullptr);  // Xlib에 이미 들어온 이벤트도 처리
}

static uint32 onActivate(void*, ExWidget*, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        ExQuitMainLoop();             // 메인 루프 종료 요청
        return Ex_Break;
    }
    return Ex_Continue;
}

static void drawBkgd(void*, ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    const double shade = wgt == ExApp::mainWnd ? .2 : .8;
    cr.fill_rect_rgba(ExCairo::Rect(wgt->calcRect()), ExCairo::Color(shade, shade, shade));
}

static int runWindow() {
    ExWindow* wnd = ExWindow::create("Main", 800, 480);
    ExApp::mainWnd = wnd;
    wnd->canvas = new ExCanvas;
    if (!wnd->canvas->init(wnd)) return 1;
    wnd->drawFunc = ExDrawFunc(drawBkgd, static_cast<void*>(nullptr));
    wnd->flushFunc = ExFlushFunc(flushX11, static_cast<void*>(nullptr));
    wnd->addFilter([](void*, ExWindow* window, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_SIZE) return Ex_Break;
        if (info->exmsg->message != WM_PAINT) return Ex_Continue;
        // 가려졌던 윈도우가 드러나면 다음 flush()에서 전체를 다시 그립니다.
        window->canvas->update.setRect(ExBox(0, 0, 800, 480));
        return Ex_Break;
    }, nullptr);

    ExRect rc(100, 100, 120, 40);
    ExWidget* btn = ExWidget::create(wnd, "button", &rc);
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight);
    btn->drawFunc = ExDrawFunc(drawBkgd, static_cast<void*>(nullptr));
    btn->addListener(onActivate, static_cast<void*>(nullptr), Ex_CbActivate);

    if (!wnd->showWindow(0UL, 0, 0)) return 1;
    wnd->flush();
    return ExMainLoop();
}

int main(int argc, char* argv[]) {
    ExApp::init(&gWatchApp, argc, argv);
    if (!gWatchApp.init(16UL, 0UL)) ExApp::fini(1);
    gWatchApp.enter();
    int result = 1;
    const bool connected = ExApp::initX11(&gWatchApp);
    if (connected) {
        int fd = ConnectionNumber(ExApp::x11.display);
        if (gWatchApp.ioAdd(&onXeventSample, &gWatchApp, fd)) {
            result = runWindow();
            if (ExApp::mainWnd) {
                ExApp::mainWnd->destroy();
                ExApp::mainWnd = nullptr;
            }
            ExApp::collect();
        }
    }
    gWatchApp.leave();
    gWatchApp.fini();
    if (connected) ExApp::finiX11(&gWatchApp);
    ExApp::fini(result);
    return result;
}
```

Linux x86-64의 X11 환경에서 [개발 패키지](libex2-02.md#1-빌드)를 준비하고 위 예제를 `extk-1.2/example.cpp`로 저장해주세요. 같은 디렉터리에서 다음 명령을 실행합니다.

```sh
make -j"$(nproc)" CONF_X11=y libex2
c++ -std=c++17 -DCONF_X11 -Ilibex2 example.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o example
./example
```

> `init(16, 0)`은 현재 스레드에 감시 목록을 준비합니다. `enter()` 후 메인 루프를 실행합니다. `initX11()`은 X 서버에 연결만 하고, 연결의 파일 디스크립터 감시는 앱이 직접 등록합니다. 디스플레이마다 이벤트를 읽는 곳을 하나만 둬주세요. 예제에서는 [onXeventSample()](../../../libex2/exapp.cpp)을 GUI Watch에 등록하고 출력할 때도 같은 스레드에서 Xlib 버퍼를 확인합니다.
>
> 완전한 예제는 저장소의 `extk-1.2/appdemo`와 [extk appdemo 예제 사용법](libex2-02.md) 글을 참고해주세요.

## 2. 기본 타입과 반환 코드

정수형은 `int32`, `uint32`, `int64`, `uint64`, 실수형은 `float32`, `float64`를 씁니다.

### 콜백 반환 코드

필터, 핸들러, 리스너, 타이머 등 모든 체인 콜백은 `uint32`를 반환하며 다음 값을 조합합니다.

| 값 | 의미 |
| --- | --- |
| `Ex_Continue` (0x00) | 다음 콜백으로 계속 전달 |
| `Ex_Remove` (0x01) | 이 콜백을 목록에서 제거 (일회성 콜백) |
| `Ex_Discard` (0x01) | 트리를 열거할 때 `Ex_CbEnumEnter`에서 반환하면 그 위젯의 자손과 `Ex_CbEnumLeave`를 건너뜁니다. |
| `Ex_Break` (0x02) | 이벤트를 소비하고 남은 콜백 호출 중단 |
| `Ex_End` (0x03) | `Ex_Remove \| Ex_Break` |
| `Ex_Halt` (0x80) | 위젯, 타이머 콜백 등에서는 담당 Watch의 종료 요청. 독립 목록에서는 체인을 끝내고 호출자에게 반환. `ExIsHalt(r)`로 검사 |

`Ex_BitTrue`(0xffffffff)와 `Ex_BitFalse`(0)는 플래그 설정 함수의 값 인자로 씁니다.

### 위젯 콜백 타입 (`Ex_Cb*`)

| 타입 | 호출 시점 |
| --- | --- |
| `Ex_CbDestroyed` | 하위 트리 분리와 수명 무효화 후, 메모리 회수 전 |
| `Ex_CbRealized` / `Ex_CbUnrealized` | `realize()` / `unrealize()`가 위젯의 상태를 바꾼 직후 |
| `Ex_CbLayout` | `layout(ar)`에서 `subtype = Ex_LayoutInit`, `data = &ar`(`ExRect*`)로 호출. 별도의 완료 알림은 없음 |
| `Ex_CbPtrMove` / `Ex_CbPtrEnter` / `Ex_CbPtrLeave` | 포인터 이동, 진입, 이탈 |
| `Ex_CbButPress` / `Ex_CbButRepeat` / `Ex_CbButRelease` | 버튼 누름, 반복, 해제 |
| `Ex_CbActivate` | 유효한 클릭으로 활성화될 때 |
| `Ex_CbKeyPress` / `Ex_CbKeyRepeat` / `Ex_CbKeyRelease` | `ExFocusScope::dispatchKey()`가 포커스 위젯부터 조상 방향으로 전달 |
| `Ex_CbGotFocus` / `Ex_CbLostFocus` | 포커스 획득 / 상실 |
| `Ex_CbTimer` | 타이머 만료. `data`는 `ExTimer*` |
| `Ex_CbUser` (0x100) | 사용자 정의 타입의 시작값 |

기본 포인터 처리에서는 `Ex_Selectable` 위젯에 **`Ex_CbActivate` 리스너 하나**를 등록하고 `cbinfo->type`으로 이동, 누름, 해제, 활성화를 구분합니다. 해제 메시지의 `cbinfo->exmsg->flag`에 `Ex_PtrCancelled`가 있으면 클릭으로 활성화하지 않습니다. [기본 X11 변환기](../../../libex2/exapp.cpp)가 포커스 상실이나 윈도우 숨김을 알리면 [윈도우 처리기](../../../libex2/exwproc.cpp)가 캡처를 풀고 누른 대상에 취소된 해제 메시지를 전달합니다.

키 입력은 윈도우 필터에서 [ExFocusScope::dispatchKey()](../../../libex2/exfocus.cpp)를 호출해야 키 타입별 리스너에 전달됩니다. `move()`는 범위 안의 후보를 순회하고 `activate()`는 현재 포커스 대상의 활성화 리스너를 호출합니다. [appdemo](libex2-02.md#87-키보드-필터)는 별도 이동 표를 사용하는 예입니다.

`Ex_CbBlocked`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbHotkey`, `Ex_CbDND`, `Ex_CbInput` 상수도 선언되어 있습니다. 현재 기본 위젯 처리 경로에서는 이 알림들을 자동으로 보내지 않습니다.

## 3. 콜백 시스템: ExCallback, ExCbInfo

libex2의 콜백은 `std::function` 대신 **(데이터 포인터, 함수 포인터)** 쌍을 저장하는 가벼운 구조체 `ExPolyFunc`를 씁니다. 일반 함수(캡처 없는 람다 포함)와 멤버 함수를 모두 받습니다.

```cpp
#include <ex.h>

uint32 onClick(void*, ExWidget*, ExCbInfo*) { return Ex_Continue; }

class MyWnd : public ExWindow {
public:
    uint32 onButton(ExWidget*, ExCbInfo*) { return Ex_Continue; }

    void bindButton(ExWidget& button) {
        button.addListener(onClick, nullptr, Ex_CbActivate);
        button.addListener(this, &MyWnd::onButton, Ex_CbActivate);
        button.addListener([](void*, ExWidget*, ExCbInfo*) -> uint32 {
            return Ex_Continue;
        }, nullptr, Ex_CbActivate);
    }
};
```

### 콜백 구조체 종류

| 타입 | 시그니처 | 용도 |
| --- | --- | --- |
| `ExCallback` | `uint32 (A*, B*, C*)` | 리스너, 필터, 핸들러, 타이머 |
| `ExDrawFunc` | `void (A*, ExCanvas*, const ExWgtRes*, const ExRegion*)` | 위젯 그리기 |
| `ExFlushFunc` | `void (A*, W*, const ExRegion*)` | 윈도우 내용을 화면에 출력 |
| `ExNotify` | `uint32 (A*, B*)` | I/O 알림 (`ExWatch::ioAdd`) |
| `ExHookProc` | `uint32 (A*, uint32)` | Watch 스레드 훅 |

[ExDrawFunc](../../../libex2/excallback.h)는 위젯 인자가 `const ExWgtRes*` 또는 `ExWgtRes*`인지 컴파일할 때 확인합니다. 일반 함수에서는 세 번째, 멤버 함수에서는 두 번째 인자입니다.

### ExCbInfo

아래는 [ExCbInfo](../../../libex2/excallback.h)의 필드만 발췌한 것입니다. 타이머처럼 원본 메시지가 없는 콜백의 `exmsg`는 `nullptr`입니다.

```text
struct ExCbInfo {
    uint32  type;     // 콜백 타입 (Ex_Cb*)
    uint32  subtype;  // 세부 타입 (예를 들어 Ex_LayoutInit)
    ExMsg*  exmsg;    // 콜백을 일으킨 원본 메시지
    void*   data;     // 콜백별 추가 데이터
};
```

### 독립 콜백 목록

위젯과 상관없이 콜백 체인이 필요하면 `ExCallbackList`(타입 없음)나 `ExListenerList`(타입별)를 씁니다. 메서드는 `add()`, `remove()`, `invoke()`, `size()`입니다.

### 우선순위와 호출 순서

- 등록 함수의 마지막 인자 `prio`(기본값 5)가 **작을수록 먼저** 호출됩니다.
- 같은 우선순위에서는 **나중에 등록한 콜백이 먼저** 호출됩니다.
- 호출 중 제거한 항목은 즉시 건너뜁니다. 새로 추가한 항목은 중첩 호출에서도 보류하며 가장 바깥쪽 호출이 끝난 뒤부터 실행합니다.

## 4. ExApp: 초기화와 메인 루프

`ExApp`은 전역 상태를 담는 정적 클래스입니다.

| API | 설명 |
| --- | --- |
| `ExApp::init(ExWatch* self, int argc, char* argv[])` | Linux 초기화. `self`가 GUI 스레드의 Watch가 됨 |
| `ExApp::init(self, hInstance, hPrevInstance, lpCmdLine, nCmdShow)` | Win32 초기화 |
| `ExApp::initX11(ExWatch*)` / `finiX11(ExWatch*)` | X11 연결을 열고 닫습니다. 앱이 `ioAdd()`로 연결을 감시하고 종료 시에는 Watch의 감시 목록을 먼저 정리합니다. |
| `ExApp::fini(int32 retCode)` | 프로세스를 종료하므로 정리 작업은 호출 전에 끝내기 |
| `ExApp::collect()` | 파기 대기 중인 `ExWindow`를 처리한 뒤 메모리 회수 목록에 들어간 위젯을 해제 |
| `ExApp::mainWnd` | 메인 윈도우 포인터 |
| `ExApp::smSize` | 화면 크기. Win32에서만 채워지고 Linux에서는 0으로 남음 |
| `ExApp::double_click_time`, `double_click_distance` | 더블클릭 시간 차이(µs)와 좌표 차이(가로와 세로 거리의 합, px)의 상한 |
| `ExApp::x11` | X11 환경: `display`, `visual`, `screen`, `depth`, `root` |

### 메인 루프 함수

| 함수 | 설명 |
| --- | --- |
| `int32 ExMainLoop()` | 디스패치 Watch의 GUI 루프 실행. 종료 코드를 반환 |
| `void ExQuitMainLoop()` | 현재 이벤트 처리 후 `ExMainLoop()`가 반환되도록 요청 (WM_QUIT 발행) |
| `void* ExModalBlock(ExModalCtrl*)` | 같은 Watch에서 모달 루프를 실행합니다. 현재 모달을 닫거나 Watch가 중단되면 반환합니다. |
| `void ExModalUnblock(ExModalCtrl*, void* result)` | 가장 안쪽 모달 루프를 종료합니다. `result`가 `ExModalBlock()`의 반환값이 됩니다. |

## 5. ExWidget: 위젯 트리

모든 위젯의 기반 클래스입니다. 상속 구조는 `ExObject → ExWgtRes → ExWidget → ExWindow`입니다. 위젯은 부모 아래에 형제 목록으로 연결되며, 목록의 **머리(head)가 화면 뒤쪽**, **꼬리(tail)가 화면 앞쪽**입니다.

### 생성과 파괴

| API | 설명 |
| --- | --- |
| `static ExWidget* create(parent, name, const ExRect* area)` | 힙에 생성. `Ex_FreeMemory`를 설정해 `destroy()` 후 회수 목록에 등록 |
| `uint32 init(parent, name, const ExRect* area)` | 직접 소유한 객체를 초기화하고 부모의 맨 앞(tail)에 부착 |
| `ExWeakLife lifetime() const` | 위젯을 소유하지 않는 수명 토큰. 파기된 위젯의 토큰은 `expired()`가 참 |
| `uint32 realize()` | 자신부터 마지막 자손까지 전위 순회하며 보이는 위젯에 `Ex_Realized`를 설정하고 알림 |
| `uint32 unrealize()` | 같은 범위를 역순으로 돌며 숨긴 위젯까지 기존 `Ex_Realized`를 해제하고 알림 |
| `virtual uint32 destroy()` | 자손부터 `Ex_Destroyed` 설정, 수명 무효화, 트리 분리 후 파기 알림. 이미 파기된 경우 1 |

`realize()`와 `unrealize()`는 시작 위젯이 이미 요청한 상태이면 1, 순회를 마치면 0을 반환합니다. 파기와 표시 여부는 별도 상태입니다. `destroy()` 후 `Ex_FreeMemory` 객체는 `ExApp::collect()`에서 해제됩니다. `init()`으로 직접 초기화한 객체는 소유자가 관리합니다.

콜백이 대상을 파기할 수 있다면 호출 **전에** `auto life = widget->lifetime();`으로 토큰을 얻고, 호출 뒤에는 `life.expired()`부터 확인해주세요. 같은 주소로 객체를 다시 초기화해도 예전 토큰은 만료된 채로 남습니다.

### 공개 리소스 (ExWgtRes)

| 멤버 | 설명 |
| --- | --- |
| `ExRect area` | 부모 기준 위치와 크기 |
| `ExDrawFunc drawFunc` | 그리기 함수 |
| `ExCanvas* canvas` | 그릴 캔버스 (주로 `ExWindow`에 설정) |
| `int32 id, value, shape, state` | 앱이 자유롭게 쓰는 값 |
| `void* style` | 스타일 구조체 포인터 |
| `userdata` | 256바이트 사용자 데이터. `userdata_of<T>()`로 접근 |
| `getName()` / `setName()`, `getData()` / `setData()` | 이름과 내부 데이터 포인터 |
| `calcRect()` / `calcBox()` | 영역 계산 시 저장한 `origin` 기준의 윈도우 좌표. `drawFunc` 안에서 사용 |

### 트리 조작과 탐색

| API | 설명 |
| --- | --- |
| `getParent()`, `getWindow()` | 부모, 소속 윈도우 |
| `attachHead(child)` / `attachTail(child)` | 자식을 맨 뒤 / 맨 앞에 붙임 |
| `detachParent()` / `detachAll()` | 자손을 유지하며 부모에서 분리 / 자신을 포함한 하위 트리의 연결 전체 해제. 수명은 유지 |
| `toBack()` / `toFront()` | 형제 중 맨 뒤 / 맨 앞으로 이동 |
| `getChildHead()` / `getChildTail()` | 가장 뒤 / 가장 앞 자식 |
| `getBroNext()` / `getBroPrev()` | 앞 / 뒤 형제 |
| `getPointOwner(pt)`, `getSelectable(pt)` | 좌표 아래의 위젯 / 선택 가능한 위젯 |

```cpp
#include <ex.h>
#include <cstdio>

void printChildren(ExWidget& parent) {
    // 뒤에서 앞으로 자식 순회
    for (auto* w = parent.getChildHead(); w; w = w->getBroNext())
        std::puts(w->getName());
    // 앞에서 뒤로 자식 순회
    for (auto* w = parent.getChildTail(); w; w = w->getBroPrev())
        std::puts(w->getName());
}
```

### 배치와 표시

| API | 설명 |
| --- | --- |
| `setArea(rc)`, `setPos(pt)`, `setSize(sz)` | 위치와 크기 변경 (다시 그리기 자동 처리) |
| `getRect()` / `getBox()` | 현재 `area`와 조상 위치로 윈도우 좌표를 계산. 다음 렌더링 전에도 사용 가능 |
| `setVisible(bool)`, `isVisible()` | 표시 상태 변경 / 조상을 포함한 표시 여부 확인. 숨길 때 입력 상태도 정리 |
| `setOpaque(bool)`, `setOpaqueRegion(rgn)` | 전체 불투명 플래그와 위젯 기준 부분 불투명 영역을 각각 지정. 둘 다 해제하려면 `setOpaque(false)`와 `setOpaqueRegion(ExRegion())` 호출 |
| `damage()` / `damage(clip)` | 가시 영역 / 윈도우 좌표의 유효한 사각형을 갱신 요청. 사각형은 호출자가 필요한 범위로 제한 |
| `setSelect(box)` | 선택(터치) 영역을 extent보다 넓게 지정 |

### 위젯 플래그

`setFlags(masks, value = Ex_BitTrue)`로 설정하고 `getFlags(masks)`로 읽습니다. 끄려면 `setFlags(Ex_Ghost, Ex_BitFalse)`처럼 씁니다.

| 플래그 | RW | 의미 |
| --- | --- | --- |
| `Ex_Selectable` | RW | 포인터 판정과 `ExFocusScope`의 기본 포커스 순회에 참여합니다. |
| `Ex_AutoHighlight` | RW | 포인터 판정에 참여하고 진입·이탈과 누름·해제 때 갱신을 요청합니다. 포커스는 `giveFocus()`로 지정합니다. |
| `Ex_FocusRender` | RW | 포커스가 바뀌면 갱신을 요청합니다. 포커스 표시는 그리기 함수에서 처리합니다. |
| `Ex_Toggle` / `Ex_Set` | RW | 토글 버튼 / 선택(set) 상태 |
| `Ex_Blocked` | RW | 자신과 자식의 이벤트 차단 |
| `Ex_Ghost` | RW | `ExFocusScope`의 후보에서 제외됩니다. 포인터 리스너는 실행될 수 있으므로 비활성 상태를 직접 검사해주세요. |
| `Ex_Opaque` | RW | 뒤쪽을 완전히 가림 |
| `Ex_FreeMemory` | RW | 파괴 시 메모리 자동 해제 |
| `Ex_Visible`, `Ex_Focused`, `Ex_PtrEntered`, `Ex_ButPressed` | RO | 표시, 포커스, 포인터 진입, 눌림 상태 |
| `Ex_Destroyed`, `Ex_Realized`, `Ex_Damaged`, `Ex_Exposed` | RO | 파괴, realize, 손상, 재구성 필요 상태 |

### 리스너

![수신 위젯의 수명이 끝나면 link 리스너가 해제되고 initBound 타이머가 중지되며 수명 토큰을 붙인 대기 메시지는 전달되지 않습니다.](img/libex2-01-02-receiver-lifetime.svg)

| API | 설명 |
| --- | --- |
| `link(receiver, &Class::method, type, prio = 5)` | 수신자 수명에 연결하고 `ExLink` 반환. 별도의 `ExWeakLife`를 첫 인자로 줄 수도 있음 |
| `linked()` / `unlink()` | `ExLink`가 가리키는 등록 확인 / 해제. 핸들을 복사해도 같은 등록을 가리키며, 버려도 등록 유지 |
| `addListener(f, data, type, prio = 5)` | 함수형 리스너 등록 |
| `addListener(obj, &Class::method, type, prio = 5)` | 멤버 함수 리스너 등록. 일반 `addListener()`는 수신자 수명을 추적하지 않음 |
| `removeListener(type, prio = 5)` | 타입과 우선순위가 같은 첫 리스너 제거 |
| `invokeListener(type [, cbinfo])` | `type`의 리스너를 직접 호출 |

연결과 해제, 수신자 파기는 같은 이벤트 루프에서 처리합니다. [콜백 예제](libex2-03.md)에서 수명에 따른 해제와 수동 해제를 비교할 수 있습니다.

## 6. ExWindow: 최상위 윈도우

`ExWidget`을 상속하며, 운영체제 윈도우(`HWND`, X11에서는 Window)과 연결됩니다. 포커스, 캡처, 메시지 필터를 관리합니다.

| API | 설명 |
| --- | --- |
| `static ExWindow* create(name, w, h)` / `init(name, w, h)` | 윈도우 생성 / 초기화 |
| `showWindow(ulong type, x = 0, y = 0)` | Linux에서 X11 윈도우를 생성하거나 fb0용 내부 핸들을 준비합니다. |
| `showWindow(type, x, y, false)` | X11에서 크기 변경을 직접 처리할 때 사용합니다. `ResizeRedirectMask`와 초기 `WM_SIZE` 게시를 생략합니다. |
| `showWindow(dwExStyle, dwStyle, x, y)` | Win32: `CreateWindowEx` 후 표시 |
| `showWindow()` / `hideWindow()` | 기존 윈도우 표시 / 숨김. X11은 `XMapWindow` / `XUnmapWindow` 사용 |
| `showFullScreen()` / `isFullScreen()` | 전체 화면 윈도우 생성 또는 기존 윈도우의 전체 화면 전환 / 상태 조회 |
| `setTitle(title)` | UTF-8 제목을 운영체제 윈도우에 적용. 위젯 이름은 그대로 유지 |
| `getHwnd()` | 운영체제 윈도우 핸들 |
| `render()` / `render(ExRegion& painted)` | 백버퍼에 그리기. 두 번째 형식은 이번에 갱신한 영역도 반환 인자에 복사 |
| `flush()` | `flushFunc`를 호출해 화면에 출력 |
| `paint()` | `WM_PAINT`를 받으면 `paintFunc`를 호출합니다. X11에서는 노출 시 다시 표시할 동작을 앱에서 구현해주세요. |
| `giveFocus(widget)` | 포커스 이동. 차단되었거나 보이지 않는 위젯이면 기존 포커스를 반환 |
| `getFocused()`, `getCapture()`, `getEntered()`, `getPressed()` | 포커스, 캡처, 포인터 진입, 눌림 위젯 |

### 필터와 핸들러

`ExWindow`는 원본 메시지(`ExMsg`)를 다루는 콜백 체인을 두 개 가집니다. 필터는 위젯 처리 **전**, 핸들러는 **후**에 호출됩니다. 원본 메시지는 `cbinfo->exmsg`로 받습니다. [윈도우 메시지 처리기](../../../libex2/exwproc.cpp)는 필터나 기본 처리기가 `Ex_Break`를 반환하면 이후 단계를 생략합니다.

```cpp
#include <ex.h>

void bindEscape(ExWindow& window) {
    window.addFilter([](void*, ExWindow* w, ExCbInfo* ci) -> uint32 {
        ExMsg* msg = ci->exmsg;
        if (!msg) return Ex_Continue;
        if (ExFocusScope(*w).dispatchKey(*msg)) return Ex_Break;
        if (msg->message != WM_KEYDOWN || msg->wParam != VK_ESCAPE)
            return Ex_Continue;
        ExQuitMainLoop();
        return Ex_Break;
    }, nullptr);
}
```

`addFilter()`와 `addHandler()`로 등록한 수신자의 수명은 호출자가 관리합니다. 수신자를 파기하기 전에 `removeFilter()`, `removeHandler()`로 해제해주세요. 직접 호출할 때는 `invokeFilter()`, `invokeHandler()`를 사용합니다.

## 7. 그리기: ExCanvas, ExCairo, ExDrawFunc

### 그리기 흐름

1. 내용이 바뀌면 `damage()`로 갱신할 부분을 표시합니다. 배치가 바뀌면 다음 렌더링에서 노출 영역도 계산합니다.
2. `flush()`가 `flushFunc`를 부릅니다. Linux에서는 앱이 이 함수를 제공하고 Win32에서는 기본 `ExWindow::onExFlush`를 사용할 수 있습니다.
3. 출력 함수에서 `ExRegion painted;`를 따로 만들고 `window->render(painted)`를 호출합니다. 렌더러는 필요하면 앞에서 뒤로 컬링하고, 가시 영역과 갱신 영역이 겹친 부분만 뒤에서 앞으로 그립니다.
4. `painted`에 담긴 부분을 장치로 보냅니다. `flushFunc`가 처음 받은 `canvas->update`는 그리기 후 비워지므로 출력에는 별도로 받은 영역을 써주세요. [렌더링 설명](libex2-05.md)에서 레이어 처리도 확인할 수 있습니다.

### ExCanvas

| API | 설명 |
| --- | --- |
| `init(w, h)` / `resize(w, h)` | 지정 크기의 메모리 캔버스 생성 / 크기 변경 |
| `init(ExWidget*)` | 위젯 크기로 생성 |
| `gc` (`ExImage`) | 픽셀 버퍼 |
| `cr` (`cr_t*`) | Cairo 컨텍스트 |
| `update`, `opaque` (`ExRegion`) | 갱신 영역, 불투명 영역 |

### ExDrawFunc 작성

```cpp
#include <ex.h>

static void drawLabel(void*, ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
    ExCairo cr(canvas, damage);                 // 생성 시 damage로 클리핑, 소멸 시 복원
    ExCairo::Rect rc(wgt->calcRect());
    cr.fill_rect_rgba(rc, ExCairo::Color(.5, .5, .5, .8));
    cr_set_font_size(cr, 12.);
    cr.show_text(wgt->getName(), ExCairo::Color(1.), rc);   // 기본 정렬: 가운데
}

void bindLabel(ExWidget& label) {
    label.drawFunc = ExDrawFunc(drawLabel, static_cast<void*>(nullptr));
}
```

### ExCairo

Cairo를 감싼 RAII 헬퍼입니다. `cr_t*`로 암시적 변환되므로 `cr_*` 함수(Cairo API와 같은 이름 규칙)를 그대로 호출할 수 있습니다.

| API | 설명 |
| --- | --- |
| `ExCairo(canvas, damage)` | 클리핑을 설정한 Cairo 컨텍스트 |
| `fill_rect_rgba(rect, color)` | 사각형 채우기 |
| `set_font(cr_font_face_t*, size)` | 글꼴 지정 |
| `show_text(utf8, color, rect, align)` | 사각형 안에 정렬해 텍스트 출력 |
| `show_text(utf8, color, point)` | 지정 위치에 텍스트 출력 |
| `text_align(utf8, rect, align)` | 정렬 위치 계산 |
| 정렬 상수 | `Left`, `Right`, `Center`, `Top`, `Bottom`, `VCenter` (OR 조합, 기본값 0 = 가운데) |

보조 타입:

- `ExCairo::Color(r, g, b [, a])`: 0~1 실수. `setv(0xRRGGBB)` 또는 `setv(r, g, b)`로 0~255 정수를 받습니다.
- `ExCairo::Rect`, `Box`, `Point`, `Size`: `ExRect`와 `ExBox`에서 바로 변환됩니다.
- `ExCairo::Face`: FreeType 글꼴. `load(path, name)`으로 읽고 `crf`를 `set_font`에 넘깁니다.

## 8. ExTimer: 타이머

`ExTimer`는 지정한 Watch의 루프에서 실행됩니다. 지역 변수로도 사용할 수 있으나 필요한 기간 동안 객체를 유지해주세요. 복사와 이동은 금지됩니다. Watch보다 먼저 타이머를 정리해주세요.

| API | 설명 |
| --- | --- |
| `init(watch, f, data)` | 함수 콜백 `uint32 f(void*, ExTimer*, ExCbInfo*)` |
| `init(watch, obj, &Class::method [, object])` | 멤버 함수 콜백 |
| `initBound(watch, receiver, &Class::method)` | 수신자의 수명이 끝나면 자동 취소. 멤버 함수는 `ExTimer*`와 `ExCbInfo*`를 받음 |
| `initBound(watch, life, receiver, &Class::method)` | 별도로 지정한 수명 토큰이 만료되면 취소합니다. 수신자는 적어도 그때까지 살아 있어야 합니다. |
| `start(initial, repeat = 0)` | 밀리초 단위로 첫 만료와 반복 간격을 지정. `repeat`가 0이면 한 번만 실행 |
| `isActive()` | 타이머 목록에 등록되어 있는지 확인. 콜백 실행에 앞서 목록에서 빠짐 |
| `stop()` / `fini()` | 현재 예약과 반복 취소 / 예약 취소 후 Watch와 수명 연결을 해제 |
| `tick()` | Watch가 마지막으로 갱신한 틱(µs) |
| `object`, `u64[4]` / `u32[8]` / `ptr[4]` | 연결 객체와 32바이트 사용자 데이터 |

`watch`가 `nullptr`이면 `exWatchLast`를 사용합니다. 첫 만료 시각은 `ExGetTickCount()`를 밀리초로 내림한 뒤 `initial`을 더해 계산합니다. 콜백에서 `stop()`을 부르거나 `Ex_Remove` 또는 `Ex_Break`를 반환하면 자동 반복을 멈춥니다. 콜백에서 `start()`로 다시 예약하면 새 예약을 따릅니다. `initBound()`로 등록한 수신자의 파기와 콜백은 같은 Watch에서 처리해주세요.

```cpp
#include <ex.h>

class ClockWidget : public ExWidget {
    ExTimer timer;
    uint32 onTick(ExTimer* t, ExCbInfo*) {
        ++t->u32[0];
        damage();
        return Ex_Continue;
    }
public:
    void startClock() {
        timer.initBound(exWatchMain, this, &ClockWidget::onTick);
        timer.start(1U, 1000U);  // 첫 지연 1ms, 반복 간격 1초
    }
};
```

## 9. ExWatch / ExThread: 이벤트 루프 스레드

[ExWatch](../../../libex2/exwatch.h)는 타이머와 입출력을 처리합니다. Linux에서는 파일 디스크립터를 [epoll](../../../libex2/exwatch.cpp)로 감시하고 Windows에서는 [이벤트 핸들과 윈도우 메시지](../../../libex2/exwatch_w32.cpp)를 기다립니다. GUI 루프에서는 윈도우 메시지를 전달하고 화면도 갱신합니다. 장치 입력이나 통신은 별도 Watch로 분리할 수 있습니다.

| API | 설명 |
| --- | --- |
| `ExWatch(const char* name)` | 생성자 |
| `init(max_iomux = 256, stacksize = 1MB)` / `fini()` | 스레드 시작 / 종료. `stacksize`가 0이면 새 스레드를 만들지 않고 호출한 스레드에서 씀 (메인 GUI Watch용) |
| `ioAdd(f, data, fd, events = EPOLLIN \| EPOLLERR)` | fd 감시 등록. 콜백은 `uint32 f(void*, const epoll_event*)` |
| `ioAdd(obj, &Class::method, fd, events)` | 멤버 함수로 등록 |
| `ioMod(...)` / `ioDel(fd)` | 감시를 변경하거나 해제합니다. 콜백에서 `Ex_Remove`를 반환해도 등록이 해제됩니다. Watch가 이미 중단되면 `ioDel()`은 `false`를 반환하고 `fini()`에서 감시 목록을 정리합니다. |
| `enter()` / `leave()` | Watch 뮤텍스 잠금 / 해제. 메인 루프 시작 전에 `enter()`하고 종료 후 `leave()` 호출 |
| `wakeup()` | 대기 중인 루프를 깨움 |
| `setHalt(r)` / `getHalt()` | 종료 표시 설정 / 조회 |
| `getTick()` / `getTickMs()` | 루프가 마지막으로 갱신한 틱(µs / ms) |
| `hookStartup`, `hookProcess`, `hookCleanup` | 스레드 시작, 처리, 정리 단계 훅 (`ExHookProc`) |

전역 포인터: `exWatchMain`(메인 GUI Watch), `exWatchDisp`(메시지를 처리하는 Watch), `exWatchLast`. `exWatchLast`는 "마지막으로 만든 Watch"를 뜻하도록 설계되었지만, 현재 구현에서는 `ExInitProcess()`에서만 설정되어 **메인 Watch**를 가리킵니다. 다른 Watch를 쓰려면 `ExTimer::init(&myWatch, …)`처럼 직접 지정해주세요.

아래는 Linux에서 읽을 수 있는 파일 디스크립터를 한 번 감시하는 예입니다. 초기화한 Watch의 스레드에서 등록하고, 입력이 들어오면 등록을 해제합니다. 파일 디스크립터 자체는 소유자가 닫아주세요.

```cpp
#include <ex.h>

class WatchDev : public ExWatch {
public:
    WatchDev() : ExWatch("dev") {}
    uint32 onInput(const epoll_event*) { return Ex_Remove; }
    bool watchOnce(int fd) {
        return ioAdd(this, &WatchDev::onInput, fd, EPOLLIN);
    }
};
```

### ExThread

`ExWatch`의 기반 클래스로, 일반 스레드로도 쓸 수 있습니다. `create(proc, stacksize, joinable)`, `join(wait)`, `id()`, `ExThread::self()`를 제공합니다. `ExThread::Mutex`(별칭 `ExThreadMutex`)는 `lock()`, `unlock()`, `trylock()`을 가진 가벼운 뮤텍스입니다.

### 유틸리티 함수

`ExGetTickCount()`, `ExGetCurrentTime(ExTimeVal*)`, `exmsleep(ms)`, `exusleep(us)`

## 10. 메시지: ExMsg, ExEmitMessage

Linux에서도 Win32와 같은 메시지 모델(`WM_*`, `VK_*`)을 사용합니다. 앱 전용 메시지는 `WM_APP`(0x8000)부터 지정하되 [라이브러리의 예약값](../../../libex2/exmessage.h)인 `WM_APP + 0x3FFD`부터 `WM_APP + 0x3FFF`까지는 피해주세요. 아래는 `ExMsg`의 데이터 필드입니다.

```text
struct ExMsg {
    HWND    hwnd;
    int32   message;   // WM_*
    uint32  wParam;
    int64   lParam;
    int64   lResult;   // 필터에서 결과를 돌려줄 때
    uint32  time, flag;
    ExPoint pt;        // 포인터 좌표
    ExSize  sz;
    uint64  u64[8];    // 64바이트 추가 데이터
    ExObject *emitter, *collector;
    void*   data;
};
```

| 함수 | 설명 |
| --- | --- |
| `ExPostMessage(msg, mergeMoves = false)` | 완성된 `ExMsg`를 복사해 큐에 등록하고 성공 여부를 반환. 선택적으로 연속 이동 메시지 병합 |
| `ExPostMessage(msg, life)` | 수신자 수명 토큰을 함께 전달. 만료된 메시지는 전달하지 않음 |
| `ExEmitMessage(message, wParam, lParam)` / `ExEmitMessage(const ExMsg*)` | 기존 메시지 발행 함수. 반환한 큐 슬롯은 발행 후 수정하지 않음 |
| `ExEmitPtrMsg(message, x, y [, pointerModifiers])` | 포인터 메시지 발행 |
| `PostMessage(hwnd, message, wParam, lParam)` | Linux 호환 함수. Windows는 운영체제 API 사용 |
| `ExPeekMessage(…)` | 메시지를 하나 꺼냄. Linux는 `ExMsg*`, Windows는 `MSG*` 사용. 없으면 `nullptr` |

작업 스레드를 시작하기 전에 GUI 스레드에서 핸들과 `lifetime()`을 얻어 둬주세요. 메시지 안의 포인터는 주소만 복사하므로 가리키는 데이터의 수명은 따로 관리해야 합니다.

```cpp
#include <ex.h>

bool postProgress(HWND target, const ExWeakLife& life, uint32 percent) {
    const ExMsg msg(target, WM_APP + 1, percent);
    return ExPostMessage(msg, life);
}
```

[ExPostMessage()](../../../libex2/exmessage.cpp)는 GUI Watch가 없거나 큐가 가득 찼거나 지정한 수명이 이미 만료되면 실패할 수 있습니다. 성공은 등록을 뜻합니다. 대기 중에 수명이 끝나면 [메시지 큐](../../../libex2/exmessage.h)가 그 메시지를 건너뜁니다.

`mergeMoves`를 켜도 큐의 마지막 메시지와 새 메시지가 모두 병합을 허용한 `WM_MOUSEMOVE`일 때만 합칩니다. 윈도우, 발신자, `wParam`, `flag`가 같아야 하며 `data`나 `collector`가 있는 메시지와 수명 토큰을 붙인 메시지는 병합하지 않습니다.

## 11. 동기화: ExEvent, ExMutex, ExAutoLock

| 클래스 | API | 설명 |
| --- | --- | --- |
| `ExEvent` | `init()`, `signal()`, `getEvent(&count)`, `reset()`, `isSignaled()`, `fini()` | Linux의 eventfd 또는 Windows의 수동 리셋 Event와 카운터. `ioAdd`로 감시 가능 |
| `ExMutex` | `lock()`, `unlock()`, `isowner()` | 재귀 잠금이 되는 뮤텍스 |
| `ExAutoLock` | 생성자 / 소멸자 | 범위 기반 잠금 (복사 금지) |

`getEvent(&count)`는 누적 신호 횟수를 `uint64`로 읽고 비웁니다. `reset()`은 횟수를 버립니다. 신호가 없을 때 Linux는 읽기에서 대기할 수 있고 Windows는 기다리지 않습니다. [작업 스레드 예제](libex2-04.md)에서는 신호와 실제 작업 큐를 함께 사용합니다.

```cpp
#include <ex.h>

void increment(ExMutex& sharedMutex, uint32& value) {
    ExAutoLock lock(sharedMutex);
    ++value;
}
```

## 12. 기하와 리전: ExPoint, ExRect, ExBox, ExRegion

| 타입 | 구성 | 주요 메서드 |
| --- | --- | --- |
| `ExPoint` | `x, y` | `set`, `equal`, `neg`, `rotcw` / `rotccw` |
| `ExSize` | `w, h` | `set`, `empty`, `zero`, `clamp` |
| `ExRect` | `x, y, w, h` | `set`, `move`, `inset`, `offset`, `contain`, `center`, `right()` / `bottom()` |
| `ExBox` | `l, t, r, b` (= `x1, y1, x2, y2`) | `set`, `move`, `inset`, `intersect`, `join`, `contain`, `sort`, `size()` |

`ExRect`(위치+크기)와 `ExBox`(두 꼭짓점)는 서로 변환됩니다. `ExBox`의 `r`, `b`는 영역에 포함되지 않는 끝 좌표입니다.

### ExRegion

여러 박스로 이루어진 영역으로, 다시 그리기와 클리핑에 쓰입니다.

| 메서드 | 설명 |
| --- | --- |
| `setRect(box)`, `setEmpty()`, `clear()`, `copy(rgn)` | 설정과 초기화 |
| `combine(rgn \| box)` | 합집합 |
| `intersect(rgn \| box)` | 교집합 |
| `subtract(rgn \| box)` | 차집합 |
| `x_or(rgn)` | 배타적 합 |
| `move(dx, dy)`, `shrink(dx, dy)` | 이동, 축소 |
| `empty()`, `equal(rgn)`, `contain(x, y)` | 비었는지, 같은지, 점을 포함하는지 검사 |
| `contain(box)` | `Ex_OverlapIn`(0), `Ex_OverlapOut`(1), `Ex_OverlapPart`(2) 중 하나를 반환. 열거값과 직접 비교 |
| `getClipRect(box)`, `getRects(&boxes, &n)` | 외곽 박스, 구성 박스의 복사본. `getRects()`로 받은 배열은 `free()`로 해제 |

`setEmpty()`는 `n_boxes`만 0으로 바꿉니다. `extent`를 읽기 전에 `empty()`부터 확인해주세요. 객체 내부의 `boxes`는 빌려 쓰는 배열이며 영역을 변경하면 주소가 달라질 수 있습니다.

![100×60 영역의 가운데 20픽셀을 뺀 뒤 왼쪽, 가운데, 두 부분에 걸친 상자를 검사한 세 가지 결과](img/libex2-01-03-region.svg)

```cpp
#include <ex.h>
#include <cassert>

int main() {
    ExRegion visible(ExBox(0, 0, 100, 60));
    visible.subtract(ExBox(40, 0, 60, 60));
    assert(visible.contain(ExBox(0, 0, 40, 60)) == Ex_OverlapIn);
    assert(visible.contain(ExBox(40, 0, 60, 60)) == Ex_OverlapOut);
    assert(visible.contain(ExBox(30, 0, 50, 60)) == Ex_OverlapPart);
    visible.setEmpty();
    assert(visible.empty());
}
```

## 13. 이미지: ExImage

| API | 설명 |
| --- | --- |
| `static create(w, h, type)` / `init(w, h, type)` | 픽셀 메모리 할당. 초기 색과 Cairo 표면은 별도로 준비 |
| `load(fname, query = false)` | BMP, JPG, PNG 읽기. 정보 조회(`query = true`)에서는 `bits`와 `crs`가 비어 있음. GIF 미구현 |
| `getBitsSize()` / `clear()` | 행당 바이트 수 × 높이 / 표면과 픽셀 메모리 해제 |
| `fillBox`, `fillBoxRgb`, `fillBoxAlpha`, `drawBox` | 채우기와 테두리. `fillBox`는 기존 알파 비트와 입력 색을 OR함 |
| `blit`, `blitRgb`, `blitAlpha`, `blitAlphaOver` | 픽셀 복사, 알파 복사와 합성. `blitRgb`도 알파 바이트까지 복사 |
| 멤버 | `width`, `height`, `bpp`, `bpl`, `bits`, `crs`(Cairo 표면) |

JPEG는 현재 1/2 배율로 읽으며 정보 조회도 출력 크기를 돌려줍니다. 프로그레시브 JPEG는 지원하지 않습니다. 32비트 PNG는 읽을 때 알파를 색에 미리 곱합니다. `preMultiply()`와 `savePng()`는 보호 멤버입니다. 유효한 표면을 PNG로 저장할 때는 `cr_surface_write_to_png(image.crs, filename)`을 사용할 수 있습니다.

아래 예제는 새 이미지의 픽셀 메모리를 먼저 0으로 지운 뒤 반투명 빨강을 채웁니다. `ExImage::init()`만 사용했으므로 `crs`가 없는 상태에서 메모리를 직접 다룹니다.

```cpp
#include <ex.h>
#include <cstring>

int main() {
    ExImage image;
    if (!image.init(32, 16, Ex_IMAGE_DIRECT_8888)) return 1;
    std::memset(image.bits, 0, image.getBitsSize());
    ExBox box(0, 0, image.width, image.height);
    image.fillBox(&box, 0x80800000U);
    uint32 pixel = 0;
    std::memcpy(&pixel, image.bits, sizeof(pixel));
    return pixel == 0x80800000U ? 0 : 1;
}
```

## 14. RTTI 대체: ExObject

RTTI를 끈 환경에서도 타입을 확인할 수 있도록 자체 타입 정보를 제공합니다.

```cpp
#include <ex.h>
#include <cassert>

class MyButton : public ExWidget {
public:
    Ex_DECLARE_TYPEINFO(MyButton, ExWidget);
};

int main() {
    MyButton button;
    ExWidget* widget = &button;
    assert(ExIsBase<ExWidget>(widget));
    assert(ExIsType<MyButton>(widget));
    assert(!ExIsType<ExWidget>(widget));
}
```

## 마치며

libex2는 몇 가지 클래스와 콜백 규칙만으로 윈도우와 위젯, 타이머, 스레드를 다룰 수 있어 작은 임베디드 보드에서도 앱 구조를 단순하게 유지할 수 있습니다. 같은 코드를 Linux와 Windows에서 빌드할 수 있으므로 개발 PC에서 먼저 확인한 뒤 대상 보드로 옮기기도 쉽습니다.

다음 글에서는 이 API로 만든 appdemo 예제를 빌드하고 실행합니다. 긴 글을 끝까지 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2`)
- 예제: `extk-1.2/appdemo`
- 라이선스: GPL-2.0+
