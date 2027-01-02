# ExRender의 전용 캔버스와 픽셀 재사용

[English](en/02_ExRender_OwnGC_Analysis.md)

[개발 노트 목록](README.md) · [그림으로 보는 갱신 영역](04_ExRender_Visual_Analysis.md) · [표시와 가림 처리](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) · [ExRender API](../refdoc/ko/api/ExRender.md)

버튼이 여러 개 있는 패널을 한 번 그린 뒤 옆으로 옮겨보면 됩니다. 패널 내용이 바뀌지 않았다면
저장한 이미지를 새 위치에 합성할 수 있습니다. 패널이 떠난 자리의 배경은 복원해야 합니다.
`Ex_HasOwnGC`를 적용할 때는 **패널 내부를 그린 횟수와 부모에 합성한 횟수**를 따로 세면 됩니다.

![ExWindow에 직접 그리는 경로와 패널 전용 캔버스에 그린 뒤 합성하는 경로의 최종 화면이 같습니다.](img/04-01-render-canvas-path.svg)

[그림 원본 보기](img/04-01-render-canvas-path.svg)

---
## 1. 실제 패널에서 확인하기

[appdemo의 WndMain](../../appdemo/src/view/wndmain.cpp)에서 `panes[0]`의 초기화와 `onLayout()`을 함께 찾아보면 됩니다.
세 패널에 같은 `onDrawPane()`을 등록하고 첫 패널에만 `Ex_HasOwnGC`를 설정합니다.
`appdemo`는 EXGL과 Cairo 모두 초기화할 때 하단 패널의 초기 크기와 화면 크기를 기준으로 버퍼를 미리 확보합니다. 배치할 때 EXGL은 `resize()`로 예약 범위 안에서 크기를 조절합니다. Cairo는 `ensureSize()`로 버퍼를 재사용하고 예약 범위를 넘을 때만 새로 할당합니다.
아래 [독립 예제](#3-독립-예제)에서는 처음부터 크기가 정해져 있어 `init(&pane)`으로 시작합니다.

1. 부모에 붙인 패널의 크기를 정하고 전용 `ExCanvas`를 초기화해주세요. `init(&pane)`은 호출 시점의 `area` 크기를 사용합니다.
2. 패널의 `drawFunc`에 **배경 그리기와 부모 합성** 두 경로를 마련해주세요.
   `w->canvas`가 있고 콜백의 대상과 다르면 완성된 표면을 부모에 그립니다.
   전용 캔버스가 없거나 대상이 자기 캔버스라면 패널 자체를 그립니다.
3. `gl.clip(damage)`로 클립을 설정해주세요. [AppGl::clip()](../../appcommon/appgl.cpp)는 대상 캔버스의
   `origin`만큼 반대로 이동합니다. [calcRect()](../../libex2/extk/exwidget.cpp)가 돌려준 윈도우 좌표에
   표면을 놓으면 중첩한 패널에서도 같은 코드를 쓸 수 있습니다. 여기에 다시 부모 위치를 빼면 두 번 이동합니다.

`Ex_HasOwnGC`만 설정해도 버퍼가 생기지는 않습니다. [ExWgtRes 소멸자](../../libex2/extk/exwidget.cpp)는
`canvas`를 삭제합니다. 부모 캔버스를 자식의 `canvas`에도 대입하거나 지역 객체의 주소를 보관하지 말아주세요.
자식의 전용 캔버스에 그림이 완성돼도 소유 위젯에 합성 콜백이 없으면 부모 화면에 나타나지 않습니다.
그림이 빠질 때는 [적용과 진단 가이드](05_ExRender_Advanced_Guide.md)에 나온 순서대로 확인하면 됩니다.

---
## 2. 이동하면 어떤 작업을 건너뛰나요?

[ExWindow::render()](../../libex2/extk/exwindow.cpp)는 윈도우 캔버스와 루트를 [ExRender::render()](../../libex2/extk/exrender.cpp)에 넘깁니다.
[렌더러 선언](../../libex2/extk/exrender.h)의 `render4MT()`는 호환용 진입점이며 같은 `render()`를 호출합니다.
위젯 트리 탐색과 그리기 콜백은 GUI 스레드에서 실행됩니다.

`0c60d2c`에서도 전용 캔버스의 `update`가 비어 있으면 내부 그리기를 건너뛰었습니다.
당시에는 패널 배경과 부모 합성에 같은 `visualRgn`을 사용했습니다.
`8eb306e`에서 [ExCanvas::copyRgn](../../libex2/extk/excanvas.h)을 추가해 **완성된 패널을 부모에 합성할 범위**를
따로 계산하고, 이동 후 이전 픽셀로 새 영역을 채울 수 있는지 [layer()](../../libex2/extk/exrender.cpp)에서 확인합니다.

| 단계 | 코드에서 확인할 조건 | 전용 캔버스에 미치는 영향 |
| --- | --- | --- |
| 이동 요청 | [setPos()](../../libex2/extk/exwidget.cpp)는 부모가 있고 상대 위치와 계산된 원점이 모두 같으면 바로 반환합니다. | 이동할 패널이 표시 중이고 `Ex_Exposed`가 꺼져 있으면 부모 쪽 캔버스에 `Ex_Rebuild`를 요청하고 패널에 `Ex_Exposed`를 설정합니다. 패널 자체에는 이동만으로 `Ex_Rebuild`를 설정하지 않습니다. |
| `ExWindow`의 가림 계산 | `ExWindow`의 `Ex_Rebuild`가 켜져 있으면 `Culling4ST::startCull()`이 실행됩니다. | `visit()`이 이전·새 영역에서 앞쪽 불투명 위젯을 빼 복원할 위치를 구합니다. |
| 전용 캔버스 경계 | 패널에 `Ex_HasOwnGC`가 설정되어 있고 패널의 캔버스가 현재 대상과 다르면 `visit()`이 `layer()`를 호출합니다. | `copyRgn`은 패널의 `extent`에서 외부 위젯이 가린 영역을 뺀 결과입니다. 내부 가림은 별도의 `opaqueAcc`로 계산하므로 외부 덮개 뒤에 있는 자식의 픽셀도 남습니다. |
| 재사용 판정 | 이전 `extent`를 원점의 이동량만큼 옮겨 새 `extent`와 비교합니다. | 옮긴 이전 영역이 새 영역을 포함하고 자체 재계산 요청과 대기 중인 갱신이 없으면 패널 표면을 그대로 씁니다. |
| 그리기와 합성 | `ExWindow`에 갱신할 영역이 있으면 `Drawing4ST::drawRecurs()`가 자식 캔버스의 `update`를 확인합니다. | 갱신이 있으면 그 부분만 `ExglOperator::Clear`로 지우고 다시 그립니다. 부모에서 `copyRgn`과 부모의 `update`가 겹치는 부분만 합성합니다. |

### 2.1. 패널과 덮개 중 어느 쪽이 움직였나요?

[회귀 테스트의 Scene(true)](../../libex2/exux/tests/render.cpp)에서 패널의 `extent`는 300픽셀입니다.
불투명한 자식 36픽셀은 패널 배경의 `visualRgn`에서 빠지고, 외부 덮개 아래의 100픽셀은 `copyRgn`에서 빠집니다.
부모에 합성하는 200픽셀에는 자식이 그린 36픽셀이 포함됩니다.
[클립별 픽셀 계산](04_ExRender_Visual_Analysis.md#2-세-클립의-차이)에서 세 영역을 비교하면 됩니다.

| 첫 화면에서 한 가지씩 변경 | 내부에서 계산할 영역 | 부모에 합성할 영역 |
| --- | --- | --- |
| 패널만 `(8, 5)`로 옮깁니다. | `local.contents()`가 자식의 원점과 가림을 다시 계산합니다. 기존 픽셀을 쓸 수 있어 내부 그리기는 생략합니다. | 덮개에 가려진 `17 × 14`픽셀을 빼고 62픽셀을 합성합니다. |
| 덮개만 `(48, 3)`으로 옮깁니다. | 패널의 `Ex_Rebuild`가 꺼져 있고 표면이 유효하면 내부 탐색을 생략하고 기존 `layerCanvas->opaque`를 씁니다. | `copyRgn`은 300픽셀로 늘어납니다. 그중 부모의 `update`와 겹치는 100픽셀만 새로 합성합니다. |
| 패널 안에서 자식만 옮깁니다. | `local.exposeAcc`를 내부 `update`에 합친 뒤 패널의 `extent`로 자릅니다. | 자식 이동으로 생긴 영역 중 `copyRgn`에 속한 부분만 부모의 복원 영역에 더합니다. |

세 번째 경우를 두 프레임에 걸쳐 확인하면 됩니다. 자식을 패널 기준 `(10, 5)`로 옮겨 한 번 그리고,
다시 `(11, 5)`로 한 칸 옮깁니다. 두 위치 모두 덮개 뒤에 있어 두 번째 프레임의 윈도우 `painted`는 비어 있습니다.
이때 [render()](../../libex2/extk/exrender.cpp)는 그리기에 들어가지 않아 전용 캔버스의 `update`에
`7 × 6`픽셀이 남습니다. 나중에 덮개가 움직여 `ExWindow`를 그릴 때는 내부 갱신부터 처리하고 부모에 합성합니다.

---
## 3. 독립 예제

Linux x86-64 호스트에서 SDK를 활성화하지 않은 셸을 열고 `extk-1.2/`를 작업 디렉터리로 사용해주세요.
명령은 [기본 디버그 출력 경로](../../mkcore/config.mk)를 사용합니다.
아래 빌드 명령이 예제를 임시 디렉터리에 추출합니다. 윈도우 관리자와 화면 장치 없이 메모리에서 실행합니다.
두 경로의 호출 횟수만 비교하도록 외부 덮개와 자식을 생략했습니다. Draw 콜백은 위젯 상태를 읽고 `damage` 영역에만 그립니다. 그리기와 합성 횟수는 위젯과 별개인 `PanelPainter` 객체에 기록합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <appgl.h>
#include <cassert>

struct PanelPainter {
    int paints = 0;
    int copies = 0;

    void draw(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
        if (!target->prepare<AppGl>()) return;
        AppGl& gl = target->gc<AppGl>();
        if (!gl.saveDraw()) return;
        cairo_identity_matrix(gl);
        gl.clip(damage);
        if (target == w->canvas) {
            ++paints;
            cairo_set_source_rgb(gl, 0., 1., 0.);
        } else {
            ++copies;
            const ExRect r = w->calcRect();
            cairo_set_source_surface(gl, AppGl::surface(w->canvas->fbo).get(), r.x, r.y);
        }
        cairo_paint(gl);
        gl.restoreDraw();
    }
};

void background(void*, ExCanvas* target, const ExWgtRes*, const ExRegion* damage) {
    if (!target->prepare<AppGl>()) return;
    AppGl& gl = target->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    cairo_set_source_rgb(gl, 0., 0., 0.);
    cairo_paint(gl);
    gl.restoreDraw();
}

int main() {
    ExWindow window;
    window.init("move", 64, 40);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 1;
    window.drawFunc = ExDrawFunc(background, static_cast<void*>(nullptr));

    PanelPainter painter;
    ExWidget pane;
    const ExRect box(1, 1, 20, 15);
    pane.init(&window, "pane", &box);
    pane.canvas = new ExCanvas;
    if (!pane.canvas->init(&pane)) return 1;
    pane.setFlags(Ex_HasOwnGC);
    pane.setOpaque(true);
    pane.drawFunc = ExDrawFunc(&painter, &PanelPainter::draw);

    ExRegion painted;
    window.render(painted);
    assert(painter.paints == 1 && painter.copies == 1);
    pane.setPos(ExPoint(8, 5));
    window.render(painted);
    assert(painter.paints == 1 && painter.copies == 2);
    assert(painted.contain(1, 1) && painted.contain(27, 19));
    window.render(painted);
    assert(painted.empty() && painter.paints == 1 && painter.copies == 2);
    window.destroy();
}
```

```sh
(
    set -eu
    make -j4 -C libex2/target-ar CONF_X11=n RELEASE_BUILD=n
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/02_ExRender_OwnGC_Analysis.md > "$work/own-gc.cpp"
    g++ -std=c++17 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp "$work/own-gc.cpp" out/dbg/libex2_fb0_x64.a \
        $(pkg-config --cflags --libs cairo libpng freetype2 libjpeg fontconfig pixman-1) \
        -lz -lpthread -lm -o "$work/own-gc"
    "$work/own-gc"
    rm "$work/own-gc.cpp" "$work/own-gc"
    rmdir "$work"
)
```

검사를 통과하면 출력 없이 종료합니다. `assert`를 사용하므로 `-DNDEBUG`는 지정하지 말아주세요.

| 렌더링 직후 | 누적 `paints` | 누적 `copies` | 관찰할 결과 |
| --- | ---: | ---: | --- |
| 첫 프레임 | 1 | 1 | 녹색 패널을 만들고 `ExWindow`에 합성합니다. |
| `(1, 1)`에서 `(8, 5)`로 이동 | 1 | 2 | 이전 왼쪽 위와 새 오른쪽 아래가 모두 `painted`에 포함됩니다. |
| 변경 없이 한 번 더 호출 | 1 | 2 | `painted`가 비어 있습니다. |

이 예제에는 덮개가 없습니다. 이동 전후의 패널이 `13 × 11`픽셀만큼 겹치므로 `ExWindow`의 `painted`는
`300 + 300 − 143 = 457`픽셀입니다. 이 중 157픽셀은 이전 위치의 배경을 복원하고 300픽셀은
패널을 합성합니다. 전용 캔버스에서 다시 그린 픽셀은 0개입니다.
`render(painted)`는 그리기 직전의 윈도우 `update`를 복사하므로 이 세 값을 구분하면 됩니다.

이동 직후 두 번째 `render()` 앞에서 `pane.damage()`를 호출해보면 됩니다.
색이 바뀌었다고 알리는 상황이므로 내부 그리기 횟수도 2가 됩니다. 이때는 뒤의 두 `painter.paints == 1` 검사를
`painter.paints == 2`로 바꿔주세요. [damage()](../../libex2/extk/exwidget.cpp)는 표시 중인 패널에
`Ex_Exposed`가 설정되어 있어 `setRebuildFlag()`를 호출한 뒤 1을 반환합니다.
반대로 먼저 `damage()`를 호출하고 패널을 옮기면 이전 윈도우 좌표의 `update`가 남아 있어 다시 그립니다.

---
## 4. 재사용이 깨지는 조건

| 변경 | 예상 동작과 검사 위치 |
| --- | --- |
| `ExWindow` 밖으로 나갔다가 다시 들어옵니다. | [exercise()](../../libex2/exux/tests/render.cpp)의 `(-6, 0)`에서는 왼쪽 6열이 잘립니다. `(3, 2)`로 옮기면 이전 영역으로는 14열만 채울 수 있어 새 `extent` 전체를 다시 그립니다. |
| 자식의 내용 변경과 패널 이동이 같은 프레임에 일어납니다. | `exercise()`의 `child.change()` 뒤 `setPos()`를 확인해주세요. 이전 좌표의 `update`가 남아 있으면 `layer()`가 새 `extent` 전체로 교체합니다. |
| 숨긴 조상 아래에서 내용을 바꾸고 곧바로 다시 표시합니다. | 조상의 변경을 물려받으면 `visit()`이 이전 영역으로 빈 `ExBox(0)`을 넘깁니다. 처리 순서는 [같은 프레임의 숨김과 표시](07_ExRender_ShowHide_OpaqueCaching_Analysis.md#4-한-프레임-안의-변경)에서 확인하면 됩니다. |
| 전용 캔버스의 버퍼를 새로 할당하지 못합니다. | [ensureSize()](../../libex2/extk/excanvas.cpp)는 `resize()`로 처리할 수 없으면 직접 소유한 버퍼를 해제하고 새로 할당합니다. 할당이 실패하면 렌더러가 프레임을 폐기합니다. 외부 버퍼는 확장하지 않습니다. |
| 반투명 패널을 반복 갱신합니다. | 기존 색 위에 계속 섞이지 않도록 내부 갱신 영역을 먼저 지웁니다. [testTranslucent()](../../libex2/exux/tests/render.cpp)는 같은 경계 픽셀의 색을 세 프레임에 걸쳐 확인합니다. |

[testResizeRetry()](../../libex2/exux/tests/render.cpp)에서는 너비를 22픽셀로 늘릴 때 할당을 실패시킨 뒤
`render()`의 실패 반환값과 빈 `painted`를 확인합니다. 할당 실패가 반복되어도 `Ex_Rebuild`를 유지합니다.
공간이 확보되면 별도의 `damage()` 호출 없이 다음 가림 계산에서 `layer()`가 버퍼를 다시 만듭니다.
중첩된 자식의 전용 캔버스에서도 같은 경로를 검사합니다.

---
## 5. 도입 여부를 결정하는 기준

- **위치만 바뀌는 복잡한 패널**은 후보입니다. 같은 입력으로 직접 그리기와 전용 캔버스 방식을 각각 실행하고,
  내부 그리기 횟수, 합성 면적, `window.render(painted)` 소요 시간과 픽셀 버퍼 크기를 함께 기록해주세요.
  [성능 측정 예제](03_ExRender_Performance_Guide.md#51-현재-구현의-측정-결과)에서 위치만 바꾼 경우와 색상도 함께 바꾼 경우를 비교해주세요.
- **내용과 크기가 매번 바뀌는 패널**에서는 내부를 지우고 다시 그리는 비용에 부모 합성 비용도 듭니다.
  [메모리 계산과 비교 조건](04_ExRender_Visual_Analysis.md#5-버퍼-크기와-측정-범위)을 먼저 확인해주세요.
- **별도 스레드에서 완성한 영상**은 [ExSurface](../refdoc/ko/api/ExSurface.md)를 검토해주세요.
  [구현](../../libex2/exux/exsurface.cpp)은 작업자가 쓰는 `back`, 최신 완성본 또는 여분인 `middle`,
  GUI가 읽는 `front`를 교환합니다. 작업자는 `producer()`로 미리 받은 핸들의 `publish()`로 이미지를 채우고,
  GUI는 `present()`로 최신 프레임을 채택합니다. [appdemo2의 RobotWorker](../../appdemo2/src/view/wgtpages.cpp)와
  [동시성 테스트](../../libex2/exux/tests/surface.cpp)에서 실제 사용법과 작업 중 위젯이 파괴되는 경우를 확인하면 됩니다.

전용 캔버스 두 장을 번갈아 쓰며 위젯 자체를 작업 스레드에서 그리는 방식은 별도 설계가 필요합니다.
먼저 작업 스레드에 넘길 그리기 데이터는 변경할 수 없도록 하고 버퍼 소유자를 정해주세요. 작업 중 위젯의 크기가 바뀌거나 위젯이 파괴될 때
어떤 조건에서 완성된 프레임을 폐기할지도 정해야 합니다. 현재 [코어](../refdoc/ko/api/ClassHierarchy.md#libex2)와
[툴킷](../refdoc/ko/api/ClassHierarchy.md#libexux)은 각각 위젯 렌더링과 완성 프레임 전달을 담당합니다.
