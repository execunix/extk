# EtListView API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/EtListView.md)

리스트뷰에서 행 선택과 스크롤을 처리합니다. 스크롤할 때 화면에 보이는 행의 위젯을 재사용합니다.

[libextk/etlistview.h](../../../../libextk/etlistview.h) · [libextk/etlistview.cpp](../../../../libextk/etlistview.cpp)

기반 클래스는 [ExWidget](ExWidget.md)입니다.

Cairo 기본 스킨은 화면에 표시하는 행 수만큼 글리프 배치를 보관합니다. 한 행을 스크롤하면 새로 보이는 행의 슬롯을 교체합니다. UTF-8 문구나 글꼴 설정이 바뀌면 다시 배치합니다. 256바이트가 넘는 문구의 배치는 보관하지 않습니다. EXGL 구성에서는 루프에 들어가기 전에 `exglLoadFonts()`로 고정 문구의 비트맵 팩을 읽습니다.

[`CbSelect`](#cbselect) · [`init`](#init) · [`setModel`](#setmodel) · [`setItems`](#setitems) · [`refresh`](#refresh) · [`getCount`](#getcount) · [`getItemText`](#getitemtext) · [`maxOffset`](#maxoffset) · [`getOffset`](#getoffset) · [`setOffset`](#setoffset) · [`scrollBy`](#scrollby) · [`getSelect`](#getselect) · [`setSelect`](#setselect) · [`moveSelect`](#moveselect) · [`onKeyDown`](#onkeydown)

## CbSelect

리스트뷰의 선택 변경을 알리는 콜백 유형을 정의합니다.

**Synopsis**

```cpp
#include <extk.h>

static constexpr uint32 CbSelect = Ex_CbUser + 0x21U;
```

**Library**

`libextk` → `libex2`

**Description**

리스트뷰에 `CbSelect` 리스너를 등록합니다. `setSelect()` 또는 `refresh()`로 선택이 바뀌면 오프셋을 조정한 뒤 동기적으로 호출합니다. `ExCbInfo::subtype`에는 선택 인덱스를 `uint32`로 변환한 값이 들어갑니다. 선택 해제는 `getSelect() == -1`로 판별할 수 있습니다. `setItems()`나 `setModel()`이 선택을 초기화할 때는 알리지 않습니다.

**Value**

콜백 유형을 나타내는 `uint32` 상수이며 값은 `Ex_CbUser + 0x21U`입니다.

**Classification**

이벤트 상수.

**See also**

[`EtListView::getSelect`](EtListView.md#getselect) · [`EtListView::setSelect`](EtListView.md#setselect) · [`EtListView::refresh`](EtListView.md#refresh) · [예제](#examples)

## init

리스트뷰와 재사용할 행 및 스크롤바를 초기화합니다.

**Synopsis**

```cpp
#include <extk.h>

void init(ExWidget* parent, const char* name = "EtListView", int32 visibleRows = 7);
```

**Arguments**

- `parent` — 리스트뷰를 연결할 부모 위젯입니다. `nullptr`이면 부모 없이 초기화합니다.
- `name` — 리스트뷰에 복사할 이름입니다. 기본값은 `"EtListView"`이며 `nullptr`이면 객체 주소를 씁니다.
- `visibleRows` — 한 화면에서 재사용할 행 위젯 수입니다. 기본값은 `7`이며 `1`보다 작으면 `1`로 맞춥니다.

**Library**

`libextk` → `libex2`

**Description**

지정한 수의 행 위젯과 트랙, 위아래 버튼을 만들고 입력과 배치 리스너를 등록합니다. 부모의 배치 단계에서 `layout()`으로 리스트뷰 크기를 지정합니다. `destroy()` 후 같은 객체를 다시 초기화해도 이전 모델이나 배열, 선택과 오프셋이 남습니다. 이전 데이터의 수명이 끝나기 전에 `setModel(nullptr)`로 연결을 끊고 재초기화한 뒤 데이터를 다시 지정합니다.

XML의 `<ListView>`는 `EtXmlListView`로 생성됩니다. 이 클래스가 항목을 보관하며, `view()`로 내부 `EtListView`에 접근할 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::setModel`](EtListView.md#setmodel) · [`EtListView::setItems`](EtListView.md#setitems) · [`EtListView::onKeyDown`](EtListView.md#onkeydown) · [EtXmlListView](../../../../libextk/etxmllistview.h) · [extkbldr 사용법](../app/extkbldr.md#description) · [예제](#examples)

## setModel

리스트뷰에 행 수와 문자열을 제공할 모델을 연결합니다.

**Synopsis**

```cpp
#include <extk.h>

void setModel(const EtListModel* model);
```

**Arguments**

- `model` — 호출자가 소유한 모델입니다. 연결 중에는 모델을 유지합니다. `nullptr`이면 리스트뷰를 비웁니다.

**Library**

`libextk` → `libex2`

**Description**

기존 모델이나 문자열 배열을 교체하고 오프셋을 `0`, 선택을 `-1`로 초기화한 뒤 `refresh()`를 호출합니다. 같은 모델을 다시 지정해도 선택이 초기화되며 `CbSelect`는 발생하지 않습니다. 선택을 유지하면서 내용을 바꾸려면 모델을 수정한 뒤 `refresh()`를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListModel::rowCount`](EtListModel.md#rowcount) · [`EtListModel::text`](EtListModel.md#text) · [`EtListView::refresh`](EtListView.md#refresh) · [`EtListView::setItems`](EtListView.md#setitems) · [예제](#examples)

## setItems

문자열 포인터 배열을 리스트뷰의 데이터 원본으로 지정합니다.

**Synopsis**

```cpp
#include <extk.h>

void setItems(const char* const* items, int32 count);
```

**Arguments**

- `items` — 호출자가 소유한 문자열 포인터 배열입니다. 연결되어 있는 동안 배열과 문자열을 유효하게 유지합니다. `nullptr`이면 리스트뷰를 비웁니다.
- `count` — 배열에서 읽을 수 있는 항목 수입니다. 음수는 `0`으로 처리합니다.

**Library**

`libextk` → `libex2`

**Description**

기존 모델과의 연결을 끊고 배열 포인터와 항목 수를 보관합니다. 문자열을 복사하지 않습니다. 오프셋을 `0`, 선택을 `-1`로 초기화하고 다시 그리기를 요청합니다. 이때 `CbSelect`는 발생하지 않습니다. 배열 길이가 바뀌면 새 길이로 다시 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::setModel`](EtListView.md#setmodel) · [`EtListView::getItemText`](EtListView.md#getitemtext) · [`EtListView::refresh`](EtListView.md#refresh) · [예제](#examples)

## refresh

변경된 데이터를 리스트뷰의 행과 스크롤바에 반영합니다.

**Synopsis**

```cpp
#include <extk.h>

void refresh();
```

**Library**

`libextk` → `libex2`

**Description**

모델이 있으면 `rowCount()`를 다시 읽고, 문자열 배열을 쓰면 `setItems()`에 넘긴 개수를 유지합니다. 행이 줄면 선택과 오프셋을 유효한 범위로 조정합니다. 목록이 비면 선택은 `-1`이 됩니다. 다시 그리기를 요청하고 선택 인덱스가 달라진 경우에만 `CbSelect`를 보냅니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::setModel`](EtListView.md#setmodel) · [`EtListView::setItems`](EtListView.md#setitems) · [`EtListView::CbSelect`](EtListView.md#cbselect) · [예제](#examples)

## getCount

리스트뷰에 저장된 전체 항목 수를 조회합니다.

**Synopsis**

```cpp
#include <extk.h>

int32 getCount() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

화면 밖의 항목까지 포함합니다. 호출할 때마다 모델을 조회하지 않으므로 모델의 행 수를 바꾼 뒤에는 먼저 `refresh()`를 호출합니다.

**Returns**

마지막으로 반영된 전체 항목 수를 반환합니다. 빈 목록이면 `0`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListModel::rowCount`](EtListModel.md#rowcount) · [`EtListView::refresh`](EtListView.md#refresh) · [`EtListView::getItemText`](EtListView.md#getitemtext) · [예제](#examples)

## getItemText

전체 목록의 지정한 항목에서 문자열을 읽습니다.

**Synopsis**

```cpp
#include <extk.h>

const char* getItemText(int32 index) const;
```

**Arguments**

- `index` — 전체 데이터에서 `0`부터 `getCount() - 1`까지의 항목 인덱스입니다.

**Library**

`libextk` → `libex2`

**Description**

모델이 연결되어 있으면 `text(index)`를 호출하고, 문자열 배열을 쓰면 `items[index]`를 읽습니다. 반환된 문자열의 수명은 데이터 제공자가 관리합니다. 데이터 변경 후에도 사용할 문자열은 미리 복사합니다.

**Returns**

`index` 항목의 문자열 포인터를 반환합니다. 인덱스가 범위를 벗어나거나 데이터가 `nullptr`이면 `nullptr`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListModel::text`](EtListModel.md#text) · [`EtListView::getCount`](EtListView.md#getcount) · [`EtListView::getOffset`](EtListView.md#getoffset) · [예제](#examples)

## maxOffset

스크롤할 수 있는 최대 오프셋을 구합니다.

**Synopsis**

```cpp
#include <extk.h>

int32 maxOffset() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

초기화할 때 지정한 가시 행 수를 기준으로 계산합니다. 전체 항목이 한 화면에 들어가면 스크롤할 수 있는 거리는 `0`입니다.

**Returns**

전체 항목 수에서 가시 행 수를 뺀 값과 `0` 중 큰 값을 행 단위로 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::getCount`](EtListView.md#getcount) · [`EtListView::getOffset`](EtListView.md#getoffset) · [`EtListView::setOffset`](EtListView.md#setoffset) · [예제](#examples)

## getOffset

현재 맨 위에 표시하는 항목의 인덱스를 읽습니다.

**Synopsis**

```cpp
#include <extk.h>

int32 getOffset() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

스크롤 위치는 전체 목록을 기준으로 행 단위로 관리합니다. 맨 위 행을 `0`으로 두면 화면의 `i`번째 행에 대응하는 데이터 인덱스는 `getOffset() + i`입니다.

**Returns**

`0`부터 `maxOffset()`까지의 현재 오프셋을 반환합니다. 빈 목록이면 `0`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::setOffset`](EtListView.md#setoffset) · [`EtListView::maxOffset`](EtListView.md#maxoffset) · [`EtListView::getItemText`](EtListView.md#getitemtext) · [예제](#examples)

## setOffset

리스트뷰 맨 위에 표시할 항목을 지정합니다.

**Synopsis**

```cpp
#include <extk.h>

void setOffset(int32 off);
```

**Arguments**

- `off` — 전체 데이터에서 맨 위에 표시할 항목의 인덱스입니다. `0`부터 `maxOffset()`까지로 제한합니다.

**Library**

`libextk` → `libex2`

**Description**

오프셋이 달라지면 각 행과 트랙의 갱신을 요청합니다. 선택 인덱스는 유지하므로 선택한 항목이 화면 밖으로 나갈 수 있습니다. `CbSelect`는 발생하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::getOffset`](EtListView.md#getoffset) · [`EtListView::maxOffset`](EtListView.md#maxoffset) · [`EtListView::scrollBy`](EtListView.md#scrollby) · [예제](#examples)

## scrollBy

현재 위치에서 지정한 행 수만큼 스크롤합니다.

**Synopsis**

```cpp
#include <extk.h>

void scrollBy(int32 delta);
```

**Arguments**

- `delta` — 이동할 행 수입니다. 양수이면 뒤쪽 항목으로, 음수이면 앞쪽 항목으로 이동합니다.

**Library**

`libextk` → `libex2`

**Description**

현재 오프셋에 이동량을 더해 `0`부터 `maxOffset()`까지로 제한하고 `setOffset()`을 호출합니다. 스크롤만 하므로 선택은 유지됩니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::setOffset`](EtListView.md#setoffset) · [`EtListView::moveSelect`](EtListView.md#moveselect) · [예제](#examples)

## getSelect

현재 선택한 항목의 인덱스를 읽습니다.

**Synopsis**

```cpp
#include <extk.h>

int32 getSelect() const noexcept;
```

**Library**

`libextk` → `libex2`

**Description**

선택은 전체 데이터의 인덱스로 관리합니다. 스크롤로 선택한 항목이 화면 밖으로 나가도 같은 인덱스를 유지합니다.

**Returns**

선택한 항목의 `0`부터 시작하는 인덱스를 반환합니다. 선택한 항목이 없으면 `-1`을 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::setSelect`](EtListView.md#setselect) · [`EtListView::moveSelect`](EtListView.md#moveselect) · [`EtListView::CbSelect`](EtListView.md#cbselect) · [예제](#examples)

## setSelect

항목을 선택하고 그 행이 보이도록 스크롤합니다.

**Synopsis**

```cpp
#include <extk.h>

void setSelect(int32 index);
```

**Arguments**

- `index` — 선택할 항목의 전체 목록 기준 인덱스입니다. 항목이 있으면 `0`부터 `getCount() - 1`까지로 제한합니다.

**Library**

`libextk` → `libex2`

**Description**

항목이 있는 목록에 `-1`을 넘기면 첫 항목이 선택됩니다. 빈 목록에서는 선택을 `-1`로 둡니다. 같은 인덱스를 다시 지정해도 그 항목이 가시 범위를 벗어나 있으면 스크롤합니다. 선택이 실제로 바뀌면 오프셋 조정 후 `CbSelect`를 보냅니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::getSelect`](EtListView.md#getselect) · [`EtListView::moveSelect`](EtListView.md#moveselect) · [`EtListView::CbSelect`](EtListView.md#cbselect) · [예제](#examples)

## moveSelect

현재 선택에서 지정한 행 수만큼 선택을 옮깁니다.

**Synopsis**

```cpp
#include <extk.h>

void moveSelect(int32 delta);
```

**Arguments**

- `delta` — 선택을 이동할 행 수입니다. 양수이면 뒤쪽으로, 음수이면 앞쪽으로 이동합니다.

**Library**

`libextk` → `libex2`

**Description**

빈 목록에서는 아무 동작도 하지 않습니다. 선택이 없으면 이동량과 관계없이 현재 화면 맨 위 항목을 선택합니다. 이미 선택한 항목이 있으면 양 끝을 넘지 않도록 이동한 뒤 `setSelect()`로 선택을 적용합니다.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::setSelect`](EtListView.md#setselect) · [`EtListView::getOffset`](EtListView.md#getoffset) · [`EtListView::scrollBy`](EtListView.md#scrollby) · [예제](#examples)

## onKeyDown

탐색 키로 리스트뷰의 선택을 옮깁니다.

**Synopsis**

```cpp
#include <extk.h>

uint32 onKeyDown(uint32 key);
```

**Arguments**

- `key` — 키 누름 메시지의 가상 키 코드입니다.

**Library**

`libextk` → `libex2`

**Description**

`ExWindow`나 팝업의 키 처리기에서 호출합니다. `VK_UP`과 `VK_DOWN`은 한 행씩, `VK_PRIOR`와 `VK_NEXT`는 가시 행 수만큼 `moveSelect()`로 이동합니다. 선택이 없을 때 이 네 키를 누르면 현재 화면 맨 위 항목이 선택됩니다. `VK_HOME`과 `VK_END`는 각각 첫 항목과 마지막 항목을 선택합니다.

**Returns**

지원하는 탐색 키이면 빈 목록에서도 `Ex_Break`를 반환합니다. 다른 키이면 `Ex_Continue`를 반환합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`EtListView::moveSelect`](EtListView.md#moveselect) · [`EtListView::setSelect`](EtListView.md#setselect) · [`EtListView::getSelect`](EtListView.md#getselect) · [예제](#examples)

## Examples

![End 키로 Jeju를 선택하면 오프셋은 2가 됩니다. 위로 스크롤해도 선택 인덱스 4는 유지됩니다.](img/EtListView.svg)

도시 5개를 행 위젯 3개로 표시합니다. `setup()`이 처음 선택한 도시를 출력합니다. 리스트뷰가 활성화된 동안 `ExWindow`의 키 처리기에서 `onKeyDown()`으로 탐색 키를 전달합니다.

```cpp
#include <extk.h>
#include <cassert>
#include <cstdio>
#include <iterator>

struct CityList : EtListView {
    void setup(ExWidget& parent, ExRect bounds) {
        // 목록이 배열을 복사하지 않으므로 함수가 끝나도 배열을 유지합니다.
        static const char* const cities[] = {"Seoul", "Busan", "Daegu", "Gwangju", "Jeju"};
        init(&parent, "cities", 3);
        layout(bounds);
        setItems(cities, static_cast<int32>(std::size(cities)));
        link(this, &CityList::onSelection, CbSelect);
        setSelect(0);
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

초기화 직후 `checkNavigation()`을 실행하면 `Seoul` 다음에 `Jeju`가 한 번 출력됩니다. `scrollBy()`는 선택을 유지하므로 화면만 처음으로 돌아갑니다. 두 번째 End는 같은 선택을 화면에 다시 표시하고 `CbSelect`를 보내지 않습니다.

[test.cpp](../../../../libextk/tests/test.cpp) · [페이지 처음](#etlistview-api) · [API 색인](README.md)
