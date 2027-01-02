# [libex2-01] libex2 API 레퍼런스 (extk 1.2)

[English](en/libex2-01.md)

[전체 목록](README.md) · 게시글 09 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=9) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-libex2-api.html) · [이전 글](appcore-04.md) · [다음 글](libex2-02.md)

## 개요

**libex2**는 임베디드 Linux와 Windows에서 사용자 경험(UX)을 구현하는 C++ 라이브러리입니다. 버튼을 누르면 어떤 위젯이 입력을 받을지, 포커스가 어디로 옮겨갈지, 화면의 어느 부분을 다시 그릴지 정합니다. 화면은 사각형 위젯의 트리로, 동작은 콜백으로 표현합니다.

1절에서는 Cairo로 윈도우에 밝은 사각형을 그립니다. 사용자가 이 사각형을 클릭하면 앱이 종료됩니다. 이어서 [공개 헤더](../../../libex2/extk/extk2.h)를 기준으로 입력 처리와 위젯의 수명, 화면 갱신에 쓰는 API를 살펴봅니다. 콘솔 앱과 공유하는 콜백, 워치와 타이머는 [libec2 연재](libec2-01.md)에서, 각 클래스의 전체 원형과 예제는 [한국어 레퍼런스](../../refdoc/ko/api/README.md)에서 확인하면 됩니다.

**핵심 요약**

- 주요 API는 `extk2.h` 하나만 포함하면 쓸 수 있습니다. `ExApp`은 초기화와 메인 루프를 맡고, `ExWindow`는 위젯 트리의 루트로서 캔버스를 제공합니다.
- 화면은 `ExWidget`의 트리로 구성하고, 입력과 그리기는 위젯에 등록한 리스너와 `ExDrawFunc`로 처리합니다.
- 타이머는 `ExTimer`로 예약하고, 작업 스레드는 `ExWatch`, `ExMsg`와 동기화 객체로 GUI와 연결합니다.

**목차**

