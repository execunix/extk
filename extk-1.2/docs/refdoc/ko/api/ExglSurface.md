# ExglSurface 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExglSurface.md)

EXGL은 [ExImage](ExImage.md)를 표면으로 사용합니다. `ExglSurface`의 정적 멤버 함수는 ARGB32 표면을 생성하고 참조를 관리합니다. 이미 초기화한 이미지와 [ExCanvas::fbo](ExCanvas.md#fbo)는 주소를 그대로 넘기고 사용하는 동안 소유자가 유지합니다.

[libex2/exgl/exglsurface.h](../../../../libex2/exgl/exglsurface.h) · [libex2/exgl/exglsurface.cpp](../../../../libex2/exgl/exglsurface.cpp)

[`create`](#create) · [`createForData`](#createfordata) · [`strideForWidth`](#strideforwidth) · [`status`](#status) · [`retain`](#retain) · [`release`](#release) · [`markDirty`](#markdirty)

## create

**Synopsis**

```cpp
#include <exglsurface.h>

static ExImage* create(ExglFormat format, int width, int height);
```

**Arguments**

`format`은 `ExglFormat::Argb32`입니다. `width`와 `height`는 픽셀 단위의 양수입니다.

**Library**

`libex2` · EXGL

**Description**

이미지 객체와 픽셀 버퍼를 할당하고 모든 픽셀을 투명한 검은색으로 초기화합니다. 마지막 참조를 해제하면 픽셀 버퍼도 해제합니다.

**Returns**

성공하면 참조 하나를 가진 `ExImage*`를 반환합니다. 인자가 잘못되거나 메모리 할당에 실패하면 `nullptr`를 반환합니다.

**Classification**

같은 이미지의 참조와 픽셀에 동시에 접근할 때는 호출자가 동기화합니다.

**See also**

[createForData](#createfordata) · [release](#release) · [Examples](#examples)

## createForData

**Synopsis**

```cpp
#include <exglsurface.h>

static ExImage* createForData(uint8* data, ExglFormat format, int width, int height, int stride);
```

**Arguments**

`format`은 `ExglFormat::Argb32`입니다. `width`와 `height`는 픽셀 단위의 양수입니다. `data`는 쓰기 가능한 픽셀 버퍼의 시작 주소이고 `stride`는 여백을 포함한 한 행의 바이트 수입니다.

**Library**

`libex2` · EXGL

**Description**

이미지 객체를 만들고 알파를 미리 곱한 ARGB32 픽셀을 복사 없이 빌립니다. 주소와 행 크기는 4바이트 경계에 맞춥니다. `stride`는 [strideForWidth()](#strideforwidth)가 반환한 최소 크기 이상이어야 합니다. 0은 허용하지 않습니다.

버퍼 크기를 인자로 받지 않으므로 호출자가 `stride * height`바이트 이상을 확보하고 마지막 참조를 해제할 때까지 유지합니다. 전체 바이트 수는 `INT32_MAX` 이하여야 합니다.

**Returns**

성공하면 참조 하나를 가진 `ExImage*`를 반환합니다. 인자가 잘못되거나 메모리 할당에 실패하면 `nullptr`를 반환합니다.

**Classification**

같은 이미지의 참조와 픽셀에 동시에 접근할 때는 호출자가 동기화합니다.

**See also**

[ExImage::init](ExImage.md#init) · [release](#release) · [Examples](#examples)

## strideForWidth

**Synopsis**

```cpp
#include <exglsurface.h>

static int strideForWidth(ExglFormat format, int width) noexcept;
```

**Arguments**

`format`은 `ExglFormat::Argb32`이고 `width`는 픽셀 단위의 폭입니다.

**Library**

`libex2` · EXGL

**Description**

한 행에 필요한 최소 바이트 수를 계산합니다.

**Returns**

지원하는 형식에서 폭이 양수이고 결과가 `INT32_MAX` 이하면 `width * 4`를 반환합니다. 그 밖에는 -1을 반환합니다.

**Classification**

이미지 상태에 접근하지 않습니다.

**See also**

[createForData](#createfordata) · [Examples](#examples)

## status

**Synopsis**

```cpp
#include <exglsurface.h>

static ExglStatus status(const ExImage* surface) noexcept;
```

**Arguments**

`surface`는 검사할 이미지의 주소입니다.

**Library**

`libex2` · EXGL

**Description**

ARGB32 형식, 폭과 높이, 행 크기, 주소 정렬과 전체 바이트 수를 검사합니다.

**Returns**

유효하면 `ExglStatus::Ok`를 반환합니다. 이미지나 픽셀 포인터가 비어 있으면 `ExglStatus::NullPointer`, 그 밖의 오류에는 `ExglStatus::InvalidSize`를 반환합니다.

**Classification**

같은 이미지의 참조와 픽셀에 동시에 접근할 때는 호출자가 동기화합니다.

**See also**

[ExglStatus](AppGl.md#exglstatus) · [ExglCtx::create](AppGl.md#exglctxcreate) · [Examples](#examples)

## retain

**Synopsis**

```cpp
#include <exglsurface.h>

static ExImage* retain(ExImage* surface) noexcept;
```

**Arguments**

`surface`는 이미지의 주소 또는 `nullptr`입니다.

**Library**

`libex2` · EXGL

**Description**

`create()`와 `createForData()`로 생성한 이미지의 참조를 하나 늘립니다. 일반 `ExImage`의 수명은 연장되지 않습니다.

**Returns**

전달받은 포인터를 그대로 반환합니다.

**Classification**

같은 이미지의 참조와 픽셀에 동시에 접근할 때는 호출자가 동기화합니다.

**See also**

[release](#release) · [ExglCtx::create](AppGl.md#exglctxcreate) · [Examples](#examples)

## release

**Synopsis**

```cpp
#include <exglsurface.h>

static void release(ExImage* surface) noexcept;
```

**Arguments**

`surface`는 이미지의 주소 또는 `nullptr`입니다.

**Library**

`libex2` · EXGL

**Description**

두 생성 함수에서 받은 참조나 `retain()`으로 추가한 참조를 하나 해제합니다. 마지막 참조를 해제하면 이미지 객체를 삭제합니다. 외부 버퍼는 호출자가 관리합니다. 일반 `ExImage`와 `nullptr`에는 아무 작업도 하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

같은 이미지의 참조와 픽셀에 동시에 접근할 때는 호출자가 동기화합니다.

**See also**

[retain](#retain) · [create](#create) · [createForData](#createfordata) · [Examples](#examples)

## markDirty

**Synopsis**

```cpp
#include <exglsurface.h>

static void markDirty(ExImage* surface) noexcept;
```

**Arguments**

`surface`는 이미지의 주소 또는 `nullptr`입니다.

**Library**

`libex2` · EXGL

**Description**

픽셀을 직접 수정한 뒤 `ExglSurface::markDirty(&image)`를 호출하면 알파 분류 기록을 지웁니다. `nullptr`는 무시합니다. EXGL은 픽셀을 동기식으로 기록합니다. 화면 갱신은 별도로 [damage()](ExWidget.md#damage)로 요청합니다.

픽셀을 직접 바꿀 이미지에는 [ExImage::markReadOnly()](ExImage.md#markreadonly)를 사용하지 않습니다. `ExImage`와 EXGL의 픽셀 쓰기 함수는 알파 분류를 직접 무효화합니다.

**Returns**

반환값이 없습니다.

**Classification**

같은 이미지의 참조와 픽셀에 동시에 접근할 때는 호출자가 동기화합니다.

**See also**

[ExImage](ExImage.md) · [ExCanvas::init](ExCanvas.md#init) · [Examples](#examples)

## Examples

컨텍스트가 대상 이미지를 참조하므로 생성할 때 받은 참조를 먼저 해제할 수 있습니다. 2×2 영역을 빨간색으로 채우고 두 번째 행의 마지막 픽셀과 행 끝 여백을 확인합니다.

```cpp
#include <extk2.h>

int main()
{
    uint32 pixels[2][3] = {};
    auto* const image = ExglSurface::createForData(
        reinterpret_cast<uint8*>(pixels), ExglFormat::Argb32, 2, 2, sizeof(pixels[0]));
    if (!image) return 1;
    ExglCtx* const gc = ExglCtx::create(image);
    ExglSurface::release(image);
    if (!gc) return 1;
    gc->setSourceRgb(1., 0., 0.);
    gc->paint();
    ExglCtx::destroy(gc);
    return pixels[1][1] == 0xffff0000U && pixels[1][2] == 0 ? 0 : 1;
}
```
