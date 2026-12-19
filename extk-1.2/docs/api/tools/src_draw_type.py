from core import *
sec('draw','그리기')
P('draw/canvas','ExCanvas::init(), ExCanvas::resize()','창에 그릴 이미지 버퍼를 만듭니다','excanvas.h','''
#include "ex.h"

bool ExCanvas::init(ExWidget* widget);
bool ExCanvas::init(int32 w, int32 h);
bool ExCanvas::resize(int32 w, int32 h);
''',[('widget','이 위젯의 크기로 버퍼를 만듭니다. `nullptr`이면 `ExApp::smSize`를 사용합니다.'),('w, h','버퍼의 너비와 높이(픽셀)입니다.')],'''
32비트 ARGB 이미지(`gc`)와 여기에 그리는 cairo 컨텍스트(`cr`)를 만들고, 전체를 갱신 영역(`update`)으로 표시합니다. `resize()`는 버퍼를 새로 만들며 이전 내용은 남지 않습니다.

창의 `canvas` 멤버에 연결하면 창이 파괴될 때 함께 해제됩니다.
''','성공하면 `true`, 메모리나 cairo 준비에 실패하면 `false`입니다.',None,'''
bool attachCanvas(ExWindow* wnd) {
    wnd->canvas = new ExCanvas;
    return wnd->canvas->init(wnd);
}

bool resizeWindow(ExWindow* wnd, int32 w, int32 h) {
    if (!wnd->canvas->resize(w, h)) {
        return false;
    }
    ExRect ar(0, 0, w, h);
    wnd->layout(ar);        // 영역을 다시 계산하고 배치 콜백 호출
    return true;
}
''',G,['크기를 검사하지 않습니다. 너비나 높이가 0이어도 `true`를 반환하며 아무것도 그릴 수 없습니다. Linux에서는 `ExApp::smSize`가 0이므로 `init(nullptr)`을 쓰지 마세요.','버퍼의 처음 내용은 정해져 있지 않습니다. 창의 `drawFunc`에서 배경 전체를 칠하세요.'],['window/create','draw/excairo','image/create'])

P('draw/excairo','ExCairo::ExCairo()','drawFunc에서 사용할 그리기 객체를 만듭니다','excairo.h','''
#include "ex.h"

ExCairo::ExCairo(const ExCanvas* const canvas, const ExRegion* const damage);
ExCairo::operator cr_t* ();
cr_t* ExCairo::cr();
''',[('canvas','`drawFunc`가 받은 캔버스입니다.'),('damage','`drawFunc`가 받은 그릴 영역입니다. 이 밖으로는 그려지지 않습니다.')],'''
cairo 상태를 저장하고 좌표와 그리기 영역을 맞춥니다. 소멸할 때 원래 상태로 되돌리므로 `drawFunc`의 지역 변수로 만들어 사용합니다.

`cr_t*`로 변환되므로 `cr_move_to()`, `cr_stroke()` 같은 함수에 바로 넘길 수 있습니다. `cr_`로 시작하는 함수는 같은 이름의 cairo 함수(`cairo_`)를 감싼 것이며 인자와 동작이 같습니다. 자세한 내용은 [cairo 매뉴얼](https://www.cairographics.org/manual/)을 참고하세요.
''','변환 연산자와 `cr()`은 캔버스의 cairo 컨텍스트를 반환합니다.',None,'''
static void drawGauge(void*, ExCanvas* canvas, const ExWgtRes* wgt,
                      const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    const ExCairo::Rect rc(wgt->calcRect());
    const float64 radius = std::min(rc.w, rc.h) / 2. - 4.;
    const float64 begin = -M_PI / 2.;

    cr_arc(cr, rc.x + rc.w / 2., rc.y + rc.h / 2., radius,
           begin, begin + 2. * M_PI * wgt->value / 100.);
    cr_set_line_width(cr, 6.);
    cr_set_source_rgb(cr, .9, .5, .1);
    cr_stroke(cr);
}
''',G,['`damage`가 비어 있으면 아무것도 그려지지 않습니다.','cairo 컨텍스트를 직접 파괴하거나 `cr_reset_clip()`을 호출하지 마세요.'],['draw/fillrect','draw/showtext','widget/calcrect','type/funcs'])

P('draw/fillrect','ExCairo::fill_rect_rgba()','사각형을 한 가지 색으로 채웁니다','excairo.h','''
#include "ex.h"

void ExCairo::fill_rect_rgba(const Rect& r, const Color& c);
void ExCairo::fill_rect_rgba(float64 x, float64 y, float64 w, float64 h,
                             const Color& c);
''',[('r','채울 사각형입니다. 창 기준 좌표입니다.'),('x, y, w, h','채울 사각형의 위치와 크기입니다.'),('c','색입니다. 각 성분의 범위는 0.0에서 1.0입니다.')],'''
투명도(`a`)가 1보다 작으면 기존 내용과 섞습니다. `ExCairo::Color`는 0.0~1.0의 실수로 만들며, 0~255 정수나 `0xRRGGBB` 값은 `setv()`로 넣습니다.
''','없습니다.',None,'''
static void drawPanel(void*, ExCanvas* canvas, const ExWgtRes* wgt,
                      const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Color bg;
    bg.setv(0x2D3440U);                                 // 0xRRGGBB
    cr.fill_rect_rgba(ExCairo::Rect(wgt->calcRect()), bg);

    const ExRect rc(wgt->calcRect());
    cr.fill_rect_rgba(rc.x, rc.y, 4., rc.h, ExCairo::Color(.9, .5, .1, .8));
}
''',G,['`Color` 생성자는 빨강, 초록, 파랑, 투명도 순서입니다. 구조체 멤버의 선언 순서(`a, r, g, b`)와 다릅니다.'],['draw/excairo','draw/showtext'])

