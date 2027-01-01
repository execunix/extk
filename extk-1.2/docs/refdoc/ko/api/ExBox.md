# ExBox 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExBox.md)

`ExRect`는 왼쪽 위 좌표와 너비, 높이로 위젯의 영역을 나타냅니다. `ExBox`는 네 변의 좌표로 그리기 범위를 지정합니다.

[libex2/extk/exgeomet.h](../../../../libex2/extk/exgeomet.h) · [libex2/extk/exgeomet.cpp](../../../../libex2/extk/exgeomet.cpp)

[`ExPoint`](#expoint) · [`ExSize`](#exsize) · [`clamp`](#clamp) · [`ExRect`](#exrect) · [`ExBox`](#exbox) · [`sort`](#sort) · [`set`](#set) · [`move`](#move) · [`inset`](#inset) · [`offset`](#offset) · [`center`](#center) · [`contain`](#contain) · [`valid`](#valid) · [`empty`](#empty) · [`intersect`](#intersect) · [`isIntersect`](#isintersect) · [`join`](#join)

## ExPoint

**Synopsis**

```cpp
#include <extk2.h>

ExPoint() noexcept;
ExPoint(int32 i) noexcept;
ExPoint(int32 x, int32 y) noexcept;
```

**Arguments**

- `i` — 두 좌표에 넣을 공통값입니다.
- `x`, `y` — 가로·세로 위치입니다.

**Library**

`libex2`

**Description**

점과 이동량을 나타냅니다. 기본 생성자는 좌표를 초기화하지 않습니다. 원점은 `ExPoint(0)`으로 만들어주세요.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExRect`](#exrect) · [`move`](#move) · [예제](#examples)

## ExSize

**Synopsis**

```cpp
#include <extk2.h>

ExSize() noexcept;
ExSize(int32 i) noexcept;
ExSize(int32 w, int32 h) noexcept;
```

**Arguments**

- `i` — 너비와 높이에 넣을 공통값입니다.
- `w`, `h` — 픽셀 단위의 너비와 높이입니다.

**Library**

`libex2`

**Description**

기본 생성자는 크기를 초기화하지 않습니다. `ExSize(16)`은 16 × 16 크기입니다. 음수도 그대로 저장하므로 사용 전에 `empty()`로 확인해주세요.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExRect`](#exrect) · [`empty`](#empty) · [예제](#examples)

## clamp

**Synopsis**

```cpp
#include <extk2.h>

// ExSize
void clamp() noexcept;
bool zero() const noexcept;
```

**Library**

`libex2`

**Description**

`clamp()`는 음수인 너비와 높이를 각각 0으로 바꿉니다. 예를 들어 `ExSize(-2, 4)`는 `(0, 4)`가 됩니다. [`ExScreenTransform::setPhysicalSize()`](ExScreenTransform.md#setphysicalsize)도 입력 크기를 이 방식으로 보정합니다.

**Returns**

`clamp()`는 반환값이 없습니다. `zero()`는 너비와 높이가 **모두** 0일 때만 `true`입니다. 위 예제의 `(0, 4)`에서는 `zero()`가 `false`, `empty()`가 `true`입니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프가 필요하지 않습니다.

**See also**

[`ExSize`](#exsize) · [`empty`](#empty) · [예제](#examples)

## ExRect

**Synopsis**

```cpp
#include <extk2.h>

ExRect() noexcept;
ExRect(int32 i) noexcept;
ExRect(int32 x, int32 y, int32 w, int32 h) noexcept;
ExRect(const ExPoint& pt, const ExSize& sz) noexcept;
ExRect(const ExBox& bx) noexcept;
ExRect& operator=(const ExBox& bx) noexcept;
```

**Arguments**

- `i` — 네 필드에 넣을 값입니다.
- `x`, `y`, `pt` — 왼쪽 위 위치입니다.
- `w`, `h`, `sz` — 너비와 높이입니다.
- `bx` — 위치와 크기로 변환할 상자입니다.

**Library**

`libex2`

**Description**

위젯의 `area`에 쓰는 사각형입니다. 위치와 크기는 `u.pt`와 `u.sz`로도 읽을 수 있습니다. `ExBox`를 대입하면 너비는 `r - l`, 높이는 `b - t`입니다. 기본 생성 후에는 값을 지정하거나 `init0()`으로 비워주세요.

**Returns**

대입은 자기 참조를 반환합니다. 생성자는 반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExBox`](#exbox) · [`set`](#set) · [`contain`](#contain) · [예제](#examples)

## ExBox

**Synopsis**

```cpp
#include <extk2.h>

ExBox() noexcept;
ExBox(int32 i) noexcept;
ExBox(int32 l, int32 t, int32 r, int32 b) noexcept;
ExBox(const ExPoint& ul, const ExPoint& lr) noexcept;
ExBox(const ExRect& rc) noexcept;
ExBox& operator=(const ExRect& rc) noexcept;
```

**Arguments**

- `i` — 네 변에 넣을 공통 좌표입니다.
- `l`, `t`, `ul` — 왼쪽 위 꼭짓점입니다.
- `r`, `b`, `lr` — 오른쪽 아래 경계입니다.
- `rc` — 변환할 사각형입니다.

**Library**

`libex2`

**Description**

영역을 구성하는 상자입니다. 같은 네 변을 `u.ul`과 `u.lr`로 읽을 수 있습니다. `ExRect(10, 20, 30, 40)`을 대입하면 `ExBox(10, 20, 40, 60)`이 됩니다. 마지막 픽셀은 (39, 59)입니다. 기본 생성자는 네 변을 초기화하지 않으므로 빈 상자는 `ExBox(0)`으로 만들어주세요.

**Returns**

대입은 자기 참조를 반환합니다. 생성자는 반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExRect`](#exrect) · [`intersect`](#intersect) · [`ExRegion::combine`](ExRegion.md#combine) · [예제](#examples)

## sort

**Synopsis**

```cpp
#include <extk2.h>

// ExBox
void sort() noexcept;
```

**Library**

`libex2`

**Description**

왼쪽 변이 오른쪽 변보다 크면 `l`과 `r`을 맞바꾸고 위쪽 변이 아래쪽 변보다 크면 `t`와 `b`를 맞바꿉니다. [회전이나 반전](ExScreenTransform.md#tophysical)으로 두 꼭짓점의 순서가 뒤집혔을 때 경계를 정리하는 데 사용합니다.

`ExBox(6, 4, 2, 1)`을 정렬하면 `[2, 6) × [1, 4)`가 됩니다. 폭이나 높이가 0인 상자는 정렬해도 비어 있습니다.

**Returns**

반환값이 없습니다. 원래 상자를 변경합니다.

**Classification**

좌표 연산. 화면 장치나 이벤트 루프가 필요하지 않습니다.

**See also**

[`ExBox`](#exbox) · [`valid`](#valid) · [`empty`](#empty) · [예제](#examples)

## set

**Synopsis**

```cpp
#include <extk2.h>

// ExPoint
ExPoint& set(int32 x, int32 y) noexcept;
// ExSize
ExSize& set(int32 w, int32 h) noexcept;
// ExRect
ExRect& set(int32 x, int32 y, int32 w, int32 h) noexcept;
ExRect& set(const ExPoint& pt, const ExSize& sz) noexcept;
// ExBox
ExBox& set(int32 l, int32 t, int32 r, int32 b) noexcept;
ExBox& set(const ExPoint& ul, const ExPoint& lr) noexcept;
// ExRect, ExBox
void init0() noexcept;
```

**Arguments**

- `x`, `y`, `pt` — 위치입니다.
- `w`, `h`, `sz` — 크기입니다.
- `l`, `t`, `r`, `b`, `ul`, `lr` — 네 변 또는 두 꼭짓점입니다.

**Library**

`libex2`

**Description**

`set()`은 모든 필드를 교체합니다. `init0()`은 네 필드에 0을 넣습니다. 뒤의 두 정수는 `ExRect`에서는 크기이고 `ExBox`에서는 경계 좌표입니다. 경계가 뒤집혀도 자동으로 정렬하지 않습니다.

**Returns**

`set()`은 변경한 객체의 참조를 반환합니다. `init0()`은 반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExRect`](#exrect) · [`ExBox`](#exbox) · [`valid`](#valid) · [예제](#examples)

## move

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
void move(int32 dx, int32 dy) noexcept;
void move(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — 두 축의 픽셀 단위 변화량입니다. 점은 `pt.x`, `pt.y`를 사용합니다.

**Library**

`libex2`

**Description**

크기를 유지하고 가로와 세로 위치에 각각 `dx`, `dy`를 더합니다. `move(3, -2)`는 오른쪽 3픽셀, 위쪽 2픽셀 이동합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`offset`](#offset) · [`ExRegion::move`](ExRegion.md#move) · [예제](#examples)

## inset

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
void inset(int32 dx, int32 dy) noexcept;
void inset(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — 두 축의 픽셀 단위 변화량입니다. 점은 `pt.x`, `pt.y`를 사용합니다.

**Library**

`libex2`

**Description**

양쪽 변을 각각 안으로 옮깁니다. 너비는 `2 * dx`, 높이는 `2 * dy`만큼 줄어듭니다. 음수는 넓힙니다. 결과가 비거나 뒤집힐 수 있으므로 `valid()`로 확인해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`valid`](#valid) · [`ExRegion::shrink`](ExRegion.md#shrink) · [예제](#examples)

## offset

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
void offset(int32 l, int32 t, int32 r, int32 b) noexcept;
```

**Arguments**

- `l`, `t`, `r`, `b` — 왼쪽, 위, 오른쪽, 아래 변의 이동량입니다.

**Library**

`libex2`

**Description**

각 변에 독립적으로 더합니다. `offset(2, 0, 0, 0)`은 왼쪽 변만 오른쪽으로 옮겨 너비를 2만큼 줄입니다. 사각형 전체를 옮기려면 `move()`를 써주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`move`](#move) · [`inset`](#inset) · [예제](#examples)

## center

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
ExPoint center() const noexcept;
void center(int32* px, int32* py) const noexcept;
void center(ExPoint& pt) const noexcept;
```

**Arguments**

- `px`, `py`, `pt` — 결과를 받을 유효한 주소 두 개 또는 점입니다.

**Library**

`libex2`

**Description**

정수 나눗셈을 사용합니다. 가로 중심은 `ExRect`에서 `x + w / 2`, `ExBox`에서 `(l + r) / 2`입니다. 좌표가 음수이면 두 결과가 1픽셀만큼 다를 수 있습니다.

**Returns**

인자 없이 호출하면 중심점을 반환합니다. 나머지는 출력 인자에 기록합니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExPoint`](#expoint) · [`contain`](#contain) · [예제](#examples)

## contain

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
bool contain(const ExPoint& pt) const noexcept;
bool contain(int32 x, int32 y) const noexcept;
// ExRect
bool contain(const ExRect& rc) const noexcept;
bool contain(int32 x, int32 y, int32 w, int32 h) const noexcept;
// ExBox
bool contain(const ExBox& bx) const noexcept;
bool contain(int32 l, int32 t, int32 r, int32 b) const noexcept;
```

**Arguments**

- `pt`, `x`, `y` — 확인할 점 또는 사각형의 시작점입니다.
- `rc`, `w`, `h` — 확인할 사각형 또는 그 크기입니다.
- `bx`, `l`, `t`, `r`, `b` — 확인할 상자 또는 네 변입니다.

**Library**

`libex2`

**Description**

왼쪽과 위는 포함하고 오른쪽과 아래는 제외합니다. `ExRect(10, 20, 30, 40).contain(40, 20)`은 `false`입니다.

**Returns**

점이나 비어 있지 않은 사각형 전체가 안에 있으면 `true`입니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`isIntersect`](#isintersect) · [`ExRegion::contain`](ExRegion.md#contain) · [예제](#examples)

## valid

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
bool valid() const noexcept;
```

**Library**

`libex2`

**Description**

`ExRect`의 크기와 `ExBox`의 경계 순서를 검사합니다. 잘라 낸 영역을 그리기 전에 확인해주세요.

**Returns**

너비와 높이가 모두 양수이면 `true`입니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`empty`](#empty) · [`intersect`](#intersect) · [`exglBitmapFill`](ExImage.md#exglbitmapfill) · [예제](#examples)

## empty

**Synopsis**

```cpp
#include <extk2.h>

// ExSize, ExRect, ExBox
bool empty() const noexcept;
```

**Library**

`libex2`

**Description**

빈 상자를 `exglBitmapFill()`에 넘기면 값 하나를 받는 형식은 이미지 전체에 `value`를, 값 두 개를 받는 형식은 전체에 `outside`를 적용합니다. [`exglBitmapDrawBox()`](ExImage.md#exglbitmapdrawbox)는 이미지 전체의 테두리를 그립니다. 교집합이 없을 때 그리기를 건너뛰려면 호출 전에 빈 상자를 걸러 내주세요.

**Returns**

한 축이라도 크기가 0 이하이면 `true`입니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`valid`](#valid) · [`exglBitmapFill`](ExImage.md#exglbitmapfill) · [예제](#examples)

## intersect

**Synopsis**

```cpp
#include <extk2.h>

bool intersect(const ExBox& bx) noexcept;
bool intersect(int32 l, int32 t, int32 r, int32 b) noexcept;
bool intersect(const ExBox& b1, const ExBox& b2) noexcept;
```

**Arguments**

- `bx`, `l`, `t`, `r`, `b` — 현재 상자와 연산할 상자 또는 네 변입니다.
- `b1`, `b2` — 비교할 두 상자입니다.

**Library**

`libex2`

**Description**

현재 상자와 인자의 교집합 또는 두 입력 상자의 교집합을 현재 상자에 저장합니다. 실패하면 `r = l`로 너비만 0으로 만듭니다. 출력용 상자도 먼저 `ExBox(0)`으로 초기화해주세요.

**Returns**

공통 픽셀이 있으면 `true`, 없으면 `false`입니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`isIntersect`](#isintersect) · [`join`](#join) · [`ExRegion::intersect`](ExRegion.md#intersect) · [예제](#examples)

## isIntersect

**Synopsis**

```cpp
#include <extk2.h>

static bool isIntersect(const ExBox& b1, const ExBox& b2) noexcept;
```

**Arguments**

- `b1`, `b2` — 비교할 두 상자입니다.

**Library**

`libex2`

**Description**

두 입력을 바꾸지 않고 검사합니다. 변이나 꼭짓점만 맞닿으면 공통 픽셀이 없습니다.

**Returns**

두 상자가 비어 있지 않고 겹치면 `true`입니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`intersect`](#intersect) · [`contain`](#contain) · [예제](#examples)

## join

**Synopsis**

```cpp
#include <extk2.h>

void join(const ExBox& bx) noexcept;
void join(int32 l, int32 t, int32 r, int32 b) noexcept;
```

**Arguments**

- `bx`, `l`, `t`, `r`, `b` — 현재 상자와 연산할 상자 또는 네 변입니다.

**Library**

`libex2`

**Description**

두 상자를 감싸는 가장 작은 상자로 바꿉니다. 빈 인자는 무시하고, 현재 상자가 비어 있으면 유효한 인자를 복사합니다. 떨어진 두 상자 사이의 빈 공간을 제외하려면 `ExRegion::combine()`을 사용해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 정수 좌표 연산. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`intersect`](#intersect) · [`ExRegion::combine`](ExRegion.md#combine) · [예제](#examples)

## Examples

너비 80, 높이 24인 제목 표시줄에서 네 변에 4픽셀씩 여백을 두고 오른쪽을 64픽셀 경계에서 자릅니다.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    ExRect title(ExPoint(0), ExSize(80, 24));
    title.inset(4, 4);
    ExBox clip(title);
    if (!clip.intersect(ExBox(0, 0, 64, 48))) return 1;
    const ExPoint center = clip.center();
    std::printf("%d x %d, center=(%d,%d)\n",
                clip.width(), clip.height(), center.x, center.y);
    return clip.contain(63, 19) && !clip.contain(64, 19) ? 0 : 2;
}
```

`60 x 16, center=(34,12)`를 출력합니다. (63, 19)는 안쪽이고 (64, 19)는 바깥입니다.

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExBox`로 설정해주세요.

[페이지 처음](#exbox-구조체) · [API 색인](README.md)
