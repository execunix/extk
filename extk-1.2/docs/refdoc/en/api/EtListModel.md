# EtListModel API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtListModel.md)

An interface that supplies row counts and text to a view on demand.

[libextk/etlistview.h](../../../../libextk/etlistview.h) · [libextk/etlistview.cpp](../../../../libextk/etlistview.cpp)

[`~EtListModel`](#etlistmodel) · [`rowCount`](#rowcount) · [`text`](#text)

## ~EtListModel

Allow destruction of a derived model through a base class pointer.

**Synopsis**

```cpp
#include <et.h>

virtual ~EtListModel() = default;
```

**Library**

`libextk` → `libex2`

**Description**

The default implementation does not locate and detach views that use the model. Before destroying the model, call `setModel(nullptr)` on each view that uses it or replace its data source.

**Returns**

None.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtListView::setModel`](EtListView.md#setmodel) · [Examples](#examples)

## rowCount

Get the total number of rows in the model.

**Synopsis**

```cpp
#include <et.h>

virtual int32 rowCount() const = 0;
```

**Library**

`libextk` → `libex2`

**Description**

Implement this function in the derived model. The view reads and caches the row count when it attaches the model or calls `refresh()`. If the row count changes, refresh attached views before the next query or redraw.

**Returns**

The total row count as an integer greater than or equal to `0`. The view treats a negative result as `0`.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtListModel::text`](EtListModel.md#text) · [`EtListView::getCount`](EtListView.md#getcount) · [`EtListView::refresh`](EtListView.md#refresh) · [Examples](#examples)

## text

Supply the text to display for a specified model row.

**Synopsis**

```cpp
#include <et.h>

virtual const char* text(int32 row) const = 0;
```

**Arguments**

- `row` — The row index in the full data set, from `0` through `rowCount() - 1`.

**Library**

`libextk` → `libex2`

**Description**

Implement this function in the derived model. The view uses the result without copying it when drawing or handling `getItemText()`. Provide a buffer that remains readable after the call returns. Never return a pointer into a temporary string.

**Returns**

A pointer to a read-only, null-terminated string. You may return `nullptr` if there is no text to display.

**Classification**

Widgets and display. Call from the GUI thread.

**See also**

[`EtListModel::rowCount`](EtListModel.md#rowcount) · [`EtListView::getItemText`](EtListView.md#getitemtext) · [Examples](#examples)

## Examples

![Hiding the pressure row and refreshing moves the selection from 1 to the remaining row at 0.](img/EtListModel.svg)

Always show temperature and add air pressure as a second row only when enabled. Call `setup()` once and refresh the same model when the data changes.

```cpp
#include <et.h>

struct SensorModel : EtListModel {
    bool showPressure = false;

    int32 rowCount() const override { return showPressure ? 2 : 1; }

    const char* text(int32 row) const override {
        if (row == 0) return "Temperature";
        if (row == 1 && showPressure) return "Air pressure";
        return nullptr;
    }
};

// Declare the model before the list so it outlives the list.
struct SensorPanel {
    SensorModel model;
    EtListView list;

    void setup(ExWidget& parent, ExRect bounds) {
        list.init(&parent, "sensors", 2);
        list.layout(bounds);
        list.setModel(&model);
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

Calling `selectPressure()` makes two rows available and selects index `1`. Calling `showPressure(false)` next makes `refresh()` move the selection to the remaining temperature row at index `0`. Call `setModel()` again only to replace the model.

[test.cpp](../../../../libextk/tests/test.cpp) · [Back to top](#etlistmodel-api) · [API index](README.md)