P('draw/setfont','ExCairo::set_font(), ExCairo::Face','글꼴을 읽고 지정합니다','excairo.h','''
#include "ex.h"

static void ExCairo::Face::initFtLib();
static void ExCairo::Face::finiFtLib();
bool ExCairo::Face::load(const char* path, const char* name);
void ExCairo::Face::destroy();

void ExCairo::set_font(cr_font_face_t* font, float64 size);
''',[('path','글꼴 파일이 있는 폴더입니다.'),('name','글꼴 파일의 이름입니다.'),('font','`Face`의 `crf` 멤버입니다.'),('size','글꼴 크기(픽셀)입니다.')],'''
앱을 시작할 때 `initFtLib()`를 한 번 호출한 뒤 글꼴마다 `load()`를 호출합니다. 그린 다음 글꼴을 바꾸지 않더라도 `drawFunc`마다 `set_font()`를 호출해야 합니다. `ExCairo` 객체가 소멸하면서 글꼴 설정도 되돌리기 때문입니다.

`set_font()`는 글자 높이 정보(`canvas->fe`)도 갱신하며, `show_text()`와 `text_align()`이 이 값을 사용합니다.
''','`load()`는 성공하면 `true`, 파일을 읽지 못하면 `false`입니다. 나머지는 반환값이 없습니다.',None,'''
static ExCairo::Face gFont;

bool loadFonts(const char* dir) {
    ExCairo::Face::initFtLib();
    return gFont.load(dir, "NanumGothic.ttf");
}

static void drawTitle(void*, ExCanvas* canvas, const ExWgtRes* wgt,
                      const ExRegion* damage) {
    const char* text = static_cast<const char*>(wgt->getData());
    ExCairo cr(canvas, damage);
    cr.set_font(gFont.crf, 20.);
    cr.show_text(text, ExCairo::Color(1., 1., 1.), ExCairo::Rect(wgt->calcRect()),
                 ExCairo::Left | ExCairo::VCenter);
}

void setTitle(ExWidget* wgt, const char* text) {
    wgt->setData((void*)text);      // 문자열은 복사되지 않음
    wgt->drawFunc = ExDrawFunc(drawTitle, (void*)nullptr);
    wgt->damage();
}
''',G,['`Face`에는 생성자가 없습니다. 예제처럼 정적 변수로 만들거나 `ExCairo::Face face = {};`로 0을 채우세요.','글꼴을 쓰는 창을 모두 파괴한 뒤에 `destroy()`와 `finiFtLib()`를 호출하세요.'],['draw/showtext','draw/textalign'])

P('draw/showtext','ExCairo::show_text()','문자열을 그립니다','excairo.h','''
#include "ex.h"

void ExCairo::show_text(const char* utf8, const Color& c, const Rect& r,
                        uint32 align = 0U);
void ExCairo::show_text(const char* utf8, const Color& c, const Point& p);
void ExCairo::show_text(const char* utf8, float64 r, float64 g, float64 b,
                        float64 x, float64 y);
''',[('utf8','UTF-8 문자열입니다.'),('c','글자 색입니다. 투명도는 무시합니다.'),('r (Rect)','글자를 배치할 사각형입니다.'),('align','사각형 안의 정렬입니다. 가로 `Left`, `Center`, `Right`와 세로 `Top`, `VCenter`, `Bottom`을 `|`로 묶습니다. 기본값 0은 가로와 세로 모두 가운데입니다.'),('p','첫 글자의 기준선(baseline) 시작점입니다.'),('r, g, b','글자 색입니다. 범위는 0.0에서 1.0입니다.'),('x, y','기준선 시작점의 좌표입니다.')],'''
한 줄의 문자열을 현재 글꼴로 그립니다. 사각형을 받는 함수는 정렬 위치를 계산해 주고, 좌표를 받는 함수는 지정한 기준선에서 바로 그립니다.
''','없습니다.',None,'''
static void drawValue(cr_font_face_t* font, ExCanvas* canvas,
                      const ExWgtRes* wgt, const ExRegion* damage) {
    char text[32];
    snprintf(text, sizeof(text), "%d ℃", wgt->value);

    ExCairo cr(canvas, damage);
    cr.set_font(font, 24.);
    cr.show_text(text, ExCairo::Color(1., 1., 1.), ExCairo::Rect(wgt->calcRect()),
                 ExCairo::Right | ExCairo::VCenter);
}

void useValueText(ExWidget* wgt, cr_font_face_t* font) {
    wgt->drawFunc = ExDrawFunc(drawValue, font);
}
''',G,['먼저 `set_font()`를 호출하세요. 호출하지 않으면 글자 높이를 알 수 없어 세로 위치가 어긋납니다.','줄바꿈이나 말줄임은 지원하지 않습니다. 사각형보다 긴 문자열은 밖으로 넘칩니다.','반투명한 글자가 필요하면 `cr_set_source_rgba()`와 `cr_show_text()`를 직접 사용하세요.'],['draw/setfont','draw/textalign'])

P('draw/textalign','ExCairo::text_align(), ExCairo::text_extent()','문자열의 위치와 크기를 계산합니다','excairo.h','''
#include "ex.h"

Point ExCairo::text_align(const char* utf8, const Rect& r, uint32 align = 0U);
static Point ExCairo::text_align(const cr_font_extents_t& fe,
                                 const cr_text_extents_t& te,
                                 const Rect& r, uint32 align = 0U);
static void ExCairo::text_extent(cr_t* cr, cr_font_face_t* crf, float64 size,
                                 const char* utf8, cr_text_extents_t* te);
''',[('utf8','UTF-8 문자열입니다.'),('r','글자를 배치할 사각형입니다.'),('align','정렬 값입니다. [[draw/showtext]]를 참고하세요.'),('fe, te','글꼴과 문자열의 크기 정보입니다.'),('cr','크기를 재는 데 사용할 cairo 컨텍스트입니다.'),('crf, size','글꼴과 크기입니다.'),('te (text_extent)','결과를 받을 구조체입니다.')],'''
`text_align()`은 사각형 안에 정렬했을 때의 기준선 시작점을 구합니다. `text_extent()`는 그리지 않고 문자열의 크기만 잽니다.
''','- `text_align()`: 기준선 시작점입니다.\n- `text_extent()`: 없습니다. 결과는 `te`에 들어갑니다.',None,'''
// 문자열 길이에 맞는 버튼 너비를 구합니다.
int32 fitWidth(ExWindow* wnd, cr_font_face_t* font, float64 size, const char* text) {
    cr_text_extents_t te;
    cr_t* cr = wnd->canvas->cr;
    cr_save(cr);
    ExCairo::text_extent(cr, font, size, text, &te);
    cr_restore(cr);
    return static_cast<int32>(ceil(te.width)) + 24;     // 좌우 여백 12픽셀씩
}
''',G,['`text_extent()`는 넘긴 컨텍스트의 글꼴을 바꿉니다. 예제처럼 상태를 저장하고 되돌리세요.'],['draw/showtext','draw/setfont'])

