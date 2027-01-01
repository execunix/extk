# [libex2-04] ExRender의 영역 기반 컬링과 Opaque/Transparent 그리기 최적화

[English](en/libex2-04.md)

[전체 목록](README.md) · 게시글 12 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=12) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-03.html) · [이전 글](libex2-03.md) · [다음 글](libex2-05.md)

## 개요

앞에 있는 패널이 투명할 때 그 뒤의 버튼을 바꾸면 윈도우 배경과 버튼, 패널을 차례로 다시 그립니다. 패널이 버튼을 완전히 덮고 그 부분을 불투명으로 등록했다면 같은 요청에도 그리기 함수가 한 번도 호출되지 않습니다.

libex2의 [ExRender](../../../libex2/extk/exrender.cpp)는 바뀐 영역(**damage**)에서 앞쪽의 불투명한 위젯이 가린 부분을 제외합니다(**occlusion culling**). 남은 부분은 뒤에서 앞으로 그립니다(**painter's algorithm**). 이 글에서는 같은 위치에 겹친 위젯의 불투명 영역을 바꿔 가며 다시 그리는 범위와 호출 횟수를 확인합니다.

**핵심 요약**

- 불투명으로 표시한 위젯 뒤의 영역은 다시 그리지 않으므로, 그 위젯의 그리기 함수는 불투명 영역의 모든 픽셀을 알파 1로 칠해야 합니다.
- 영역 계산은 X Window System의 리전 코드를 바탕으로 한 `ExRegion`이 맡고, 앱은 `render(painted)`로 이번에 갱신한 영역을 받아 출력 장치로 보냅니다.
- 기본 최적화는 내용이 바뀐 가장 작은 위젯에만 `damage()`를 요청하고, 그리지 않는 컨테이너에는 `drawFunc`를 두지 않는 것입니다.

**목차**

1. [ExRender 개요](#1-exrender-개요)
2. [렌더링에 쓰이는 데이터](#2-렌더링에-쓰이는-데이터)
3. [변경에서 화면까지](#3-변경에서-화면까지)
4. [노출 영역 계산](#4-노출-영역-계산)
5. [불투명 영역 계산](#5-불투명-영역-계산)
6. [그리기 단계](#6-그리기-단계)
7. [실험: 무엇이 다시 그려지는가](#7-실험-무엇이-다시-그려지는가)
8. [Opaque/Transparent 그리기 최적화 기법](#8-opaquetransparent-그리기-최적화-기법)
9. [OwnGC 레이어와 멀티스레드 렌더링](#9-owngc-레이어와-멀티스레드-렌더링)
10. [주의할 점](#10-주의할-점)

## 1. ExRender 개요

[`ExRender`](../../../libex2/extk/exrender.h)는 위젯 트리를 검사해 다시 칠할 영역을 정하고 캔버스에 그립니다. `Ex_Rebuild`가 있으면 `Culling4ST`가 한 번의 순회로 노출 영역과 불투명 영역을 계산합니다. 내용만 바뀌었다면 기존에 계산해 둔 가시 영역을 사용할 수 있습니다.

이 글의 예제는 [`<extk2.h>`](../../../libex2/extk/extk2.h)와 `libex2`를 사용합니다. `libex2`가 제공하는 [`ExglCtx`](../../../libex2/exgl/exgl.cpp)은 캔버스와 그릴 영역을 인자로 받습니다. `libex2`와 `libexux`는 모두 EXGL로 그립니다. Cairo를 쓰는 앱은 [appgl.cpp](../../../appcommon/appgl.cpp)를 추가로 컴파일하고 Cairo를 링크합니다.

출력 함수는 [`render(painted)`](../../../libex2/extk/exwindow.cpp)에 **별도의 영역 객체**를 넘겨 이번에 갱신한 부분을 받습니다. 아래 예제의 `send`는 캔버스에서 그 사각형을 출력 장치로 보내는 앱 함수입니다.

```cpp
#include <extk2.h>

void present(ExWindow& window, void (*send)(ExCanvas*, const ExBox&)) {
    ExRegion painted;
    window.render(painted);
    for (int i = 0; i < painted.n_boxes; ++i)
        send(window.canvas, painted.boxes[i]);
}
```

[`flushFunc`](../../../libex2/extk/exwindow.cpp)가 처음 받는 영역은 `canvas->update`를 가리킵니다. 컬링에서 영역이 더해질 수 있으므로 처음에 비었다고 렌더링을 생략하면 안 됩니다. 렌더러는 최종 영역을 루트의 `extent`로 제한하고 `painted`에 복사한 뒤 그립니다. 그리기를 마치면 `update`를 비웁니다.

영역 계산은 [`ExRegion`](../../../libex2/extk/exregion.cpp)이 맡습니다. X Window System의 리전 코드(The Open Group / DEC)를 바탕으로 구현했습니다. 영역을 겹치지 않는 사각형 띠(band)들의 목록으로 표현해 합집합, 교집합, 차집합을 빠르게 계산합니다.

## 2. 렌더링에 쓰이는 데이터

### 위젯마다

| 멤버 | 좌표계 | 의미 |
| --- | --- | --- |
| `area` | 부모 기준 | 앱이 정한 위치와 크기 |
| `origin` | 윈도우 기준 | 위젯 왼쪽 위의 좌표 |
| `extent` | 윈도우 기준 | 화면에서 차지하는 사각형. **부모의 extent와 교차**시켜 부모 밖으로 나간 부분은 잘림 |
| `visualRgn` | 윈도우 기준 | **실제로 보이는 영역** = extent − 앞쪽 불투명 영역 |
| `opaqueRgn` | 위젯 기준 | 위젯 안에서 불투명한 부분 (`setOpaqueRegion`) |
| `drawFunc` | - | 그리기 함수. 없으면 투명한 컨테이너로 취급 |

### 플래그

| 플래그 | 의미 |
| --- | --- |
| `Ex_Rebuild` | 영역 다시 계산 필요 (자신이나 자손의 배치, 표시 상태 변경) |
| `Ex_Exposed` | 위치, 크기, 표시 상태가 바뀜. 예전 영역과 새 영역을 모두 다시 그려야 함 |
| `Ex_Damaged` | `damage()`가 내용 변경을 등록함. 실제 그릴 부분은 최종 update와 교차시켜 정함 |
| `Ex_Opaque` | extent 전체가 불투명 |
| `Ex_HasOwnGC` | 자기 캔버스를 가진 레이어 (9절) |

### 캔버스마다

| 멤버 | 의미 |
| --- | --- |
| `origin` | 윈도우 좌표로 나타낸 캔버스 왼쪽 위의 위치 |
| `fbo` | 픽셀을 저장하는 [`ExImage`](../../../libex2/extk/eximage.h)입니다. 크기를 바꾸면 버퍼가 교체될 수 있으므로 그릴 때마다 `fbo.bits`와 한 행의 바이트 수 `fbo.bpl`을 다시 읽습니다. |
| `dc` | 앱이 소유하는 그리기 객체를 가리키는 포인터(`ExAppGl*`)입니다. 필요할 때만 지정합니다. |
| `update` | 이번에 다시 그릴 영역. 그리기 전에 `painted`에 복사하고 그린 뒤 비웁니다. |
| `opaque` | 마지막 컬링에서 누적된 불투명 영역 |
| `copyRgn` | 자체 캔버스가 있는 레이어에서 부모 캔버스로 복사할 수 있는 영역 |

[ExRegion::Storage](../../../libex2/extk/exregion.h)로 갱신 영역의 용량을 고정할 수 있습니다. 윈도우나 자체 캔버스의 `update`에 사각형을 모두 담지 못하면 [ExRender](../../../libex2/extk/exrender.cpp)가 전체 경계 사각형 하나로 바꿔 다시 그립니다. 다른 영역은 호출자가 `overflowed()`로 용량 초과를 확인합니다.

## 3. 변경에서 화면까지

[위젯 API](../../../libex2/extk/exwidget.cpp)는 플래그와 `update` 영역에 변경을 표시합니다. 실제 계산과 그리기는 다음 `render()`에서 한꺼번에 합니다.

| API | 표시하는 것 | 결과 |
| --- | --- | --- |
| `damage()` | `Ex_Damaged`, update += visualRgn | 내용만 달라지면 기존 가시 영역을 사용합니다. 이미 갱신 예정이거나 가시 영역이 비었으면 중복 등록을 생략합니다. |
| `damage(clip)` | 유효한 윈도우 좌표 사각형을 자신과 조상의 캔버스에 추가 | 보이는 경우에 적용하며 위젯 경계로 자동 제한하지 않음 |
| `setPos()`, `setArea()`, `setSize()` | `Ex_Exposed`, 캔버스를 가진 조상에 `Ex_Rebuild` | 예전 영역 + 새 영역을 다시 그림 |
| `setVisible()` | `Ex_Exposed`, `Ex_Rebuild` | 숨기면 입력 상태를 정리하고 다음 컬링에서 이전 자리를 복구 |
| `layout()` | `Ex_Exposed`, `Ex_Rebuild` | 레이아웃 콜백 후 영역 재계산 |
| `setOpaque()`, `setOpaqueRegion()` | `Ex_Exposed`, `Ex_Rebuild` | 불투명 영역 재계산 |
| `toFront()`, `toBack()` | 부모에 갱신 요청과 `Ex_Rebuild` | 같은 부모에서 [형제 순서를 바꿀 때](libex2-05.md) 지나친 형제와 겹친 영역을 다시 그립니다. |

![내용 변경으로 등록한 가시 영역과 위치 변경으로 노출된 영역을 합쳐 출력하는 순서](img/libex2-04-01-update-flow.svg)

[`ExWindow::flush()`](../../../libex2/extk/exwindow.cpp)는 등록된 `flushFunc`를 호출합니다. 출력 함수에서 `render(painted)`가 0을 반환한 뒤 `painted`를 확인하면 새로 드러난 부분까지 출력할 수 있습니다. 렌더링에 실패하면 전송을 건너뛰고 다음 호출에서 전체 영역을 다시 그립니다.

`ExApp::runGui()`에서는 `exWatchDisp`가 [GUI 루프](../../../libex2/extk/exmodal.cpp)를 실행합니다. 한 회차에 메시지를 최대 64건 처리하고 만료된 타이머를 최대 64개 호출합니다. 루프가 계속 실행 중이고 메인 윈도우가 있으면 `mainWnd->flush()`를 한 번 호출해 그동안 쌓인 변경을 함께 그립니다.

## 4. 노출 영역 계산

[`Culling4ST::visit()`](../../../libex2/extk/exrender.cpp)는 위젯에 진입할 때 예전 `extent`를 보관합니다. 조상에서 변경을 물려받았거나 자신에게 `Ex_Exposed`가 있으면 `calcExtent()`로 표시할 범위를 다시 계산합니다. 이때 부모 밖으로 나온 부분은 잘립니다.

- 변경이 시작된 위젯에서 이전 자리와 새 자리를 합친 뒤 앞쪽의 `opaqueAcc`를 뺍니다. 남은 영역을 `exposeAcc`에 더합니다.
- 자손은 변경을 물려받아 자신의 위치를 다시 계산합니다. 조상에서 이미 처리한 영역은 중복해서 추가하지 않습니다.
- 숨겼거나 유효한 표시 범위가 없으면 `hide()`가 자손까지 `extent`, `visualRgn`과 갱신 플래그를 지웁니다. 이미 처리한 숨은 가지는 건너뜁니다.

## 5. 불투명 영역 계산

같은 순회에서 [`contents()`](../../../libex2/extk/exrender.cpp)는 맨 앞 자식부터 뒤쪽으로 방문하고, 돌아오면서 부모의 [`calcOpaque()`](../../../libex2/extk/exwidget.cpp)를 호출합니다. 앞쪽 위젯이 이동하면 뒤쪽 위젯 자체가 바뀌지 않아도 보이는 면적이 달라집니다.

1. `extent`에서 앞쪽의 누적 불투명 영역 `opaqueAcc`를 뺀 결과가 `visualRgn`입니다.
2. `drawFunc`가 없으면 가리는 영역을 더하지 않습니다. 그리기 함수가 있고 `Ex_Opaque`가 켜져 있으면 `extent` 전체를 더합니다.
3. 부분 불투명이라면 `opaqueRgn`을 `origin`만큼 윈도우 좌표로 옮겨 `extent`와 겹치는 부분만 더합니다.

순회를 마치면 `canvas->opaque`에 `opaqueAcc`를 복사하고 `canvas->update`에 `exposeAcc`를 합칩니다. 자체 캔버스를 쓰는 경우는 9절에서 설명합니다.

## 6. 그리기 단계

[`Drawing4ST::drawRecurs()`](../../../libex2/extk/exrender.cpp)는 부모를 먼저 그리고 자식을 head에서 tail 순으로 그립니다. `drawWidget()`는 전달받은 가시 영역과 `canvas->update`의 교집합을 구합니다. 교집합이 비어 있거나 `drawFunc`가 없으면 호출하지 않습니다.

[`ExDrawFunc`](../../../libex2/extk/excbfunc.h) 콜백이 받는 `damage`가 바로 이 교집합입니다. `Ex_Exposed`나 `Ex_Damaged`가 있어도 같은 계산을 합니다. 일반 위젯에서는 `visualRgn`을, 레이어를 부모에 복사할 때는 `copyRgn`을 가시 영역으로 사용합니다.

[표준 위젯](libex2-05.md#1-트리-구조)에서는 [`ExBasic::onDraw()`](../../../libex2/exux/exbasic.cpp)가 `canvas->gc()`로 컨텍스트를 빌려 위젯의 가상 함수 `paint()`를 호출합니다. 예를 들어 [`ExButton::paint()`](../../../libex2/exux/exbutton.cpp)는 버튼 상태에 맞춰 배경을 칠한 뒤 `ExLabel::paintContent()`로 이미지와 텍스트를 그립니다.

**Draw 콜백과 `paint()`에서는 현재 위젯과 다른 위젯 모두 조작할 수 없습니다.** 위젯 상태를 읽고 `damage` 안에만 그립니다. 위젯 생성·삭제, 배치·표시·포커스 변경과 `damage()` 호출은 입력 처리기나 타이머에서 합니다.

## 7. 실험: 무엇이 다시 그려지는가

다음은 300×200 `ExWindow`에 위젯 세 개를 두고 기록한 실험입니다. 현재 libex2에서도 메모리 캔버스와 그리기 콜백으로 여덟 단계의 호출 순서와 범위를 확인했습니다. 각 단계에서 변경 후 한 번씩 `wnd.render(painted)`를 호출합니다.

아래 예제를 libex2에 연결해 실행해보면 됩니다. 화면에 윈도우를 띄우지 않고 그리기 콜백에 전달되는 이름과 사각형만 기록합니다.

```cpp
#include <extk2.h>
#include <cstdio>

void initLayers(ExWindow& wnd, ExWidget& back, ExWidget& front, ExWidget& glass) {
    ExRect rect;
    back.init(&wnd, "back", &rect.set(50, 50, 100, 80));
    front.init(&wnd, "front", &rect.set(40, 40, 200, 120));
    glass.init(&wnd, "glass", &rect.set(200, 20, 60, 60));
}

void setUpperHalfOpaque(ExWidget& front) {
    front.setOpaque(false);
    front.setOpaqueRegion(ExRegion(ExBox(0, 0, 200, 60)));
}

static void traceDraw(void*, ExCanvas*, const ExWgtRes* w, const ExRegion* damage) {
    std::printf(" %s", w->getName());
    for (int i = 0; i < damage->n_boxes; ++i) {
        const auto& b = damage->boxes[i];
        std::printf(" (%d,%d)-(%d,%d)", b.l, b.t, b.r, b.b);
    }
}

int main() {
    ExWindow wnd;
    ExWidget back, front, glass;
    wnd.init("wnd", 300, 200);
    wnd.canvas = new ExCanvas;
    if (!wnd.canvas->init(&wnd)) {
        wnd.destroy();
        return 1;
    }
    initLayers(wnd, back, front, glass);
    ExWidget* const layers[] = { &wnd, &back, &front, &glass };
    for (ExWidget* layer : layers)
        layer->drawFunc = ExDrawFunc(traceDraw, static_cast<void*>(nullptr));
    ExRegion painted;
    auto frame = [&] (int step) {
        std::printf("%d", step);
        wnd.render(painted);
        std::printf(" painted=%d\n", painted.n_boxes);
    };
    frame(1);
    back.damage();                    frame(2);
    front.setOpaque(true);            frame(3);
    back.damage();                    frame(4);
    glass.damage();                   frame(5);
    glass.setPos(ExPoint(250, 150));  frame(6);
    setUpperHalfOpaque(front);        frame(7);
    back.damage();                    frame(8);
    wnd.destroy();
}
```

출력 끝의 `painted` 값은 프레임 전체에서 갱신한 사각형 수입니다. `ExRect`에는 왼쪽 위 좌표와 너비·높이를 넣습니다. 아래 표는 왼쪽 위와 오른쪽 아래의 **경계 좌표**를 윈도우 기준으로 표시합니다. 7단계에서 `setUpperHalfOpaque(front)`로 지정한 로컬 사각형은 윈도우 좌표로 (40,40)–(240,100)입니다.

![2단계와 4단계, 8단계에서 back의 보이는 부분이 각각 8000픽셀, 0픽셀, 3000픽셀인 이유](img/libex2-04-02-visible-area.svg)

| 단계 | 그려진 위젯과 영역 | 설명 |
| --- | --- | --- |
| 1. 첫 렌더링 (모두 투명) | wnd 전체, back, front, glass 전체 | 처음에는 모두 그림 |
| 2. `back.damage()`, front 투명 | wnd, back, front: 모두 (50,50)-(150,130)만 | back 영역만, 뒤에서 앞 순서로 다시 합성 |
| 3. `front.setOpaque(true)` | front 전체, glass (200,40)-(240,80) | front 뒤(wnd, back)는 그리지 않음 |
| 4. `back.damage()`, front 불투명 | **아무것도 그리지 않음** | back은 완전히 가려져 visualRgn이 비어 있음 |
| 5. `glass.damage()` | wnd 2개 박스 (front 밖 부분), front (200,40)-(240,80), glass 전체 | glass 아래에서 front에 가린 부분은 wnd를 그리지 않음 |
| 6. `glass.setPos(ExPoint(250, 150))` | wnd 3개 박스, front (200,40)-(240,80), glass (250,150)-(300,200) | 떠난 자리와 새 자리만. 새 위치는 `ExWindow` 밖으로 나간 부분이 잘림 |
| 7. front를 위쪽 절반만 불투명 (`setOpaqueRegion`) | wnd (40,100)-(240,160), back (50,100)-(150,130), front 전체 | 투명해진 아래쪽 절반 뒤만 다시 그림 |
| 8. `back.damage()` | wnd, back, front: 모두 (50,100)-(150,130)만 | 불투명한 위쪽 절반에 가린 back 부분은 그리지 않음 |

2단계에서는 `back`의 100×80픽셀, 8단계에서는 불투명한 부분 아래의 100×30픽셀만 다시 그립니다. 두 단계 모두 같은 영역을 세 위젯이 차례로 그립니다. 4단계에서는 `back.damage()`가 1을 반환하고 `painted`가 비어 있습니다.

6단계에서 `painted`에는 이전 위치 (200,20)–(260,80)과 윈도우 경계에서 잘린 새 위치 (250,150)–(300,200)을 나타내는 사각형 두 개가 들어갑니다. 윈도우 배경 콜백은 여기에서 `front`에 가려진 부분을 뺀 사각형 세 개를 받습니다. 이처럼 **프레임 전체의 갱신 영역**과 **각 위젯이 그리는 영역**은 다를 수 있습니다.

## 8. Opaque/Transparent 그리기 최적화 기법

### 8.1 꽉 채워 그리는 위젯은 Ex_Opaque

배경, 단색 버튼, 이미지처럼 extent의 모든 픽셀을 불투명하게 칠하는 위젯은 `setOpaque(true)`로 표시해주세요. 그 뒤의 위젯은 겹치는 부분을 그리지 않습니다.

> **규칙:** 불투명으로 표시한 영역은 그리기 함수가 **모든 픽셀을 알파 1로** 칠해야 합니다. 일부를 비워 두거나 반투명으로 칠하면, 뒤를 다시 그리지 않으므로 이전 프레임의 픽셀이 남습니다.

### 8.2 모양이 있는 위젯은 opaqueRgn

모서리가 둥글거나 깎인 패널처럼 가장자리만 투명한 위젯은 **안쪽 불투명 부분만** `setOpaqueRegion()`으로 지정합니다. 레이아웃이 바뀌면 위젯의 새 크기로 영역을 다시 계산합니다. [팔각형 패널의 불투명 영역](appdemo-03.md#불투명-영역과-자체-캔버스)에서 계산 예제를 확인하면 됩니다.

안쪽의 확실히 불투명한 부분만 지정해주세요. `isOpaque()`는 부분 불투명 영역만 있어도 참입니다. `setOpaque(false)`는 전체 플래그만 끄므로 이전에 지정한 부분까지 지우려면 `setOpaqueRegion(ExRegion())`도 호출해주세요.

### 8.3 불투명일 때는 빠른 경로로 그리기

[`exglBitmapBlit()`](../../../libex2/exgl/exgl.h)의 기본 모드 `ExglBlitMode::Copy`는 알파 바이트를 포함한 32비트 픽셀을 그대로 복사합니다. 배경 이미지가 완전히 불투명하고 원래 크기로 그릴 때 사용합니다. 원본과 대상 버퍼는 서로 겹치면 안 됩니다. 아래 예제는 이미지 왼쪽 위를 윈도우 좌표 `origin`에 놓고 이미지가 `damage` 전체를 덮는 경우입니다.

```cpp
#include <extk2.h>

void copyBackground(ExCanvas& canvas, const ExRegion& damage,
                    const ExImage& image, ExPoint origin) {
    for (int i = 0; i < damage.n_boxes; ++i) {
        const ExBox& b = damage.boxes[i];
        const ExRect area(b.l - canvas.origin.x, b.t - canvas.origin.y,
                          b.width(), b.height());
        exglBitmapBlit(canvas.fbo, area, image, {b.l - origin.x, b.t - origin.y});
    }
}
```

[EXGL](../../../libex2/exgl/exglsurface.cpp)은 동기식으로 픽셀을 쓰고, `exglBitmapBlit()`은 대상에 저장된 알파 정보를 무효화합니다. `fbo.bits`에 직접 쓴 경우에는 `ExglSurface::markDirty(&fbo)`를 호출해 이 정보를 무효화합니다. Cairo를 쓰는 앱에서는 픽셀에 직접 접근하기 전에 [`AppGl`](../../../appcommon/appgl.h)의 수명을 끝냅니다.

### 8.4 damage 박스 단위로 그리기

`damage->boxes`에는 윈도우 좌표로 표현한 사각형이 `damage->n_boxes`개 있습니다. 사각형별로 복사하면 사각형 사이의 빈 부분을 건너뜁니다. 사각형 왼쪽 위에서 `canvas.origin`을 빼면 복사할 대상 좌표가 되고 이미지 원점을 빼면 원본 좌표가 됩니다.

예를 들어 이미지와 단색 여백을 함께 그릴 때는 `ExRegion margin(*damage)`에서 이미지가 덮는 `ExBox`를 `subtract()`로 빼주세요. `margin.boxes`에 남은 사각형만 단색으로 채우고, 원래 `damage`와 이미지의 교집합만 위 예제처럼 복사합니다. 불투명한 여백을 그릴 때는 각 상자를 캔버스 좌표로 바꾼 뒤 `exglBitmapFill(canvas.fbo, box, color)`에 알파가 `0xff`인 색을 넘겨주세요. 바깥색까지 지정하면 손상 영역 밖의 픽셀도 덮어씁니다.

계산이 무거운 그리기(차트, 지도 등)는 `damage->extent`로 그릴 범위를 먼저 좁히는 것도 효과가 큽니다.

### 8.5 damage는 좁게

- 내용이 바뀐 **가장 작은 위젯**에 `damage()`를 불러주세요. 부모나 `ExWindow`에 부르면 그 위젯의 가시 영역 전체가 갱신 대상이 됩니다.
- 위젯 일부만 바뀌면 바뀐 부분을 윈도우 좌표로 변환하고 필요한 범위로 잘라 `damage(clip)`에 넘겨주세요.
- 위치만 바뀌면 `setPos()`를 써주세요. 떠난 자리와 새 자리만 다시 그립니다(실험 6단계).

### 8.6 투명 위젯의 비용 이해하기

투명 위젯을 다시 그리면 아래에 겹쳐 보이는 위젯도 그 영역을 다시 그립니다(실험 2단계). 자주 바뀌는 투명 위젯은 다음처럼 비용을 줄입니다.

- 위젯 크기를 실제 그리는 범위에 맞게 작게 잡기
- 바로 아래 배경을 불투명 위젯으로 만들어 다시 그려지는 층을 하나로 줄이기
- 아래가 복잡하면 9절의 OwnGC 레이어로 캐시하기

### 8.7 그리지 않는 컨테이너는 drawFunc 없이

자식을 묶기만 하는 컨테이너는 처음 그리기 전에 `container.drawFunc = ExDrawFunc();`로 [기본 시험용 그리기 함수](../../../libex2/extk/exwidget.cpp)를 해제해주세요. 그러면 렌더러가 컨테이너의 그리기 콜백을 건너뛰고, 컬링할 때도 컨테이너가 가리는 영역을 추가하지 않습니다. 보이지 않는 위젯(`setVisible(false)`)과 부모 밖으로 완전히 나간 위젯도 그리기 단계에서 건너뜁니다. 숨기거나 이동한 직후에는 컬링과 이전 자리 복구가 필요할 수 있습니다.

### 8.8 불투명 위젯은 앞쪽에

컬링은 앞에서 뒤로 불투명 영역을 쌓으므로, 크고 불투명한 위젯이 앞에 있을수록 많이 걸러집니다. 겹치는 순서를 정할 수 있다면 `toFront()` / `toBack()`으로 불투명한 것을 앞에 둬주세요.

### 8.9 다시 그리는 영역 눈으로 보기

디버그 빌드(`_DEBUG` → `DEBUG`)에서 전역 `exDrawFuncTrap`에 그리기 함수를 지정하면 위젯을 그린 뒤 같은 `damage` 영역으로 그 함수를 한 번 더 호출합니다. [갱신 영역에 테두리를 그리는 예](appdemo-03.md#갱신-영역-확인하기)처럼 테두리를 표시하면 어느 부분을 다시 그렸는지 알 수 있습니다.

## 9. OwnGC 레이어와 멀티스레드 렌더링

### Ex_HasOwnGC: 위젯 단위 캐시 레이어

![자체 캔버스 안에서 자식이 가린 배경을 제외하고 부모로 복사할 때는 레이어 밖의 앞 형제가 가린 부분을 제외하는 과정](img/libex2-04-03-layer-copy.svg)

위젯에 `Ex_HasOwnGC`를 설정하고 별도 `ExCanvas`를 연결하면 렌더러가 위젯 크기에 맞춰 버퍼를 준비합니다. `Culling4ST::layer()`는 레이어 밖의 불투명 영역을 `extent`에서 빼서 `copyRgn`을 구합니다. 레이어 안에서는 별도로 컬링하므로 자식이 가린 부분까지 부모로 복사할 수 있습니다.

레이어에 갱신할 부분이 있으면 `ExglOperator::Clear`로 그 부분을 지우고 자손까지 다시 그립니다. 이어서 부모 캔버스에서 레이어의 그리기 함수를 호출합니다. 다음 함수는 이때 복사를 마치면 참을 돌려줍니다. 거짓이면 호출한 쪽에서 레이어 내용을 그립니다.

```cpp
#include <extk2.h>

bool copyLayer(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
    if (!w->canvas || w->canvas == target) return false;
    ExglCtx& gl = target->gc();
    if (!gl.saveDraw()) return false;
    gl.identityMatrix();
    gl.clip(damage);
    const ExglCtx::Rect rc(w->calcRect());
    gl.set_source_surface(&w->canvas->fbo, rc.x, rc.y);
    gl.paint();
    gl.restoreDraw();
    return true;
}
```

위치만 바뀌고 이동시킨 이전 표시 범위가 새 범위를 포함하면 기존 픽셀을 재사용할 수 있습니다. 새로 드러난 부분이 있거나 레이어에 `Ex_Rebuild`나 갱신 요청이 남았으면 다시 그립니다. 이동과 함께 내용도 바뀌면 Draw 콜백 밖에서 `damage()`를 호출해주세요.

### render4MT

[호환용 `render4MT()`](../../../libex2/extk/exrender.cpp)는 `render()`를 호출합니다. 이 함수를 사용해도 별도의 그리기 스레드를 만들지 않습니다.

## 10. 주의할 점

| 항목 | 내용 |
| --- | --- |
| 불투명 영역 지정 오류 | 불투명 영역 안에 그리지 않거나 반투명으로 그린 픽셀이 있으면 이전 프레임이 남습니다. 모든 픽셀을 불투명하게 그릴지 확실하지 않으면 불투명 영역으로 지정하지 않습니다. |
| 그리기 함수 안에서의 범위 | `gl.clip(damage)`는 그릴 범위를 `damage`로 제한합니다. `canvas->fbo`에 직접 쓸 때는 `damage->boxes` 안에서만 써주세요. |
| `damage()`의 반환 | 숨김 플래그가 있으면 `uint32(-1)`, 이미 갱신 예정이거나 `visualRgn`이 비면 1, 새로 등록하면 0입니다. 이동 중인 자체 캔버스는 1을 반환해도 재계산을 요청할 수 있습니다. |
| 좌표계 | `area`는 부모 기준, `extent`, `visualRgn`, `damage`는 윈도우 기준, `opaqueRgn`은 위젯 기준입니다. 캔버스 메모리를 직접 다룰 때는 `canvas->origin`을 빼주세요. |
| 출력 범위 | `painted.boxes`의 각 사각형을 보내면 출력할 픽셀이 줄어듭니다. `painted.extent`를 한 번 보내면 사각형 사이의 빈 부분까지 전송하지만 호출 횟수를 줄일 수 있습니다. |

## 마치며

예제에서 앞쪽 위젯 전체를 불투명하게 표시하면 그 뒤에 가려진 위젯에 갱신을 요청해도 뒤쪽 위젯의 그리기 콜백은 실행되지 않습니다. 위쪽 절반만 불투명하게 표시하면 아래쪽에 드러난 3,000픽셀을 다시 그립니다. 화면 갱신 범위가 예상과 다르면 실제로 칠한 영역과 불투명 영역이 일치하는지 확인하면 됩니다.

다음 글에서는 렌더러가 순회하는 위젯 트리의 구조를 STL 컨테이너와 비교해 살펴봅니다. 끝까지 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/extk/exrender.cpp`, `exwidget.cpp`, `exregion.cpp`)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [appdemo의 화면 출력](appdemo-03.md#8-화면-출력-lcdout) · [appdemo2의 부분 갱신](appdemo2-06.md)
- 라이선스: MPL-2.0
