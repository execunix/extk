# ExListView 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExListView.md)

`ExListView`는 행 선택과 스크롤을 처리합니다. 스크롤할 때는 화면에 보이는 행을 표시하는 위젯을 재사용합니다.

[libex2/exux/exlistview.h](../../../../libex2/exux/exlistview.h) · [libex2/exux/exlistview.cpp](../../../../libex2/exux/exlistview.cpp)

기반 클래스는 [ExWidget](ExWidget.md)입니다.

EXGL로 각 행을 그릴 때 [`getItemText()`](#getitemtext)로 문구를 읽습니다. [XML 화면을 PNG로 저장](../app/extkbldr.md#카메라-선택과-배치-도구-확인)할 때는 문서의 기본 글꼴로 위아래 버튼의 글자와 항목 이름을 그립니다. XML에서 `font`를 지정하면 항목 이름에만 그 글꼴을 적용합니다.

문서 전용 리소스가 없으면 [`ExRes::get().font("")`](ExRes.md#font)에서 기본 글꼴을 찾습니다. 지정한 글꼴이 없으면 기본 글꼴을 찾고, 기본 글꼴도 없으면 EXGL의 글꼴을 사용합니다. 사용할 글꼴이 없으면 행의 배경만 보입니다. [PNG 예제](README.md#examples)처럼 그리기 전에 기본 글꼴을 지정해주세요. [비트맵 팩](../app/appdemo.md#exgl)을 사용한다면 그리기 스레드를 시작하기 전에 `exglLoadFonts()`로 팩을 읽고 `exglHasGlyphs()`로 필요한 글자가 모두 있는지 확인합니다.

[`CbSelect`](#cbselect) · [`init`](#init) · [`setModel`](#setmodel) · [`setItems`](#setitems) · [`refresh`](#refresh) · [`clearRowCache`](#clearrowcache) · [`getCount`](#getcount) · [`getItemText`](#getitemtext) · [`maxOffset`](#maxoffset) · [`getOffset`](#getoffset) · [`setOffset`](#setoffset) · [`scrollBy`](#scrollby) · [`getSelect`](#getselect) · [`setSelect`](#setselect) · [`moveSelect`](#moveselect) · [`onKeyDown`](#onkeydown) · [`ExXmlListView`](#exxmllistview)

## CbSelect

리스트뷰의 선택 변경을 알리는 콜백 유형을 정의합니다.

**Synopsis**

```cpp
#include <exux2.h>

static constexpr uint32 CbSelect = Ex_CbUser + 0x21U;
```

**Library**

`libexux` → `libex2`

**Description**

리스트뷰에 `CbSelect` 리스너를 등록합니다. `setSelect()` 또는 `refresh()`로 선택이 바뀌면 오프셋을 조정한 뒤 동기적으로 호출합니다. `ExCbInfo::subtype`에는 선택 인덱스를 `uint32`로 변환한 값이 들어갑니다. 선택 해제는 `getSelect() == -1`로 판별할 수 있습니다. `setItems()`나 `setModel()`이 선택을 초기화할 때는 알리지 않습니다.

**Value**

콜백 유형을 나타내는 `uint32` 상수이며 값은 `Ex_CbUser + 0x21U`입니다.

**Classification**

이벤트 상수.

**See also**

[`ExListView::getSelect`](ExListView.md#getselect) · [`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::refresh`](ExListView.md#refresh) · [예제](#examples)

## init

리스트뷰와 재사용할 행 및 스크롤바를 초기화합니다.

**Synopsis**

```cpp
#include <exux2.h>

uint32 init(ExWidget* parent, const char* name = "ExListView", int32 visibleRows = 7);
```

**Arguments**

- `parent` — 리스트뷰를 연결할 부모 위젯입니다. `nullptr`이면 부모 없이 초기화합니다.
- `name` — 리스트뷰에 복사할 이름입니다. 기본값은 `"ExListView"`이며 `nullptr`이면 객체 주소를 씁니다.
- `visibleRows` — 한 화면에서 재사용할 행 위젯 수입니다. 기본값은 `7`이며 `1`보다 작으면 `1`로 맞춥니다.

**Library**

`libexux` → `libex2`

**Description**

지정한 수의 행 위젯과 트랙, 위아래 버튼을 만들고 입력과 배치 리스너를 등록합니다. 부모의 배치 단계에서 `layout()`으로 리스트뷰 크기를 지정합니다. `destroy()` 후 같은 객체를 다시 초기화해도 이전 모델이나 배열, 선택과 오프셋이 남습니다. 이전 데이터의 수명이 끝나기 전에 `setModel(nullptr)`로 연결을 끊고 재초기화한 뒤 데이터를 다시 지정합니다.

XML의 `<ListView>`는 [`ExXmlListView`](#exxmllistview)로 생성됩니다. 이 클래스가 항목을 보관하며, `view()`로 내부 `ExListView`에 접근할 수 있습니다.
`font`, `fontSize`, `fg` 중 명시한 속성만 행의 글자에 적용합니다. 속성을 지우면 각각 기본 글꼴, 14px, 흰색으로 돌아갑니다. 스크롤 버튼과 트랙의 모양은 바뀌지 않습니다.

[독립 화면](ExRes.md#makeisolated)에 붙이면 초기화 시점의 리소스 범위를 보관합니다. 내부 행과 스크롤 버튼도 이 화면의 기본 글꼴을 사용합니다. 글꼴 크기를 명시하지 않으면 글자의 기준선은 행의 세로 중앙에서 5픽셀 아래이고, 글꼴 크기를 양수로 설정하면 글꼴 메트릭으로 가운데를 맞춥니다.

**Returns**

성공하면 `0`을 반환합니다. 이미 초기화한 객체이거나 이름 저장, 자식 위젯 초기화 또는 리스너 등록에 실패하면 `1`을 반환합니다. 새로 만들던 자식은 부모에서 분리합니다. 같은 객체를 다시 초기화하려면 먼저 `destroy()`를 호출합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [`ExListView::setItems`](ExListView.md#setitems) · [`ExListView::onKeyDown`](ExListView.md#onkeydown) · [ExXmlListView](../../../../libex2/exux/exxmllistview.h) · [extkbldr 사용법](../app/extkbldr.md#description) · [예제](#examples)

## setModel

리스트뷰에 행 수와 문자열을 제공할 모델을 연결합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setModel(const ExListModel* model);
```

**Arguments**

- `model` — 호출자가 소유한 모델입니다. 연결 중에는 모델을 유지합니다. `nullptr`이면 리스트뷰를 비웁니다.

**Library**

`libexux` → `libex2`

**Description**

기존 모델이나 문자열 배열을 교체하고 오프셋을 `0`, 선택을 `-1`로 초기화한 뒤 `refresh()`를 호출합니다. 같은 모델을 다시 지정해도 선택이 초기화되며 `CbSelect`는 발생하지 않습니다. 선택을 유지하면서 내용을 바꾸려면 모델을 수정한 뒤 `refresh()`를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListModel::rowCount`](ExListModel.md#rowcount) · [`ExListModel::text`](ExListModel.md#text) · [`ExListView::refresh`](ExListView.md#refresh) · [`ExListView::setItems`](ExListView.md#setitems) · [예제](#examples)

## setItems

문자열 포인터 배열을 리스트뷰의 데이터 원본으로 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setItems(const char* const* items, int32 count);
```

**Arguments**

- `items` — 호출자가 소유한 문자열 포인터 배열입니다. 연결되어 있는 동안 배열과 문자열을 유효하게 유지합니다. `nullptr`이면 리스트뷰를 비웁니다.
- `count` — 배열에서 읽을 수 있는 항목 수입니다. 음수는 `0`으로 처리합니다.

**Library**

`libexux` → `libex2`

**Description**

기존 모델과의 연결을 끊고 배열 포인터와 항목 수를 보관합니다. 문자열을 복사하지 않습니다. 오프셋을 `0`, 선택을 `-1`로 초기화하고 다시 그리기를 요청합니다. 이때 `CbSelect`는 발생하지 않습니다. 배열 길이가 바뀌면 새 길이로 다시 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [`ExListView::refresh`](ExListView.md#refresh) · [예제](#examples)

## refresh

변경된 데이터를 리스트뷰의 행과 스크롤바에 반영합니다.

**Synopsis**

```cpp
#include <exux2.h>

void refresh();
```

**Library**

`libexux` → `libex2`

**Description**

모델이 있으면 `rowCount()`를 다시 읽고, 문자열 배열을 쓰면 `setItems()`에 넘긴 개수를 유지합니다. 행이 줄면 선택과 오프셋을 유효한 범위로 조정합니다. 리스트뷰가 비면 선택 인덱스를 `-1`로 설정합니다. 다시 그리기를 요청하고 선택 인덱스가 달라진 경우에만 `CbSelect`를 보냅니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [`ExListView::setItems`](ExListView.md#setitems) · [`ExListView::CbSelect`](ExListView.md#cbselect) · [예제](#examples)

## clearRowCache

**Synopsis**

```cpp
#include <exux2.h>

// protected
virtual void clearRowCache() noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

`init()`, [`setItems()`](#setitems), [`refresh()`](#refresh)는 저장한 행의 글자 배치를 비웁니다. [`setModel()`](#setmodel)도 `refresh()`를 호출합니다. 행 그리기를 직접 구현하고 별도로 배치를 보관하는 파생 클래스는 이 함수를 재정의해 자체 캐시를 비울 수 있습니다.

기본 구현은 화면에 표시할 행 수와 전체 항목 수 중 작은 값만큼 배치를 보관할 수 있습니다. 스크롤하면 데이터 인덱스로 저장 위치를 찾습니다. 문구, 글꼴, 크기와 글꼴 등록 상태가 같으면 배치를 재사용합니다. UTF-8로 4,096바이트가 넘는 문구는 매번 배치합니다. 이 크기는 캐시에만 적용되며 긴 문구도 전체를 배치합니다.

**Returns**

반환값이 없습니다.

**Classification**

`protected` 가상 함수입니다. GUI 스레드에서 사용합니다.

**See also**

[`refresh`](#refresh) · [`appdemo2`의 행 그리기](../../../../appdemo2/src/view/wgtlist.cpp) · [예제](#examples)

## getCount

리스트뷰에 저장된 전체 항목 수를 조회합니다.

**Synopsis**

```cpp
#include <exux2.h>

int32 getCount() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

화면 밖의 항목까지 포함합니다. 호출할 때마다 모델을 조회하지 않으므로 모델의 행 수를 바꾼 뒤에는 먼저 `refresh()`를 호출합니다.

**Returns**

마지막으로 반영된 전체 항목 수를 반환합니다. 리스트뷰가 비어 있으면 `0`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListModel::rowCount`](ExListModel.md#rowcount) · [`ExListView::refresh`](ExListView.md#refresh) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [예제](#examples)

## getItemText

전체 항목 중 지정한 인덱스에 있는 문자열을 읽습니다.

**Synopsis**

```cpp
#include <exux2.h>

const char* getItemText(int32 index) const;
```

**Arguments**

- `index` — 전체 데이터에서 `0`부터 `getCount() - 1`까지의 항목 인덱스입니다.

**Library**

`libexux` → `libex2`

**Description**

모델이 연결되어 있으면 `text(index)`를 호출하고, 문자열 배열을 쓰면 `items[index]`를 읽습니다. 반환된 문자열의 수명은 데이터 제공자가 관리합니다. 데이터 변경 후에도 사용할 문자열은 미리 복사합니다.

**Returns**

`index` 항목의 문자열 포인터를 반환합니다. 인덱스가 범위를 벗어나거나 데이터가 `nullptr`이면 `nullptr`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListModel::text`](ExListModel.md#text) · [`ExListView::getCount`](ExListView.md#getcount) · [`ExListView::getOffset`](ExListView.md#getoffset) · [예제](#examples)

## maxOffset

스크롤할 수 있는 최대 오프셋을 구합니다.

**Synopsis**

```cpp
#include <exux2.h>

int32 maxOffset() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

초기화할 때 지정한 가시 행 수를 기준으로 계산합니다. 전체 항목이 한 화면에 들어가면 스크롤할 수 있는 거리는 `0`입니다.

**Returns**

전체 항목 수에서 가시 행 수를 뺀 값과 `0` 중 큰 값을 행 단위로 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::getCount`](ExListView.md#getcount) · [`ExListView::getOffset`](ExListView.md#getoffset) · [`ExListView::setOffset`](ExListView.md#setoffset) · [예제](#examples)

## getOffset

현재 맨 위에 표시하는 항목의 인덱스를 읽습니다.

**Synopsis**

```cpp
#include <exux2.h>

int32 getOffset() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

리스트뷰의 스크롤 위치는 첫 항목부터 센 행 수입니다. 화면 맨 위의 행을 `0`으로 두면 화면의 `i`번째 행에 대응하는 데이터 인덱스는 `getOffset() + i`입니다.

**Returns**

`0`부터 `maxOffset()`까지의 현재 오프셋을 반환합니다. 리스트뷰가 비어 있으면 `0`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setOffset`](ExListView.md#setoffset) · [`ExListView::maxOffset`](ExListView.md#maxoffset) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [예제](#examples)

## setOffset

리스트뷰 맨 위에 표시할 항목을 지정합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setOffset(int32 off);
```

**Arguments**

- `off` — 전체 데이터에서 맨 위에 표시할 항목의 인덱스입니다. `0`부터 `maxOffset()`까지로 제한합니다.

**Library**

`libexux` → `libex2`

**Description**

오프셋이 달라지면 각 행과 트랙의 갱신을 요청합니다. 선택 인덱스는 유지하므로 선택한 항목이 화면 밖으로 나갈 수 있습니다. `CbSelect`는 발생하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::getOffset`](ExListView.md#getoffset) · [`ExListView::maxOffset`](ExListView.md#maxoffset) · [`ExListView::scrollBy`](ExListView.md#scrollby) · [예제](#examples)

## scrollBy

현재 위치에서 지정한 행 수만큼 스크롤합니다.

**Synopsis**

```cpp
#include <exux2.h>

void scrollBy(int32 delta);
```

**Arguments**

- `delta` — 이동할 행 수입니다. 양수이면 뒤쪽 항목으로, 음수이면 앞쪽 항목으로 이동합니다.

**Library**

`libexux` → `libex2`

**Description**

현재 오프셋에 이동량을 더해 `0`부터 `maxOffset()`까지로 제한하고 `setOffset()`을 호출합니다. 스크롤만 하므로 선택은 유지됩니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setOffset`](ExListView.md#setoffset) · [`ExListView::moveSelect`](ExListView.md#moveselect) · [예제](#examples)

## getSelect

현재 선택한 항목의 인덱스를 읽습니다.

**Synopsis**

```cpp
#include <exux2.h>

int32 getSelect() const noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

선택은 전체 데이터의 인덱스로 관리합니다. 스크롤로 선택한 항목이 화면 밖으로 나가도 같은 인덱스를 유지합니다.

**Returns**

선택한 항목의 `0`부터 시작하는 인덱스를 반환합니다. 선택한 항목이 없으면 `-1`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::moveSelect`](ExListView.md#moveselect) · [`ExListView::CbSelect`](ExListView.md#cbselect) · [예제](#examples)

## setSelect

항목을 선택하고 그 행이 보이도록 스크롤합니다.

**Synopsis**

```cpp
#include <exux2.h>

void setSelect(int32 index);
```

**Arguments**

- `index` — 전체 항목을 기준으로 한 선택 인덱스입니다. 항목이 있으면 `0`부터 `getCount() - 1`까지로 제한합니다.

**Library**

`libexux` → `libex2`

**Description**

리스트뷰에 항목이 있을 때 `-1`을 넘기면 첫 항목을 선택합니다. 항목이 없으면 선택 인덱스는 `-1`입니다. 같은 인덱스를 다시 지정해도 그 항목이 가시 범위를 벗어나 있으면 스크롤합니다. 선택이 실제로 바뀌면 오프셋 조정 후 `CbSelect`를 보냅니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::getSelect`](ExListView.md#getselect) · [`ExListView::moveSelect`](ExListView.md#moveselect) · [`ExListView::CbSelect`](ExListView.md#cbselect) · [예제](#examples)

## moveSelect

현재 선택에서 지정한 행 수만큼 선택을 옮깁니다.

**Synopsis**

```cpp
#include <exux2.h>

void moveSelect(int32 delta);
```

**Arguments**

- `delta` — 선택을 이동할 행 수입니다. 양수이면 뒤쪽으로, 음수이면 앞쪽으로 이동합니다.

**Library**

`libexux` → `libex2`

**Description**

리스트뷰가 비어 있으면 아무 동작도 하지 않습니다. 선택이 없으면 이동량과 관계없이 현재 화면 맨 위 항목을 선택합니다. 이미 선택한 항목이 있으면 양 끝을 넘지 않도록 이동한 뒤 `setSelect()`로 선택을 적용합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::getOffset`](ExListView.md#getoffset) · [`ExListView::scrollBy`](ExListView.md#scrollby) · [예제](#examples)

## onKeyDown

탐색 키로 리스트뷰의 선택을 옮깁니다.

**Synopsis**

```cpp
#include <exux2.h>

uint32 onKeyDown(uint32 key);
```

**Arguments**

- `key` — 키 누름 메시지의 가상 키 코드입니다.

**Library**

`libexux` → `libex2`

**Description**

`ExWindow`나 팝업의 키 처리기에서 호출합니다. `VK_UP`과 `VK_DOWN`은 한 행씩, `VK_PRIOR`와 `VK_NEXT`는 가시 행 수만큼 `moveSelect()`로 이동합니다. 선택이 없을 때 이 네 키를 누르면 현재 화면 맨 위 항목이 선택됩니다. `VK_HOME`과 `VK_END`는 각각 첫 항목과 마지막 항목을 선택합니다.

**Returns**

지원하는 탐색 키이면 리스트뷰가 비어 있어도 `Ex_Break`를 반환합니다. 다른 키이면 `Ex_Continue`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::moveSelect`](ExListView.md#moveselect) · [`ExListView::setSelect`](ExListView.md#setselect) · [`ExListView::getSelect`](ExListView.md#getselect) · [예제](#examples)

## ExXmlListView

**Synopsis**

```cpp
#include <exux2.h>

static ExXmlListView* create(ExWidget* parent);
const std::string& getItems() const noexcept;
void setItems(const std::string& v);
int32 getSelected() const noexcept;
void setSelected(int32 v);
ExListView& view() noexcept;
const ExListView& view() const noexcept;
void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`parent`는 부모 위젯입니다. `setItems()`의 `v`는 세로줄로 항목을 나눈 문자열이고 `setSelected()`의 `v`는 0부터 세는 인덱스입니다. `x`, `y`, `w`, `h`는 부모 기준 위치와 크기입니다.

**Library**

`libexux` → `libex2`

**Description**

XML의 `<ListView>`에는 [ExXmlListView](../../../../libex2/exux/exxmllistview.h)를 사용합니다. [ExListView::setItems()](#setitems)가 배열을 빌려 쓰는 것과 달리 `ExXmlListView`는 문자열과 각 행을 보관합니다. `"A||C"`는 가운데가 빈 세 항목이며 빈 문자열은 항목이 0개입니다. `setGeometry()`로 크기를 바꾸면 내부 리스트뷰도 같은 크기로 배치합니다.

`setSelected(-1)`은 선택을 해제합니다. 항목이 있는 내부 리스트뷰에 `view().setSelect(-1)`을 호출하면 첫 행이 선택됩니다. 항목을 넣기 전에 `setSelected(2)`를 호출하면 요청을 저장하고 `setItems()`에서 항목 수에 맞춰 적용합니다.

[어댑터](../../../../libex2/exux/exxmllistview.cpp)는 속성 설정으로 [ExEvent::Change](ExBasic.md#exevent)를 보내지 않습니다. 사용자가 다른 행을 선택하면 `onChange`에 새 인덱스를 전달합니다. Tab으로 이동할 때는 내부 행과 버튼을 합쳐 포커스 대상 하나로 취급합니다.

**Returns**

`create()`는 새 위젯을 반환하고 초기화에 실패하면 `nullptr`을 반환합니다. `getItems()`는 원문 문자열의 상수 참조, `getSelected()`는 현재 인덱스 또는 `-1`, `view()`는 내부 리스트뷰의 참조를 반환합니다. 읽기 전용 객체에서는 `const ExListView&`를 받습니다. 설정 함수는 반환값이 없습니다.

**Classification**

공용 위젯. GUI 스레드에서 사용합니다.

**See also**

[`ExXmlListView`](ExXmlListView.md) · [`ExListView::setSelect`](#setselect) · [`ExBasic::setFont`](ExBasic.md#setfont) · [`ExListModel`](ExListModel.md) · [예제](#examples)

## Examples

![End 키로 Jeju를 선택하면 오프셋은 2가 됩니다. 위로 스크롤해도 선택 인덱스 4는 유지됩니다.](img/ExListView.svg)

도시 5개를 행 위젯 3개로 표시합니다. `setup()`이 처음 선택한 도시를 출력합니다. 리스트뷰가 활성화된 동안 `ExWindow`의 키 처리기에서 `onKeyDown()`으로 탐색 키를 전달합니다.

```cpp
#include <exux2.h>
#include <cassert>
#include <cstdio>
#include <iterator>

struct CityList : ExListView {
    bool setup(ExWidget& parent, ExRect bounds) {
        // 목록이 배열을 복사하지 않으므로 함수가 끝나도 배열을 유지합니다.
        static const char* const cities[] = {"Seoul", "Busan", "Daegu", "Gwangju", "Jeju"};
        if (init(&parent, "cities", 3) != 0U) return false;
        layout(bounds);
        setItems(cities, static_cast<int32>(std::size(cities)));
        if (!link(this, &CityList::onSelection, CbSelect).linked()) {
            destroy();
            return false;
        }
        setSelect(0);
        return true;
    }

    uint32 onSelection(ExWidget*, ExCbInfo*) {
        if (const char* city = getItemText(getSelect())) {
            std::puts(city);
        }
        return Ex_Continue;
    }
};

void checkNavigation(CityList& list) {
    list.onKeyDown(VK_END);
    assert(list.getSelect() == 4 && list.getOffset() == 2);
    list.scrollBy(-2);
    assert(list.getSelect() == 4 && list.getOffset() == 0);
    list.onKeyDown(VK_END);
    assert(list.getOffset() == 2);
}
```

`setup()`이 `true`를 반환한 직후 `checkNavigation()`을 실행하면 `Seoul` 다음에 `Jeju`가 한 번 출력됩니다. `scrollBy()`는 선택을 유지하므로 화면만 처음으로 돌아갑니다. 두 번째 End는 같은 선택을 화면에 다시 표시하고 `CbSelect`를 보내지 않습니다.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exlistview-클래스) · [API 색인](README.md)