sec('image','ExImage 이미지')
P('image/create','ExImage::create(), ExImage::init()','빈 이미지를 만듭니다','eximage.h','''
#include "ex.h"

static ExImage* ExImage::create(int32 width, int32 height, uint32 type);
bool ExImage::init(int32 width, int32 height, uint32 type);
void ExImage::clear();
''',[('width, height','이미지의 크기(픽셀)입니다.'),('type','픽셀 형식입니다. 보통 `Ex_IMAGE_DIRECT_8888`(32비트 ARGB)을 사용합니다.')],'''
`create()`는 이미지를 새로 할당해 준비합니다. `init()`은 이미 만든 객체를 준비합니다. `clear()`는 픽셀 메모리를 해제하고 빈 상태로 되돌립니다.

픽셀은 `bits`에 있고 한 줄의 바이트 수는 `bpl`입니다.
''','- `create()`: 새 이미지입니다. 실패하면 `nullptr`입니다.\n- `init()`: 픽셀 메모리를 할당했으면 `true`입니다.\n- `clear()`: 없습니다.',None,'''
bool makeIcon(ExImage* icon) {
    icon->clear();      // 이전 픽셀을 먼저 해제
    if (!icon->init(32, 32, Ex_IMAGE_DIRECT_8888)) {
        return false;
    }
    icon->fillBox(nullptr, 0x00000000U);        // 투명으로 초기화
    const ExBox dot(8, 8, 24, 24);
    icon->fillBox(&dot, 0xFFE08020U);
    return true;
}
''','모든 스레드(객체마다 한 스레드)',['픽셀의 처음 내용은 정해져 있지 않습니다. 바로 `fillBox()`로 채우세요.','크기나 형식이 잘못되어도 `true`를 반환할 수 있습니다. 시험했을 때 잘못된 형식으로 호출해도 `true`였고 `width`는 0이었습니다.','이미 사용 중인 이미지에 `init()`을 호출하면 이전 메모리가 새어 나갑니다.','`create()`로 만든 이미지는 `delete`로 해제합니다.'],['image/load','image/fill','draw/canvas'])

P('image/load','ExImage::load()','이미지 파일을 읽습니다','eximage.h','''
#include "ex.h"

bool ExImage::load(const char* fname, bool query = false);
''',[('fname','파일 경로입니다. 확장자로 형식을 판단합니다.'),('query','`true`면 픽셀을 읽지 않고 크기와 형식만 확인합니다.')],'''
이미지를 32비트 ARGB로 읽고 cairo에서 사용할 표면(`crs`)도 만듭니다. Linux에서 지원하는 확장자는 `png`, `bmp`, `jpg`, `jpeg`입니다. 이미 읽은 이미지가 있으면 해제하고 새로 읽습니다.

투명한 PNG는 cairo 형식에 맞게 색에 투명도를 미리 곱해 저장합니다.

`query`가 `true`면 `width`, `height` 같은 정보만 채우고 `bits`와 `crs`는 `nullptr`로 둡니다. 이어서 같은 객체로 `load(fname)`을 호출하면 픽셀까지 읽습니다.
''','성공하면 `true`입니다. 경로가 비었거나, 확장자가 없거나, 파일을 열 수 없거나, 지원하지 않는 형식이면 `false`입니다.',None,'''
static void drawImage(ExImage* img, ExCanvas* canvas, const ExWgtRes* wgt,
                      const ExRegion* damage) {
    if (img->crs == nullptr) {
        return;
    }
    ExCairo cr(canvas, damage);
    const ExRect rc(wgt->calcRect());
    cr_set_source_surface(cr, img->crs, rc.x, rc.y);
    cr_paint(cr);
}

bool showImage(ExWidget* wgt, ExImage* img, const char* path) {
    if (!img->load(path)) {
        return false;
    }
    wgt->drawFunc = ExDrawFunc(drawImage, img);
    wgt->setSize(ExSize(img->width, img->height));
    return true;
}
''','모든 스레드(객체마다 한 스레드)',['JPG는 가로와 세로가 각각 원본의 절반인 크기로 읽습니다. 원래 크기가 필요하면 PNG를 사용하세요.','Linux에서 GIF는 읽을 수 없습니다.','파일 내용이 아니라 확장자로 형식을 정하므로 확장자가 실제 형식과 같아야 합니다.'],['image/create','image/blit','draw/excairo'])

