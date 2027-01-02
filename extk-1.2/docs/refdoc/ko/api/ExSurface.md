# ExSurface 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSurface.md)

`ExSurface`는 작업 스레드가 완성한 최신 ARGB32 프레임을 표시하는 `ExWidget`입니다. 작업 스레드는 이미지를 채우고 GUI 스레드는 표시할 프레임을 선택합니다.

[libex2/exux/exsurface.h](../../../../libex2/exux/exsurface.h) · [libex2/exux/exsurface.cpp](../../../../libex2/exux/exsurface.cpp)

[`init`](#init) · [`producer`](#producer) · [`Producer::publish`](#producerpublish) · [`present`](#present) · [`~ExSurface`](#exsurface) · [`ExXmlSurface`](#exxmlsurface)

## init

위젯을 초기화하고 새 프레임을 받을 준비를 합니다.

**Synopsis**

```cpp
#include <exux2.h>

uint32 init(ExWidget* parent, const char* name = "ExSurface", const ExRect* area = nullptr);
```

**Arguments**

- `parent` — 위젯을 연결할 부모입니다. `nullptr`이면 부모에 연결하지 않습니다.
- `name` — 위젯 이름입니다. 기본값은 `"ExSurface"`입니다.
- `area` — 부모 기준의 위치와 크기입니다. 값을 복사합니다. `nullptr`이면 기존 영역을 유지합니다.

**Library**

`libexux` → `libex2`

**Description**

초기화할 때마다 이전 핸들과 대기 중인 프레임을 폐기합니다. 프레임을 작성할 때 필요한 크기로 이미지를 할당하고, 같은 크기이면 재사용합니다. 쓰기용, 대기용, 표시용으로 최대 세 장을 사용합니다.

XML의 `<Surface>`는 [`ExXmlSurface`](#exxmlsurface)로 생성됩니다. `producer()`로 얻은 핸들을 작업 스레드에 전달하고 GUI 스레드에서 `present()`를 호출해주세요.

**Returns**

[`ExWidget::init()`](ExWidget.md#init)이 성공하면 `0`, 위젯 이름을 저장하지 못하면 `1`을 반환합니다. 실패하면 새 프레임 큐를 연결하지 않습니다. 초기화에 성공할 때까지 `publish()`와 `present()`는 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`producer`](#producer) · [`present`](#present) · [ExXmlSurface](../../../../libex2/exux/exxmlsurface.h) · [extkbldr 사용법](../app/extkbldr.md#description) · [예제](#examples)

## producer

작업 스레드에 전달할 핸들을 얻습니다.

**Synopsis**

```cpp
#include <exux2.h>

ExSurface::Producer producer() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

GUI 스레드에서 `init()`을 호출한 뒤 핸들을 값으로 복사해 전달해주세요. 핸들은 위젯의 수명을 연장하지 않습니다. 작업 스레드에서는 위젯과 부모 `ExWindow`에 접근하지 말아주세요.

**Returns**

복사할 수 있는 `ExSurface::Producer`를 반환합니다. 초기화 전이나 `destroy()` 이후에 얻은 핸들로 호출한 `publish()`는 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`init`](#init) · [`Producer::publish`](#producerpublish) · [`~ExSurface`](#exsurface) · [예제](#examples)

## Producer::publish

이미지 한 장을 작성하고 성공하면 최신 대기 프레임으로 등록합니다.

**Synopsis**

```cpp
#include <exux2.h>

using Paint = std::function<bool(ExImage*)>;
bool publish(int32 width, int32 height, const Paint& paint) const;
```

**Arguments**

- `width`, `height` — 원본 이미지의 가로와 세로 픽셀 수입니다. 두 값 모두 양수여야 합니다.
- `paint` — 호출한 스레드에서 동기적으로 실행하는 함수입니다. 이미지 전체를 완성했을 때만 `true`를 반환해주세요.

**Library**

`libexux` → `libex2`

**Description**

콜백은 재사용할 수 있는 `ExglFormat::Argb32` 이미지를 빌립니다. 이전 프레임의 내용은 보장되지 않습니다. `ExglCtx::create()`로 만든 그리기 컨텍스트는 반환 전에 `ExglCtx::destroy()`로 해제해주세요. 이미지 자체를 해제하거나 콜백 밖에서 포인터를 사용하지 말아주세요.

이미지의 y번째 행은 `image->bits + y * image->bpl`에서 시작합니다. 리틀 엔디언에서는 사전 곱한 ARGB32 픽셀을 BGRA 순서로 저장합니다. 일반 색상은 [`ExImage::premultiplyArgb()`](ExImage.md#premultiplyargb)로 한 번 변환한 뒤 기록합니다. `publish()`는 콜백이 끝나면 [`ExglSurface::markDirty()`](ExglSurface.md#markdirty)를 호출합니다.

GUI가 가져가기 전에 다음 프레임을 완성하면 대기 중이던 프레임을 교체합니다. 발행에 실패해도 기존 대기 프레임과 표시 중인 프레임은 유지됩니다. GUI에 이벤트를 보내거나 화면을 갱신하지 않습니다.

`paint`는 프레임 교환용 잠금을 풀고 호출합니다. 그리는 도중 GUI가 위젯을 파괴하거나 다시 초기화하면 콜백은 끝까지 실행될 수 있지만 이전 큐에 새 프레임을 등록하지 않습니다. 이 경우 `publish()`는 `false`를 반환합니다.

**Returns**

프레임을 등록하면 `true`를 반환합니다. 핸들이 만료되었거나 크기 또는 콜백이 유효하지 않으면 `false`를 반환합니다. 다른 발행이 진행 중이거나 이미지 오류가 발생하거나 콜백이 `false`를 반환해도 실패합니다. 콜백에서 던진 예외는 호출자에게 전달됩니다.

**Classification**

프레임 작성. 작업 스레드에서 호출할 수 있습니다. 같은 위젯의 핸들끼리는 동시에 한 번만 발행할 수 있습니다.

**See also**

[`producer`](#producer) · [`present`](#present) · [예제](#examples)

## present

완료된 최신 프레임을 선택하고 위젯 갱신을 요청합니다.

**Synopsis**

```cpp
#include <exux2.h>

bool present();
```

**Library**

`libexux` → `libex2`

**Description**

GUI 타이머 등에서 주기적으로 호출해주세요. 새 프레임이 있으면 표시용 이미지로 교체한 뒤 [damage()](ExWidget.md#damage)를 호출합니다. 다음 그리기에서 위젯의 너비와 높이에 맞게 이미지를 확대하거나 축소하고 갱신 영역 안에서만 합성합니다.

기본 설정에서는 이미지의 알파값에 따라 뒤쪽 위젯이 보입니다. `setOpaque(true)`를 호출하면 먼저 검은 바탕을 칠합니다. 첫 프레임이 도착하기 전에도 검은색으로 표시됩니다.

**Returns**

새 프레임을 선택하면 `true`를 반환합니다. 화면에는 그 뒤에 출력됩니다. 대기 중인 프레임이 없으면 `false`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`Producer::publish`](#producerpublish) · [ExTimer::start](ExTimer.md#start) · [ExWindow::render](ExWindow.md#render) · [예제](#examples)

## ~ExSurface

위젯을 소멸하고 이전 핸들을 무효화합니다.

**Synopsis**

```cpp
#include <exux2.h>

~ExSurface() noexcept override;
```

**Library**

`libexux` → `libex2`

**Description**

위젯이나 부모의 [destroy()](ExWidget.md#destroy)도 핸들을 무효화합니다. 이미 실행 중인 콜백은 이미지 사용을 마칠 수 있지만, 종료된 위젯에는 프레임을 등록할 수 없습니다. 위젯은 작업 스레드의 종료를 기다리지 않습니다. 앱이 소유한 타이머와 스레드는 앱에서 정리해주세요.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`producer`](#producer) · [ExWidget::destroy](ExWidget.md#destroy) · [예제](#examples)

## ExXmlSurface

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlSurface* create(ExWidget* parent);
void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
const std::string& getPlaceholder() const noexcept;
void setPlaceholder(const std::string& text);
ExSurface::Producer producer() const noexcept;
bool present();
```

**Arguments**

`parent`는 부모 위젯입니다. `x`, `y`, `w`, `h`는 부모 기준 위치와 크기이고 `text`는 첫 프레임을 기다릴 때 표시할 문구입니다.

**Library**

`libexux` → `libex2`

**Description**

XML의 `<Surface>`는 [ExXmlSurface](../../../../libex2/exux/exxmlsurface.h)로 생성됩니다. `setGeometry()`로 크기를 조절하면 내부 `ExSurface`가 같은 크기로 바뀝니다. 작업 스레드에는 [producer()](#producer)가 반환한 핸들만 복사해 넘기고 GUI 스레드에서 `present()`를 호출합니다.

[첫 프레임을 표시할 때](../../../../libex2/exux/exxmlsurface.cpp) 바깥 위젯도 갱신합니다. 그래서 프레임이 반투명해도 그 아래에 대기 문구가 남지 않습니다. 이후 `setPlaceholder()`로 값을 바꿔도 프레임을 대기 문구로 교체하지 않습니다.

**Returns**

`create()`는 새 위젯을, 초기화에 실패하면 `nullptr`을 반환합니다. `getPlaceholder()`는 문구의 상수 참조, `producer()`는 프레임 발행 핸들을 반환합니다. `present()`는 새 프레임을 가져왔을 때만 `true`입니다. 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExXmlSurface`](ExXmlSurface.md) · [`ExSurface::Producer::publish`](#producerpublish) · [`ExSurface::present`](#present) · [`ExBasic`](ExBasic.md) · [예제](#examples)

## Examples

`paint` 콜백은 `ExImage*`를 받습니다. `bits`에서 시작해 행마다 `bpl`바이트씩 이동합니다.

![작업 스레드가 64와 192를 차례로 발행하면 GUI 타이머에서 마지막 값인 192를 선택합니다.](img/ExSurface.svg)

앱에 이미 있는 작업 스레드와 GUI 타이머를 사용해 측정값을 막대로 표시합니다. GUI에서 `LevelMeter` 객체를 유지하고 `setup(parent)`가 반환한 핸들을 작업 스레드에 복사해 전달해주세요.

```cpp
#include <exux2.h>

struct LevelMeter {
    ExSurface view;

    ExSurface::Producer setup(ExWidget& parent) {
        const ExRect area(12, 12, 256, 24);
        if (view.init(&parent, "level", &area) != 0U) return {};
        return view.producer();
    }

    bool onGuiTimer() { return view.present(); }
    void close() { view.destroy(); }
};

bool publishLevel(ExSurface::Producer out, uint8 level)
{
    return out.publish(256, 24, [level](ExImage* image) {
        ExglCtx* const gc = ExglCtx::create(image);
        if (!gc) return false;
        gc->setSourceRgb(0.90, 0.93, 0.96);
        gc->paint();
        gc->setSourceRgb(0.06, 0.55, 0.47);
        gc->rectangle(0., 0., 256. * level / 255., 24.);
        gc->fill();
        const bool ok = ExglCtx::statusOf(gc) == ExglStatus::Ok;
        ExglCtx::destroy(gc);
        return ok;
    });
}
```

작업 스레드에서 측정값이 들어올 때마다 `publishLevel(out, level)`을 호출해주세요. GUI 타이머에서 `onGuiTimer()`를 호출하기 전에 `64`와 `192`를 차례로 발행하면 막대가 약 75%까지 채워집니다. 새 측정값이 없으면 다음 호출은 `false`를 반환합니다. 종료할 때는 타이머를 멈추고 GUI에서 `close()`를 호출해주세요.

[surface.cpp](../../../../libex2/exux/tests/surface.cpp) · [페이지 처음](#exsurface-클래스) · [API 색인](README.md)
