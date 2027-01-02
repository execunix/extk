# [appdemo-03] 예제 패턴과 내 앱 만들기

[English](en/appdemo-03.md)

[전체 목록](README.md) · 게시글 17 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=17) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-08.html) · [이전 글](appdemo-02.md) · [다음 글](appdemo2-01.md)

## 개요

appdemo에서 `Move Left`를 누르고 있으면 오른쪽 패널이 10픽셀씩 계속 움직이고, 짧게 누르면 한 번만 움직입니다. 이 글에서는 이런 버튼 동작부터 드래그, 애니메이션, 모달 대화상자, 콘솔 명령까지 appdemo의 구현을 패턴별로 살펴보고 내 앱으로 옮기는 순서를 정리합니다.

콜백의 등록과 반환 코드는 [ExCallback 설계](libex2-02.md)에서, 화면에서 따라 하는 실습은 [appdemo 코드 해설](../../refdoc/ko/app/appdemo.md#구현-따라가기)에서 확인하면 됩니다.

**핵심 요약**

- `Ex_CbButRepeat`와 `subtype`이 0인 `Ex_CbActivate`에서만 패널을 옮기면 버튼을 길게 눌렀다 놓을 때 패널이 한 번 더 움직이지 않습니다.
- 애니메이션 값은 메인 스레드의 타이머가 계산하고, 위젯은 GUI 스레드가 갱신합니다.
- 새 콘솔 명령은 `ExCallbackList`에 처리기를 추가해 구현합니다. 처리기가 `Ex_Break`를 반환하면 다음 처리기로 명령을 넘기지 않습니다.

**목차**

1. [멤버 위젯과 버튼 만들기](#1-멤버-위젯과-버튼-만들기)
2. [레이아웃 콜백](#2-레이아웃-콜백)
3. [드래그로 위젯 옮기기](#3-드래그로-위젯-옮기기)
4. [타이머 애니메이션](#4-타이머-애니메이션)
5. [백버퍼 위젯](#5-백버퍼-위젯)
6. [모달 대화상자](#6-모달-대화상자)
7. [키보드 필터](#7-키보드-필터)
8. [화면 출력 (LcdOut)](#8-화면-출력-lcdout)
9. [콘솔 명령 처리기](#9-콘솔-명령-처리기)
10. [내 앱으로 시작하기](#10-내-앱으로-시작하기)

## 1. 멤버 위젯과 버튼 만들기

### 버튼을 누를 때와 놓을 때

`Right Panel`을 누르면 포커스가 옮겨 갑니다. 같은 버튼 위에서 놓아 활성화하면 오른쪽 패널 `pan2`가 나타나거나 사라집니다. 누른 뒤 버튼 밖으로 이동해 놓으면 패널은 그대로입니다. [활성화 조건](libex2-02.md#83-위젯-리스너-한-함수로-여러-위젯-처리)을 확인한 뒤 [WndMain::initBtn()과 onActBtns()](../../../appdemo/src/view/wndmain.cpp)를 함께 보면 됩니다.

`panes`와 `btns0`는 [WndMain의 멤버](../../../appdemo/src/view/wndmain.h)입니다. 여러 버튼이 같은 그리기 함수와 리스너를 사용합니다. 아래는 `Right Panel`(`btns0-1`)의 패널 표시와 `Exit`(`btns0-4`)의 종료 동작을 뽑은 코드입니다.

```cpp
bool WndMain::initBtn(ExWidget* parent, ExWidget* btn, const char* name) {
    btn->init(parent, name, nullptr);
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);
    btn->drawFunc = ExDrawFunc(this, &WndMain::onDrawBtns);
    return bool(btn->tryAddListenerCopy(gWatchGui.cbpool,
        ExCallback(this, &WndMain::onActBtns), Ex_CbActivate));
}

uint32 WndMain::onActBtns(ExWidget* widget, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbButPress)
        giveFocus(widget);
    if (widget == &btns0[1] && cbinfo->type == Ex_CbActivate) {
        panes[2].setVisible(!panes[2].isFlagVisible());
        return Ex_Continue;
    }
    if (widget == &btns0[4] && cbinfo->type == Ex_CbActivate)
        return Ex_Halt;
    return Ex_Continue;
}
```

`tryAddListenerCopy()`는 콜백을 GUI 스레드의 고정 풀 `gWatchGui.cbpool`에 복사합니다. 등록에 실패하면 `initBtn()`이 `false`를 반환하고 `WndMain::start()`가 초기화를 중단합니다. `start()`는 활성화 정보를 출력하는 캡처 없는 람다도 같은 풀에 등록합니다. `ExCallback`으로 멤버 함수와 일반 함수를 호출하는 예제는 [poly_test()](../../../appdemo/src/appdemo.cpp)에서 확인하면 됩니다.

오른쪽 두 번째 버튼 `btns2[1]`도 같은 리스너를 사용합니다. [onActBtns()](../../../appdemo/src/view/wndmain.cpp)는 활성화될 때 [WgtChannels](../../../appdemo/src/view/wgtchannels.cpp)의 `open()` 또는 `close()`를 호출하고 버튼에 `damage()`를 요청합니다. `onDrawBtns()`는 연결 동작을 시작하면 `Disconnect`, 종료하면 `Connect 4`를 그립니다.

Draw 콜백은 위젯 상태를 읽고 전달받은 `damage` 영역에만 그립니다. 버튼 문구나 위치를 바꾸고 `damage()`를 요청하는 일은 입력 리스너나 타이머에서 처리합니다.

### 길게 누를 때와 짧게 누를 때

아래는 오른쪽 패널을 왼쪽으로 옮기는 동작만 따로 뽑은 예입니다. 초기화한 버튼과 패널을 넘겨주세요. 패널은 버튼의 콜백이 실행되는 동안 유효해야 합니다.

```cpp
#include <extk2.h>

void bindMoveLeft(ExWidget& button, ExWidget& panel) {
    button.setFlags(Ex_FocusRender | Ex_Selectable | Ex_AutoHighlight);
    button.addListener([](void* data, ExWidget*, ExCbInfo* info) -> uint32 {
        if (info->type == Ex_CbButRepeat ||
            (info->type == Ex_CbActivate && info->subtype == 0)) {
            auto& target = *static_cast<ExWidget*>(data);
            ExPoint pos(target.area.u.pt);
            pos.x -= 10;
            target.setPos(pos);
        }
        return Ex_Continue;
    }, static_cast<void*>(&panel), Ex_CbActivate);
}
```

버튼을 길게 누르면 `Ex_CbButRepeat`가 올 때마다 패널이 이동합니다. 짧게 눌렀다 놓으면 `Ex_CbActivate`에서 한 번 이동합니다. 이때 `subtype`이 0인지 검사해 반복 입력 후 손을 뗄 때는 한 번 더 이동하지 않도록 합니다. 원본의 공통 처리기는 `Ex_CbButPress`에서 `giveFocus()`도 호출합니다.

## 2. 레이아웃 콜백

[WndMain::start()](../../../appdemo/src/view/wndmain.cpp)가 등록한 첫 배치 필터는 `WM_CREATE`를 한 번만 처리합니다. Linux에서는 설정에서 읽은 크기를, Windows에서는 `GetClientRect()`로 얻은 크기를 사용합니다. 아래 예제는 Linux에서 실행하는 람다의 본문을 별도 함수로 옮긴 것입니다. `env.h`는 [extk-1.2/appdemo/src/](../../../appdemo/src/env.h)에 있습니다. `Ex_Break`로 현재 메시지 처리를 끝내고 `Ex_Remove`로 필터를 제거합니다.

```cpp
#include <extk2.h>
#include "env.h"

uint32 firstLayout(void*, ExWindow* window, ExCbInfo* info) {
    if (info->exmsg->message != WM_CREATE)
        return Ex_Continue;
    info->exmsg->lResult = 0;
    ExRect rc(0, 0, env.wnd.w, env.wnd.h);
    (void)window->layout(rc);
    return Ex_Break | Ex_Remove;
}
```

윈도우와 패널에는 각각 `Ex_CbLayout` 리스너가 있습니다. 윈도우의 `onLayout()`은 제목 영역과 여백을 뺀 사각형으로 `panes[0].layout()`을 호출합니다. 그러면 패널의 리스너가 아래쪽 버튼 5개를 배치합니다. 배치가 끝나면 `cbinfo->subtype`을 `Ex_LayoutDone`으로 설정합니다.

### 불투명 영역과 자체 캔버스

[아래 패널](../../../appdemo/src/view/wndmain.cpp)은 모서리를 4픽셀씩 깎은 팔각형입니다. `onLayout()`은 좌우 8픽셀, 위아래 2픽셀을 뺀 사각형만 불투명 영역으로 지정합니다. 아래 예제는 `panes[0]`과 `a0`을 인자로 받고, 패널이 너무 작아 사각형을 만들 수 없으면 이전 영역을 지웁니다.

```cpp
#include <extk2.h>

void setPaneOpaqueRegion(ExWidget& pane, const ExRect& area) {
    const ExBox inside(8, 2, area.w - 8, area.h - 2);
    pane.setOpaqueRegion(inside.valid() ? ExRegion(inside) : ExRegion());
}
```

`panes[0]`에는 `Ex_HasOwnGC`도 설정합니다. 패널의 레이아웃 콜백에서 자체 캔버스의 크기를 맞춥니다. `onDrawPane()`은 자체 캔버스에 패널을 그려 두고, 부모 캔버스에 그릴 때는 이 결과를 복사합니다. 두 단계에서 영역을 계산하는 방법은 [자체 캔버스의 컬링](libex2-04.md#9-owngc-레이어와-멀티스레드-렌더링)에서 확인하면 됩니다.

## 3. 드래그로 위젯 옮기기

`WndMain::onActBkgd()`에서 `Ex_CbButPress`를 받으면 포인터 위치를 기억하고 `setCapture(&wgtBkgd)`로 캡처합니다. `Ex_CbPtrMove`가 오면 `Ex_ButPressed`를 확인하고 직전 좌표와 현재 좌표의 차이만큼 `setPos()`로 옮깁니다. 이동할 때마다 기준 좌표도 갱신합니다. 아래 패널, 백버퍼 뷰어, 설정 대화상자 제목 표시줄에서도 이 동작을 살펴볼 수 있습니다.

Windows와 X11에서는 메뉴 위의 제목 위젯을 끌어보면 됩니다. [WndMain::onTitle()](../../../appdemo/src/view/wndtitle.cpp)이 메인 윈도우 전체를 옮기므로 제목 위젯과 메뉴 사이의 간격은 그대로입니다. 같은 위치에서 더블클릭하면 `toggleBorder()`로 운영체제의 제목 표시줄과 테두리 표시 상태를 전환합니다.

## 4. 타이머 애니메이션

[`WndMain::start(WatchApp& app)`](../../../appdemo/src/view/wndmain.cpp)은 마지막에 `startFrames(app)`을 호출해 글자와 메뉴 배경, 백버퍼와 왼쪽 패널의 타이머를 Main Watch에 연결합니다. 글자 타이머 `toyTimer`는 1 ms 뒤에 처음 호출되고 이후 50 ms마다 실행됩니다. 메인 스레드가 [경과 시간에 따른 글자 위치·간격·불투명도와 문자열](../../../appdemo/src/view/wndmain.h)을 계산합니다. GUI 스레드는 값이 바뀔 때만 `toy.damage()`를 호출하고 `onDrawToy()`에서 새 상태로 글자를 그립니다. 팝업 메뉴도 같은 방식으로 33 ms마다 배경의 불투명도를 계산합니다. 반투명한 글자를 다시 그리면 글자 아래의 배경과 이미지도 겹치는 범위만큼 다시 그립니다. [글자 애니메이션 코드 해설](../../refdoc/ko/app/appdemo-05.md)에서 이전 프레임과 비교하는 과정을 확인하면 됩니다.

## 5. 백버퍼 위젯

`wndBackBuf`는 360×240 크기의 `ExWindow`에 자체 `ExCanvas`를 붙인 백버퍼 위젯입니다. 화면에 직접 띄우지 않고 다른 위젯에서 그 결과를 합성합니다.

![25 ms마다 백버퍼의 버튼이 움직이면 뷰어에 갱신을 요청하고 메인 윈도우가 그 위치에 백버퍼를 불투명도 75%로 합성합니다.](img/appdemo-03-01-back-buffer.svg)

`WndMain::startFrames(WatchApp& app)`에서 멤버 타이머 `backBufUpdater`를 Main Watch에 등록합니다. `DemoAnimation::backDelayMs`는 1 ms, `motionPeriodMs`는 25 ms입니다.

```cpp
backBufUpdater.init(&app, this, &WndMain::updateFrame);
backBufUpdater.start(DemoAnimation::backDelayMs, DemoAnimation::motionPeriodMs);
```

메인 스레드가 25 ms 간격으로 버튼의 가로 위치와 배경 오프셋을 계산합니다. GUI 스레드의 [presentFrame()](../../../appdemo/src/view/wndmain.cpp)은 버튼을 옮긴 뒤 `wndBackBuf.damage()`와 `wndBackBuf.flush()`를 호출합니다. `onFlushBackBuf()`는 `wndBackBuf.render()`가 성공했을 때만 `wgtBackViewer.damage()`로 뷰어 갱신을 요청합니다. 메인 윈도우를 그릴 때 `onDrawBackBuf()`가 뷰어의 현재 위치에 표면을 놓고 EXGL의 `gl.paintWithAlpha(.75)` 또는 Cairo의 `cairo_paint_with_alpha(gl, .75)`로 합성합니다. 기본 구성에서는 `ExglCtx`를 사용합니다. `CONF_CAIRO=y`에서는 [AppGl](../../../appcommon/appgl.h)이 같은 픽셀 버퍼를 사용하는 Cairo 그리기 객체입니다.

글자 애니메이션의 20 Hz와 백버퍼의 40 Hz는 타이머 설정에서 계산한 호출 빈도입니다. 실제 초당 화면 갱신 횟수는 그리기 비용과 이벤트 처리 시간에 따라 달라집니다.

## 6. 모달 대화상자

`WndMain`은 `WgtSetup`과 자식 위젯을 초기화하고 윈도우에 필터와 핸들러를 미리 등록합니다. `Setup`을 누르면 [showModal()](../../../appdemo/src/view/wgtsetup.cpp)이 `gWatchGui.beginModal()`로 지역 제어 객체를 등록하고 대화상자를 붙입니다. 그 윈도우에 남은 마우스 메시지를 걸러 낸 뒤 `gWatchGui.runModal()`로 입력과 그리기를 계속 처리합니다.

이 앱에서는 `exWatchDisp`가 가리키는 `gWatchGui`만 [모달 루프](../../refdoc/ko/api/ExWatch.md#beginmodal)에 진입합니다. Main Watch에서 대화상자를 열려면 `gWatchGui.post()`로 작업을 전달합니다. 다른 스레드에서도 등록한 핸들로 응답하거나 취소할 수 있습니다.

첫 탭 `TCP`의 `−`와 `+`로 [4채널 통신](../../refdoc/ko/app/appdemo.md#connect-4)의 목표 전송률과 데이터 크기를 조절해보면 됩니다. [WgtPage1::onAdjust()와 onKey()](../../../appdemo/src/view/wgtsetup.cpp)는 마우스와 키보드 입력을 같은 `adjust()` 함수로 처리합니다. 모달 루프에서도 터미널 갱신 타이머가 실행됩니다. 통신 설정을 바꾸면 [WatchNet](../../../appdemo/src/watchnet.h)이 네 채널에서 새 요청을 보류합니다. 이전 응답을 모두 검증하면 [WgtChannels](../../../appdemo/src/view/wgtchannels.cpp)가 `set`을 한 번 보냅니다. 서버가 `SET tcp`로 확인하면 네 채널에서 새 값으로 전송을 재개합니다.

`F2`를 누르면 [Stress Test](../../refdoc/ko/app/appdemo.md#stress-test) 탭이 열립니다. `Off` 상태에서 `Tab`으로 항목 간에 포커스를 옮기며 채널당 동시 요청 수, 초당 목표 프레임 수, 반투명 합성 횟수를 미리 정할 수 있습니다. `F2 → End`로 부하 시험을 켠 뒤 `F1`을 누르면 `TCP` 탭에서 전송률을 `Unlimited`까지, 본문 크기를 65,536바이트까지 높일 수 있습니다. `F2 → Home`으로 끄면 부하 시험 전의 전송률과 본문 크기가 복원됩니다. [키보드 조작법](../../refdoc/ko/app/appdemo-04.md#키보드로-열고-닫기)에서 각 키의 동작을 확인하면 됩니다.

오른쪽 위 닫기 아이콘 `×`와 `Esc`는 `gWatchGui.endModal()`로 `0x3f`를 전달합니다. 모달 호출이 반환되면 대화상자를 숨겨 트리에서 분리합니다. 그동안에도 부하 시험은 계속됩니다. 다음에 열면 새 핸들로 같은 위젯을 재사용하므로 마지막 탭과 설정이 유지됩니다.

필터, 핸들러와 레이아웃 리스너는 위젯이 분리된 뒤에도 부모 윈도우에 등록되어 있습니다. 설정 위젯을 정리할 때 [WgtSetup::fini()](../../../appdemo/src/view/wgtsetup.cpp)에서 `filter.unbind()`, `handler.unbind()`와 `parentLayout.unbind()`로 등록을 해제합니다.

## 7. 키보드 필터

[WndMain::onFilter()](../../../appdemo/src/view/wndmain.cpp)에서 `WM_KEYDOWN`과 `VK_*`를 확인합니다. 방향키와 Tab은 앱의 이동 표를 참조하는 `moveFocus()`로 포커스를 옮기고 Enter와 Space는 포커스를 받은 위젯에 `invokeListener()`로 `Ex_CbActivate`를 보냅니다. 설정 대화상자가 열려 있으면 대화상자의 필터가 먼저 키를 처리합니다. [appcore 시험 결과](appdemo-01.md#버튼-동작)가 표시된 동안에는 Esc로 결과 위젯을 닫습니다. 시험이 진행 중이면 먼저 중지합니다. 메인 화면에서 Esc를 누르면 `ExQuitMainLoop()`를 호출하고 `Ex_Halt`를 반환합니다.

필터와 핸들러는 별도 목록입니다. `onFilter()`의 시험 코드에서는 필터가 20번 호출되면 `mainHandler.unbind()`로 핸들러를 해제합니다. 40번째 호출에서 `tryAddHandlerCopy()`로 다시 등록하고 횟수를 0으로 되돌립니다. 이 과정에서 현재 순회 중인 필터 목록은 바뀌지 않습니다.

## 8. 화면 출력 (LcdOut)

버튼은 `initBtn()`에서 `drawFunc`를 `WndMain::onDrawBtns`에 연결합니다. Linux의 [run_window()](../../../appdemo/src/appdemo.cpp)는 메인 윈도우의 `flushFunc`에 `ExFlushFunc(&gLcdOut, &LcdOut::onFlush)`를 지정합니다. [LcdOut::onFlush()](../../../appdemo/src/lcdout.cpp)는 `window->render(painted)`가 성공한 뒤 최종 갱신 영역을 확인합니다. 렌더링에 실패하거나 갱신 영역이 비어 있으면 화면 전송을 건너뜁니다. 처음에 표시한 영역이 비어 있어도 새로 드러난 영역이 생길 수 있기 때문입니다. Cairo 구성의 출력 순서는 다음과 같습니다.

```text
ExRegion painted
  → window->render(painted)
  → painted.empty()이면 복사 생략
  → Cairo에 회전과 painted.extent 클립 적용
  → 윈도우 캔버스를 XImage 또는 mmap한 프레임버퍼에 복사
```

기본 EXGL 구성에서 영역을 저장할 공간이 부족하면 마지막으로 완성한 프레임을 유지합니다. 프레임을 정상적으로 그리면 `presenter.present()`가 픽셀 버퍼와 `painted.extent`를 받아 출력 영역을 구합니다. X11에서는 윈도우가 화면에 매핑된 상태인지 먼저 확인합니다. 회전이 없고 최종 영역의 경계 사각형이 이미지 안에 있으면 그 사각형만, 그 밖에는 전체 이미지를 `XPutImage()` 한 번으로 보냅니다. `XFlush()` 뒤에는 소켓에서 이미 Xlib 버퍼로 넘어온 이벤트가 남지 않도록 `onXeventSample()`도 호출합니다. [appdemo2의 X11 출력](appdemo2-06.md)에서는 각 사각형을 따로 보냅니다.

### 갱신 영역 확인하기

디버그 빌드에서 `Draw Trace`를 누르면 다시 그린 영역에 색이 바뀌는 테두리가 나타납니다. 한 번 더 누르면 테두리가 사라집니다. [WndMain::onDrawTrap()과 버튼 콜백](../../../appdemo/src/view/wndmain.cpp)을 독립 함수로 옮긴 예입니다. 표시를 끌 때는 `damage()`로 마지막 테두리가 그려진 자리를 갱신합니다.

`exglBitmapDrawBox()`는 테두리 색을 픽셀에 그대로 씁니다. 일곱 색 모두 상위 바이트를 `0xFF`로 지정해 테두리를 불투명하게 그립니다.

```cpp
#include <extk2.h>

static void drawTrap(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage) {
    static int id = 0;
    static constexpr uint32 color[] = {
        0xff0000ffU, 0xff00ff00U, 0xffff0000U, 0xff00ffffU, 0xffff00ffU, 0xffffff00U, 0xffffffffU
    };
    for (int i = 0; i < damage->n_boxes; ++i) {
        ExBox box = damage->boxes[i];
        box.move(-canvas->origin.x, -canvas->origin.y);
        exglBitmapDrawBox(canvas->fbo, box, color[id]);
    }
    id = (id + 1) % 7;
}

void toggleTrap(ExWindow& window) {
    if (!exDrawFuncTrap) {
        exDrawFuncTrap = ExDrawFunc(drawTrap, static_cast<void*>(nullptr));
    } else {
        exDrawFuncTrap = ExDrawFunc();
        window.damage();
    }
}
```

글자 주변의 작은 영역이 바뀌는데도 넓은 테두리가 계속 나타나면 `damage`의 범위와 패널의 불투명 영역을 확인하면 됩니다. `WndMain::onDrawBkgd()`는 배경 이미지가 덮을 부분을 `damage`에서 미리 빼고 남은 부분만 단색으로 채웁니다.

## 9. 콘솔 명령 처리기

### ExCallbackList로 명령 나누기

Linux용 appdemo는 [표준 입력과 FIFO로 받은 명령](../../../appdemo/src/watch.cpp)을 Main Watch에서 `gWatchGui.post()`로 보냅니다. GUI 스레드가 `ExCallbackList`를 호출합니다. `halt` 한 줄을 입력했을 때 어느 처리기까지 호출되는지 살펴봅니다.

```cpp
ExCallbackList cmdline_callback_list;

static uint32 cmdline_halt(void*, const int32* argc, const char** argv) {
    if (0 == exstrcmp(argv[0], "halt")) {
        gWatchGui.setHalt();
        return Ex_Break;            // 처리 완료
    }
    return Ex_Continue;             // 다음 처리기로
}

cmdline_callback_list.add(cmdline_halt, static_cast<void*>(nullptr));
cmdline_callback_list.add(cmdline_dprint, static_cast<void*>(nullptr));
cmdline_callback_list.add(cmdline_window, static_cast<void*>(nullptr));
cmdline_callback_list.add(cmdline_coverage, static_cast<void*>(nullptr));

// 명령 한 줄을 받으면
cmdline_callback_list.invoke(&argc, &argv[0]);
```

위 예제는 함수와 데이터를 직접 넘깁니다. [실제 앱](../../../appdemo/src/appdemo.cpp)은 `gWatchGui.cbcmdline`에 준비한 네 객체를 등록합니다. 우선순위가 같아 `cmdline_coverage` → `cmdline_window` → `cmdline_dprint` → `cmdline_halt` 순으로 호출합니다. 마지막 처리기가 `gWatchGui.setHalt()`를 호출하면 GUI 루프가 끝납니다. `Ex_Break`는 그 명령의 목록 순회만 중단합니다.

`ExCallbackList`는 두 인자를 `const void*`로 받습니다. 호출자가 넘긴 `argc`, `argv`의 실제 타입과 수명을 각 처리기의 인자에 맞춰야 합니다.

### 위젯 수 확인하기

Linux에서 `enum`을 입력하면 위젯 트리의 마지막에 `enum: total … widgets`가 표시됩니다. [cmdline_window()](../../../appdemo/src/appdemo.cpp)는 `ExWindow::enumBackToFront()`의 시작과 끝 인자에 같은 `ExApp::mainWnd`를 넘깁니다. `on_enum()`은 `Ex_CbEnumEnter`를 받을 때만 `subtype`을 늘려 메인 윈도우를 포함한 위젯 수를 셉니다. [위젯 트리의 순회 방향](libex2-05.md#3-순회-뒤에서-앞-앞에서-뒤)을 확인한 뒤 `List Widgets` 버튼으로 두 방향의 출력 순서를 비교해보면 됩니다.

### 명령 추가하기

Linux에서 [`run_window(WatchGui& gui)`](../../../appdemo/src/appdemo.cpp)가 기존 명령을 등록한 직후 아래 예제의 `registerHello(cmdline_callback_list)`를 호출해주세요. 이 함수는 명령 이름까지 포함해 인수 개수를 셉니다.

```cpp
#include <extk2.h>
#include <cstdio>
#include <cstring>

static uint32 hello(void*, const int32* argc, const char** argv) {
    if (*argc == 0 || std::strcmp(argv[0], "hello") != 0)
        return Ex_Continue;
    std::printf("hello, %d args\n", *argc);
    return Ex_Break;
}

void registerHello(ExCallbackList& commands) {
    commands.add(hello, static_cast<void*>(nullptr));
}
```

등록 직후 `hello a b`를 보내면 `hello, 3 args`가 표시됩니다. `hello` 이외의 명령은 `Ex_Continue`로 기존 처리기에 전달합니다.
이 예제는 `gWatchGui.cbcmdline` 배열 밖에 콜백을 추가합니다. 종료할 때 `WatchGui::runGui()`에서 남은 등록 수를 확인하기 전에 `cmdline_callback_list.remove(ExCallback(hello, static_cast<void*>(nullptr)))`로 해제해주세요.

## 10. 내 앱으로 시작하기

1. Linux의 `extk-1.2/`에서 `cp -R appdemo myapp`으로 예제를 복사하고 [최상위 Makefile](../../../Makefile)의 `SUBDIRS := libex2 libexux appdemo` 끝에 `myapp`을 추가해주세요.
2. 하위 디렉터리에서 `make`를 실행하는 규칙의 첫 줄을 `libex2 libexux appdemo appdemo2 apptetris appkodi appcai myapp:`으로 바꿔주세요. 병렬 빌드에서도 코어가 먼저 준비되도록 `libexux: libex2` 다음 줄에 `myapp: libex2`를 추가해주세요.
3. `make -n CONF_X11=y myapp`의 출력에 `make -C myapp all`이 있는지 확인한 뒤 `make CONF_X11=y myapp`으로 빌드해주세요. Linux x86-64의 기본 EXGL 디버그 빌드에서는 `out/dbg/myapp_x11_x64_exgl_a.bin`이 생성됩니다.
4. `appdemo.cpp`의 예제 호출을 정리하고 설정 파일 이름, FIFO 경로, 사용할 화면·입력 장치와 리소스를 정해주세요.
5. `gWndMain->start(gWatchApp)`의 초기화 순서와 `flushFunc` 연결은 유지하면서 필요한 위젯과 레이아웃을 구성해주세요.
6. 통신이나 센서 처리처럼 오래 걸리는 작업은 별도 `ExWatch`에서 실행하고 완료 메시지를 GUI 스레드로 보내주세요.

## 마치며

버튼과 패널, 백버퍼, 명령 처리기는 모두 `libex2`의 위젯과 콜백으로 만들었습니다. 필요한 패턴만 골라 옮기고 `gWndMain->start(gWatchApp)`의 초기화 순서를 유지하면 두 스레드 구조를 그대로 사용할 수 있습니다.

이것으로 appdemo 편을 마칩니다. 다음 글부터는 libexux 위젯을 함께 쓰는 appdemo2 예제를 11편에 걸쳐 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/appdemo/src/`)
- [[libex2-02] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md)
- [[appdemo-02] 두 스레드의 시작과 종료](appdemo-02.md)
- 라이선스: MIT
