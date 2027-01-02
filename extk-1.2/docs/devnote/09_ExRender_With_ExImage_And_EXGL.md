# ExImage와 EXGL의 비트맵 설계와 렌더링 성능 비교

[English](en/09_ExRender_With_ExImage_And_EXGL.md)

[개발 노트 목록](README.md) · [앞 글 · 품질 검증과 배포 준비](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [다음 글 · ExCallback의 침입형 리스트와 고정 풀 설계](10_ExListenerList_Intrusive_List_Review.md) · [ExImage API](../refdoc/ko/api/ExImage.md) · [측정 코드](../../appdemo/tests/render_bench.cpp) · [측정 결과](image/summary.csv) · [22편 · 통합 설계](22_Integrated_Design.md)

2026-12-26 12:02 재측정 · `a4417c7`에 `extk-1.2/libex2/`와 `extk-1.2/appdemo/`의 작업 트리 변경을 더한 11:58 소스 · WSL Linux x86-64 · GCC 13.3 · 800×480 메모리 캔버스

반투명 아이콘을 배경에 한 번 합성할 때와 메뉴, 제목, 버튼을 모두 다시 그릴 때는 비용이 큰 부분이 다릅니다. 같은 이미지를 같은 위치에 놓고 픽셀 배열에 직접 합성하는 시간, 표면에 그리는 시간과 위젯 콜백까지 실행하는 시간을 나누어 비교했습니다.

**설계 결론**

- 크기를 바꾸지 않고 픽셀을 합성할 때는 `exglBitmapBlit()`의 `ExglBlitMode::Over` 모드를 사용합니다. 이번 시험에서 800×480 한 장을 처리하는 중앙값은 두 빌드 모두 약 135 µs였고 두 렌더러의 표면 합성과 출력이 일치했습니다.
- 위젯의 손상 영역, 원점과 전체 불투명도를 적용할 때는 `ExglCtx` 또는 `AppGl`을 사용합니다. EXGL로 전체 장면을 그리는 시간은 Cairo의 약 39%였지만 글자와 도형이 포함된 영역에서는 픽셀 차이가 있었습니다.
- 이미지를 초기화할 때 필요한 메모리를 확보합니다. 색상은 같은 버퍼에서 변환하고 확대하거나 90도 단위로 회전할 때는 별도 버퍼를 씁니다. 파일 입출력과 PNG 인코딩은 반복 그리기 구간에서 분리합니다.

---
## 1. 어느 계층이 픽셀을 소유하는가

![파일에서 ExImage로 읽은 뒤 직접 픽셀 연산과 두 렌더러로 갈라지는 흐름](img/09-01-image-path.svg)

[그림 1 원본 보기](img/09-01-image-path.svg)

### 1.1. 이미지, 캔버스와 렌더러의 역할

[ExImage](../../libex2/extk/eximage.h)는 픽셀 버퍼, 크기, 형식과 행 간격을 관리합니다. [ExCanvas](../../libex2/extk/excanvas.cpp)는 `fbo`라는 `ExImage` 멤버를 그리기 대상으로 사용합니다. 공용 위젯은 [ExglCtx](../../libex2/exgl/exglctx.cpp)로 캔버스의 원점과 손상 영역을 적용합니다. `appdemo`의 그리기 콜백은 Cairo 구성에서 [AppGl](../../appcommon/appgl.h)을 사용합니다.

| 준비 방법 | `bits` | 사용할 때 |
| --- | --- | --- |
| `load(path, true)` 또는 `loadFd(fd, format, true)` | 없음 | 크기를 조회하고 출력 버퍼를 계산합니다. |
| `init(w, h, Ex_IMAGE_DIRECT_8888)` | 할당, 초기값 미지정 | 직접 픽셀을 쓰거나 변환 결과를 받습니다. |
| `load(path)` 또는 `loadFd(fd, format)` | 디코딩한 픽셀 | 그리기 원본으로 사용합니다. |
| `ExCanvas::init(w, h)` | `fbo`가 소유 | 직접 연산과 표면 그리기를 함께 사용합니다. |
| `init(w, h, type, buffer)` | 호출자 소유 | 초기 픽셀을 유지한 채 쓰기 가능한 버퍼를 연결합니다. |
| `ExCanvas::init(w, h, buffer)` | 호출자 소유 | 처음 지정한 크기 안에서 크기를 바꿀 때 버퍼와 행 간격을 유지합니다. |

두 앱 구성 모두 [EXGL](../../libex2/exgl/exgl.h)은 `ExImage`를 표면으로 사용합니다. ARGB32 이미지의 주소를 전달하면 [exglraster.cpp](../../libex2/exgl/exglraster.cpp)가 픽셀 버퍼에 직접 그립니다. Cairo를 선택한 앱의 [AppGl::surface()](../../appcommon/appgl.cpp)는 같은 픽셀 버퍼를 빌려 별도 Cairo 이미지 표면을 만듭니다. 두 경로 모두 픽셀을 복사하지 않습니다. `ExImage`는 버퍼 소유권과 객체 주소를 유지하기 위해 복사와 이동을 금지합니다.

`clear()`는 이미지가 직접 소유한 픽셀 메모리만 해제합니다. [`ExImage::Buffer`](../refdoc/ko/api/ExImage.md#init)에는 4바이트 경계에 맞춘 주소, 바이트 단위 용량과 패딩을 포함한 행 간격을 지정합니다. 행 간격을 0으로 두면 최소값을 씁니다. 이미지를 비우거나 캔버스가 버퍼를 놓을 때까지 저장소를 유지해주세요. 버퍼를 유지하며 모든 픽셀을 투명하게 만들 때는 `fill(0)`을 씁니다.

[EXGL 글꼴](../../libex2/exgl/exglfont.h)은 그리기 스레드를 시작하기 전에 준비합니다. `exglLoadFonts(data, bytes)`는 비트맵 팩을 검사한 뒤 빌려 씁니다. `exglFreeFonts()`를 호출할 때까지 팩을 그대로 유지해주세요. 메인 루프에 들어가기 전에 `exglHasGlyphs()`로 표시할 문자열의 글리프를 확인합니다. [글꼴 시험](../../appdemo/tests/render_font.cpp)은 팩과 고정 버퍼의 UTF-8 변환을 검사합니다. Cairo나 앱 내부의 할당은 이 시험 범위에 포함하지 않습니다.

### 1.2. 직접 픽셀 연산과 표면 연산

[eximage.cpp](../../libex2/extk/eximage.cpp)의 `ExImage::markReadOnly()`는 원본의 알파를 분류합니다. 픽셀을 쓰는 함수는 대상의 알파 분류를 지웁니다. [exglbitmap.h](../../libex2/exgl/exglbitmap.h)의 `ExglSource`와 `ExglBitmap`은 주소와 크기, 행 간격을 잠시 빌립니다. 읽기 전용 뷰에서는 픽셀을 바꿀 수 없습니다.

- 직접 합성은 [exglbitmap.cpp](../../libex2/exgl/exglbitmap.cpp)에서 원본과 대상의 경계를 함께 자르고 행마다 합성합니다. 위젯의 원점과 손상 영역은 호출자가 반영합니다.
- EXGL 표면 합성은 [exglraster.cpp](../../libex2/exgl/exglraster.cpp)에서 그리기 상태와 손상 영역, 원본 위치를 적용한 뒤 직접 합성과 같은 [exglblend.h](../../libex2/exgl/exglblend.h)의 행 연산을 사용합니다. 반 픽셀 이동은 이웃 픽셀도 읽으므로 양 끝을 따로 처리합니다.
- Cairo 표면 합성은 [appgl.cpp](../../appcommon/appgl.cpp)를 거쳐 Cairo에 맡깁니다. `ExImage`의 직접 연산은 Cairo 빌드에서도 공통 비트맵 코드를 사용합니다. 따라서 직접 연산의 두 측정값은 같은 구현을 서로 다른 실행 파일에서 잰 결과입니다.

직접 픽셀을 읽거나 쓸 때는 먼저 `gl.restoreDraw()`로 Cairo 그리기를 끝냅니다. EXGL은 픽셀을 동기식으로 기록합니다. `image.bits`로 직접 쓴 뒤에는 [`ExglSurface::markDirty(&image)`](../refdoc/ko/api/ExglSurface.md#markdirty)로 알파 분류 기록을 지웁니다. 별도 Cairo 표면을 유지한다면 [Cairo의 표면 동기화 규칙](https://www.cairographics.org/manual/cairo-cairo-surface-t.html)에 따라 직접 접근 전에 `cairo_surface_flush()`를, 쓴 뒤에 `cairo_surface_mark_dirty()`를 호출합니다. 이때 인자로는 `AppGl::surface()`의 반환값에서 `get()`으로 얻은 `cairo_surface_t*`를 사용합니다.

---
## 2. ExImage API와 EXGL의 구조

### 2.1. 클래스 관계

![ExCanvas가 관리하는 ExImage와 콜백이 빌리는 ExglCtx](img/09-02-image-classes.svg)

[그림 2 원본 보기](img/09-02-image-classes.svg)

`ExCanvas`는 픽셀 버퍼를 관리하는 `ExImage`를 `fbo`라는 이름으로 포함합니다. 캔버스 안에 `ExglCtx`와 앱의 Cairo 어댑터를 위한 공간을 둡니다. 그린 결과는 `canvas->fbo.bits`에서 읽을 수 있습니다.

[EXGL API](../../libex2/exgl/exgl.h)에서 컨텍스트 상태는 `ExglCtx::setSourceSurface()` 같은 멤버 함수로 설정합니다. 이미지 연산은 `exglBitmapBlit()` 같은 전역 함수로 제공합니다. 내부 공통 함수에도 `exglBitmapBlitClipped()`과 `exglBlendComposite()`처럼 모듈 접두어를 붙입니다. 파일에서만 사용하는 보조 함수는 익명 네임스페이스에 둡니다. 선택 구성의 [앱 공용 그리기 클래스](../../appcommon/appgl.h)는 Cairo 타입을 직접 사용합니다.

| 이름 | 앱의 Cairo | libex2의 EXGL |
| --- | --- | --- |
| `cairo_t` / `ExglCtx` | Cairo의 그리기 문맥 | [ExglCtx](../../libex2/exgl/exglctx.h) |
| 이미지 표면 | `cairo_surface_t` | `ExImage` |
| 패턴 | `cairo_pattern_t` | [`ExglPattern`](../../libex2/exgl/exglpattern.h) |
| `cairo_font_face_t` / `ExglCtx::FontFace` | Cairo의 글꼴 | `ExglFontFace` |
| 그리기 컨텍스트 수명 | `prepare<AppGl>()`이 연결한 컨텍스트를 다음 콜백에서도 사용합니다. 버퍼를 교체하면 다시 준비합니다. | `ExCanvas`에 내장된 `ExglCtx`를 콜백끼리 공유합니다. |

`ExDrawFunc`는 인자를 콜백에 전달합니다. 콜백은 `canvas->gc()`로 EXGL을 빌리거나 `prepare<AppGl>()`이 성공한 뒤 `canvas->gc<AppGl>()`로 앱 컨텍스트를 빌립니다. 중첩 호출에서도 같은 컨텍스트를 공유하고 `saveDraw()`와 `restoreDraw()`로 상태와 경로를 보존합니다.

`appdemo`의 기본 설정(`CONF_CAIRO=n`)에서 `ExglCtx`를 직접 사용합니다. `CONF_CAIRO=y`에서는 앱이 [appgl.cpp](../../appcommon/appgl.cpp)를 컴파일하고 Cairo를 링크합니다. 앱 전용 백엔드를 [ExCanvas::dc](../refdoc/ko/api/ExCanvas.md#dc)에 연결하면 소유권은 앱에 남습니다. 그릴 때마다 현재 `fbo.bits`와 `fbo.bpl`을 다시 읽어야 합니다.

[캔버스 구현](../../libex2/extk/excanvas.cpp)에서 `resize()`는 예약한 폭과 높이 안에서 논리 크기를 바꿉니다. 행 끝의 여유 바이트는 예약 폭에 포함하지 않습니다. 새 크기에 맞춰 알파 분류를 지우고 캔버스 원점부터 새 영역 전체를 `update`에 기록합니다. `ensureSize()`가 소유 버퍼를 교체해도 `dc` 연결은 유지합니다. [그리기 시험](../../libex2/exux/tests/exgl/drawing.h)은 외부 버퍼의 행 간격, 그리기 영역 밖의 픽셀과 버퍼 교체 후의 `dc` 연결을 검사합니다.

### 2.2. ExImage API

아래 표에서 용도에 맞는 함수를 고른 뒤 원형과 반환값은 [ExImage API](../refdoc/ko/api/ExImage.md)에서 확인하면 됩니다.

| 용도 | 함수 | 처리 방식 |
| --- | --- | --- |
| 준비와 해제 | `create()`, `init()`, `clear()` | `create()`는 객체와 픽셀 메모리를 할당합니다. `init()`은 픽셀을 할당하거나 지정한 버퍼를 빌립니다. 이미 픽셀 버퍼가 있는 객체를 초기화하면 실패합니다. |
| 파일 입출력 | `load()`, `loadFd()`, `savePng()`, `savePngFd()` | BMP, GIF(첫 프레임), JPEG, PNG, TIFF(첫 페이지)를 읽고 PNG로 저장합니다. 메모리를 할당하므로 반복 그리기에서 제외합니다. |
| 픽셀 접근 | `getPixel()`, `setPixel()` | 좌표를 검사하고 저장된 값을 그대로 주고받습니다. |
| 채우기 | `ExImage::fill()`, `exglBitmapFill()` | 이미지 전체 또는 상자를 채웁니다. `exglBitmapFill()`은 기본적으로 네 채널을 모두 교체합니다. `Rgb`는 알파를, `Alpha`는 RGB를 보존합니다. `AlphaOr`는 RGB를 교체하고 두 알파 값을 비트 OR로 합칩니다. |
| 안팎을 나눠 채우기 | `exglBitmapFill(dst, box, inside, outside)` | 이미지 전체를 한 번 순회하며 상자 안팎에 각각 지정한 값을 씁니다. 손상 영역만 갱신할 때는 이 형식을 사용하지 않습니다. |
| 테두리 | `exglBitmapDrawBox()` | 잘린 상자 안쪽에 1픽셀 두께로 테두리를 그립니다. 1×1이면 점 하나를, 1×N이면 세로선을, N×1이면 가로선을 그립니다. |
| 복사와 합성 | `exglBitmapBlit()` | 크기를 바꾸지 않고 두 이미지의 경계에 맞춰 자릅니다. 기본 모드 `Copy`는 네 채널을 모두 복사하고 `Alpha`는 알파만 복사합니다. `Over`는 원본을 대상 위에 합성합니다. |
| 캔버스 합성 | [`ExglCtx::drawImage()`](../refdoc/ko/api/ExImage.md#exglctxdrawimage) | 원점, 클립과 손상 영역을 적용해 원본 전체를 지정한 크기로 그립니다. |
| 제자리 변환 | `makeTrans()`, `applyOpacity()`, `grayscale()`, `invert()`, `flip()` | 같은 버퍼를 고칩니다. |
| 별도 대상에 변환 | `scaleFrom()`, `rotateFrom()` | 호출자가 `init()`으로 준비한 대상에 씁니다. |
| 알파 분류 | `ExImage::markReadOnly()` | 바꾸지 않을 원본에 한 번 호출합니다. EXGL과 Cairo 구성 모두 `exglBitmapBlit()`의 `Over` 모드에서 이 분류를 사용합니다. |

- **좌표** — `exglBitmapBlit()`은 원본의 `from`을 대상 사각형 `area`의 왼쪽 위에 맞춥니다. 원본 시작점의 기본값은 `{0, 0}`입니다.
- **반환값** — `ExImage::fill()`과 `exglBitmapFill()`은 픽셀을 쓰면 `true`를 반환합니다. 테두리 그리기와 복사·합성 함수는 반환값이 없습니다. 32비트 형식이 아니면 아무것도 쓰지 않습니다. `exglBitmapBlit()`은 버퍼가 겹치거나 경계에서 자른 뒤 영역이 비어도 건너뜁니다.
- **빈 상자** — 상자가 비어 있으면 `exglBitmapFill()`에 값을 하나 넘길 때는 이미지 전체를 그 값으로 채우고 두 개 넘길 때는 전체를 `outside`로 채웁니다. `exglBitmapDrawBox()`는 이미지 전체의 테두리를 그립니다. 유효한 상자가 이미지 밖에 있으면 값을 두 개 받는 형식에서만 픽셀이 바뀝니다.
- **할당** — 준비와 파일 입출력을 제외한 함수는 힙을 할당하지 않습니다.

두 빌드에서 [`exglBitmapFill()`, `exglBitmapDrawBox()`, `exglBitmapBlit()`](../../libex2/exgl/exglbitmap.cpp)은 이미지 버퍼를 소유하지 않는 [ExglBitmap과 ExglSource 뷰](../../libex2/exgl/exglbitmap.h)로 픽셀에 접근합니다. 이 함수들은 이미지 좌표를 사용합니다. 호출자가 캔버스 원점을 적용하고 손상 영역에 맞춰 그릴 범위를 자릅니다.

`ExglCtx::drawImage()`는 정수 좌표에서 원본 크기대로 그릴 때 클립과 손상 영역을 반영한 뒤 각 영역을 `exglBitmapBlitClipped()`에 전달합니다. `exglBitmapBlit()`의 `Over` 모드와 변환 없이 정수 좌표에 전체 불투명도 100%로 이미지를 합성하는 `ExglCtx::paint()`도 이 함수를 사용합니다. 크기를 바꾸면 대상 픽셀의 중심에 가장 가까운 원본 픽셀을 선택합니다. `exglBitmapBlit()`, `ExglCtx::drawImage()`와 `ExglCtx::paint()`는 행 끝 여백을 포함해 원본과 대상 버퍼가 겹치면 이미지 합성을 건너뜁니다.

두 빌드 모두 아래 코드로 아이콘을 캔버스에 합성합니다.

```cpp
#include <extk2.h>

void drawIcon(ExCanvas& canvas, const ExImage& icon, int32 x, int32 y) {
    exglBitmapBlit(canvas.fbo, {x, y, icon.width, icon.height}, icon,
              {0, 0}, ExglBlitMode::Over);
}
```

### 2.3. EXGL의 구성과 그리기 순서

EXGL은 CPU로 도형을 그립니다. 기본 빌드는 `ExglCtx`를 사용하며 Cairo를 링크하지 않습니다.

| 파일 | 역할 | 포함되는 빌드 |
| --- | --- | --- |
| [exgltypes.h](../../libex2/exgl/exgltypes.h) | 색상, 좌표, 도형, 텍스트 정렬과 그리기 상태의 타입을 정의합니다. | EXGL |
| [exglpattern.cpp](../../libex2/exgl/exglpattern.cpp) | 선형 그라데이션의 색상 지점을 위치 순으로 삽입합니다. | EXGL |
| [exglsurface.cpp](../../libex2/exgl/exglsurface.cpp) | 표면을 생성하고 검사하며 참조를 관리하고 알파 분류 기록을 무효화합니다. | EXGL |
| [exglctx.cpp](../../libex2/exgl/exglctx.cpp) | `ExglCtx`의 C++ 인터페이스를 구현하고 그리기 소스와 상태, 좌표 변환, 사각형 클립을 관리합니다. | EXGL |
| [exglpath.cpp](../../libex2/exgl/exglpath.cpp) | 직선, 곡선과 원호를 장치 좌표의 경로 정점으로 변환합니다. | EXGL |
| [exglraster.cpp](../../libex2/exgl/exglraster.cpp) | 손상 영역 안에서 도형을 채우고 선을 그리며 이미지와 글리프를 합성합니다. | EXGL |
| [exglfont.cpp](../../libex2/exgl/exglfont.cpp) | 미리 만든 글리프 팩을 검증하고 글자를 그립니다. | EXGL |
| [exregion.cpp](../../libex2/extk/exregion.cpp) | 두 앱 구성에서 공통으로 쓰는 영역 연산과 고정 크기 풀을 관리합니다. | EXGL, Cairo |
| [exglpresent.cpp](../../libex2/exgl/exglpresent.cpp) | 완성한 픽셀을 90도 단위로 회전해 출력 버퍼에 합성합니다. | EXGL |
| [exglbitmap.cpp](../../libex2/exgl/exglbitmap.cpp) | `exglBitmapFill()`, `exglBitmapDrawBox()`, `exglBitmapBlit()`과 이미지 변환을 처리합니다. | 공통 |
| [exglblend.h](../../libex2/exgl/exglblend.h), [exglpixel.h](../../libex2/exgl/exglpixel.h) | 행 단위 합성과 픽셀 곱셈입니다. 대상에 따라 NEON, SSE2, 일반 C++ 순으로 고릅니다. | 공통 |

![초기화에서 자원을 준비하고 손상 상자마다 합성한 뒤 출력 버퍼로 전달하는 EXGL의 그리기 순서](img/09-03-exgl-draw-flow.svg)

[그림 3 원본 보기](img/09-03-exgl-draw-flow.svg)

1. `saveDraw()`가 성공하면 `identityMatrix()`와 `clip(damage)`로 원점과 그릴 영역을 지정합니다. `restoreDraw()`까지 영역을 유지합니다.
2. `ExglCtx::setSourceRgba()`나 `ExglCtx::setSourceSurface()`는 상태만 바꿉니다. 픽셀은 `ExglCtx::paint()`, `ExglCtx::fillPreserve()`, `ExglCtx::stroke()`나 `ExglCtx::showText()`를 호출할 때 바뀝니다. [`exDrawText()`](../refdoc/ko/api/AppGl.md#exdrawtext)는 전달받은 RGB 색상을 소스로 설정하고 지정한 위치에 한 줄을 그립니다.
3. `clipped()`는 그릴 범위를 캔버스 경계와 각 손상 상자로 제한합니다. `ExRegion`의 상자는 서로 겹치지 않으므로 반투명 색도 픽셀마다 한 번만 합성합니다.
4. [LcdOut::onFlush()](../../appdemo/src/lcdout.cpp)는 `window->render(painted)`로 새로 드러난 부분까지 포함한 최종 갱신 영역을 받습니다. EXGL 구성에서는 `ExglPresenter::present()`가 `painted.extent`를 출력 좌표로 변환해 fb0 또는 XImage에 옮깁니다. 영역 풀이 부족할 때는 직전의 완성된 화면을 유지합니다.

Cairo 구성의 `appdemo`는 같은 픽셀을 `AppGl::surface()`로 빌리고 출력 단계에서 회전과 클리핑을 적용합니다. fb0에서 90도나 270도로 회전할 때는 폭과 높이를 바꿔 중심을 맞춥니다. X11에서는 `XPutImage()`가 픽셀을 읽기 전에 Cairo 표면을 동기화합니다.

Cairo 전체를 대체하지는 않으므로 새 화면을 그리기 전에 다음 범위를 확인합니다.

| 기능 | EXGL의 지원 범위 |
| --- | --- |
| 다각형 채우기 | 경로당 정점 64개까지 사용합니다. 여러 윤곽선에 감기 수 또는 홀짝 규칙을 적용하고 픽셀 중심을 기준으로 채웁니다. |
| 선 | 끝 모양은 평면, 원형, 사각형 중에서 선택합니다. 연결 모양은 마이터, 원형, 베벨을 사용합니다. 곡선은 선분으로 근사합니다. |
| 그라데이션 | 색상 지점을 최대 8개 지정하는 선형 그라데이션입니다. |
| 이미지 | 평행 이동, 아핀 변환과 불투명도를 지원합니다. 평행 이동에 최적화한 경로는 가로 방향을 보간하고 세로 좌표를 반올림합니다. |
| 합성 연산자 | `ExglOperator::Clear`, `ExglOperator::Source`, `ExglOperator::Over`를 지원합니다. |
| 글자 | 글리프 팩에 있는 문자와 크기만 사용합니다. 없는 문자는 물음표로, 크기는 가장 가까운 것으로 바꿉니다. |

`ExglCtx::save()`와 `ExglCtx::restore()`로 최대 8단계의 상태를 저장하고 복원합니다. `ExglCtx::clip()`은 장치 좌표에서 축에 평행한 사각형을 받습니다. 상태 저장과 클립의 오류는 `gc->status()`로 확인합니다.

---
## 3. 행 간격, 영역과 변환

### 3.1. 행 간격을 따로 보관하는 이유

![3×2 원본에서 예약 열을 건너뛰고 2×3 대상으로 시계 방향 90도 회전하는 예](img/09-04-image-stride.svg)

[그림 4 원본 보기](img/09-04-image-stride.svg)

왼쪽 그림에서 두 번째 행의 첫 픽셀(4번)은 시작 주소에서 20바이트 떨어져 있습니다. 너비 3픽셀에 픽셀당 4바이트를 곱해 12바이트만 이동하면 예약 열을 읽게 됩니다. 32비트 픽셀 `(x, y)`의 주소는 `bits + y × bpl + x × 4`입니다. `bpl`의 단위는 바이트입니다.

[ExCanvas::resize()](../../libex2/extk/excanvas.cpp)는 예약한 너비와 높이 안에서 보이는 크기를 바꿉니다. `ensureSize()`는 예약 범위를 넘을 때 캔버스가 직접 소유한 버퍼만 새로 할당할 수 있습니다. 예를 들어 1,024×640으로 준비한 뒤 800×480으로 줄이면 행 간격은 4,096바이트로 남습니다. `getBitsSize()`는 현재 `bpl × height`이므로 1,966,080바이트입니다. 보이는 픽셀의 크기는 1,536,000바이트이고 최초 예약한 크기는 2,621,440바이트입니다. 세 값을 구분해야 다음 행의 시작 위치와 메모리 예산을 정확히 계산할 수 있습니다.

### 3.2. 확대, 잘라내기와 회전

`scaleFrom(src, &area)`는 오른쪽과 아래 끝을 제외한 원본 영역을 대상 전체로 옮깁니다. 영역이 원본 범위를 벗어나면 실패합니다. 영역과 대상 크기가 같으면 행 단위 복사로 잘라낼 수 있습니다. 대상이 더 크거나 작으면 픽셀 중심을 기준으로 가장 가까운 원본 픽셀을 선택합니다.

원본 영역의 가로 길이를 S, 대상 너비를 D라고 하면 대상 열 x에 대응하는 원본 열은 다음과 같습니다.

```text
sx = left + floor((2 × x + 1) × S / (2 × D))
```

가로 3칸을 5칸으로 늘리면 왼쪽부터 0, 0, 1, 2, 2번 열이 선택됩니다. 구현은 몫과 나머지를 따로 누적해 안쪽 반복문에서 매번 나누지 않습니다. 축소할 때 여러 픽셀의 평균을 내지 않으므로 가는 선이나 작은 글자가 사라질 수 있습니다. 글리프는 필요한 크기로 미리 준비하는 편이 좋습니다.

`rotateFrom(src, 90)`은 원본의 열을 대상의 행으로 옮깁니다. 가로와 세로가 다른 이미지는 두 길이를 맞바꿔 대상을 준비합니다. 음수 각도와 360도를 넘는 90도 배수도 처리합니다. 이미지를 제자리에서 180도 돌리려면 `flip(true, true)`를 사용합니다. 확대와 회전에서 원본과 대상을 분리하면 아직 읽지 않은 픽셀을 덮어쓰지 않고 임시 이미지 할당도 피할 수 있습니다.

---
## 4. 색상과 알파의 처리 순서

### 4.1. 사전 곱한 ARGB32

`ExImage`의 ARGB32 픽셀은 [Cairo ARGB32](https://www.cairographics.org/manual/cairo-Image-Surfaces.html)와 같은 형식입니다. 상위 바이트부터 알파, 빨강, 초록, 파랑 순으로 저장합니다. 일반 색상 `0x80FF0000`을 [`ExImage::premultiplyArgb()`](../refdoc/ko/api/ExImage.md#premultiplyargb)에 전달하면 반투명 빨강 `0x80800000`을 얻습니다. `setPixel()`은 이 값을 그대로 쓰고 `getPixel()`은 저장된 값을 읽습니다.

[exglpixel.h](../../libex2/exgl/exglpixel.h)의 합성 연산은 원본 픽셀 S에 전체 불투명도 k를 적용한 뒤 대상 픽셀 D와 합칩니다. k는 0부터 255까지이며, 다음 식을 알파를 포함한 네 채널에 각각 적용합니다.

```text
P = round(S × k / 255)
결과 = min(255, P + round(D × (255 − P의 알파) / 255))
```

불투명한 파랑 `0xFF0000FF` 위에 반투명한 빨강 `0x80800000`을 그리면 `0xFF80007F`가 됩니다. 원본에 `applyOpacity(128)`을 한 번 적용하면 빨강과 알파가 각각 64로 줄고 같은 파랑 위에서는 `0xFF4000BF`가 됩니다. 프레임마다 원본을 유지하면서 불투명도만 바꾸려면 EXGL의 `paintWithAlpha()`나 Cairo의 `cairo_paint_with_alpha()`를 사용합니다.

`Ramp::init()`은 색상 지점 사이의 값을 보간한 뒤 알파를 곱해 표에 저장합니다. 원본의 각 RGB 성분은 알파 A 이하이고 대상이 더하는 값은 최대 255−A입니다. 따라서 [`Ramp::span()`과 `shade()`](../../libex2/exgl/exglraster.cpp)는 그라데이션을 합성할 때 `exglOverPremultiplied()`로 채널 간 올림 없이 더할 수 있습니다.

단색 글리프는 `mask()`에서 RGB가 모두 알파 이하인지 마스크마다 한 번 확인합니다. 조건을 벗어난 색과 이미지 소스에는 `exglOver()`나 행 단위 합성의 포화 덧셈을 사용합니다. 채널별 합을 255로 제한해 인접 채널로 올림이 넘어가는 것을 막습니다.

### 4.2. 기본 연산을 고른 기준

[Qt QImage](https://doc.qt.io/qt-6/qimage.html)의 픽셀 접근, 영역 복사, 크기와 방향 변환, 저장 기능과 [SDL Surface](https://wiki.libsdl.org/SDL3/CategorySurface)의 색상 키, 뒤집기, 크기 변환을 비교했습니다. 공통 기능 가운데 직접 버퍼를 쓰는 앱에서 자주 필요한 연산을 골랐습니다. Qt와 SDL은 빌드에 추가하지 않습니다.

| 작업 | 선택한 API와 처리 규칙 |
| --- | --- |
| 한 픽셀 확인·교체 | `getPixel()`, `setPixel()`은 범위를 검사합니다. 읽기 실패 시 출력 변수를 보존합니다. |
| 알파까지 전체 교체 | `fill()`과 `exglBitmapFill()`의 기본 모드는 네 채널을 모두 교체합니다. `ExglFillMode::AlphaOr`는 RGB를 바꾸고 기존 알파와 입력 알파를 비트 OR로 결합합니다. |
| 색상 키 | `makeTrans()`는 RGB 키를 각 픽셀의 알파로 사전 곱해 비교합니다. 검정도 키로 지정할 수 있습니다. 알파가 작으면 서로 다른 색이 같은 값으로 반올림될 수 있습니다. |
| 불투명도 | `applyOpacity(128)`은 네 채널에 각각 128/255를 곱합니다. `ExglFillMode::Alpha`는 알파만 바꾸므로 RGB가 알파보다 커질 수 있습니다. |
| 회색조와 반전 | `grayscale()`은 기존 `ExGrayValue()`의 가중치 77, 151, 28을 사용합니다. `invert()`는 알파 A를 유지하고 각 성분 C를 `max(A − C, 0)`으로 바꿉니다. |
| 좌우·상하 뒤집기 | `flip()`은 보이는 픽셀과 행만 교환하고 여분의 열을 보존합니다. |
| 잘라내기·크기 변경·회전 | `scaleFrom()`, `rotateFrom()`은 호출자가 준비한 대상에 씁니다. 임의 각도와 보간 필터는 지원 범위에서 제외했습니다. |

`ExImage::markReadOnly()`는 초기화한 원본을 한 번 훑어 완전 투명, 불투명 또는 이진 알파로 분류합니다. 전체 불투명도가 255이면 투명 원본은 건너뛰고 불투명 원본은 복사하며 이진 알파에서는 보이는 픽셀만 복사합니다. 중간 알파가 섞여 있으면 일반 합성을 사용합니다. 원시 포인터로 계속 쓰는 버퍼에는 이 분류를 적용하지 않습니다.

---
## 5. 파일의 소유권과 초기화 비용

### 5.1. 경로와 열린 파일

[load()와 loadFd()](../../libex2/extk/eximage.cpp)는 형식별로 같은 디코더를 사용합니다. [기본 빌드](../../libex2/exgl.mk)에서 `CONF_IMM_BMP`, `CONF_IMM_GIF`, `CONF_IMM_PNG`, `CONF_IMM_JPEG`, `CONF_IMM_TIFF`는 모두 `y`입니다. EXGL을 쓰는 `appdemo`가 기본으로 [이미지 팩](../../appdemo/EXGL.md)을 사용하는 설정과 디코더 선택은 별개입니다. 경로를 넘기면 확장자로 형식을 고르고 한 번 열어 읽은 뒤 닫습니다. `loadFd()`에는 [ExIoFd](../../libex2/excu/excompat.h)와 형식을 넘깁니다. 파일의 현재 위치를 저장하고 처음부터 읽은 뒤 성공과 실패 모두 위치 복원을 시도합니다. 다른 스레드에서 같은 파일 위치를 바꾸면 안 됩니다. 파이프처럼 위치를 바꿀 수 없는 입력은 거부합니다.

| 입력 | 선택한 경로 | 확인할 내용 |
| --- | --- | --- |
| [BMP](../../libex2/extk/exim-io-bmp.cpp) | 행 방향에 맞춰 읽고 같은 행 뒤쪽부터 확장합니다. | 8비트 팔레트, 16·24·32비트 비압축 입력과 행 패딩을 확인합니다. |
| [JPEG](../../libex2/extk/exim-io-jpg.cpp) | 4,096바이트 입력 버퍼에서 libjpeg로 전달합니다. | 가로와 세로에 1/2 배율을 요청합니다. 프로그레시브 형식과 잘린 입력은 거부합니다. |
| [GIF](../../libex2/extk/exim-io-gif.cpp) | GIF87a·GIF89a의 첫 이미지를 논리 화면에 배치합니다. | 지역 색상표, 투명 인덱스, 프레임 위치와 인터레이스 행 순서를 확인합니다. |
| [PNG](../../libex2/extk/exim-io-png.cpp) | 팔레트와 투명도를 확장한 뒤 최종 버퍼에서 알파를 한 번 곱합니다. | 배경색을 미리 합성하지 않습니다. 인터레이스 입력은 같은 출력 행을 재사용합니다. |
| [TIFF](../../libex2/extk/exim-io-tiff.cpp) | Classic TIFF의 첫 페이지를 스트립 단위로 읽습니다. | 바이트 순서, 방향 1~4, 무압축·PackBits·LZW, 8비트 LZW의 수평 차분과 알파 처리를 확인합니다. |

GIF를 열어 둔 경우 `loadFd(file, Ex_IMM_GIF, true)`로 논리 화면 크기, 첫 이미지 영역, 활성 색상표와 LZW 최소 코드 크기를 확인합니다. `loadFd(file, Ex_IMM_GIF)`는 첫 이미지의 픽셀과 데이터 블록 끝까지 확인합니다. 첫 이미지 앞에 있는 일반 텍스트 확장 블록과 그 블록에 딸린 그래픽 제어 정보는 건너뜁니다.

첫 프레임이 논리 화면보다 작고 투명 인덱스가 있으면 프레임 바깥도 투명하게 둡니다. 투명 인덱스가 없으면 유효한 전역 배경색을 쓰고, 전역 배경색이 없으면 투명하게 둡니다. 파일 시작부터 첫 이미지 데이터가 끝날 때까지의 입력과 출력 픽셀 버퍼에 각각 64 MiB 한도를 적용합니다. 후속 프레임은 검사하거나 재생하지 않습니다.

`loadFd(file, Ex_IMM_TIFF, true)`는 첫 이미지 파일 디렉터리(IFD)의 태그와 스트립 위치·길이를 확인합니다. 입력 파일과 스트립 길이의 합, 32비트 출력 버퍼는 각각 최대 64 MiB입니다. 한 행의 원본 데이터는 압축을 푼 상태에서 최대 1 MiB입니다. 첫 IFD의 항목은 1,024개, 스트립은 65,536개로 제한합니다.

`loadFd(file, Ex_IMM_TIFF)`는 압축을 풀 때 한 행의 버퍼를 재사용합니다. GIF와 TIFF는 [LZW 사전](../../libex2/extk/exim-lzw.h)을 공유하며 비트 순서와 코드 폭을 바꾸는 시점은 형식별로 처리합니다. TIFF는 스트립마다 사전을 초기화하고 `Predictor=2`이면 행마다 수평 차분을 복원합니다. [지원 형식](../refdoc/ko/api/ExImage.md#load)에서 색상과 채널 배치를 확인하면 됩니다.

메타데이터 조회에 성공해도 뒤쪽 픽셀 데이터가 잘려 있을 수 있습니다. 실제로 그리기 전에 전체 디코딩의 반환값을 다시 확인합니다. 형식이 잘못되거나 읽기에 실패하면 `ExImage`는 빈 상태로 돌아갑니다.

### 5.2. PNG 내보내기

`savePng(path)`는 파일을 만들거나 기존 내용을 지웁니다. `savePngFd(fd)`는 현재 위치부터 기록하고 파일을 열어 둡니다. 저장 후 위치를 되돌리거나 뒤에 남은 데이터를 자르지 않습니다. Windows의 경로 문자열은 UTF-8로 받고 파일을 열 때 UTF-16으로 바꿉니다.

PNG는 RGB와 알파를 독립적으로 기록합니다. 저장할 때는 한 행에 `width × 4`바이트를 확보하고 사전 곱한 색 C를 `round(255 × C / A)`로 복원해 RGBA 순서로 넘깁니다. A가 0이면 RGB도 0으로 기록합니다. 픽셀의 원래 색상 정보와 파일의 메타데이터까지 되살릴 수는 없습니다. 800픽셀 한 행에 필요한 3,200바이트 외에 libpng의 압축 작업 공간도 필요합니다. PNG 저장은 메인 루프의 반복 그리기와 분리합니다.

---
## 6. 같은 픽셀에서 측정한 처리 시간

### 6.1. 시험 조건

[측정 프로그램](../../appdemo/tests/render_bench.cpp)은 800×480 메모리 캔버스에서 실제 `appdemo` 그리기 콜백을 호출합니다. 레이아웃, 이벤트 전달, 장치 출력, 파일 읽기와 초기화는 측정하지 않습니다. 따라서 초당 그리기 횟수를 장치의 화면 재생률로 해석할 수 없습니다.

| 항목 | 조건 |
| --- | --- |
| 호스트 | AMD Ryzen 7 5700G, WSL Linux x86-64, 논리 CPU 8 고정, 단일 스레드 |
| 빌드 | GCC 13.3, C++17, `-O2`, fb0 Release, `libex2` 정적 링크, RTTI·예외 켬 |
| 렌더러 | Cairo 1.18.0과 pixman 0.42.2, EXGL 기본 `auto`의 SSE2 경로 |
| 반복 | 전체 장면 24회, 작업별 8회 예열 후 96프레임씩 측정합니다. 두 빌드의 실행 순서를 바꿔 27회 반복합니다. |
| 시간 | `CLOCK_MONOTONIC_RAW`로 잽니다. 회차별 중앙값과 정렬한 92번째 값의 중앙값을 각각 p50, p95로 표시합니다. |
| 대상 | `PROFILE=1`로 혼합 알파 캔버스를 추가합니다. 단독 합성과 변환에 앞서 배경을 복원하는 시간은 제외합니다. |
| 호스트 부하 | WSL 안은 유휴 상태였고 Windows의 다른 프로그램이 CPU를 약 11∼14% 사용했습니다. |

![직접 합성과 표면 합성, 픽셀별 알파에 전체 173/255를 적용한 합성, 회색조와 확대의 시간 비교](img/09-05-image-timing.svg)

[그림 5 원본 보기](img/09-05-image-timing.svg) · [전체 시간표](image/summary.csv) · [빌드와 입력 파일 식별값](image/conditions.txt)

### 6.2. 직접 합성과 표면 합성의 차이

`direct`와 `surface`는 입력과 대상 배경을 같게 하고 전체 불투명도를 255로 고정합니다. 원본의 픽셀별 알파는 0부터 255까지 분포합니다. [현재 측정 코드](../../appdemo/tests/render_bench.cpp)에서 `direct`는 `exglBitmapBlit()`을 `ExglBlitMode::Over` 모드로 호출합니다. `surface`는 `AppGl`로 원본 표면을 지정하고 `paint()`를 호출합니다. 이 호출은 앱 설정에 따라 `ExglCtx::paint()` 또는 `cairo_paint()`로 이어집니다.

| 연산 | Cairo 빌드 p50 / p95 (µs) | EXGL 빌드 p50 / p95 (µs) |
| --- | ---: | ---: |
| 배경 복사 `copy` | 33.4 / 47.7 | 32.3 / 39.5 |
| 직접 합성 `direct` | 134.5 / 165.9 | 134.7 / 169.0 |
| 표면 합성 `surface` | 153.7 / 198.6 | 160.4 / 212.7 |
| 불투명 원본에 75% 적용 `over75` | 259.3 / 334.0 | 74.5 / 116.2 |
| 불투명 원본에 173/255 적용 `over173` | 258.7 / 346.8 | 171.2 / 258.6 |
| 픽셀별 알파에 173/255 적용 `mixed173` | 247.1 / 303.9 | 189.2 / 249.6 |
| 회색조 `gray` | 357.3 / 417.2 | 358.5 / 431.4 |
| 400×240 → 800×480 확대 `zoom` | 227.8 / 311.3 | 229.6 / 349.7 |

EXGL 빌드에서 직접 합성은 표면 합성보다 중앙값이 25.7 µs 짧았습니다. 표면 경로에는 그리기 문맥 설정, 손상 영역과 원점 처리가 포함됩니다. 두 경로의 시간 차이만으로 각 단계의 비용을 분리할 수는 없습니다. 같은 `surface` 작업의 중앙값은 Cairo가 EXGL보다 6.7 µs 짧았고 p95도 Cairo가 더 짧았습니다. 27회 가운데 26회에서 중앙값의 순서가 같았습니다.

전체 알파가 173이면 원본 네 성분을 먼저 조절해야 합니다. 불투명 원본에서는 대상에 곱할 계수가 일정합니다. 픽셀별 알파가 다르면 각 픽셀의 조절된 알파에서 대상의 계수도 계산합니다. EXGL의 75%와 불투명 원본의 128/255 경로는 [전용 정수 연산](../../libex2/exgl/exglblend.h)을 사용하므로 두 값의 속도를 다른 불투명도에 그대로 적용하면 안 됩니다. 회색조와 확대는 두 빌드 모두 `ExImage`의 공통 함수입니다. 두 실행 파일 사이의 시간 차이가 렌더러 고유의 확대 알고리즘 차이를 뜻하지 않습니다.

### 6.3. 장면을 다시 그렸을 때

| 갱신 범위 | Cairo p50 / p95 (µs) | EXGL p50 / p95 (µs) | 중앙값 비율 (Cairo ÷ EXGL) |
| --- | ---: | ---: | ---: |
| 전체 장면 | 1,892.1 / 2,297.6 | 735.8 / 912.1 | 2.57 |
| 버튼 하나 | 62.8 / 90.6 | 23.9 / 26.2 | 2.63 |
| 제목 | 51.9 / 70.8 | 30.1 / 35.9 | 1.72 |
| 배경 복사와 이미지 합성 | 308.4 / 406.1 | 113.0 / 174.8 | 2.73 |

EXGL에서 전체 장면 대신 버튼 하나만 다시 그리면 중앙값이 735.8 µs에서 23.9 µs로 줄었습니다. 먼저 프레임마다 전체 장면을 그릴 필요가 있는지 확인해주세요. 배경만 복사하는 시간은 두 빌드에서 거의 같았으므로 복사 속도만으로는 전체 시간 차이를 설명하기 어렵습니다.

### 6.4. 픽셀 검증과 메모리

[출력 비교](image/alpha_pixels.csv)에서 두 빌드의 `direct`와 `surface` 네 결과는 바이트 단위로 같았습니다. `over173`, `mixed173`, `gray`, `zoom`도 각 작업에서 두 빌드의 결과가 일치했습니다. [전체 장면 비교](image/quality.csv)에서는 384,000픽셀 중 RGB가 다른 픽셀이 69,811개였습니다. RGB 세 성분 중 하나라도 차이가 8을 넘은 픽셀은 4,209개이며 알파가 다른 픽셀은 없었습니다. 배경만 있는 51,840픽셀은 일치했습니다. 글꼴과 도형의 품질을 판단할 때는 전체 평균 외에 제목과 버튼을 따로 확인해야 합니다.

[부분 갱신 검사](image/repair.csv)는 각 빌드에서 프레임 4의 버튼, 제목과 움직이는 위젯을 다시 그려 프레임 5 전체를 그린 결과와 비교합니다. 바이트 차이의 최댓값은 Cairo 1, EXGL 0이었습니다. 앞의 렌더러 간 비교와 달리 같은 렌더러가 이전 장면을 정확히 복원하는지 보는 검사입니다.

| 항목 | Cairo 빌드 | EXGL 빌드 |
| --- | ---: | ---: |
| [실행 파일](image/size.csv), `strip -s` 적용 (바이트) | 474,096 | 416,760 |
| 사용하는 글꼴 파일 합계 (바이트) | 10,794,248 | 31,557 |
| [예열 후 RSS](image/memory.csv), 27회 중앙값 (KiB) | 18,492 | 12,832 |
| 예열 후 PSS, 27회 중앙값 (KiB) | 14,253 | 9,551 |
| [전체 그리기 64회 중 할당 호출](image/alloc.csv) | 15,270 | 0 |
| 직접 합성 64회 중 할당 호출 | 0 | 0 |
| 표면 합성 64회 중 할당 호출 | 128 | 0 |

실행 파일 크기는 공유 라이브러리 파일을 제외합니다. 글꼴 파일도 지원 범위가 다릅니다. Cairo는 TTF 네 개를 사용하고 EXGL은 [빌드 도구](../../appdemo/tools/exgl_bake.cpp)로 추린 102개 코드 포인트의 세 가지 크기를 사용합니다. 언어나 크기를 더 지원하려면 글꼴 팩 용량을 다시 계산해야 합니다.

같은 날 07:50 측정과 비교하면 `strip -s`를 적용한 실행 파일은 Cairo가 45,048바이트, EXGL이 49,152바이트 늘었습니다. 픽셀 비교, 할당 횟수와 글꼴 용량은 같았습니다. 그 사이 이미지 코드 외에 콜백과 스레드 등 다른 `libex2` 코드도 바뀌었으므로 이 차이를 이미지 기능의 비용으로 볼 수 없습니다.

메모리는 별도 측정 프로그램의 프로세스 전체에서 읽었습니다. RSS는 상주한 페이지를, PSS는 공유 페이지 비용을 나눈 값을 포함합니다. 할당은 시간 측정과 다른 실행에서 [할당 계수기](../../appdemo/tests/render_alloc.h)로 집계했습니다. 초기화, PNG 출력, 메뉴 생성이나 실제 장치 출력까지 할당이 0이라는 의미는 아닙니다.

### 6.5. EXGL의 사전 곱 합성 최적화 전후 비교

2027년 1월 2일에 `appdemo`의 [렌더링 벤치마크](../../appdemo/tests/render_bench.cpp)로 4.1절의 그라데이션·글리프 합성 최적화 효과를 따로 측정했습니다. 기준 버전은 측정 당시 두 커밋 전의 소스입니다. 최적화 전후는 같은 작업본에서 비교했습니다. 전체 화면을 다시 그리는 시간은 24라운드 모두 줄었습니다. 5개 장면에서 비교한 480프레임의 픽셀 해시는 전후가 모두 같았습니다.

| 장면 | 기준 버전 (µs) | 최적화 직전 (µs) | 최적화 후 (µs) | 직전 대비 변화율 |
| --- | ---: | ---: | ---: | ---: |
| 전체 화면 | 1,079.32 | 1,491.10 | 1,044.99 | −29.9% |
| 버튼 | 34.85 | 47.41 | 34.38 | −27.5% |
| 제목 | 35.66 | 43.21 | 34.79 | −19.5% |
| 애니메이션 | 21.93 | 24.16 | 21.12 | −12.6% |
| 배경 이미지 | 120.78 | 115.02 | 116.47 | +1.3% |

Linux x86-64 가상 머신(VMware, Ryzen 7 5700G)에서 논리 CPU 8에 고정하고 g++ 13.3.0, C++17, `-O2`, `CONF_CAIRO=n`, `CONF_X11=n`, `EXGL_SIMD=auto`로 빌드했습니다. 세 버전은 같은 이미지·글꼴 팩을 사용했습니다. 800 × 480 메모리 캔버스에서 전체 화면 24회와 장면별 8회를 예열한 뒤 장면마다 96회씩 측정했습니다. 세 버전의 실행 순서 여섯 가지를 네 번씩 섞어 24라운드의 중앙값을 구했습니다.

전체 화면의 95백분위 시간은 1.963 ms에서 1.390 ms로 줄었습니다. 라운드별 측정 쌍을 유지해 5,000회 재표집한 결과, 배경 이미지의 변화율은 95% 구간이 −3.7%에서 +4.6%였습니다. 이 구간에 0이 포함되므로 차이가 뚜렷하지 않습니다. 화면 전송 시간과 실제 장치의 프레임 속도는 측정에서 제외했습니다.

---
## 7. 재현과 적용 순서

Linux x86-64 호스트의 `extk-1.2/`에서 실행합니다. 6.1`6.4절의 측정 조건을 맞추려면 두 렌더러 모두 RTTI와 예외 처리를 켜고 EXGL도 이미지 팩 대신 원본 파일을 읽도록 설정합니다. 현재 소스로 실행하면 코드 변경에 따라 결과가 달라질 수 있습니다. CPU 8을 쓸 수 없으면 현재 환경에서 허용한 번호를 선택하고 결과에 함께 기록해주세요.

```sh
out="$PWD/out/image-review"
make -j8 -C appdemo both CONF_X11=n RELEASE_BUILD=y OUTDIR="$out" CONF_RTTI=y CONF_EXCEPTIONS=y CONF_IMM_PACK=n CONF_IMM_PNG=y CONF_IMM_JPEG=y
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
PROFILE=1 CPU=8 ROUNDS=27 bash appdemo/tests/render_bench.sh "$out" "$out/results"
```

[디코더 시험](../../appdemo/tests/image_decode.cpp)은 파일 위치 복원, 잘린 입력과 저장 실패, 경로와 파일 핸들로 읽은 픽셀의 일치 여부를 확인합니다. PNG 저장과 재로딩은 알파 256개와 색상 입력 256개를 조합하며 행 끝에 여분의 열을 둡니다. [비트맵 시험](../../appdemo/tests/image_bitmap.cpp)은 경계를 벗어난 좌표, 유효하지 않은 형식, 회전 방향과 확대·축소의 픽셀 선택을 검사합니다. 잘린 PNG 읽기와 읽기 전용 파일에 쓰기 시험에서는 의도적으로 libpng 오류가 출력됩니다.

Linux에서 측정에 쓴 소스를 Cairo와 EXGL로 각각 빌드했습니다. 두 빌드 모두 기본 구성과 RTTI·예외를 끈 구성에서 이미지 시험을 통과했습니다. EXGL 렌더러 시험도 기본 구성에서 통과했습니다. Linux의 Cairo 구성에서 `libex2`와 두 이미지 시험에 ASan과 UBSan을 적용한 결과도 오류가 없었습니다. Visual Studio 2026 x64에서는 이전 소스로 RTTI와 예외 처리를 끈 Release `appdemo`를 링크하고 두 이미지 시험을 실행했으며, 이번 소스로는 다시 확인하지 않았습니다. 위 표의 시간은 x86-64 메모리 캔버스에서 잰 값입니다. ARM NEON 성능, 실제 보드의 표시 지연과 터치 응답은 별도로 측정해야 합니다.

[개발 노트 목록](README.md) · [앞 글](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) · [다음 글](10_ExListenerList_Intrusive_List_Review.md)
