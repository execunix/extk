# ExRender API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExRender.md)

`ExWindow`에서 가려진 영역과 바뀐 영역을 계산하고 다시 그릴 부분을 캔버스에 그립니다.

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

배치나 형제 순서가 바뀌어 `Ex_Rebuild`가 설정되면 앞쪽 위젯부터 가림 영역을 다시 계산합니다. 그릴 때는 뒤쪽부터 각 위젯의 가시 영역과 갱신 영역이 겹치는 부분을 그립니다. 윈도우 경계를 벗어난 부분은 잘라내고 갱신 목록을 비우기 전에 `painted`에 최종 영역을 복사합니다. 영역이 비어 있으면 그리기를 생략합니다.

렌더러는 위젯 트리를 순회하면서 현재 프레임의 갱신 영역을 사용하고 그리기가 끝나면 비웁니다. [Draw 콜백](ExCallback.md#exdrawfunc)에서는 위젯을 조작하거나 `damage()`로 다음 프레임을 요청하면 안 됩니다.

`canvas->update`에 연결한 [고정 저장소](ExRegion.md#exregion)가 넘치면 렌더러가 전체 영역을 다시 그립니다.
출력용 `painted`에 연결한 고정 저장소가 넘치면 전체 영역을 반환합니다.
공용 풀이나 정확한 클리핑에 필요한 저장소가 부족하거나 전용 캔버스의 크기를 바꾸지 못하면 `painted`를 비우고 다음 호출에서 가림 영역과 전용 캔버스를 다시 만듭니다. [`canvas->frameFailed()`](ExCanvas.md#framefailed)가 `true`이면 화면 전송과 저장을 건너뜁니다.
이 저장소는 연결한 `ExRegion` 하나에만 적용됩니다. 다른 영역의 저장소와 앱의 [Cairo 컨텍스트](AppCr.md#appcr)는 별도로 관리합니다.

전용 캔버스(`Ex_HasOwnGC`)가 있으면 위젯의 배경과 자식을 먼저 그립니다. 부모에 복사할 때는 불투명한 자식이 그린 픽셀도 포함합니다. 이동 후 새로 드러나는 부분이 없고 내용이 그대로라면 기존 이미지를 재사용합니다. 호환용 `render4MT()`도 GUI 스레드에서 같은 경로를 사용합니다. 별도 스레드에서 생성한 영상은 [ExSurface](ExSurface.md)로 전달해주세요.

**Returns**

반환값이 없습니다.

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

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [render.cpp](../../../../libex2/exux/tests/render.cpp) · [페이지 처음](#exrender-api) · [API 색인](README.md)
