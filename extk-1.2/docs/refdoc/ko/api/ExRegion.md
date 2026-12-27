# ExRegion API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExRegion.md)

겹치지 않는 사각형의 목록으로 갱신 영역을 표현합니다. 집합 연산은 호출한 영역을 직접 바꿉니다.

[libex2/exregion.h](../../../../libex2/exregion.h) · [libex2/exregion.cpp](../../../../libex2/exregion.cpp) · [libex2/exgeomet.h](../../../../libex2/exgeomet.h)

[`ExRegion`](#exregion) · [`combine`](#combine) · [`intersect`](#intersect) · [`subtract`](#subtract) · [`x_or`](#x_or) · [`contain`](#contain) · [`empty`](#empty) · [`equal`](#equal) · [`getClipRect`](#getcliprect) · [`getRects`](#getrects) · [`move`](#move) · [`shrink`](#shrink) · [`setRect`](#setrect) · [`setEmpty`](#setempty) · [`copy`](#copy) · [`clear`](#clear)

## ExRegion

**Synopsis**

```cpp
#include <ex2.h>

explicit ExRegion() noexcept;
explicit ExRegion(const ExBox& box) noexcept;
explicit ExRegion(const ExRegion& srcrgn);
~ExRegion() noexcept;
```

**Arguments**

- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.
- `srcrgn` — 입력 영역입니다.

**Library**

`libex2`

**Description**

기본 생성자는 빈 영역을 만듭니다. 유효한 상자는 사각형 하나가 되고 빈 상자는 빈 영역이 됩니다. 복사 생성자는 독립된 영역을 만듭니다. `n_boxes`는 사각형 수, `boxes[i]`는 각 사각형, `extent`는 전체 경계입니다. 이 필드는 읽기만 해주세요. 변경 후에는 배열 주소가 바뀔 수 있습니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`copy`](#copy) · [`combine`](#combine) · [ExBox](ExBox.md) · [예제](#examples)

## combine

**Synopsis**

```cpp
#include <ex2.h>

void combine(const ExRegion& srcrgn);
void combine(const ExBox& box);
```

**Arguments**

- `srcrgn` — 입력 영역입니다.
- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.

**Library**

`libex2`

**Description**

두 영역의 합집합으로 바꿉니다. 빈 입력은 무시합니다. 이동 전과 후의 사각형을 합치면 두 위치 사이의 빈 공간은 갱신하지 않아도 됩니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`intersect`](#intersect) · [`subtract`](#subtract) · [`ExBox::join`](ExBox.md#join) · [예제](#examples)

## intersect

**Synopsis**

```cpp
#include <ex2.h>

void intersect(const ExRegion& srcrgn);
void intersect(const ExBox& box);
```

**Arguments**

- `srcrgn` — 입력 영역입니다.
- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.

**Library**

`libex2`

**Description**

양쪽에 속하는 픽셀만 남깁니다. 빈 상자와 교차하면 결과도 비어 있습니다. 윈도우 밖으로 나간 변경 영역을 윈도우 크기로 자를 때 사용합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`empty`](#empty) · [`contain`](#contain) · [`ExBox::intersect`](ExBox.md#intersect) · [예제](#examples)

## subtract

**Synopsis**

```cpp
#include <ex2.h>

void subtract(const ExRegion& srcrgn);
void subtract(const ExBox& box);
```

**Arguments**

- `srcrgn` — 입력 영역입니다.
- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.

**Library**

`libex2`

**Description**

인자에 속하는 픽셀을 제거합니다. 빈 입력은 무시합니다. 큰 사각형에서 안쪽 사각형을 빼면 가운데가 빈 테두리가 됩니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`combine`](#combine) · [`x_or`](#x_or) · [`ExBox::inset`](ExBox.md#inset) · [예제](#examples)

## x_or

**Synopsis**

```cpp
#include <ex2.h>

void x_or(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — 입력 영역입니다.

**Library**

`libex2`

**Description**

둘 중 한쪽에만 속한 픽셀로 현재 영역을 교체합니다. 두 영역이 같으면 결과는 비어 있습니다. 사각형 하나를 넘기려면 `rgn.x_or(ExRegion(box))`처럼 명시적으로 변환해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`combine`](#combine) · [`subtract`](#subtract) · [예제](#examples)

## contain

**Synopsis**

```cpp
#include <ex2.h>

bool contain(int32 x, int32 y) const noexcept;
ExOverlap contain(const ExBox& box) const noexcept;
```

**Arguments**

- `x`, `y` — 확인할 픽셀 좌표입니다.
- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.

**Library**

`libex2`

**Description**

점은 개별 사각형까지 검사하므로 바깥 경계 안의 구멍은 제외됩니다. 사각형의 결과는 열거값으로 비교해주세요. 다시 그릴 조건은 `update.contain(box) != Ex_OverlapOut`입니다.

**Returns**

점은 안에 있으면 `true`입니다. 사각형은 전체 포함 `Ex_OverlapIn`(0), 바깥 `Ex_OverlapOut`(1), 부분 포함 `Ex_OverlapPart`(2)입니다. 전체 포함이 0이므로 불리언으로 검사하지 말아주세요.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`intersect`](#intersect) · [`getClipRect`](#getcliprect) · [예제](#examples)

## empty

**Synopsis**

```cpp
#include <ex2.h>

bool empty() const noexcept;
```

**Library**

`libex2`

**Description**

사각형 개수로 검사합니다. `extent`만으로 비었는지 판단하면 `setEmpty()` 이전 경계를 잘못 사용할 수 있습니다.

**Returns**

`n_boxes == 0`이면 `true`입니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`getClipRect`](#getcliprect) · [`setEmpty`](#setempty) · [예제](#examples)

## equal

**Synopsis**

```cpp
#include <ex2.h>

bool equal(const ExRegion& rgn) const noexcept;
bool operator==(const ExRegion& rgn) const noexcept;
bool operator==(const ExBox& box) const noexcept;
```

**Arguments**

- `rgn` — 비교할 영역입니다.
- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.

**Library**

`libex2`

**Description**

영역은 사각형 수, 경계와 각 사각형의 좌표를 비교합니다. 두 빈 영역은 이전 경계가 달라도 같습니다. 상자와의 비교는 사각형이 하나인 경우에만 일치할 수 있습니다.

**Returns**

일치하면 `true`입니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`empty`](#empty) · [`copy`](#copy) · [예제](#examples)

## getClipRect

**Synopsis**

```cpp
#include <ex2.h>

void getClipRect(ExBox& box) const noexcept;
```

**Arguments**

- `box` — 경계를 받을 상자입니다.

**Library**

`libex2`

**Description**

전체를 감싸는 가장 작은 상자 `extent`를 복사합니다. 안쪽 구멍도 이 상자에 포함됩니다. `setEmpty()`는 이전 경계를 남기므로 먼저 `empty()`를 검사해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`empty`](#empty) · [`getRects`](#getrects) · [예제](#examples)

## getRects

**Synopsis**

```cpp
#include <ex2.h>

void getRects(ExBox** boxes, int32* n_boxes) const;
```

**Arguments**

- `boxes` — 새 배열의 주소를 받을 포인터의 주소입니다.
- `n_boxes` — 사각형 수를 받을 주소입니다.

**Library**

`libex2`

**Description**

두 출력 주소를 모두 지정해주세요. 복사한 배열은 원래 영역을 바꾼 후에도 유효합니다. 개수만큼 읽고 `std::free()`로 해제해주세요. 객체가 소유하는 `rgn.boxes`는 직접 해제하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`getClipRect`](#getcliprect) · [`copy`](#copy) · [예제](#examples)

## move

**Synopsis**

```cpp
#include <ex2.h>

void move(int32 dx, int32 dy) noexcept;
void move(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — 두 축의 픽셀 단위 변화량입니다. 점은 `pt.x`, `pt.y`를 사용합니다.

**Library**

`libex2`

**Description**

모든 상자와 경계를 평행 이동합니다. 위젯 내부의 영역을 복사한 뒤 `rgn.move(wgt->calcRect().u.pt)`로 윈도우 좌표로 바꿀 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`copy`](#copy) · [`shrink`](#shrink) · [예제](#examples)

## shrink

**Synopsis**

```cpp
#include <ex2.h>

void shrink(int32 dx, int32 dy);
void shrink(const ExPoint& pt);
```

**Arguments**

- `dx`, `dy`, `pt` — 두 축의 픽셀 단위 변화량입니다. 점은 `pt.x`, `pt.y`를 사용합니다.

**Library**

`libex2`

**Description**

가로와 세로를 따로 처리합니다. 양수는 그 축의 양쪽 가장자리를 안으로 줄이고 음수는 넓힙니다. `shrink(2, 1)`은 사각형의 너비를 4, 높이를 2만큼 줄입니다. 좁은 부분은 사라질 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`empty`](#empty) · [`move`](#move) · [예제](#examples)

## setRect

**Synopsis**

```cpp
#include <ex2.h>

void setRect(const ExBox& box) noexcept;
```

**Arguments**

- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.

**Library**

`libex2`

**Description**

기존 영역을 상자 하나로 교체합니다. 빈 상자를 넘기면 개수만 0으로 바꿉니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`setEmpty`](#setempty) · [`combine`](#combine) · [예제](#examples)

## setEmpty

**Synopsis**

```cpp
#include <ex2.h>

void setEmpty() noexcept;
```

**Library**

`libex2`

**Description**

사각형 개수를 0으로 바꾸고 배열과 경계를 유지합니다. 매 프레임에 같은 저장 공간을 다시 사용할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`clear`](#clear) · [`getClipRect`](#getcliprect) · [예제](#examples)

## copy

**Synopsis**

```cpp
#include <ex2.h>

void copy(const ExRegion& srcrgn);
ExRegion& operator=(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — 입력 영역입니다.

**Library**

`libex2`

**Description**

사각형과 경계를 복사합니다. 복사본을 바꿔도 원본은 유지됩니다. 자기 자신을 복사해도 변화가 없습니다.

**Returns**

`copy()`는 반환값이 없습니다. 대입은 대상의 참조를 반환합니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`ExRegion`](#exregion) · [`getRects`](#getrects) · [예제](#examples)

## clear

**Synopsis**

```cpp
#include <ex2.h>

void clear() noexcept;
```

**Library**

`libex2`

**Description**

동적 배열을 해제하고 경계와 개수를 0으로 초기화합니다. 이전에 빌린 `boxes` 포인터는 더 이상 사용하지 말아주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화해주세요.

**See also**

[`setEmpty`](#setempty) · [`copy`](#copy) · [예제](#examples)

## Examples

20 × 12 상자에서 안쪽을 빼고 두께 2인 테두리의 픽셀 수를 계산합니다. 배열을 복사한 다음 원래 영역을 비웁니다.

```cpp
#include <ex2.h>
#include <cstdio>
#include <cstdlib>

int main() {
    const ExBox outer(0, 0, 20, 12);
    ExBox inner(outer);
    inner.inset(2, 2);
    ExRegion frame(outer);
    frame.subtract(inner);
    if (frame.contain(inner) != Ex_OverlapOut || !frame.contain(1, 1)) return 1;
    ExBox* boxes = nullptr;
    int32 count = 0;
    frame.getRects(&boxes, &count);
    frame.setEmpty();
    int64 pixels = 0;
    for (int32 i = 0; i < count; ++i) {
        pixels += static_cast<int64>(boxes[i].width()) * boxes[i].height();
    }
    std::free(boxes);
    std::printf("boxes=%d pixels=%lld\n", count, static_cast<long long>(pixels));
    return pixels == 112 && frame.empty() ? 0 : 2;
}
```

`boxes=4 pixels=112`를 출력합니다. 안쪽 16 × 8픽셀은 제외됩니다.

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExRegion`으로 설정해주세요.

[페이지 처음](#exregion-api) · [API 색인](README.md)
