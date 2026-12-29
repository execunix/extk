# ExScreenTransform 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExScreenTransform.md)

화면을 회전하거나 반전할 때 그리기 좌표를 변환하고 터치 위치를 논리 좌표로 되돌립니다.

[libex2/extk/exscreen.h](../../../../libex2/extk/exscreen.h) · [libex2/extk/exscreen.cpp](../../../../libex2/extk/exscreen.cpp)

[`ExScreenTransform`](#exscreentransform) · [`setPhysicalSize`](#setphysicalsize) · [`setRotation`](#setrotation) · [`setFlip`](#setflip) · [`physicalSize`](#physicalsize) · [`logicalSize`](#logicalsize) · [`toPhysical`](#tophysical) · [`toLogical`](#tological) · [`matrix`](#matrix)

## ExScreenTransform

논리 화면과 물리 화면 사이의 좌표 변환을 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

ExScreenTransform() noexcept = default;

ExScreenTransform(int32 width, int32 height, int32 degrees = 0) noexcept;
```

**Arguments**

- `width` — 회전하기 전 물리 화면의 가로 픽셀 수입니다.
- `height` — 회전하기 전 물리 화면의 세로 픽셀 수입니다.
- `degrees` — 시계 방향 회전각입니다. 90도의 정수배로 지정합니다.

**Library**

`libex2`

**Description**

기본 상태는 크기 0 × 0, 회전 0도, 반전 없음입니다. 크기를 지정하면 `setPhysicalSize()`와 `setRotation()`을 차례로 호출합니다. 생성 시 지원하지 않는 각도를 주면 회전은 0도로 남습니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::setPhysicalSize`](ExScreenTransform.md#setphysicalsize) · [`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExScreenTransform::setFlip`](ExScreenTransform.md#setflip) · [예제](#examples)

## setPhysicalSize

출력 장치의 실제 크기를 지정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setPhysicalSize(int32 width, int32 height) noexcept;
```

**Arguments**

- `width` — 회전하기 전 물리 화면의 가로 픽셀 수입니다.
- `height` — 회전하기 전 물리 화면의 세로 픽셀 수입니다.

**Library**

`libex2`

**Description**

폭과 높이 중 음수인 값만 0으로 바꿉니다. 기존 회전과 반전 설정은 유지합니다. 화면이 바뀌면 이 함수를 호출한 뒤 `logicalSize()`를 다시 얻어 배치합니다.

**Returns**

반환값이 없습니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::physicalSize`](ExScreenTransform.md#physicalsize) · [`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [예제](#examples)

## setRotation

논리 화면을 출력할 때의 회전각을 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

bool setRotation(int32 degrees) noexcept;
```

**Arguments**

- `degrees` — 시계 방향 회전각입니다. 90도의 정수배로 지정합니다.

**Library**

`libex2`

**Description**

음수와 360도 이상의 입력도 허용합니다. 예를 들어 −90도는 270도와 같습니다. 물리 화면의 크기나 반전 설정을 바꾸지 않습니다.

**Returns**

90의 배수이면 정규화해 저장하고 `true`를 반환합니다. 그 밖의 값이면 이전 각도를 유지하고 `false`를 반환합니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [`ExScreenTransform::setFlip`](ExScreenTransform.md#setflip) · [`ExScreenTransform::matrix`](ExScreenTransform.md#matrix) · [예제](#examples)

## setFlip

회전한 결과를 물리 화면 기준으로 반전합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setFlip(bool horizontal, bool vertical) noexcept;
```

**Arguments**

- `horizontal` — `true`이면 왼쪽과 오른쪽을 맞바꿉니다.
- `vertical` — `true`이면 위와 아래를 맞바꿉니다.

**Library**

`libex2`

**Description**

두 설정을 함께 덮어씁니다. `setFlip(false, false)`로 반전을 해제합니다. 90도나 270도 회전에서도 두 인자는 물리 화면의 축을 기준으로 합니다.

**Returns**

반환값이 없습니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [예제](#examples)

## physicalSize

실제 출력 장치의 크기를 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExSize physicalSize() const noexcept;
```

**Library**

`libex2`

**Description**

회전·반전 설정과 무관하게 마지막으로 설정한 물리 크기를 돌려줍니다.

**Returns**

가로와 세로 픽셀 수를 담은 `ExSize` 값입니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [`ExScreenTransform::setPhysicalSize`](ExScreenTransform.md#setphysicalsize) · [예제](#examples)

## logicalSize

위젯을 배치할 논리 화면 크기를 얻습니다.

**Synopsis**

```cpp
#include <extk2.h>

ExSize logicalSize() const noexcept;
```

**Library**

`libex2`

**Description**

90도와 270도에서는 물리 화면의 폭과 높이를 서로 바꿉니다. 0도와 180도에서는 물리 크기와 같습니다. 반전은 크기에 영향을 주지 않습니다.

**Returns**

논리 화면의 픽셀 크기를 담은 `ExSize` 값입니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::physicalSize`](ExScreenTransform.md#physicalsize) · [`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExWindow::init`](ExWindow.md#init) · [예제](#examples)

## toPhysical

논리 좌표를 물리 좌표로 변환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExPoint toPhysical(const ExPoint& pixel) const noexcept;

ExBox toPhysical(const ExBox& box) const noexcept;
```

**Arguments**

- `pixel` — 논리 화면에서 0부터 세는 픽셀 인덱스입니다.
- `box` — 오른쪽과 아래쪽 경계를 제외한 사각형 `[l, r) × [t, b)`입니다.

**Library**

`libex2`

**Description**

출력 장치에 복사할 영역은 렌더링에 성공한 뒤 [`painted`](ExWindow.md#render)의 각 `ExBox`를 변환해서 구합니다. 점은 픽셀 인덱스이고 사각형의 오른쪽과 아래쪽은 포함하지 않는 경계입니다. 폭이 `W`인 화면에서 좌우만 반전하면 픽셀 `x`는 `W - 1 - x`로, 구간 `[l, r)`은 `[W - r, W - l)`로 옮겨집니다.

사각형은 두 경계를 변환한 뒤 [`sort()`](ExBox.md#sort)로 정렬합니다. 범위를 벗어난 좌표도 변환하므로 장치의 버퍼를 읽거나 쓰기 전에 화면 경계로 잘라주세요.

**Returns**

물리 좌표계의 `ExPoint` 또는 `ExBox` 값입니다. 빈 사각형에는 `ExBox(0)`을 반환합니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::toLogical`](ExScreenTransform.md#tological) · [`ExScreenTransform::matrix`](ExScreenTransform.md#matrix) · [예제](#examples)

## toLogical

물리 좌표를 논리 좌표로 변환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExPoint toLogical(const ExPoint& pixel) const noexcept;

ExBox toLogical(const ExBox& box) const noexcept;
```

**Arguments**

- `pixel` — 물리 화면에서 0부터 세는 픽셀 인덱스입니다.
- `box` — 오른쪽과 아래쪽 경계를 제외한 사각형 `[l, r) × [t, b)`입니다.

**Library**

`libex2`

**Description**

터치 입력을 위젯 좌표로 변환할 때 사용합니다. 물리 축의 반전을 먼저 되돌린 다음 회전을 되돌립니다. 점은 픽셀 인덱스로 계산하므로 축 반전에 1픽셀 보정이 들어갑니다. 사각형은 양 끝의 경계를 변환하고 정렬합니다. 화면 밖 좌표도 그대로 변환하므로 필요한 경우 호출자가 잘라냅니다.

**Returns**

논리 좌표계의 `ExPoint` 또는 `ExBox` 값입니다. 빈 사각형에는 `ExBox(0)`을 반환합니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExScreenTransform::matrix`](ExScreenTransform.md#matrix) · [예제](#examples)

## matrix

논리 경계를 물리 경계로 옮기는 Cairo 행렬을 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

exgl_matrix_t matrix() const noexcept;
```

**Library**

`libex2`

**Description**

현재 회전과 물리 축 반전을 한 행렬에 담습니다. 픽셀 경계 기준이므로 너비 800을 좌우 반전하면 경계 0은 800에 대응합니다. 정수 픽셀 0의 위치 799를 구할 때는 `toPhysical(ExPoint)`를 사용합니다.

**Returns**

변환 계수와 이동량을 담은 `exgl_matrix_t` 값입니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프 없이 사용할 수 있습니다.

**See also**

[`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExScreenTransform::setFlip`](ExScreenTransform.md#setflip) · [예제](#examples)

## Examples

![논리 화면의 왼쪽 위 픽셀은 시계 방향으로 90도 회전하면 패널의 오른쪽 위 픽셀 (799, 0)이 됩니다.](img/ExScreenTransform.svg)

800×480 패널을 시계 방향으로 90도 회전합니다. 첫 픽셀의 출력 위치와 그 자리를 터치했을 때 돌아오는 논리 좌표를 확인합니다.

```cpp
#include <extk2.h>
#include <cassert>

void checkRotation() {
    ExScreenTransform screen(800, 480, 90);
    const ExSize size = screen.logicalSize();
    assert(size.w == 480 && size.h == 800);
    const ExPoint first = screen.toPhysical(ExPoint(0, 0));
    assert(first.x == 799 && first.y == 0);
    const ExPoint touch = screen.toLogical(first);
    assert(touch.x == 0 && touch.y == 0);
    const ExBox box = screen.toPhysical(ExBox(0, 0, 1, 1));
    assert(box.l == 799 && box.r == 800 && box.t == 0 && box.b == 1);

    const auto matrix = screen.matrix();
    float64 x = 0.0, y = 0.0;
    exgl_matrix_transform_point(&matrix, &x, &y);
    assert(x == 800.0 && y == 0.0);
}
```

픽셀 열은 `0`부터 `799`까지입니다. 마지막 열의 오른쪽 경계는 `800`이므로 같은 원점도 픽셀 변환 결과는 `(799, 0)`이고 Cairo 행렬로 변환한 경계는 `(800, 0)`입니다. 터치 좌표에는 `toLogical(ExPoint)`를 사용합니다.

[screen.cpp](../../../../libex2/exux/tests/screen.cpp) · [페이지 처음](#exscreentransform-클래스) · [API 색인](README.md)
