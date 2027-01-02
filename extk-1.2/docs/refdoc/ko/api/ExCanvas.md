# ExCanvas 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCanvas.md)

윈도우나 메모리 이미지에 그릴 때 쓰는 버퍼와 EXGL 그리기 컨텍스트를 관리합니다.

[libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h) · [libex2/extk/excanvas.cpp](../../../../libex2/extk/excanvas.cpp) · [libex2/extk/exwidget.cpp](../../../../libex2/extk/exwidget.cpp)

[`fbo`](#fbo) · [`gc()`](#gc) · [`prepare()`](#prepare) · [`dc`](#dc) · [`init`](#init) · [`createMemGC`](#creatememgc) · [`resize`](#resize) · [`isReady`](#isready-covers) · [`covers`](#isready-covers) · [`frameFailed`](#framefailed)

## fbo

**Synopsis**

```cpp
#include <extk2.h>

ExImage fbo; // ExCanvas public member
```

**Library**

`libex2`

**Description**

`gc()`가 반환하는 EXGL 컨텍스트는 `fbo`에 그립니다.
픽셀 버퍼의 주소는 `fbo.bits`, 바이트 단위의 행 간격은 `fbo.bpl`에서 읽습니다.
[`ensureSize()`](#resize)가 내부 버퍼를 교체할 수 있으므로 그릴 때마다 두 값을 다시 읽습니다.

**Value**

캔버스가 소유하거나 호출자에게서 빌린 픽셀 버퍼를 관리하는 [이미지](ExImage.md)입니다. 외부 버퍼의 픽셀도 알파를 미리 곱한 ARGB32로 준비합니다.

**Classification**

Linux와 Windows에서 GUI 스레드가 사용하는 공개 멤버입니다.

**See also**

[`init`](#init) · [`resize`](#resize) · [`dc`](#dc) · [예제](#examples)

## gc

**Synopsis**

```cpp
#include <extk2.h>

ExglCtx& gc() noexcept;
template<class T> T& gc() noexcept;
```

**Arguments**

`T`는 `ExglCtx` 또는 `<appgl.h>`의 `AppGl`입니다.

**Library**

`libex2` · [AppGl](AppGl.md#appgl)

**Description**

`gc()`와 `gc<ExglCtx>()`는 캔버스에 내장된 같은 EXGL 컨텍스트를 반환합니다. Cairo를 사용하는 앱은 [`prepare<AppGl>()`](#prepare)이 성공한 뒤 `gc<AppGl>()`로 별도의 Cairo 컨텍스트를 빌립니다. 준비하지 않은 `AppGl`을 요청하면 `std::terminate()`가 호출됩니다.

조회는 상태와 픽셀을 변경하지 않습니다. 그릴 때 `saveDraw()`에 성공하면 EXGL에서는 `identityMatrix()`와 `clip(damage)`를, Cairo에서는 `cairo_identity_matrix(gl)`과 `gl.clip(damage)`를 호출합니다. 조기 반환과 예외를 포함한 모든 종료 경로에서 `restoreDraw()`로 복원합니다. 두 백엔드를 번갈아 쓸 때는 각 구간을 복원한 다음 다른 구간을 시작합니다.

**Returns**

캔버스가 소유한 컨텍스트의 참조입니다. 버퍼를 변경한 뒤에는 다시 빌립니다. 빌린 컨텍스트를 직접 해제하지 않습니다.

**Classification**

Linux, Windows. `exWatchDisp`.

**See also**

[prepare](#prepare) · [ExglCtx](AppGl.md#exglctx) · [Examples](#examples)

## prepare

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

template<class T> bool prepare() noexcept;
```

**Arguments**

앱 구성에 따라 `T`에 `ExglCtx` 또는 `AppGl`을 지정합니다.

**Library**

`libex2` · [AppGl](AppGl.md#appgl)

**Description**

EXGL은 버퍼 준비 상태를 확인합니다. Cairo 구성에서는 `prepare<AppGl>()`이 같은 `fbo`를 사용하는 컨텍스트를 연결하고 이후 호출에서 재사용합니다. 버퍼를 교체하거나 크기를 바꾼 뒤에는 다시 준비합니다. 그리는 동안 버퍼를 교체하거나 크기를 바꾸지 않습니다. 독립 이미지 그리기와 글꼴 측정에도 같은 순서를 사용합니다.

**Returns**

컨텍스트를 사용할 수 있으면 `true`를 반환합니다. 실패하면 그리기를 건너뜁니다.

**Classification**

Linux, Windows. `exWatchDisp`.

**See also**

[gc](#gc) · [Examples](#examples)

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
앱 백엔드는 그릴 때마다 현재 `fbo`의 픽셀 주소와 행 간격을 사용합니다.
`canvas->prepare<AppGl>()`에 성공하면 콜백에서 `canvas->gc<AppGl>()`로 [AppGl](AppGl.md#appgl)을 빌립니다.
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

`buffer`를 생략하면 기존 버퍼를 해제하고 32비트 ARGB 이미지 `fbo`를 준비합니다.
초기화에 성공하면 `origin`을 왼쪽 위로 하는 새 이미지 전체로 `update`를 교체합니다.
내부 버퍼의 모든 픽셀을 0(투명한 검은색)으로 초기화합니다.
Linux에서는 화면 크기가 0일 수 있으므로 크기를 직접 지정하거나 배치가 끝난 위젯을 넘겨주세요.

`buffer`를 지정할 때는 빈 캔버스를 사용합니다.
행 끝 여백을 포함해 기존 픽셀을 유지하고 `origin`에서 시작하는 전체 이미지 영역으로 `update`를 교체합니다.
`deleteMemGC()`를 호출하거나 캔버스를 소멸시킬 때까지 버퍼의 수명과 주소를 유지해주세요.
메인 루프를 시작하기 전에 최대 크기로 초기화합니다.
캔버스가 EXGL 컨텍스트를 보유합니다. Cairo를 사용하면 버퍼 준비 후 `prepare<AppGl>()`을 호출합니다.

위젯 소멸자는 `canvas`를 `delete`합니다.
윈도우에 연결할 때는 동적으로 할당하고 초기화에 성공한 뒤 소유권을 넘겨주세요.
빌려준 버퍼는 윈도우에서 캔버스를 정리할 때까지 유지합니다.

**Returns**

준비에 성공하면 `true`를 반환합니다.
너비나 높이가 0 이하이거나 제공한 버퍼가 유효하지 않거나 이미 사용 중인 캔버스에
버퍼를 연결하려고 하면 `false`를 반환합니다.
`origin`에 크기를 더한 경계가 `INT32_MAX`를 넘거나 컨텍스트를 만들지 못해도 `false`를 반환합니다.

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

기본 `createMemGC()`는 너비, 높이, 버퍼 크기와 `origin`을 더한 경계를 먼저 검사합니다. 검사를 통과하면 새 ARGB32 버퍼를 확보한 뒤 기존 컨텍스트와 이미지를 해제합니다. [`init(w, h)`](#init)과 `init(widget)`이 이 함수를 호출합니다. 기존 버퍼 안에서만 크기를 바꾸려면 [`resize()`](#resize)를 사용합니다.

`deleteMemGC()`는 `fbo`의 픽셀 연결을 끊고 예약 너비와 높이를 0으로 만듭니다. 직접 소유한 픽셀은 해제하며, 호출자에게서 빌린 배열과 앱이 연결한 [`dc`](#dc)는 해제하지 않습니다. 호출 전에 기존 픽셀을 참조하는 앱의 그리기 객체를 정리해주세요.

**Returns**

`createMemGC()`는 버퍼와 컨텍스트를 만들면 `true`를 반환합니다. 크기나 경계가 유효하지 않거나 새 버퍼 할당에 실패하면 기존 버퍼를 유지하고 `false`를 반환합니다. [`ensureSize()`](#resize)는 교체 전에 기존 버퍼를 먼저 해제합니다. `deleteMemGC()`는 반환값이 없습니다.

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

성공하면 `true`입니다. 너비나 높이가 0 이하이거나 `origin`에 크기를 더한 경계가 `INT32_MAX`를 넘으면 두 함수 모두 `false`입니다. `resize()`는 버퍼가 없거나 예약 범위를 넘는 요청을 받아도 기존 크기를 유지하고 `false`를 반환합니다. `ensureSize()`는 크기나 경계 검사에 실패하면 기존 버퍼를 유지하고 `false`를 반환합니다. 기존 버퍼를 해제한 뒤 새 버퍼 생성에 실패하면 `false`를 반환하며 다시 성공할 때까지 `isReady()`는 `false`입니다.

**Classification**

Linux와 Windows에서 쓰는 윈도우 캔버스. GUI 스레드에서 다루고, 다른 스레드에서 접근할 때는 `exWatchDisp` 잠금으로 직렬화해주세요.

**See also**

[`init`](#init) · [`ExWidget::layout`](ExWidget.md#layout) · [`ExWindow::flush`](ExWindow.md#flush) · [예제](#examples)

## isReady, covers

**Synopsis**

```cpp
#include <extk2.h>

bool isReady() const noexcept;
bool covers(const ExBox& box) const noexcept;
```

**Arguments**

- `box` — 검사할 윈도우 좌표의 사각형입니다.

**Library**

`libex2`

**Description**

`isReady()`는 예약 공간이 있고 `fbo`의 ARGB32 픽셀 버퍼 크기와 행 간격이 유효한지 검사합니다.
`covers()`는 `origin`과 현재 논리 크기를 기준으로 검사합니다. 예약 영역과 행 끝 여백은 포함하지 않습니다.
두 함수는 그리기 상태나 갱신 영역을 변경하지 않습니다. 마지막 프레임의 성공 여부는 [`frameFailed()`](#framefailed)로 확인합니다.

**Returns**

`isReady()`는 그리기 대상이 준비되면 `true`입니다. `covers()`는 준비된 캔버스에 비어 있지 않은 `box` 전체가 들어갈 때만 `true`입니다.

**Classification**

Linux와 Windows에서 GUI 스레드가 사용합니다.

**See also**

[`init`](#init) · [`resize`](#resize) · [`ExWindow::render`](ExWindow.md#render)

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

최근 렌더링에서 루트 버퍼가 준비되지 않았거나 표시 범위가 부족해 프레임을 폐기했으면 `true`를 반환합니다. 공용 풀 오류, 클리핑 영역의 용량 초과, 전용 캔버스 크기 변경 실패로 폐기한 경우도 같습니다. 초깃값은 `false`입니다.

그리기 상태를 저장하거나 복원하지 못해도 렌더러가 미완성 프레임을 폐기합니다.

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
    if (!canvas.isReady() || !canvas.covers(ExBox(0, 0, 64, 32))) return 1;
    auto& gl = canvas.gc();
    if (!gl.saveDraw()) return 2;
    gl.identityMatrix();
    gl.clip(nullptr);
    gl.setSourceRgb(0.1, 0.2, 0.3);
    gl.paint();
    const bool ok = gl.status() == ExglStatus::Ok;
    gl.restoreDraw();
    if (!ok) return 2;
    std::printf("%d x %d\n", canvas.fbo.width, canvas.fbo.height);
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
예제를 `-DCONF_CAIRO=1`로 컴파일하고 [앱의 Cairo 구현](AppGl.md#appgl)을 링크하면 두 번째 호출에서 Cairo가 같은 `fbo`에 그립니다.

```cpp
#include <extk2.h>
#if CONF_CAIRO
#include <appgl.h>
#endif

struct ExAppGl {
    void draw(ExCanvas* canvas, const ExRegion* damage) {
#if CONF_CAIRO
        if (!canvas->prepare<AppGl>()) return;
        AppGl& gl = canvas->gc<AppGl>();
        if (!gl.saveDraw()) return;
        cairo_identity_matrix(gl);
        gl.clip(damage);
        cairo_set_source_rgb(gl, 0., 1., 0.);
        cairo_rectangle(gl, 0, 0, 8, 8);
        cairo_fill(gl);
#else
        ExglCtx& gl = canvas->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(0, 0, 8, 8, ExglColor(0., 1., 0.));
#endif
        gl.restoreDraw();
    }
};

void drawTile(ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage) {
    if (canvas->dc) return canvas->dc->draw(canvas, damage);
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.fill_rect_rgba(0, 0, 8, 8, ExglColor(1., 0., 0.));
    gl.restoreDraw();
}

int main() {
    ExAppGl backend;
    ExCanvas canvas;
    if (!canvas.init(8, 8)) return 1;
    ExDrawFunc draw;
    if (!draw.bind(drawTile)) return 2;
    const ExRegion damage(ExBox(0, 0, 8, 8));
    draw(&canvas, nullptr, &damage);
    canvas.dc = &backend;
    draw(&canvas, nullptr, &damage);
    canvas.dc = nullptr;
    uint32 pixel = 0;
    return canvas.fbo.getPixel(0, 0, pixel) && pixel == 0xff00ff00U ? 0 : 2;
}
```

[페이지 처음](#excanvas-클래스) · [API 색인](README.md)
