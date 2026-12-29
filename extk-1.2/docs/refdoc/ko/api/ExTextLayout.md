# ExTextLayout 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTextLayout.md)

완성형 `한`과 분해형 `한`을 같은 폭으로 그리면서도 원문의 UTF-8 바이트 위치를 유지합니다. 편집 경계, 글리프 위치, 선택 폭과 클릭 위치를 한 줄 단위로 계산합니다.

[libex2/exux/extextlayout.h](../../../../libex2/exux/extextlayout.h) · [libex2/exux/extextlayout.cpp](../../../../libex2/exux/extextlayout.cpp)

[`exGraphemeBoundaries`](#exgraphemeboundaries) · [`exNormalizeNfc`](#exnormalizenfc) · [`shape`](#shape) · [`xAt`](#xat) · [`draw`](#draw)

## exGraphemeBoundaries

**Synopsis**

```cpp
#include <exux2.h>

std::vector<size_t> exGraphemeBoundaries(std::string_view text);
size_t exPrevGrapheme(std::string_view text, size_t pos) noexcept;
size_t exNextGrapheme(std::string_view text, size_t pos) noexcept;
int32 exGraphemeCells(std::string_view cluster) noexcept;
```

**Arguments**

`text`에는 UTF-8 원문을, `pos`에는 0부터 세는 바이트 위치를 전달해주세요. `cluster`에는 글자 경계 사이의 한 묶음만 전달해주세요. 입력 길이는 `INT32_MAX` 바이트까지입니다.

**Library**

`libextk` → `libex2`

**Description**

ICU의 글자 경계를 사용합니다. 예를 들어 `한`과 `한`은 각각 한 번에 삭제되지만 호환 자모 `ㅎㅏㄴ`은 세 번에 나누어 삭제됩니다. CR과 LF가 이어진 줄바꿈도 한 번에 이동합니다. 유효한 텍스트에서 한 칸씩 이동할 때는 `exPrevGrapheme()`과 `exNextGrapheme()`을 사용해주세요. 같은 줄을 여러 번 조회할 때는 경계 목록을 저장해 재사용합니다.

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
#include <exux2.h>

bool exNormalizeNfc(std::string_view text, std::string& out);
```

**Arguments**

`text`는 UTF-8 입력이며 `out`은 호출자가 소유하는 결과입니다. 같은 문자열을 두 인자에 사용할 수 있습니다.

**Library**

`libextk` → `libex2`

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
#include <exux2.h>

bool shape(Exgl::Context* cr, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
```

**Arguments**

`cr`에 먼저 글꼴과 크기를 설정해주세요. `text`는 왼쪽에서 오른쪽으로 읽는 한 줄입니다. `tabWidth`와 `cellWidth`의 단위는 EXGL 사용자 좌표입니다.

**Library**

`libextk` → `libex2`

**Description**

ICU로 원문의 UTF-8 글자 경계를 찾고 각 글자를 NFC로 정규화합니다. EXGL은 글꼴 팩이나 FreeType 글꼴의 이동 폭을 사용합니다. `cellWidth`가 양수이면 각 칸의 너비를 그 값으로 고정합니다. `tabWidth`가 0 이하이면 탭 간격은 고정 폭일 때 네 칸, 그 밖에는 공백 네 개의 이동 폭입니다. 최소 간격은 사용자 좌표로 1입니다. 앱에서 Cairo로 글리프를 배치하는 방법은 [appdemo2](../../../../appdemo2/src/view/drawing.cpp)에서 확인하면 됩니다.

글꼴에 없는 문자를 다른 글꼴에서 자동으로 찾지 않습니다. 양방향 문단 처리와 자동 줄바꿈은 호출자가 담당합니다.

[기본 글꼴 조회](ExRes.md#font)나 `shape()`가 성공해도 입력한 글자가 모두 표시된다는 보장은 없습니다. EXGL 비트맵 팩은 그리기 전에 `exglHasGlyphs()`로 필요한 글자가 들어 있는지 확인합니다.

**Returns**

배치에 성공하면 빈 줄이라도 `true`를 반환합니다. 입력이 잘못됐거나 글꼴을 처리하다가 오류가 발생하면 `false`를 반환합니다. 이전 배치 결과는 호출할 때마다 지웁니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`xAt`](#xat) · [`draw`](#draw) · [예제](#examples)

## xAt

**Synopsis**

```cpp
#include <exux2.h>

float64 width() const noexcept;
float64 xAt(size_t byte) const noexcept;
size_t byteAt(float64 x) const noexcept;
```

**Arguments**

`byte`는 원문에서의 UTF-8 바이트 위치입니다. `x`는 줄 시작점으로부터의 가로 거리입니다.

**Library**

`libextk` → `libex2`

**Description**

`shape()`의 결과를 사용합니다. 선택의 양 끝에 `xAt()`을 적용하면 선택 영역의 왼쪽과 오른쪽 위치를 구할 수 있습니다. 클릭 위치는 그린 줄의 시작 좌표를 뺀 뒤 `byteAt()`에 전달해주세요.

`byteAt()`에서 두 경계까지의 거리가 정확히 같으면 오른쪽 경계를 선택합니다. `shape()`가 실패한 뒤에는 이전 위치를 재사용하지 않으므로 `width()`, `xAt()`, `byteAt()`은 모두 0을 반환합니다.

**Returns**

`width()`는 전체 이동 폭을, `xAt()`은 주어진 위치 또는 그 앞의 가장 가까운 글자 경계의 좌표를 반환합니다. `byteAt()`은 가장 가까운 글자 경계의 바이트 위치를 반환합니다. 빈 줄에서는 모두 0을 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`shape`](#shape) · [`exGraphemeBoundaries`](#exgraphemeboundaries) · [예제](#examples)

## draw

**Synopsis**

```cpp
#include <exux2.h>

Exgl::Point align(Exgl::Context* cr, const Exgl::Rect& rc, uint32 flags = 0U) const;
void draw(Exgl::Context* cr, float64 x, float64 baseline) const;
```

**Arguments**

`rc`는 정렬할 사각형입니다. `flags`에는 `Exgl::Left`와 `Exgl::VCenter` 등의 조합을 전달해주세요. `x`와 `baseline`은 줄의 시작점과 기준선입니다.

**Library**

`libextk` → `libex2`

**Description**

`shape()`에 사용한 글꼴과 크기를 유지하고 그릴 색을 지정해주세요. `align()`은 탭과 폭이 고정된 셀을 포함한 줄의 전체 이동 폭 [`width()`](#xat)으로 가로 위치를 정하고 글꼴의 높이와 기준선 아래 길이로 세로 위치를 정합니다. `flags`의 기본값은 가로와 세로 모두 가운데 정렬입니다.

**Returns**

`align()`은 `draw()`에 전달할 위치를 반환합니다. `draw()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`shape`](#shape) · [`ExTextField`](ExTextField.md) · [예제](#examples)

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
         examples && /^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/ko/api/ExTextLayout.md > "$work/text.cpp"
    g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
        "$work/text.cpp" \
        out/dbg/libextk_x11_x64.a out/dbg/libex2_x11_x64.a \
        -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype \
        -licuuc -o "$work/text"
    "$work/text"
)
```

### 글리프 그리기

![A한B의 한을 구성하는 UTF-8 바이트는 완성형에서 1부터 4까지, 분해형에서 1부터 10까지의 경계 안에 있습니다.](img/ExTextLayout.svg)

위젯 그리기 콜백에서 글꼴과 색상을 지정한 뒤 호출해주세요. 글자 폭은 분해된 자모 세 개를 한 번에 배치한 결과입니다.

```cpp
#include <exux2.h>

float64 drawSyllable(Exgl::Context* cr, const Exgl::Rect& rc) {
    ExTextLayout line;
    if (!line.shape(cr, u8"\u1112\u1161\u11AB")) return 0.;
    const auto p = line.align(cr, rc);
    line.draw(cr, p.x, p.y);
    return line.xAt(9);
}
```

[libex2/exux/tests/layout.cpp](../../../../libex2/exux/tests/layout.cpp) · [페이지 처음](#extextlayout-클래스) · [API 색인](README.md)
