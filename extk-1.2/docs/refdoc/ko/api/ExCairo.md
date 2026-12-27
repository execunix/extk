# ExCairo API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExCairo.md)

`ExCairo`로 위젯의 변경 영역 안에 그립니다. 이미지의 픽셀을 직접 바꾸거나 PNG를 저장할 때는 `cr_*` 함수를 사용해주세요.

이 문서는 `RENDERER=cairo` 구성을 기준으로 합니다. [appdemo의 기본 렌더러인 EXGL](../app/appdemo.md#exgl)은 데모에 필요한 그리기 기능만 지원합니다. 이때 `cr_t`는 `ExGlContext`, `cr_surface_t`는 `ExImage`이므로 Cairo 함수에 직접 전달할 수 없습니다. 직접 컴파일할 때는 `libex2`와 호출 코드 양쪽에 `-DEX_RENDER_EXGL`을 지정해주세요.

EXGL의 이미지 알파 합성은 미리 준비한 버퍼를 사용하며 그리기 중에 메모리를 동적으로 할당하지 않습니다. 자동 벡터화 효과가 작은 64비트 대상에서는 `EXGL_SIMD=packed`를 지정해 두 픽셀을 함께 처리하는 C++17 경로를 [기본 경로와 비교](../app/appdemo.md#exgl-합성-성능-비교하기)할 수 있습니다. 32비트 대상에서는 `scalar`로 동작합니다.

[libex2/excairo.h](../../../../libex2/excairo.h) · [libex2/excairo.cpp](../../../../libex2/excairo.cpp) · [libex2/excanvas.h](../../../../libex2/excanvas.h)

[`ExCairo`](#excairo) · [`fill_rect_rgba`](#fill_rect_rgba) · [`Face`](#face) · [`set_font`](#set_font) · [`show_text`](#show_text) · [`text_align`](#text_align) · [`text_extent`](#text_extent) · [`cr_surface_flush`](#cr_surface_flush) · [`cr_surface_write_to_png`](#cr_surface_write_to_png) · [`cr_scaled_font_text_to_glyphs`](#cr_scaled_font_text_to_glyphs)

## ExCairo

**Synopsis**

```cpp
#include <ex2.h>

ExCairo(const ExCanvas* const canvas, const ExRegion* const damage) noexcept;
~ExCairo() noexcept;
operator cr_t* () const noexcept;
cr_t* cr() const noexcept;
```

**Arguments**

- `canvas` — 초기화한 캔버스입니다. 그리기를 마칠 때까지 유지해주세요.
- `damage` — 윈도우 좌표로 표현한 비어 있지 않은 변경 영역입니다.

**Library**

`libex2` · Cairo

**Description**

그리기 콜백에서 [캔버스](ExCanvas.md)와 비어 있지 않은 변경 영역으로 지역 객체를 만들어주세요. 빈 영역이면 그리기를 건너뛰어주세요. `cr()`과 암시적 `cr_t*` 변환은 같은 컨텍스트를 빌립니다. `cr_move_to()`나 `cr_stroke()`에 객체를 직접 넘길 수 있습니다. `cr_reset_clip()`으로 변경 영역 제한을 지우지 말아주세요. [Cairo 매뉴얼](https://www.cairographics.org/manual/)에서 대응하는 `cairo_*` 함수를 확인할 수 있습니다.

생성자는 그리기 상태를 저장한 뒤 캔버스 원점을 보정하고 변경 영역에 맞춰 클립을 설정합니다. 소멸자는 상태를 복원합니다. 현재 경로는 저장되지 않으므로 그리기 콜백에서 만든 경로는 채우거나 선을 그리거나 `cr_new_path()`로 비워주세요.

| 작업 | 관련 함수 | 사용 방법 |
| --- | --- | --- |
| 변환과 경로 | `cr_matrix_multiply`, `cr_copy_path`, `cr_append_path` | 복사한 경로를 `cr_path_destroy`로 해제해주세요. |
| 패턴 | `cr_pattern_set_filter`, `cr_mesh_pattern_*`, `cr_raster_source_pattern_*` | 생성한 패턴을 `cr_pattern_destroy`로 해제해주세요. |
| 그리기 기록 | `cr_recording_surface_create`, `cr_recording_surface_ink_extents` | 기록한 명령이 그린 범위를 조회할 수 있습니다. |
| 그리기 통계 | `cr_surface_create_observer`, `cr_surface_observer_print` | 관찰용 표면에 그린 작업의 통계를 콜백으로 받습니다. |
| 문서 정보 | `cr_tag_begin`, `cr_tag_end`, `cr_surface_supports_mime_type` | 태그는 시작과 끝을 짝지어주세요. MIME 형식 지원 여부는 대상 표면에 따라 달라집니다. |
| 장치 | `cr_surface_get_device`, `cr_device_acquire`, `cr_device_release` | 장치가 없으면 `nullptr`입니다. 획득에 성공한 경우에만 해제해주세요. |
| 글꼴 | `cr_font_options_set_variations`, `cr_user_font_face_*` | 글꼴의 변형 축을 설정하거나 글리프 그리기 콜백을 등록합니다. |

FreeType 글꼴의 기본 핸들은 `cr_ft_scaled_font_lock_face()`로 빌립니다. 성공하면 같은 글꼴에 `cr_ft_scaled_font_unlock_face()`를 호출해주세요. `CAIRO_HAS_FC_FONT`가 설정되어 있으면 Fontconfig 패턴을 받는 함수도 사용할 수 있습니다.

`CR_VERSION`은 빌드할 때 사용한 헤더 버전이고 `cr_version_string()`은 실행 중인 Cairo 버전입니다. 버전 헤더를 찾지 못하면 1.16.0 기준으로 선언합니다. `cr_set_hairline()`과 컬러 글꼴 옵션 등 1.18 전용 기능은 `#if CR_VERSION >= CR_VERSION_ENCODE(1, 18, 0)` 안에서 호출해주세요. `cr_path_t`, `cr_rectangle_list_t`, `cr_glyph_t`의 메모리 배치가 바뀌었으므로 라이브러리와 앱을 같은 헤더로 다시 빌드해주세요.

**Returns**

`cr()`은 캔버스에서 빌린 그리기 컨텍스트를 반환합니다. `cr_destroy()`로 해제하지 말아주세요. `cr_create()`로 직접 만든 컨텍스트는 `cr_status()`로 검사하고 오류가 있어도 해제해주세요. `cr_status_to_string()`에서 오류 설명을 얻을 수 있습니다.

**Classification**

GUI 스레드에서 위젯을 그릴 때 사용합니다. 작업 스레드에서 그릴 때는 [EtSurface](EtSurface.md)의 별도 버퍼를 사용해주세요.

**See also**

[`fill_rect_rgba`](#fill_rect_rgba) · [ExRender](ExRender.md#render) · [ExWindow](ExWindow.md#flush) · [`cr_surface_flush`](#cr_surface_flush)

## fill_rect_rgba

**Synopsis**

```cpp
#include <ex2.h>

void fill_rect_rgba(const Rect& r, const Color& c);
void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);
```

**Arguments**

- `r` — 윈도우 좌표의 사각형입니다. 위젯 위치는 `Rect(wgt->calcRect())`로 얻습니다.
- `x`, `y`, `w`, `h` — 왼쪽 위 위치와 크기입니다.
- `c` — 빨강, 초록, 파랑, 알파 순서의 색입니다. 성분은 0부터 1까지입니다.

**Library**

`libex2` · Cairo

**Description**

현재 경로에 사각형을 추가하고 채운 뒤 경로를 비웁니다. 기본 합성 방식에서는 알파가 1보다 작으면 배경과 섞입니다. `Color(r, g, b, a)`는 알파를 마지막에 받습니다. 필드 선언 순서는 `a, r, g, b`입니다. 0부터 255까지의 정수 성분은 `setv(r, g, b, a)`로 지정해주세요. `setv(0x2D3440U)`는 불투명한 RGB를 선택합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`ExCairo`](#excairo) · [`show_text`](#show_text) · [`ExImage::fillBox`](ExImage.md#fillbox) · [예제](#examples)

## Face

**Synopsis**

```cpp
#include <ex2.h>

struct Face {
    cr_font_face_t* crf;
    ft_face_t* ftFace;
    static void initFtLib();
    static void finiFtLib();
    bool load(const char* path, const char* name);
    void destroy();
};
```

**Arguments**

- `path` — 글꼴을 담은 폴더의 경로입니다.
- `name` — 글꼴 파일 이름입니다. Windows에서는 경로와 이름 모두 UTF-8입니다.

**Library**

`libex2` · Cairo

**Description**

각 소유자는 `initFtLib()`과 `finiFtLib()`을 한 쌍으로 호출합니다. 마지막 소유자가 `finiFtLib()`을 호출하면 FreeType이 종료됩니다. `Face face{};`로 두 포인터를 0으로 초기화하고 `load()`로 첫 번째 서체를 엽니다. 성공하면 `crf`가 Cairo 글꼴, `ftFace`가 FreeType 핸들입니다.

앱이 공용 글꼴을 관리하면 메인 스레드에서 [`ExApp::runGui()`](ExApp.md#rungui)를 호출하기 전에 FreeType을 초기화하고 글꼴을 읽을 수 있습니다. GUI 스레드가 실행되는 동안에는 GUI 스레드에서만 이 글꼴과 공유 FreeType 라이브러리를 사용합니다. 메인 스레드는 GUI 스레드가 종료되어 `runGui()`가 반환한 뒤에 글꼴과 FreeType을 정리합니다.

자동 정리되는 객체가 아닙니다. 같은 곳에 새 글꼴을 읽기 전에 기존 글꼴을 해제해주세요. 글꼴을 참조하는 `ExWindow`와 컨텍스트를 모두 정리한 뒤 각 `Face`의 `destroy()`를 호출하고 마지막으로 `finiFtLib()`을 호출합니다.

**Returns**

`load()`는 성공하면 `true`입니다. FreeType 미초기화, 널 인자, 파일 열기나 글꼴 생성 실패 시 `false`입니다. 나머지는 반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 실행 중에는 GUI 스레드에서 사용합니다.

**See also**

[`set_font`](#set_font) · [`text_extent`](#text_extent) · [예제](#examples)

## set_font

**Synopsis**

```cpp
#include <ex2.h>

void set_font(cr_font_face_t* font, float64 size);
```

**Arguments**

- `font` — 불러온 글꼴의 `Face::crf`입니다.
- `size` — 사용자 좌표 단위의 크기입니다. 기본 변환에서는 픽셀입니다.

**Library**

`libex2` · Cairo

**Description**

컨텍스트에 글꼴과 크기를 설정하고 `canvas->fe`에 높이와 기준선 정보를 저장합니다. `ExCairo`가 소멸하면 컨텍스트의 글꼴 설정도 복원됩니다. 같은 서체를 쓰더라도 그리기 콜백마다 먼저 호출해 세로 정렬에 쓰는 측정값을 맞춰주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`Face`](#face) · [`show_text`](#show_text) · [`text_align`](#text_align) · [예제](#examples)

## show_text

**Synopsis**

```cpp
#include <ex2.h>

void show_text(const char* utf8, const Color& c, const Rect& r, uint32 align = 0U);
void show_text(const char* utf8, const Color& c, const Point& p);
void show_text(const char* utf8, float64 r, float64 g, float64 b, float64 x, float64 y);
```

**Arguments**

- `utf8` — 널 문자로 끝나는 UTF-8 문자열입니다.
- `align` — `Left`, `Center`, `Right` 중 하나와 `Top`, `VCenter`, `Bottom` 중 하나를 비트 OR로 결합합니다. 0은 양쪽 모두 가운데입니다.
- `c`, `r`, `g`, `b` — 글자 색 또는 0부터 1까지의 RGB 성분입니다. 알파는 무시합니다.
- `r` (`Rect`) — 배치할 사각형입니다.
- `p`, `x`, `y` — 기준선의 시작점입니다.

**Library**

`libex2` · Cairo

**Description**

현재 글꼴로 한 줄을 그립니다. 사각형 형식은 `text_align()`으로 시작점을 계산하고, 좌표 형식은 지정한 기준선에서 시작합니다. 줄바꿈이나 말줄임을 하지 않으며 사각형은 클립을 추가하지 않습니다. 긴 문자열이 넘치지 않게 하려면 별도 클립을 지정해주세요. 반투명 글자는 `cr_set_source_rgba()`, `cr_move_to()`, `cr_show_text()`로 그려주세요.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`set_font`](#set_font) · [`text_align`](#text_align) · [EtTextLayout](EtTextLayout.md) · [예제](#examples)

## text_align

**Synopsis**

```cpp
#include <ex2.h>

Point text_align(const char* utf8, const Rect& r, uint32 align = 0U);
static Point text_align(const cr_font_extents_t& fe, const cr_text_extents_t& te,
                        const Rect& r, uint32 align = 0U);
```

**Arguments**

- `utf8` — 널 문자로 끝나는 UTF-8 문자열입니다.
- `align` — `Left`, `Center`, `Right` 중 하나와 `Top`, `VCenter`, `Bottom` 중 하나를 비트 OR로 결합합니다. 0은 양쪽 모두 가운데입니다.
- `r` — 배치할 사각형입니다.
- `fe`, `te` — 같은 글꼴과 크기에서 얻은 글꼴 및 문자열 측정값입니다.

**Library**

`libex2` · Cairo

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
#include <ex2.h>

static void text_extent(cr_t* cr, cr_font_face_t* crf, float64 size,
                        const char* utf8, cr_text_extents_t* te);
```

**Arguments**

- `utf8` — 널 문자로 끝나는 UTF-8 문자열입니다.
- `cr` — 측정에 사용할 Cairo 컨텍스트입니다.
- `crf`, `size` — 측정할 글꼴과 크기입니다.
- `te` — 측정값을 받을 유효한 주소입니다.

**Library**

`libex2` · Cairo

**Description**

문자열을 그리지 않고 잉크 범위와 다음 글자까지의 진행량을 구합니다. 컨텍스트의 글꼴과 크기를 바꾸므로 이전 설정을 유지하려면 `cr_save()`와 `cr_restore()` 사이에서 호출해주세요. `set_font()`와 달리 `canvas->fe`를 갱신하지 않습니다.

**Returns**

반환값이 없으며 결과를 `te`에 씁니다.

**Classification**

Linux와 Windows의 위젯 그리기. GUI 스레드에서 사용해주세요.

**See also**

[`text_align`](#text_align) · [`set_font`](#set_font) · [예제](#examples)

## cr_surface_flush

**Synopsis**

```cpp
#include <ex2.h>

void cr_surface_flush(cr_surface_t* surface);
void cr_surface_mark_dirty(cr_surface_t* surface);
void cr_surface_mark_dirty_rectangle(cr_surface_t* surface, int32 x, int32 y,
                                     int32 width, int32 height);
```

**Arguments**

- `surface` — 픽셀에 접근할 이미지 표면입니다.
- `x`, `y`, `width`, `height` — 변경한 사각형의 시작 위치와 크기입니다. 단위는 픽셀입니다.

**Library**

`libex2` · Cairo

**Description**

픽셀을 읽거나 쓰기 전에 `cr_surface_flush()`로 그리기를 마쳐주세요. `cr_image_surface_get_data()`가 반환하는 버퍼는 표면이 관리합니다. 행 간격은 `cr_image_surface_get_stride()`로 구해주세요. 픽셀을 쓴 뒤에는 변경한 사각형을 알리거나 `cr_surface_mark_dirty()`로 전체 표면이 바뀌었다고 알려주세요. 읽기만 한 경우에는 생략합니다.

`cr_get_target()`은 빌린 표면을 반환합니다. `cr_image_surface_create_for_data()`에 전달한 버퍼는 호출자가 표면을 사용하는 동안 유지해주세요. `cr_surface_map_to_image()`로 얻은 이미지는 `cr_surface_unmap_image()`로 반납해주세요.

**Returns**

반환값이 없습니다. `cr_surface_status()`로 상태를 확인해주세요.

**Classification**

이미지 버퍼 접근. 같은 버퍼에 동시에 접근하면 호출자가 동기화해야 합니다.

**See also**

[`cr_surface_write_to_png`](#cr_surface_write_to_png) · [Examples](#examples)

## cr_surface_write_to_png

**Synopsis**

```cpp
#include <ex2.h>

cr_status_t cr_surface_write_to_png(cr_surface_t* surface, const char* filename);
cr_status_t cr_surface_write_to_png_stream(cr_surface_t* surface, cr_write_func_t write_func, void* closure);
cr_surface_t* cr_image_surface_create_from_png(const char* filename);
cr_surface_t* cr_image_surface_create_from_png_stream(cr_read_func_t read_func, void* closure);
```

**Arguments**

- `surface` — PNG로 저장할 표면입니다.
- `filename` — 널 문자로 끝나는 UTF-8 경로입니다.
- `write_func`, `read_func` — 요청한 바이트 수를 모두 처리하는 콜백입니다.
- `closure` — 호출이 끝날 때까지 유효한 콜백 인자입니다.

**Library**

`libex2` · Cairo

**Description**

파일을 저장할 때는 경로를 지정해주세요. 메모리나 소켓에 PNG를 전송하려면 스트림 함수를 사용해주세요. 콜백은 요청한 바이트 수를 모두 처리하면 `CR_STATUS_SUCCESS`를, 실패하면 `CR_STATUS_WRITE_ERROR` 또는 `CR_STATUS_READ_ERROR`를 반환해야 합니다. 콜백 밖으로 C++ 예외가 전파되지 않도록 해주세요.

**Returns**

저장 함수는 `CR_STATUS_SUCCESS` 또는 오류 코드를 반환합니다. 읽기 함수는 호출자가 소유하는 표면을 반환합니다. `cr_surface_status()`로 읽기 성공 여부를 확인하고 오류 표면도 `cr_surface_destroy()`로 해제해주세요.

**Classification**

동기 PNG 입출력.

**See also**

[`cr_surface_flush`](#cr_surface_flush) · [ExIconv](ExIconv.md) · [Examples](#examples)

## cr_scaled_font_text_to_glyphs

**Synopsis**

```cpp
#include <ex2.h>

cr_status_t cr_scaled_font_text_to_glyphs(cr_scaled_font_t* scaled_font, float64 x, float64 y,
        const char* utf8, int32 utf8_len, cr_glyph_t** glyphs, int32* num_glyphs);
cr_status_t cr_scaled_font_text_to_glyphs(cr_scaled_font_t* scaled_font, float64 x, float64 y,
        const char* utf8, int32 utf8_len, cr_glyph_t** glyphs, int32* num_glyphs,
        cr_text_cluster_t** clusters, int32* num_clusters, cr_text_cluster_flags_t* cluster_flags);
```

**Arguments**

- `scaled_font`, `x`, `y` — 크기와 변환이 적용된 글꼴과 텍스트 시작 좌표입니다.
- `utf8`, `utf8_len` — UTF-8 문자열과 바이트 수입니다. 널 문자로 끝나는 문자열에는 `-1`을 사용할 수 있습니다.
- `glyphs`, `num_glyphs` — 글리프 배열과 개수를 받습니다.
- `clusters`, `num_clusters`, `cluster_flags` — 입력 바이트와 글리프의 대응 정보, 항목 수와 글리프 진행 방향을 받습니다.

**Library**

`libex2` · Cairo

**Description**

일곱 인자 버전은 글리프만 반환합니다. `cr_show_text_glyphs()`에 원문과 대응 정보를 함께 제공하려면 열 인자 버전을 사용해주세요. Cairo에서 배열을 할당하도록 하려면 배열 포인터를 `nullptr`로, 개수를 0으로 초기화한 뒤 각각의 주소를 넘겨주세요. 할당받은 배열은 `cr_glyph_free()`와 `cr_text_cluster_free()`로 해제해주세요.

**Returns**

성공하면 `CR_STATUS_SUCCESS`를 반환합니다. 유효하지 않은 UTF-8을 전달하면 `CR_STATUS_INVALID_STRING`을 반환합니다.

**Classification**

글리프 변환. 한글 편집의 커서 경계는 [EtTextLayout](EtTextLayout.md)로 계산해주세요.

**See also**

[EtTextLayout](EtTextLayout.md#shape) · [ExIconv](ExIconv.md#exvalidutf8) · [Examples](#examples)

## Examples

![8 × 6 표시가 이동하면 이전 위치와 새 위치를 합쳐 변경 영역으로 사용합니다.](img/ExRender.svg)

[ExRender 예제](ExRender.md#examples)의 두 사각형을 변경 영역으로 지정합니다. 흰색으로 덮어 이전 표시를 지우고 새 위치에 청록색 사각형을 그립니다. 마지막으로 왼쪽 위 한 픽셀을 검은색으로 직접 바꿉니다.

```cpp
#include <ex2.h>
#include <cstring>

int main() {
    ExCanvas canvas;
    if (!canvas.init(800, 480)) return 1;
    cr_set_source_rgb(canvas.cr, 1., 1., 1.);
    cr_paint(canvas.cr);
    cr_set_source_rgb(canvas.cr, 1., 0., 0.);
    cr_rectangle(canvas.cr, 10., 20., 8., 6.);
    cr_fill(canvas.cr);

    ExRegion damage(ExBox(10, 20, 18, 26));
    damage.combine(ExBox(300, 400, 308, 406));
    {
        ExCairo draw(&canvas, &damage);
        cr_set_source_rgb(draw.cr(), 1., 1., 1.);
        cr_paint(draw.cr());
        draw.fill_rect_rgba(300., 400., 8., 6., ExCairo::Color(0., 0.5, 0.5));
    }
    if (cr_status(canvas.cr) != CR_STATUS_SUCCESS) return 2;

    cr_surface_t* const image = cr_get_target(canvas.cr);
    cr_surface_flush(image);
    if (cr_surface_status(image) != CR_STATUS_SUCCESS ||
        cr_image_surface_get_format(image) != CR_FORMAT_ARGB32) return 3;
    uint8* const data = cr_image_surface_get_data(image);
    const int32 stride = cr_image_surface_get_stride(image);
    if (!data) return 4;
    const uint32 black = 0xff000000U;
    std::memcpy(data + 400 * stride + 300 * sizeof(black), &black, sizeof(black));
    cr_surface_mark_dirty_rectangle(image, 300, 400, 1, 1);
    return cr_surface_write_to_png(image, "marker.png") == CR_STATUS_SUCCESS ? 0 : 5;
}
```

[독립 예제 실행](README.md#독립-예제-실행)에서 `example=ExCairo`로 설정해주세요. 성공하면 0을 반환하고 실행 디렉터리에 `marker.png`를 만듭니다. `(10, 20)`은 흰색, `(300, 400)`은 검은색, `(301, 400)`은 청록색입니다.

다음 콜백은 어두운 패널에 주황색 호와 백분율을 그립니다. 글자 너비에 좌우 여백 12픽셀씩을 더해 최소 폭을 구합니다. `Face::initFtLib()` 다음에 `ExCairo::Face face{};`와 `face.load(dir, "NanumGothic.ttf")`로 글꼴을 준비해주세요. 성공하면 `ExDrawFunc(drawGauge, face.crf)`를 사용합니다.

글꼴을 쓰는 `ExWindow`를 정리한 뒤에는 `face.destroy()`를 호출해주세요. 불러오기에 실패한 경우에도 `Face::finiFtLib()`으로 초기화 호출과 짝을 맞춥니다.

```cpp
#include <ex2.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

int32 fitWidth(cr_t* cr, cr_font_face_t* font, const char* text) {
    cr_text_extents_t te{};
    cr_save(cr);
    ExCairo::text_extent(cr, font, 18., text, &te);
    cr_restore(cr);
    return static_cast<int32>(std::ceil(te.width)) + 24;
}

void drawGauge(cr_font_face_t* font, ExCanvas* canvas,
               const ExWgtRes* widget, const ExRegion* damage) {
    if (!font || damage->empty()) return;
    ExCairo cr(canvas, damage);
    const ExCairo::Rect rect(widget->calcRect());
    ExCairo::Color bg;
    bg.setv(0x2D3440U);
    cr.fill_rect_rgba(rect, bg);

    const int value = std::clamp(widget->value, 0, 100);
    char text[8];
    std::snprintf(text, sizeof(text), "%d%%", value);
    if (rect.w < fitWidth(cr, font, text) || rect.h < 28.) return;
    const double radius = std::min(rect.w, rect.h) / 2. - 4.;
    constexpr double pi = 3.141592653589793;
    cr_arc(cr, rect.x + rect.w / 2., rect.y + rect.h / 2., radius,
           -pi / 2., -pi / 2. + 2. * pi * value / 100.);
    cr_set_line_width(cr, 4.);
    cr_set_source_rgb(cr, .9, .5, .1);
    cr_stroke(cr);
    cr.set_font(font, 18.);
    cr.show_text(text, ExCairo::Color(1., 1., 1.), rect,
                 ExCairo::Center | ExCairo::VCenter);
}
```

[cairo.cpp](../../../../libextk/tests/cairo.cpp) · [페이지 처음](#excairo-api) · [API 색인](README.md)
