# ExImage 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExImage.md)

이미지를 불러오고 픽셀을 채우거나 복사합니다. `crs`는 EXGL 표면입니다. 픽셀을 직접 수정한 뒤에는 `exgl_surface_mark_dirty()`를 호출해 EXGL에 변경을 알려주세요.

기본 빌드는 BMP·PNG·JPEG 읽기와 PNG 쓰기를 지원합니다. `CONF_IMAGE_BMP`, `CONF_IMAGE_PNG`, `CONF_IMAGE_JPEG`로 각 코덱을 끌 수 있습니다.

[libex2/extk/eximage.h](../../../../libex2/extk/eximage.h) · [libex2/extk/eximage.cpp](../../../../libex2/extk/eximage.cpp) · [libex2/exgl/exglbitmap.cpp](../../../../libex2/exgl/exglbitmap.cpp) · [libex2/extk/exim-io-jpg.cpp](../../../../libex2/extk/exim-io-jpg.cpp)

[`create`](#create) · [`init`](#init) · [`getBitsSize`](#getbitssize) · [`flushSurface`](#flushsurface) · [`clear`](#clear) · [`load`](#load) · [`loadFd`](#loadfd) · [`savePng`](#savepng) · [`savePngFd`](#savepngfd) · [`getPixel`](#getpixel) · [`setPixel`](#setpixel) · [`fill`](#fill) · [`makeTrans`](#maketrans) · [`makeGhost`](#makeghost) · [`applyOpacity`](#applyopacity) · [`grayscale`](#grayscale) · [`invert`](#invert) · [`flip`](#flip) · [`scaleFrom`](#scalefrom) · [`rotateFrom`](#rotatefrom) · [`exglMarkReadOnly`](#exglmarkreadonly) · [`fillBox`](#fillbox) · [`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [`blit`](#blit) · [`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover)

## create

**Synopsis**

```cpp
#include <extk2.h>

static ExImage* create(int32 width, int32 height, uint32 type);
```

**Arguments**

- `width`, `height` — 양수인 픽셀 너비와 높이입니다.
- `type` — 픽셀 형식입니다. 아래 그리기와 복사에는 32비트 ARGB인 `Ex_IMAGE_DIRECT_8888`을 사용해주세요.

**Library**

`libex2` · EXGL

**Description**

객체를 동적으로 할당하고 `init()`을 호출합니다. 새 픽셀의 값은 정해져 있지 않습니다. 사용 후 `delete`로 해제하거나 `std::unique_ptr<ExImage>`로 관리해주세요.

**Returns**

성공하면 새 객체를 반환합니다. 객체 메모리를 확보하지 못하거나 `init()`이 실패하면 `nullptr`을 반환합니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`init`](#init) · [`clear`](#clear) · [예제](#examples)

## init

**Synopsis**

```cpp
#include <extk2.h>

struct Buffer {
    void* data;
    size_t bytes;
    int32 stride = 0;
};
bool init(int32 width, int32 height, uint32 type);
bool init(int32 width, int32 height, uint32 type, Buffer buffer);
```

**Arguments**

- `width`, `height` — 양수인 픽셀 너비와 높이입니다.
- `type` — 픽셀 형식입니다. 아래 그리기와 복사에는 32비트 ARGB인 `Ex_IMAGE_DIRECT_8888`을 사용해주세요.
- `buffer` — 호출자가 제공하는 쓰기 가능한 픽셀 버퍼입니다.
  `bytes`는 사용할 수 있는 바이트 수입니다.
  `stride`가 0이면 최소 행 크기를 사용하고 양수이면 행 끝 여백까지 포함한 바이트 수입니다.

**Library**

`libex2` · EXGL

**Description**

인자가 세 개이면 픽셀을 저장할 메모리를 할당합니다.
`Buffer`를 넘기면 별도로 할당하지 않고 배열을 빌리며 기존 픽셀을 유지합니다.
시작 주소와 행 간격은 4바이트 경계에 맞춰주세요.
행 간격은 `getBytesPerLine(width, getBitsPerPixel(type))` 이상이어야 합니다.
마지막 행의 여백까지 포함한 `행 간격 × 높이` 바이트가 필요합니다.
전체 바이트 수는 `INT32_MAX` 이하여야 합니다.

`bits + y * bpl`은 y번째 행의 시작 주소입니다.
`bpp`는 픽셀당 비트 수, `bpl`은 행당 바이트 수입니다.
두 방식 모두 `crs`를 만들지 않습니다.
`clear()` 호출 또는 소멸 전까지 빌려준 저장소의 수명과 주소를 유지해주세요.
읽기 전용 플래그 `Ex_ShmemBits`를 바꾸면 안 됩니다.
행 끝 여백을 포함한 버퍼가 서로 겹치면 복사를 건너뛰고
`scaleFrom()`과 `rotateFrom()`은 `false`를 반환합니다.
객체를 복사하거나 이동할 수 없습니다.
재사용할 때는 먼저 `clear()`를 호출해주세요.

**Returns**

초기화에 성공하면 `true`입니다.
이미 버퍼나 표면이 있거나 크기, 형식, 주소, 행 간격, 용량이 유효하지 않으면
기존 상태를 유지하고 `false`를 반환합니다.
인자가 세 개일 때 할당에 실패하면 객체를 비우고 `false`를 반환합니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`create`](#create) · [`clear`](#clear) · [`fillBox`](#fillbox) · [`ExCanvas::init`](ExCanvas.md#init) · [예제](#examples)

## getBitsSize

**Synopsis**

```cpp
#include <extk2.h>

size_t getBitsSize() const noexcept;
```

**Library**

`libex2`

**Description**

`bpl`은 한 행의 바이트 수로 행 끝 여백을 포함합니다. 예를 들어 너비 3픽셀, 높이 2픽셀인 ARGB32 이미지에 16바이트 간격으로 행을 배치하면 32바이트입니다. [`ExCanvas::resize()`](ExCanvas.md#resize)로 폭을 줄여도 행 간격은 유지됩니다.

**Returns**

현재 행 간격과 높이의 곱인 `size_t(bpl) * height`입니다. [`load()`](#load)로 정보만 조회했을 때도 크기를 계산할 수 있으므로 픽셀에 접근하기 전에 `bits`도 확인합니다.

**Classification**

같은 이미지에 여러 스레드가 동시에 접근하지 않도록 동기화합니다.

**See also**

[`init`](#init) · [`loadFd`](#loadfd) · [`ExCanvas::resize`](ExCanvas.md#resize) · [예제](#examples)

## flushSurface

**Synopsis**

```cpp
#include <extk2.h>

void flushSurface() const;
void dirtySurface() const;
```

**Library**

`libex2`

**Description**

두 함수는 [EXGL 표면 함수](../../../../libex2/exgl/exglctx.cpp)에 `crs`를 전달합니다. EXGL은 동기식으로 그리므로 `flushSurface()`는 별도의 대기나 전송을 하지 않습니다. `dirtySurface()`는 연결한 표면의 알파 분류 기록을 지웁니다. 화면 갱신은 별도로 [`damage()`](ExWidget.md#damage)로 요청합니다.

캔버스의 `gc`와 픽셀까지 읽은 이미지는 `crs`가 자기 자신을 가리킵니다. `init()`만 호출한 이미지에서는 `crs`가 `nullptr`이므로 두 함수 모두 아무 작업도 하지 않습니다. 이때 [`exglMarkReadOnly()`](#exglmarkreadonly)를 적용한 이미지의 픽셀을 직접 변경했다면 `exgl_surface_mark_dirty(&image)`로 분류 기록을 지워주세요.

**Returns**

반환값이 없습니다.

**Classification**

같은 이미지에 여러 스레드가 동시에 접근하지 않도록 동기화합니다.

**See also**

[`exglMarkReadOnly`](#exglmarkreadonly) · [`ExCanvas::init`](ExCanvas.md#init) · [예제](#examples)

## clear

**Synopsis**

```cpp
#include <extk2.h>

void clear();
```

**Library**

`libex2` · EXGL

**Description**

표면을 해제하고 이미지가 직접 할당한 픽셀 버퍼만 반환합니다.
빌린 저장소의 소유권은 호출자에게 있습니다.
`crs`와 `bits`를 `nullptr`로, 크기와 형식을 0으로 초기화합니다.
빌려 둔 주소나 이전 표면을 참조하는 그리기 컨텍스트를 먼저 정리해주세요.
파일에서 새 이미지를 읽을 때도 기존 저장소의 연결을 먼저 해제합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`init`](#init) · [`load`](#load) · [예제](#examples)

## load

**Synopsis**

```cpp
#include <extk2.h>

bool load(const char* fname, bool query = false);
```

**Arguments**

- `fname` — 파일 경로입니다. Windows는 UTF-8 경로를 유니코드로 변환해 엽니다.
- `query` — `true`이면 크기와 형식만 조회합니다. 기본값 `false`는 픽셀도 읽습니다.

**Library**

`libex2` · EXGL

**Description**

기존 픽셀과 표면을 먼저 해제합니다. 확장자로 디코더를 고르므로 파일 내용과 확장자를 맞춰주세요. 빌드에서 켠 디코더에 따라 `.png`, `.bmp`, `.jpg`, `.jpeg`, `.jpe`를 읽습니다. 확장자의 대소문자는 구분하지 않습니다. GIF는 지원하지 않습니다. 일반 JPEG는 가로와 세로에 각각 1/2 배율을 요청하며 조회에도 같은 배율을 씁니다. 프로그레시브 JPEG는 거부합니다. 원본 크기가 필요하면 PNG를 사용해주세요. 비압축 BMP는 8·16·24·32비트와 위에서 아래로 저장된 행을 지원합니다.

조회 후 `width`와 `height`는 사용할 수 있지만 `bits`와 `crs`는 `nullptr`입니다. 같은 객체에 `load(fname)`을 호출하면 32비트 ARGB 픽셀과 렌더러의 표면을 준비합니다. PNG는 감마 변환이나 배경색 합성 없이 투명도를 보존하고 색 성분에 알파를 한 번 곱합니다.

`load(path, true)`는 정보 조회가 끝나면 바로 반환합니다. 이때 PNG 색상에 알파를 곱하거나 표면을 만들지 않습니다. 정보 조회에 성공해도 전체 픽셀을 읽을 때 실패할 수 있으므로 실제로 그리기 전에 `load(path)`의 결과를 다시 확인해주세요.

**Returns**

조회나 읽기에 성공하면 `true`입니다. 빈 경로, 확장자 누락, 열기 실패, 미지원 형식, 디코딩 또는 표면 생성 실패 시 `false`입니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`clear`](#clear) · [`blitAlphaOver`](#blitalphaover) · [`cairo_surface_flush()`](AppGl.md#cairo_surface_flush) · [예제](#examples)

## loadFd

**Synopsis**

```cpp
#include <extk2.h>

bool loadFd(ExIoFd file, uint32 imageFormat, bool query = false);
```

**Arguments**

- `file` — 호출자가 연 파일입니다. Linux에서는 파일 디스크립터를, Windows에서는 동기 읽기용 `HANDLE`을 넘깁니다.
- `imageFormat` — `Ex_IMM_BMP`, `Ex_IMM_PNG`, `Ex_IMM_JPG` 중 하나입니다.
- `query` — `true`이면 크기와 형식만 조회합니다.

**Library**

`libex2` · EXGL

**Description**

파일 위치를 저장한 뒤 파일 처음부터 읽습니다. 같은 파일을 다시 열거나 닫지 않습니다. 조회와 디코딩에 실패했을 때도 원래 위치로 복원을 시도합니다. 파이프처럼 위치를 바꿀 수 없는 입력은 지원하지 않습니다. 픽셀 형식과 JPEG 배율은 [`load()`](#load)와 같습니다.

**Returns**

읽기 또는 조회와 위치 복원에 성공하면 `true`입니다. 실패하면 이미지를 비우고 `false`를 반환합니다. 위치를 복원하지 못하면 파일 위치를 다시 확인해주세요.

**Classification**

Linux와 Windows의 이미지 처리. 호출하는 동안 이미지와 파일 위치를 독점해야 합니다. 초기화 단계에서 호출해주세요. 디코더와 픽셀 저장소에서 메모리를 할당할 수 있습니다.

**See also**

[`load`](#load) · [`clear`](#clear) · [디코더 시험](../../../../appdemo/tests/image_decode.cpp)

## savePng

**Synopsis**

```cpp
#include <extk2.h>

bool savePng(const char* fname) const;
```

**Arguments**

- `fname` — UTF-8 출력 파일 경로입니다.

**Library**

`libex2` · EXGL

**Description**

파일을 만들거나 기존 내용을 지우고 RGBA PNG를 기록한 뒤 닫습니다. 알파를 곱하기 전의 색을 한 행씩 복원합니다. 알파가 0이면 RGB도 0입니다. 원래 PNG의 메타데이터와 반올림 전 색은 복원하지 않습니다. 기록 도중 실패하면 불완전한 파일이 남을 수 있습니다.

**Returns**

PNG 기록에 성공하면 `true`, 입력이 유효하지 않거나 할당 또는 기록에 실패하면 `false`입니다.

**Classification**

Linux와 Windows의 파일 출력. libpng와 변환 행에 메모리를 할당합니다. 실시간 처리 구간 밖에서 사용합니다.

**See also**

[`loadFd`](#loadfd) · [`savePngFd`](#savepngfd) · [예제](#examples)

## savePngFd

**Synopsis**

```cpp
#include <extk2.h>

bool savePngFd(ExIoFd file) const;
```

**Arguments**

- `file` — 쓰기 가능한 Linux 파일 디스크립터 또는 Windows의 동기 파일 핸들입니다.

**Library**

`libex2` · EXGL

**Description**

`savePng()`와 같은 형식으로 현재 위치부터 씁니다. 파일을 닫거나 위치를 복원하거나 남은 내용을 자르지 않습니다. 호출자가 출력 위치와 파일 길이를 관리합니다.

**Returns**

PNG 기록에 성공하면 `true`, 입력이 유효하지 않거나 할당 또는 기록에 실패하면 `false`입니다.

**Classification**

Linux와 Windows의 파일 출력. libpng와 변환 행에 메모리를 할당합니다. 실시간 처리 구간 밖에서 사용합니다.

**See also**

[`loadFd`](#loadfd) · [`savePng`](#savepng) · [예제](#examples)

## getPixel

**Synopsis**

```cpp
#include <extk2.h>

bool getPixel(int32 x, int32 y, uint32& argb) const noexcept;
```

**Arguments**

- `x`, `y` — 왼쪽 위를 (0, 0)으로 하는 픽셀 좌표입니다.
- `argb` — 픽셀을 받을 변수입니다.

**Library**

`libex2` · EXGL

**Description**

저장된 32비트 값을 그대로 읽습니다. 좌표가 범위를 벗어나면 출력 변수를 바꾸지 않습니다.

**Returns**

좌표가 이미지 안에 있고 ARGB32 버퍼가 유효하면 `true`를 반환합니다. 그 밖에는 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## setPixel

**Synopsis**

```cpp
#include <extk2.h>

bool setPixel(int32 x, int32 y, uint32 argb) noexcept;
```

**Arguments**

- `x`, `y` — 왼쪽 위를 (0, 0)으로 하는 픽셀 좌표입니다.
- `argb` — 사전 곱한 32비트 ARGB 값입니다.

**Library**

`libex2` · EXGL

**Description**

픽셀 하나의 네 성분을 교체합니다. 좌표가 범위를 벗어나면 쓰지 않습니다.

**Returns**

좌표가 이미지 안에 있고 ARGB32 버퍼가 유효하면 `true`를 반환합니다. 그 밖에는 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## fill

**Synopsis**

```cpp
#include <extk2.h>

bool fill(uint32 argb) noexcept;
```

**Arguments**

- `argb` — 사전 곱한 32비트 ARGB 값입니다.

**Library**

`libex2` · EXGL

**Description**

보이는 모든 픽셀의 알파와 RGB를 교체합니다. `fill(0)`은 버퍼를 유지하고 픽셀을 투명하게 만듭니다. `fillBox()`는 기존 알파에 비트 OR을 적용합니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## makeTrans

**Synopsis**

```cpp
#include <extk2.h>

bool makeTrans(uint32 transColor) noexcept;
```

**Arguments**

- `transColor` — 알파를 곱하기 전의 RGB 색상 키입니다. 상위 8비트는 무시합니다.

**Library**

`libex2` · EXGL

**Description**

픽셀의 알파로 키를 사전 곱한 값이 저장된 픽셀과 일치하면 픽셀을 0으로 만듭니다. 알파가 작으면 서로 다른 색도 같은 값으로 반올림될 수 있습니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## makeGhost

**Synopsis**

```cpp
#include <extk2.h>

bool makeGhost() noexcept;
```

**Arguments**

없습니다.

**Library**

`libex2` · EXGL

**Description**

`applyOpacity(128)`과 같습니다. 호출할 때마다 현재 픽셀의 불투명도가 줄어듭니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## applyOpacity

**Synopsis**

```cpp
#include <extk2.h>

bool applyOpacity(uint8 opacity) noexcept;
```

**Arguments**

- `opacity` — 전체 불투명도입니다. 0은 투명, 255는 원래 값입니다.

**Library**

`libex2` · EXGL

**Description**

알파와 사전 곱한 RGB 각각에 `opacity / 255`를 곱하고 가장 가까운 정수로 반올림합니다. 원본을 보존하면서 합성하려면 그리기 시점에 `exgl_paint_with_alpha()`를 사용합니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## grayscale

**Synopsis**

```cpp
#include <extk2.h>

bool grayscale() noexcept;
```

**Arguments**

없습니다.

**Library**

`libex2` · EXGL

**Description**

알파를 유지하고 RGB를 `ExGrayValue()`의 정수 가중치 `(77R + 151G + 28B) >> 8`로 바꿉니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## invert

**Synopsis**

```cpp
#include <extk2.h>

bool invert() noexcept;
```

**Arguments**

없습니다.

**Library**

`libex2` · EXGL

**Description**

알파 A를 유지하고 사전 곱한 각 색 성분 C를 `max(A - C, 0)`으로 바꿉니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## flip

**Synopsis**

```cpp
#include <extk2.h>

bool flip(bool horizontal, bool vertical) noexcept;
```

**Arguments**

- `horizontal` — 좌우를 바꿉니다.
- `vertical` — 상하를 바꿉니다.

**Library**

`libex2` · EXGL

**Description**

같은 버퍼 안에서 픽셀을 맞바꿉니다. 두 인자가 모두 `true`이면 이미지를 180도 회전하고, 모두 `false`이면 픽셀을 그대로 둡니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## scaleFrom

**Synopsis**

```cpp
#include <extk2.h>

bool scaleFrom(const ExImage& src, const ExBox* area = nullptr) noexcept;
```

**Arguments**

- `src` — 대상과 버퍼가 겹치지 않는 32비트 원본입니다.
- `area` — 원본 안의 양의 크기 영역입니다. 오른쪽과 아래 끝은 제외합니다. `nullptr`이면 전체입니다.

**Library**

`libex2` · EXGL

**Description**

원본에서 선택한 영역이 대상 이미지 전체를 채우도록 크기를 조절합니다. 대상 픽셀의 중심에 가장 가까운 원본 픽셀을 복사합니다. 선택 영역과 대상 크기가 같으면 선택 영역만 그대로 복사합니다.

**Returns**

복사에 성공하면 `true`를 반환합니다. ARGB32 버퍼가 유효하지 않거나 원본과 대상 버퍼의 시작 주소가 같으면 `false`입니다. 원본 영역이 비었거나 이미지 범위를 벗어나도 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## rotateFrom

**Synopsis**

```cpp
#include <extk2.h>

bool rotateFrom(const ExImage& src, int32 degrees) noexcept;
```

**Arguments**

- `src` — 대상과 버퍼가 겹치지 않는 32비트 원본입니다.
- `degrees` — 시계 방향의 각도입니다. 90의 정수배를 받습니다.

**Library**

`libex2` · EXGL

**Description**

원본을 회전해 미리 준비한 대상 이미지에 복사합니다. 90도나 270도 회전할 때는 원본의 너비와 높이를 맞바꿔 대상 크기를 지정해주세요. 음수 각도는 반시계 방향입니다.

**Returns**

회전에 성공하면 `true`를 반환합니다. ARGB32 버퍼가 유효하지 않거나 원본과 대상 버퍼의 시작 주소가 같으면 `false`입니다. 각도가 90도의 정수배가 아니거나 대상 크기가 회전 결과와 달라도 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`blit`](#blit) · [예제](#examples)

## exglMarkReadOnly

**Synopsis**

```cpp
#include <extk2.h>

void exglMarkReadOnly(ExImage& src) noexcept;
```

**Arguments**

- `src` — 초기화를 마친 32비트 원본 이미지입니다.

**Library**

`libex2` · EXGL

**Description**

초기화할 때 한 번 호출합니다. 원본의 알파를 검사해 완전 투명, 불투명, 이진 알파를 구분합니다. 이 정보로 합성 중 불필요한 연산을 줄입니다. 픽셀을 복사하거나 메모리를 할당하지 않습니다. 소유자는 `clear()` 또는 다음 `load()`까지 픽셀을 유지합니다. `bits`나 외부 표면에서 픽셀을 수정하는 이미지에는 이 함수를 호출하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`load`](#load) · [`blitAlphaOver`](#blitalphaover) · [예제](#examples)

## fillBox

**Synopsis**

```cpp
#include <extk2.h>

void fillBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr`이나 빈 상자를 전달하면 이미지 전체를 선택합니다.
- `color` — `0xAARRGGBB` 형식의 색입니다.

**Library**

`libex2` · EXGL

**Description**

유효한 상자를 이미지 경계에 맞춰 자르고 RGB를 교체합니다. 현재 구현은 `(old & 0xFF000000U) | color`를 저장합니다. 이전 알파와 새 알파를 비트 OR로 합치기 때문에 `color = 0`으로 기존 알파를 지울 수 없습니다. 투명 배경은 버퍼를 먼저 0으로 초기화하거나 `fillBoxAlpha()`로 알파를 따로 지정해주세요.

이 함수와 아래 세 함수는 32비트 픽셀 버퍼가 있을 때만 동작합니다. 계산한 상자가 비어 있으면 호출을 건너뛰어주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [예제](#examples)

## fillBoxRgb

**Synopsis**

```cpp
#include <extk2.h>

void fillBoxRgb(const ExBox* box, uint32 rgb);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr`이나 빈 상자를 전달하면 이미지 전체를 선택합니다.
- `rgb` — 상위 바이트가 0인 `0xRRGGBB` 값입니다.

**Library**

`libex2` · EXGL

**Description**

알파를 유지하고 RGB만 교체합니다. 입력의 상위 바이트는 무시합니다. 반투명 표면에는 알파를 미리 곱한 색을 넣어주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`fillBox`](#fillbox) · [`fillBoxAlpha`](#fillboxalpha) · [예제](#examples)

## fillBoxAlpha

**Synopsis**

```cpp
#include <extk2.h>

void fillBoxAlpha(const ExBox* box, uint8 alpha);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr`이나 빈 상자를 전달하면 이미지 전체를 선택합니다.
- `alpha` — 0은 완전 투명, 255는 불투명입니다.

**Library**

`libex2` · EXGL

**Description**

알파만 덮어쓰며 RGB는 다시 계산하지 않습니다. Cairo에 사용할 때는 알파를 바꾼 뒤 RGB가 새 알파에 맞게 미리 곱해져 있는지 확인해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`blitAlpha`](#blitalpha) · [예제](#examples)

## drawBox

**Synopsis**

```cpp
#include <extk2.h>

void drawBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr`이나 빈 상자를 전달하면 이미지 전체를 선택합니다.
- `color` — `0xAARRGGBB` 형식의 색입니다.

**Library**

`libex2` · EXGL

**Description**

잘린 상자의 경계 안쪽에 1픽셀 테두리를 직접 씁니다. 색을 섞지 않습니다. 유효한 상자가 이미지 밖에 있으면 그리지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`fillBox`](#fillbox) · [`ExBox::intersect`](ExBox.md#intersect) · [예제](#examples)

## blit

**Synopsis**

```cpp
#include <extk2.h>

void blit(int32 dx, int32 dy, int32 w, int32 h,
          const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · EXGL

**Description**

현재 이미지에 ARGB 전체를 복사합니다. 네 복사 함수는 공통으로 두 버퍼 경계에서 자르며 크기를 바꾸지 않습니다. 두 이미지 모두 픽셀이 있고 서로 달라야 합니다. 단언 검사만으로 잘못된 입력의 처리가 중단된다고 가정하지 말아주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover) · [예제](#examples)

## blitRgb

**Synopsis**

```cpp
#include <extk2.h>

void blitRgb(int32 dx, int32 dy, int32 w, int32 h,
             const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · EXGL

**Description**

현재 구현은 `blit()`처럼 원본의 알파까지 복사합니다. 대상의 알파가 필요하면 덮어쓰기 전에 보관해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`blit`](#blit) · [`fillBoxRgb`](#fillboxrgb) · [예제](#examples)

## blitAlpha

**Synopsis**

```cpp
#include <extk2.h>

void blitAlpha(int32 dx, int32 dy, int32 w, int32 h,
               const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · EXGL

**Description**

원본의 알파만 복사합니다. 대상의 RGB는 유지됩니다. 반투명 이미지를 합성하기 전에 새 알파에 맞게 RGB를 조정해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`blit`](#blit) · [`fillBoxAlpha`](#fillboxalpha) · [예제](#examples)

## blitAlphaOver

**Synopsis**

```cpp
#include <extk2.h>

void blitAlphaOver(int32 dx, int32 dy, int32 w, int32 h,
                   const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · EXGL

**Description**

색상에 알파를 미리 곱한 원본을 대상 위에 합성합니다. 원본 픽셀이 불투명하면 대상 픽셀을 원본으로 바꾸고, 값이 0인 완전 투명 픽셀은 건너뜁니다. 반투명한 픽셀은 원본 색상에 투명도만큼의 대상 색상을 더합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`load`](#load) · [`blit`](#blit) · [예제](#examples)

## Examples

투명한 32 × 32 아이콘에 주황색 사각형을 넣고 바둑판 위에 합성합니다. 왼쪽 위의 배경색과 중앙 색을 확인합니다.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    uint32 iconPixels[32 * 32], background[32 * 36];
    ExImage icon, dst;
    if (!icon.init(32, 32, Ex_IMAGE_DIRECT_8888, {iconPixels, sizeof(iconPixels)}) ||
        !dst.init(32, 32, Ex_IMAGE_DIRECT_8888, {background, sizeof(background), 36 * 4}))
        return 1;
    if (!icon.fill(0) || !dst.fill(0)) return 1;
    const ExBox dot(8, 8, 24, 24);
    icon.fillBox(&dot, 0xFFE08020U);
    exglMarkReadOnly(icon);
    for (int32 y = 0; y < 32; y += 8) {
        for (int32 x = 0; x < 32; x += 8) {
            const ExBox cell(x, y, x + 8, y + 8);
            dst.fillBox(&cell, ((x + y) / 8) % 2 ? 0xFFCCCCCCU : 0xFFFFFFFFU);
        }
    }
    dst.blitAlphaOver(0, 0, 32, 32, &icon, 0, 0);
    uint32 corner, center;
    if (!dst.getPixel(0, 0, corner) || !dst.getPixel(16, 16, center)) return 1;
    std::printf("%08X %08X\n", corner, center);
    return corner == 0xFFFFFFFFU && center == 0xFFE08020U ? 0 : 2;
}
```

`FFFFFFFF FFE08020`을 출력하면 투명한 모서리 아래의 흰색과 중앙의 주황색이 모두 유지된 것입니다.

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExImage`로 설정해주세요.

원본의 왼쪽 위 32×32 영역을 미리 준비한 대상 크기에 맞춰 비활성 아이콘으로 만듭니다. 원본과 대상의 버퍼는 달라야 합니다.

```cpp
#include <extk2.h>

bool prepareIcon(ExImage& dst, const ExImage& src) {
    const ExBox crop(0, 0, 32, 32);
    if (src.crs)
        exgl_surface_flush(src.crs);
    if (dst.crs)
        exgl_surface_flush(dst.crs);
    if (!dst.scaleFrom(src, &crop))
        return false;
    const bool ok = dst.grayscale() && dst.makeGhost();
    if (dst.crs)
        exgl_surface_mark_dirty(dst.crs);
    return ok;
}
```

한 줄에 정사각형 아이콘이 나열된 파일에서 하나를 골라 위젯 위치에 그립니다. 먼저 `Icon icon;`을 만들고 `icon.load("strip.png", 1)`로 두 번째 아이콘을 선택해주세요. 성공하면 `widget.drawFunc = icon.callback();`과 `widget.setSize(ExSize(icon.image.height));`로 그리기와 크기를 설정합니다. 등록한 `Icon` 객체와 이미지는 콜백을 사용하는 동안 유지합니다.

```cpp
#include <extk2.h>

struct Icon {
    ExImage image;
    int32 index = 0;

    static void draw(Icon* icon, ExCanvas* canvas, const ExWgtRes* widget,
                     const ExRegion* damage) {
        if (!icon->image.crs || damage->empty()) return;
        const ExRect rect(widget->calcRect());
        const int32 size = icon->image.height;
        ExRegion clip(ExBox(rect.x, rect.y, rect.x + size, rect.y + size));
        clip.intersect(*damage);
        if (clip.empty()) return;
        Exgl cr(canvas, &clip);
        exgl_set_source_surface(cr, icon->image.crs, rect.x - icon->index * size, rect.y);
        exgl_paint(cr);
    }

    ExDrawFunc callback() { return ExDrawFunc(draw, this); }

    bool load(const char* path, int32 i) {
        if (!image.load(path, true) || image.height <= 0 ||
            i < 0 || i >= image.width / image.height) return false;
        if (!image.load(path) || image.height <= 0 ||
            i >= image.width / image.height) return false;
        index = i;
        return true;
    }
};
```

[페이지 처음](#eximage-클래스) · [API 색인](README.md)