P('image/fill','ExImage::fillBox(), fillBoxRgb(), fillBoxAlpha(), drawBox()','이미지의 사각형 영역을 채웁니다','eximage.h','''
#include "ex.h"

void ExImage::fillBox(const ExBox* box, uint32 color);
void ExImage::fillBoxRgb(const ExBox* box, uint32 rgb);
void ExImage::fillBoxAlpha(const ExBox* box, uint8 alpha);
void ExImage::drawBox(const ExBox* box, uint32 color);
''',[('box','대상 영역입니다. `nullptr`이거나 빈 영역이면 이미지 전체입니다. 이미지 밖은 잘라 냅니다.'),('color','`0xAARRGGBB` 형식의 색입니다.'),('rgb','`0xRRGGBB` 형식의 색입니다.'),('alpha','투명도입니다. 0은 투명, 255는 불투명입니다.')],'''
cairo를 거치지 않고 픽셀을 직접 바꿉니다. 기존 색과 섞지 않습니다.

- `fillBox()`: 색과 투명도를 모두 바꿉니다.
- `fillBoxRgb()`: 색만 바꾸고 투명도는 유지합니다.
- `fillBoxAlpha()`: 투명도만 바꾸고 색은 유지합니다.
- `drawBox()`: 사각형의 테두리를 그립니다.
''','없습니다.',None,'''
void paintChecker(ExImage* img, int32 cell) {
    for (int32 y = 0; y < img->height; y += cell) {
        for (int32 x = 0; x < img->width; x += cell) {
            const bool odd = (((x / cell) + (y / cell)) & 1) != 0;
            const ExBox bx(x, y, x + cell, y + cell);
            img->fillBox(&bx, odd ? 0xFFCCCCCCU : 0xFFFFFFFFU);
        }
    }
}
''','모든 스레드(객체마다 한 스레드)',['32비트 이미지에서만 동작합니다. 다른 형식이면 아무 일도 하지 않습니다.','빈 영역을 넘기면 전체가 채워집니다. 계산한 영역은 `valid()`로 확인한 뒤 넘기세요.','cairo 표면(`crs`)이 있는 이미지를 직접 바꿨다면 cairo로 그리기 전에 표면이 바뀌었다고 알려야 합니다(`cairo_surface_mark_dirty()`).'],['image/create','image/blit'])

P('image/blit','ExImage::blit(), blitRgb(), blitAlpha(), blitAlphaOver()','이미지의 일부를 다른 이미지로 복사합니다','eximage.h','''
#include "ex.h"

void ExImage::blit(int32 dx, int32 dy, int32 w, int32 h,
                   const ExImage* srcimg, int32 sx, int32 sy);
void ExImage::blitRgb(int32 dx, int32 dy, int32 w, int32 h,
                      const ExImage* srcimg, int32 sx, int32 sy);
void ExImage::blitAlpha(int32 dx, int32 dy, int32 w, int32 h,
                        const ExImage* srcimg, int32 sx, int32 sy);
void ExImage::blitAlphaOver(int32 dx, int32 dy, int32 w, int32 h,
                            const ExImage* srcimg, int32 sx, int32 sy);
''',[('dx, dy','대상 이미지에서 복사를 시작할 위치입니다.'),('w, h','복사할 크기입니다.'),('srcimg','원본 이미지입니다.'),('sx, sy','원본에서 읽기 시작할 위치입니다.')],'''
`srcimg`의 픽셀을 자신에게 복사합니다. 두 이미지의 범위를 벗어나는 부분은 잘라 냅니다. 크기를 늘리거나 줄이지는 않습니다.

- `blit()`: 색과 투명도를 그대로 복사합니다.
- `blitRgb()`: 현재 구현에서는 `blit()`과 같습니다.
- `blitAlpha()`: 투명도만 복사합니다.
- `blitAlphaOver()`: 원본의 투명도에 따라 기존 내용 위에 섞습니다. 원본은 색에 투명도를 미리 곱한 형식이어야 합니다.
''','없습니다.',None,'''
// 여러 아이콘이 가로로 이어진 이미지에서 하나를 겹쳐 그립니다.
void putIcon(ExImage* dst, int32 x, int32 y, const ExImage* strip, int32 index) {
    const int32 size = strip->height;
    dst->blitAlphaOver(x, y, size, size, strip, index * size, 0);
}
''','모든 스레드(객체마다 한 스레드)',['두 이미지 모두 32비트여야 하며 서로 다른 객체여야 합니다. 릴리스 빌드를 포함해 조건이 틀려도 로그만 남기고 계속 실행합니다.','이름과 달리 `blitRgb()`는 대상의 투명도를 유지하지 않습니다.'],['image/fill','image/load'])

sec('region','좌표와 영역')
P('region/rect','ExPoint, ExSize, ExRect, ExBox','좌표와 사각형을 나타냅니다','exgeomet.h','''
#include "ex.h"

struct ExPoint { int32 x, y; };
struct ExSize  { int32 w, h; };
struct ExRect  { int32 x, y, w, h; };    // u.pt, u.sz로도 접근
struct ExBox   { int32 l, t, r, b; };    // u.ul, u.lr로도 접근
''',None,'''
`ExRect`는 위치와 크기, `ExBox`는 네 변의 좌표로 사각형을 나타냅니다. 서로 대입하면 자동으로 변환됩니다. 위젯의 `area`는 `ExRect`, 그리기 영역은 `ExBox`를 사용합니다.

오른쪽과 아래 변은 영역에 포함되지 않습니다. `ExRect(10, 20, 30, 40)`에는 (39, 59)까지 들어가고 (40, 20)은 들어가지 않습니다.

자주 쓰는 함수는 다음과 같습니다.

|함수|설명
|`set()`|값을 바꾸고 자신의 참조를 반환합니다.
|`move(dx, dy)`|위치를 옮깁니다.
|`inset(dx, dy)`|네 변을 안쪽으로 줄입니다. 음수면 넓힙니다.
|`center()`|가운데 좌표를 구합니다.
|`contain()`|점이나 사각형이 안에 있는지 확인합니다.
|`valid()`, `empty()`|너비와 높이가 모두 0보다 큰지, 그렇지 않은지 확인합니다.
''',None,None,'''
ExRect titleBar(const ExRect& window, int32 height) {
    ExRect rc(0, 0, window.w, height);
    rc.inset(4, 4);
    return rc;
}

bool hit(const ExRect& rc, const ExPoint& pt) {
    return rc.contain(pt);
}
''','모든 스레드',['기본 생성자는 값을 초기화하지 않습니다. `ExRect rc(0);`처럼 값을 넣거나 `init0()`을 호출하세요.','`offset(l, t, r, b)`은 이동이 아니라 네 변을 각각 옮기는 함수입니다.'],['region/boxops','region/ops','widget/geometry'])

