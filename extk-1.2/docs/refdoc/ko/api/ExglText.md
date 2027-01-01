# ExglText 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExglText.md)

문자열과 글꼴의 측정값으로 사각형 안에서 기준선 시작점을 계산합니다. [`ExglCtx::Text`](AppGl.md#exglctx)는 `ExglText`의 별칭입니다. 한 줄을 배치해 글자별 위치를 구하거나 선택 영역을 표시하려면 [ExTextLayout](ExTextLayout.md#shape)을 사용합니다.

[libex2/exgl/exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [libex2/exgl/exgl.h](../../../../libex2/exgl/exgl.h)

[`ExglFontExtents`](#exglfontextents) · [`ExglTextExtents`](#exgltextextents) · [`ExglTextMetrics`](#exgltextmetrics) · [`align`](#align)

## ExglFontExtents

**Synopsis**

```cpp
#include <exgl.h>

struct ExglFontExtents {
    double ascent, descent, height, max_x_advance, max_y_advance;
};

ExglFontExtents ExglCtx::fontExtents() const noexcept;
```

**Arguments**

현재 컨텍스트에 설정된 글꼴과 크기를 사용합니다.

**Library**

`libex2` · [exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h)

**Description**

`ascent`와 `descent`는 기준선 위와 아래의 길이이고 `height`는 줄 높이입니다. `max_x_advance`와 `max_y_advance`는 글리프 하나의 가로와 세로 최대 이동량입니다.

**Returns**

글꼴 측정값을 `ExglFontExtents` 값으로 반환합니다.

**Classification**

EXGL 그리기 컨텍스트에서 사용합니다.

**See also**

[`ExglTextExtents`](#exgltextextents) · [`ExglTextMetrics::from()`](#exgltextmetrics) · [예제](#examples)

## ExglTextExtents

**Synopsis**

```cpp
#include <exgl.h>

struct ExglTextExtents {
    double x_bearing, y_bearing, width, height, x_advance, y_advance;
};

ExglTextExtents ExglCtx::textExtents(const char* text) const noexcept;
```

**Arguments**

`text`는 널로 끝나는 UTF-8 문자열입니다.

**Library**

`libex2` · [exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h)

**Description**

`x_bearing`과 `y_bearing`은 기준선 시작점에서 잉크 영역의 왼쪽 위까지의 거리이고 `width`와 `height`는 그 영역의 폭과 높이입니다. `x_advance`와 `y_advance`는 다음 문자열의 시작점까지 이동할 거리입니다. 예를 들어 끝에 공백을 추가하면 잉크 폭은 그대로여도 이동량이 늘어날 수 있습니다.

**Returns**

문자열 측정값을 `ExglTextExtents` 값으로 반환합니다.

**Classification**

EXGL 그리기 컨텍스트에서 사용합니다.

**See also**

[`ExglFontExtents`](#exglfontextents) · [`ExglTextMetrics::from()`](#exgltextmetrics) · [예제](#examples)

## ExglTextMetrics

**Synopsis**

```cpp
#include <exgltypes.h>

struct ExglTextMetrics {
    float64 xBearing, width, height, descent;

    template<class FontExtents, class TextExtents>
    static ExglTextMetrics from(const FontExtents& fe, const TextExtents& te) noexcept;
};
```

**Arguments**

`fe`와 `te`는 같은 글꼴과 크기로 구한 글꼴 측정값과 문자열 측정값입니다. EXGL에서는 `ExglFontExtents`와 `ExglTextExtents`를, Cairo에서는 `cairo_font_extents_t`와 `cairo_text_extents_t`를 사용합니다.

**Library**

`libex2` · `<exgltypes.h>`

**Description**

`xBearing`은 기준선 시작점에서 잉크의 왼쪽 끝까지의 가로 거리입니다. 음수일 수도 있습니다. `width`는 정렬할 폭, `height`와 `descent`는 글꼴 높이와 기준선 아래 길이입니다. [`textMetrics()`](AppGl.md#textmetrics)는 잉크 폭을 사용합니다. [`ExTextLayout::align()`](ExTextLayout.md#align)은 `xBearing`을 0으로 두고 전체 이동 폭을 사용합니다.

**Returns**

`from()`은 `te.x_bearing`, `te.width`, `fe.height`, `fe.descent`를 순서대로 담은 `ExglTextMetrics`를 반환합니다.

**Classification**

측정값 변환. 그리기 컨텍스트 없이 사용할 수 있습니다.

**See also**

[`textMetrics`](AppGl.md#textmetrics) · [`align`](#align) · [예제](#examples)

## align

**Synopsis**

```cpp
#include <exgltypes.h>

static constexpr uint32 Left    = (1U << 0);
static constexpr uint32 Right   = (2U << 0);
static constexpr uint32 Center  = (0U << 0);
static constexpr uint32 Top     = (1U << 2);
static constexpr uint32 Bottom  = (2U << 2);
static constexpr uint32 VCenter = (0U << 2);

static ExglPoint align(const ExglTextMetrics& m, const ExglRect& r,
                       uint32 flags = 0U) noexcept;
```

**Arguments**

- `m`은 이미 구한 [측정값](#exgltextmetrics)입니다.
- `r`은 정렬할 사각형입니다.
- `flags`는 가로 정렬 상수 `ExglText::Left`, `ExglText::Center`, `ExglText::Right` 중 하나와 세로 정렬 상수 `ExglText::Top`, `ExglText::VCenter`, `ExglText::Bottom` 중 하나를 비트 OR로 조합한 값입니다. 기본값 0은 가로와 세로 모두 가운데입니다.

**Library**

`libex2` · `<exgltypes.h>`

**Description**

정적 인라인 함수 `ExglText::align()`은 `xBearing`과 `width`로 가로 위치를 계산하고 `height`와 `descent`로 세로 위치를 계산합니다. 문자열을 정렬할 때는 [`gl.textMetrics(text)`](AppGl.md#textmetrics)로 측정값을 구합니다. 같은 문구를 같은 글꼴과 크기, 배율로 다시 그릴 때는 측정값을 재사용할 수 있습니다.

**Returns**

[`exDrawText()`](AppGl.md#exdrawtext)에 전달할 기준선 시작점을 반환합니다.

**Classification**

그리기 컨텍스트 없이 호출할 수 있습니다.

**See also**

[`ExglTextMetrics`](#exgltextmetrics) · [`textMetrics`](AppGl.md#textmetrics) · [`ExTextLayout::align`](ExTextLayout.md#align) · [예제](#examples)

## Examples

### 측정값으로 기준선 시작점 구하기

폭 100, 높이 40인 사각형에 문구를 가운데 정렬합니다. 잉크가 시작점보다 오른쪽으로 2만큼 떨어져 있으므로 기준선은 `(34, 29)`에서 시작하고 잉크의 왼쪽 끝은 `x = 36`입니다. 같은 측정값으로 오른쪽 아래에 정렬하면 기준선은 `(60, 41)`에서 시작합니다.

```cpp
#include <exgl.h>
#include <cassert>

int main() {
    const ExglFontExtents fe{12., 4., 16., 16., 0.};
    const ExglTextExtents te{2., -12., 48., 16., 52., 0.};
    const auto metrics = ExglTextMetrics::from(fe, te);
    const ExglRect rc(10., 5., 100., 40.);
    const auto at = ExglText::align(metrics, rc);
    assert(at.x == 34. && at.y == 29.);

    const auto corner = ExglText::align(metrics, rc, ExglText::Right | ExglText::Bottom);
    assert(corner.x == 60. && corner.y == 41.);
}
```

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExglText`로 설정하면 됩니다.

### 한 번 측정한 문구를 두 번 그리기

글꼴과 크기를 지정한 뒤 호출해주세요. 제목을 한 번 측정한 뒤 기준선 시작점에서 오른쪽 아래로 1픽셀씩 옮겨 그림자를 그리고 원래 위치에 본문을 그립니다. `libex2`만으로 실행할 수 있습니다.

```cpp
#include <exgl.h>

void drawTitle(ExglCtx& gl, const char* title, const ExglRect& rc) {
    const auto metrics = gl.textMetrics(title);
    const auto at = ExglText::align(metrics, rc, ExglText::Right);
    const ExglPoint shadow(at.x + 1., at.y + 1.);
    exDrawText(gl, title, ExglCtx::Color(0.), shadow);
    exDrawText(gl, title, ExglCtx::Color(1.), at);
}
```

[페이지 처음](#exgltext-구조체) · [API 색인](README.md)
