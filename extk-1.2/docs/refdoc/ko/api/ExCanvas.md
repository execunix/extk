# ExCanvas API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCanvas.md)

윈도우나 메모리에서 그림을 그릴 버퍼와 Cairo 컨텍스트를 관리합니다.

[libex2/excanvas.h](../../../../libex2/excanvas.h) · [libex2/excanvas.cpp](../../../../libex2/excanvas.cpp) · [libex2/exwidget.cpp](../../../../libex2/exwidget.cpp)

[`init`](#init) · [`resize`](#resize)

## init

**Synopsis**

```cpp
#include <ex.h>

bool init(ExWidget* widget);
bool init(int32 w, int32 h);
```

**Arguments**

- `widget` — `area.u.sz`를 읽을 위젯입니다. `nullptr`은 `ExApp::smSize`를 선택합니다.
- `w`, `h` — 양수인 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libex2` · Cairo

**Description**

기존 버퍼를 해제하고 32비트 ARGB 이미지 `gc`, 표면 `gc.crs`, 그리기 컨텍스트 `cr`을 만듭니다. 전체 상자를 `update`에 추가합니다. 픽셀의 초기값은 정해져 있지 않으므로 배경을 모두 칠해주세요. Linux에서는 화면 크기가 0일 수 있어 명시적인 크기나 배치한 위젯을 넘기는 편이 좋습니다.

위젯 소멸자는 `canvas`를 `delete`합니다. `ExWindow`에 연결할 때는 동적으로 할당하고 초기화에 성공한 뒤 소유권을 넘겨주세요.

**Returns**

버퍼와 컨텍스트를 준비하면 `true`, 할당이나 Cairo 설정에 실패하면 `false`입니다. 빈 크기에도 성공할 수 있으므로 호출 전에 크기를 검사해주세요.

**Classification**

Linux와 Windows에서 쓰는 윈도우 캔버스. GUI 스레드에서 다루고, 다른 스레드에서 접근할 때는 `exWatchDisp` 잠금으로 직렬화해주세요.

**See also**

[`resize`](#resize) · [`ExImage::init`](ExImage.md#init) · [`ExCairo::ExCairo`](ExCairo.md#excairo) · [예제](#examples)

## resize

**Synopsis**

```cpp
#include <ex.h>

bool resize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — 양수인 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libex2` · Cairo

**Description**

기존 컨텍스트와 픽셀을 먼저 해제하고 새로 만듭니다. 이전 포인터를 다시 쓰지 말아주세요. 새 전체 상자는 기존 `update`와 합쳐지므로 축소한 뒤에는 이전 경계가 남을 수 있습니다. `ExWindow`의 배치를 별도로 갱신하고 배경을 다시 칠해주세요.

**Returns**

성공하면 `true`입니다. 실패하면 `false`이며 이전 버퍼도 사라집니다.

**Classification**

Linux와 Windows에서 쓰는 윈도우 캔버스. GUI 스레드에서 다루고, 다른 스레드에서 접근할 때는 `exWatchDisp` 잠금으로 직렬화해주세요.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [예제](#examples)

## Examples

메모리 캔버스를 32 × 16에서 64 × 32로 키운 다음 배경 전체를 칠합니다.

```cpp
#include <ex.h>
#include <cstdio>

int main() {
    ExCanvas canvas;
    if (!canvas.init(32, 16) || !canvas.resize(64, 32)) return 1;
    cr_set_source_rgb(canvas.cr, 0.1, 0.2, 0.3);
    cr_paint(canvas.cr);
    if (cr_status(canvas.cr) != CR_STATUS_SUCCESS) return 2;
    std::printf("%d x %d\n", canvas.gc.width, canvas.gc.height);
    return canvas.update.contain(ExBox(0, 0, 64, 32)) == Ex_OverlapIn ? 0 : 3;
}
```

`64 x 32`를 출력하고 갱신 영역이 새 버퍼 전체를 포함하면 0을 반환합니다.

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExCanvas`로 설정해주세요.

`ExWindow`에 캔버스가 없을 때 한 번 연결해주세요. 크기를 바꾼 뒤에는 `layout()`으로 하위 위젯을 다시 배치합니다.

```cpp
#include <ex.h>
#include <memory>

bool attachCanvas(ExWindow& window) {
    if (window.canvas || window.area.empty()) return false;
    auto canvas = std::make_unique<ExCanvas>();
    if (!canvas->init(&window)) return false;
    window.canvas = canvas.release();
    return true;
}

bool resizeWindow(ExWindow& window, int32 w, int32 h) {
    if (!window.canvas || w <= 0 || h <= 0) return false;
    if (!window.canvas->resize(w, h)) return false;
    ExRect area(0, 0, w, h);
    window.layout(area);
    return true;
}
```

[페이지 처음](#excanvas-api) · [API 색인](README.md)