P('region/boxops','ExBox::intersect(), ExBox::join()','두 사각형의 겹친 부분이나 둘러싸는 사각형을 구합니다','exgeomet.h','''
#include "ex.h"

bool ExBox::intersect(const ExBox& bx);
bool ExBox::intersect(const ExBox& b1, const ExBox& b2);
static bool ExBox::isIntersect(const ExBox& b1, const ExBox& b2);
void ExBox::join(const ExBox& bx);
''',[('bx','자신과 계산할 사각형입니다.'),('b1, b2','계산할 두 사각형입니다.')],'''
- `intersect(bx)`: 자신을 `bx`와 겹친 부분으로 바꿉니다.
- `intersect(b1, b2)`: 자신을 `b1`과 `b2`의 겹친 부분으로 바꿉니다.
- `isIntersect()`: 값을 바꾸지 않고 겹치는지만 확인합니다.
- `join()`: 자신을 두 사각형을 모두 포함하는 가장 작은 사각형으로 바꿉니다. 빈 사각형은 무시합니다.
''','겹치는 부분이 있으면 `true`, 없으면 `false`입니다. `join()`은 반환값이 없습니다.',None,'''
ExBox clipToImage(const ExBox& box, const ExImage& img) {
    ExBox bx(box);
    if (!bx.intersect(ExBox(0, 0, img.width, img.height))) {
        bx.init0();     // 겹치지 않음
    }
    return bx;
}
''','모든 스레드',['겹치지 않으면 `intersect()`는 자신을 빈 사각형으로 만듭니다. 원래 값이 필요하면 복사해 두세요.'],['region/rect','region/ops'])

P('region/ops','ExRegion::combine(), intersect(), subtract(), x_or()','여러 사각형으로 된 영역을 계산합니다','exregion.h','''
#include "ex.h"

explicit ExRegion::ExRegion();
explicit ExRegion::ExRegion(const ExBox& box);

void ExRegion::combine(const ExRegion& srcrgn);
void ExRegion::combine(const ExBox& box);
void ExRegion::intersect(const ExRegion& srcrgn);
void ExRegion::intersect(const ExBox& box);
void ExRegion::subtract(const ExRegion& srcrgn);
void ExRegion::subtract(const ExBox& box);
void ExRegion::x_or(const ExRegion& srcrgn);
''',[('srcrgn','자신과 계산할 영역입니다.'),('box','자신과 계산할 사각형입니다.')],'''
`ExRegion`은 서로 겹치지 않는 사각형의 목록으로 임의의 영역을 나타냅니다. 결과는 자신에게 저장합니다.

- `combine()`: 합집합입니다.
- `intersect()`: 교집합입니다.
- `subtract()`: 자신에서 인자의 영역을 뺍니다.
- `x_or()`: 둘 중 한쪽에만 있는 영역입니다.

사각형의 개수는 `n_boxes`, 각각의 값은 `boxes[i]`, 전체를 둘러싸는 사각형은 `extent`입니다.
''','없습니다.',None,'''
int64 areaOf(const ExRegion& rgn) {
    int64 sum = 0;
    for (int32 i = 0; i < rgn.n_boxes; i++) {
        sum += static_cast<int64>(rgn.boxes[i].width()) * rgn.boxes[i].height();
    }
    return sum;
}

ExRegion frameOf(const ExBox& outer, int32 thick) {
    ExBox inner(outer);
    inner.inset(thick, thick);
    ExRegion rgn(outer);
    rgn.subtract(inner);        // 가운데를 뺀 테두리 (사각형 4개)
    return ExRegion(rgn);
}
''','모든 스레드(객체마다 한 스레드)',['`boxes`와 `extent`는 읽기만 하세요.'],['region/query','region/boxops','widget/opaque'])

P('region/query','ExRegion::contain(), empty(), getClipRect()','영역의 상태를 확인합니다','exregion.h','''
#include "ex.h"

bool ExRegion::contain(int32 x, int32 y) const;
ExOverlap ExRegion::contain(const ExBox& box) const;
bool ExRegion::empty() const;
bool ExRegion::equal(const ExRegion& rgn) const;
void ExRegion::getClipRect(ExBox& box) const;
void ExRegion::getRects(ExBox** boxes, int32* n_boxes) const;
''',[('x, y','확인할 점입니다.'),('box','확인할 사각형 또는 결과를 받을 변수입니다.'),('rgn','비교할 영역입니다.'),('boxes, n_boxes','복사한 사각형 목록과 개수를 받을 변수입니다.')],'''
- `contain()`: 점이나 사각형이 영역 안에 있는지 확인합니다.
- `empty()`: 빈 영역인지 확인합니다.
- `equal()`: 두 영역이 같은지 확인합니다. `==` 연산자도 쓸 수 있습니다.
- `getClipRect()`: 전체를 둘러싸는 사각형을 구합니다.
- `getRects()`: 사각형 목록을 새 메모리에 복사합니다. 사용한 뒤 `free()`로 해제합니다.
''','사각형을 받는 `contain()`은 다음 값을 반환합니다.\n\n- `Ex_OverlapIn`(0): 완전히 안에 있습니다.\n- `Ex_OverlapOut`(1): 완전히 밖에 있습니다.\n- `Ex_OverlapPart`(2): 일부만 걸쳐 있습니다.\n\n나머지 `bool` 함수는 조건이 맞으면 `true`입니다.',None,'''
bool needsRedraw(const ExRegion& update, const ExBox& box) {
    return (update.contain(box) != Ex_OverlapOut);
}
''','모든 스레드(객체마다 한 스레드)',['`if (rgn.contain(box))`처럼 쓰지 마세요. 완전히 안에 있을 때의 값이 0이라 조건이 반대로 동작합니다.','`setEmpty()`로 비운 영역에서 `getClipRect()`를 호출하면 이전 값이 나올 수 있습니다. 먼저 `empty()`를 확인하세요.'],['region/ops','region/move'])

