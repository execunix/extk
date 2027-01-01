# ExBox struct

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExBox.md)

Use `ExRect` to specify a widget’s area by its top-left corner, width, and height. Use `ExBox` to define the drawing bounds by the coordinates of the four edges.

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

- `i` — Value for both coordinates.
- `x`, `y` — Horizontal and vertical position.

**Library**

`libex2`

**Description**

Represents a position or displacement. The default constructor leaves both coordinates uninitialized. Use `ExPoint(0)` for the origin.

**Returns**

Constructors have no return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`ExRect`](#exrect) · [`move`](#move) · [Examples](#examples)

## ExSize

**Synopsis**

```cpp
#include <extk2.h>

ExSize() noexcept;
ExSize(int32 i) noexcept;
ExSize(int32 w, int32 h) noexcept;
```

**Arguments**

- `i` — Value for both dimensions.
- `w`, `h` — Width and height in pixels.

**Library**

`libex2`

**Description**

The default constructor leaves the dimensions uninitialized. `ExSize(16)` gives a 16 × 16 size. Negative values are stored as supplied. Check `empty()` before use.

**Returns**

Constructors have no return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`ExRect`](#exrect) · [`empty`](#empty) · [Examples](#examples)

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

`clamp()` sets each negative dimension to zero. For example, `ExSize(-2, 4)` becomes `(0, 4)`. [`ExScreenTransform::setPhysicalSize()`](ExScreenTransform.md#setphysicalsize) uses the same adjustment.

**Returns**

`clamp()` returns no value. `zero()` returns `true` only if **both** dimensions are zero. For `(0, 4)`, `zero()` returns `false` and `empty()` returns `true`.

**Classification**

Coordinate calculation. No display device or event loop is required.

**See also**

[`ExSize`](#exsize) · [`empty`](#empty) · [Examples](#examples)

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

- `i` — Value for all four fields.
- `x`, `y`, `pt` — Upper-left position.
- `w`, `h`, `sz` — Width and height.
- `bx` — Box to convert to position and size.

**Library**

`libex2`

**Description**

Widgets use this rectangle for `area`. Access the same position and size with `u.pt` and `u.sz`. Assigning an `ExBox` computes width as `r - l` and height as `b - t`. After default construction, supply values or call `init0()` to zero the fields.

**Returns**

Assignment returns a reference to the destination. Constructors have no return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`ExBox`](#exbox) · [`set`](#set) · [`contain`](#contain) · [Examples](#examples)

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

- `i` — Coordinate for all four edges.
- `l`, `t`, `ul` — Upper-left corner.
- `r`, `b`, `lr` — Lower-right boundary.
- `rc` — Rectangle to convert.

**Library**

`libex2`

**Description**

A box is a building block of a region. Read its corners with `u.ul` and `u.lr`. Assigning `ExRect(10, 20, 30, 40)` produces `ExBox(10, 20, 40, 60)`. The last included pixel is (39, 59). Default construction leaves all edges uninitialized. Use `ExBox(0)` for an empty box.

**Returns**

Assignment returns a reference to the destination. Constructors have no return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`ExRect`](#exrect) · [`intersect`](#intersect) · [`ExRegion::combine`](ExRegion.md#combine) · [Examples](#examples)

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

If the left edge exceeds the right edge, `sort()` swaps `l` and `r`. If the top exceeds the bottom, it swaps `t` and `b`. Use it to order the boundaries when [rotation or reflection](ExScreenTransform.md#tophysical) reverses the two corners.

Sorting `ExBox(6, 4, 2, 1)` gives `[2, 6) × [1, 4)`. A box of zero width or height stays empty.

**Returns**

`sort()` updates the box in place and returns no value.

**Classification**

Coordinate calculation. No display device or event loop is required.

**See also**

[`ExBox`](#exbox) · [`valid`](#valid) · [`empty`](#empty) · [Examples](#examples)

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

- `x`, `y`, `pt` — Position.
- `w`, `h`, `sz` — Size.
- `l`, `t`, `r`, `b`, `ul`, `lr` — Four edges or two corners.

**Library**

`libex2`

**Description**

`set()` replaces every field. `init0()` zeroes all four fields. The last two integers supply dimensions for `ExRect` and edge coordinates for `ExBox`. Reversed edges stay in the supplied order.

**Returns**

`set()` returns a reference to the modified object. `init0()` returns nothing.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`ExRect`](#exrect) · [`ExBox`](#exbox) · [`valid`](#valid) · [Examples](#examples)

## move

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
void move(int32 dx, int32 dy) noexcept;
void move(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — Changes along each axis in pixels. The point overload uses `pt.x` and `pt.y`.

**Library**

`libex2`

**Description**

Adds `dx` and `dy` to the position while preserving size. `move(3, -2)` shifts right three pixels and up two.

**Returns**

No return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`offset`](#offset) · [`ExRegion::move`](ExRegion.md#move) · [Examples](#examples)

## inset

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
void inset(int32 dx, int32 dy) noexcept;
void inset(const ExPoint& pt) noexcept;
```

**Arguments**

- `dx`, `dy`, `pt` — Changes along each axis in pixels. The point overload uses `pt.x` and `pt.y`.

**Library**

`libex2`

**Description**

Moves opposite edges inward. Width decreases by `2 * dx` and height by `2 * dy`. Negative distances expand the rectangle. Check `valid()` for an empty or inverted result.

**Returns**

No return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`valid`](#valid) · [`ExRegion::shrink`](ExRegion.md#shrink) · [Examples](#examples)

## offset

**Synopsis**

```cpp
#include <extk2.h>

// ExRect, ExBox
void offset(int32 l, int32 t, int32 r, int32 b) noexcept;
```

**Arguments**

- `l`, `t`, `r`, `b` — Displacements of the left, top, right, and bottom edges.

**Library**

`libex2`

**Description**

Adds an independent displacement to each edge. `offset(2, 0, 0, 0)` moves only the left edge right, reducing width by two. Use `move()` to translate the rectangle.

**Returns**

No return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`move`](#move) · [`inset`](#inset) · [Examples](#examples)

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

- `px`, `py`, `pt` — Two valid output addresses or a point to receive the result.

**Library**

`libex2`

**Description**

Uses integer division. The horizontal center is `x + w / 2` for `ExRect` and `(l + r) / 2` for `ExBox`. For negative coordinates, the two results can differ by one pixel.

**Returns**

The no-argument overload returns the center. The others write it to the outputs.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`ExPoint`](#expoint) · [`contain`](#contain) · [Examples](#examples)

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

- `pt`, `x`, `y` — Test point or rectangle origin.
- `rc`, `w`, `h` — Rectangle to test or its dimensions.
- `bx`, `l`, `t`, `r`, `b` — Test box or its four edges.

**Library**

`libex2`

**Description**

Includes the left and top edges and excludes the right and bottom. `ExRect(10, 20, 30, 40).contain(40, 20)` returns `false`.

**Returns**

Returns `true` if the point or the entire nonempty rectangle lies inside.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`isIntersect`](#isintersect) · [`ExRegion::contain`](ExRegion.md#contain) · [Examples](#examples)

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

Checks rectangle dimensions or box edge ordering. Test a clipped area before painting it.

**Returns**

Returns `true` when both dimensions are positive.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`empty`](#empty) · [`intersect`](#intersect) · [`exglBitmapFill`](ExImage.md#exglbitmapfill) · [Examples](#examples)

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

For an empty box, the single-value overload of `exglBitmapFill()` applies `value` to the entire image and the two-value overload applies `outside` to the entire image. [`exglBitmapDrawBox()`](ExImage.md#exglbitmapdrawbox) outlines the entire image. Check for an empty box before drawing to skip empty intersections.

**Returns**

Returns `true` if either dimension is zero or negative.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`valid`](#valid) · [`exglBitmapFill`](ExImage.md#exglbitmapfill) · [Examples](#examples)

## intersect

**Synopsis**

```cpp
#include <extk2.h>

bool intersect(const ExBox& bx) noexcept;
bool intersect(int32 l, int32 t, int32 r, int32 b) noexcept;
bool intersect(const ExBox& b1, const ExBox& b2) noexcept;
```

**Arguments**

- `bx`, `l`, `t`, `r`, `b` — Other box or its four edges.
- `b1`, `b2` — Boxes to compare.

**Library**

`libex2`

**Description**

Stores the intersection with the argument or the intersection of the two inputs in this box. On failure it sets `r = l`, zeroing only the width. Initialize even a destination box with `ExBox(0)` before use.

**Returns**

Returns `true` if the boxes share pixels, otherwise `false`.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`isIntersect`](#isintersect) · [`join`](#join) · [`ExRegion::intersect`](ExRegion.md#intersect) · [Examples](#examples)

## isIntersect

**Synopsis**

```cpp
#include <extk2.h>

static bool isIntersect(const ExBox& b1, const ExBox& b2) noexcept;
```

**Arguments**

- `b1`, `b2` — Boxes to compare.

**Library**

`libex2`

**Description**

Tests both inputs without changing them. Boxes that only touch at an edge or corner share no pixels.

**Returns**

Returns `true` if both boxes are nonempty and overlap.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`intersect`](#intersect) · [`contain`](#contain) · [Examples](#examples)

## join

**Synopsis**

```cpp
#include <extk2.h>

void join(const ExBox& bx) noexcept;
void join(int32 l, int32 t, int32 r, int32 b) noexcept;
```

**Arguments**

- `bx`, `l`, `t`, `r`, `b` — Other box or its four edges.

**Library**

`libex2`

**Description**

Replaces this box with the smallest box enclosing both. An empty argument is ignored. An empty destination copies a valid argument. Use `ExRegion::combine()` to keep the gap between disjoint boxes unpainted.

**Returns**

No return value.

**Classification**

Integer geometry on Linux and Windows. Call from any thread.

**See also**

[`intersect`](#intersect) · [`ExRegion::combine`](ExRegion.md#combine) · [Examples](#examples)

## Examples

Inset an 80 × 24 title bar by four pixels on each side, then clip its right edge at x = 64.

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

The output is `60 x 16, center=(34,12)`. Pixel (63, 19) is inside and (64, 19) is outside.

Set `example=ExBox` in [Run standalone examples](README.md#run-standalone-examples).

[Back to top](#exbox-struct) · [API index](README.md)
