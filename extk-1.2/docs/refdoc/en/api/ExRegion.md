# ExRegion API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExRegion.md)

Represents a damaged area as nonoverlapping rectangles. Set operations modify the receiving region.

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

- `box` — Input box with exclusive right and bottom edges.
- `srcrgn` — Input region.

**Library**

`libex2`

**Description**

The default constructor creates an empty region. A valid box produces one rectangle, and an empty box produces none. Copy construction gives an independent region. Read the count from `n_boxes`, each rectangle from `boxes[i]`, and the bounds from `extent`. Treat these fields as read-only. Modifying the region may relocate the array.

**Returns**

Constructors have no return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`copy`](#copy) · [`combine`](#combine) · [ExBox](ExBox.md) · [Examples](#examples)

## combine

**Synopsis**

```cpp
#include <ex2.h>

void combine(const ExRegion& srcrgn);
void combine(const ExBox& box);
```

**Arguments**

- `srcrgn` — Input region.
- `box` — Input box with exclusive right and bottom edges.

**Library**

`libex2`

**Description**

Replaces the region with the union. Empty input has no effect. Combine a marker’s old and new boxes to repaint both positions while skipping the gap.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`intersect`](#intersect) · [`subtract`](#subtract) · [`ExBox::join`](ExBox.md#join) · [Examples](#examples)

## intersect

**Synopsis**

```cpp
#include <ex2.h>

void intersect(const ExRegion& srcrgn);
void intersect(const ExBox& box);
```

**Arguments**

- `srcrgn` — Input region.
- `box` — Input box with exclusive right and bottom edges.

**Library**

`libex2`

**Description**

Keeps only pixels in both operands. An empty box empties the result. Use this to clip a damaged area to window bounds.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`empty`](#empty) · [`contain`](#contain) · [`ExBox::intersect`](ExBox.md#intersect) · [Examples](#examples)

## subtract

**Synopsis**

```cpp
#include <ex2.h>

void subtract(const ExRegion& srcrgn);
void subtract(const ExBox& box);
```

**Arguments**

- `srcrgn` — Input region.
- `box` — Input box with exclusive right and bottom edges.

**Library**

`libex2`

**Description**

Removes pixels covered by the argument. Empty input has no effect. Subtract an inner rectangle from an outer one to make a hollow frame.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`combine`](#combine) · [`x_or`](#x_or) · [`ExBox::inset`](ExBox.md#inset) · [Examples](#examples)

## x_or

**Synopsis**

```cpp
#include <ex2.h>

void x_or(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — Input region.

**Library**

`libex2`

**Description**

Replaces this region with pixels in exactly one operand. Equal regions give an empty result. Convert a single box explicitly with `rgn.x_or(ExRegion(box))`.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`combine`](#combine) · [`subtract`](#subtract) · [Examples](#examples)

## contain

**Synopsis**

```cpp
#include <ex2.h>

bool contain(int32 x, int32 y) const noexcept;
ExOverlap contain(const ExBox& box) const noexcept;
```

**Arguments**

- `x`, `y` — Pixel to test.
- `box` — Input box with exclusive right and bottom edges.

**Library**

`libex2`

**Description**

A point is tested against the individual rectangles, excluding holes inside the bounds. Compare the box result with an enumerator. Use `update.contain(box) != Ex_OverlapOut` to decide whether to repaint.

**Returns**

A point inside returns `true`. The box result is `Ex_OverlapIn` (0) for full coverage, `Ex_OverlapOut` (1) for no overlap, or `Ex_OverlapPart` (2) for partial coverage. A Boolean test would treat full coverage as `false`.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`intersect`](#intersect) · [`getClipRect`](#getcliprect) · [Examples](#examples)

## empty

**Synopsis**

```cpp
#include <ex2.h>

bool empty() const noexcept;
```

**Library**

`libex2`

**Description**

Checks the rectangle count. The bounds alone may still describe the region before `setEmpty()`.

**Returns**

Returns `true` if `n_boxes == 0`.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`getClipRect`](#getcliprect) · [`setEmpty`](#setempty) · [Examples](#examples)

## equal

**Synopsis**

```cpp
#include <ex2.h>

bool equal(const ExRegion& rgn) const noexcept;
bool operator==(const ExRegion& rgn) const noexcept;
bool operator==(const ExBox& box) const noexcept;
```

**Arguments**

- `rgn` — Region to compare.
- `box` — Input box with exclusive right and bottom edges.

**Library**

`libex2`

**Description**

Compares counts, bounds, and individual rectangles. Two empty regions compare equal even with different prior bounds. Equality with a box requires a single rectangle.

**Returns**

Returns `true` for a match.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`empty`](#empty) · [`copy`](#copy) · [Examples](#examples)

## getClipRect

**Synopsis**

```cpp
#include <ex2.h>

void getClipRect(ExBox& box) const noexcept;
```

**Arguments**

- `box` — Receives the bounding box.

**Library**

`libex2`

**Description**

Copies the smallest enclosing box, `extent`. It also spans holes. Check `empty()` first because `setEmpty()` retains the previous bounds.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`empty`](#empty) · [`getRects`](#getrects) · [Examples](#examples)

## getRects

**Synopsis**

```cpp
#include <ex2.h>

void getRects(ExBox** boxes, int32* n_boxes) const;
```

**Arguments**

- `boxes` — Address of the pointer that receives a new array.
- `n_boxes` — Address that receives the count.

**Library**

`libex2`

**Description**

Supply both output addresses. The copied array remains valid after the region changes. Read the reported number of entries and release the copy with `std::free()`. The region owns its separate `rgn.boxes` array.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`getClipRect`](#getcliprect) · [`copy`](#copy) · [Examples](#examples)

## move

**Synopsis**

```cpp
#include <ex2.h>

void move(int32 dx, int32 dy) noexcept;
void move(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — Changes along each axis in pixels. The point overload uses `pt.x` and `pt.y`.

**Library**

`libex2`

**Description**

Translates the rectangles and their bounds. Copy a local widget region, then call `rgn.move(wgt->calcRect().u.pt)` to convert it to window coordinates.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`copy`](#copy) · [`shrink`](#shrink) · [Examples](#examples)

## shrink

**Synopsis**

```cpp
#include <ex2.h>

void shrink(int32 dx, int32 dy);
void shrink(const ExPoint& pt);
```

**Arguments**

- `dx`, `dy`, `pt` — Changes along each axis in pixels. The point overload uses `pt.x` and `pt.y`.

**Library**

`libex2`

**Description**

Works independently on each axis. Positive distances move both edges inward, and negative ones expand the region. `shrink(2, 1)` reduces a rectangle’s width by four and height by two. Thin features can disappear.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`empty`](#empty) · [`move`](#move) · [Examples](#examples)

## setRect

**Synopsis**

```cpp
#include <ex2.h>

void setRect(const ExBox& box) noexcept;
```

**Arguments**

- `box` — Input box with exclusive right and bottom edges.

**Library**

`libex2`

**Description**

Replaces the old region with one box. An empty input only resets the count to zero.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`setEmpty`](#setempty) · [`combine`](#combine) · [Examples](#examples)

## setEmpty

**Synopsis**

```cpp
#include <ex2.h>

void setEmpty() noexcept;
```

**Library**

`libex2`

**Description**

Sets the count to zero while retaining storage and prior bounds. Retaining the storage lets the next frame reuse the allocation.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`clear`](#clear) · [`getClipRect`](#getcliprect) · [Examples](#examples)

## copy

**Synopsis**

```cpp
#include <ex2.h>

void copy(const ExRegion& srcrgn);
ExRegion& operator=(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — Input region.

**Library**

`libex2`

**Description**

Copies rectangles and bounds. Changes to the copy leave the source intact. Self-assignment has no effect.

**Returns**

`copy()` returns nothing. Assignment returns a reference to the destination.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`ExRegion`](#exregion) · [`getRects`](#getrects) · [Examples](#examples)

## clear

**Synopsis**

```cpp
#include <ex2.h>

void clear() noexcept;
```

**Library**

`libex2`

**Description**

Releases the dynamic array and zeroes the bounds and count. Discard any borrowed `boxes` pointer.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that no other thread accesses the region while a thread modifies it.

**See also**

[`setEmpty`](#setempty) · [`copy`](#copy) · [Examples](#examples)

## Examples

Subtract the interior of a 20 × 12 box and count pixels in the two-pixel border. Copy the rectangles before emptying the original region.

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

The output is `boxes=4 pixels=112`. The inner 16 × 8 pixels are excluded.

Set `example=ExRegion` in [Run standalone examples](README.md#run-standalone-examples).

[Back to top](#exregion-api) · [API index](README.md)