P('region/move','ExRegion::move(), shrink(), setRect(), setEmpty()','영역을 옮기거나 다시 설정합니다','exregion.h','''
#include "ex.h"

void ExRegion::move(int32 dx, int32 dy);
void ExRegion::move(const ExPoint& pt);
void ExRegion::shrink(int32 dx, int32 dy);
void ExRegion::shrink(const ExPoint& pt);
void ExRegion::setRect(const ExBox& box);
void ExRegion::setEmpty();
void ExRegion::copy(const ExRegion& srcrgn);
void ExRegion::clear();
''',[('dx, dy, pt','이동하거나 줄일 거리(픽셀)입니다.'),('box','새 영역이 될 사각형입니다.'),('srcrgn','복사할 영역입니다.')],'''
- `move()`: 영역 전체를 옮깁니다.
- `shrink()`: 가장자리를 안쪽으로 줄입니다. 음수면 넓힙니다.
- `setRect()`: 사각형 하나로 된 영역으로 바꿉니다.
- `setEmpty()`: 비웁니다. 할당한 메모리는 다시 쓰기 위해 남겨 둡니다.
- `clear()`: 비우고 메모리도 해제합니다.
- `copy()`: 다른 영역을 복사합니다. 대입 연산자와 같습니다.
''','없습니다.',None,'''
// 위젯 기준 영역을 창 기준으로 바꿉니다.
ExRegion toWindow(const ExWgtRes* wgt, const ExRegion& local) {
    ExRegion rgn(local);
    rgn.move(wgt->calcRect().u.pt);
    return ExRegion(rgn);
}
''','모든 스레드(객체마다 한 스레드)',[],['region/ops','region/query'])

sec('type','타입과 상수')
P('type/retcode','콜백 반환 코드','콜백이 다음 처리를 정하는 값입니다','extypes.h','''
#include "ex.h"

const uint32 Ex_Continue;   // 0x00
const uint32 Ex_Remove;     // 0x01
const uint32 Ex_Discard;    // 0x01 (트리 순회용)
const uint32 Ex_Break;      // 0x02
const uint32 Ex_End;        // 0x03 = Ex_Remove | Ex_Break
const uint32 Ex_Halt;       // 0x80

bool ExIsHalt(const uint32 r);
''',None,'''
|값|리스너, 필터, 핸들러|타이머
|`Ex_Continue`|다음 콜백으로 넘어갑니다.|정한 간격으로 반복합니다.
|`Ex_Remove`|이 콜백을 목록에서 제거하고 다음 콜백으로 넘어갑니다.|반복을 멈춥니다.
|`Ex_Break`|남은 콜백을 호출하지 않습니다.|반복을 멈춥니다.
|`Ex_End`|이 콜백을 제거하고 남은 콜백도 호출하지 않습니다.|반복을 멈춥니다.
|`Ex_Halt`|루프를 끝냅니다. GUI 콜백이면 `ExMainLoop()`가 돌아옵니다.|타이머를 실행하는 Watch의 루프를 끝냅니다.

필터에서 `Ex_Break`를 반환하면 라이브러리의 기본 처리와 핸들러까지 건너뜁니다.
''',None,None,'''
// 한 번만 실행하고 스스로 제거되는 콜백
static uint32 onFirstClick(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue;
    }
    wgt->setFlags(Ex_Set);
    wgt->damage();
    return Ex_Remove;
}

void listenOnce(ExWidget* wgt) {
    wgt->addListener(onFirstClick, (void*)nullptr, Ex_CbActivate);
}
''',None,['타이머에서는 `Ex_Break`도 반복을 멈춥니다. 계속 반복하려면 `Ex_Continue`를 반환하세요.','`ioAdd()` 콜백에서는 `Ex_Halt`만 의미가 있습니다(Linux).','값은 비트이므로 `ExIsHalt(r)`이나 `(r & Ex_Break) != 0U`처럼 비교하세요.'],['widget/addlistener','window/filter','timer/start','widget/enum'])

P('type/cbtype','콜백 타입 (Ex_Cb*)','콜백이 호출된 이유를 나타냅니다','extypes.h','''
#include "ex.h"

enum class ExCallbackType : uint32;
const uint32 Ex_CbActivate;     // 그 밖의 Ex_Cb* 상수
const uint32 Ex_CbUser;         // 0x100: 앱 정의 타입의 시작
''',None,'''
라이브러리가 호출하는 타입은 다음과 같습니다. 첫 번째 표의 타입은 `addListener()`로 등록합니다.

|등록할 타입|호출 시점
|`Ex_CbActivate`|포인터와 버튼 이벤트가 생겼을 때
|`Ex_CbGotFocus`, `Ex_CbLostFocus`|포커스 경로에 들어가거나 나올 때
|`Ex_CbLayout`|`layout()`이 호출됐을 때
|`Ex_CbDestroyed`|위젯이 파괴될 때

`Ex_CbActivate` 리스너 안에서는 `cbinfo->type`이 다음 중 하나입니다.

|`cbinfo->type`|의미
|`Ex_CbPtrEnter`, `Ex_CbPtrLeave`|포인터가 들어오거나 나감
|`Ex_CbPtrMove`|위젯 위에서 포인터가 움직임
|`Ex_CbButPress`, `Ex_CbButRelease`|버튼을 누르거나 뗌
|`Ex_CbButRepeat`|버튼을 누르고 있음. `subtype`은 반복 횟수
|`Ex_CbActivate`|누른 위젯 위에서 버튼을 뗌(클릭). `subtype`은 그동안의 반복 횟수

다음 타입은 다른 방법으로 등록한 콜백에 전달됩니다.

|타입|등록 방법
|`Ex_CbFilter`, `Ex_CbHandler`|`ExWindow::addFilter()`, `addHandler()`
|`Ex_CbTimer`|`ExTimer::init()`
|`Ex_CbEnumEnter`, `Ex_CbEnumLeave`|`ExWidget::enumBackToFront()`, `enumFrontToBack()`
''',None,None,'''
constexpr uint32 Ex_CbSelectionChanged = Ex_CbUser + 10U;   // 앱 정의 타입

void notifySelection(ExWidget* list, int32* index) {
    ExCbInfo cbinfo(Ex_CbSelectionChanged, 0U, nullptr, index);
    (void)list->invokeListener(Ex_CbSelectionChanged, &cbinfo);
}
''',None,['`Ex_CbBlocked`, `Ex_CbHotkey`, `Ex_CbResize`, `Ex_CbOutBound`, `Ex_CbDND`, `Ex_CbKeyPress`, `Ex_CbKeyRepeat`, `Ex_CbKeyRelease`, `Ex_CbException`, `Ex_CbInput`은 상수만 있고 라이브러리가 호출하지 않습니다.','`Ex_CbRealized`와 `Ex_CbUnrealized`는 사용이 중단된 `realize()`에서만 호출됩니다.'],['widget/addlistener','type/input','type/cbinfo'])

