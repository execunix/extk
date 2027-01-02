# ExImage 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExImage.md)

`ExImage`는 이미지를 읽고 픽셀 버퍼를 관리합니다. EXGL 함수 `exglBitmapFill()`, `exglBitmapDrawBox()`, `exglBitmapBlit()`은 이미지 좌표로 버퍼를 직접 수정합니다. 이 함수들은 캔버스의 원점과 변경 영역을 자동으로 적용하지 않습니다. 행 끝 여백은 유지하고 대상 이미지의 알파 분류 기록은 픽셀을 쓸 때 지웁니다.

32비트 ARGB 이미지를 표면으로 사용할 때는 `&image`를 넘깁니다. `bits`로 픽셀을 직접 수정한 뒤에는 `ExglSurface::markDirty(&image)`를 호출해 EXGL에 변경을 알려주세요.

기본 빌드는 BMP·GIF·PNG·JPEG·TIFF를 읽고 PNG로 저장합니다. `CONF_IMM_BMP`, `CONF_IMM_GIF`, `CONF_IMM_PNG`, `CONF_IMM_JPEG`, `CONF_IMM_TIFF`의 기본값은 각각 `y`입니다. `n`으로 지정한 형식은 조회와 디코딩을 할 수 없습니다. EXGL과 Cairo 구성은 같은 내장 GIF·TIFF 디코더를 사용합니다.

[libex2/extk/eximage.h](../../../../libex2/extk/eximage.h) · [libex2/extk/eximage.cpp](../../../../libex2/extk/eximage.cpp) · [libex2/exgl/exgl.h](../../../../libex2/exgl/exgl.h) · [libex2/exgl/exgltypes.h](../../../../libex2/exgl/exgltypes.h) · [libex2/exgl/exglbitmap.cpp](../../../../libex2/exgl/exglbitmap.cpp) · [libex2/extk/exim-io-jpg.cpp](../../../../libex2/extk/exim-io-jpg.cpp) · [libex2/extk/exim-io-gif.cpp](../../../../libex2/extk/exim-io-gif.cpp) · [libex2/extk/exim-io-tiff.cpp](../../../../libex2/extk/exim-io-tiff.cpp)

