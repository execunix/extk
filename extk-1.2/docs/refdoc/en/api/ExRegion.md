# ExRegion struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExRegion.md)

Represent a damaged region as a list of nonoverlapping rectangles. Each set operation replaces the original region with the result.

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

- `box` — Input box with exclusive right and bottom edges.
- `srcrgn` — Input region.
- `buffer` — Exclusive storage for at most `Count` boxes per band array.
  Keep it alive until the region is destroyed.

**Library**

`libex2`

**Description**

The default constructor creates an empty region. A valid box produces one rectangle, and an empty box produces none. Copy construction gives an independent region. Read the count from `n_boxes`, each rectangle from `boxes[i]`, and the bounds from `extent`. Treat these fields as read-only. Modifying the region may relocate the array.

Call `bindStorage()` once on an empty region.
The storage has two arrays of `Count` boxes each.
A sweep reads one array and writes to the other.
The binding survives `clear()`, `setEmpty()`, and assignment.
Copy construction uses the default allocator.
For a bounded copy, bind the destination before calling `copy()`.

If even an intermediate array exceeds capacity, the destination becomes empty
and `overflowed()` returns `true`.
The affected region records the fault.
Discard the failed result and request a complete redraw with `setRect(bounds)`.
Only use a larger rectangle for damage tracking.
Recompute exact clipping or opacity with sufficient storage.
`clear()`, `setEmpty()`, and `setRect()` reset the fault.

A default region stores one box directly in `extent`. For multiple boxes, it searches the [shared pool](../../../../libex2/extk/exregion.cpp) from the smallest suitable block size upward. The current pool has 64 blocks of 12 boxes, 16 of 64, and 8 of 256. An operation may need space for both input and output at once, so the final box count alone cannot predict storage needs.

`empty()` tests only `n_boxes == 0`. Check `overflowed()` first to distinguish an empty result from a storage failure. Combining a failed region into another region propagates the failure to the destination.

**Returns**