P('type/input','입력 이벤트의 전달 순서','메시지가 창과 위젯에 전달되는 과정입니다','exapp.h','''
#include "ex.h"

static uint32  ExApp::double_click_time;        // 마이크로초
static uint32  ExApp::double_click_distance;    // 픽셀
extern uint32  ex_but_timer_default_initial;    // 250 (밀리초)
extern uint32  ex_but_timer_default_repeat;     // 100 (밀리초)
''',None,'''
메시지 하나는 **필터 → 기본 처리 → 핸들러** 순서로 전달됩니다. 위젯의 `Ex_CbActivate` 리스너는 기본 처리 단계에서 호출됩니다.

버튼 하나를 클릭하면 다음 순서로 호출됩니다.

|메시지|`cbinfo->type`
|`WM_MOUSEMOVE`|`Ex_CbPtrEnter`, `Ex_CbPtrMove`
|`WM_LBUTTONDOWN`|`Ex_CbButPress`
|누르고 있는 동안|`Ex_CbButRepeat`(250ms 뒤부터 100ms 간격)
|`WM_LBUTTONUP`|`Ex_CbButRelease`, `Ex_CbActivate`

- 위젯 밖에서 버튼을 떼면 `Ex_CbActivate`는 호출되지 않습니다.
- 키 메시지는 위젯으로 전달되지 않습니다. 창의 필터나 핸들러에서 처리하고 `getFocused()`로 대상 위젯을 구하세요.
- 누르고 있는 동안 포인터 이벤트를 독점하려면 `Ex_CbButPress`에서 `window->setCapture(widget)`을 호출합니다. 드래그를 구현할 때 사용합니다.
''',None,None,'''
// 포인터를 따라 움직이는 위젯
struct Draggable {
    ExPoint grab = ExPoint(0);

    uint32 onEvent(ExWidget* wgt, ExCbInfo* cbinfo) {
        ExWindow* wnd = wgt->getWindow();
        const ExPoint pt = cbinfo->exmsg->pt;
        if (cbinfo->type == Ex_CbButPress) {
            grab = pt - wgt->area.u.pt;
            wnd->setCapture(wgt);
        } else if ((cbinfo->type == Ex_CbPtrMove) && (wnd->getPressed() == wgt)) {
            wgt->setPos(pt - grab);
        } else if (cbinfo->type == Ex_CbButRelease) {
            wnd->setCapture(nullptr);
        }
        return Ex_Continue;
    }
    void attach(ExWidget* wgt) {
        wgt->setFlags(Ex_Selectable);
        wgt->addListener(this, &Draggable::onEvent, Ex_CbActivate);
    }
};
''',None,['더블 클릭은 기본으로 꺼져 있습니다. `double_click_time`과 `double_click_distance`를 설정하면 두 번째 누름의 메시지가 `WM_LBUTTONDBLCLK`로 바뀝니다. 헤더 주석과 달리 시간의 단위는 마이크로초이므로 0.3초는 `300000U`입니다.','`Ex_CbButRepeat`에서 `cbinfo->exmsg`의 내용은 사용하지 마세요. 이미 끝난 메시지를 가리킬 수 있습니다.'],['widget/addlistener','window/filter','window/handler','msg/ptr'])

P('type/cbinfo','ExCbInfo','콜백에 전달되는 정보입니다','excallback.h','''
#include "ex.h"

struct ExCbInfo {
    uint32 type;
    uint32 subtype;
    ExMsg* exmsg;
    void*  data;

    ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr);
};
''',[('type','콜백이 호출된 이유입니다(`Ex_Cb*`).'),('subtype','추가 구분 값입니다. 예: `Ex_CbLayout`의 `Ex_LayoutInit`'),('exmsg','원인이 된 메시지입니다. 메시지와 관계없는 콜백에서는 `nullptr`입니다.'),('data','콜백 종류에 따른 추가 데이터입니다.')],'''
리스너, 필터, 핸들러, 타이머 콜백의 마지막 인자로 전달됩니다. `data`의 내용은 다음과 같습니다.

|콜백|`data`
|`Ex_CbLayout`|새 영역(`ExRect*`)
|`Ex_CbGotFocus`, `Ex_CbLostFocus`|새로 포커스를 받을 위젯(`ExWidget*`)
|`Ex_CbTimer`|만료된 타이머(`ExTimer*`)
|앱 정의 타입|`invokeListener()`를 호출한 쪽에서 정한 값
''',None,None,'''
static uint32 onFocus(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->subtype == 1U) {    // 상위가 아니라 이 위젯이 직접 대상임
        const bool got = (cbinfo->type == Ex_CbGotFocus);
        wgt->setFlags(Ex_Highlighted, got ? Ex_BitTrue : 0U);
        wgt->damage();
    }
    return Ex_Continue;
}

void trackFocus(ExWidget* wgt) {
    wgt->addListener(onFocus, (void*)nullptr, Ex_CbGotFocus);
    wgt->addListener(onFocus, (void*)nullptr, Ex_CbLostFocus);
}
''',None,['구조체와 `exmsg`는 콜백 안에서만 유효합니다. 주소를 저장하지 마세요.'],['type/cbtype','type/exmsg','widget/invokelistener'])