[`create`](#create) · [`init`](#init) · [`getBitsSize`](#getbitssize) · [`ExglSurface::markDirty`](ExglSurface.md#markdirty) · [`clear`](#clear) · [`load`](#load) · [`loadFd`](#loadfd) · [`savePng`](#savepng) · [`savePngFd`](#savepngfd) · [`premultiplyArgb`](#premultiplyargb) · [`getPixel`](#getpixel) · [`setPixel`](#setpixel) · [`fill`](#fill) · [`makeTrans`](#maketrans) · [`applyOpacity`](#applyopacity) · [`grayscale`](#grayscale) · [`invert`](#invert) · [`flip`](#flip) · [`scaleFrom`](#scalefrom) · [`rotateFrom`](#rotatefrom) · [`markReadOnly`](#markreadonly) · [`exglBitmapFill`](#exglbitmapfill) · [`exglBitmapDrawBox`](#exglbitmapdrawbox) · [`exglBitmapBlit`](#exglbitmapblit) · [`ExglCtx::drawImage`](#exglctxdrawimage)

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
`Ex_IMAGE_DIRECT_555`와 `Ex_IMAGE_DIRECT_444`는 픽셀마다 16비트를 저장합니다.
두 형식 모두 너비가 17픽셀이면 행 끝 여백을 포함한 최소 행 간격은 36바이트입니다.
정보만 조회한 뒤 `init()`에 성공하면 파일 형식과 `Ex_ImageQuery` 플래그가 초기화됩니다.
`clear()` 호출 또는 소멸 전까지 빌려준 저장소의 수명과 주소를 유지해주세요.
읽기 전용 플래그 `Ex_ShmemBits`를 바꾸면 안 됩니다.
행 끝 여백을 포함한 버퍼가 서로 겹치면 `exglBitmapBlit()`은 복사를 건너뛰고
`scaleFrom()`과 `rotateFrom()`은 `false`를 반환합니다.
객체를 복사하거나 이동할 수 없습니다.
이미 픽셀 버퍼가 있으면 `init()`을 다시 호출하기 전에 `clear()`를 호출해주세요.

**Returns**

초기화에 성공하면 `true`입니다.
이미 버퍼가 있거나 크기, 형식, 주소, 행 간격, 용량이 유효하지 않으면
기존 상태를 유지하고 `false`를 반환합니다.
인자가 세 개일 때 할당에 실패하면 객체를 비우고 `false`를 반환합니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`create`](#create) · [`clear`](#clear) · [`exglBitmapFill`](#exglbitmapfill) · [`ExCanvas::init`](ExCanvas.md#init) · [예제](#examples)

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

## clear

**Synopsis**

```cpp
#include <extk2.h>

void clear();
```

**Library**

`libex2` · EXGL

**Description**

이미지가 직접 할당한 픽셀 버퍼만 해제합니다.
빌린 저장소의 소유권은 호출자에게 있습니다.
`bits`를 `nullptr`로, 크기와 형식을 0으로 초기화합니다.
기존 버퍼를 참조하는 그리기 컨텍스트를 먼저 정리해주세요.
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

기존 픽셀 버퍼를 먼저 비웁니다. 확장자로 디코더를 고르므로 파일 내용과 확장자를 맞춰주세요. 빌드에서 켠 디코더에 따라 `.png`, `.bmp`, `.gif`, `.jpg`, `.jpeg`, `.jpe`, `.tif`, `.tiff`를 읽습니다. 확장자의 대소문자는 구분하지 않습니다.

일반 JPEG는 가로와 세로에 각각 1/2 배율을 요청하며 조회에도 같은 배율을 씁니다. 프로그레시브 JPEG는 거부합니다. 원본 크기가 필요하면 PNG를 사용해주세요. 비압축 BMP는 8·16·24·32비트와 위에서 아래로 저장된 행을 지원합니다.

GIF87a와 GIF89a는 첫 프레임만 논리 화면 크기의 정지 이미지로 읽습니다. 프레임이 화면보다 작으면 파일에 지정된 위치에 배치합니다. 지역 색상표가 있으면 전역 색상표보다 우선하며 투명 인덱스와 인터레이스를 지원합니다. 애니메이션 재생과 GIF 저장은 지원하지 않습니다.

GIF 입력은 파일 시작부터 첫 이미지 데이터가 끝날 때까지 최대 64 MiB, 출력은 논리 화면의 32비트 픽셀 버퍼 기준으로 최대 64 MiB입니다. `query = true`이면 논리 화면 크기, 첫 이미지 영역, 사용할 색상표와 LZW 최소 코드 크기를 확인하고 픽셀 데이터는 디코딩하지 않습니다. 전체 디코딩도 첫 이미지까지만 검사하므로 후속 프레임의 유효성은 확인할 수 없습니다.

Classic TIFF는 첫 이미지 파일 디렉터리(IFD)가 가리키는 첫 페이지만 읽습니다. `query = true`이면 크기, 첫 IFD의 태그와 스트립의 파일 내 범위를 확인합니다. 압축 데이터와 후속 페이지는 검증하지 않습니다.

| TIFF 항목 | 지원 범위 |
| --- | --- |
| 바이트 순서와 배치 | 리틀 엔디언(`II`)과 빅 엔디언(`MM`), 단일·다중 스트립, 한 픽셀의 채널을 연속해서 저장하는 방식(chunky), 상위 비트 우선(`FillOrder=1`) |
| 방향 | `Orientation` 1~4. 좌우·상하 반전을 적용해 이미지를 바로 세웁니다. |
| 압축 | 무압축, PackBits, LZW. 8비트 LZW는 수평 차분(`Predictor=2`)도 복원합니다. |
| 회색조와 팔레트 | 픽셀당 1·2·4·8비트 |
| RGB와 RGBA | 채널당 8비트. 일반 알파(`ExtraSamples=2`)는 색상에 한 번 곱하고 사전 곱한 색상(`ExtraSamples=1`)은 다시 곱하지 않습니다. |
| 크기 제한 | 입력 파일, 전체 스트립 길이의 합과 32비트 출력 버퍼 각각 64 MiB, 압축을 푼 원본 한 행 1 MiB, 첫 IFD 항목 1,024개, 스트립 65,536개 |

BigTIFF, 타일, 채널별 분리 평면, 방향 5~8, 16비트 채널, CMYK, Deflate·CCITT·JPEG 압축은 지원하지 않습니다. 페이지 선택과 TIFF 저장도 지원하지 않습니다.

정보 조회에 성공하면 `width`와 `height`를 사용할 수 있고 `Ex_ImageQuery` 플래그가 설정됩니다. 이때 `bits`는 `nullptr`입니다. 같은 객체에 `load(fname)`을 호출해 32비트 ARGB 픽셀을 읽으면 조회 플래그가 해제됩니다. PNG는 감마 변환이나 배경색 합성 없이 투명도를 보존하고 색 성분에 알파를 한 번 곱합니다.

`load(path, true)`는 정보 조회가 끝나면 바로 반환합니다. 이때 PNG 색상에 알파를 곱하지 않습니다. 정보 조회에 성공해도 전체 픽셀을 읽을 때 실패할 수 있으므로 실제로 그리기 전에 `load(path)`의 결과를 다시 확인해주세요.

**Returns**

조회나 읽기에 성공하면 `true`입니다. 빈 경로, 확장자 누락, 열기 실패, 미지원 형식, 디코딩 실패 시 `false`입니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`clear`](#clear) · [`exglBitmapBlit`](#exglbitmapblit) · [`cairo_surface_flush()`](AppGl.md#cairo_surface_flush) · [예제](#examples)

## loadFd

**Synopsis**

```cpp
#include <extk2.h>

bool loadFd(ExIoFd file, uint32 imageFormat, bool query = false);
```

**Arguments**

- `file` — 호출자가 연 파일입니다. Linux에서는 파일 디스크립터를, Windows에서는 동기 읽기용 `HANDLE`을 넘깁니다.
- `imageFormat` — `Ex_IMM_BMP`, `Ex_IMM_GIF`, `Ex_IMM_PNG`, `Ex_IMM_JPG`, `Ex_IMM_TIFF` 중 하나입니다.
- `query` — `true`이면 크기와 형식만 조회합니다.

**Library**

`libex2` · EXGL

**Description**

파일 위치를 저장한 뒤 파일 처음부터 읽습니다. 같은 파일을 다시 열거나 닫지 않습니다. 조회와 디코딩에 실패했을 때도 원래 위치로 복원을 시도합니다. 파이프처럼 위치를 바꿀 수 없는 입력은 지원하지 않습니다. 픽셀 형식, GIF 첫 프레임과 TIFF 첫 페이지 처리, 크기 제한과 JPEG 배율은 [`load()`](#load)와 같습니다.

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

## premultiplyArgb

**Synopsis**

```cpp
#include <extk2.h>

static uint32 premultiplyArgb(uint32 argb) noexcept;
```

**Arguments**

- `argb` — 알파를 곱하기 전의 8비트 채널을 담은 `0xAARRGGBB` 값입니다.

**Library**

`libex2` · EXGL

**Description**

일반 색상을 `setPixel()`이나 `fill()`에 전달하기 전에 한 번 변환합니다. 각 RGB 성분 C에 알파 A를 곱한 뒤 `(C × A + 127) / 255`의 정수 몫을 저장합니다. 예를 들어 `ExImage::premultiplyArgb(0x80FF0000U)`는 `0x80800000U`를 반환합니다.

`load()`로 읽은 픽셀이나 이미 사전 곱한 값에 다시 적용하면 반투명 색이 어두워집니다. 외부 버퍼를 `init()`에 전달할 때는 호출자가 렌더링에 사용할 픽셀을 사전 곱한 ARGB32로 준비합니다.

**Returns**

알파를 유지한 사전 곱 ARGB32 값을 반환합니다. 알파가 0이면 결과는 0입니다.

**Classification**

Linux, Windows. 힙 메모리를 할당하지 않습니다.

**See also**

[`setPixel`](#setpixel) · [`fill`](#fill) · [`applyOpacity`](#applyopacity) · [예제](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

보이는 모든 픽셀의 알파와 RGB를 교체합니다. `fill(0)`은 버퍼를 유지하고 픽셀을 투명하게 만듭니다. 영역이나 채널을 지정해 채우려면 [`exglBitmapFill()`](#exglbitmapfill)를 사용합니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`exglBitmapFill`](#exglbitmapfill) · [예제](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

알파와 사전 곱한 RGB 각각에 `opacity / 255`를 곱하고 가장 가까운 정수로 반올림합니다. 원본을 보존하면서 합성하려면 그리기 시점에 `ExglCtx::paintWithAlpha()`를 사용합니다.

**Returns**

유효한 ARGB32 버퍼가 있으면 `true`, 없으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

복사에 성공하면 `true`를 반환합니다. ARGB32 버퍼가 유효하지 않거나 원본과 대상 버퍼가 행 끝 여백을 포함해 서로 겹치면 `false`입니다. 원본 영역이 비었거나 이미지 범위를 벗어나도 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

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

회전에 성공하면 `true`를 반환합니다. ARGB32 버퍼가 유효하지 않거나 원본과 대상 버퍼가 행 끝 여백을 포함해 서로 겹치면 `false`입니다. 각도가 90도의 정수배가 아니거나 대상 크기가 회전 결과와 달라도 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`init`](#init) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

## markReadOnly

**Synopsis**

```cpp
#include <extk2.h>

void ExImage::markReadOnly() noexcept;
```

**Arguments**

인자가 없습니다.

**Library**

`libex2` · EXGL

**Description**

32비트 원본 이미지를 초기화한 뒤 `src.markReadOnly()`를 한 번 호출합니다. 원본의 알파를 검사해 완전 투명, 불투명, 이진 알파를 구분합니다. 이 정보로 합성 중 불필요한 연산을 줄입니다. 픽셀을 복사하거나 메모리를 할당하지 않습니다. 소유자는 `clear()` 또는 다음 `load()`까지 픽셀을 유지합니다. `bits`나 외부 표면에서 픽셀을 수정하는 이미지에는 이 함수를 호출하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 같은 이미지에는 한 번에 한 스레드만 접근해야 합니다.

**See also**

[`load`](#load) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

## exglBitmapFill

**Synopsis**

```cpp
#include <extk2.h>

enum class ExglFillMode { Replace, Rgb, Alpha, AlphaOr };

bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 value,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 inside, uint32 outside,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
```

**Arguments**

- `dst` — 쓰기 가능한 32비트 ARGB 대상 이미지입니다.
- `box` — 왼쪽과 위쪽 경계는 포함하고 오른쪽과 아래쪽 경계는 제외하는 픽셀 영역입니다.
- `value` — 상자 안에 쓸 값입니다.
- `inside`, `outside` — 각각 상자 안과 밖에 쓸 값입니다.
- `mode` — 값의 형식과 교체할 채널을 정합니다. 기본값은 `ExglFillMode::Replace`입니다.

**Library**

`libex2` · EXGL

**Description**

값을 하나 지정하면 상자 안만 채웁니다. `inside`와 `outside`를 모두 지정하면 이미지 전체를 한 번 순회하며 상자 안팎을 채웁니다. `outside`가 0이어도 상자 밖에 값을 씁니다. 위젯의 일부만 갱신할 때는 변경 영역 안에서 값 하나를 지정하는 형식을 사용해주세요.

| `ExglFillMode` | 픽셀 처리 |
| --- | --- |
| `Replace` | 알파와 RGB를 모두 `0xAARRGGBB` 값으로 교체합니다. |
| `Rgb` | 하위 24비트로 RGB를 교체하고 대상의 알파를 유지합니다. |
| `Alpha` | 0~255 값을 알파로 쓰고 대상의 RGB를 유지합니다. |
| `AlphaOr` | RGB를 교체하고 대상 알파와 입력 알파를 비트 OR로 합칩니다. 예를 들어 `0x80`과 `0x40`을 합치면 `0xC0`입니다. |

색상에 알파를 자동으로 곱하지 않습니다. 알파만 낮추면 RGB 성분이 알파보다 커질 수 있습니다. 이미지 전체의 불투명도를 낮추려면 [`applyOpacity()`](#applyopacity)로 알파와 RGB를 함께 조정합니다. 유효한 상자는 이미지 경계에서 자릅니다. 이미지와 겹치지 않으면 값 하나를 받는 형식은 아무것도 쓰지 않고, 값 두 개를 받는 형식은 전체에 `outside`를 적용합니다.

처음부터 빈 상자이면 값 하나를 받는 형식은 전체에 `value`를, 값 두 개를 받는 형식은 전체에 `outside`를 적용합니다. 교집합이 없을 때 그리기를 건너뛰려면 호출 전에 [`box.empty()`](ExBox.md#empty)를 확인해주세요.

**Returns**

픽셀을 쓰면 `true`를 반환합니다. 대상 이미지가 유효하지 않거나 값 하나를 받는 형식에서 유효한 상자가 이미지와 겹치지 않으면 `false`를 반환합니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`fill`](#fill) · [`exglBitmapDrawBox`](#exglbitmapdrawbox) · [`exglBitmapBlit`](#exglbitmapblit) · [예제](#examples)

## exglBitmapDrawBox

**Synopsis**

```cpp
#include <extk2.h>

void exglBitmapDrawBox(ExImage& dst, const ExBox& box, uint32 argb) noexcept;
```

**Arguments**

- `dst` — 쓰기 가능한 32비트 ARGB 대상 이미지입니다.
- `box` — 테두리를 그릴 상자입니다. 오른쪽과 아래쪽 경계는 포함하지 않습니다.
- `argb` — 테두리에 쓸 `0xAARRGGBB` 값입니다.

**Library**

`libex2` · EXGL

**Description**

상자를 이미지 경계에서 자른 뒤 남은 영역의 안쪽에 1픽셀 두께의 테두리를 그립니다. 테두리 픽셀의 알파와 RGB를 합성 없이 교체하고 내부 픽셀은 그대로 둡니다.

잘린 영역이 1×1이면 점 하나, 1×N이면 세로선, N×1이면 가로선을 그립니다. 예를 들어 `ExBox(10, 20, 11, 21)`은 `(10, 20)` 한 픽셀만 지정합니다.

유효한 상자가 이미지와 겹치지 않으면 그리지 않습니다. 처음부터 빈 상자를 넘기면 이미지 전체의 테두리를 그립니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`exglBitmapFill`](#exglbitmapfill) · [`ExBox::intersect`](ExBox.md#intersect) · [예제](#examples)

## exglBitmapBlit

**Synopsis**

```cpp
#include <extk2.h>

enum class ExglBlitMode { Copy, Alpha, Over };

void exglBitmapBlit(ExImage& dst, const ExRect& area, const ExImage& src,
                    const ExPoint& from = {0, 0}, ExglBlitMode mode = ExglBlitMode::Copy) noexcept;
```

**Arguments**

- `dst` — 쓰기 가능한 32비트 ARGB 대상 이미지입니다.
- `area` — 대상에서 그리기를 시작할 좌표와 복사할 크기입니다. `ExRect(x, y, w, h)`로 지정합니다.
- `src` — 대상과 버퍼가 겹치지 않는 32비트 ARGB 원본 이미지입니다.
- `from` — 원본에서 읽기를 시작할 좌표입니다. 기본값은 `{0, 0}`입니다.
- `mode` — 복사 또는 합성 방식입니다. 기본값은 `ExglBlitMode::Copy`입니다.

**Library**

`libex2` · EXGL

**Description**

원본의 `from`을 대상의 `(area.x, area.y)`에 맞추고 `area.w × area.h` 픽셀을 크기 변환 없이 옮깁니다. 원본이나 대상의 경계에서 한쪽 영역을 자르면 다른 쪽도 같은 만큼 잘라 좌표 대응을 유지합니다. 너비나 높이가 0 이하이거나 잘라 낸 영역이 비어 있으면 아무것도 쓰지 않습니다. 같은 이미지를 넘기거나 행 끝 여백을 포함한 두 버퍼가 겹칠 때도 쓰지 않습니다.

| `ExglBlitMode` | 픽셀 처리 |
| --- | --- |
| `Copy` | 원본의 알파와 RGB를 모두 복사합니다. |
| `Alpha` | 원본의 알파만 복사하고 대상의 RGB를 유지합니다. |
| `Over` | 색상에 알파를 미리 곱한 원본을 대상 위에 합성합니다. 완전히 투명한 픽셀은 대상을 유지하고 불투명한 픽셀은 대상을 교체합니다. |

**Returns**

반환값이 없습니다.

**Classification**

Linux, Windows. 힙 메모리를 추가로 할당하지 않습니다. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`markReadOnly`](#markreadonly) · [`exglBitmapFill`](#exglbitmapfill) · [`ExglCtx::drawImage`](#exglctxdrawimage) · [`scaleFrom`](#scalefrom) · [예제](#examples)

## ExglCtx::drawImage

**Synopsis**

```cpp
#include <extk2.h>

void ExglCtx::drawImage(const ExImage& src, double x, double y, double w, double h) noexcept;
```

**Arguments**

- `src` — 알파를 미리 곱한 ARGB32 원본입니다. 대상과 버퍼가 겹치지 않아야 합니다.
- `x`, `y` — 캔버스 원점을 적용하기 전의 대상 사각형 왼쪽 위 좌표입니다.
- `w`, `h` — 대상 사각형의 양수인 너비와 높이입니다. 단위는 픽셀입니다.

**Library**

`libex2` · EXGL

**Description**

[EXGL](../../../../libex2/exgl/exglraster.cpp)은 원본 전체를 대상 사각형에 맞춰 대상 위에 합성합니다. 캔버스 원점, 클립과 변경 영역을 적용합니다. 현재 변환 행렬과 합성 연산자는 사용하지 않습니다. 이 상태를 적용하려면 `ExglCtx::setSourceSurface()`로 원본을 지정한 뒤 `ExglCtx::paint()`로 그립니다.

정수 좌표에 원본 크기 그대로 그리면 [`exglBitmapBlit()`](#exglbitmapblit)의 `Over` 모드와 같은 행 단위 합성 함수를 사용합니다. 크기를 바꿀 때는 대상 픽셀의 중심에 가장 가까운 원본 픽셀을 선택합니다. 각 채널의 합은 255까지로 제한합니다. 같은 이미지나 행 끝 여백까지 포함해 서로 겹치는 버퍼 사이에서는 그리기를 건너뜁니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux, Windows. 버퍼를 공유할 때는 호출자가 접근을 동기화합니다.

**See also**

[`exglBitmapBlit`](#exglbitmapblit) · [`scaleFrom`](#scalefrom) · [`ExglCtx::create`](AppGl.md#exglctxcreate) · [예제](#examples)

## Examples

투명한 32×32 아이콘에 주황색 사각형을 채우고 빨간 점 하나를 찍은 뒤 바둑판 위에 합성합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>
#include <cstdio>

int main() {
    uint32 iconPixels[32 * 32], background[32 * 36];
    ExImage icon, dst;
    if (!icon.init(32, 32, Ex_IMAGE_DIRECT_8888, {iconPixels, sizeof(iconPixels)}) ||
        !dst.init(32, 32, Ex_IMAGE_DIRECT_8888, {background, sizeof(background), 36 * 4}))
        return 1;

    if (!exglBitmapFill(icon, ExBox(8, 8, 24, 24), 0xFFE08020U, 0U)) return 1;
    exglBitmapDrawBox(icon, ExBox(10, 20, 11, 21), 0xFFFF0000U);
    const uint32 tint = ExImage::premultiplyArgb(0x80FF0000U);
    if (!icon.setPixel(12, 20, tint)) return 1;
    icon.markReadOnly();
    for (int32 y = 0; y < 32; y += 8) {
        for (int32 x = 0; x < 32; x += 8) {
            const ExBox cell(x, y, x + 8, y + 8);
            const uint32 color = ((x + y) / 8) % 2 ? 0xFFCCCCCCU : 0xFFFFFFFFU;
            if (!exglBitmapFill(dst, cell, color)) return 1;
        }
    }
    exglBitmapBlit(dst, ExRect(0, 0, 32, 32), icon, {0, 0}, ExglBlitMode::Over);

    uint32 corner, point, neighbor, blended;
    if (!dst.getPixel(0, 0, corner) || !dst.getPixel(10, 20, point) ||
        !dst.getPixel(11, 20, neighbor) || !dst.getPixel(12, 20, blended))
        return 1;
    std::printf("%08X %08X %08X\n", corner, point, neighbor);
    return corner == 0xFFFFFFFFU && point == 0xFFFF0000U &&
           neighbor == 0xFFE08020U && blended == 0xFFE66666U ? 0 : 2;
}
```

`FFFFFFFF FFFF0000 FFE08020`을 출력하면 투명한 모서리 아래의 흰색이 보이고, `(10, 20)`은 빨간색이며 바로 오른쪽 픽셀은 주황색을 유지합니다. 예제는 `(12, 20)`에서 반투명 빨강과 회색 배경을 합친 값이 `0xFFE66666`인지도 확인합니다.

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExImage`로 설정해주세요.

호출자가 연 파일에서 조회한 크기가 1024 × 768 이내일 때만 미리보기를 읽습니다. GIF의 첫 프레임은 `loadPreview(file, Ex_IMM_GIF, image)`로, TIFF의 첫 페이지는 `loadPreview(file, Ex_IMM_TIFF, image)`로 읽습니다. 두 경우 모두 `image`는 `ExImage` 객체입니다. 조회와 디코딩은 각각 파일 위치 복원을 시도합니다. 함수가 반환된 뒤 호출자가 파일을 닫습니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>

bool loadPreview(ExIoFd file, uint32 format, ExImage& preview) {
    if (!preview.loadFd(file, format, true))
        return false;
    if (preview.width > 1024 || preview.height > 768)
        return false;
    return preview.loadFd(file, format);
}
```

원본의 왼쪽 위 32×32 영역을 미리 준비한 대상 크기에 맞춰 비활성 아이콘으로 만듭니다. 원본과 대상의 버퍼는 겹치지 않아야 합니다.

```cpp
#include <extk2.h>

bool prepareIcon(ExImage& dst, const ExImage& src) {
    const ExBox crop(0, 0, 32, 32);
    return dst.scaleFrom(src, &crop) && dst.grayscale() && dst.applyOpacity(128);
}
```

전달받은 변경 영역에 맞춰 위젯의 사각형 안에 이미지 전체를 그립니다. 정수 좌표에서 원본과 표시 크기가 같으면 행 단위로 합성합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>

void drawImage(ExImage* image, ExCanvas* canvas, const ExWgtRes* widget,
               const ExRegion* damage) {
    const ExRect rect(widget->calcRect());
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.drawImage(*image, rect.x, rect.y, rect.w, rect.h);
    gl.restoreDraw();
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
        if (!icon->image.bits) return;
        const ExRect rect(widget->calcRect());
        const int32 size = icon->image.height;
        ExglCtx& gl = canvas->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.rectangle(rect.x, rect.y, size, size);
        gl.clip();
        gl.set_source_surface(&icon->image, rect.x - icon->index * size, rect.y);
        gl.paint();
        gl.restoreDraw();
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
