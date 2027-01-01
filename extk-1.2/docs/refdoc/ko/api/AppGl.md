# AppGl 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/AppGl.md)

`libex2`는 `ExglCtx`로 ARGB32 이미지에 직접 그립니다. 앱 공용 헤더의 기본 `AppGl`은 `ExglCtx`의 별칭입니다.

[GUI 앱](../app/README.md#examples)에서 `CONF_CAIRO=y`를 선택하면 [빌드 규칙](../../../../mkcore/cairo.mk)이 C++ 매크로 `CONF_CAIRO`를 `1`로 정의합니다. 이때 앱은 `AppGl` 클래스로 Cairo를 직접 호출합니다. 아래 `AppGl`과 `cairo_*` 항목은 이 구성을 설명합니다. `CONF_CAIRO=n`에서는 `AppGl`이 `ExglCtx`의 별칭입니다. C++에서는 `#if CONF_CAIRO`로 두 경로를 구분합니다.

[`ExCanvas::dc`](ExCanvas.md#dc)에 연결하는 `ExAppGl`은 앱이 정의합니다. 앱은 그리기 콜백에서 `canvas->gc<AppGl>()`로 컨텍스트를 빌려 현재 캔버스의 `fbo`를 공유할 수 있습니다.

EXGL의 이미지 알파 합성은 미리 준비한 버퍼를 사용하며 그리기 중에 메모리를 동적으로 할당하지 않습니다. 자동 벡터화 효과가 작은 64비트 대상에서는 `EXGL_SIMD=packed`를 지정해 두 픽셀을 함께 처리하는 C++17 경로를 [기본 경로와 비교](../app/appdemo.md#exgl-합성-성능-비교하기)할 수 있습니다. 32비트 대상에서는 `scalar`로 동작합니다.

Cairo 구현은 [앱 공용 소스](../../../../appcommon/appgl.cpp)에서 제공합니다. 툴킷을 정적·공유 방식으로 링크할 때 모두 이 소스를 앱과 함께 컴파일하고 실행 파일에 Cairo와 FreeType을 링크합니다. `libex2`와 `libexux`는 Cairo를 직접 링크하지 않습니다.

[appcommon/appgl.h](../../../../appcommon/appgl.h) · [appcommon/appgl.cpp](../../../../appcommon/appgl.cpp) · [libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h)

[`ExglCtx`](#exglctx) · [`ExglMatrix`](#exglmatrix) · [`ExglCtx::setMatrix`](#exglctxsetmatrix) · [`ExglStatus`](#exglstatus) · [`ExglPattern`](#exglpattern) · [`ExglCtx::create`](#exglctxcreate) · [`ExglClip`](#exglclip) · [`ExglCtx::newPath`](#exglctxnewpath) · [`ExglCtx::drawImage`](ExImage.md#exglctxdrawimage) · [`ExglCtx::drawText`](#exglctxdrawtext) · [`AppGl`](#appgl) · [`fill_rect_rgba`](#fill_rect_rgba) · [`Face`](#face) · [`set_font`](#set_font) · [`exDrawText`](#exdrawtext) · [`textMetrics`](#textmetrics) · [`cairo_surface_flush`](#cairo_surface_flush) · [`cairo_surface_write_to_png`](#cairo_surface_write_to_png) · [`cairo_scaled_font_text_to_glyphs`](#cairo_scaled_font_text_to_glyphs)

## ExglCtx

**Synopsis**

```cpp
#include <extk2.h>

using Point = ExglPoint;
using Size = ExglSize;
using Rect = ExglRect;
using Box = ExglBox;
using Color = ExglColor;
using Text = ExglText;
using Matrix = ExglMatrix;
using Pattern = ExglPattern;

ExglCtx() = default;
ExglCtx(ExCanvas* canvas, const ExRegion* damage) noexcept;
~ExglCtx() noexcept;
ExglCtx* gc() noexcept;
const ExglCtx* gc() const noexcept;
void fill_rect_rgba(const Rect& r, const Color& c);
```

**Arguments**

`canvas`는 그릴 캔버스이고 `damage`는 윈도우 좌표의 변경 영역입니다. `r`과 `c`는 채울 사각형과 색입니다.

**Library**

`libex2`

**Description**

위젯에서는 [canvas->gc()](ExCanvas.md#gc)로 `ExglCtx`를 빌립니다. `gl.gc()`는 같은 객체의 주소를 반환합니다. 독립 이미지에는 `ExglCtx::create()`를 사용하고, 글꼴 측정에는 기본 생성한 `ExglCtx`를 사용할 수 있습니다.

[exgltypes.h](../../../../libex2/exgl/exgltypes.h)만 포함해도 실수 좌표와 색상, 텍스트 정렬을 사용할 수 있습니다. `ExglCtx`는 아래 타입의 별칭을 제공합니다.

| 타입 | 별칭 | 용도 |
| --- | --- | --- |
| `ExglPoint` | `ExglCtx::Point` | 점의 좌표 `x`, `y` |
| `ExglSize` | `ExglCtx::Size` | 너비 `w`와 높이 `h` |
| `ExglRect` | `ExglCtx::Rect` | 왼쪽 위 좌표와 크기입니다. `p2()`는 오른쪽 아래 좌표를 반환합니다. |
| `ExglBox` | `ExglCtx::Box` | 네 경계 `l`, `t`, `r`, `b`입니다. `width()`와 `height()`는 각각 `r - l`과 `b - t`를 반환합니다. |
| [`ExglText`](ExglText.md) | `ExglCtx::Text` | 측정값으로 기준선 시작점 계산 |
| [`ExglMatrix`](#exglmatrix) | `ExglCtx::Matrix` | 2차원 아핀 변환 |
| [`ExglPattern`](#exglpattern) | `ExglCtx::Pattern` | 선형 그라데이션의 축과 색상 지점 |
| `ExglColor` | `ExglCtx::Color` | `setv(r, g, b, a)`는 `FD8V()`를 호출해 각 채널 값을 255로 나눕니다. `setv(rgb)`는 하위 24비트만 사용하고 알파를 1로 설정합니다. |

**Returns**

`gc()`는 이 컨텍스트의 주소를 반환합니다.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[ExCanvas](ExCanvas.md) · [AppGl](#appgl) · [콜백 교체 예제](../../../../libex2/exux/tests/exgl/drawing.h)

## ExglMatrix

**Synopsis**

```cpp
#include <exglmatrix.h>

class ExglMatrix {
public:
    constexpr ExglMatrix() noexcept = default;
    constexpr ExglMatrix(double xx, double yx, double xy, double yy, double x0, double y0) noexcept;
    constexpr double xx() const noexcept;
    constexpr double yx() const noexcept;
    constexpr double xy() const noexcept;
    constexpr double yy() const noexcept;
    constexpr double x0() const noexcept;
    constexpr double y0() const noexcept;
    constexpr bool isTranslation() const noexcept;
    constexpr bool isIdentity() const noexcept;
    static constexpr ExglMatrix translation(double x, double y) noexcept;
    static constexpr ExglMatrix scaling(double x, double y) noexcept;
    static ExglMatrix rotation(double radians) noexcept;
    void translate(double x, double y) noexcept;
    void scale(double x, double y) noexcept;
    void rotate(double radians) noexcept;
    [[nodiscard]] bool tryInvert() noexcept;
    [[nodiscard]] ExglMatrix then(const ExglMatrix& next) const noexcept;
    void transformDistance(double& x, double& y) const noexcept;
    void transformPoint(double& x, double& y) const noexcept;
};
```

**Arguments**

`xx`, `yx`, `xy`, `yy`는 선형 변환 계수이고 `x0`, `y0`는 이동량입니다. `x`, `y`는 연산에 따라 이동량, 배율 또는 변환할 좌표입니다. `radians`는 라디안 단위의 회전각이며 `next`는 다음에 적용할 행렬입니다.

**Library**

`libex2` · [exglmatrix.h](../../../../libex2/exgl/exglmatrix.h) · [exglmatrix.cpp](../../../../libex2/exgl/exglmatrix.cpp)

**Description**

기본 생성자는 단위행렬을 만듭니다. `translation()`, `scaling()`, `rotation()`은 각각 새 행렬을 반환합니다. `a.then(b)`는 점에 `a`를 먼저 적용하고 `b`를 적용하는 행렬을 반환합니다. `translate()`, `scale()`, `rotate()`는 새 변환을 기존 변환보다 먼저 적용하도록 현재 행렬을 바꿉니다.

`transformPoint()`는 입력 좌표를 `(xx*x + xy*y + x0, yx*x + yy*y + y0)`로 바꿉니다. `transformDistance()`는 이동량을 제외합니다. 두 함수 모두 계산 결과를 `x`와 `y`에 씁니다.

**Returns**

여섯 조회 함수는 각 계수와 이동량을 반환합니다. `isIdentity()`는 단위행렬일 때, `isTranslation()`은 단위행렬이거나 평행 이동만 있을 때 참을 반환합니다. `tryInvert()`는 역행렬을 구하면 원본을 역행렬로 바꾸고 `true`를 반환합니다. 실패하면 원본을 유지하고 `false`를 반환합니다.

**Classification**

복사 가능한 값 타입입니다. 그리기 컨텍스트 없이 사용할 수 있습니다.

**See also**

[ExglCtx](#exglctx) · [ExScreenTransform::matrix](ExScreenTransform.md#matrix) · [Examples](#examples)

## ExglCtx::setMatrix

**Synopsis**

```cpp
#include <exglctx.h>

const ExglMatrix& ExglCtx::getMatrix() const noexcept;
void ExglCtx::setMatrix(const ExglMatrix& value) noexcept;
void ExglCtx::identityMatrix() noexcept;
void ExglCtx::transform(const ExglMatrix& value) noexcept;
void ExglCtx::translate(double x, double y) noexcept;
void ExglCtx::scale(double x, double y) noexcept;
void ExglCtx::rotate(double radians) noexcept;
void ExglCtx::userToDevice(double& x, double& y) const noexcept;
void ExglCtx::deviceToUser(double& x, double& y) const noexcept;
```

**Arguments**

`value`는 설정하거나 합성할 행렬입니다. `x`, `y`는 이동량, 배율 또는 변환할 좌표입니다. `radians`는 라디안 단위의 회전각입니다.

**Library**

`libex2` · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp)

**Description**

`gl.gc()`로 빌린 컨텍스트에서 `setMatrix()`는 현재 행렬을 교체하고 `identityMatrix()`는 단위행렬로 초기화합니다. `transform(value)`는 `value.then(getMatrix())`를 설정합니다. `translate()`, `scale()`, `rotate()`도 새 변환을 먼저 적용합니다. `ExglCtx::save()`와 `ExglCtx::restore()`는 현재 행렬도 저장하고 복원합니다.

`userToDevice()`는 현재 행렬을 적용한 뒤 캔버스 원점을 뺍니다. `deviceToUser()`는 원점을 더한 뒤 역행렬을 적용합니다. 결과를 `x`와 `y`에 씁니다. 역행렬을 구할 수 없으면 `deviceToUser()`는 입력 좌표를 그대로 둡니다.

설정할 행렬의 역행렬을 구할 수 없으면 기존 행렬을 유지하고 `ExglStatus::InvalidMatrix`를 기록합니다. 이미지나 그라데이션 소스를 설정할 때도 역행렬 계산에 실패하면 기존 소스를 유지합니다.

**Returns**

`getMatrix()`는 현재 행렬의 읽기 전용 참조를 반환합니다. 이후 변경과 무관하게 값을 보관하려면 `const auto m = gc->getMatrix();`로 복사합니다. 나머지 함수는 반환값이 없습니다.

**Classification**

같은 컨텍스트를 여러 스레드에서 사용할 때는 호출자가 접근을 동기화합니다.

**See also**

[ExglMatrix](#exglmatrix) · [ExglStatus](#exglstatus) · [ExglCtx::create](#exglctxcreate) · [Examples](#examples)

## ExglStatus

**Synopsis**

```cpp
#include <exgl.h>

enum class ExglStatus {
    Ok = 0, NullPointer, InvalidPathData, InvalidRestore,
    InvalidMatrix, InvalidClip, StackOverflow, InvalidSize
};

ExglStatus ExglCtx::status() const noexcept;
static ExglStatus ExglCtx::statusOf(const ExglCtx* gc) noexcept;
const char* exglStatusToString(ExglStatus status) noexcept;
```

**Arguments**

`gc`는 상태를 확인할 컨텍스트입니다. `status`는 문자열로 변환할 상태 코드입니다.

**Library**

`libex2` · [exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exgl.h](../../../../libex2/exgl/exgl.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp)

**Description**

`ExglCtx`와 [ExglSurface::status()](ExglSurface.md#status)는 같은 상태 코드를 사용합니다. 컨텍스트를 빌려 그린 뒤에는 `gl.gc()->status()`로 결과를 확인합니다. `ExglCtx::create()`의 반환값처럼 포인터가 비어 있을 수 있으면 `ExglCtx::statusOf(gc)`를 사용합니다.

경로의 정점 한도를 넘으면 `status()`는 저장된 오류보다 먼저 `ExglStatus::InvalidPathData`를 보고합니다. `ExglCtx::newPath()`로 경로를 비우면 경로 초과 상태만 해제되고 저장된 오류는 유지됩니다.

**Returns**

`status()`는 대상 이미지가 없으면 `ExglStatus::NullPointer`를 반환합니다. 대상 이미지가 있으면 현재 오류 코드를 반환하며 오류가 없으면 `ExglStatus::Ok`를 반환합니다. `statusOf(gc)`는 `gc`가 `nullptr`이면 `ExglStatus::NullPointer`를 반환하고 그 외에는 `gc->status()`를 반환합니다.

`exglStatusToString()`은 상태를 설명하는 문자열을 반환합니다. 알 수 없는 코드에는 `"unknown status"`를 반환합니다.

**Classification**

같은 컨텍스트를 여러 스레드에서 사용할 때는 호출자가 접근을 동기화합니다.

**See also**

[ExglCtx](#exglctx) · [ExglSurface::status](ExglSurface.md#status) · [ExglCtx::create](#exglctxcreate) · [Examples](ExCanvas.md#examples)

## ExglPattern

**Synopsis**

```cpp
#include <exglpattern.h>

class ExglPattern {
public:
    static constexpr int StopCapacity = 8;
    struct Stop { double r, g, b, a, offset; };

    ExglPattern() noexcept = default;
    ExglPattern(double x0, double y0, double x1, double y1) noexcept;
    double x0() const noexcept;
    double y0() const noexcept;
    double x1() const noexcept;
    double y1() const noexcept;
    void addColorStop(double offset, double r, double g, double b, double a = 1.) noexcept;
    int count() const noexcept;
    const Stop& stop(int i) const noexcept;
};

#include <exgl.h>

void ExglCtx::setSource(const ExglPattern& pattern) noexcept;
void ExglCtx::set_source(const Pattern& pattern);
```

**Arguments**

`x0`, `y0`는 시작점이고 `x1`, `y1`은 끝점입니다. `offset`은 축 위의 위치이고 `r`, `g`, `b`, `a`는 0부터 1까지의 색상 성분과 알파입니다. `i`는 0 이상 `count()` 미만인 색상 지점의 인덱스입니다. `pattern`은 컨텍스트에 복사할 그라데이션입니다.

**Library**

`libex2` · [exglpattern.h](../../../../libex2/exgl/exglpattern.h) · [exglpattern.cpp](../../../../libex2/exgl/exglpattern.cpp) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp)

**Description**

호출자가 `ExglPattern` 객체를 직접 생성하고 수명을 관리합니다. 기본 생성자는 두 점을 원점으로 설정합니다. 패턴을 복사하면 복사본과 원본을 독립적으로 수정할 수 있습니다.

`addColorStop()`은 최대 8개의 색상 지점을 위치순으로 저장하고 같은 위치에서는 추가한 순서를 유지합니다. 유한한 위치는 0부터 1까지로 제한합니다. 위치가 유한하지 않거나 이미 8개를 저장했으면 추가 요청을 무시합니다. 알파를 생략하면 1을 사용합니다.

`ExglCtx::setSource()`와 `ExglCtx::set_source()`는 패턴을 그리기 상태에 복사합니다. 원본을 수정하거나 소멸해도 현재 소스와 `ExglCtx::save()`로 저장한 소스는 유지됩니다.

**Returns**

`x0()`, `y0()`, `x1()`, `y1()`은 시작점과 끝점의 좌표를 반환합니다. `count()`는 색상 지점의 개수를, `stop(i)`는 지정한 지점의 읽기 전용 참조를 반환합니다. 색상 추가와 소스 설정 함수는 반환값이 없습니다.

**Classification**

같은 패턴이나 컨텍스트에 동시에 접근할 때는 호출자가 동기화합니다.

**See also**

[ExglCtx](#exglctx) · [ExglCtx::create](#exglctxcreate) · [Examples](#examples)

## ExglCtx::create

**Synopsis**

```cpp
#include <exgl.h>

static ExglCtx* ExglCtx::create(ExImage* target) noexcept;
static void ExglCtx::destroy(ExglCtx* gc) noexcept;
ExImage* ExglCtx::getTarget() noexcept;
const ExImage* ExglCtx::getTarget() const noexcept;

[[nodiscard]] bool ExglCtx::saveDraw() noexcept;
void ExglCtx::restoreDraw() noexcept;
void ExglCtx::save() noexcept;
void ExglCtx::restore() noexcept;
void ExglCtx::setOperator(ExglOperator value) noexcept;
void ExglCtx::setLineWidth(double w) noexcept;
void ExglCtx::setLineCap(ExglLineCap value) noexcept;
void ExglCtx::setLineJoin(ExglLineJoin value) noexcept;
void ExglCtx::setAntialias(ExglAntialias value) noexcept;
void ExglCtx::setFillRule(ExglFillRule value) noexcept;

void ExglCtx::setSourceRgb(double r, double g, double b) noexcept;
void ExglCtx::setSourceRgba(double r, double g, double b, double a) noexcept;
void ExglCtx::setSourceSurface(ExImage* source, double x, double y) noexcept;
void ExglCtx::clip(const ExRegion* region) noexcept;
void ExglCtx::clip();
void ExglCtx::clipPreserve() noexcept;
void ExglCtx::resetClip() noexcept;
void ExglCtx::clipExtents(double& x0, double& y0, double& x1, double& y1) const noexcept;

void ExglCtx::setFontFace(ExglFontFace* gff) noexcept;
void ExglCtx::setFontSize(double size) noexcept;
void ExglCtx::showText(const char* text);
```

**Arguments**

`region`은 윈도우 좌표의 그릴 영역입니다.

`target`과 `source`는 각각 대상과 원본 ARGB32 이미지입니다. `gc`는 그리기 컨텍스트입니다. `x`와 `y`는 원본 이미지의 위치입니다.

`value`는 각 함수에 지정할 합성 방식, 선 끝 모양, 선 연결 방식, 안티앨리어싱 또는 채우기 규칙입니다. `setLineWidth()`의 `w`는 선 굵기입니다. `r`, `g`, `b`, `a`는 0부터 1까지의 색상 성분과 알파입니다. `x0`, `y0`, `x1`, `y1`은 클립 경계를 받을 변수입니다. `gff`는 빌려 쓰는 글꼴이고 `size`는 글꼴 크기입니다. `text`는 널로 끝나는 UTF-8 문자열입니다.

| 멤버 함수 | 인자 타입 | 기본값 | 선택할 수 있는 값 |
| --- | --- | --- | --- |
| `setOperator()` | `ExglOperator` | `Over` | `Clear`, `Source`, `Over` |
| `setLineCap()` | `ExglLineCap` | `Butt` | `Butt`, `Round`, `Square` |
| `setLineJoin()` | `ExglLineJoin` | `Miter` | `Miter`, `Round`, `Bevel` |
| `setAntialias()` | `ExglAntialias` | `Default` | `Default`, `Disabled`, `Gray` |
| `setFillRule()` | `ExglFillRule` | `Winding` | `Winding`, `EvenOdd` |

같은 이름의 열거값도 인자 타입에 맞춰 `gc->setLineCap(ExglLineCap::Round)`와 `gc->setLineJoin(ExglLineJoin::Round)`처럼 구분합니다.

**Library**

`libex2` · [exgl.h](../../../../libex2/exgl/exgl.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp) · [exgl.cpp](../../../../libex2/exgl/exgl.cpp) · [exglpath.cpp](../../../../libex2/exgl/exglpath.cpp) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

`ExglCtx::create()`로 만든 컨텍스트만 `ExglCtx::destroy()`로 해제합니다. 위젯에서는 `canvas->gc()`로 컨텍스트를 빌립니다. 빌린 이미지는 사용하는 동안 유지해주세요. [`ExglSurface::createForData()`](ExglSurface.md#createfordata)는 행 끝 여백을 포함한 픽셀 버퍼를 빌립니다. `ExglSurface`로 생성한 이미지의 참조는 [`ExglSurface::release()`](ExglSurface.md#release)로 해제합니다.

[`ExImage`](ExImage.md) 객체 `dst`를 그리기 대상으로 사용하려면 `ExglCtx::create(&dst)`를 호출합니다. 원본을 `gc->setSourceSurface(&src, x, y)`로 지정한 뒤 `gc->paint()`를 호출하면 변환 행렬과 합성 연산자를 적용합니다. 원본과 대상의 버퍼가 행 끝 여백까지 포함해 겹치면 이미지 합성을 건너뜁니다. 크기와 위치를 직접 지정하려면 [`ExglCtx::drawImage()`](ExImage.md#exglctxdrawimage)를 사용합니다.

`save()`와 `saveDraw()`는 8단계 저장 공간을 공유합니다. 소스, 변환, 원점, 선과 글꼴 설정, `damage`, `clipObj`와 사각형 클립을 복원합니다. 일반 `save()`는 현재 경로를 유지합니다. `saveDraw()`는 진행 중인 경로가 있을 때만 정점을 별도로 복사하고 빈 경로로 시작합니다. 성공했을 때만 `restoreDraw()`로 이전 상태와 경로를 복원합니다.

`clip(region)`은 현재 캔버스 원점을 반영하고 첫 클립을 전달받은 영역으로 교체합니다. 사각형 사이의 빈 공간은 그리지 않습니다. 빈 영역은 모든 픽셀을 제외하며 `nullptr`은 영역 제한을 해제합니다. 복원까지 영역을 유지합니다. `clip()`은 경로의 축에 평행한 사각형으로 그릴 범위를 좁히고 경로를 비웁니다. 경로는 최대 64개 정점, 선형 그라데이션은 최대 8개 색상 지점을 지원합니다.

`clipPreserve()`는 클립을 적용한 뒤 경로를 유지합니다. `resetClip()`은 사용자 클립만 해제하고 위젯에서 빌린 클립 영역(`clipObj`)과 변경 영역은 유지합니다. `clipExtents()`는 보이는 영역의 경계를 사용자 좌표로 돌려줍니다. 보이는 영역이 비어 있으면 네 값을 모두 0으로 설정합니다. 대상이 없으면 출력 변수를 변경하지 않습니다.

선분 없이 `ExglCtx::moveTo()`를 연속으로 호출하면 마지막 위치만 남습니다. `ExglCtx::showText()`는 글자 너비만큼 현재 점을 옮깁니다. 글자 뒤에 사각형을 추가해 클립을 지정할 때 선분이 없는 이동은 클립에 영향을 주지 않습니다. 기존 도형도 경로에 있으면 `ExglCtx::newPath()`로 경로를 비운 뒤 클립 사각형을 추가해주세요.

`ExglCtx::fill_rect_rgba()`는 사각형을 현재 경로에 추가하고 전체 경로를 채운 뒤 비웁니다. 좌표축에 평행한 사각형 하나를 채울 때는 픽셀을 덮는 면적에 따라 경계를 처리합니다. `ExglAntialias::Disabled`에서는 픽셀 중심을 기준으로 채웁니다. 한 번의 `ExglCtx::stroke()` 호출에서 선분이 겹쳐도 픽셀마다 한 번만 합성합니다.

`ExglCtx::showText()`와 `ExglCtx::drawText()`는 현재 소스와 합성 연산을 글리프 마스크에 적용합니다. `ExglCtx::textMetrics()`는 `ExglCtx::restore()`로 복원한 글꼴과 크기를 사용합니다. 이미지를 평행 이동할 때 `ExglOperator::Over`와 `ExglOperator::Source`는 같은 가로 보간과 세로 반올림을 적용합니다.

**Returns**

`saveDraw()`는 상태를 저장하면 `true`를 반환합니다. `ExglCtx::create()`는 컨텍스트를 반환하고 실패하면 `nullptr`를 반환합니다. 반환값을 확인한 뒤 멤버 함수를 호출합니다. `getTarget()`은 대상 이미지의 주소를 빌려 주며 대상이 없으면 `nullptr`를 반환합니다. `destroy(nullptr)`는 아무 작업도 하지 않습니다. [ExglStatus](#exglstatus)로 그리기 결과를 확인합니다. 정점 한도를 넘긴 경로는 다음 채우기나 선 그리기에서 폐기합니다.

**Classification**

CPU에서 동기 방식으로 그립니다. 같은 픽셀에 접근할 때는 호출자가 동기화합니다.

**See also**

[ExglCtx](#exglctx) · [ExImage](ExImage.md) · [EXGL test](../../../../appdemo/tests/render_exgl.cpp)

## ExglClip

**Synopsis**

```cpp
#include <exglctx.h>

ExglClip(ExglCtx* gc, const ExglRect& r) noexcept;
~ExglClip() = default;
void restore() noexcept;
```

**Arguments**

- `gc` — 클립을 적용할 유효한 EXGL 컨텍스트입니다. `ExglClip`이 소멸할 때까지 유지합니다.
- `r` — 윈도우 좌표로 지정한 사각형입니다.

**Library**

`libex2`

**Description**

생성자는 사각형의 각 경계를 반올림한 뒤 캔버스 원점을 빼고, 바깥쪽 `ExglClip`이 있으면 두 영역의 교집합으로 그리기를 제한합니다. 교집합이 비어 있으면 픽셀을 그리지 않습니다.
현재 경로와 갱신 영역은 그대로 유지합니다. `ExglCtx::resetClip()`을 호출해도 `ExglClip`이 설정한 제한은 유지됩니다.

블록을 벗어나기 전에 `restore()`로 이전 클립을 복원합니다. 중첩한 클립은 안쪽부터 복원합니다. 소멸자는 클립을 변경하지 않습니다. `ExglClip`은 복사할 수 없습니다.

**Returns**

`restore()`는 반환값이 없습니다.

**Classification**

Linux와 Windows에서 사용합니다. 같은 컨텍스트에 대한 접근은 직렬화합니다.

**Examples**

```cpp
#include <exglctx.h>

void paintClipped(ExglCtx& gl, const ExglRect& bounds) {
    ExglClip clip(&gl, bounds);
    gl.setSourceRgb(0., 0.5, 1.);
    gl.paint();
    clip.restore();
}
```

**See also**

[ExglCtx::clip](#exglctxcreate) · [ExglCtx::resetClip](#exglctxcreate) · [ExCanvas::gc](ExCanvas.md#gc)

## ExglCtx::newPath

**Synopsis**

```cpp
#include <exgl.h>

void ExglCtx::newPath() noexcept;
void ExglCtx::newSubPath() noexcept;
void ExglCtx::moveTo(double x, double y) noexcept;
void ExglCtx::lineTo(double x, double y) noexcept;
void ExglCtx::relMoveTo(double dx, double dy) noexcept;
void ExglCtx::relLineTo(double dx, double dy) noexcept;
void ExglCtx::curveTo(double x1, double y1, double x2, double y2, double x3, double y3) noexcept;
void ExglCtx::closePath() noexcept;
void ExglCtx::rectangle(double x, double y, double w, double h) noexcept;
void ExglCtx::arc(double x, double y, double radius, double start, double end) noexcept;
void ExglCtx::arcNegative(double x, double y, double radius, double start, double end) noexcept;
bool ExglCtx::hasCurrentPoint() const noexcept;
void ExglCtx::getCurrentPoint(double& x, double& y) const noexcept;

void ExglCtx::paint();
void ExglCtx::paintWithAlpha(double alpha);
void ExglCtx::stroke();
void ExglCtx::strokePreserve();
void ExglCtx::fill();
void ExglCtx::fillPreserve();
```

**Arguments**

`x`와 `y`는 점의 좌표, 사각형의 시작점 또는 원호의 중심입니다. `dx`와 `dy`는 현재 점을 기준으로 한 이동량입니다. `w`와 `h`는 사각형의 폭과 높이입니다. `curveTo()`는 두 제어점 (`x1`, `y1`), (`x2`, `y2`)와 끝점 (`x3`, `y3`)을 받습니다.

`radius`는 원호의 반지름이고 `start`와 `end`는 라디안 단위의 각도입니다. `alpha`는 0부터 1까지의 불투명도입니다. `getCurrentPoint()`의 `x`와 `y`는 사용자 좌표계의 현재 점을 받습니다.

**Library**

`libex2` · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglpath.cpp](../../../../libex2/exgl/exglpath.cpp) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

`newPath()`는 경로를 비웁니다. `newSubPath()`는 기존 윤곽선을 유지하고 현재 점을 지웁니다. `closePath()`는 현재 윤곽선을 닫고 현재 점을 윤곽선의 시작점으로 옮깁니다. `arc()`는 각도가 증가하는 방향으로, `arcNegative()`는 감소하는 방향으로 원호를 그립니다.

`paint()`와 `paintWithAlpha()`는 클립 안에 소스를 합성하고 경로를 유지합니다. `fill()`과 `stroke()`는 그린 뒤 경로를 비웁니다. `fillPreserve()`와 `strokePreserve()`는 다음 작업에 쓸 수 있도록 경로를 유지합니다.

**Returns**

`hasCurrentPoint()`는 현재 점이 있으면 `true`를 반환합니다. 현재 점이 없으면 `getCurrentPoint()`는 두 좌표에 0을 씁니다. `hasCurrentPoint()`를 제외한 멤버 함수의 반환형은 `void`입니다.

**Classification**

CPU에서 동기 방식으로 그립니다. 같은 픽셀에 접근할 때는 호출자가 동기화합니다.

**See also**

[ExglCtx::create](#exglctxcreate) · [ExglStatus](#exglstatus) · [Examples](#examples)

## ExglCtx::drawText

**Synopsis**

```cpp
#include <exglfont.h>

void ExglCtx::drawText(const char* text, double x, double baseline);
void ExglCtx::blitGlyph(const ExglGlyph& glyph, double x, double baseline);
```

**Arguments**

`text`는 널 문자로 끝나는 UTF-8 문자열입니다. `glyph`는 빌려 쓰는 8비트 글리프 마스크와 오프셋을 제공합니다. `x`와 `baseline`은 사용자 좌표계에서 기준선의 시작점입니다.

**Library**

`libex2` · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglfont.h](../../../../libex2/exgl/exglfont.h) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

`drawText()`는 현재 글꼴과 크기로 문자열을 그립니다. `blitGlyph()`는 위치를 지정한 마스크 하나를 합성합니다. 두 함수는 기준선 시작점을 변환하고 현재 소스, 합성 연산자와 클립을 적용하며 현재 점은 유지합니다. 현재 점에서 그린 뒤 현재 점을 옮기려면 `showText()`를 사용합니다.

`blitGlyph()`가 돌아올 때까지 마스크를 읽을 수 있어야 합니다. 글꼴 제공자는 다음 글리프를 요청할 때 같은 버퍼를 다시 사용할 수 있습니다.

**Returns**

두 함수 모두 반환값이 없습니다.

**Classification**

CPU에서 동기 방식으로 그립니다. 같은 픽셀에 접근할 때는 호출자가 동기화합니다.

**See also**

[ExglCtx::showText](#exglctxcreate) · [exDrawText](#exdrawtext) · [Examples](#examples)

## AppGl

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

AppGl(ExCanvas* canvas, const ExRegion* damage) noexcept;
explicit AppGl(ExglCtx& gl) noexcept;
[[nodiscard]] bool saveDraw() noexcept;
void identityMatrix() noexcept;
void clip(const ExRegion* region) noexcept;
void restoreDraw() noexcept;
static ImageSurface surface(const ExImage& image) noexcept;
~AppGl() noexcept;
operator cairo_t* () const noexcept;
cairo_t* gc() const noexcept;
using Pattern = ExglPattern;
void set_source(const Pattern& pattern);
void set_source(cairo_pattern_t* pattern);
```

**Arguments**

- `canvas` — 초기화한 캔버스입니다. 그리기를 마칠 때까지 유지해주세요.
- `damage` — 윈도우 좌표의 변경 영역입니다. Draw 콜백에서는 호출자가 확인한 영역을 그대로 넘깁니다. 독립 이미지에 그릴 때는 `nullptr`로 추가 클립을 생략할 수 있습니다.
- `gl`은 독립 이미지에 그리는 EXGL 컨텍스트입니다. `region`은 윈도우 좌표의 그릴 영역입니다.
- `image` — `surface()`가 픽셀 주소, 너비, 높이와 행 간격을 빌려 쓸 ARGB32 이미지입니다.
- `pattern` — [ExglPattern](#exglpattern) 객체 또는 Cairo 패턴의 포인터입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

그리기 콜백에서 `canvas->prepare<AppGl>()`이 성공하면 [`canvas->gc<AppGl>()`](ExCanvas.md#gc)로 컨텍스트를 빌립니다. `gc()`와 암시적 `cairo_t*` 변환은 같은 컨텍스트를 빌립니다. `cairo_move_to()`나 `cairo_stroke()`에 객체를 직접 넘길 수 있습니다. `cairo_reset_clip()`으로 변경 영역 제한을 지우지 말아주세요. [Cairo 매뉴얼](https://www.cairographics.org/manual/)에서 대응하는 `cairo_*` 함수를 확인할 수 있습니다.

캔버스의 Cairo 컨텍스트는 같은 픽셀 버퍼를 재사용합니다. `saveDraw()`는 외부의 픽셀 변경을 알리고 현재 경로를 보존한 뒤 `cairo_save()`와 `cairo_new_path()`를 호출합니다. `identityMatrix()` 다음에 `clip(damage)`를 호출하면 원점을 보정하고 모든 사각형에 한 번만 `cairo_clip()`을 적용합니다. `restoreDraw()`는 경로를 비우고 `cairo_restore()`로 복원한 다음 이전 경로를 돌려놓습니다. 표면을 플러시하고 EXGL 픽셀 캐시를 무효화합니다. 독립 이미지의 픽셀은 컨텍스트를 해제할 때까지 유지합니다.

`AppGl::Pattern`은 두 구성 모두 `ExglPattern`입니다. Cairo 구성에서 `set_source(const Pattern&)`는 호출할 때마다 Cairo 선형 패턴을 만들어 소스로 설정한 뒤 임시 참조를 해제합니다. 8개를 넘는 색상 지점이나 다른 종류의 패턴에는 `set_source(cairo_pattern_t*)`를 사용할 수 있습니다.

| 작업 | 관련 함수 | 사용 방법 |
| --- | --- | --- |
| 변환과 경로 | `cairo_matrix_multiply`, `cairo_copy_path`, `cairo_append_path` | 복사한 경로를 `cairo_path_destroy`로 해제해주세요. |
| 패턴 | `cairo_pattern_set_filter`, `cairo_mesh_pattern_*`, `cairo_raster_source_pattern_*` | 생성한 패턴을 `cairo_pattern_destroy`로 해제해주세요. |
| 그리기 기록 | `cairo_recording_surface_create`, `cairo_recording_surface_ink_extents` | 기록한 명령이 그린 범위를 조회할 수 있습니다. |
| 그리기 통계 | `cairo_surface_create_observer`, `cairo_surface_observer_print` | 관찰용 표면에 그린 작업의 통계를 콜백으로 받습니다. |
| 문서 정보 | `cairo_tag_begin`, `cairo_tag_end`, `cairo_surface_supports_mime_type` | 태그는 시작과 끝을 짝지어주세요. MIME 형식 지원 여부는 대상 표면에 따라 달라집니다. |
| 장치 | `cairo_surface_get_device`, `cairo_device_acquire`, `cairo_device_release` | 장치가 없으면 `nullptr`입니다. 획득에 성공한 경우에만 해제해주세요. |
| 글꼴 | `cairo_font_options_set_variations`, `cairo_user_font_face_*` | 글꼴의 변형 축을 설정하거나 글리프 그리기 콜백을 등록합니다. |

FreeType 글꼴의 기본 핸들은 `cairo_ft_scaled_font_lock_face()`로 빌립니다. 성공하면 같은 글꼴에 `cairo_ft_scaled_font_unlock_face()`를 호출해주세요. `CAIRO_HAS_FC_FONT`가 설정되어 있으면 Fontconfig 패턴을 받는 함수도 사용할 수 있습니다.

`CAIRO_VERSION`은 빌드에 사용한 헤더의 버전이고 `cairo_version_string()`은 실행 중인 Cairo 버전입니다.

**Returns**

`saveDraw()`는 상태를 저장하면 `true`를 반환합니다. 생성자와 소멸자는 반환값이 없습니다. `gc()`와 `cairo_t*` 변환으로 얻은 포인터의 소유자는 `AppGl`입니다. 이 포인터에 `cairo_destroy()`를 직접 호출하지 않습니다. `surface()`는 `cairo_surface_destroy()`를 호출하는 스마트 포인터 `ImageSurface`를 반환합니다. 이 포인터는 표면을 소유하고 픽셀은 빌립니다. `auto s = AppGl::surface(image)`로 받았다면 `cairo_surface_status(s.get())`로 상태를 확인합니다.

**Classification**

GUI 스레드에서 위젯을 그릴 때 사용합니다. 작업 스레드에서 그릴 때는 [ExSurface](ExSurface.md)의 별도 버퍼를 사용해주세요.

**See also**

[`fill_rect_rgba`](#fill_rect_rgba) · [ExRender](ExRender.md#render) · [ExWindow](ExWindow.md#flush) · [`cairo_surface_flush`](#cairo_surface_flush)

## fill_rect_rgba

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void fill_rect_rgba(const Rect& r, const Color& c);
void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);
```

**Arguments**

- `r` — 윈도우 좌표의 사각형입니다. 위젯 위치는 `Rect(wgt->calcRect())`로 얻습니다.
- `x`, `y`, `w`, `h` — 왼쪽 위 위치와 크기입니다.
- `c` — 빨강, 초록, 파랑, 알파 순서의 색입니다. 성분은 0부터 1까지입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

현재 경로에 사각형을 추가하고 채운 뒤 경로를 비웁니다. 기본 합성 방식에서는 알파가 1보다 작으면 배경과 섞입니다. `Color(r, g, b, a)`는 알파를 마지막에 받습니다. 필드 선언 순서는 `a, r, g, b`입니다. 0부터 255까지의 정수 성분은 `setv(r, g, b, a)`로 지정해주세요. `setv(0x2D3440U)`는 불투명한 RGB를 선택합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`AppGl`](#appgl) · [`exDrawText`](#exdrawtext) · [`exglBitmapFill`](ExImage.md#exglbitmapfill) · [예제](#examples)

## Face

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

struct Face {
    cairo_font_face_t* crf;
    struct FT_FaceRec_* ftFace;
    static void initFtLib();
    static void finiFtLib();
    bool load(const char* path, const char* name);
    void destroy();
};
```

**Arguments**

- `path` — 글꼴을 담은 폴더의 경로입니다.
- `name` — 글꼴 파일명입니다. Windows에서는 경로와 이름 모두 UTF-8입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

각 소유자는 `initFtLib()`과 `finiFtLib()`을 한 쌍으로 호출합니다. 마지막 소유자가 `finiFtLib()`을 호출하면 FreeType이 종료됩니다. `Face face{};`로 두 포인터를 0으로 초기화하고 `load()`로 첫 번째 서체를 엽니다. 성공하면 `crf`가 Cairo 글꼴, `ftFace`가 FreeType 핸들입니다.

앱이 공용 글꼴을 관리하면 메인 스레드에서 [`ExApp::runGui()`](ExApp.md#rungui)를 호출하기 전에 FreeType을 초기화하고 글꼴을 읽을 수 있습니다. GUI 스레드가 실행되는 동안에는 GUI 스레드에서만 이 글꼴과 공유 FreeType 라이브러리를 사용합니다. 메인 스레드는 GUI 스레드가 종료되어 `runGui()`가 반환한 뒤에 글꼴과 FreeType을 정리합니다.

`Face`가 사용하는 글꼴은 앱에서 직접 해제해야 합니다. 같은 객체에 다른 글꼴을 읽으려면 먼저 기존 글꼴을 참조하는 `ExWindow`와 그리기 컨텍스트를 모두 정리하고 `destroy()`를 호출해주세요. 앱을 종료할 때도 같은 순서로 각 글꼴을 해제한 뒤 마지막으로 `finiFtLib()`을 호출합니다.

**Returns**

`load()`는 성공하면 `true`입니다. FreeType 미초기화, 널 인자, 파일 열기나 글꼴 생성 실패 시 `false`입니다. 나머지는 반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 실행 중에는 GUI 스레드에서 사용합니다.

**See also**

[`set_font`](#set_font) · [`textMetrics`](#textmetrics) · [예제](#examples)

## set_font

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void set_font(cairo_font_face_t* font, float64 size);
```

**Arguments**

- `font` — 불러온 글꼴의 `Face::crf`입니다.
- `size` — 사용자 좌표 단위의 크기입니다. 기본 변환에서는 픽셀입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

컨텍스트에 글꼴과 크기를 설정합니다. 각 콜백에서 그리기 전에 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`Face`](#face) · [`exDrawText`](#exdrawtext) · [`textMetrics`](#textmetrics) · [예제](#examples)

## exDrawText

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color,
                const ExglPoint& point);
void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color,
                const ExglRect& box, uint32 flags = 0U);

#if CONF_CAIRO
void exDrawText(AppGl& gl, const char* text, const ExglColor& color,
                const ExglPoint& point);
void exDrawText(AppGl& gl, const char* text, const ExglColor& color,
                const ExglRect& box, uint32 flags = 0U);
#endif
```

**Arguments**

- `gl` — 글꼴과 크기를 설정한 `ExglCtx` 또는 `AppGl` 객체입니다.
- `text` — 널 문자로 끝나는 UTF-8 문자열입니다.
- `color` — 글자색입니다. 0부터 1까지의 RGB 성분을 사용하고 알파는 무시합니다.
- `point` — 기준선 시작점입니다.
- `box` — 문구를 정렬할 사각형입니다.
- `flags` — [가로·세로 정렬 상수](ExglText.md#align)를 비트 OR로 조합합니다. `ExglText::Left | ExglText::VCenter`는 왼쪽 가운데에, 기본값 0은 가로와 세로 모두 가운데에 정렬합니다.

**Library**

`ExglCtx`용 함수는 `libex2`에서 제공합니다. `CONF_CAIRO=n`이면 `AppGl`은 `ExglCtx`의 별칭입니다. `CONF_CAIRO=y`이면 앱에 [appcommon/appgl.cpp](../../../../appcommon/appgl.cpp)를 포함하고 Cairo와 FreeType을 링크합니다.

**Description**

`exDrawText()`는 첫 인자로 그리기 객체를 받아 한 줄을 그리는 독립 함수입니다. 사각형을 전달하면 [`gl.textMetrics(text)`](#textmetrics)로 문자열을 측정하고 [`ExglText::align()`](ExglText.md#align)으로 기준선 시작점을 계산합니다. 시작점을 전달하면 다시 측정하지 않고 지정한 위치에 그립니다. 사각형은 줄바꿈이나 말줄임을 적용하지 않으며 클립을 추가하지 않습니다. 긴 문자열이 넘치지 않게 하려면 별도 클립을 지정해주세요.

EXGL은 현재 점을 유지합니다. 현재 소스와 현재 점으로 글자를 그린 뒤 글자 이동 폭만큼 현재 점을 옮기려면 `ExglCtx::showText()`를 사용합니다. Cairo용 `exDrawText()`는 기준선 시작점으로 이동해 그린 뒤 현재 점을 글자 이동 폭만큼 옮깁니다.

글자 위치를 구하거나 문단을 배치할 때는 [ExTextLayout](ExTextLayout.md#shape)을 사용합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`set_font`](#set_font) · [`textMetrics`](#textmetrics) · [`ExglText::align`](ExglText.md#align) · [예제](#examples)

## textMetrics

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

// ExglCtx
ExglTextMetrics textMetrics(const char* text) const noexcept;

// AppGl (CONF_CAIRO=1)
ExglTextMetrics textMetrics(const char* text) const;
```

**Arguments**

`text`는 널 문자로 끝나는 UTF-8 문자열입니다. 먼저 [`set_font()`](#set_font)로 글꼴과 크기를 지정해주세요.

**Library**

`ExglCtx`는 `libex2`에서, Cairo용 `AppGl`은 `appcommon/appgl.cpp`와 Cairo에서 제공합니다.

**Description**

현재 컨텍스트의 글꼴과 크기로 문자열을 측정합니다. 메뉴처럼 같은 문구를 여러 번 그릴 때는 배치 단계에서 측정값을 저장하고 그리기 단계에서 [`ExglText::align()`](ExglText.md#align)에 전달하면 됩니다. 문구, 글꼴, 크기나 배율이 달라지면 다시 측정해주세요.

잉크의 세로 경계나 글자 이동 폭도 필요하면 EXGL에서는 [`ExglCtx::textExtents()`](ExglText.md#exgltextextents)를, Cairo에서는 `cairo_text_extents()`를 호출합니다.

**Returns**

잉크의 가로 시작 위치와 폭, 글꼴의 높이와 기준선 아래 길이를 담은 [`ExglTextMetrics`](ExglText.md#exgltextmetrics)를 반환합니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`exDrawText`](#exdrawtext) · [`ExglText::align`](ExglText.md#align) · [예제](#examples)

## cairo_surface_flush

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void cairo_surface_flush(cairo_surface_t* surface);
void cairo_surface_mark_dirty(cairo_surface_t* surface);
void cairo_surface_mark_dirty_rectangle(cairo_surface_t* surface, int32 x, int32 y,
                                     int32 width, int32 height);
```

**Arguments**

- `surface` — 픽셀에 접근할 이미지 표면입니다.
- `x`, `y`, `width`, `height` — 변경한 사각형의 시작 위치와 크기입니다. 단위는 픽셀입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

픽셀을 읽거나 쓰기 전에 `cairo_surface_flush()`로 그리기를 마쳐주세요. `cairo_image_surface_get_data()`가 반환하는 버퍼는 표면이 관리합니다. 행 간격은 `cairo_image_surface_get_stride()`로 구해주세요. 픽셀을 쓴 뒤에는 변경한 사각형을 알리거나 `cairo_surface_mark_dirty()`로 전체 표면이 바뀌었다고 알려주세요. 읽기만 했다면 생략합니다.

`cairo_get_target()`은 빌린 표면을 반환합니다. `cairo_image_surface_create_for_data()`에 전달한 버퍼는 호출자가 표면을 사용하는 동안 유지해주세요. `cairo_surface_map_to_image()`로 얻은 이미지는 `cairo_surface_unmap_image()`로 반납해주세요.

**Returns**

반환값이 없습니다. `cairo_surface_status()`로 상태를 확인해주세요.

**Classification**

이미지 버퍼 접근. 같은 버퍼에 동시에 접근하면 호출자가 동기화해야 합니다.

**See also**

[`cairo_surface_write_to_png`](#cairo_surface_write_to_png) · [Examples](#examples)

## cairo_surface_write_to_png

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

// AppGl
static cairo_status_t writePng(cairo_surface_t* surface, const char* filename);
static cairo_surface_t* readPng(const char* filename);

cairo_status_t cairo_surface_write_to_png(cairo_surface_t* surface, const char* filename);
cairo_status_t cairo_surface_write_to_png_stream(cairo_surface_t* surface, cairo_write_func_t write_func, void* closure);
cairo_surface_t* cairo_image_surface_create_from_png(const char* filename);
cairo_surface_t* cairo_image_surface_create_from_png_stream(cairo_read_func_t read_func, void* closure);
```

**Arguments**

- `surface` — PNG로 저장할 표면입니다.
- `filename` — 널 문자로 끝나는 UTF-8 경로입니다.
- `write_func`, `read_func` — 요청한 바이트 수를 모두 처리하는 콜백입니다.
- `closure` — 호출이 끝날 때까지 유효한 콜백 인자입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

앱에서 UTF-8 경로로 PNG를 다룰 때는 [`AppGl::writePng()`와 `AppGl::readPng()`](../../../../appcommon/appgl.cpp)를 사용할 수 있습니다. Windows에서는 UTF-8 경로를 변환해 `_wfopen()`으로 파일을 열고 Cairo의 스트림 함수를 사용합니다. 쓰기는 파일을 닫는 중에 생긴 오류도 보고합니다. Linux에서는 유효한 경로를 Cairo 파일 함수에 전달합니다.

메모리나 소켓으로 직접 주고받을 때는 스트림 함수를 사용합니다. 콜백은 요청한 바이트를 모두 처리하면 `CAIRO_STATUS_SUCCESS`를, 실패하면 `CAIRO_STATUS_WRITE_ERROR`나 `CAIRO_STATUS_READ_ERROR`를 반환합니다. 콜백 밖으로 C++ 예외가 전파되지 않도록 처리해주세요.

**Returns**

저장 함수는 `CAIRO_STATUS_SUCCESS` 또는 오류 코드를 반환합니다. 읽기 함수는 호출자가 소유하는 표면을 반환합니다. `cairo_surface_status()`로 읽기 성공 여부를 확인하고 오류 표면도 `cairo_surface_destroy()`로 해제해주세요.

**Classification**

동기 PNG 입출력.

**See also**

[`cairo_surface_flush`](#cairo_surface_flush) · [ExIconv](ExIconv.md) · [Examples](#examples)

## cairo_scaled_font_text_to_glyphs

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

cairo_status_t cairo_scaled_font_text_to_glyphs(cairo_scaled_font_t* scaled_font, float64 x, float64 y,
        const char* utf8, int32 utf8_len, cairo_glyph_t** glyphs, int32* num_glyphs,
        cairo_text_cluster_t** clusters, int32* num_clusters, cairo_text_cluster_flags_t* cluster_flags);
```

**Arguments**

- `scaled_font`, `x`, `y` — 크기와 변환이 적용된 글꼴과 텍스트 시작 좌표입니다.
- `utf8`, `utf8_len` — UTF-8 문자열과 바이트 수입니다. 널 문자로 끝나는 문자열에는 `-1`을 사용할 수 있습니다.
- `glyphs`, `num_glyphs` — 글리프 배열과 개수를 받습니다.
- `clusters`, `num_clusters`, `cluster_flags` — 입력 바이트와 글리프의 대응 정보, 항목 수와 글리프 진행 방향을 받습니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

글리프만 필요하면 클러스터 출력 인자 세 개에 모두 `nullptr`를 전달합니다. Cairo에서 배열을 할당하도록 하려면 배열 포인터를 `nullptr`로, 개수를 0으로 초기화한 뒤 각각의 주소를 넘겨주세요. 할당받은 배열은 `cairo_glyph_free()`와 `cairo_text_cluster_free()`로 해제해주세요.

**Returns**

성공하면 `CAIRO_STATUS_SUCCESS`를 반환합니다. 유효하지 않은 UTF-8을 전달하면 `CAIRO_STATUS_INVALID_STRING`을 반환합니다.

**Classification**

글리프 변환. 한글 편집의 커서 경계는 [`exGraphemeBoundaries()`](ExTextLayout.md#exgraphemeboundaries)로 계산해주세요.

**See also**

[ExTextLayout](ExTextLayout.md#shape) · [ExIconv](ExIconv.md#exvalidutf8) · [Examples](#examples)

## Examples

현재 점을 유지하면서 같은 기준선에 표시 기호와 레이블을 그립니다. `drawLabel()`을 호출하기 전에 글꼴, 크기와 소스를 설정합니다.

```cpp
#include <exglfont.h>

void drawLabel(ExglCtx& gc, const char* text, const ExglGlyph& marker) {
    gc.blitGlyph(marker, 4., 20.);
    gc.drawText(text, 16., 20.);
}
```

점의 가로 좌표가 1일 때 10만큼 이동한 뒤 두 배로 확대하면 22가 됩니다. 컨텍스트에서 이동 행렬을 설정한 뒤 확대 행렬을 합성하면 확대가 먼저 적용되어 12가 됩니다.

```cpp
#include <exgl.h>
#include <cassert>

void checkMatrix()
{
    const auto move = ExglMatrix::translation(10., 0.);
    const auto zoom = ExglMatrix::scaling(2., 2.);
    double x = 1., y = 0.;
    move.then(zoom).transformPoint(x, y);
    assert(x == 22.);

    ExglCtx gc;
    gc.setMatrix(move);
    gc.transform(zoom);
    x = 1.;
    gc.userToDevice(x, y);
    assert(x == 12.);
    gc.deviceToUser(x, y);
    assert(x == 1.);
}
```

![8 × 6 표시가 이동하면 이전 위치와 새 위치를 합쳐 변경 영역으로 사용합니다.](img/ExRender.svg)

[ExRender 예제](ExRender.md#examples)의 두 사각형을 변경 영역으로 지정합니다. 흰색으로 덮어 이전 표시를 지우고 새 위치에 청록색 사각형을 그립니다. 마지막으로 왼쪽 위 한 픽셀을 검은색으로 직접 바꿉니다.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <cstring>

int main() {
    ExCanvas canvas;
    if (!canvas.init(800, 480)) return 1;
    {
        AppGl gl(&canvas, nullptr);
        cairo_set_source_rgb(gl, 1., 1., 1.);
        cairo_paint(gl);
        cairo_set_source_rgb(gl, 1., 0., 0.);
        cairo_rectangle(gl, 10., 20., 8., 6.);
        cairo_fill(gl);
    }

    ExRegion damage(ExBox(10, 20, 18, 26));
    damage.combine(ExBox(300, 400, 308, 406));
    {
        AppGl gl(&canvas, &damage);
        cairo_set_source_rgb(gl.gc(), 1., 1., 1.);
        cairo_paint(gl.gc());
        gl.fill_rect_rgba(300., 400., 8., 6., AppGl::Color(0., 0.5, 0.5));
        if (cairo_status(gl) != CAIRO_STATUS_SUCCESS) return 2;
    }

    auto surface = AppGl::surface(canvas.fbo);
    cairo_surface_t* const image = surface.get();
    cairo_surface_flush(image);
    if (cairo_surface_status(image) != CAIRO_STATUS_SUCCESS ||
        cairo_image_surface_get_format(image) != CAIRO_FORMAT_ARGB32) return 3;
    uint8* const data = cairo_image_surface_get_data(image);
    const int32 stride = cairo_image_surface_get_stride(image);
    if (!data) return 4;
    const uint32 black = 0xff000000U;
    std::memcpy(data + 400 * stride + 300 * sizeof(black), &black, sizeof(black));
    cairo_surface_mark_dirty_rectangle(image, 300, 400, 1, 1);
    return cairo_surface_write_to_png(image, "marker.png") == CAIRO_STATUS_SUCCESS ? 0 : 5;
}
```

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=AppGl`로 설정해주세요. 성공하면 0을 반환하고 실행 디렉터리에 `marker.png`를 만듭니다. `(10, 20)`은 흰색, `(300, 400)`은 검은색, `(301, 400)`은 청록색입니다.

다음 콜백은 어두운 패널에 주황색 호와 백분율을 그립니다. 문자열을 한 번 측정해 최소 폭과 가운데 정렬 위치를 구합니다. 최소 폭에는 좌우 여백 12픽셀씩을 더합니다. `Face::initFtLib()` 다음에 `AppGl::Face face{};`와 `face.load(dir, "NanumGothic.ttf")`로 글꼴을 준비해주세요. 성공하면 `ExDrawFunc(drawGauge, face.crf)`를 사용합니다.

글꼴을 쓰는 `ExWindow`를 정리한 뒤에는 `face.destroy()`를 호출해주세요. 불러오기에 실패한 경우에도 `Face::finiFtLib()`으로 초기화 호출과 짝을 맞춥니다.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <exgltypes.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

void drawGauge(cairo_font_face_t* font, ExCanvas* canvas,
               const ExWgtRes* widget, const ExRegion* damage) {
    if (!font) return;
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    const AppGl::Rect rect(widget->calcRect());
    AppGl::Color bg;
    bg.setv(0x2D3440U);
    gl.fill_rect_rgba(rect, bg);

    const int value = std::clamp(widget->value, 0, 100);
    char text[8];
    std::snprintf(text, sizeof(text), "%d%%", value);
    gl.set_font(font, 18.);
    const auto metrics = gl.textMetrics(text);
    if (rect.w < std::ceil(metrics.width) + 24. || rect.h < 28.) return gl.restoreDraw();
    const double radius = std::min(rect.w, rect.h) / 2. - 4.;
    constexpr double pi = 3.141592653589793;
    cairo_arc(gl, rect.x + rect.w / 2., rect.y + rect.h / 2., radius,
           -pi / 2., -pi / 2. + 2. * pi * value / 100.);
    cairo_set_line_width(gl, 4.);
    cairo_set_source_rgb(gl, .9, .5, .1);
    cairo_stroke(gl);
    const auto at = ExglText::align(metrics, rect);
    exDrawText(gl, text, AppGl::Color(1., 1., 1.), at);
    gl.restoreDraw();
}
```

다음 함수는 기존 EXGL 컨텍스트의 소스를 빨간색에서 파란색으로 변하는 그라데이션으로 설정합니다.

```cpp
#include <exgl.h>

void setGradient(ExglCtx* gc)
{
    if (!gc) return;
    ExglPattern pattern(0., 0., 100., 0.);
    pattern.addColorStop(0., 1., 0., 0.);
    pattern.addColorStop(1., 0., 0., 1.);
    gc->setSource(pattern);
}
```

[cairo.cpp](../../../../libex2/exux/tests/cairo.cpp) · [페이지 처음](#appgl-클래스) · [API 색인](README.md)
