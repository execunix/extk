# ExListModel class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExListModel.md)

Supply the row count and text for each row when the list view requests them.

[libex2/exux/exlistview.h](../../../../libex2/exux/exlistview.h) · [libex2/exux/exlistview.cpp](../../../../libex2/exux/exlistview.cpp)

[`~ExListModel`](#exlistmodel) · [`rowCount`](#rowcount) · [`text`](#text)

## ~ExListModel

Deleting a model using a base class pointer also calls the derived class destructor.

**Synopsis**

```cpp
#include <exux2.h>

virtual ~ExListModel() = default;
```

**Library**

`libexux` → `libex2`

**Description**

The default destructor leaves list views attached. Before destroying the model, call `setModel(nullptr)` on each attached list view or assign a different data source.

**Returns**

No return value.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListView::setModel`](ExListView.md#setmodel) · [Examples](#examples)

## rowCount

Get the total number of rows in the model.

**Synopsis**

```cpp
#include <exux2.h>

virtual int32 rowCount() const = 0;
```

**Library**

`libexux` → `libex2`

**Description**

Implement this function in the derived model. The list view caches the row count when it attaches the model or calls `refresh()`. If the row count changes, refresh each attached list view before the next query or redraw.

**Returns**

The total row count as a nonnegative integer. The list view treats a negative result as `0`.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListModel::text`](ExListModel.md#text) · [`ExListView::getCount`](ExListView.md#getcount) · [`ExListView::refresh`](ExListView.md#refresh) · [Examples](#examples)

## text

Supply the text to display for a specified model row.

**Synopsis**

```cpp
#include <exux2.h>

virtual const char* text(int32 row) const = 0;
```

**Arguments**

- `row` — The row index in the full data set, from `0` through `rowCount() - 1`.

**Library**

`libexux` → `libex2`

**Description**

Implement this function in the derived model. The list view uses the returned string without copying it when drawing a row or handling `getItemText()`. Provide a buffer that remains readable after the call returns. Never return a pointer into a temporary string.

Drawing a row can call `text()`. Keep widget changes and `refresh()` out of this function. When external data changes, update the model and call [refresh()](ExListView.md#refresh) in an input handler or timer on the GUI thread.

**Returns**

A pointer to a read-only, null-terminated string. You may return `nullptr` if there is no text to display.

**Classification**

Widgets and display. Use on the GUI thread.

**See also**

[`ExListModel::rowCount`](ExListModel.md#rowcount) · [`ExListView::getItemText`](ExListView.md#getitemtext) · [Examples](#examples)

## Examples

![After the pressure row is hidden, refreshing the list view moves the selection from index 1 to the remaining row at index 0.](img/ExListModel.svg)

Always show temperature and add air pressure as a second row only when enabled. Refresh the same model only after `setup()` returns `true` for successful [list view initialization](ExListView.md#init).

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

// Declare the model before the list so it outlives the list.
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

Calling `selectPressure()` makes two rows available and selects index `1`. Calling `showPressure(false)` next makes `refresh()` move the selection to the remaining temperature row at index `0`. Call `setModel()` again only to replace the model.

[test.cpp](../../../../libex2/exux/tests/test.cpp) · [Back to top](#exlistmodel-class) · [API index](README.md)
