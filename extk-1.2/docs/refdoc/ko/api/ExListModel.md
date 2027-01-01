# ExListModel 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExListModel.md)

리스트뷰가 요청하면 행 수와 각 행의 텍스트를 제공합니다.

[libex2/exux/exlistview.h](../../../../libex2/exux/exlistview.h) · [libex2/exux/exlistview.cpp](../../../../libex2/exux/exlistview.cpp)

[`~ExListModel`](#exlistmodel) · [`rowCount`](#rowcount) · [`text`](#text)

## ~ExListModel

기반 클래스 포인터로 파생 모델을 삭제할 때 파생 클래스의 소멸자도 호출합니다.

**Synopsis**

```cpp
#include <exux2.h>

virtual ~ExListModel() = default;
```

**Library**

`libexux` → `libex2`

**Description**

기본 소멸자는 리스트뷰와 모델의 연결을 자동으로 해제하지 않습니다. 모델을 먼저 소멸시키려면 연결된 리스트뷰마다 `setModel(nullptr)`을 호출하거나 다른 데이터 원본을 지정해주세요.

**Returns**

반환값이 없습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [예제](#examples)

## rowCount

모델이 제공하는 전체 행 수를 구합니다.

**Synopsis**

```cpp
#include <exux2.h>

virtual int32 rowCount() const = 0;
```

**Library**

`libexux` → `libex2`

**Description**

파생 모델에서 구현합니다. 리스트뷰는 모델을 연결하거나 `refresh()`를 호출할 때 행 수를 읽어 저장합니다. 모델의 행 수가 바뀌면 다음 조회나 그리기 전에 연결된 리스트뷰를 갱신해주세요.

**Returns**

전체 행 수를 `0` 이상의 정수로 반환합니다. 리스트뷰는 음수를 `0`으로 처리합니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListModel::text`](ExListModel.md#text) · [`ExListView::getCount`](ExListView.md#getcount) · [`ExListView::refresh`](ExListView.md#refresh) · [예제](#examples)

## text

모델의 지정한 행에 표시할 문자열을 제공합니다.

**Synopsis**

```cpp
#include <exux2.h>

virtual const char* text(int32 row) const = 0;
```

**Arguments**

- `row` — 전체 데이터에서 `0`부터 `rowCount() - 1`까지의 행 인덱스입니다.

**Library**

`libexux` → `libex2`

**Description**

파생 모델에서 구현합니다. 리스트뷰는 행을 그리거나 `getItemText()`를 호출할 때 반환된 문자열을 복사하지 않고 사용합니다. 호출이 끝난 뒤에도 읽을 수 있는 버퍼를 제공해주세요. 임시 문자열의 내부 포인터는 반환하면 안 됩니다.

행 그리기 중에도 `text()`를 호출합니다. 이 함수에서 위젯을 조작하거나 `refresh()`를 호출하지 않습니다. 외부 데이터가 바뀌면 GUI 스레드의 입력 처리기나 타이머에서 모델을 바꾸고 [refresh()](ExListView.md#refresh)를 호출합니다.

**Returns**

널 문자로 끝나는 읽기 전용 문자열의 포인터를 반환합니다. 표시할 문구가 없으면 `nullptr`을 반환할 수 있습니다.

**Classification**

위젯과 화면 처리. GUI 스레드에서 사용합니다.

**See also**

[`ExListModel::rowCount`](ExListModel.md#rowcount) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [예제](#examples)

## Examples

![압력 행을 숨긴 뒤 리스트뷰를 갱신하면 선택이 인덱스 1에서 남은 행의 인덱스 0으로 이동합니다.](img/ExListModel.svg)

온도는 항상 표시하고 기압은 사용자가 켰을 때만 두 번째 행에 표시합니다. `setup()`에서 [리스트뷰 초기화](ExListView.md#init)에 성공해 `true`를 반환한 뒤에만 같은 모델을 갱신합니다.

```cpp
#include <exux2.h>

struct SensorModel : ExListModel {
    bool showPressure = false;

    int32 rowCount() const override { return showPressure ? 2 : 1; }

    const char* text(int32 row) const override {
        if (row == 0) return "Temperature";
        if (row == 1 && showPressure) return "Air pressure";
        return nullptr;
    }
};

// 모델을 목록보다 먼저 선언해 목록이 소멸할 때까지 유지합니다.
struct SensorPanel {
    SensorModel model;
    ExListView list;

    bool setup(ExWidget& parent, ExRect bounds) {
        if (list.init(&parent, "sensors", 2) != 0U) return false;
        list.layout(bounds);
        list.setModel(&model);
        return true;
    }

    void showPressure(bool enabled) {
        model.showPressure = enabled;
        list.refresh();
    }

    void selectPressure() {
        showPressure(true);
        list.setSelect(1);
    }
};
```

`selectPressure()`를 호출하면 행 수가 2가 되고 인덱스 `1`이 선택됩니다. 이어서 `showPressure(false)`를 호출하면 `refresh()`가 선택을 남은 온도 행인 `0`으로 옮깁니다. 모델을 교체해야 할 때만 `setModel()`을 다시 호출합니다.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exlistmodel-클래스) · [API 색인](README.md)
