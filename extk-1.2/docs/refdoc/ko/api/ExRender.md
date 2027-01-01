# ExRender 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExRender.md)

위젯 트리에서 가려진 부분을 제외하고 변경된 영역을 캔버스에 그립니다. 화면에 복사하기 전에 [`frameFailed()`](ExCanvas.md#framefailed)로 렌더링 결과를 확인합니다.

[libex2/extk/exrender.h](../../../../libex2/extk/exrender.h) · [libex2/extk/exrender.cpp](../../../../libex2/extk/exrender.cpp)

[`render`](#render)

## render

위젯 트리의 갱신 영역을 확정하고 캔버스에 그립니다.

**Synopsis**

```cpp
#include <extk2.h>

static void render(ExCanvas* canvas, ExWidget* widget);

static void render(ExCanvas* canvas, ExWidget* widget, ExRegion* painted);
```

**Arguments**

- `canvas` — 그릴 대상인 유효한 캔버스입니다.
- `widget` — 그리기를 시작할 유효한 루트 위젯입니다.
- `painted` — 최종 갱신 영역을 받을 별도의 객체입니다. `canvas->update`와 다른 객체를 사용해주세요. `nullptr`이면 결과 복사를 생략합니다.

**Library**

`libex2`

**Description**

배치나 표시 순서가 바뀌어 루트에 `Ex_Rebuild`가 설정되면 앞쪽 위젯부터 가림 영역을 다시 계산합니다. 위젯이 이동하면 이전 위치에서 드러난 부분과 새 위치를 모두 갱신합니다. 루트 경계를 벗어난 부분은 잘라냅니다.

루트 위젯에 연결된 캔버스는 그리기 전에 [준비 상태와 표시 범위](ExCanvas.md#isready-covers)를 검사합니다. 루트의 표시 영역보다 큰 버퍼를 재사용할 수 있습니다. 버퍼가 없거나 작으면 프레임을 폐기하고 `painted`를 비웁니다.

그리기는 뒤쪽 위젯부터 시작합니다. 가시 영역과 갱신 영역이 겹치는 부분만 [Draw 콜백](ExCallback.md#exdrawfunc)에 전달합니다. 콜백에서는 위젯 상태를 읽고 전달받은 영역에만 그립니다. 위젯 조작과 `damage()` 호출은 입력 처리기나 타이머에서 합니다.

`Ex_HasOwnGC`가 설정된 위젯은 전용 캔버스에서 변경된 픽셀을 먼저 지우고 배경과 자식을 그립니다. 이 과정을 거쳐야 반투명 픽셀이 이전 프레임 위에 중복 합성되지 않습니다. 부모 캔버스에 복사할 때는 불투명한 자식의 픽셀도 포함합니다. 위치만 바뀌고 새로 드러난 부분이나 대기 중인 변경이 없으면 기존 픽셀을 재사용할 수 있습니다.

[고정 저장소](ExRegion.md#exregion)의 용량이 부족할 때는 영역의 용도에 따라 처리 방식이 다릅니다.

| 용량이 부족한 곳 | 렌더러의 처리 |
| --- | --- |
| `canvas->update`에 연결한 저장소 | 루트 영역 전체를 다시 그립니다. |
| 출력 인자 `painted`에 연결한 저장소 | 실제 그리기 범위는 유지하고, 화면에 복사할 범위만 루트 전체로 넓힙니다. |
| 전용 캔버스의 `copyRgn` 등 정확한 클립 | 가린 위젯을 덮어쓰지 않도록 프레임을 폐기합니다. |
| 이번 렌더링에 필요한 공용 풀 블록 | 프레임을 폐기합니다. 다른 스레드나 이전 호출의 일시적인 부족까지 실패로 처리하지는 않습니다. |

전용 캔버스의 크기를 맞추지 못해도 프레임을 폐기합니다. 폐기할 때 `painted`와 캐시된 영역을 비우고 하위 트리에 `Ex_Rebuild`와 `Ex_Exposed`를 설정합니다. 다음 호출은 별도의 `damage()` 없이 가림 영역과 전용 캔버스의 내용을 다시 계산합니다. 이미 변경한 픽셀은 되돌리지 않습니다.

호환용 `render4MT()`도 GUI 스레드에서 같은 경로를 사용합니다. 다른 스레드에서 생성한 영상은 [ExSurface](ExSurface.md)로 전달합니다. Cairo 구성에서는 콜백 안에서 `canvas->prepare<AppGl>()`이 성공하면 `canvas->gc<AppGl>()`로 [Cairo 컨텍스트](AppGl.md#appgl)를 빌립니다.

**Returns**

반환값이 없습니다. [`canvas->frameFailed()`](ExCanvas.md#framefailed)가 `true`이면 전송과 저장을 건너뜁니다. 성공한 경우에만 `painted`에서 최종 갱신 영역을 읽습니다. 성공했어도 변경이 없으면 `painted`가 비어 있습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExWindow::render`](ExWindow.md#render) · [`ExWindow::flush`](ExWindow.md#flush) · [`ExWidget::damage`](ExWidget.md#damage) · [예제](#examples)

## Examples

![8 × 6 위젯이 이동하면 이전 위치와 새 위치를 모두 갱신합니다. 다음 프레임에는 변경이 없습니다.](img/ExRender.svg)

메모리 캔버스에 첫 프레임을 렌더링한 뒤 8 × 6 크기의 위젯을 이동합니다. 두 번째 프레임에서 갱신할 사각형을 출력하고 변경 없이 한 번 더 렌더링합니다.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    ExWindow window;
    window.init("preview", 800, 480);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(800, 480)) return 1;

    ExWidget marker;
    const ExRect start(10, 20, 8, 6);
    marker.init(&window, "marker", &start);
    ExRegion painted;
    ExRender::render(window.canvas, &window, &painted);
    if (window.canvas->frameFailed()) return 1;

    marker.setPos(ExPoint(300, 400));
    ExRender::render(window.canvas, &window, &painted);
    if (window.canvas->frameFailed()) return 1;
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& box = painted.boxes[i];
        std::printf("[%d, %d) x [%d, %d)\n", box.l, box.r, box.t, box.b);
    }

    ExRender::render(window.canvas, &window, &painted);
    if (window.canvas->frameFailed()) return 1;
    std::printf("next=%d\n", painted.n_boxes);
    window.destroy();
}
```

이전 위치 `[10, 18) x [20, 26)`와 새 위치 `[300, 308) x [400, 406)`가 모두 출력됩니다. 각 범위의 오른쪽 끝값은 포함하지 않습니다. 다음 프레임은 변경이 없어 `next=0`입니다.

그리기가 끝나면 렌더러가 `canvas->update`를 비웁니다. 화면에 복사할 영역은 별도 객체인 `painted`에서 읽어주세요.

아래 예제는 전용 캔버스의 가운데 두 열을 불투명 위젯으로 가립니다. 좌우 두 영역을 정확하게 복사해야 하는데 `copyRgn`은 상자 한 개만 저장할 수 있습니다.

```cpp
#include <extk2.h>

void draw(void*, ExCanvas* target, const ExWgtRes* w, const ExRegion* clip) {
    ExglCtx& gl = target->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(clip);
    if (w->canvas && w->canvas != target) {
        gl.set_source_surface(&w->canvas->fbo, 0, 0);
    } else {
        gl.set_source_rgb(0, 1, 0);
    }
    gl.paint();
    gl.restoreDraw();
}

int main() {
    ExRegion::Storage<1> storage;
    ExWindow window;
    ExWidget layer, strip;
    ExRegion painted;
    const ExRect full(0, 0, 8, 4), middle(3, 0, 2, 4);
    if (window.init("retry", 8, 4)) return 1;
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 2;
    if (layer.init(&window, "layer", &full) ||
        strip.init(&window, "strip", &middle)) return 3;
    layer.canvas = new ExCanvas;
    if (!layer.canvas->init(&layer) ||
        !layer.canvas->copyRgn.bindStorage(storage)) return 4;
    layer.setFlags(Ex_HasOwnGC);
    layer.drawFunc = ExDrawFunc(draw, static_cast<void*>(nullptr));
    strip.drawFunc = ExDrawFunc(draw, static_cast<void*>(nullptr));
    strip.setOpaque(true);
    const bool discarded = window.render(painted) != 0 &&
        window.canvas->frameFailed() && painted.empty();

    strip.setVisible(false);
    const bool recovered = window.render(painted) == 0 &&
        !window.canvas->frameFailed() && painted.equal(ExRegion(ExBox(full)));
    window.destroy();
    return discarded && recovered ? 0 : 5;
}
```

첫 호출에서 프레임을 폐기하면 `painted`가 비고 `frameFailed()`가 `true`가 됩니다. 가리는 위젯을 숨긴 뒤에는 상자 하나로 전체를 복사할 수 있습니다. 두 번째 호출에서 8 × 4 영역 전체를 복구하면 종료 코드는 `0`입니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [render.cpp](../../../../libex2/exux/tests/render.cpp) · [페이지 처음](#exrender-구조체) · [API 색인](README.md)
