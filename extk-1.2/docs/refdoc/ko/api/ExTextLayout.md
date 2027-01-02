# ExTextLayout 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTextLayout.md)

완성형 `한`과 분해형 `한`을 같은 폭으로 그리면서도 원문의 UTF-8 바이트 위치를 유지합니다. 한 줄에서는 `ExTextLayout`으로 글자 위치를 구하고, 여러 줄이나 양방향 문단에서는 [`ExTextLayout::Block`](#block)으로 줄바꿈, 커서와 선택 영역을 계산합니다.

`<extextlayout.h>`는 한 줄을 배치하는 `ExTextLayout` 클래스와 글자 경계 및 NFC 함수를 선언합니다. 측정값으로 기준선 시작점을 구하려면 [`ExglText::align()`](ExglText.md#align)을 사용합니다.

[libex2/exux/extextlayout.h](../../../../libex2/exux/extextlayout.h) · [libex2/exux/extextlayout.cpp](../../../../libex2/exux/extextlayout.cpp) · [libex2/exux/extextblock.cpp](../../../../libex2/exux/extextblock.cpp) · [libex2/exux/excore.cpp](../../../../libex2/exux/excore.cpp)

[`exGraphemeBoundaries`](#exgraphemeboundaries) · [`exNormalizeNfc`](#exnormalizenfc) · [`shape`](#shape) · [`xAt`](#xat) · [`align`](#align) · [`draw`](#draw) · [`Block`](#block) · [`hitTest`](#hittest)

## exGraphemeBoundaries

**Synopsis**

```cpp
#include <extextlayout.h>

std::vector<size_t> exGraphemeBoundaries(std::string_view text);
size_t exPrevGrapheme(std::string_view text, size_t pos) noexcept;
size_t exNextGrapheme(std::string_view text, size_t pos) noexcept;
int32 exGraphemeCells(std::string_view cluster) noexcept;
```

**Arguments**

`text`에는 UTF-8 원문을, `pos`에는 0부터 세는 바이트 위치를 전달해주세요. `cluster`에는 글자 경계 사이의 한 묶음만 전달해주세요. 입력 길이는 `INT32_MAX` 바이트까지입니다.

**Library**

`libexux` → `libex2`

**Description**

ICU로 글자 경계를 구합니다. 같은 스레드에서 분석기를 재사용할 때는 이전 원문과의 연결을 끊습니다. 예를 들어 `한`과 `한`은 각각 한 번에 삭제되지만 호환 자모 `ㅎㅏㄴ`은 세 번에 나누어 삭제됩니다. CR과 LF가 이어진 줄바꿈도 한 번에 이동합니다. 유효한 텍스트에서 한 칸씩 이동할 때는 `exPrevGrapheme()`과 `exNextGrapheme()`을 사용해주세요. 같은 줄을 여러 번 조회할 때는 경계 목록을 저장해 재사용합니다.

| 입력 | UTF-8 바이트 경계 | 고정 폭으로 배치할 때의 칸 수 |
| --- | --- | --- |
| `한` | 0, 3 | 2 |
| `한` | 0, 9 | 2 |
| `ㅎㅏㄴ` | 0, 3, 6, 9 | 2 + 2 + 2 |
| `ﾡ` (반각 한글 기역, U+FFA1) | 0, 3 | 2 |

**Returns**

경계 목록은 양 끝을 포함합니다. 빈 문자열이면 `{0}`, 잘못된 UTF-8이거나 ICU 처리에 실패하면 빈 벡터를 반환합니다. 이동 함수는 문자열 양 끝에서 멈추며 ICU 초기화에 실패하면 현재 위치를 유지합니다. `exGraphemeCells()`는 한글, 전각 문자, 이모지에는 2칸을, 일반 영문에는 1칸을 배정합니다.

**Classification**

문자열 처리 함수입니다. 호출하는 동안 입력을 유지해주세요.

**See also**

[`exValidUtf8`](ExIconv.md#exvalidutf8) · [`ExTextField`](ExTextField.md) · [예제](#examples)

## exNormalizeNfc

**Synopsis**

```cpp
#include <extextlayout.h>

bool exNormalizeNfc(std::string_view text, std::string& out);
```

**Arguments**

`text`는 UTF-8 입력이며 `out`은 호출자가 소유하는 결과입니다. 같은 문자열을 두 인자에 사용할 수 있습니다.

**Library**

`libexux` → `libex2`

**Description**

비교나 검색을 위해 NFC 형식으로 변환합니다. `한`은 `한`으로 바뀌고 `ㅎㅏㄴ`은 그대로 유지됩니다. 검색 결과로 이동할 때는 원문과 변환본에서 같은 순서의 글자 경계를 찾아 바이트 위치를 구해주세요. 파일 경로와 저장할 원문은 그대로 유지해주세요.

문자열 중간의 NUL 뒤에 오는 글자도 변환합니다. `U+0344`는 `U+0308 U+0301`로 변환되므로 결과가 입력보다 길어질 수 있습니다.

**Returns**

성공하면 `true`를 반환합니다. 입력이 올바른 UTF-8이 아니거나 입력 길이가 `INT32_MAX`바이트를 넘거나 ICU 오류가 발생하면 `out`을 그대로 두고 `false`를 반환합니다.

**Classification**

문자열 처리 함수입니다. 호출하는 동안 입력을 유지해주세요.

**See also**

[`exGraphemeBoundaries`](#exgraphemeboundaries) · [`extkbldr`](../app/extkbldr.md) · [예제](#examples)

## shape

**Synopsis**

```cpp
#include <extextlayout.h>

bool shape(ExglCtx* gc, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
```

**Arguments**

`gc`에 먼저 글꼴과 크기를 설정해주세요. `text`는 왼쪽에서 오른쪽으로 읽는 한 줄입니다. 글꼴 크기는 유한한 양수로 지정하고 FreeType 글꼴에는 최대 4096을 사용합니다. `tabWidth`와 `cellWidth`에는 EXGL 사용자 좌표 단위의 유한한 값을 전달합니다.

**Library**

`libexux` → `libex2`

**Description**

ICU로 원문의 UTF-8 글자 경계를 구하고 표시용 문자열을 글자별로 NFC 정규화합니다. 한 글자의 바이트 수가 바뀌거나 여러 글자가 합자 하나로 표시돼도 커서는 원문의 글자 경계를 따라 이동합니다. 한글 자모나 결합 부호가 한 글자를 이루면 그 안에 커서를 두지 않습니다.

지원하는 FreeType 글꼴은 `libexux` 내부의 [HanShape](../../../../libex2/exux/exhanshape.cpp)로 배치합니다. 현대 한글, 라틴 문자와 숫자를 왼쪽에서 오른쪽으로 배치하며 EXGL은 선택한 글꼴의 글리프 번호와 위치로 그립니다. 한 글자를 표시할 수 없으면 같은 저장소에서 기본 글꼴과 [추가 대체 글꼴](ExRes.md#setfallbackfonts)을 순서대로 확인해 그 글자 전체를 지원하는 첫 번째 글꼴을 사용합니다. EXGL 글꼴 팩과 HanShape가 지원하지 않는 글꼴은 유니코드 코드 포인트로 조회합니다.

`cellWidth`가 양수이면 각 칸의 너비를 그 값으로 고정하고 HanShape의 커닝(`kern`)과 합자 기능 `liga`, `clig`를 끕니다. `tabWidth`가 0 이하이면 탭 간격은 고정 폭일 때 네 칸, 그 밖에는 공백 네 개의 이동 폭입니다. 기본 탭 간격은 사용자 좌표로 최소 1입니다. 개행을 포함한 텍스트, 자동 줄바꿈이나 양방향 문단에는 [`Block::layout()`](#block)을 사용합니다. [appdemo2](../../../../appdemo2/src/view/drawing.cpp)는 `CONF_CAIRO=n`에서 `ExTextLayout`을 사용하고 기본값 `y`에서는 같은 배치 모듈의 결과를 Cairo로 그립니다.

[기본 글꼴 조회](ExRes.md#font)나 `shape()`가 성공해도 입력한 글자가 모두 표시된다는 보장은 없습니다. EXGL 비트맵 팩은 그리기 전에 `exglHasGlyphs()`로 필요한 글자가 들어 있는지 확인합니다.

**Returns**

배치에 성공하면 빈 줄이라도 `true`를 반환합니다. 입력이 잘못됐거나 글꼴을 처리하다가 오류가 발생하면 `false`를 반환합니다. 이전 배치 결과는 호출할 때마다 지웁니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`xAt`](#xat) · [`align`](#align) · [`draw`](#draw) · [예제](#examples)

## xAt

**Synopsis**

```cpp
#include <extextlayout.h>

float64 width() const noexcept;
float64 xAt(size_t byte) const noexcept;
float64 xAfter(size_t byte) const noexcept;
size_t byteAt(float64 x) const noexcept;
```

**Arguments**

`byte`는 원문에서의 UTF-8 바이트 위치입니다. `x`는 줄 시작점으로부터의 가로 거리입니다.

**Library**

`libexux` → `libex2`

**Description**

`shape()`의 결과를 사용합니다. 선택의 양 끝에 `xAt()`을 적용하면 선택 영역의 왼쪽과 오른쪽 위치를 구할 수 있습니다. 클릭 위치는 그린 줄의 시작 좌표를 뺀 뒤 `byteAt()`에 전달해주세요.

`byteAt()`은 서로 다른 두 경계 좌표의 중간을 클릭하면 오른쪽 경계를 선택합니다. 폭이 0인 글자 때문에 여러 경계가 같은 좌표에 있으면 그 좌표에서 첫 번째 경계를 반환합니다. `shape()`가 실패한 뒤에는 이전 위치를 재사용하지 않으므로 `width()`, `xAt()`, `xAfter()`, `byteAt()`은 모두 0을 반환합니다.

**Returns**

`width()`는 전체 이동 폭을, `xAt()`은 주어진 위치 또는 그 앞의 가장 가까운 글자 경계의 좌표를 반환합니다. `xAfter()`는 주어진 위치 또는 그 뒤의 가장 가까운 경계 좌표를 반환합니다. 두 함수 모두 경계에 정확히 놓인 위치는 그대로 사용합니다. `byteAt()`은 가장 가까운 글자 경계의 바이트 위치를 반환합니다. 빈 줄에서는 모두 0을 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`shape`](#shape) · [`exGraphemeBoundaries`](#exgraphemeboundaries) · [예제](#examples)

## align

**Synopsis**

```cpp
#include <extextlayout.h>

ExglPoint align(ExglCtx* gc, const ExglRect& rc, uint32 flags = 0U) const;
```

**Arguments**

- `gc`는 [`shape()`](#shape)와 같은 글꼴과 크기를 사용하는 EXGL 컨텍스트입니다.
- `rc`는 한 줄을 정렬할 사각형입니다.
- `flags`는 [`ExglText`의 가로·세로 정렬 상수](ExglText.md#align)를 비트 OR로 조합한 값입니다. 기본값 0은 가로와 세로 모두 가운데입니다.

**Library**

`libexux` → `libex2`

**Description**

`shape()`에서 구한 전체 이동 폭 [`width()`](#xat)과 `gc`에서 읽은 글꼴 높이와 기준선 아래 길이를 [`ExglText::align()`](ExglText.md#align)에 전달합니다. `xBearing`은 0으로 둡니다. 이동 폭에는 탭과 고정 폭 셀, 앞뒤 공백도 포함되므로 잉크 폭으로 정렬한 결과와 시작점이 다를 수 있습니다.

**Returns**

그리지 않고 [`draw()`](#draw)에 사용할 기준선 시작점을 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`shape`](#shape) · [`width`](#xat) · [`draw`](#draw) · [`ExglTextMetrics`](ExglText.md#exgltextmetrics) · [예제](#examples)

## draw

**Synopsis**

```cpp
#include <extextlayout.h>

void draw(ExglCtx* gc, float64 x, float64 baseline) const;
```

**Arguments**

`gc`는 [`shape()`](#shape)와 같은 글꼴과 크기를 사용하는 EXGL 컨텍스트입니다. `x`와 `baseline`은 기준선 시작점의 가로와 세로 좌표입니다.

**Library**

`libexux` → `libex2`

**Description**

그릴 색을 지정한 뒤 배치한 글리프를 한 줄로 그립니다. 사각형 안에 정렬하려면 [`align()`](#align)이 반환한 `x`와 `y`를 각각 `x`와 `baseline`에 전달해주세요.

**Returns**

반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`shape`](#shape) · [`align`](#align) · [`ExTextField`](ExTextField.md) · [예제](#examples)

## Block

**Synopsis**

```cpp
#include <extextlayout.h>

class ExTextLayout::Block {
public:
    enum class Wrap { NoWrap, Unicode, PreferSpaces };
    enum class Direction { Auto, Ltr, Rtl };
    struct Options {
        Wrap wrap = Wrap::PreferSpaces;
        Direction direction = Direction::Auto;
        uint32 align = ExglText::Left | ExglText::Top;
        float64 lineGap = 0., paragraphGap = 0., firstLineIndent = 0.;
        float64 tabWidth = 0., cellWidth = 0.;
    };
    struct Line {
        size_t start, end, next;
        float64 x, y, width, height, baseline;
        bool rtl;
    };
    struct Style {
        size_t start, end;
        uint32 color;
    };

    bool layout(ExglCtx* gc, std::string_view text, const ExglRect& box, const Options& options);
    size_t lineCount() const noexcept;
    const Line& line(size_t index) const;
    float64 width() const noexcept;
    float64 height() const noexcept;
    void draw(ExglCtx* gc, float64 dx = 0., float64 dy = 0.,
              const std::vector<Style>& styles = {}) const;
};
```

**Arguments**

`ExTextLayout::Block`의 선언입니다. `gc`에는 [`shape()`](#shape)와 같은 조건으로 글꼴을 설정합니다. `text`에는 UTF-8 원문을, `box`에는 유한한 좌표와 0 이상의 너비와 높이를 지정합니다. `index`는 0부터 세는 표시 줄 번호입니다. `dx`와 `dy`는 그릴 때만 더하는 이동 거리입니다.

`styles`를 생략하면 전체 문단에 현재 그리기 소스를 사용합니다. `styles`에는 겹치지 않는 원문 UTF-8 바이트 범위 `[start, end)`를 시작 위치 순으로 전달합니다. `color`에는 알파를 곱하기 전의 `0xAARRGGBB` 값을 지정합니다. 글자색을 적용할 때 [`ExImage::premultiplyArgb()`](ExImage.md#premultiplyargb)가 한 번 변환합니다.

**Library**

`libexux` → `libex2`

**Description**

| `Options` 필드 | 기본값과 동작 |
| --- | --- |
| `wrap` | 기본값 `PreferSpaces`는 줄바꿈이 가능한 공백, 탭, 전각 공백 뒤를 우선합니다. `Unicode`는 ICU가 허용한 위치를 사용합니다. `NoWrap`은 명시한 개행에서만 줄을 바꿉니다. |
| `direction` | 기본값 `Auto`는 문단별로 기본 방향을 결정합니다. `Ltr`과 `Rtl`은 각각 왼쪽과 오른쪽에서 문단을 시작하는 방향을 지정합니다. |
| `align` | 기본값은 `ExglText::Left \| ExglText::Top`입니다. 각 줄을 가로로 정렬하고 문단 전체를 세로로 정렬합니다. 좌우 정렬은 문단 방향이 바뀌어도 같은 쪽을 가리킵니다. |
| `lineGap`, `paragraphGap`, `firstLineIndent` | 각각 줄 사이의 간격, 문단 사이에 추가하는 간격, 문단 시작 쪽에서 첫 줄을 들여쓸 거리입니다. 0 이상의 유한한 값이며 기본값은 0입니다. |
| `tabWidth`, `cellWidth` | [`shape()`](#shape)와 같은 단위와 기본값을 사용합니다. 각 표시 줄의 원점을 기준으로 탭을 계산합니다. |

CRLF는 한 번만 개행합니다. CR, LF, NEL, U+2029는 문단을 나누고 U+2028은 문단 안에서 줄만 바꿉니다. 빈 문자열도 한 줄을 차지하며 마지막 개행 뒤의 빈 줄도 높이에 포함합니다. 자동 줄바꿈을 켜면 예상 폭으로 후보를 고른 뒤 확정한 줄을 다시 배치해 커닝과 연결형에 따른 폭 변화를 반영합니다. 긴 어절은 글자 경계에서 나눕니다. 글자 하나나 줄바꿈 금지 공백으로 이어진 구간이 영역보다 넓으면 영역을 넘을 수 있습니다.

ICU가 문단의 방향을 먼저 결정한 뒤 각 줄에서 방향별 표시 순서를 구합니다. [HanShape](../../../../libex2/exux/exhanshape.cpp)는 오른쪽에서 왼쪽으로 읽는 구간에서 괄호 반전, 히브리어 결합 부호, 아랍어 연결형과 글꼴이 제공하는 합자를 처리합니다. 글꼴의 문자 범위와 OpenType 표에 따라 결과가 달라집니다. 히브리어나 아랍어에는 해당 문자를 지원하는 글꼴을 별도로 등록합니다. Linux에서 DejaVu Sans로 히브리어와 아랍어를, Noto Sans Arabic으로 아랍어 연결형을 확인했습니다.

`layout()`은 원문, 글꼴과 크기, 글꼴 등록 상태, 영역과 옵션이 같으면 배치 결과를 재사용합니다. `draw()`는 배치할 때와 같은 글꼴과 크기를 선택한 뒤 호출합니다. `box`는 줄 수를 제한하거나 클립을 추가하지 않습니다. 위젯에서 필요한 영역만 그리도록 클립을 설정해주세요.

구문 강조는 줄을 토큰별로 나누지 않고 `draw()`에 색상 범위를 전달합니다. 한 글자에 속한 결합 부호나 여러 글자가 합쳐진 합자에는 원문 첫 바이트의 색상을 적용합니다. 지정한 범위 밖에서는 기존 그리기 소스를 사용하고 출력 후에도 그 소스를 유지합니다. 색상이 바뀌어도 양방향 표시 순서와 커서 위치는 같습니다.

스크롤할 때는 배치 영역을 고정하고 `dx`와 `dy`만 바꿉니다. 평행 이동만 적용한 EXGL에서는 글리프가 글자 경계를 넘어가는 폭을 고려해 긴 줄에서 화면에 보일 수 있는 구간을 찾습니다. FreeType 글꼴은 작은 글리프의 마스크를 색상과 별도로 보관해 다시 사용합니다.

**Returns**

`layout()`은 성공하면 `true`를 반환합니다. 입력이나 글꼴이 유효하지 않거나 배치에 실패하면 이전 결과를 지우고 `false`를 반환합니다. `lineCount()`는 표시 줄 수, `width()`는 들여쓰기를 포함한 최대 줄 너비, `height()`는 간격을 포함한 전체 높이를 반환합니다. 배치 결과가 없으면 세 값 모두 0입니다. `draw()`는 반환값이 없습니다.

`line(index)`는 표시 줄의 상수 참조를 반환합니다. `index`가 `lineCount()` 이상이면 `std::out_of_range` 예외가 발생합니다. `[start, end)`는 원문에서 표시할 바이트 범위이고 `[end, next)`는 구분자 범위입니다. 자동 줄바꿈에서는 `end == next`가 기본입니다. 어절 사이의 공백 한 개가 줄에 들어가지 않으면 별도 줄을 만들지 않고 구분자로 처리합니다. `x`와 `y`는 줄의 왼쪽 위 좌표, `width`와 `height`는 줄 크기, `baseline`은 기준선의 y 좌표입니다. `rtl`은 문단의 기본 방향이 오른쪽에서 왼쪽인지 나타냅니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`hitTest`](#hittest) · [`ExRes::setFallbackFonts`](ExRes.md#setfallbackfonts) · [`ExLabel`](ExLabel.md) · [예제](#examples)

## hitTest

**Synopsis**

```cpp
#include <extextlayout.h>

// ExTextLayout::Block
struct Position {
    size_t byte = 0;
    bool trailing = false;
};

size_t lineAt(Position pos) const noexcept;
Position hitTest(float64 x, float64 y) const noexcept;
ExglRect caretRect(Position pos) const noexcept;
Position moveVisual(Position pos, int dir) const noexcept;
std::vector<ExglRect> selectionRects(size_t start, size_t end) const;
```

**Arguments**

`Position::byte`, `start`, `end`는 원문 UTF-8 바이트 위치입니다. `x`와 `y`는 배치한 영역의 좌표입니다. `draw()`에 이동 거리를 지정한 경우 클릭 좌표에서 그 거리를 빼주세요. `dir`은 음수면 왼쪽, 양수면 오른쪽입니다.

**Library**

`libexux` → `libex2`

**Description**

자동 줄바꿈이나 방향 전환 지점에서는 한 바이트 위치에 커서 좌표가 두 개 생길 수 있습니다. `trailing`이 `true`이면 앞 글자 끝에, `false`이면 뒤 글자 시작에 커서를 둡니다. 같은 위치를 다시 표시하려면 `hitTest()`가 반환한 두 필드를 함께 보관합니다.

**Returns**

`lineAt()`은 표시 줄 번호를, `hitTest()`는 클릭 위치에 가까운 글자 경계를, `caretRect()`는 커서 사각형을 반환합니다. `moveVisual()`은 화면 순서로 한 칸 이동한 위치를 반환하며 `dir`이 0이면 제자리에 머뭅니다. `selectionRects()`는 원문 선택 범위의 강조 영역을 반환합니다. 여러 줄이나 방향이 섞인 한 줄에서는 사각형이 여러 개일 수 있습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`Block`](#block) · [`ExTextField`](ExTextField.md) · [예제](#examples)

## Examples

### 한글 자모와 NFC 확인하기

`A한B`에서 분해형 한글은 9바이트를 차지합니다. 다음 예제는 바이트 경계, 반각 한글 자모의 칸 수, NUL 뒤의 조합과 정규화 후 길이가 늘어나는 문자를 확인합니다.

```cpp
#include <extextlayout.h>
#include <cassert>
#include <cstdio>

int main() {
    const std::string jamo = u8"\u1112\u1161\u11AB";
    const auto boundaries = exGraphemeBoundaries("A" + jamo + "B");
    assert((boundaries == std::vector<size_t>{0, 1, 10, 11}));
    assert(exGraphemeCells(u8"\uFFA1") == 2);

    const std::string prefix("A\0", 2);
    std::string nfc;
    if (!exNormalizeNfc(prefix + jamo, nfc)) return 1;
    assert(nfc == prefix + u8"\uD55C");
    if (!exNormalizeNfc(u8"\u0344", nfc)) return 1;
    assert(nfc == u8"\u0308\u0301");
    std::puts("UTF-8 and NFC checks passed");
}
```

Linux x86-64의 `extk-1.2/`에서 실행해주세요. X 서버 없이도 성공하면 `UTF-8 and NFC checks passed`가 표시됩니다.

```sh
(
    set -eu
    make -C libex2/exux CONF_X11=y target-ar
    work=$(mktemp -d)
    awk '/^## Examples$/ {examples=1}
         examples && /^```cpp$/ && ++n == 1 {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/ko/api/ExTextLayout.md > "$work/text.cpp"
    g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
        "$work/text.cpp" \
        out/dbg/libexux_x11_x64.a out/dbg/libex2_x11_x64.a \
        -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype \
        -licui18n -licuuc -licudata -o "$work/text"
    "$work/text"
)
```

### 여러 줄과 커서 위치 확인하기

나눔고딕을 사용해 `A B`와 `한`을 메모리 캔버스에 그립니다. 한 칸의 너비가 8이고 줄 너비가 16이므로 A와 공백이 첫째 줄에, B가 둘째 줄에, 개행 뒤의 한이 셋째 줄에 표시됩니다. B는 주황색으로, 한은 하늘색으로 그립니다. 바이트 위치 2에서 `trailing`을 바꾸면 첫째 줄 끝과 둘째 줄 시작을 구분할 수 있습니다.

```cpp
#include <exux2.h>
#include <cassert>
#include <cstdio>

int main() {
    auto fonts = ExRes::makeIsolated();
    std::string error;
    if (!fonts->loadFont("body", "appdemo/res/font/NanumGothic.ttf", error)) return 1;
    ExCanvas canvas;
    if (!canvas.init(80, 120)) return 1;
    ExglCtx gl(&canvas, nullptr);
    gl.set_font(fonts->font("body"), 16.);
    gl.set_source_rgb(1., 1., 1.);

    using Block = ExTextLayout::Block;
    Block block;
    Block::Options options;
    options.wrap = Block::Wrap::PreferSpaces;
    options.align = ExglText::Left | ExglText::VCenter;
    options.cellWidth = 8.;
    options.lineGap = 2.;
    options.paragraphGap = 4.;
    const ExglRect box(8, 0, 16, 120);
    if (!block.layout(gl.gc(), u8"A B\n\uD55C", box, options)) return 1;
    assert(block.lineCount() == 3);
    assert(block.lineAt({2, true}) == 0 && block.lineAt({2, false}) == 1);
    assert(block.line(1).end == 3 && block.line(1).next == 4);
    const auto caret = block.caretRect({2, false});
    assert(block.hitTest(caret.x, caret.y).byte == 2);
    const std::vector<Block::Style> styles{{2, 3, 0xffff8800U}, {4, 7, 0xff44ccffU}};
    block.draw(gl.gc(), 0., 0., styles);
    std::printf("%zu display lines\n", block.lineCount());
}
```

Linux x86-64의 `extk-1.2/`에서 위 명령을 실행할 때 `awk` 조건의 `++n == 1`을 `++n == 2`로 바꾸면 두 번째 예제를 추출합니다. 성공하면 `3 display lines`가 표시됩니다.

### 글리프 그리기

![A한B의 한을 구성하는 UTF-8 바이트는 완성형에서 1부터 4까지, 분해형에서 1부터 10까지의 경계 안에 있습니다.](img/ExTextLayout.svg)

위젯 그리기 콜백에서 글꼴과 색상을 지정한 뒤 호출해주세요. 분해된 자모 세 개를 한 글자로 배치한 뒤 사각형의 왼쪽 가운데에 그리고 글자 폭을 반환합니다.

```cpp
#include <extextlayout.h>

float64 drawSyllable(ExglCtx* gc, const ExglRect& rc) {
    ExTextLayout line;
    if (!line.shape(gc, u8"\u1112\u1161\u11AB")) return 0.;
    const auto p = line.align(gc, rc, ExglText::Left | ExglText::VCenter);
    line.draw(gc, p.x, p.y);
    return line.xAt(9);
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [페이지 처음](#extextlayout-클래스) · [API 색인](README.md)