`bindStorage()` returns `false` for a nonempty or already bound destination,
or if another region holds the same storage.
`overflowed()` reports failure of a region operation due to insufficient shared or bound storage.
`ExRegion::poolFailed()` stays `true` after a failure to acquire or return a shared block. Overflow in bound storage does not affect this record.
Temporary shortages can clear once blocks become available. An invalid block return disables further use of the pool. Check [`ExWindow::render()`](ExWindow.md#render) for the result of a particular frame.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`copy`](#copy) · [`combine`](#combine) · [ExBox](ExBox.md) · [Examples](#examples)

## combine

**Synopsis**

```cpp
#include <extk2.h>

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

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`intersect`](#intersect) · [`subtract`](#subtract) · [`ExBox::join`](ExBox.md#join) · [Examples](#examples)

## intersect

**Synopsis**

```cpp
#include <extk2.h>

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

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`empty`](#empty) · [`contain`](#contain) · [`ExBox::intersect`](ExBox.md#intersect) · [Examples](#examples)

## subtract

**Synopsis**

```cpp
#include <extk2.h>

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

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`combine`](#combine) · [`x_or`](#x_or) · [`ExBox::inset`](ExBox.md#inset) · [Examples](#examples)

## x_or

**Synopsis**

```cpp
#include <extk2.h>

void x_or(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — Input region.

**Library**

`libex2`

**Description**

Replaces this region with pixels in exactly one operand. Equal regions give an empty result. The sweep reads both inputs directly, so the source need not fit in the destination storage if the result fits. Convert a single box explicitly with `rgn.x_or(ExRegion(box))`.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`combine`](#combine) · [`subtract`](#subtract) · [Examples](#examples)

## contain

**Synopsis**

```cpp
#include <extk2.h>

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

For a point, returns `true` if the point lies inside the region. For a box, returns `Ex_OverlapIn` (0) for full coverage, `Ex_OverlapOut` (1) for no overlap, or `Ex_OverlapPart` (2) for partial coverage. Compare the result with the enumeration constants. A Boolean test treats full coverage as `false`.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`intersect`](#intersect) · [`getClipRect`](#getcliprect) · [Examples](#examples)

## empty

**Synopsis**

```cpp
#include <extk2.h>

bool empty() const noexcept;
```

**Library**

`libex2`

**Description**

Checks the rectangle count. A failed operation also leaves an empty region. Check `overflowed()` to distinguish a capacity error.

**Returns**

Returns `true` if `n_boxes == 0`.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`getClipRect`](#getcliprect) · [`setEmpty`](#setempty) · [Examples](#examples)

## equal

**Synopsis**

```cpp
#include <extk2.h>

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

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`empty`](#empty) · [`copy`](#copy) · [Examples](#examples)

## getClipRect

**Synopsis**

```cpp
#include <extk2.h>

void getClipRect(ExBox& box) const noexcept;
```

**Arguments**

- `box` — Receives the bounding box.

**Library**

`libex2`

**Description**

Copies the smallest enclosing box, `extent`. It also spans holes. Check `empty()` before reading the bounds.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`empty`](#empty) · [`getRects`](#getrects) · [Examples](#examples)

## getRects

**Synopsis**

```cpp
#include <extk2.h>

void getRects(ExBox** boxes, int32* n_boxes) const;
[[nodiscard]] bool getRects(ExBox* out, int32 capacity, int32& required) const noexcept;
```

**Arguments**

- `boxes` — Address of the pointer that receives a new array.
- `n_boxes` — Address that receives the count.
- `out` — Caller-owned array. Pass `nullptr` for a size query.
- `capacity` — Available entries in `out`.
- `required` — Destination for the number of boxes.

**Library**

`libex2`

**Description**

The two-argument overload allocates a copy on the heap, even for a bound region.
Release the copy with `std::free()`.
The three-argument overload copies to caller storage without allocating.

**Returns**

The first overload returns no value.
The second writes `n_boxes` to `required`.
It returns `false` without copying on overflow, insufficient capacity,
or a null output with nonempty input.
An empty, valid region accepts a null output and zero capacity.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`getClipRect`](#getcliprect) · [`copy`](#copy) · [Examples](#examples)

## enumSpansintersect

**Synopsis**

```cpp
#include <extk2.h>

typedef void (*ExSpanFunc)(ExSpan* span, void* data);

void enumSpansintersect(const ExSpan* spans, int32 n_spans, bool sorted,
                        ExSpanFunc spanfunc, void* data);
```

**Arguments**

- `spans`, `n_spans` — Array of horizontal spans and its element count.
- `sorted` — Set to `true` only for nondecreasing `y` coordinates.
- `spanfunc`, `data` — Callback for each clipped span and the pointer passed to it.

**Library**

`libex2`

**Description**

In input order, the function clips each horizontal interval `[x, x + w)` to the region and invokes the callback for every nonempty intersection. It skips spans whose width is zero or negative. A gap between two boxes on the same line can produce two callbacks for one input span. With `sorted` set to `true`, the scan skips boxes above the lines already visited.

The callback’s `ExSpan*` points to a temporary object valid only during that call. Copy any values you need later. Leave the region and input array unchanged during enumeration.

**Returns**

No return value. The function skips the callback if the region is empty, `n_spans <= 0`, or either `spans` or `spanfunc` is `nullptr`.

**Classification**

Region traversal. Prevent other threads from modifying the region until this call returns.

**See also**

[`getRects`](#getrects) · [`intersect`](#intersect) · [`ExBox`](ExBox.md#exbox) · [Examples](#examples)

## move

**Synopsis**

```cpp
#include <extk2.h>

void move(int32 dx, int32 dy) noexcept;
void move(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — Changes along each axis in pixels. The point overload uses `pt.x` and `pt.y`.

**Library**

`libex2`

**Description**

Translates the rectangles and their bounds, clipping at the limits of `int32`. Copy a local widget region, then call `rgn.move(wgt->calcRect().u.pt)` to convert it to window coordinates.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`copy`](#copy) · [`shrink`](#shrink) · [Examples](#examples)

## shrink

**Synopsis**

```cpp
#include <extk2.h>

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

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`empty`](#empty) · [`move`](#move) · [Examples](#examples)

## setRect

**Synopsis**

```cpp
#include <extk2.h>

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

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`setEmpty`](#setempty) · [`combine`](#combine) · [Examples](#examples)

## setEmpty

**Synopsis**

```cpp
#include <extk2.h>

void setEmpty() noexcept;
```

**Library**

`libex2`

**Description**

Sets the rectangle count to zero. With [caller storage](#exregion), the region clears its bounds and overflow flag and keeps the binding. With default storage, the region returns any borrowed block to the shared pool. Use [empty()](#empty) to test for an empty region regardless of its bounds.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`clear`](#clear) · [`getClipRect`](#getcliprect) · [Examples](#examples)

## copy

**Synopsis**

```cpp
#include <extk2.h>

void copy(const ExRegion& srcrgn);
ExRegion& operator=(const ExRegion& srcrgn);
```

**Arguments**

- `srcrgn` — Input region.

**Library**

`libex2`

**Description**

Copies rectangles and bounds. Changes to the copy leave the source intact. Self-assignment has no effect.

Check `overflowed()` on the destination after copying. If the source reports overflow or the destination lacks capacity, the destination becomes empty and reports overflow. With fixed storage, a previous overflow on the destination also blocks the copy. Call [clear()](#clear) to reset the flag before retrying.

**Returns**

`copy()` returns nothing. Assignment returns a reference to the destination.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`ExRegion`](#exregion) · [`getRects`](#getrects) · [Examples](#examples)

## clear

**Synopsis**

```cpp
#include <extk2.h>

void clear() noexcept;
```

**Library**

`libex2`

**Description**

Resets the bounds and count to zero. The region keeps caller storage and clears its overflow flag. With default storage, the region returns any borrowed block to the shared pool. Read `boxes` again after the operation.

**Returns**

No return value.

**Classification**

Region operations on Linux and Windows. Synchronize access so that only the thread modifying the region can access it during the change.

**See also**

[`setEmpty`](#setempty) · [`copy`](#copy) · [Examples](#examples)

## Examples

Subtract the center box and export all four bands without heap allocation.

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

Subtract the interior of a 20 × 12 box and count pixels in the two-pixel border. Copy the rectangles before emptying the original region.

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

The output is `boxes=4 pixels=112`. The inner 16 × 8 pixels are excluded.

Set `example=ExRegion` in [Run standalone examples](README.md#run-standalone-examples).

[Back to top](#exregion-struct) · [API index](README.md)
