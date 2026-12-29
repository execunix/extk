# ExRegion 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExRegion.md)

겹치지 않는 사각형의 목록으로 갱신 영역을 나타냅니다. 집합 연산을 호출하면 그 결과가 원래 영역을 대체합니다.

[libex2/extk/exregion.h](../../../../libex2/extk/exregion.h) · [libex2/extk/exregion.cpp](../../../../libex2/extk/exregion.cpp) · [libex2/extk/exgeomet.h](../../../../libex2/extk/exgeomet.h)

[`ExRegion`](#exregion) · [`combine`](#combine) · [`intersect`](#intersect) · [`subtract`](#subtract) · [`x_or`](#x_or) · [`contain`](#contain) · [`empty`](#empty) · [`equal`](#equal) · [`getClipRect`](#getcliprect) · [`getRects`](#getrects) · [`enumSpansintersect`](#enumspansintersect) · [`move`](#move) · [`shrink`](#shrink) · [`setRect`](#setrect) · [`setEmpty`](#setempty) · [`copy`](#copy) · [`clear`](#clear)

## ExRegion

**Synopsis**

```cpp
#include <extk2.h>

explicit ExRegion() noexcept;
explicit ExRegion(const ExBox& box) noexcept;
explicit ExRegion(const ExRegion& srcrgn);
~ExRegion() noexcept;
template<size_t Count> class Storage;
template<size_t Count> [[nodiscard]] bool bindStorage(Storage<Count>& buffer) noexcept;
bool overflowed() const noexcept;
static bool poolFailed() noexcept;
```

**Arguments**

- `box` — 입력 상자입니다. 오른쪽과 아래 변은 제외합니다.
- `srcrgn` — 입력 영역입니다.
- `buffer` — 배열 하나에 사각형을 최대 `Count`개 담는 전용 저장소입니다.
  영역 객체를 소멸할 때까지 유지해주세요.

**Library**

`libex2`

**Description**

기본 생성자는 빈 영역을 만듭니다. 유효한 상자는 사각형 하나가 되고 빈 상자는 빈 영역이 됩니다. 복사 생성자는 독립된 영역을 만듭니다. `n_boxes`는 사각형 수, `boxes[i]`는 각 사각형, `extent`는 전체 경계입니다. 이 필드는 읽기만 해주세요. 변경 후에는 배열 주소가 바뀔 수 있습니다.

빈 영역에 `bindStorage()`를 한 번 호출합니다.
저장소에는 사각형을 `Count`개씩 담는 배열이 두 개 있습니다.
한 배열에서 입력을 읽고 다른 배열에 결과를 씁니다.
`clear()`, `setEmpty()`, 대입 후에도 저장소 연결은 유지됩니다.
복사 생성자는 기본 할당 방식을 사용합니다.
고정 저장소 안에서 복사하려면 대상 영역에 저장소를 연결한 뒤 `copy()`를 호출합니다.

연산 중간에라도 용량을 초과하면 대상 영역이 비워지고 `overflowed()`가 `true`를 반환합니다.
이 오류는 용량을 넘긴 영역에 기록됩니다.
갱신 영역이라면 부분 결과를 버리고 `setRect(bounds)`로 전체를 다시 그리도록 요청합니다.
클리핑이나 불투명 영역처럼 정확한 결과가 필요하면 용량을 확보한 뒤 다시 계산합니다.
`clear()`, `setEmpty()`, `setRect()`를 호출하면 오류가 해제됩니다.

기본 영역은 사각형 하나를 `extent`에 직접 저장합니다. 여러 사각형을 담을 때는 [공용 풀](../../../../libex2/extk/exregion.cpp)에서 필요한 용량을 충족하는 블록을 작은 크기부터 찾습니다. 현재 풀에는 12칸짜리 64개, 64칸짜리 16개, 256칸짜리 8개가 있습니다. 연산 중에는 입력과 결과를 동시에 보관할 수 있어야 합니다. 최종 사각형 수만으로 필요한 공간을 판단할 수 없습니다.

`empty()`는 `n_boxes == 0`만 검사합니다. 정상적으로 빈 결과와 저장소 부족을 구분하려면 `overflowed()`를 먼저 확인합니다. 이미 실패한 영역을 다른 영역과 결합하면 대상에도 실패가 전파됩니다.

**Returns**

`bindStorage()`는 대상이 비어 있지 않거나 이미 저장소가 연결되어 있으면
`false`를 반환합니다.
다른 영역이 같은 저장소를 사용 중이어도 `false`를 반환합니다.
`overflowed()`는 공용 풀 또는 연결한 저장소의 용량 부족으로 영역 연산에 실패했는지 알려 줍니다.
`ExRegion::poolFailed()`는 공용 풀에서 한 번이라도 블록 확보나 반납에 실패하면 계속 `true`입니다. 연결한 저장소의 용량 초과는 이 기록에 영향을 주지 않습니다.
일시적인 용량 부족은 블록이 다시 확보되면 복구할 수 있습니다. 잘못된 블록 반납은 이후에도 공용 풀 사용을 막습니다. 프레임의 성공 여부는 [`ExWindow::render()`](ExWindow.md#render)로 확인합니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`copy`](#copy) · [`combine`](#combine) · [ExBox](ExBox.md) · [예제](#examples)

## combine

**Synopsis**

```cpp
#include <extk2.h>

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

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`intersect`](#intersect) · [`subtract`](#subtract) · [`ExBox::join`](ExBox.md#join) · [예제](#examples)

## intersect

**Synopsis**

```cpp
#include <extk2.h>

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

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`empty`](#empty) · [`contain`](#contain) · [`ExBox::intersect`](ExBox.md#intersect) · [예제](#examples)

## subtract

**Synopsis**

```cpp
#include <extk2.h>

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

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`combine`](#combine) · [`x_or`](#x_or) · [`ExBox::inset`](ExBox.md#inset) · [예제](#examples)

## x_or

**Synopsis**

```cpp
#include <extk2.h>

void x_or(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — 입력 영역입니다.

**Library**

`libex2`

**Description**

둘 중 한쪽에만 속한 픽셀로 현재 영역을 교체합니다. 두 영역이 같으면 결과는 비어 있습니다. 두 입력을 직접 읽으므로 결과가 들어가면 입력 영역이 대상 저장소보다 커도 됩니다. 사각형 하나를 넘기려면 `rgn.x_or(ExRegion(box))`처럼 명시적으로 변환해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`combine`](#combine) · [`subtract`](#subtract) · [예제](#examples)

## contain

**Synopsis**

```cpp
#include <extk2.h>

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

점이 영역 안에 있으면 `true`를 반환합니다. 사각형 전체가 영역 안에 있으면 `Ex_OverlapIn`(0), 겹치는 부분이 없으면 `Ex_OverlapOut`(1), 일부만 겹치면 `Ex_OverlapPart`(2)를 반환합니다. 전체 포함을 나타내는 0은 불리언으로 변환하면 `false`가 되므로 열거형 값과 직접 비교해주세요.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`intersect`](#intersect) · [`getClipRect`](#getcliprect) · [예제](#examples)

## empty

**Synopsis**

```cpp
#include <extk2.h>

bool empty() const noexcept;
```

**Library**

`libex2`

**Description**

사각형 개수로 검사합니다. 연산 실패로도 영역이 비므로 `overflowed()`로 용량 초과 여부를 확인합니다.

**Returns**

`n_boxes == 0`이면 `true`입니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`getClipRect`](#getcliprect) · [`setEmpty`](#setempty) · [예제](#examples)

## equal

**Synopsis**

```cpp
#include <extk2.h>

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

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`empty`](#empty) · [`copy`](#copy) · [예제](#examples)

## getClipRect

**Synopsis**

```cpp
#include <extk2.h>

void getClipRect(ExBox& box) const noexcept;
```

**Arguments**

- `box` — 경계를 받을 상자입니다.

**Library**

`libex2`

**Description**

전체를 감싸는 가장 작은 상자 `extent`를 복사합니다. 안쪽 구멍도 이 상자에 포함됩니다. 경계를 읽기 전에 `empty()`로 영역이 비었는지 확인해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`empty`](#empty) · [`getRects`](#getrects) · [예제](#examples)

## getRects

**Synopsis**

```cpp
#include <extk2.h>

void getRects(ExBox** boxes, int32* n_boxes) const;
[[nodiscard]] bool getRects(ExBox* out, int32 capacity, int32& required) const noexcept;
```

**Arguments**

- `boxes` — 새 배열의 주소를 받을 포인터의 주소입니다.
- `n_boxes` — 사각형 수를 받을 주소입니다.
- `out` — 호출자가 준비한 배열입니다. 개수만 확인하려면 `nullptr`을 전달합니다.
- `capacity` — `out`에 쓸 수 있는 사각형 개수입니다.
- `required` — 필요한 사각형 개수를 받을 변수입니다.

**Library**

`libex2`

**Description**

인자가 두 개인 함수는 고정 저장소를 사용해도 힙에 복사본을 만듭니다.
복사본은 `std::free()`로 해제합니다.
인자가 세 개인 함수는 할당 없이 호출자가 제공한 배열에 복사합니다.

**Returns**

첫 번째 함수는 반환값이 없습니다.
두 번째 함수는 `n_boxes`를 `required`에 기록합니다.
저장소 용량이 초과되었거나, 출력 공간이 부족하거나,
사각형이 있는데 `out`이 `nullptr`이면 복사하지 않고 `false`를 반환합니다.
오류 없이 빈 영역이면 `nullptr`과 용량 0을 지정해도 성공합니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`getClipRect`](#getcliprect) · [`copy`](#copy) · [예제](#examples)

## enumSpansintersect

**Synopsis**

```cpp
#include <extk2.h>

typedef void (*ExSpanFunc)(ExSpan* span, void* data);

void enumSpansintersect(const ExSpan* spans, int32 n_spans, bool sorted,
                        ExSpanFunc spanfunc, void* data);
```

**Arguments**

- `spans`, `n_spans` — 가로 구간 배열과 원소 수입니다.
- `sorted` — 배열의 `y` 좌표가 비내림차순이면 `true`를 지정할 수 있습니다.
- `spanfunc`, `data` — 잘라낸 구간을 받을 함수와 그 함수에 넘길 포인터입니다.

**Library**

`libex2`

**Description**

입력 순서대로 각 가로 구간 `[x, x + w)`을 영역과 교차시켜 겹치는 부분마다 콜백을 호출합니다. 폭이 0 이하인 구간은 건너뜁니다. 같은 줄의 두 사각형 사이에 빈 곳이 있으면 하나의 입력 구간에서도 콜백이 두 번 호출될 수 있습니다. `sorted`가 `true`이면 이미 지나간 줄의 사각형은 다시 검사하지 않습니다.

콜백이 받은 `ExSpan*`은 함수가 돌아올 때까지만 유효한 임시 객체입니다. 나중에 쓸 값은 복사해주세요. 순회하는 영역과 입력 배열은 콜백에서 변경하지 않습니다.

**Returns**

반환값이 없습니다. 영역이 비어 있거나 `n_spans <= 0`이면 콜백을 호출하지 않습니다. `spans`나 `spanfunc`가 `nullptr`이어도 호출하지 않습니다.

**Classification**

영역 순회. 호출이 끝날 때까지 다른 스레드에서도 영역을 변경하지 않습니다.

**See also**

[`getRects`](#getrects) · [`intersect`](#intersect) · [`ExBox`](ExBox.md#exbox) · [예제](#examples)

## move

**Synopsis**

```cpp
#include <extk2.h>

void move(int32 dx, int32 dy) noexcept;
void move(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — 두 축의 픽셀 단위 변화량입니다. 점은 `pt.x`, `pt.y`를 사용합니다.

**Library**

`libex2`

**Description**

모든 상자와 경계를 평행 이동하고 `int32` 범위를 벗어난 부분을 잘라냅니다. 위젯 내부의 영역을 복사한 뒤 `rgn.move(wgt->calcRect().u.pt)`로 윈도우 좌표로 바꿀 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`copy`](#copy) · [`shrink`](#shrink) · [예제](#examples)

## shrink

**Synopsis**

```cpp
#include <extk2.h>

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

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`empty`](#empty) · [`move`](#move) · [예제](#examples)

## setRect

**Synopsis**

```cpp
#include <extk2.h>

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

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`setEmpty`](#setempty) · [`combine`](#combine) · [예제](#examples)

## setEmpty

**Synopsis**

```cpp
#include <extk2.h>

void setEmpty() noexcept;
```

**Library**

`libex2`

**Description**

사각형 개수를 0으로 바꿉니다. [소유자 저장소](#exregion)를 연결했다면 경계와 용량 초과 표시를 초기화하고 저장소 연결을 유지합니다. 기본 저장소를 쓰면 빌린 블록을 공용 풀에 돌려줍니다. 빈 영역의 경계값에 의존하지 말고 [empty()](#empty)로 확인해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`clear`](#clear) · [`getClipRect`](#getcliprect) · [예제](#examples)

## copy

**Synopsis**

```cpp
#include <extk2.h>

void copy(const ExRegion& srcrgn);
ExRegion& operator=(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — 입력 영역입니다.

**Library**

`libex2`

**Description**

사각형과 경계를 복사합니다. 복사본을 바꿔도 원본은 유지됩니다. 자기 자신을 복사해도 변화가 없습니다.

복사한 뒤 대상의 `overflowed()`를 확인해주세요. 원본에 용량 초과 표시가 남아 있거나 대상의 저장 공간이 부족하면 대상은 비고 용량 초과 표시가 남습니다. 대상에 고정 저장소를 연결했다면 이전 용량 초과 표시도 복사를 막습니다. [clear()](#clear)로 표시를 지운 뒤 다시 복사할 수 있습니다.

**Returns**

`copy()`는 반환값이 없습니다. 대입은 대상의 참조를 반환합니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`ExRegion`](#exregion) · [`getRects`](#getrects) · [예제](#examples)

## clear

**Synopsis**

```cpp
#include <extk2.h>

void clear() noexcept;
```

**Library**

`libex2`

**Description**

경계와 개수를 0으로 초기화합니다. 소유자가 제공한 배열은 그대로 연결하고 용량 초과 표시를 지웁니다. 기본 저장소를 쓰면 빌린 블록을 공용 풀에 돌려줍니다. 연산 뒤에는 `boxes`를 다시 읽어주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 영역 연산. 한 스레드가 영역을 변경하는 동안 다른 스레드가 같은 영역에 접근하지 않도록 동기화합니다.

**See also**

[`setEmpty`](#setempty) · [`copy`](#copy) · [예제](#examples)

## Examples

가운데 상자를 빼고 힙 할당 없이 사각형 네 개를 복사합니다.

```cpp
#include <extk2.h>

int main() {
    ExRegion::Storage<8> storage;
    ExRegion damage;
    if (!damage.bindStorage(storage)) return 1;
    damage.setRect(ExBox(0, 0, 20, 12));
    damage.subtract(ExBox(2, 2, 18, 10));
    ExBox boxes[4];
    int32 count = 0;
    return damage.getRects(boxes, 4, count) && count == 4 ? 0 : 1;
}
```

20 × 12 상자에서 안쪽을 빼고 두께 2인 테두리의 픽셀 수를 계산합니다. 배열을 복사한 다음 원래 영역을 비웁니다.

```cpp
#include <extk2.h>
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

[페이지 처음](#exregion-구조체) · [API 색인](README.md)
