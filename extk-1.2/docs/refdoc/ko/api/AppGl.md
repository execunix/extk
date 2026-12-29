# AppGl 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/AppGl.md)

`libex2`는 `Exgl`과 `exgl_*` 함수로 ARGB32 이미지에 직접 그립니다. 앱 공용 헤더의 기본 `AppGl`은 `Exgl`의 별칭입니다.

[appdemo](../app/appdemo.md#exgl)에서 `CONF_CAIRO=y`를 선택하면 [빌드 규칙](../../../../mkcore/cairo.mk)이 C++ 매크로 `CONF_CAIRO`를 `1`로 정의합니다. 이때 앱은 `AppGl` 클래스로 Cairo를 직접 호출합니다. 아래 `AppGl`과 `cairo_*` 항목은 이 구성을 설명합니다.

[`ExCanvas::dc`](ExCanvas.md#dc)에 연결하는 `ExAppGl`은 앱이 정의합니다. 앱은 그리기 콜백에서 `AppGl`을 생성해 현재 캔버스의 `gc`를 공유할 수 있습니다.

EXGL의 이미지 알파 합성은 미리 준비한 버퍼를 사용하며 그리기 중에 메모리를 동적으로 할당하지 않습니다. 자동 벡터화 효과가 작은 64비트 대상에서는 `EXGL_SIMD=packed`를 지정해 두 픽셀을 함께 처리하는 C++17 경로를 [기본 경로와 비교](../app/appdemo.md#exgl-합성-성능-비교하기)할 수 있습니다. 32비트 대상에서는 `scalar`로 동작합니다.

실제 구현은 [앱 공용 소스](../../../../appcommon/appgl.cpp)에서 제공합니다. 툴킷을 정적·공유 방식으로 링크할 때 모두 이 소스를 앱과 함께 컴파일하고 실행 파일에 Cairo와 FreeType을 링크합니다. `libex2`와 `libextk`는 Cairo를 직접 링크하지 않습니다.

[appcommon/appgl.h](../../../../appcommon/appgl.h) · [appcommon/appgl.cpp](../../../../appcommon/appgl.cpp) · [libex2/extk/excanvas.h](../../../../libex2/extk/excanvas.h)

[`Exgl`](#exgl) · [`exgl_create`](#exgl_create) · [`AppGl`](#appgl) · [`fill_rect_rgba`](#fill_rect_rgba) · [`Face`](#face) · [`set_font`](#set_font) · [`show_text`](#show_text) · [`text_align`](#text_align) · [`text_extent`](#text_extent) · [`cairo_surface_flush`](#cairo_surface_flush) · [`cairo_surface_write_to_png`](#cairo_surface_write_to_png) · [`cairo_scaled_font_text_to_glyphs`](#cairo_scaled_font_text_to_glyphs)

## Exgl

**Synopsis**

```cpp
#include <extk2.h>

using Point = ExglPoint;
using Size = ExglSize;
using Rect = ExglRect;
using Box = ExglBox;
using Color = ExglColor;

Exgl(const ExCanvas* canvas, const ExRegion* damage) noexcept;
~Exgl() noexcept;
exgl_t* eg() const noexcept;
ExglCtx* cr() const noexcept;
void fill_rect_rgba(const Rect& r, const Color& c);
```

**Arguments**

`canvas`는 그릴 캔버스이고 `damage`는 윈도우 좌표의 변경 영역입니다. `r`과 `c`는 채울 사각형과 색입니다.

**Library**

`libex2`

**Description**

`Exgl`은 EXGL 그리기 컨텍스트 [`ExglCtx`](../../../../libex2/exgl/exglctx.h)를 소유합니다. `eg()`와 `cr()`은 같은 포인터를 반환합니다. 같은 버퍼에 Cairo로 그릴 때는 `AppGl`의 범위가 끝난 뒤 EXGL로 돌아갑니다.

[exgltypes.h](../../../../libex2/exgl/exgltypes.h)만 포함해도 실수 좌표와 색상을 사용할 수 있습니다. `Exgl`의 기존 이름은 아래 타입의 별칭입니다.

| 타입 | 별칭 | 용도 |
| --- | --- | --- |
| `ExglPoint` | `Exgl::Point` | 점의 좌표 `x`, `y` |
| `ExglSize` | `Exgl::Size` | 너비 `w`와 높이 `h` |
| `ExglRect` | `Exgl::Rect` | 왼쪽 위 좌표와 크기입니다. `p2()`는 오른쪽 아래 좌표를 반환합니다. |
| `ExglBox` | `Exgl::Box` | 네 경계 `l`, `t`, `r`, `b`입니다. `width()`와 `height()`는 각각 `r - l`과 `b - t`를 반환합니다. |
| `ExglColor` | `Exgl::Color` | `setv(r, g, b, a)`는 `FD8V()`를 호출해 각 채널 값을 255로 나눕니다. `setv(rgb)`는 하위 24비트만 사용하고 알파를 1로 설정합니다. |

**Returns**

`cr()`는 현재 그리기 범위에서만 유효한 EXGL 컨텍스트를 반환합니다.

**Classification**

GUI 스레드에서 사용합니다.

**See also**

[ExCanvas](ExCanvas.md) · [AppGl](#appgl) · [콜백 교체 예제](../../../../libex2/exux/tests/exgl/drawing.h)

## exgl_create

**Synopsis**

```cpp
#include <exglapi.h>

exgl_t* exgl_create(exgl_surface_t* target);
void exgl_destroy(exgl_t* c);
void exgl_save(exgl_t* c);
void exgl_restore(exgl_t* c);
void exgl_rectangle(exgl_t* c, double x, double y, double w, double h);
void exgl_clip(exgl_t* c);
void exgl_fill(exgl_t* c);
exgl_status_t exgl_status(const exgl_t* c);
```

**Arguments**

`target`은 ARGB32 이미지이고 `c`는 그리기 컨텍스트입니다. `x`, `y`, `w`, `h`로 사용자 좌표의 사각형을 지정합니다.

**Library**

`libex2` · [exglapi.h](../../../../libex2/exgl/exglapi.h) · [exglctx.h](../../../../libex2/exgl/exglctx.h) · [exglctx.cpp](../../../../libex2/exgl/exglctx.cpp) · [exglapi.cpp](../../../../libex2/exgl/exglapi.cpp) · [exglpath.cpp](../../../../libex2/exgl/exglpath.cpp) · [exglraster.cpp](../../../../libex2/exgl/exglraster.cpp)

**Description**

`exgl_create()`로 만든 컨텍스트만 `exgl_destroy()`로 해제합니다. 위젯에서는 `Exgl draw(canvas, damage)`의 수명 안에서 `draw.eg()`를 빌려 사용합니다. 빌린 이미지는 사용하는 동안 유지해주세요. `exgl_image_surface_create_for_data()`는 행 끝의 여유 공간을 포함한 픽셀 버퍼를 빌립니다. 이미지 생성 함수로 만든 표면은 `exgl_surface_destroy()`로 해제합니다.

그리기 상태는 8단계까지 저장합니다. 색과 이미지, 좌표 변환, 사각형 클립, 선과 글꼴 설정을 복원하며 현재 경로는 그대로 유지합니다. 한 경로에는 여러 윤곽선을 합해 정점을 64개까지 넣을 수 있습니다. `exgl_clip()`은 장치 좌표에서 축에 평행한 사각형을 클립으로 적용하고 경로를 비웁니다. `exgl_fill()`은 채운 뒤 경로를 비우며 `exgl_fill_preserve()`는 경로를 유지합니다. 선형 그라데이션의 색상 지점은 최대 8개입니다.

선분 없이 `exgl_move_to()`를 연속으로 호출하면 마지막 위치만 남습니다. `exgl_show_text()`는 글자 너비만큼 현재 점을 옮깁니다. 글자 뒤에 사각형을 추가해 클립을 지정할 때 선분이 없는 이동은 클립에 영향을 주지 않습니다. 기존 도형도 경로에 있으면 `exgl_new_path()`로 경로를 비운 뒤 클립 사각형을 추가해주세요.

`Exgl::fill_rect_rgba()`는 사각형을 현재 경로에 추가하고 전체 경로를 채운 뒤 비웁니다. 좌표축에 평행한 사각형 하나를 채울 때는 픽셀을 덮는 면적에 따라 경계를 처리합니다. `EXGL_ANTIALIAS_NONE`에서는 픽셀 중심을 기준으로 채웁니다. 한 번의 `exgl_stroke()` 호출에서 선분이 겹쳐도 픽셀마다 한 번만 합성합니다.

`exgl_show_text()`와 `exglText()`는 현재 소스와 합성 연산을 글리프 마스크에 적용합니다. `Exgl::text_align()`의 인스턴스 함수는 `exgl_restore()`로 복원한 글꼴과 크기를 사용합니다. 이미지를 평행 이동할 때 `EXGL_OPERATOR_OVER`와 `EXGL_OPERATOR_SOURCE`는 같은 가로 보간과 세로 반올림을 적용합니다.

**Returns**

`exgl_create()`는 컨텍스트를 반환하고 실패하면 `nullptr`를 반환합니다. `exgl_status()`로 `EXGL_STATUS_SUCCESS` 또는 오류를 확인합니다. 정점 한도를 넘긴 경로는 다음 채우기나 선 그리기에서 폐기합니다.

**Classification**

CPU에서 동기 방식으로 그립니다. 같은 픽셀에 접근할 때는 호출자가 동기화합니다.

**See also**

[Exgl](#exgl) · [ExImage](ExImage.md) · [EXGL test](../../../../appdemo/tests/render_exgl.cpp)

## AppGl

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

AppGl(const ExCanvas* const canvas, const ExRegion* const damage) noexcept;
explicit AppGl(const Exgl& gl) noexcept;
static ImageSurface surface(const ExImage& image) noexcept;
~AppGl() noexcept;
operator cairo_t* () const noexcept;
cairo_t* cr() const noexcept;
```

**Arguments**

- `canvas` — 초기화한 캔버스입니다. 그리기를 마칠 때까지 유지해주세요.
- `damage` — 윈도우 좌표의 변경 영역입니다. Draw 콜백에서는 전달받은 영역을 그대로 넘깁니다. `nullptr`이면 추가 클립을 설정하지 않습니다.
- `gl` — 캔버스와 변경 영역을 가져올 `Exgl`입니다. EXGL의 현재 경로나 색상은 복사하지 않습니다.
- `image` — `surface()`가 픽셀 주소, 너비, 높이와 행 간격을 빌려 쓸 ARGB32 이미지입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

그리기 콜백에서 [캔버스](ExCanvas.md)와 비어 있지 않은 변경 영역으로 지역 객체를 만들어주세요. 빈 영역이면 그리기를 건너뛰어주세요. `cr()`과 암시적 `cairo_t*` 변환은 같은 컨텍스트를 빌립니다. `cairo_move_to()`나 `cairo_stroke()`에 객체를 직접 넘길 수 있습니다. `cairo_reset_clip()`으로 변경 영역 제한을 지우지 말아주세요. [Cairo 매뉴얼](https://www.cairographics.org/manual/)에서 대응하는 `cairo_*` 함수를 확인할 수 있습니다.

생성자는 캔버스의 픽셀을 빌려 Cairo 표면과 컨텍스트를 만들고 원점과 클립을 설정합니다. 소멸자는 표면에 쓰기를 완료하고 컨텍스트를 해제한 뒤 EXGL에 변경을 알립니다. `surface()`가 반환한 표면을 사용하는 동안 원본 이미지의 픽셀 버퍼를 유지해주세요.

| 작업 | 관련 함수 | 사용 방법 |
| --- | --- | --- |
| 변환과 경로 | `cairo_matrix_multiply`, `cairo_copy_path`, `cairo_append_path` | 복사한 경로를 `cairo_path_destroy`로 해제해주세요. |
| 패턴 | `cairo_pattern_set_filter`, `cairo_mesh_pattern_*`, `cairo_raster_source_pattern_*` | 생성한 패턴을 `cairo_pattern_destroy`로 해제해주세요. |
| 그리기 기록 | `cairo_recording_surface_create`, `cairo_recording_surface_ink_extents` | 기록한 명령이 그린 범위를 조회할 수 있습니다. |
| 그리기 통계 | `cairo_surface_create_observer`, `cairo_surface_observer_print` | 관찰용 표면에 그린 작업의 통계를 콜백으로 받습니다. |
| 문서 정보 | `cairo_tag_begin`, `cairo_tag_end`, `cairo_surface_supports_mime_type` | 태그는 시작과 끝을 짝지어주세요. MIME 형식 지원 여부는 대상 표면에 따라 달라집니다. |
| 장치 | `cairo_surface_get_device`, `cairo_device_acquire`, `cairo_device_release` | 장치가 없으면 `nullptr`입니다. 획득에 성공한 경우에만 해제해주세요. |
| 글꼴 | `cairo_font_options_set_variations`, `cairo_user_font_face_*` | 글꼴의 변형 축을 설정하거나 글리프 그리기 콜백을 등록합니다. |

FreeType 글꼴의 기본 핸들은 `cairo_ft_scaled_font_lock_face()`로 빌립니다. 성공하면 같은 글꼴에 `cairo_ft_scaled_font_unlock_face()`를 호출해주세요. `CAIRO_HAS_FC_FONT`가 설정되어 있으면 Fontconfig 패턴을 받는 함수도 사용할 수 있습니다.

`CAIRO_VERSION`은 빌드에 사용한 헤더의 버전이고 `cairo_version_string()`은 실행 중인 Cairo 버전입니다.

**Returns**

생성자와 소멸자는 반환값이 없습니다. `cr()`과 `cairo_t*` 변환으로 얻은 포인터의 소유자는 `AppGl`입니다. 이 포인터에 `cairo_destroy()`를 직접 호출하지 않습니다. `surface()`는 `cairo_surface_destroy()`를 호출하는 스마트 포인터 `ImageSurface`를 반환합니다. 이 포인터는 표면을 소유하고 픽셀은 빌립니다. `auto s = AppGl::surface(image)`로 받았다면 `cairo_surface_status(s.get())`로 상태를 확인합니다.

**Classification**

GUI 스레드에서 위젯을 그릴 때 사용합니다. 작업 스레드에서 그릴 때는 [ExSurface](ExSurface.md)의 별도 버퍼를 사용해주세요.

**See also**

[`fill_rect_rgba`](#fill_rect_rgba) · [ExRender](ExRender.md#render) · [ExWindow](ExWindow.md#flush) · [`cairo_surface_flush`](#cairo_surface_flush)

## fill_rect_rgba

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void fill_rect_rgba(const Rect& r, const Color& c);
void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);
```

**Arguments**

- `r` — 윈도우 좌표의 사각형입니다. 위젯 위치는 `Rect(wgt->calcRect())`로 얻습니다.
- `x`, `y`, `w`, `h` — 왼쪽 위 위치와 크기입니다.
- `c` — 빨강, 초록, 파랑, 알파 순서의 색입니다. 성분은 0부터 1까지입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

현재 경로에 사각형을 추가하고 채운 뒤 경로를 비웁니다. 기본 합성 방식에서는 알파가 1보다 작으면 배경과 섞입니다. `Color(r, g, b, a)`는 알파를 마지막에 받습니다. 필드 선언 순서는 `a, r, g, b`입니다. 0부터 255까지의 정수 성분은 `setv(r, g, b, a)`로 지정해주세요. `setv(0x2D3440U)`는 불투명한 RGB를 선택합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`AppGl`](#appgl) · [`show_text`](#show_text) · [`ExImage::fillBox`](ExImage.md#fillbox) · [예제](#examples)

## Face

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

struct Face {
    cairo_font_face_t* crf;
    struct FT_FaceRec_* ftFace;
    static void initFtLib();
    static void finiFtLib();
    bool load(const char* path, const char* name);
    void destroy();
};
```

**Arguments**

- `path` — 글꼴을 담은 폴더의 경로입니다.
- `name` — 글꼴 파일명입니다. Windows에서는 경로와 이름 모두 UTF-8입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

각 소유자는 `initFtLib()`과 `finiFtLib()`을 한 쌍으로 호출합니다. 마지막 소유자가 `finiFtLib()`을 호출하면 FreeType이 종료됩니다. `Face face{};`로 두 포인터를 0으로 초기화하고 `load()`로 첫 번째 서체를 엽니다. 성공하면 `crf`가 Cairo 글꼴, `ftFace`가 FreeType 핸들입니다.

앱이 공용 글꼴을 관리하면 메인 스레드에서 [`ExApp::runGui()`](ExApp.md#rungui)를 호출하기 전에 FreeType을 초기화하고 글꼴을 읽을 수 있습니다. GUI 스레드가 실행되는 동안에는 GUI 스레드에서만 이 글꼴과 공유 FreeType 라이브러리를 사용합니다. 메인 스레드는 GUI 스레드가 종료되어 `runGui()`가 반환한 뒤에 글꼴과 FreeType을 정리합니다.

`Face`가 사용하는 글꼴은 앱에서 직접 해제해야 합니다. 같은 객체에 다른 글꼴을 읽으려면 먼저 기존 글꼴을 참조하는 `ExWindow`와 그리기 컨텍스트를 모두 정리하고 `destroy()`를 호출해주세요. 앱을 종료할 때도 같은 순서로 각 글꼴을 해제한 뒤 마지막으로 `finiFtLib()`을 호출합니다.

**Returns**

`load()`는 성공하면 `true`입니다. FreeType 미초기화, 널 인자, 파일 열기나 글꼴 생성 실패 시 `false`입니다. 나머지는 반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 실행 중에는 GUI 스레드에서 사용합니다.

**See also**

[`set_font`](#set_font) · [`text_extent`](#text_extent) · [예제](#examples)

## set_font

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void set_font(cairo_font_face_t* font, float64 size);
```

**Arguments**

- `font` — 불러온 글꼴의 `Face::crf`입니다.
- `size` — 사용자 좌표 단위의 크기입니다. 기본 변환에서는 픽셀입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

컨텍스트에 글꼴과 크기를 설정하고 세로 방향 글꼴 정보를 `canvas->fe`에 저장합니다. 각 콜백에서 그리기 전에 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`Face`](#face) · [`show_text`](#show_text) · [`text_align`](#text_align) · [예제](#examples)

## show_text

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void show_text(const char* utf8, const Color& c, const Rect& r, uint32 align = 0U);
void show_text(const char* utf8, const Color& c, const Point& p);
void show_text(const char* utf8, float64 r, float64 g, float64 b, float64 x, float64 y);
```

**Arguments**

- `utf8` — 널 문자로 끝나는 UTF-8 문자열입니다.
- `align` — `Left`, `Center`, `Right` 중 하나와 `Top`, `VCenter`, `Bottom` 중 하나를 비트 OR로 결합합니다. 0은 양쪽 모두 가운데입니다.
- `c`, `r`, `g`, `b` — 글자색 또는 0부터 1까지의 RGB 성분입니다. 알파는 무시합니다.
- `r` (`Rect`) — 배치할 사각형입니다.
- `p`, `x`, `y` — 기준선의 시작점입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

현재 글꼴로 한 줄을 그립니다. 사각형 형식은 `text_align()`으로 시작점을 계산하고, 좌표 형식은 지정한 기준선에서 시작합니다. 줄바꿈이나 말줄임을 하지 않으며 사각형은 클립을 추가하지 않습니다. 긴 문자열이 넘치지 않게 하려면 별도 클립을 지정해주세요. 반투명 글자는 `cairo_set_source_rgba()`, `cairo_move_to()`, `cairo_show_text()`로 그려주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`set_font`](#set_font) · [`text_align`](#text_align) · [ExTextLayout](ExTextLayout.md) · [예제](#examples)

## text_align

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

Point text_align(const char* utf8, const Rect& r, uint32 align = 0U);
static Point text_align(const cairo_font_extents_t& fe, const cairo_text_extents_t& te,
                        const Rect& r, uint32 align = 0U);
```

**Arguments**

- `utf8` — 널 문자로 끝나는 UTF-8 문자열입니다.
- `align` — `Left`, `Center`, `Right` 중 하나와 `Top`, `VCenter`, `Bottom` 중 하나를 비트 OR로 결합합니다. 0은 양쪽 모두 가운데입니다.
- `r` — 배치할 사각형입니다.
- `fe`, `te` — 같은 글꼴과 크기에서 얻은 글꼴 및 문자열 측정값입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

인스턴스 함수는 현재 컨텍스트에서 문자열을 재고 `set_font()`가 채운 `canvas->fe`를 사용합니다. 정적 함수는 전달한 측정값을 사용합니다. 가로는 글자 폭과 `x_bearing`, 세로는 글꼴 높이와 `descent`를 반영합니다.

**Returns**

그리지 않고 기준선 시작점 `Point`를 반환합니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`show_text`](#show_text) · [`text_extent`](#text_extent) · [예제](#examples)

## text_extent

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

static void text_extent(cairo_t* cr, cairo_font_face_t* crf, float64 size,
                        const char* utf8, cairo_text_extents_t* te);
```

**Arguments**

- `utf8` — 널 문자로 끝나는 UTF-8 문자열입니다.
- `cr` — 측정에 사용할 Cairo 컨텍스트입니다.
- `crf`, `size` — 측정할 글꼴과 크기입니다.
- `te` — 측정값을 받을 유효한 주소입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

문자열을 그리지 않고 잉크 범위와 다음 글자까지의 진행량을 구합니다. 컨텍스트의 글꼴과 크기를 바꾸므로 이전 설정을 유지하려면 `cairo_save()`와 `cairo_restore()` 사이에서 호출해주세요. `set_font()`와 달리 `canvas->fe`를 갱신하지 않습니다.

**Returns**

반환값이 없으며 결과를 `te`에 씁니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`text_align`](#text_align) · [`set_font`](#set_font) · [예제](#examples)

## cairo_surface_flush

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

void cairo_surface_flush(cairo_surface_t* surface);
void cairo_surface_mark_dirty(cairo_surface_t* surface);
void cairo_surface_mark_dirty_rectangle(cairo_surface_t* surface, int32 x, int32 y,
                                     int32 width, int32 height);
```

**Arguments**

- `surface` — 픽셀에 접근할 이미지 표면입니다.
- `x`, `y`, `width`, `height` — 변경한 사각형의 시작 위치와 크기입니다. 단위는 픽셀입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

픽셀을 읽거나 쓰기 전에 `cairo_surface_flush()`로 그리기를 마쳐주세요. `cairo_image_surface_get_data()`가 반환하는 버퍼는 표면이 관리합니다. 행 간격은 `cairo_image_surface_get_stride()`로 구해주세요. 픽셀을 쓴 뒤에는 변경한 사각형을 알리거나 `cairo_surface_mark_dirty()`로 전체 표면이 바뀌었다고 알려주세요. 읽기만 했다면 생략합니다.

`cairo_get_target()`은 빌린 표면을 반환합니다. `cairo_image_surface_create_for_data()`에 전달한 버퍼는 호출자가 표면을 사용하는 동안 유지해주세요. `cairo_surface_map_to_image()`로 얻은 이미지는 `cairo_surface_unmap_image()`로 반납해주세요.

**Returns**

반환값이 없습니다. `cairo_surface_status()`로 상태를 확인해주세요.

**Classification**

이미지 버퍼 접근. 같은 버퍼에 동시에 접근하면 호출자가 동기화해야 합니다.

**See also**

[`cairo_surface_write_to_png`](#cairo_surface_write_to_png) · [Examples](#examples)

## cairo_surface_write_to_png

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

// AppGl
static cairo_status_t writePng(cairo_surface_t* surface, const char* filename);
static cairo_surface_t* readPng(const char* filename);

cairo_status_t cairo_surface_write_to_png(cairo_surface_t* surface, const char* filename);
cairo_status_t cairo_surface_write_to_png_stream(cairo_surface_t* surface, cairo_write_func_t write_func, void* closure);
cairo_surface_t* cairo_image_surface_create_from_png(const char* filename);
cairo_surface_t* cairo_image_surface_create_from_png_stream(cairo_read_func_t read_func, void* closure);
```

**Arguments**

- `surface` — PNG로 저장할 표면입니다.
- `filename` — 널 문자로 끝나는 UTF-8 경로입니다.
- `write_func`, `read_func` — 요청한 바이트 수를 모두 처리하는 콜백입니다.
- `closure` — 호출이 끝날 때까지 유효한 콜백 인자입니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

앱에서 UTF-8 경로로 PNG를 다룰 때는 [`AppGl::writePng()`와 `AppGl::readPng()`](../../../../appcommon/appgl.cpp)를 사용할 수 있습니다. Windows에서는 UTF-8 경로를 변환해 `_wfopen()`으로 파일을 열고 Cairo의 스트림 함수를 사용합니다. 쓰기는 파일을 닫는 중에 생긴 오류도 보고합니다. Linux에서는 유효한 경로를 Cairo 파일 함수에 전달합니다.

메모리나 소켓으로 직접 주고받을 때는 스트림 함수를 사용합니다. 콜백은 요청한 바이트를 모두 처리하면 `CAIRO_STATUS_SUCCESS`를, 실패하면 `CAIRO_STATUS_WRITE_ERROR`나 `CAIRO_STATUS_READ_ERROR`를 반환합니다. 콜백 밖으로 C++ 예외가 전파되지 않도록 처리해주세요.

**Returns**

저장 함수는 `CAIRO_STATUS_SUCCESS` 또는 오류 코드를 반환합니다. 읽기 함수는 호출자가 소유하는 표면을 반환합니다. `cairo_surface_status()`로 읽기 성공 여부를 확인하고 오류 표면도 `cairo_surface_destroy()`로 해제해주세요.

**Classification**

동기 PNG 입출력.

**See also**

[`cairo_surface_flush`](#cairo_surface_flush) · [ExIconv](ExIconv.md) · [Examples](#examples)

## cairo_scaled_font_text_to_glyphs

**Synopsis**

```cpp
#include <extk2.h>
#include <appgl.h>

cairo_status_t cairo_scaled_font_text_to_glyphs(cairo_scaled_font_t* scaled_font, float64 x, float64 y,
        const char* utf8, int32 utf8_len, cairo_glyph_t** glyphs, int32* num_glyphs,
        cairo_text_cluster_t** clusters, int32* num_clusters, cairo_text_cluster_flags_t* cluster_flags);
```

**Arguments**

- `scaled_font`, `x`, `y` — 크기와 변환이 적용된 글꼴과 텍스트 시작 좌표입니다.
- `utf8`, `utf8_len` — UTF-8 문자열과 바이트 수입니다. 널 문자로 끝나는 문자열에는 `-1`을 사용할 수 있습니다.
- `glyphs`, `num_glyphs` — 글리프 배열과 개수를 받습니다.
- `clusters`, `num_clusters`, `cluster_flags` — 입력 바이트와 글리프의 대응 정보, 항목 수와 글리프 진행 방향을 받습니다.

**Library**

`appcommon/appgl.cpp` · Cairo

**Description**

글리프만 필요하면 클러스터 출력 인자 세 개에 모두 `nullptr`를 전달합니다. Cairo에서 배열을 할당하도록 하려면 배열 포인터를 `nullptr`로, 개수를 0으로 초기화한 뒤 각각의 주소를 넘겨주세요. 할당받은 배열은 `cairo_glyph_free()`와 `cairo_text_cluster_free()`로 해제해주세요.

**Returns**

성공하면 `CAIRO_STATUS_SUCCESS`를 반환합니다. 유효하지 않은 UTF-8을 전달하면 `CAIRO_STATUS_INVALID_STRING`을 반환합니다.

**Classification**

글리프 변환. 한글 편집의 커서 경계는 [ExTextLayout](ExTextLayout.md)로 계산해주세요.

**See also**

[ExTextLayout](ExTextLayout.md#shape) · [ExIconv](ExIconv.md#exvalidutf8) · [Examples](#examples)

## Examples

![8 × 6 표시가 이동하면 이전 위치와 새 위치를 합쳐 변경 영역으로 사용합니다.](img/ExRender.svg)

[ExRender 예제](ExRender.md#examples)의 두 사각형을 변경 영역으로 지정합니다. 흰색으로 덮어 이전 표시를 지우고 새 위치에 청록색 사각형을 그립니다. 마지막으로 왼쪽 위 한 픽셀을 검은색으로 직접 바꿉니다.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <cstring>

int main() {
    ExCanvas canvas;
    if (!canvas.init(800, 480)) return 1;
    {
        AppGl background(&canvas, nullptr);
        cairo_set_source_rgb(background, 1., 1., 1.);
        cairo_paint(background);
        cairo_set_source_rgb(background, 1., 0., 0.);
        cairo_rectangle(background, 10., 20., 8., 6.);
        cairo_fill(background);
    }

    ExRegion damage(ExBox(10, 20, 18, 26));
    damage.combine(ExBox(300, 400, 308, 406));
    {
        AppGl draw(&canvas, &damage);
        cairo_set_source_rgb(draw.cr(), 1., 1., 1.);
        cairo_paint(draw.cr());
        draw.fill_rect_rgba(300., 400., 8., 6., AppGl::Color(0., 0.5, 0.5));
        if (cairo_status(draw) != CAIRO_STATUS_SUCCESS) return 2;
    }

    auto surface = AppGl::surface(canvas.gc);
    cairo_surface_t* const image = surface.get();
    cairo_surface_flush(image);
    if (cairo_surface_status(image) != CAIRO_STATUS_SUCCESS ||
        cairo_image_surface_get_format(image) != CAIRO_FORMAT_ARGB32) return 3;
    uint8* const data = cairo_image_surface_get_data(image);
    const int32 stride = cairo_image_surface_get_stride(image);
    if (!data) return 4;
    const uint32 black = 0xff000000U;
    std::memcpy(data + 400 * stride + 300 * sizeof(black), &black, sizeof(black));
    cairo_surface_mark_dirty_rectangle(image, 300, 400, 1, 1);
    return cairo_surface_write_to_png(image, "marker.png") == CAIRO_STATUS_SUCCESS ? 0 : 5;
}
```

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=AppGl`로 설정해주세요. 성공하면 0을 반환하고 실행 디렉터리에 `marker.png`를 만듭니다. `(10, 20)`은 흰색, `(300, 400)`은 검은색, `(301, 400)`은 청록색입니다.

다음 콜백은 어두운 패널에 주황색 호와 백분율을 그립니다. 글자 너비에 좌우 여백 12픽셀씩을 더해 최소 폭을 구합니다. `Face::initFtLib()` 다음에 `AppGl::Face face{};`와 `face.load(dir, "NanumGothic.ttf")`로 글꼴을 준비해주세요. 성공하면 `ExDrawFunc(drawGauge, face.crf)`를 사용합니다.

글꼴을 쓰는 `ExWindow`를 정리한 뒤에는 `face.destroy()`를 호출해주세요. 불러오기에 실패한 경우에도 `Face::finiFtLib()`으로 초기화 호출과 짝을 맞춥니다.

```cpp
#include <extk2.h>
#include <appgl.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

int32 fitWidth(cairo_t* cr, cairo_font_face_t* font, const char* text) {
    cairo_text_extents_t te{};
    cairo_save(cr);
    AppGl::text_extent(cr, font, 18., text, &te);
    cairo_restore(cr);
    return static_cast<int32>(std::ceil(te.width)) + 24;
}

void drawGauge(cairo_font_face_t* font, ExCanvas* canvas,
               const ExWgtRes* widget, const ExRegion* damage) {
    if (!font || damage->empty()) return;
    AppGl cr(canvas, damage);
    const AppGl::Rect rect(widget->calcRect());
    AppGl::Color bg;
    bg.setv(0x2D3440U);
    cr.fill_rect_rgba(rect, bg);

    const int value = std::clamp(widget->value, 0, 100);
    char text[8];
    std::snprintf(text, sizeof(text), "%d%%", value);
    if (rect.w < fitWidth(cr, font, text) || rect.h < 28.) return;
    const double radius = std::min(rect.w, rect.h) / 2. - 4.;
    constexpr double pi = 3.141592653589793;
    cairo_arc(cr, rect.x + rect.w / 2., rect.y + rect.h / 2., radius,
           -pi / 2., -pi / 2. + 2. * pi * value / 100.);
    cairo_set_line_width(cr, 4.);
    cairo_set_source_rgb(cr, .9, .5, .1);
    cairo_stroke(cr);
    cr.set_font(font, 18.);
    cr.show_text(text, AppGl::Color(1., 1., 1.), rect,
                 AppGl::Center | AppGl::VCenter);
}
```

[cairo.cpp](../../../../libex2/exux/tests/cairo.cpp) · [페이지 처음](#appgl-클래스) · [API 색인](README.md)