P('type/exmsg','ExMsg','창 메시지를 담는 구조체입니다','exmessage.h','''
#include "ex.h"

struct ExMsg {
    HWND    hwnd;
    int32   message;
    uint32  wParam;
    int64   lParam;
    int64   lResult;
    uint32  time;
    uint32  flag;
    ExPoint pt;
    ExSize  sz;
    uint64  u64[8];
    ExObject* emitter;
    ExObject* collector;
    void*   data;

    ExMsg(HWND hwnd, int32 message = 0, uint32 wParam = 0U, int64 lParam = 0LL);
};
''',[('hwnd','받을 창입니다. `None`이면 `ExApp::mainWnd`입니다.'),('message','메시지 번호입니다(`WM_*`).'),('wParam, lParam','메시지별 값입니다. 키 메시지에서는 `wParam`이 키 코드(`VK_*`)입니다.'),('lResult','처리 결과입니다. Windows에서 창 프로시저의 반환값이 됩니다.'),('pt','포인터 메시지의 창 기준 좌표입니다.'),('sz','`WM_SIZE`의 창 크기입니다.'),('time, flag, u64, emitter, collector, data','보내는 쪽에서 채우는 추가 정보입니다.')],'''
Linux와 Windows에서 같은 코드로 메시지를 다룰 수 있게 합니다. 좌표와 크기는 `lParam`을 풀지 말고 `pt`와 `sz`에서 읽으세요.
''',None,None,'''
constexpr int32 WM_APP_PROGRESS = WM_APP + 20;

void sendProgress(uint32 job, int64 done, int64 total) {
    ExMsg em(None, WM_APP_PROGRESS, job);
    em.u64[0] = static_cast<uint64>(done);
    em.u64[1] = static_cast<uint64>(total);
    ExEmitMessage(&em);     // 내용이 큐에 복사됨
}
''',None,['기본 생성자 `ExMsg()`는 값을 초기화하지 않습니다. `ExMsg(None)`을 사용하거나 `clear()`를 호출하세요.','Windows에서 `ExEmitMessage()`로 보낸 메시지는 `hwnd`, `message`, `wParam`, `lParam`, `time`, `pt`만 전달됩니다. `u64`와 `data`를 쓰는 코드는 Linux 전용입니다.'],['msg/emit','window/handler','type/cbinfo'])

P('type/funcs','ExCallback, ExDrawFunc, ExFlushFunc, ExNotify','함수나 멤버 함수를 콜백으로 감쌉니다','excallback.h','''
#include "ex.h"

ExCallback::ExCallback(uint32 (*f)(A*, B*, C*), A* d);
ExCallback::ExCallback(A* d, uint32 (A::*f)(B*, C*));

ExDrawFunc::ExDrawFunc(void (*f)(A*, B*, C*, D*), A* d);
ExDrawFunc::ExDrawFunc(A* d, void (A::*f)(B*, C*, D*));

ExFlushFunc::ExFlushFunc(void (*f)(A*, W*, const ExRegion*), A* d);
ExFlushFunc::ExFlushFunc(A* d, void (A::*f)(W*, const ExRegion*));

ExNotify::ExNotify(uint32 (*f)(A*, B*), A* d);
ExNotify::ExNotify(A* d, uint32 (A::*f)(B*));
''',[('f','일반 함수, 정적 함수 또는 멤버 함수입니다.'),('d','일반 함수의 첫 번째 인자가 될 데이터 또는 멤버 함수를 호출할 객체입니다.')],'''
데이터와 함수의 주소만 저장하는 가벼운 구조체이며 메모리를 할당하지 않습니다.

|타입|사용하는 곳
|`ExCallback`|필터, 핸들러, 타이머, 트리 순회
|`ExDrawFunc`|위젯의 `drawFunc`
|`ExFlushFunc`|창의 `flushFunc`, `paintFunc`
|`ExNotify`|`ExWatch`의 입출력 콜백

`ExDrawFunc`의 세 번째 매개변수는 반드시 `ExWgtRes`(또는 `const ExWgtRes`)의 포인터여야 합니다. 비어 있는지는 `if (wgt->drawFunc)`처럼 확인합니다.
''',None,None,'''
class Chart {
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgt, const ExRegion* damage) {
        ExCairo cr(canvas, damage);
        cr.fill_rect_rgba(ExCairo::Rect(wgt->calcRect()), ExCairo::Color(.1, .1, .1));
    }
public:
    void attach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc(this, &Chart::onDraw);
    }
    static void detach(ExWidget* wgt) {
        wgt->drawFunc = ExDrawFunc();   // 비우기
    }
};
''',None,['객체의 수명은 관리하지 않습니다. 콜백이 남아 있는 동안 `d`가 유효해야 합니다.','`d`에는 `const` 포인터를 넘길 수 없습니다.','변수를 캡처하는 람다는 사용할 수 없습니다. 캡처가 없는 람다는 앞에 `+`를 붙여 함수 포인터로 바꾼 뒤 넘기세요.','데이터가 필요 없으면 매개변수를 `void*`로 하고 `(void*)nullptr`을 넘깁니다. `nullptr`만 쓰면 타입을 추론하지 못해 컴파일되지 않을 수 있습니다.'],['widget/addlistener','window/render','window/flush','watch/ioadd'])