1. [시작하기: 헤더와 앱 골격](#1-시작하기-헤더와-앱-골격)
2. [기본 타입과 반환 코드](#2-기본-타입과-반환-코드)
3. [콜백 시스템: ExCallback, ExCbInfo](#3-콜백-시스템-excallback-excbinfo)
4. [ExApp: 초기화와 메인 루프](#4-exapp-초기화와-메인-루프)
5. [ExWidget: 위젯 트리](#5-exwidget-위젯-트리)
6. [ExWindow: 최상위 윈도우](#6-exwindow-최상위-윈도우)
7. [그리기: ExCanvas, AppGl, ExDrawFunc](#7-그리기-excanvas-appgl-exdrawfunc)
8. [ExTimer: 타이머](#8-extimer-타이머)
9. [ExWatch / ExThread: 이벤트 루프 스레드](#9-exwatch--exthread-이벤트-루프-스레드)
10. [메시지: ExMsg, ExEmitMessage](#10-메시지-exmsg-exemitmessage)
11. [동기화: ExEvCnt, ExMutex, ExAutoLock](#11-동기화-exevcnt-exmutex-exautolock)
12. [기하와 리전: ExPoint, ExRect, ExBox, ExRegion](#12-기하와-리전-expoint-exrect-exbox-exregion)
13. [이미지: ExImage](#13-이미지-eximage)
14. [RTTI 대체: ExObject](#14-rtti-대체-exobject)

## 1. 시작하기: 헤더와 앱 골격

앱에서 쓸 기능에 따라 공개 헤더와 링크할 라이브러리를 선택합니다.

| 사용할 기능 | 공개 헤더 | 링크할 라이브러리 |
| --- | --- | --- |
| 콘솔 앱의 콜백, 워치, 타이머 | [excu2.h](../../../libex2/excu/excu2.h) | `libec2` |
| GUI 앱의 이벤트 루프, EXGL, `ExWidget`, `ExWindow` | [extk2.h](../../../libex2/extk/extk2.h) | `libex2` |
| `ExLabel`, `ExButton`, 리스트뷰와 레이아웃 | [exux2.h](../../../libex2/exux/exux2.h) | `libexux`, `libex2` 순서 |
| XML 문서 로딩, 코드 생성과 윈도우 호스트 | [exbuilder.h](../../../libex2/exux/exbuilder.h) | `libexux`, `libex2` 순서 |

`libex2`는 `extk-1.2/libex2/`의 `excu/`, `exgl/`, `extk/` 소스를 함께 빌드합니다. GUI 앱에서는 콘솔 코어도 `libex2`에 들어 있으므로 `libec2`를 따로 링크하지 않습니다. `exux/`의 공용 위젯과 빌더 런타임은 `libexux`로 빌드합니다.

아래 예제의 밝은 사각형은 `ExWidget`에 `Ex_Selectable`을 설정하고 `Ex_CbActivate` 리스너를 연결해 만듭니다. `<extk2.h>`에서 위젯 API를 가져오고, Cairo로 그리기 위해 앱에서 [appgl.h](../../../appcommon/appgl.h)를 포함하고 [appgl.cpp](../../../appcommon/appgl.cpp)를 함께 컴파일합니다.

앱의 기본 흐름은 **초기화 → 윈도우와 위젯 생성 → 메인 루프 → 정리**입니다.

![Main Watch가 X11 입력을 감시하고 첫 화면을 표시합니다. 밝은 사각형을 눌렀다 놓으면 메인 루프를 끝내고 윈도우와 X11 연결을 정리합니다.](img/libex2-01-01-x11-loop.svg)

다음 Linux X11 예제는 24/32비트 TrueColor 화면과 호환되는 32비트 픽셀 배치를 가정합니다. 왼쪽 위의 밝은 사각형을 눌렀다 놓으면 종료합니다. 예제는 800×480 캔버스를 유지합니다. 화면을 회전할 때는 [출력 단계](appdemo-03.md#8-화면-출력-lcdout)에서 좌표를 변환합니다.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <X11/Xutil.h>

static ExWatch gWatchGui("Gui");

static void flushX11(void*, ExWindow* window, const ExRegion*) {
    ExRegion painted;
    window->render(painted);
    auto& x = ExApp::x11;
    if (!painted.empty()) {
        auto& fbo = window->canvas->fbo;
        XImage* image = XCreateImage(x.display, x.visual, x.depth, ZPixmap, 0,
            reinterpret_cast<char*>(fbo.bits), fbo.width, fbo.height, 32, fbo.bpl);
        if (image) {
            if (image->bits_per_pixel == 32 && image->bytes_per_line == fbo.bpl) {
                const ExBox& b = painted.extent;
                XPutImage(x.display, window->getHwnd(), DefaultGC(x.display, x.screen),
                          image, b.l, b.t, b.l, b.t, b.width(), b.height());
            }
            image->data = nullptr;    // 픽셀 메모리는 캔버스가 소유
            XDestroyImage(image);
            XFlush(x.display);
        }
    }
    onXeventSample(&gWatchGui, nullptr);  // Xlib에 이미 들어온 이벤트도 처리
}

static uint32 onActivate(void*, ExWidget*, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        ExQuitMainLoop();             // 메인 루프 종료 요청
        return Ex_Break;
    }
    return Ex_Continue;
}

static void drawBkgd(void*, ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    const double shade = wgt == ExApp::mainWnd ? .2 : .8;
    const ExglRect rect(wgt->calcRect());
    cairo_set_source_rgb(gl, shade, shade, shade);
    cairo_rectangle(gl, rect.x, rect.y, rect.w, rect.h);
    cairo_fill(gl);
    gl.restoreDraw();
}

static int runWindow() {
    ExWindow* wnd = ExWindow::create("Main", 800, 480);
    if (!wnd) return 1;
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
    if (!btn) return 1;
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight);
    btn->drawFunc = ExDrawFunc(drawBkgd, static_cast<void*>(nullptr));
    btn->addListener(onActivate, static_cast<void*>(nullptr), Ex_CbActivate);

    if (!wnd->showWindow(0UL, 0, 0)) return 1;
    wnd->flush();
    return ExMainLoop();
}

int main(int argc, char* argv[]) {
    ExApp::init(&gWatchGui, argc, argv);
    if (!gWatchGui.init(16UL, 0UL)) ExApp::fini(1);
    gWatchGui.enter();
    int result = 1;
    ExCallback reader(+[](void*, ExWatch* watch, const epoll_event* ev) -> uint32 {
        return onXeventSample(watch, ev);
    }, static_cast<void*>(nullptr));
    const bool connected = ExApp::initX11(&gWatchGui);
    if (connected) {
        int fd = ConnectionNumber(ExApp::x11.display);
        if (gWatchGui.ioAdd(reader, fd)) {
            result = runWindow();
            if (ExApp::mainWnd) {
                ExApp::mainWnd->destroy();
                ExApp::mainWnd = nullptr;
            }
            ExApp::collect();
        }
    }
    gWatchGui.leave();
    gWatchGui.fini();
    if (connected) ExApp::finiX11(&gWatchGui);
    ExApp::fini(result);
    return result;
}
```

Linux x86-64의 X11 환경에서 [개발 패키지](libex2-06.md#2-기본-빌드-설정)를 준비하고 위 예제를 `extk-1.2/example.cpp`로 저장해주세요. 같은 디렉터리에서 다음 명령을 실행합니다.

```sh
make -j"$(nproc)" CONF_X11=y libex2
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp example.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' $(pkg-config --libs cairo freetype2) -o example
./example
```

> 이 단일 스레드 예제에서 `init(16, 0)`은 현재 스레드에 감시 목록을 준비합니다. `enter()`로 잠금을 잡은 뒤 메인 루프를 실행합니다. `initX11()`은 X 서버에 연결합니다. 그 연결의 파일 디스크립터를 감시하려면 앱이 직접 등록해야 합니다. 디스플레이 하나의 이벤트는 한 곳에서만 읽어주세요. 예제에서는 [onXeventSample()](../../../libex2/extk/exapp.cpp)을 Main Watch에 등록하고 출력할 때도 같은 스레드에서 Xlib 버퍼를 확인합니다.
>
> `ExApp::runGui()`로 메인 스레드와 GUI 스레드를 분리할 때는 [두 스레드의 시작과 종료](appdemo-02.md#3-시작-순서)에서 초기화 순서를 확인하면 됩니다.

## 2. 기본 타입과 반환 코드

위젯 내부의 값과 콜백 인자에는 [코어의 기본 타입](libec2-01.md#4-기본-타입과-유틸리티)을 씁니다. 예를 들어 윈도우 필터는 `uint32`를 반환하고, 필터가 받은 메시지의 `message`는 `int32`입니다.

### 콜백 반환 코드

`ExCallback`은 필터, 핸들러, 리스너와 타이머의 호출 결과를 `uint32`로 전달합니다. `bind()`로 연결한 람다는 `ExCallbackRet`이나 `void`도 반환할 수 있습니다. `void`는 `Ex_Continue`로 처리해 다음 콜백으로 넘어갑니다. `Ex_Break`는 이벤트를 소비해 남은 호출을 멈춥니다. 전체 값과 조합 방법은 [libec2-02의 반환 코드](libec2-02.md#5-반환-코드)에서 확인하면 됩니다.

위젯 트리를 열거할 때 `Ex_CbEnumEnter`에서 `Ex_Discard`(0x01)를 반환하면 그 위젯의 자손과 `Ex_CbEnumLeave`를 건너뜁니다. 위젯이나 타이머 콜백에서 `Ex_Halt`(0x80)를 반환하면 담당 워치에 종료를 요청합니다.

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

기본 포인터 처리에서는 `Ex_Selectable` 위젯에 **`Ex_CbActivate` 리스너 하나**를 등록하고 `cbinfo->type`으로 이동, 누름, 해제, 활성화를 구분합니다. 해제 메시지의 `cbinfo->exmsg->flag`에 `Ex_PtrCancelled`가 있으면 클릭으로 활성화하지 않습니다. [기본 X11 변환기](../../../libex2/extk/exapp.cpp)가 포커스 상실이나 윈도우 숨김을 알리면 [윈도우 처리기](../../../libex2/extk/exwproc.cpp)가 캡처를 풀고 누른 대상에 취소된 해제 메시지를 전달합니다.

키 입력은 윈도우 필터에서 [ExFocusScope::dispatchKey()](../../../libex2/extk/exfocus.cpp)를 호출해야 키 타입별 리스너에 전달됩니다. `move()`는 범위 안의 후보를 순회하고 `activate()`는 현재 포커스 대상의 활성화 리스너를 호출합니다. 별도 이동 표를 사용하는 예는 [키보드 필터](appdemo-03.md#7-키보드-필터)에서 확인하면 됩니다.

`Ex_CbBlocked`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbHotkey`, `Ex_CbDND`, `Ex_CbInput` 상수도 선언되어 있습니다. 현재 기본 위젯 처리 경로에서는 이 알림들을 자동으로 보내지 않습니다.

## 3. 콜백 시스템: ExCallback, ExCbInfo

libex2의 [ExPolyFunc](../../../libex2/excu/excallback.h)는 함수와 데이터, 또는 멤버 함수와 수신자를 함께 저장합니다. `ExCallback`과 `ExDrawFunc`는 고정 저장소에 들어가는 캡처 람다도 `bind()`로 등록할 수 있습니다.

```cpp
#include <extk2.h>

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

| 타입 | 일반 함수의 원형 | 용도 |
| --- | --- | --- |
| `ExCallback` | `uint32 (A*, B*, C*)` | 리스너, 필터, 핸들러, 타이머 |
| `ExDrawFunc` | `void (A*, ExCanvas*, const ExWgtRes*, const ExRegion*)` | 위젯 그리기 |
| `ExFlushFunc` | `void (A*, W*, const ExRegion*)` | 윈도우 내용을 화면에 출력 |

[ExDrawFunc](../../../libex2/extk/excbfunc.h)는 위젯 인자가 `const ExWgtRes*`인지 컴파일할 때 확인합니다. 일반 함수에서는 세 번째, 멤버 함수에서는 두 번째 인자입니다. I/O 알림과 워치 훅에 쓰는 타입은 [libec2-02](libec2-02.md#4-코어에서-쓰는-콜백-타입)에서 확인하면 됩니다.

### ExCbInfo

아래는 [ExCbInfo](../../../libex2/excu/excallback.h)의 필드만 발췌한 것입니다. 타이머처럼 원본 메시지가 없는 콜백의 `exmsg`는 `nullptr`입니다.

```text
struct ExCbInfo {
    uint32  type;     // 콜백 타입 (Ex_Cb*)
    uint32  subtype;  // 세부 타입 (예를 들어 Ex_LayoutInit)
    ExMsg*  exmsg;    // 콜백을 일으킨 원본 메시지
    void*   data;     // 콜백별 추가 데이터
};
```

### 우선순위와 호출 순서

등록 함수의 마지막 인자 `prio`(기본값 5)가 **작을수록 먼저** 호출되고, 값이 같으면 **나중에 등록한 콜백이 먼저** 호출됩니다. 호출 중에 추가하거나 제거한 항목의 처리와 위젯에 속하지 않는 콜백 목록은 [libec2-02의 호출 순서](libec2-02.md#6-호출-순서와-우선순위)에서 확인하면 됩니다.

## 4. ExApp: 초기화와 메인 루프

`ExApp`은 전역 상태를 담는 정적 클래스입니다. 메인 스레드에서 `ExApp::init()`을 한 번 호출합니다. GUI를 분리할 때는 Main Watch를 `init(…, 0)`으로 준비하고, 잠금을 잡지 않은 상태에서 [ExApp::runGui()](../../../libex2/extk/exapp.cpp)를 호출합니다. GUI 스레드는 자신의 워치가 초기화되고 잠긴 상태로 진입 함수를 실행합니다.

| API | 설명 |
| --- | --- |
| `ExApp::init(ExWatch* self, int argc, char* argv[])` | Linux 초기화. `self`를 Main Watch로 등록 |
| `ExApp::init(self, hInstance, hPrevInstance, lpCmdLine, nCmdShow)` | Windows 초기화. `self`를 Main Watch로 등록 |
| `ExApp::initX11(ExWatch*)` / `finiX11(ExWatch*)` | X11 연결을 열고 닫습니다. 앱이 `ioAdd()`로 연결을 감시하고 종료 시에는 워치의 감시 목록을 먼저 정리합니다. |
| `ExApp::fini(int32 retCode)` | 프로세스를 종료하므로 정리 작업은 호출 전에 끝내기 |
| `ExApp::collect()` | 분리 대기 중인 `ExWindow`를 처리한 뒤 위젯을 삭제하거나 소유자에게 반환합니다. |
| `ExApp::mainWnd` | 메인 윈도우 포인터 |
| `ExApp::smSize` | 화면 크기. Win32에서만 채워지고 Linux에서는 0으로 남음 |
| `ExApp::double_click_time`, `double_click_distance` | 더블클릭 시간 차이(µs)와 좌표 차이(가로와 세로 거리의 합, px)의 상한 |
| `ExApp::x11` | X11 환경: `display`, `visual`, `screen`, `depth`, `root` |

### 메인 루프 함수

| 함수 | 설명 |
| --- | --- |
| `int32 ExMainLoop()` | GUI 스레드에서 이벤트 루프 실행. 종료 코드를 반환 |
| `void ExQuitMainLoop()` | GUI 루프 종료 요청. `runGui()`로 시작한 GUI 스레드에는 `setHalt()`로 알림 |

모달 제어는 [`ExWatch` 멤버 함수](../../refdoc/ko/api/ExWatch.md#beginmodal)를 사용합니다. `exWatchDisp`가 지정되면 그 워치에서만 모달 루프를 등록하고 실행합니다. 단일 스레드 GUI에서는 Main Watch가, `ExApp::runGui()` 실행 중에는 GUI 스레드의 워치가 이 역할을 맡습니다. 응답자에게는 같은 워치와 핸들을 전달합니다.

| `ExWatch` 멤버 함수 | 설명 |
| --- | --- |
| `ExModalHandle beginModal(ExModalCtrl&)` | 호출자의 스택에 있는 제어 객체를 등록하고 응답 핸들을 반환합니다. |
| `ExModalResult runModal(ExModalCtrl&)` | 등록한 워치에서 입력과 그리기를 처리하고 종료 사유와 값을 반환합니다. |
| `bool endModal(ExModalHandle, void* value = nullptr)` | 첫 응답을 기록합니다. 호출은 안쪽부터 복귀합니다. |
| `bool cancelModal(ExModalHandle)` | 응답 전에 대기를 취소합니다. |

## 5. ExWidget: 위젯 트리

`ExWidget`은 `ExObject`에서 파생된 `ExWgtRes`를 상속합니다. `ExWindow`와 `ExBasic`은 각각 `ExWidget`을 직접 상속합니다. `ExBasic`에서 `ExLabel`과 `ExButton`으로 이어지는 경로는 [위젯 상속 계층도](libex2-05.md#11-위젯-상속-계층도)에서 확인하면 됩니다.

실행 중에는 같은 부모 아래 자식들이 형제 목록으로 연결됩니다. 목록의 **머리(head)가 화면 뒤쪽**, **꼬리(tail)가 화면 앞쪽**입니다.

### 생성과 파괴

| API | 설명 |
| --- | --- |
| `static ExWidget* create(parent, name, const ExRect* area)` | 힙에 생성. `Ex_FreeMemory`를 설정해 `destroy()` 후 회수 목록에 등록 |
| `uint32 init(parent, name, const ExRect* area)` | 소유자의 객체를 초기화하고 부모의 자식 목록 끝에 붙입니다. 이름을 저장하지 못하면 1을 반환합니다. |
| `ExWeakLife lifetime() const` | 위젯을 소유하지 않는 수명 토큰. 파기된 위젯의 토큰은 `expired()`가 참 |
| `uint32 realize()` | 자신부터 마지막 자손까지 전위 순회하며 보이는 위젯에 `Ex_Realized`를 설정하고 알림 |
| `uint32 unrealize()` | 같은 범위를 역순으로 돌며 숨긴 위젯까지 기존 `Ex_Realized`를 해제하고 알림 |
| `virtual uint32 destroy()` | 자손부터 `Ex_Destroyed` 설정, 수명 무효화, 트리 분리 후 파기 알림. 이미 파기된 경우 1 |
| `setReclaimer(owner, fn)` | 소유자가 직접 관리하는 위젯을 나중에 돌려받을 콜백을 등록합니다. |

`realize()`와 `unrealize()`는 시작 위젯이 이미 요청한 상태이면 1, 순회를 마치면 0을 반환합니다. 파기와 표시 여부는 별도 상태입니다. `destroy()` 후 `Ex_FreeMemory` 객체는 `ExApp::collect()`에서 해제됩니다. `init()`으로 직접 초기화한 객체는 소유자가 관리합니다.

콜백이 대상을 파기할 수 있다면 호출 **전에** `auto life = widget->lifetime();`으로 토큰을 얻어주세요. 호출 뒤에는 `life.expired()`부터 확인해주세요. 같은 주소로 객체를 다시 초기화해도 예전 토큰은 만료된 채로 남습니다.

### 공개 리소스 (ExWgtRes)

| 멤버 | 설명 |
| --- | --- |
| `ExRect area` | 부모 기준 위치와 크기 |
| `ExDrawFunc drawFunc` | 그리기 함수 |
| `ExCanvas* canvas` | 그릴 캔버스 (주로 `ExWindow`에 설정) |
| `int32 id, value, shape, state` | 앱이 자유롭게 쓰는 값 |
| `void* style` | 스타일 구조체 포인터 |
| `userdata` | 256바이트 사용자 데이터. `userdata_of<T>()`로 접근 |
| `getName()`, `getData()` / `setData()` | 이름과 내부 데이터 포인터 |
| `bindNameBuffer(buffer, capacity)` / `setName(text)` | 이름을 처음 지정하기 전에 버퍼를 연결합니다. `setName()`은 성공하면 `true`를 반환하고, 실패하면 기존 이름을 유지하고 `false`를 반환합니다. |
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
#include <extk2.h>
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
| `damage()` / `damage(clip)` | 인자가 없으면 가시 영역을, `clip`을 지정하면 윈도우 좌표의 유효한 사각형을 다시 그리도록 요청합니다. 호출자가 필요한 범위만 지정합니다. |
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
| `Ex_FreeMemory` | RW | `destroy()` 후 수거 단계에서 위젯 삭제 |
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

리스너를 연결하고 해제하는 작업과 수신자를 파기하는 작업은 같은 이벤트 루프에서 처리합니다. [콜백 예제](libex2-02.md)에서 수명에 따른 해제와 수동 해제를 비교할 수 있습니다.

## 6. ExWindow: 최상위 윈도우

`ExWindow`는 `ExWidget`을 상속합니다. Windows에서는 `HWND`로, X11에서는 `Window`로 운영체제 윈도우와 연결됩니다. fb0에서는 내부 핸들을 사용합니다. 포커스, 캡처, 메시지 필터를 관리합니다.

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
| `render()` / `render(ExRegion& painted)` | 백버퍼에 그립니다. 성공하면 0, 프레임을 폐기하면 1을 반환합니다. 두 번째 형식은 갱신 영역을 출력 인자에 복사합니다. |
| `flush()` | `flushFunc`를 호출해 화면에 출력 |
| `paint()` | `WM_PAINT`를 받으면 `paintFunc`를 호출합니다. X11에서는 노출 시 다시 표시할 동작을 앱에서 구현해주세요. |
| `giveFocus(widget)` | 포커스 이동. 차단되었거나 보이지 않는 위젯이면 기존 포커스를 반환 |
| `getFocused()`, `getCapture()`, `getEntered()`, `getPressed()` | 포커스, 캡처, 포인터 진입, 눌림 위젯 |

### 필터와 핸들러

`ExWindow`는 원본 메시지(`ExMsg`)를 다루는 콜백 체인을 두 개 가집니다. 필터는 위젯 처리 **전**, 핸들러는 **후**에 호출됩니다. 원본 메시지는 `cbinfo->exmsg`로 받습니다. [윈도우 메시지 처리기](../../../libex2/extk/exwproc.cpp)는 필터나 기본 처리기가 `Ex_Break`를 반환하면 이후 단계를 생략합니다.

```cpp
#include <extk2.h>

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

## 7. 그리기: ExCanvas, AppGl, ExDrawFunc

### 그리기 흐름

1. 내용이 바뀌면 `damage()`로 갱신할 부분을 표시합니다. 배치가 바뀌면 다음 렌더링에서 노출 영역도 계산합니다.
2. `flush()`가 `flushFunc`를 부릅니다. Linux에서는 앱이 이 함수를 제공하고 Win32에서는 기본 `ExWindow::onExFlush`를 사용할 수 있습니다.
3. 출력 함수에서 `ExRegion painted;`를 따로 만들고 `window->render(painted)`를 호출합니다. 렌더러는 필요하면 앞에서 뒤로 컬링하고, 가시 영역과 갱신 영역이 겹친 부분만 뒤에서 앞으로 그립니다.
4. `render()`가 성공하면 `painted`에 담긴 부분을 장치로 보냅니다. `flushFunc`가 처음 받은 `canvas->update`는 그리기 후 비워지므로 출력에는 별도로 받은 영역을 씁니다. [렌더링 설명](libex2-04.md)에서 레이어 처리도 확인하면 됩니다.

### ExCanvas

| API | 설명 |
| --- | --- |
| `init(w, h)` / `resize(w, h)` | 메모리 캔버스를 생성합니다. `resize()`는 예약한 크기 안에서만 논리 크기를 바꿉니다. |
| `ensureSize(w, h)` | 필요하면 직접 소유한 버퍼를 새로 할당합니다. 외부 버퍼는 확장하지 않습니다. |
| `init(w, h, buffer)` | `ExImage::Buffer`에서 픽셀을 빌립니다. 처음 지정한 크기 안에서만 크기를 바꿀 수 있습니다. |
| `init(ExWidget*)` | 위젯 크기로 생성 |
| `fbo` (`ExImage`) | 픽셀 버퍼 |
| `gc()` (`ExglCtx&`) | [캔버스](../../../libex2/extk/excanvas.h)에 내장된 EXGL 컨텍스트를 참조로 반환합니다. Cairo 구성에서도 사용할 수 있습니다. |
| `update`, `opaque` (`ExRegion`) | 갱신 영역, 불투명 영역 |
| `dc` (`ExAppGl*`) | 앱이 제공하고 관리하는 선택적 그리기 객체입니다. 그릴 때마다 `fbo.bits`와 `fbo.bpl`을 다시 읽습니다. |

### ExDrawFunc 작성

다음 예제는 1절과 같은 Cairo 구성(`-DCONF_CAIRO=1`)을 사용합니다. Draw 콜백에서는 위젯을 조작하지 않고 상태를 읽어 `damage` 영역에만 그립니다. `bindLabel()`은 그리기 전에 호출합니다.

```cpp
#include <extk2.h>
#include <appgl.h>

static void drawLabel(void*, ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    const ExglRect rc(wgt->calcRect());
    cairo_set_source_rgba(gl, .5, .5, .5, .8);
    cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
    cairo_fill(gl);
    cairo_set_font_size(gl, 12.);
    const auto flags = ExglText::Center | ExglText::VCenter;
    exDrawText(gl, wgt->getName(), ExglColor(1.), rc, flags);
    gl.restoreDraw();
}

void bindLabel(ExWidget& label) {
    label.drawFunc = ExDrawFunc(drawLabel, static_cast<void*>(nullptr));
}
```

### AppGl

기본 EXGL 구성에서는 `ExglCtx`를 사용합니다. 위 예제의 Cairo 구성에서는 앱이 [appgl.h](../../../appcommon/appgl.h)를 포함하고 [`prepare<AppGl>()`](../../../appcommon/appgl.cpp)을 호출해 캔버스의 픽셀 버퍼에 연결한 Cairo 컨텍스트를 재사용합니다. 이 구성에서 `AppGl`은 `cairo_t*`로 암시적 변환되므로 `cairo_set_font_size()` 같은 Cairo 함수를 호출할 수 있습니다. 다음 표는 Cairo 구성을 기준으로 합니다.

| API | 설명 |
| --- | --- |
| `canvas->gc<AppGl>()` | 준비한 Cairo 컨텍스트 |
| `cairo_set_source_rgba()`, `cairo_rectangle()`, `cairo_fill()` | 사각형 채우기 |
| `cairo_set_font_face()`, `cairo_set_font_size()` | 글꼴 지정 |
| `exDrawText(gl, text, color, box, flags)` | 사각형 안에 정렬해 텍스트 출력 |
| `exDrawText(gl, text, color, point)` | 지정한 기준선 시작점에 텍스트 출력 |
| `gl.textMetrics(text)` | 현재 글꼴로 정렬에 필요한 값 측정 |
| [`ExglText::align(metrics, rect, flags)`](../../../libex2/exgl/exgltypes.h) | 측정값으로 기준선 시작점 계산 |
| 가로 정렬 | `ExglText::Left`, `ExglText::Center`, `ExglText::Right` |
| 세로 정렬 | `ExglText::Top`, `ExglText::VCenter`, `ExglText::Bottom` |

독립 함수 `exDrawText()`와 정적 함수 `ExglText::align()`의 `flags`에는 가로와 세로 정렬 상수를 하나씩 골라 비트 OR로 조합합니다. 위 예제의 `ExglText::Center | ExglText::VCenter`는 기본값 0과 같으므로 마지막 인자를 생략해도 가운데에 정렬합니다.

보조 타입:

- `ExglColor(r, g, b [, a])`: 0~1 실수. `setv(0xRRGGBB)` 또는 `setv(r, g, b)`로 0~255 정수를 받습니다.
- `ExglRect`와 `ExglBox`는 각각 `ExRect`와 `ExBox`에서 바로 변환됩니다. `ExglPoint`에는 좌표를, `ExglSize`에는 너비와 높이를 전달합니다.
- `AppGl::Face`: FreeType 글꼴. `load(path, name)`으로 읽고 `crf`를 `cairo_set_font_face()`에 넘깁니다.

## 8. ExTimer: 타이머

시계 위젯을 갱신하려면 GUI 스레드의 워치인 `exWatchDisp`에 타이머를 등록해주세요. `ClockWidget::onTick()`은 호출될 때마다 카운터를 하나 늘리고 `damage()`로 위젯을 다시 그리도록 요청합니다.

```cpp
#include <extk2.h>

class ClockWidget : public ExWidget {
    ExTimer timer;
    uint32 onTick(ExTimer* t, ExCbInfo*) {
        ++t->u32[0];
        damage();
        return Ex_Continue;
    }
public:
    void startClock() {
        timer.initBound(exWatchDisp, this, &ClockWidget::onTick);
        timer.start(1U, 1000U);  // 첫 지연 1ms, 반복 간격 1초
    }
};
```

첫 호출 시점과 반복 간격은 [ExTimer로 시간 예약하기](libec2-04.md#1-extimer로-시간-예약하기)에서, `initBound()`로 연결한 위젯을 파기할 때의 주의점은 [수신자의 수명과 타이머](libec2-04.md#2-수신자의-수명과-타이머)에서 확인하면 됩니다.

## 9. ExWatch / ExThread: 이벤트 루프 스레드

[ExWatch](../../../libex2/excu/exwatch.h)는 스레드 하나에서 타이머와 입출력을 처리합니다. GUI 루프에서는 윈도우 메시지를 전달하고 화면도 갱신합니다. Windows의 GUI 루프는 이벤트 핸들과 윈도우 메시지를 함께 기다립니다. 장치 입력이나 통신은 별도 워치로 분리할 수 있습니다.

[ExModule::init()](../../../libex2/excu/exmodule.cpp)은 `exWatchMain`, `exWatchDisp`, `exWatchLast`를 모두 **Main Watch**로 설정합니다. `ExApp::runGui()` 실행 중에는 `exWatchMain`이 메인 스레드에 남고 `exWatchDisp`와 `exWatchLast`는 GUI 스레드의 워치를 가리킵니다. `ExPostMessage()`는 큐가 빌 때까지 `exWatchDisp` 깨우기 알림을 공유하고 `ExTimer::init(nullptr, …)`은 `exWatchLast`에 타이머를 등록합니다.

| 확인할 내용 | 글 |
| --- | --- |
| `init()`, `ioAdd()`, `post()`, 훅과 기본 루프 | [libec2-03](libec2-03.md) |
| `ExThread`, 작업 스레드와 신호 | [libec2-04](libec2-04.md) |
| GUI 루프와 메시지 처리 | [libex2-03](libex2-03.md) |

## 10. 메시지: ExMsg, ExEmitMessage

Linux에서도 Win32와 같은 메시지 모델(`WM_*`, `VK_*`)을 사용합니다. 앱 전용 메시지는 `WM_APP`(0x8000)부터 지정하되 [라이브러리의 예약값](../../../libex2/extk/exmessage.h)인 `WM_APP + 0x3FFD`부터 `WM_APP + 0x3FFF`까지는 피해주세요. 아래는 `ExMsg`의 데이터 필드입니다.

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
    uint64  u64[2];    // 16바이트 추가 데이터
    ExObject *emitter, *collector;
    void*   data;
};
```

| 함수 | 설명 |
| --- | --- |
| `ExPostMessage(msg, mergeMoves = false)` | 완성된 `ExMsg`를 복사해 큐에 등록하고 성공 여부를 반환. 선택적으로 연속 이동 메시지 병합 |
| `ExPostMessage(msg, life)` | 수신자 수명 토큰을 함께 전달. 만료된 메시지는 전달하지 않음 |
| `ExEmitMessage(message, wParam, lParam)` / `ExEmitMessage(const ExMsg&)` | 메시지를 값으로 게시하고 성공 여부를 반환 |
| `ExEmitPtrMsg(message, x, y [, pointerModifiers])` | 포인터 메시지 발행 |
| `PostMessage(hwnd, message, wParam, lParam)` | Linux 호환 함수. Windows는 운영체제 API 사용 |
| `ExPeekMessage(…)` | Linux에서는 `ExMsg&`, Windows에서는 `MSG&`로 다음 메시지를 받고, 없으면 `false`를 반환 |

작업 스레드를 시작하기 전에 GUI 스레드에서 핸들과 `lifetime()`이 반환하는 수명 토큰을 미리 받아주세요. 메시지 안의 포인터는 주소만 복사하므로 가리키는 데이터의 수명은 따로 관리해야 합니다.

```cpp
#include <extk2.h>

bool postProgress(HWND target, const ExWeakLife& life, uint32 percent) {
    const ExMsg msg(target, WM_APP + 1, percent);
    return ExPostMessage(msg, life);
}
```

[ExPostMessage()](../../../libex2/extk/exmessage.cpp)는 `exWatchDisp`가 없거나 수신자의 수명이 끝났으면 실패합니다. [ExMsgFifo](../../../libex2/extk/exmessage.h)의 256칸이 모두 차면 수명이 끝난 항목을 빼고 남은 순서를 유지합니다. 그래도 빈칸이 없으면 게시에 실패합니다. 게시에 성공해도 메시지를 꺼내기 전에 수신자의 수명이 끝나면 전달하지 않습니다.

`mergeMoves`를 켜도 큐의 마지막 메시지와 새 메시지가 모두 병합을 허용한 `WM_MOUSEMOVE`일 때만 합칩니다. 윈도우, 발신자, `wParam`, `flag`가 같아야 하며 `data`나 `collector`가 있는 메시지와 수명 토큰을 붙인 메시지는 병합하지 않습니다.

## 11. 동기화: ExEvCnt, ExMutex, ExAutoLock

공유 데이터에 접근하는 범위는 `ExAutoLock`으로 보호합니다. 작업 스레드에서는 `ExEvCnt`로 신호를 보내거나 [메시지](#10-메시지-exmsg-exemitmessage)를 게시하고 GUI 스레드에서 위젯을 갱신합니다. [ExEvCnt, ExMutex와 ExAutoLock](libec2-04.md#3-exevcnt-exmutex와-exautolock)에서 세 클래스의 API와 예제를 확인하면 됩니다.

## 12. 기하와 리전: ExPoint, ExRect, ExBox, ExRegion

| 타입 | 구성 | 주요 메서드 |
| --- | --- | --- |
| `ExPoint` | `x, y` | `set`, `equal`, `neg`, `rotcw` / `rotccw` |
| `ExSize` | `w, h` | `set`, `empty`, `zero`, `clamp` |
| `ExRect` | `x, y, w, h` | `set`, `move`, `inset`, `offset`, `contain`, `center`, `right()` / `bottom()` |
| `ExBox` | `l, t, r, b` (= `x1, y1, x2, y2`) | `set`, `move`, `inset`, `intersect`, `join`, `contain`, `sort`, `size()` |

`ExRect`(위치+크기)와 `ExBox`(두 꼭짓점)는 서로 변환됩니다. `ExBox`의 `r`, `b`는 영역에 포함되지 않는 끝 좌표입니다.

### ExRegion

여러 박스로 구성된 영역으로, 다시 그리기와 클리핑에 쓰입니다.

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
| `bindStorage(store)` / `overflowed()` | 빈 영역에 `ExRegion::Storage<N>`을 연결하고 집합 연산이 용량을 넘었는지 확인합니다. |
| `getRects(out, capacity, required)` | 호출자가 준비한 배열에 사각형을 모두 복사합니다. 용량이 부족하면 일부만 복사하지 않고 `false`를 반환합니다. |

`extent`를 읽기 전에 `empty()`를 확인해주세요. 영역을 바꾸면 내부 배열 `boxes`의 주소가 달라질 수 있습니다.

![100×60 영역의 가운데 20픽셀을 뺀 뒤 왼쪽, 가운데, 두 부분에 걸친 상자를 검사한 세 가지 결과](img/libex2-01-03-region.svg)

```cpp
#include <extk2.h>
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
| `static create(w, h, type)` / `init(w, h, type)` | 픽셀 메모리 할당. 초기 색은 별도로 설정 |
| `init(w, h, type, buffer)` | 쓰기 가능한 픽셀 버퍼를 빌립니다. 행 간격을 0으로 지정하면 최소 행 크기를 씁니다. |
| `load(fname, query = false)` | 지원하는 BMP·GIF·JPEG·PNG·TIFF 파일을 읽습니다. 정보 조회(`query = true`)에서는 `bits`가 `nullptr`입니다. |
| `loadFd(file, imageFormat, query = false)` | 호출자가 연 파일을 처음부터 읽고 위치를 복원합니다. GIF는 `Ex_IMM_GIF`, TIFF는 `Ex_IMM_TIFF`로 지정합니다. |
| `getBitsSize()` / `clear()` | 행 간격 × 높이 반환 / 직접 소유한 픽셀 메모리 해제. 외부 버퍼는 호출자가 관리합니다. |
| [`ExImage::premultiplyArgb(argb)`](../../refdoc/ko/api/ExImage.md#premultiplyargb) | 일반 색상 `0x80FF0000`을 `setPixel()`이나 `fill()`에 쓸 `0x80800000`으로 변환합니다. |
| `ExImage::fill()`, `exglBitmapFill()` | 이미지 전체 또는 상자를 채웁니다. `exglBitmapFill()`에 상자 안팎의 값을 함께 넘기면 한 번의 순회로 이미지 전체를 채웁니다. |
| `exglBitmapDrawBox()` | 잘린 상자 안쪽에 1픽셀 테두리를 그립니다. 1×1이면 점 하나를 찍습니다. |
| `exglBitmapBlit()` | 네 채널을 모두 복사하거나(기본값 `Copy`) 알파만 복사합니다(`Alpha`). `Over`는 알파를 미리 곱한 픽셀을 합성합니다. |
| [`ExglCtx::drawImage()`](../../refdoc/ko/api/ExImage.md#exglctxdrawimage) | 원점, 클립과 변경 영역을 적용해 지정한 크기로 이미지를 합성합니다. |
| 멤버 | `width`, `height`, `bpp`, `bpl`, `bits` |

[GIF 읽기](../../refdoc/ko/api/ExImage.md#load)는 EXGL과 Cairo 구성에서 기본으로 켜져 있습니다(`CONF_IMM_GIF=y`). GIF87a·GIF89a의 첫 프레임을 논리 화면 크기의 정지 이미지로 읽습니다. 투명 인덱스와 인터레이스를 지원하며 애니메이션 재생과 GIF 저장은 지원하지 않습니다.

Classic TIFF(`.tif`, `.tiff`)는 첫 페이지만 읽습니다. 기본값 `CONF_IMM_TIFF=y`이면 EXGL과 Cairo에서 같은 내장 디코더를 사용합니다. 무압축·PackBits·LZW 형식을 지원하며 자세한 [지원 범위와 크기 제한](../../refdoc/ko/api/ExImage.md#load)은 파일을 준비할 때 확인하면 됩니다.

JPEG는 현재 1/2 배율로 읽으며 정보 조회도 출력 크기를 돌려줍니다. 프로그레시브 JPEG는 지원하지 않습니다. 32비트 PNG는 읽을 때 알파를 색에 미리 곱합니다. `preMultiply()`는 보호 멤버입니다. PNG 쓰기를 지원하는 구성에서는 공개 함수 [`savePng()`](../../refdoc/ko/api/ExImage.md#savepng)로 이미지를 저장할 수 있습니다. 이 함수는 저장에 성공하면 `true`를 반환합니다.

아래 예제는 `fill(0)`으로 이미지를 투명한 검정으로 초기화한 뒤 작은 상자를 반투명 빨강으로 채웁니다. [`exglBitmapFill()`](../../../libex2/exgl/exgl.h)의 기본 모드는 `ExglFillMode::Replace`이므로 네 채널을 모두 지정한 값으로 바꿉니다. `getPixel()`로 상자의 첫 픽셀을 확인합니다.

```cpp
#include <extk2.h>

int main() {
    ExImage image;
    if (!image.init(32, 16, Ex_IMAGE_DIRECT_8888) || !image.fill(0)) return 1;
    const ExBox box(4, 2, 28, 14);
    if (!exglBitmapFill(image, box, 0x80800000U)) return 1;
    uint32 pixel = 0;
    return image.getPixel(box.l, box.t, pixel) && pixel == 0x80800000U ? 0 : 1;
}
```

## 14. RTTI 대체: ExObject

자식 위젯에서 호출한 [`getWindow()`](../../../libex2/extk/exwidget.cpp)는 자신부터 부모를 따라 올라가며 소속 `ExWindow`를 찾습니다. 패널을 트리에서 분리하면 그 안의 자식은 어떻게 될까요?

![패널이 Preview에 연결된 동안 child에서 panel을 거쳐 Preview에 도달합니다. panel을 분리하면 child의 부모는 그대로지만 getWindow()는 nullptr를 반환합니다.](img/libex2-01-04-window-tree.svg)

다음 예제는 `ExWindow`를 상속한 `Preview`에 패널과 자식을 붙입니다. [타입 정보](../../../libex2/excu/exobject.h)를 선언해 두면 반환형이 `ExWindow*`여도 실제 객체가 `Preview`인지 확인할 수 있습니다. 여기서는 위젯 트리만 구성하며 운영체제에 윈도우를 만들지 않습니다.

```cpp
#include <extk2.h>
#include <cstdio>

class Preview : public ExWindow {
public:
    Ex_DECLARE_TYPEINFO(Preview, ExWindow);
};

static bool checkWindow()
{
    Preview window;
    ExWidget panel, child;
    window.attachTail(&panel);
    panel.attachTail(&child);
    const ExWindow* const root = child.getWindow();
    const bool attached = root == &window && ExIsBase<ExWindow>(root)
        && !ExIsType<ExWindow>(root) && ExIsType<Preview>(root);
    panel.detachParent();
    const bool detached = child.getWindow() == nullptr;
    child.detachParent();
    std::printf("parent: Preview=%d, detached: null=%d\n", attached, detached);
    return attached && detached;
}

int main() {
    return checkWindow() ? 0 : 1;
}
```

Linux x86-64에서 위 코드를 `extk-1.2/preview.cpp`로 저장하고 [1절](#1-시작하기-헤더와-앱-골격)에서 빌드한 X11용 라이브러리를 사용해 `extk-1.2/`에서 실행해주세요. 이 예제는 타입과 트리 연결만 확인하므로 `libex2`만 있으면 됩니다.

```sh
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    $(pkg-config --cflags freetype2) preview.cpp -Lout/dbg -lex2_x11_x64 \
    -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o preview
./preview
```

`parent: Preview=1, detached: null=1`이 출력됩니다. 첫 번째 값은 `root`가 `window`를 가리키며 [기반 타입과 실제 타입](libec2-01.md#5-rtti-없이-타입-확인하기)이 각각 `ExWindow`와 `Preview`라는 뜻입니다. 두 번째 값은 `panel.detachParent()` 뒤에 `child`에서 더 이상 `window`까지 올라갈 수 없다는 뜻입니다. `child`와 `panel`의 연결은 마지막 `child.detachParent()`에서 끊습니다.

## 마치며

예제에서 `drawBkgd()`는 메인 윈도우와 버튼의 배경을 서로 다른 밝기로 그립니다. 버튼을 눌렀다 놓으면 `onActivate()`가 메인 루프 종료를 요청합니다. 이렇게 그리기와 입력 처리를 분리하면 버튼의 모양과 동작을 따로 바꿀 수 있습니다.

다음 글에서는 버튼 동작을 처리하는 `ExCallback`의 설계를 살펴봅니다. 이 API로 만든 예제를 먼저 실행하려면 [appdemo 예제 사용법](appdemo-01.md)을 따라 해보면 됩니다. 긴 글을 끝까지 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/`)
- [appdemo의 예제 패턴과 내 앱 만들기](appdemo-03.md)
- 라이선스: MPL-2.0
