# ExCanvas API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCanvas.md)

윈도우나 메모리 이미지에 그릴 때 사용하는 버퍼와 그리기 컨텍스트를 관리합니다. 컨텍스트는 Cairo 또는 EXGL을 사용합니다.

[libex2/excanvas.h](../../../../libex2/excanvas.h) · [libex2/excanvas.cpp](../../../../libex2/excanvas.cpp) · [libex2/exwidget.cpp](../../../../libex2/exwidget.cpp)

[`init`](#init) · [`resize`](#resize)

## init

**Synopsis**

```cpp
#include <ex2.h>

bool init(ExWidget* widget);
bool init(int32 w, int32 h);
```

**Arguments**

- `widget` — `area.u.sz`를 읽을 위젯입니다. `nullptr`은 `ExApp::smSize`를 선택합니다.
- `w`, `h` — 양수인 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libex2` · Cairo / EXGL

**Description**

기존 버퍼를 해제하고 32비트 ARGB 이미지 `gc`, 표면 `gc.crs`, 그리기 컨텍스트 `cr`을 만듭니다. 전체 상자를 `update`에 추가합니다. 픽셀의 초깃값은 정해져 있지 않으므로 배경 전체를 칠해주세요. Linux에서는 화면 크기가 0일 수 있으므로 크기를 직접 지정하거나 배치가 끝난 위젯을 넘겨주세요.

위젯 소멸자는 `canvas`를 `delete`합니다. `ExWindow`에 연결할 때는 동적으로 할당하고 초기화에 성공한 뒤 소유권을 넘겨주세요.

**Returns**

버퍼와 컨텍스트를 준비하면 `true`를 반환합니다. 너비나 높이가 0 이하이거나 버퍼 또는 컨텍스트를 준비하지 못하면 `false`를 반환합니다.

**Classification**

Linux와 Windows에서 쓰는 윈도우 캔버스. GUI 스레드에서 다루고, 다른 스레드에서 접근할 때는 `exWatchDisp` 잠금으로 직렬화해주세요.

**See also**

[`resize`](#resize) · [`ExImage::init`](ExImage.md#init) · [`ExCairo::ExCairo`](ExCairo.md#excairo) · [예제](#examples)

## resize

**Synopsis**

```cpp
#include <ex2.h>

bool resize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — 양수인 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libex2` · Cairo / EXGL

**Description**

Cairo는 기존 컨텍스트와 픽셀 버퍼를 해제한 뒤 새로 만듭니다. 이전 포인터는 더 이상 유효하지 않습니다. 새 전체 상자를 기존 `update`와 합치므로 축소한 뒤에는 이전 경계가 남을 수 있습니다.

EXGL은 `init()`에서 확보한 버퍼와 행 간격을 유지합니다. 크기를 바꾸면 `origin`을 기준으로 새 영역 전체를 `update`에 지정합니다. 두 구성 모두 `ExWindow`의 배치를 별도로 갱신하고 배경을 다시 칠해주세요.

**Returns**

성공하면 `true`, 실패하면 `false`를 반환합니다. 실패하면 Cairo에서는 이전 버퍼가 사라집니다. EXGL에서는 초기화되지 않았거나 크기가 유효하지 않거나 예약한 범위를 넘으면 변경을 거부하고 기존 상태를 유지합니다.

**Classification**

Linux와 Windows에서 쓰는 윈도우 캔버스. GUI 스레드에서 다루고, 다른 스레드에서 접근할 때는 `exWatchDisp` 잠금으로 직렬화해주세요.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [예제](#examples)

## Examples

Cairo 구성에서 메모리 캔버스를 32 × 16에서 64 × 32로 키운 다음 배경 전체를 칠합니다. EXGL에서 같은 크기 변화를 시험하려면 먼저 `init(64, 32)`로 버퍼를 확보하고 `resize(32, 16)`으로 줄인 뒤 다시 키워주세요.

```cpp
#include <ex2.h>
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
#include <ex2.h>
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
