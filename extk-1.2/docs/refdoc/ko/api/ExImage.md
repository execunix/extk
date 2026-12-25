# ExImage API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExImage.md)

이미지 파일을 읽거나 직접 픽셀을 채우고 복사합니다. `crs`가 있으면 직접 읽고 쓰기 전에 [`cr_surface_flush()`](ExCairo.md#cr_surface_flush)를 호출하고, 쓴 뒤에는 `cr_surface_mark_dirty()`로 변경을 알려주세요.

[libex2/eximage.h](../../../../libex2/eximage.h) · [libex2/eximage.cpp](../../../../libex2/eximage.cpp) · [libex2/exim-draw.cpp](../../../../libex2/exim-draw.cpp) · [libex2/exim-io-jpg.cpp](../../../../libex2/exim-io-jpg.cpp)

[`create`](#create) · [`init`](#init) · [`clear`](#clear) · [`load`](#load) · [`fillBox`](#fillbox) · [`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [`blit`](#blit) · [`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover)

## create

**Synopsis**

```cpp
#include <ex.h>

static ExImage* create(int32 width, int32 height, uint32 type);
```

**Arguments**

- `width`, `height` — 양수인 픽셀 너비와 높이입니다.
- `type` — 픽셀 형식입니다. 아래 그리기와 복사에는 32비트 ARGB인 `Ex_IMAGE_DIRECT_8888`을 사용해주세요.

**Library**

`libex2` · Cairo

**Description**

객체를 동적으로 할당하고 `init()`을 호출합니다. 새 픽셀의 값은 정해져 있지 않습니다. 사용 후 `delete`로 해제하거나 `std::unique_ptr<ExImage>`로 관리해주세요.

**Returns**

성공하면 새 객체, `init()`이 실패하면 `nullptr`입니다. 객체 자체의 `new`는 할당 예외를 던질 수 있습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`init`](#init) · [`clear`](#clear) · [예제](#examples)

## init

**Synopsis**

```cpp
#include <ex.h>

bool init(int32 width, int32 height, uint32 type);
```

**Arguments**

- `width`, `height` — 양수인 픽셀 너비와 높이입니다.
- `type` — 픽셀 형식입니다. 아래 그리기와 복사에는 32비트 ARGB인 `Ex_IMAGE_DIRECT_8888`을 사용해주세요.

**Library**

`libex2` · Cairo

**Description**

빈 객체에 픽셀 버퍼를 할당합니다. `bits + y * bpl`은 y번째 행의 시작 주소입니다. `bpp`는 픽셀당 비트 수, `bpl`은 행당 바이트 수입니다. `crs`는 만들지 않습니다. 기존 버퍼를 덮어쓰면 메모리가 누수되므로 재사용할 때는 먼저 `clear()`를 호출해주세요.

**Returns**

할당에 성공하면 `true`입니다. 실패하면 `clear()` 후 `false`입니다. 내부 크기·형식 검사 결과를 무시해 0바이트 할당에도 성공할 수 있으므로 입력을 미리 검사해주세요.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`create`](#create) · [`clear`](#clear) · [`fillBox`](#fillbox) · [`ExCanvas::init`](ExCanvas.md#init) · [예제](#examples)

## clear

**Synopsis**

```cpp
#include <ex.h>

void clear();
```

**Library**

`libex2` · Cairo

**Description**

표면을 해제한 뒤 픽셀을 반환하고 `crs`와 `bits`를 `nullptr`로, 크기와 형식을 0으로 초기화합니다. 객체 자체는 남습니다. 빌려 둔 주소나 이전 표면을 참조하는 그리기 컨텍스트를 먼저 정리해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`init`](#init) · [`load`](#load) · [예제](#examples)

## load

**Synopsis**

```cpp
#include <ex.h>

bool load(const char* fname, bool query = false);
```

**Arguments**

- `fname` — 파일 경로입니다. Windows는 UTF-8 경로를 유니코드로 변환해 엽니다.
- `query` — `true`이면 크기와 형식만 조회합니다. 기본값 `false`는 픽셀도 읽습니다.

**Library**

`libex2` · Cairo

**Description**

기존 픽셀과 표면을 먼저 해제합니다. 확장자로 디코더를 고르므로 파일 내용과 확장자를 맞춰주세요. PNG, BMP, JPG, JPEG를 지원하며 GIF는 지원하지 않습니다. 일반 JPEG는 가로와 세로에 각각 1/2 배율을 요청하며 조회에도 같은 배율을 씁니다. 프로그레시브 JPEG는 거부합니다. 원본 크기가 필요하면 PNG를 사용해주세요.

조회 후 `width`와 `height`는 사용할 수 있지만 `bits`와 `crs`는 `nullptr`입니다. 같은 객체에 `load(fname)`을 호출하면 32비트 ARGB 픽셀과 Cairo 표면을 만듭니다. PNG 색 성분에는 알파를 미리 곱합니다.

`load(path, true)`는 정보 조회가 끝나면 바로 반환합니다. 이때 PNG 색상에 알파를 곱하거나 Cairo 표면을 만들지 않습니다. 정보 조회에 성공해도 전체 픽셀을 읽을 때 실패할 수 있으므로 실제로 그리기 전에 `load(path)`의 결과를 다시 확인해주세요.

**Returns**

조회나 읽기에 성공하면 `true`입니다. 빈 경로, 확장자 누락, 열기 실패, 미지원 형식, 디코딩 또는 표면 생성 실패 시 `false`입니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`clear`](#clear) · [`blitAlphaOver`](#blitalphaover) · [`ExCairo::cr_surface_flush`](ExCairo.md#cr_surface_flush) · [예제](#examples)

## fillBox

**Synopsis**

```cpp
#include <ex.h>

void fillBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr` 또는 빈 상자는 이미지 전체를 선택합니다.
- `color` — `0xAARRGGBB` 형식의 색입니다.

**Library**

`libex2` · Cairo

**Description**

유효한 상자를 이미지 경계에 맞춰 자르고 RGB를 교체합니다. 현재 구현은 `(old & 0xFF000000U) | color`를 저장합니다. 이전 알파와 새 알파를 비트 OR로 합치기 때문에 `color = 0`으로 기존 알파를 지울 수 없습니다. 투명 배경은 버퍼를 먼저 0으로 초기화하거나 `fillBoxAlpha()`로 알파를 따로 지정해주세요.

이 함수와 아래 세 함수는 32비트 픽셀 버퍼가 있을 때만 동작합니다. 계산한 상자가 비어 있으면 호출을 건너뛰어주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`fillBoxAlpha`](#fillboxalpha) · [`drawBox`](#drawbox) · [예제](#examples)

## fillBoxRgb

**Synopsis**

```cpp
#include <ex.h>

void fillBoxRgb(const ExBox* box, uint32 rgb);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr` 또는 빈 상자는 이미지 전체를 선택합니다.
- `rgb` — 상위 바이트가 0인 `0xRRGGBB` 값입니다.

**Library**

`libex2` · Cairo

**Description**

알파를 유지하고 RGB만 교체합니다. 상위 바이트까지 넘기면 알파와 OR 연산이 되므로 제거해주세요. 반투명 표면에는 알파를 미리 곱한 색을 넣어주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`fillBox`](#fillbox) · [`fillBoxAlpha`](#fillboxalpha) · [예제](#examples)

## fillBoxAlpha

**Synopsis**

```cpp
#include <ex.h>

void fillBoxAlpha(const ExBox* box, uint8 alpha);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr` 또는 빈 상자는 이미지 전체를 선택합니다.
- `alpha` — 0은 완전 투명, 255는 불투명입니다.

**Library**

`libex2` · Cairo

**Description**

알파만 덮어쓰며 RGB는 다시 계산하지 않습니다. Cairo에 사용할 때는 알파를 바꾼 뒤 RGB가 새 알파에 맞게 미리 곱해져 있는지 확인해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`fillBoxRgb`](#fillboxrgb) · [`blitAlpha`](#blitalpha) · [예제](#examples)

## drawBox

**Synopsis**

```cpp
#include <ex.h>

void drawBox(const ExBox* box, uint32 color);
```

**Arguments**

- `box` — 대상 상자입니다. `nullptr` 또는 빈 상자는 이미지 전체를 선택합니다.
- `color` — `0xAARRGGBB` 형식의 색입니다.

**Library**

`libex2` · Cairo

**Description**

잘린 상자의 경계 안쪽에 1픽셀 테두리를 직접 씁니다. 색을 섞지 않습니다. 완전히 바깥에 있는 상자를 걸러 내도록 먼저 `if (box.intersect(bounds)) image.drawBox(&box, color);`처럼 검사해주세요. 교집합이 비어 있으면 호출하지 말아주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`fillBox`](#fillbox) · [`ExBox::intersect`](ExBox.md#intersect) · [예제](#examples)

## blit

**Synopsis**

```cpp
#include <ex.h>

void blit(int32 dx, int32 dy, int32 w, int32 h,
          const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · Cairo

**Description**

현재 이미지에 ARGB 전체를 복사합니다. 네 복사 함수는 공통으로 두 버퍼 경계에서 자르며 크기를 바꾸지 않습니다. 두 이미지 모두 픽셀이 있고 서로 달라야 합니다. 단언 검사만으로 잘못된 입력의 처리가 중단된다고 가정하지 말아주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`blitRgb`](#blitrgb) · [`blitAlpha`](#blitalpha) · [`blitAlphaOver`](#blitalphaover) · [예제](#examples)

## blitRgb

**Synopsis**

```cpp
#include <ex.h>

void blitRgb(int32 dx, int32 dy, int32 w, int32 h,
             const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · Cairo

**Description**

현재 구현은 `blit()`처럼 원본의 알파까지 복사합니다. 대상의 알파가 필요하면 덮어쓰기 전에 보관해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`blit`](#blit) · [`fillBoxRgb`](#fillboxrgb) · [예제](#examples)

## blitAlpha

**Synopsis**

```cpp
#include <ex.h>

void blitAlpha(int32 dx, int32 dy, int32 w, int32 h,
               const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · Cairo

**Description**

원본의 알파만 복사합니다. 대상의 RGB는 유지됩니다. 반투명 이미지를 합성하기 전에 새 알파에 맞게 RGB를 조정해주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`blit`](#blit) · [`fillBoxAlpha`](#fillboxalpha) · [예제](#examples)

## blitAlphaOver

**Synopsis**

```cpp
#include <ex.h>

void blitAlphaOver(int32 dx, int32 dy, int32 w, int32 h,
                   const ExImage* srcimg, int32 sx, int32 sy);
```

**Arguments**

- `dx`, `dy` — 대상의 시작 좌표입니다.
- `w`, `h` — 복사할 너비와 높이입니다.
- `srcimg` — 대상과 다른 32비트 원본 이미지입니다.
- `sx`, `sy` — 원본의 시작 좌표입니다.

**Library**

`libex2` · Cairo

**Description**

미리 알파를 곱한 원본을 대상 위에 합성합니다. 불투명한 픽셀은 교체하고 완전히 투명한 0 픽셀은 건너뜁니다. 반투명한 픽셀은 원본에 대상의 잔여분을 더합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 이미지 처리. 한 번에 한 스레드만 같은 이미지에 접근해주세요.

**See also**

[`load`](#load) · [`blit`](#blit) · [예제](#examples)

## Examples

투명한 32 × 32 아이콘에 주황색 사각형을 넣고 바둑판 위에 합성합니다. 왼쪽 위의 배경색과 중앙 색을 확인합니다.

```cpp
#include <ex.h>
#include <cstdio>
#include <cstring>

uint32 pixel(const ExImage& image, int32 x, int32 y) {
    uint32 result;
    std::memcpy(&result, image.bits + y * image.bpl + x * 4, sizeof(result));
    return result;
}

int main() {
    ExImage icon, dst;
    if (!icon.init(32, 32, Ex_IMAGE_DIRECT_8888) ||
        !dst.init(32, 32, Ex_IMAGE_DIRECT_8888)) return 1;
    std::memset(icon.bits, 0, icon.getBitsSize());
    std::memset(dst.bits, 0, dst.getBitsSize());
    const ExBox dot(8, 8, 24, 24);
    icon.fillBox(&dot, 0xFFE08020U);
    for (int32 y = 0; y < 32; y += 8) {
        for (int32 x = 0; x < 32; x += 8) {
            const ExBox cell(x, y, x + 8, y + 8);
            dst.fillBox(&cell, ((x + y) / 8) % 2 ? 0xFFCCCCCCU : 0xFFFFFFFFU);
        }
    }
    dst.blitAlphaOver(0, 0, 32, 32, &icon, 0, 0);
    const uint32 corner = pixel(dst, 0, 0);
    const uint32 center = pixel(dst, 16, 16);
    std::printf("%08X %08X\n", corner, center);
    return corner == 0xFFFFFFFFU && center == 0xFFE08020U ? 0 : 2;
}
```

`FFFFFFFF FFE08020`을 출력하면 투명한 모서리 아래의 흰색과 중앙의 주황색이 모두 유지된 것입니다.

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExImage`로 설정해주세요.

한 줄에 정사각형 아이콘이 나열된 파일에서 하나를 골라 위젯 위치에 그립니다. 먼저 `Icon icon;`을 만들고 `icon.load("strip.png", 1)`로 두 번째 아이콘을 선택해주세요. 성공하면 `widget.drawFunc = icon.callback();`과 `widget.setSize(ExSize(icon.image.height));`로 그리기와 크기를 설정합니다. 등록한 `Icon` 객체와 이미지는 콜백을 사용하는 동안 유지합니다.

```cpp
#include <ex.h>

struct Icon {
    ExImage image;
    int32 index = 0;

    static void draw(Icon* icon, ExCanvas* canvas, const ExWgtRes* widget,
                     const ExRegion* damage) {
        if (!icon->image.crs || damage->empty()) return;
        ExCairo cr(canvas, damage);
        const ExRect rect(widget->calcRect());
        const int32 size = icon->image.height;
        cr_rectangle(cr, rect.x, rect.y, size, size);
        cr_clip(cr);
        cr_set_source_surface(cr, icon->image.crs, rect.x - icon->index * size, rect.y);
        cr_paint(cr);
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

[페이지 처음](#eximage-api) · [API 색인](README.md)
