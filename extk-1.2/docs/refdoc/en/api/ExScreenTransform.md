# ExScreenTransform class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExScreenTransform.md)

Map drawing coordinates to a rotated or flipped display and touch positions back to logical coordinates.

[libex2/extk/exscreen.h](../../../../libex2/extk/exscreen.h) · [libex2/extk/exscreen.cpp](../../../../libex2/extk/exscreen.cpp)

[`ExScreenTransform`](#exscreentransform) · [`setPhysicalSize`](#setphysicalsize) · [`setRotation`](#setrotation) · [`setFlip`](#setflip) · [`physicalSize`](#physicalsize) · [`logicalSize`](#logicalsize) · [`toPhysical`](#tophysical) · [`toLogical`](#tological) · [`matrix`](#matrix)

## ExScreenTransform

Create a transform between logical and physical screen coordinates.

**Synopsis**

```cpp
#include <extk2.h>

ExScreenTransform() noexcept = default;

ExScreenTransform(int32 width, int32 height, int32 degrees = 0) noexcept;
```

**Arguments**

- `width` — The physical screen width in pixels before rotation.
- `height` — The physical screen height in pixels before rotation.
- `degrees` — The clockwise rotation in multiples of 90 degrees.

**Library**

`libex2`

**Description**

The default size is 0 × 0 with zero rotation and no flips. When given a size, the constructor calls `setPhysicalSize()` followed by `setRotation()`. An unsupported angle leaves the rotation at zero.

**Returns**

Constructors have no return value.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::setPhysicalSize`](ExScreenTransform.md#setphysicalsize) · [`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExScreenTransform::setFlip`](ExScreenTransform.md#setflip) · [Examples](#examples)

## setPhysicalSize

Set the actual size of the output device.

**Synopsis**

```cpp
#include <extk2.h>

void setPhysicalSize(int32 width, int32 height) noexcept;
```

**Arguments**

- `width` — The physical screen width in pixels before rotation.
- `height` — The physical screen height in pixels before rotation.

**Library**

`libex2`

**Description**

Replaces each negative dimension with zero. Preserves the rotation and flip settings. When the display changes, call this function and query `logicalSize()` again before laying out widgets.

**Returns**

No return value.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::physicalSize`](ExScreenTransform.md#physicalsize) · [`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [Examples](#examples)

## setRotation

Change the rotation used to display the logical screen.

**Synopsis**

```cpp
#include <extk2.h>

bool setRotation(int32 degrees) noexcept;
```

**Arguments**

- `degrees` — The clockwise rotation in multiples of 90 degrees.

**Library**

`libex2`

**Description**

Accepts negative angles and angles of 360° or more. For example, −90° is equivalent to 270°. Leaves the physical screen size and flip settings unchanged.

**Returns**

For a multiple of 90°, stores the normalized angle and returns `true`. Otherwise, retains the previous angle and returns `false`.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [`ExScreenTransform::setFlip`](ExScreenTransform.md#setflip) · [`ExScreenTransform::matrix`](ExScreenTransform.md#matrix) · [Examples](#examples)

## setFlip

Flip the rotated output along the physical screen axes.

**Synopsis**

```cpp
#include <extk2.h>

void setFlip(bool horizontal, bool vertical) noexcept;
```

**Arguments**

- `horizontal` — `true` swaps left and right.
- `vertical` — `true` swaps top and bottom.

**Library**

`libex2`

**Description**

Replaces both settings together. Call `setFlip(false, false)` to disable both flips. The arguments refer to the physical screen axes even at rotations of 90° or 270°.

**Returns**

No return value.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [Examples](#examples)

## physicalSize

Get the actual size of the output device.

**Synopsis**

```cpp
#include <extk2.h>

ExSize physicalSize() const noexcept;
```

**Library**

`libex2`

**Description**

Reports the last physical size specified, regardless of rotation or flips.

**Returns**

An `ExSize` containing the width and height in pixels.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::logicalSize`](ExScreenTransform.md#logicalsize) · [`ExScreenTransform::setPhysicalSize`](ExScreenTransform.md#setphysicalsize) · [Examples](#examples)

## logicalSize

Get the logical screen size for widget layout.

**Synopsis**

```cpp
#include <extk2.h>

ExSize logicalSize() const noexcept;
```

**Library**

`libex2`

**Description**

A rotation of 90° or 270° swaps the physical width and height. At 0° or 180°, the logical and physical sizes match. Flips have no effect on size.

**Returns**

An `ExSize` containing the logical screen dimensions in pixels.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::physicalSize`](ExScreenTransform.md#physicalsize) · [`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExWindow::init`](ExWindow.md#init) · [Examples](#examples)

## toPhysical

Convert logical coordinates to physical coordinates.

**Synopsis**

```cpp
#include <extk2.h>

ExPoint toPhysical(const ExPoint& pixel) const noexcept;

ExBox toPhysical(const ExBox& box) const noexcept;
```

**Arguments**

- `pixel` — A zero-based pixel index on the logical screen.
- `box` — A rectangle `[l, r) × [t, b)` that excludes its right and bottom edges.

**Library**

`libex2`

**Description**

After a successful render, convert each `ExBox` in [`painted`](ExWindow.md#render) to obtain the areas to copy to the display. Points are pixel indices. The right and bottom edges of a box are exclusive boundaries. With only a horizontal flip on a display of width `W`, pixel `x` maps to `W - 1 - x` and interval `[l, r)` maps to `[W - r, W - l)`.

The transform maps both corners of a box and orders them with [`sort()`](ExBox.md#sort). It also transforms out-of-range coordinates. Clip the result to the screen before accessing device memory.

**Returns**

An `ExPoint` or `ExBox` in physical coordinates. An empty rectangle yields `ExBox(0)`.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::toLogical`](ExScreenTransform.md#tological) · [`ExScreenTransform::matrix`](ExScreenTransform.md#matrix) · [Examples](#examples)

## toLogical

Convert physical coordinates to logical coordinates.

**Synopsis**

```cpp
#include <extk2.h>

ExPoint toLogical(const ExPoint& pixel) const noexcept;

ExBox toLogical(const ExBox& box) const noexcept;
```

**Arguments**

- `pixel` — A zero-based pixel index on the physical screen.
- `box` — A rectangle `[l, r) × [t, b)` that excludes its right and bottom edges.

**Library**

`libex2`

**Description**

Use this function to map touch input to widget coordinates. It first reverses the physical flips and then the rotation. Points represent pixel indices, so flipping an axis requires a one-pixel adjustment. For rectangles, the transform maps both edges on each axis and orders them. It also maps off-screen coordinates. Clip the result if necessary.

**Returns**

An `ExPoint` or `ExBox` in logical coordinates. An empty rectangle yields `ExBox(0)`.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExScreenTransform::matrix`](ExScreenTransform.md#matrix) · [Examples](#examples)

## matrix

Create a Cairo matrix that maps logical boundaries to physical boundaries.

**Synopsis**

```cpp
#include <extk2.h>

exgl_matrix_t matrix() const noexcept;
```

**Library**

`libex2`

**Description**

The matrix combines the current rotation and physical axis flips. It maps pixel boundaries, so a horizontal flip across a width of 800 maps boundary 0 to 800. To map pixel index 0 to 799, use `toPhysical(ExPoint)`.

**Returns**

A `exgl_matrix_t` containing the transformation coefficients and translation offsets.

**Classification**

Coordinate conversion. No display device or event loop is required.

**See also**

[`ExScreenTransform::toPhysical`](ExScreenTransform.md#tophysical) · [`ExScreenTransform::setRotation`](ExScreenTransform.md#setrotation) · [`ExScreenTransform::setFlip`](ExScreenTransform.md#setflip) · [Examples](#examples)

## Examples

![A clockwise quarter turn maps the top-left logical pixel to the top-right panel pixel (799, 0).](img/ExScreenTransform.svg)

Rotate an 800 × 480 panel 90° clockwise. Check where the first pixel appears and which logical coordinates a touch at that position returns.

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

Pixel columns run from `0` through `799`. The right edge of the last column is `800`, so the origin maps to pixel `(799, 0)` but the Cairo matrix places the boundary at `(800, 0)`. Use `toLogical(ExPoint)` for touch coordinates.

[screen.cpp](../../../../libex2/exux/tests/screen.cpp) · [Back to top](#exscreentransform-class) · [API index](README.md)
