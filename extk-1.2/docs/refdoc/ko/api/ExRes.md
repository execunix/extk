# ExRes 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExRes.md)

화면 두 개에서 `logo`라는 ID로 서로 다른 이미지를 표시하려면 화면별 리소스 범위를 만듭니다. `ExRes`는 글꼴과 이미지를 ID로 등록하고, 위젯이 그릴 때 사용할 글꼴과 이미지를 찾아줍니다.

[libex2/exux/excore.h](../../../../libex2/exux/excore.h) · [libex2/exux/excore.cpp](../../../../libex2/exux/excore.cpp) · [libex2/exux/exdoc.cpp](../../../../libex2/exux/exdoc.cpp)

[`get`](#get) · [`makeIsolated`](#makeisolated) · [`loadFont`](#loadfont) · [`setFallbackFonts`](#setfallbackfonts) · [`ensureDefaultFont`](#ensuredefaultfont) · [`font`](#font) · [`loadImage`](#loadimage) · [`image`](#image) · [`clear`](#clear)

## get

**Synopsis**

```cpp
#include <exux2.h>

static ExRes& get();
```

**Library**

`libexux` → `libex2`

**Description**

별도 범위를 지정하지 않은 위젯이 공유하는 저장소입니다. [ExDoc](ExDoc.md)의 `load()`와 `build()`는 새 리소스를 별도 저장소에 준비하고 위젯 트리를 완성한 뒤 공유 저장소의 내용을 교체합니다. 이때 저장소의 참조는 그대로지만 이전 글꼴이나 이미지의 포인터는 더 이상 유효하지 않을 수 있습니다.

리소스 파일을 읽지 못하면 문서에 경고가 남아도 화면을 만들 수 있습니다. 새 트리를 완성하기 전에 위젯 생성이나 ID 설정에 실패하면 그 시도의 리소스는 공유 저장소에 반영되지 않습니다.

**Returns**

프로세스가 공유하는 `ExRes` 객체의 참조를 반환합니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`makeIsolated`](#makeisolated) · [`clear`](#clear) · [예제](#examples)

## makeIsolated

**Synopsis**

```cpp
#include <exux2.h>

static std::shared_ptr<ExRes> makeIsolated();
```

**Library**

`libexux` → `libex2`

**Description**

C++에서 화면을 직접 만들 때 `ExScreen::createIsolated(parent, scope)`에 반환값을 전달합니다. 자식은 생성할 때 같은 `ExWindow` 안에서 가장 가까운 [ExBasic](ExBasic.md) 조상의 리소스 범위를 상속합니다. 중간에 [ExListView](ExListView.md) 같은 `ExWidget` 계열 위젯이 있어도 그 범위를 찾습니다.

XML 화면은 문서마다 [ExDoc](ExDoc.md)의 `buildIsolated()`를 호출합니다. 이때 부모는 살아 있는 윈도우에 연결되어 있어야 합니다. 한 화면을 교체해도 다른 화면의 독립 저장소와 공유 저장소에는 영향이 없습니다.

**Returns**

비어 있는 새 저장소를 가리키는 `std::shared_ptr`을 반환합니다. 마지막 소유자가 참조를 놓을 때 저장소가 파괴됩니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`get`](#get) · [`ExLabel::create`](ExLabel.md#create) · [예제](#examples)

## loadFont

**Synopsis**

```cpp
#include <exux2.h>

bool loadFont(const std::string& id, const std::string& file, std::string& err);
void setDefaultFont(const std::string& id);
const std::string& getDefaultFont() const noexcept;
bool hasFont(const std::string& id) const;
```

**Arguments**

`id`는 등록할 리소스 ID이고 `file`은 널 문자를 포함하지 않는 UTF-8 경로입니다. 실패 원인은 `err`에 기록합니다.

**Library**

`libexux` → `libex2`

**Description**

이미 읽어 둔 EXGL 글꼴 팩에서 파일명과 일치하는 글꼴을 먼저 찾습니다. 없으면 파일을 읽어 FreeType 글꼴을 만듭니다. 성공하면 같은 ID의 기존 글꼴을 교체하고, 기본 ID가 비어 있으면 새 글꼴의 ID를 기본값으로 지정합니다.

EXGL은 문자 매핑이 있는 FreeType 글꼴로 [한 줄을 직접 그릴 때](AppGl.md#exdrawtext)와 [배치한 글리프를 그릴 때](ExTextLayout.md#draw) 같은 마스크 캐시를 사용합니다. 글꼴, 글리프 번호와 크기가 같으면 색상이 바뀌어도 작은 마스크를 재사용할 수 있습니다.

`setDefaultFont()`는 등록 여부를 검사하지 않고 ID를 저장합니다. 특정 ID가 실제로 등록되었는지 확인하려면 `hasFont()`를 사용합니다. [ExTextLayout](ExTextLayout.md#shape)은 선택한 FreeType 글꼴에 빠진 글자를 같은 저장소의 기본 FreeType 글꼴로 표시할 수 있습니다. 기본 글꼴에서도 찾지 못하면 [추가 대체 글꼴](#setfallbackfonts)을 순서대로 확인합니다.

**Returns**

`loadFont()`는 성공하면 `true`를 반환합니다. 경로가 잘못되었거나 글꼴을 읽지 못하면 기존 등록을 유지하고 `false`를 반환합니다. `hasFont()`는 등록 여부를, `getDefaultFont()`는 기본 ID의 상수 참조를 반환합니다. `setDefaultFont()`는 반환값이 없습니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`font`](#font) · [`ensureDefaultFont`](#ensuredefaultfont) · [예제](#examples)

## setFallbackFonts

**Synopsis**

```cpp
#include <exux2.h>

void setFallbackFonts(const std::vector<std::string>& ids);
```

**Arguments**

같은 저장소에서 사용할 추가 대체 글꼴의 ID를 `ids`에 우선순위 순으로 지정합니다. 빈 목록은 추가 대체 글꼴 설정을 지웁니다.

**Library**

`libexux` → `libex2`

**Description**

[ExTextLayout](ExTextLayout.md#shape)과 [ExTextLayout::Block](ExTextLayout.md#block)은 글자 하나를 구성하는 모든 문자를 같은 글꼴로 표시합니다. HanShape는 선택한 글꼴, 기본 글꼴, `ids` 순으로 글자 전체를 지원하는 첫 번째 글꼴을 찾습니다. 기본 글꼴을 선택한 경우에도 추가 목록을 확인합니다.

목록은 호출할 때마다 교체됩니다. 등록되지 않은 ID와 HanShape가 지원하지 않는 글꼴은 건너뜁니다. [`loadFont()`](#loadfont)로 글꼴을 등록하거나 교체하면 저장한 ID로 순서를 다시 구성합니다. 목록 변경 뒤에는 `shape()`이나 `layout()`을 다시 호출해야 새 글꼴로 배치됩니다. [`font()`](#font)의 ID 조회 순서는 그대로입니다.

**Returns**

반환값이 없습니다.

**Classification**

초기화 단계나 GUI 스레드에서 설정합니다. 그리는 중에는 바꾸지 않습니다.

**See also**

[`loadFont`](#loadfont) · [`ExTextLayout::Block`](ExTextLayout.md#block) · [예제](#examples)

## ensureDefaultFont

**Synopsis**

```cpp
#include <exux2.h>

bool ensureDefaultFont(const std::string& baseDir, std::string* fallbackFile = nullptr);
```

**Arguments**

`baseDir`는 문서 디렉터리입니다. `fallbackFile`을 지정하면 새로 읽은 대체 글꼴의 경로를 받습니다.

**Library**

`libexux` → `libex2`

**Description**

먼저 `fallbackFile`을 비웁니다. `font("")`로 글꼴을 얻을 수 있으면 그대로 사용합니다. 없으면 다음 순서로 후보를 읽고 첫 번째로 성공한 글꼴을 `__fallback`으로 등록해 기본값으로 지정합니다.

1. 환경 변수 `EX_FONT`의 경로
2. `baseDir` 아래의 `font/NanumGothic.ttf`
3. Windows에서는 시스템 글꼴 폴더의 `malgun.ttf`, `segoeui.ttf`, `arial.ttf`
4. `/usr/share/fonts/` 아래의 NanumGothic, Noto Sans CJK, DejaVu Sans 후보

글꼴을 찾았더라도 필요한 글자가 모두 들어 있다는 보장은 없습니다. EXGL 비트맵 팩을 쓰는 앱의 글자 검사는 [appdemo](../app/appdemo.md#exgl)에서 확인하면 됩니다.

**Returns**

기존 글꼴이 있거나 대체 글꼴을 읽었으면 `true`를 반환합니다. 새로 읽은 경우에만 `fallbackFile`에 경로가 남습니다. 모든 후보가 실패하면 `false`를 반환합니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`loadFont`](#loadfont) · [`font`](#font) · [예제](#examples)

## font

**Synopsis**

```cpp
#include <exux2.h>

ExglCtx::FontFace* font(const std::string& id) const;
```

**Arguments**

`id`가 비어 있으면 기본 글꼴을 요청합니다.

**Library**

`libexux` → `libex2`

**Description**

이름이 일치하는 글꼴을 찾지 못하면 기본 ID를 조회하고, 그 글꼴도 없으면 `exglFontFace()`를 호출합니다. 독립 저장소에서 조회하더라도 이 마지막 단계에서 EXGL의 글꼴을 사용할 수 있습니다.

**Returns**

빌려 쓰는 글꼴 포인터를 반환합니다. 사용할 글꼴이 없으면 `nullptr`입니다. 등록을 교체하거나 저장소를 비운 뒤에는 다시 조회합니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`loadFont`](#loadfont) · [`ExBasic::setFont`](ExBasic.md#setfont) · [예제](#examples)

## loadImage

**Synopsis**

```cpp
#include <exux2.h>

bool loadImage(const std::string& id, const std::string& file, std::string& err);
```

**Arguments**

`id`는 등록할 리소스 ID이고 `file`은 널 문자를 포함하지 않는 UTF-8 경로입니다. 실패 원인은 `err`에 기록합니다.

**Library**

`libexux` → `libex2`

**Description**

새 [ExImage](ExImage.md)에 파일을 읽고 사용할 수 있는 이미지가 준비된 뒤에만 같은 ID의 기존 이미지를 교체합니다. [ExLabel::setSrc()](ExLabel.md#setsrc)에 같은 ID를 지정하면 그릴 때 이미지를 찾습니다.

[ExImage::load()](ExImage.md#load)가 지원하는 형식을 사용합니다. 기본 설정에서 `.gif`는 논리 화면 크기의 첫 프레임을, `.tif`와 `.tiff`는 Classic TIFF의 첫 페이지를 등록합니다. XML의 `<Resources>`에 선언한 `<Image>`와 빌더가 생성한 C++ 코드도 이 경로로 이미지를 읽습니다. `CONF_IMM_GIF=n`이면 GIF 등록이, `CONF_IMM_TIFF=n`이면 TIFF 등록이 실패합니다. 같은 ID의 기존 이미지는 유지됩니다.

**Returns**

성공하면 `true`를 반환합니다. 경로가 잘못되었거나 이미지를 읽지 못하면 기존 등록을 유지하고 `false`를 반환합니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`image`](#image) · [`ExLabel::setFit`](ExLabel.md#setfit) · [예제](#examples)

## image

**Synopsis**

```cpp
#include <exux2.h>

bool hasImage(const std::string& id) const;
ExImage* image(const std::string& id) const;
```

**Arguments**

`id`는 찾을 이미지 ID입니다.

**Library**

`libexux` → `libex2`

**Description**

지정한 ID만 조회합니다. 반환된 이미지는 저장소가 소유합니다. 이미지를 교체하거나 저장소를 비우거나 파괴한 뒤에는 이전 포인터를 사용하지 않습니다.

**Returns**

`hasImage()`는 등록 여부를 반환합니다. `image()`는 등록된 이미지 포인터를 반환하고 없으면 `nullptr`을 반환합니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`loadImage`](#loadimage) · [`clear`](#clear) · [예제](#examples)

## clear

**Synopsis**

```cpp
#include <exux2.h>

void clear();
```

**Library**

`libexux` → `libex2`

**Description**

이 저장소의 모든 글꼴과 이미지 등록, 기본 글꼴 ID와 추가 대체 글꼴 목록을 지웁니다. 위젯에 지정한 ID는 그대로 남습니다. 별도로 읽어 둔 EXGL 글꼴 팩이 있으면 `font("")`에서 여전히 글꼴을 얻을 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯 리소스. 초기화 단계나 GUI 스레드에서 관리하며 그리는 중에는 바꾸지 않습니다.

**See also**

[`get`](#get) · [`font`](#font) · [`image`](#image) · [예제](#examples)

## Examples

GUI 스레드에서 부모 위젯과 이미지 경로를 전달합니다. 이미지와 글꼴을 먼저 준비하므로 어느 쪽이든 실패하면 새 화면을 붙이지 않습니다.

```cpp
#include <exux2.h>

ExScreen* addPreview(ExWidget& parent, const std::string& file) {
    auto scope = ExRes::makeIsolated();
    std::string error;
    if (!scope->loadImage("logo", file, error) || !scope->ensureDefaultFont("."))
        return nullptr;
    auto* screen = ExScreen::createIsolated(&parent, scope);
    screen->setGeometry(0, 0, 320, 160);
    auto* label = ExLabel::create(screen);
    label->setGeometry(0, 0, 320, 160);
    label->setSrc("logo");
    label->setText("Preview");
    return screen;
}
```

함수가 반환된 뒤에도 화면과 레이블이 같은 저장소를 참조하므로 `logo` 이미지 위에 `Preview`가 표시됩니다. `ExRes::get()`에 같은 ID의 이미지를 등록해도 이 화면은 그대로입니다.

화면과 공유하는 `scope`에 먼저 본문 글꼴을 등록합니다. 아래 함수에 히브리어와 아랍어를 지원하는 FreeType 글꼴 파일의 경로를 전달하면 본문 글꼴에 없는 글자를 찾아 표시할 수 있습니다.

```cpp
#include <exux2.h>

bool addFallbacks(ExRes& scope, const std::string& hebrew,
                  const std::string& arabic, std::string& err) {
    if (!scope.loadFont("he", hebrew, err) || !scope.loadFont("ar", arabic, err))
        return false;
    scope.setFallbackFonts({"he", "ar"});
    return true;
}
```
