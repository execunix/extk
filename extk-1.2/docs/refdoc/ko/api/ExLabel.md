# ExLabel 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExLabel.md)

텍스트만 표시하거나 이미지 위에 텍스트를 겹칠 때는 `create()`를 사용합니다. 이미지만 표시하는 `createImage()`도 `ExLabel*`을 반환합니다. 두 방식은 XML의 `<Label>`과 `<Image>`에 각각 대응합니다.

[libex2/exux/exbasic.h](../../../../libex2/exux/exbasic.h) · [libex2/exux/exbasic.cpp](../../../../libex2/exux/exbasic.cpp)

[`create`](#create) · [`createImage`](#createimage) · [`setText`](#settext) · [`setSrc`](#setsrc) · [`setFit`](#setfit) · [`setAlign`](#setalign) · [`setWrap`](#setwrap)

## create

**Synopsis**

```cpp
#include <exux2.h>

static ExLabel* create(ExWidget* parent);
```

**Arguments**

`parent`는 레이블을 붙일 부모 위젯입니다.

**Library**

`libexux` → `libex2`

**Description**

새 레이블의 위치와 크기는 모두 0입니다. [setGeometry()](ExBasic.md#setgeometry)로 영역을 정하고 [setText()](#settext)로 문구를 지정합니다. 소스 ID를 설정하면 배경과 테두리, 이미지, 텍스트 순서로 그립니다. 이미지와 텍스트는 같은 위젯 영역을 사용합니다.

초기화할 때 같은 `ExWindow` 안에서 가장 가까운 [ExBasic](ExBasic.md) 계열 조상의 [리소스 범위](ExRes.md#makeisolated)를 상속합니다. 부모와 함께 파괴하거나 `destroy()`를 호출해주세요. 메모리는 `ExApp::collect()`에서 회수합니다.

**Returns**

동적으로 생성한 레이블의 포인터를 반환합니다. `uiClass()`는 `&ExLabel::klass`를 반환합니다. 객체 할당에 실패하면 `std::bad_alloc` 예외가 발생합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`createImage`](#createimage) · [`ExWidget::destroy`](ExWidget.md#destroy) · [예제](#examples)

## createImage

**Synopsis**

```cpp
#include <exux2.h>

static ExLabel* createImage(ExWidget* parent);
const ExClass* uiClass() const override;
```

**Arguments**

`parent`는 레이블을 붙일 부모 위젯입니다.

**Library**

`libexux` → `libex2`

**Description**

이미지 전용 레이블은 공통 속성에 `src`와 `fit`을 추가합니다. `text`, `align`, `valign`, `wrap`은 이 형식의 XML 속성이 아니므로 [setProp()](ExBasic.md#setprop)로 설정하면 실패합니다. C++에서 `setText()`로 문자열을 저장해도 텍스트를 그리지 않습니다.

소스가 비어 있거나 이미지를 찾을 수 없으면 사각형과 두 대각선을 그립니다. 일반 레이블은 `src`가 비어 있으면 이미지 그리기를 생략합니다.

**Returns**

`createImage()`는 [create()](#create)와 수명 관리 방식이 같은 `ExLabel*`을 반환합니다. 이 객체에서 `uiClass()`는 `&ExLabel::imageClass`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`create`](#create) · [`ExRegistry`](ExRegistry.md) · [`ExCodegen`](ExCodegen.md) · [예제](#examples)

## setText

**Synopsis**

```cpp
#include <exux2.h>

void setText(std::string_view v);
void setText(const char* text);
const std::string& getText() const noexcept;
```

**Arguments**

- `v`는 표시할 UTF-8 문자열의 범위입니다. 끝에 널 문자가 없어도 됩니다.
- `text`는 널 문자로 끝나는 UTF-8 문자열입니다. `nullptr`이나 빈 문자열을 지정하면 문구가 사라집니다.

**Library**

`libexux` → `libex2`

**Description**

두 오버로드 모두 문구가 바뀔 때만 내용을 레이블에 복사하고 다시 그리기를 요청합니다. 호출이 끝나면 원본 버퍼를 재사용할 수 있습니다. [ExRes::font()](ExRes.md#font)로 글꼴을 찾은 뒤 [ExTextLayout](ExTextLayout.md#shape)으로 글자를 배치합니다. 글꼴이 없거나 배치에 실패하면 텍스트만 생략합니다. 글꼴과 크기는 [ExBasic::setFont()](ExBasic.md#setfont)와 `setFontSize()`로 지정합니다.

비어 있지 않은 한 줄 레이블은 문구, 글꼴, 크기와 글꼴 리소스가 같으면 글리프 배치를 재사용합니다. 레이블을 옮기거나 색을 바꿔도 배치를 다시 계산하지 않습니다.

**Returns**

`setText()`는 반환값이 없습니다. `getText()`는 레이블이 보관한 문자열의 상수 참조를 반환합니다. [ExButton](ExButton.md#gettext)도 두 함수를 상속합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setAlign`](#setalign) · [`ExRes::ensureDefaultFont`](ExRes.md#ensuredefaultfont) · [예제](#examples)

## setSrc

**Synopsis**

```cpp
#include <exux2.h>

void setSrc(const std::string& v);
const std::string& getSrc() const noexcept;
```

**Arguments**

`v`는 [ExRes::loadImage()](ExRes.md#loadimage)에 등록한 이미지 ID입니다.

**Library**

`libexux` → `libex2`

**Description**

`setSrc()`는 ID를 복사하고 갱신을 요청합니다. 이미지는 그릴 때 현재 리소스 범위에서 찾습니다. 경로를 전달해도 파일을 직접 읽지 않습니다. 일반 레이블에 비어 있지 않은 ID를 지정했는데 이미지가 없으면 대체 표시 위에 텍스트를 그립니다. 빈 ID를 지정하면 텍스트만 남습니다.

**Returns**

`setSrc()`는 반환값이 없습니다. `getSrc()`는 레이블이 보관한 ID의 상수 참조를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setFit`](#setfit) · [`ExRes::image`](ExRes.md#image) · [예제](#examples)

## setFit

**Synopsis**

```cpp
#include <exux2.h>

enum ExFit : int32 { ExFitNone = 0, ExFitStretch, ExFitContain, ExFitCenter };
void setFit(int32 v);
int32 getFit() const noexcept;
```

**Arguments**

`v`는 이미지 크기와 위치를 정하는 `ExFit` 값입니다.

**Library**

`libexux` → `libex2`

**Description**

이미지가 위젯 밖으로 나가면 사각형 경계에서 자릅니다. `radius`는 이미지의 모서리를 둥글게 자르지 않습니다.

| C++ | XML `fit` | 동작 |
| --- | --- | --- |
| `ExFitNone` | `none` | 원본 크기로 왼쪽 위에 놓습니다. |
| `ExFitStretch` | `stretch` | 가로와 세로를 각각 위젯 크기에 맞춥니다. |
| `ExFitContain` | `contain` | 종횡비를 유지하면서 이미지 전체가 들어오도록 크기를 바꾸고 가운데 놓습니다. 기본값입니다. |
| `ExFitCenter` | `center` | 원본 크기로 가운데 놓습니다. |

**Returns**

`getFit()`은 현재 배치 방식을 반환합니다. `setFit()`은 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setSrc`](#setsrc) · [`setAlign`](#setalign) · [예제](#examples)

## setAlign

**Synopsis**

```cpp
#include <exux2.h>

enum ExHAlign : int32 { ExAlignLeft = 0, ExAlignCenter, ExAlignRight };
enum ExVAlign : int32 { ExAlignTop = 0, ExAlignMiddle, ExAlignBottom };
void setAlign(int32 v);
int32 getAlign() const noexcept;
void setVAlign(int32 v);
int32 getVAlign() const noexcept;
```

**Arguments**

`setAlign()`의 `v`는 가로 정렬 값이고 `setVAlign()`의 `v`는 세로 정렬 값입니다.

**Library**

`libexux` → `libex2`

**Description**

기본 정렬은 가로 `ExAlignLeft`, 세로 `ExAlignMiddle`입니다. 텍스트의 좌우 여백은 테두리 두께에 4픽셀을 더한 값입니다. 가로 가운데 정렬에서는 테두리 두께만큼만 여백을 둡니다. 텍스트 정렬을 바꿔도 이미지의 위치는 그대로입니다.

**Returns**

조회 함수는 현재 정렬 값을 반환합니다. 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setText`](#settext) · [`setFit`](#setfit) · [예제](#examples)

## setWrap

**Synopsis**

```cpp
#include <exux2.h>

void setWrap(bool v);
bool getWrap() const noexcept;
```

**Arguments**

`v`가 `true`이면 여러 줄로 표시합니다. 기본값은 `false`입니다.

**Library**

`libexux` → `libex2`

**Description**

`setWrap(true)`를 호출하거나 XML에서 `<Label wrap="true">`를 지정하면 [ExTextLayout::Block](ExTextLayout.md)이 문구를 레이블의 안쪽 너비에 맞춰 배치합니다. 명시적인 개행을 유지하며 공백 뒤에서 우선 줄을 바꿉니다. 한 줄보다 긴 단어는 글자 경계에서 나눕니다.

`setAlign()`은 각 줄의 가로 위치를, `setVAlign()`은 전체 문단의 세로 위치를 정합니다. 레이블의 크기는 그대로 두고 영역 밖의 문구는 잘라냅니다. 색상이나 위치만 바뀌면 배치 결과를 재사용합니다. `setWrap(false)`를 호출하면 한 줄 표시로 돌아갑니다.

**Returns**

`setWrap()`은 반환값이 없습니다. `getWrap()`은 여러 줄 표시가 켜져 있으면 `true`를 반환합니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`setText`](#settext) · [`setAlign`](#setalign) · [예제](#examples)

## Examples

GUI 스레드에서 부모 위젯의 리소스 범위에 `"camera"` 이미지와 기본 글꼴을 준비한 뒤 아래 함수를 호출합니다.

```cpp
#include <exux2.h>

ExLabel* addCaption(ExWidget& parent) {
    auto* label = ExLabel::create(&parent);
    label->setGeometry(10, 10, 160, 80);
    label->setSrc("camera");
    label->setFit(ExFitContain);
    label->setWrap(true);
    label->setText("Camera 03\nOnline");
    label->setAlign(ExAlignCenter);
    label->setVAlign(ExAlignBottom);
    return label;
}
```

정사각형 이미지라면 80×80픽셀로 가운데에 놓이고 아래쪽 가운데에 `Camera 03`과 `Online`이 두 줄로 표시됩니다. `label->setSrc("")`를 호출하면 이미지만 사라집니다.
