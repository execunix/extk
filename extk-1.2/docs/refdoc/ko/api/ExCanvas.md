# ExCanvas 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCanvas.md)

윈도우나 메모리 이미지에 그릴 때 쓰는 버퍼와 EXGL 그리기 컨텍스트를 관리합니다.

[libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h) · [libex2/extk/excanvas.cpp](../../../../libex2/extk/excanvas.cpp) · [libex2/extk/exwidget.cpp](../../../../libex2/extk/exwidget.cpp)

[`dc`](#dc) · [`init`](#init) · [`createMemGC`](#creatememgc) · [`resize`](#resize) · [`frameFailed`](#framefailed)

## dc

**Synopsis**

```cpp
#include <extk2.h>

struct ExAppGl;
ExAppGl* dc = nullptr; // ExCanvas public member
```

**Library**

`libex2`

**Description**

앱은 `ExAppGl`을 정의하고 객체의 수명을 관리합니다.
`libex2`는 이 타입을 전방 선언하고 포인터만 보관합니다.
앱의 `drawFunc`에서 `dc`를 확인해 그리기 방법을 선택합니다.
포인터를 설정해도 기본 위젯은 계속 EXGL로 그립니다.

`init()`, `resize()`, `ensureSize()`, `deleteMemGC()`는 연결을 유지합니다.
앱 백엔드는 그릴 때마다 현재 `gc`의 픽셀 주소와 행 간격을 사용합니다.
Cairo를 사용할 때는 콜백 안에서 [`AppGl`](AppGl.md#appgl)을 만들고 크기를 바꾸기 전에 사용을 마칩니다.
캔버스마다 따로 연결하며, 백엔드를 먼저 해제할 때는 연결된 각 캔버스의 `dc`에 `nullptr`를 대입합니다.

**Value**

앱이 연결한 객체의 주소입니다. 초깃값은 `nullptr`입니다.

**Classification**

Linux와 Windows에서 GUI 스레드가 사용하는 공개 멤버입니다.

**See also**

[`init`](#init) · [`AppGl`](AppGl.md#appgl) · [예제](#examples)

## init

**Synopsis**

```cpp
#include <extk2.h>

bool init(ExWidget* widget);
bool init(int32 w, int32 h);
bool init(int32 w, int32 h, ExImage::Buffer buffer);
```

**Arguments**

- `widget` — `area.u.sz`를 읽을 위젯입니다. `nullptr`은 `ExApp::smSize`를 선택합니다.
- `w`, `h` — 양수인 너비와 높이입니다. 단위는 픽셀입니다.
- `buffer` — 행 간격이 고정된 [호출자의 픽셀 버퍼](ExImage.md#init)입니다.
  이 인자를 지정하면 `w`와 `h`가 최대 그리기 크기입니다.

**Library**

`libex2` · EXGL

**Description**

`buffer`를 생략하면 기존 버퍼를 해제하고 32비트 ARGB 이미지 `gc`와 표면 `gc.crs`,
그리기 컨텍스트 `cr`을 준비합니다.
전체 상자를 `update`에 추가합니다.
내부 버퍼의 모든 픽셀을 0(투명한 검은색)으로 초기화합니다.
Linux에서는 화면 크기가 0일 수 있으므로 크기를 직접 지정하거나 배치가 끝난 위젯을 넘겨주세요.

`buffer`를 지정할 때는 빈 캔버스를 사용합니다.
행 끝 여백을 포함해 기존 픽셀을 유지하고 `update`를 전체 이미지 영역으로 설정합니다.
`deleteMemGC()`를 호출하거나 캔버스를 소멸시킬 때까지 버퍼의 수명과 주소를 유지해주세요.
메인 루프를 시작하기 전에 최대 크기로 초기화합니다.
EXGL은 캔버스 안에 컨텍스트를 두고 고정된 작업 공간을 사용합니다.
`cr`은 캔버스의 [`ExglCtx`](../../../../libex2/exgl/exglctx.h)를 가리킵니다. `exgl_t`는 `ExglCtx`의 별칭입니다. 앱에서는 `AppGl`로 Cairo 컨텍스트를 관리합니다.

위젯 소멸자는 `canvas`를 `delete`합니다.
윈도우에 연결할 때는 동적으로 할당하고 초기화에 성공한 뒤 소유권을 넘겨주세요.
빌려준 버퍼는 윈도우에서 캔버스를 정리할 때까지 유지합니다.

**Returns**

준비에 성공하면 `true`를 반환합니다.
너비나 높이가 0 이하이거나 제공한 버퍼가 유효하지 않거나 이미 사용 중인 캔버스에
버퍼를 연결하려고 하면 `false`를 반환합니다.
컨텍스트를 만들지 못해도 `false`를 반환합니다.

**Classification**

Linux와 Windows에서 쓰는 윈도우 캔버스. GUI 스레드에서 다루고, 다른 스레드에서 접근할 때는 `exWatchDisp` 잠금으로 직렬화해주세요.

**See also**

[`resize`](#resize) · [`ExImage::init`](ExImage.md#init) · [`AppGl::AppGl`](AppGl.md#appgl) · [예제](#examples)

## createMemGC

**Synopsis**

```cpp
#include <extk2.h>

virtual bool createMemGC(int32 width, int32 height);
virtual void deleteMemGC();
```

**Arguments**

- `width`, `height` — 양수인 픽셀 너비와 높이입니다.

**Library**

`libex2`

**Description**

기본 `createMemGC()`는 기존 컨텍스트와 이미지를 해제한 **뒤에** 크기를 검사하고 새 ARGB32 버퍼를 준비합니다. [`init(w, h)`](#init)과 `init(widget)`이 이 함수를 호출합니다. 기존 버퍼 안에서만 크기를 바꾸려면 [`resize()`](#resize)를 사용합니다.

`deleteMemGC()`는 `cr`과 `gc`의 픽셀 연결을 끊고 예약 너비와 높이를 0으로 만듭니다. 직접 소유한 픽셀은 해제하며, 호출자에게서 빌린 배열과 앱이 연결한 [`dc`](#dc)는 해제하지 않습니다. 호출 전에 기존 픽셀을 참조하는 앱의 그리기 객체를 정리해주세요.

**Returns**

`createMemGC()`는 버퍼와 컨텍스트를 만들면 `true`를 반환합니다. 크기가 유효하지 않거나 할당에 실패하면 `false`를 반환하며 이전 버퍼는 복원하지 않습니다. `deleteMemGC()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[`init`](#init) · [`resize`](#resize) · [`ExImage::clear`](ExImage.md#clear) · [예제](#examples)

## resize

**Synopsis**

```cpp
#include <extk2.h>

bool resize(int32 w, int32 h);
bool ensureSize(int32 w, int32 h);
```

**Arguments**

- `w`, `h` — 양수인 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libex2` · EXGL

**Description**

두 함수 모두 크기를 바꾸기 전에 기존 픽셀을 참조하는 앱의 [`AppGl`](AppGl.md#appgl)과 표면 사용을 마쳐야 합니다. 성공하면 `origin`을 왼쪽 위로 하는 새 영역 전체가 `update`에 들어갑니다.

`resize()`는 예약한 너비와 높이 안에서만 크기를 바꾸고 픽셀과 행 간격을 유지합니다. 행 끝 여백은 예약 너비에 포함되지 않습니다.

`ensureSize()`는 먼저 `resize()`를 시도합니다. 호출자에게서 빌린 배열은 교체하지 않습니다. 내부 버퍼가 없거나 작으면 먼저 요청한 크기와 경계를 검사합니다. 이 검사를 통과하면 기존 내부 버퍼를 해제하고 [`createMemGC()`](#creatememgc)로 새 버퍼를 준비합니다. 이전 이미지는 복사하지 않습니다.

**Returns**

성공하면 `true`입니다. 너비나 높이가 0 이하이거나 `origin`에 크기를 더한 경계가 `INT32_MAX`를 넘으면 두 함수 모두 `false`입니다. `resize()`는 컨텍스트가 없거나 예약 범위를 넘는 요청을 받아도 기존 크기를 유지하고 `false`를 반환합니다. `ensureSize()`가 기존 버퍼를 해제한 뒤 `createMemGC()`의 추가 너비 검사나 메모리 할당에 실패하면 `false`를 반환합니다. 이때 기존 버퍼는 복원되지 않으며 다시 성공할 때까지 `cr`을 사용할 수 없습니다.

**Classification**

Linux와 Windows에서 쓰는 윈도우 캔버스. GUI 스레드에서 다루고, 다른 스레드에서 접근할 때는 `exWatchDisp` 잠금으로 직렬화해주세요.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [예제](#examples)

## frameFailed

**Synopsis**

```cpp
#include <extk2.h>

bool frameFailed() const noexcept;
```

**Library**

`libex2`

**Description**

[`ExRender::render()`](ExRender.md#render)를 직접 호출한 뒤 이 캔버스의 상태를 확인합니다.
실패한 프레임은 일부 픽셀만 바뀌었을 수 있으므로 출력하거나 저장하지 않습니다.
다음 호출에서 전체 영역을 다시 그리는 데 성공하면 실패 표시가 해제됩니다.

**Returns**

최근 렌더링에서 공용 풀 오류, 클리핑 영역의 용량 초과 또는 전용 캔버스 크기 변경 실패로 프레임을 폐기했으면 `true`를 반환합니다. 초기값은 `false`입니다.

**Classification**

Linux와 Windows에서 GUI 스레드가 사용하는 조회 함수입니다.

**See also**

[`ExWindow::render`](ExWindow.md#render) · [`ExRegion::poolFailed`](ExRegion.md#exregion) · [`ExHost::renderPng`](ExHost.md#renderpng)

## Examples

두 구성 모두 메모리 캔버스를 64 × 32로 미리 준비합니다.
32 × 16으로 줄였다가 최대 크기로 키운 다음 배경 전체를 칠합니다.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    uint32 pixels[64 * 32]{};
    ExCanvas canvas;
    if (!canvas.init(64, 32, {pixels, sizeof(pixels)}) ||
        !canvas.resize(32, 16) || !canvas.resize(64, 32)) return 1;
    Exgl gl(&canvas, nullptr);
    exgl_set_source_rgb(gl, 0.1, 0.2, 0.3);
    exgl_paint(gl);
    if (exgl_status(gl) != EXGL_STATUS_SUCCESS) return 2;
    std::printf("%d x %d\n", canvas.gc.width, canvas.gc.height);
    return canvas.update.contain(ExBox(0, 0, 64, 32)) == Ex_OverlapIn ? 0 : 3;
}
```

`64 x 32`를 출력하고 갱신 영역이 새 버퍼 전체를 포함하면 0을 반환합니다.

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExCanvas`로 설정해주세요.

`ExWindow`에 캔버스가 없을 때 한 번 연결해주세요. 크기를 바꾼 뒤에는 `layout()`으로 하위 위젯을 다시 배치합니다.

```cpp
#include <extk2.h>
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

같은 콜백으로 먼저 EXGL을 사용하고, 앱 백엔드를 연결한 뒤에는 `AppGl`로 그립니다.
예제를 `-DCONF_CAIRO=1`로 컴파일하고 [앱의 Cairo 구현](AppGl.md#appgl)을 링크하면 두 번째 호출에서 Cairo가 같은 `gc`에 그립니다.

```cpp
#include <extk2.h>
#include <appgl.h>

struct ExAppGl {
    void draw(ExCanvas* canvas, const ExRegion* damage) {
        AppGl app(canvas, damage);
        app.fill_rect_rgba(0, 0, 8, 8, AppGl::Color(0., 1., 0.));
    }
};

void drawTile(ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage) {
    if (canvas->dc) return canvas->dc->draw(canvas, damage);
    Exgl gl(canvas, damage);
    gl.fill_rect_rgba(0, 0, 8, 8, Exgl::Color(1., 0., 0.));
}

int main() {
    ExAppGl backend;
    ExCanvas canvas;
    if (!canvas.init(8, 8)) return 1;
    drawTile(&canvas, nullptr, nullptr);
    canvas.dc = &backend;
    drawTile(&canvas, nullptr, nullptr);
    canvas.dc = nullptr;
    uint32 pixel = 0;
    return canvas.gc.getPixel(0, 0, pixel) && pixel == 0xff00ff00U ? 0 : 2;
}
```

[페이지 처음](#excanvas-클래스) · [API 색인](README.md)
