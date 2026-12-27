/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etlistview_h__
#define __etlistview_h__

#include "etbutton.h"
#include <algorithm>
#include <memory>

// Models are borrowed. Call refresh() after changing data or the row count.
class EtListModel {
public:
    virtual ~EtListModel() = default;
    virtual int32 rowCount() const = 0;
    virtual const char* text(int32 row) const = 0;
};

class EtListView : public ExWidget {
public:
    static constexpr uint32 CbSelect = Ex_CbUser + 0x21U;
    void init(ExWidget* parent, const char* name = "EtListView", int32 visibleRows = 7);
    void setModel(const EtListModel* model);
    // Borrow a plain table for simpler lists. A null table clears the view.
    void setItems(const char* const* items, int32 count);
    void refresh();
    int32 getCount() const noexcept { return item_count; }
    const char* getItemText(int32 index) const;
    int32 maxOffset() const noexcept { return std::max(0, item_count - visible_rows); }
    int32 getOffset() const noexcept { return offset; }
    void setOffset(int32 off);
    void scrollBy(int32 delta);
    int32 getSelect() const noexcept { return select; }
    void setSelect(int32 index);
    void moveSelect(int32 delta);
    uint32 onKeyDown(uint32 key);
    Ex_DECLARE_TYPEINFO(EtListView, ExWidget);

protected:
    // Derived skins may replace drawFunc on these same reusable controls.
    int32 visible_rows = 0;
    std::unique_ptr<ExWidget[]> rows;
    ExWidget track;
    EtButton btn_up, btn_down;
    ExRect thumbRect() const noexcept;

private:
#ifndef EX_RENDER_EXGL
    std::unique_ptr<EtLabelLayout[]> rowLayouts;
#endif
    const EtListModel* model = nullptr;
    const char* const* items = nullptr;
    int32 item_count = 0;
    int32 offset = 0;
    int32 select = -1;
    int32 row_h = 0;
    int32 drag_y = 0;
    int32 drag_offset = 0;
    bool drag_moved = false;
    int32 thumb_grip = 0;
    int32 thumb_y = 0;
    int32 down_press_y = 0;
    bool down_dragged = false;

    void drawRow(ExCanvas*, const ExWgtRes*, const ExRegion*);
    void drawTrack(ExCanvas*, const ExWgtRes*, const ExRegion*);
    ExCallback layoutListener{this, &EtListView::onLayout};
    uint32 onLayout(ExWidget*, ExCbInfo*);
    uint32 onRow(ExWidget*, ExCbInfo*);
    uint32 onTrack(ExWidget*, ExCbInfo*);
    uint32 onButton(ExWidget*, ExCbInfo*);
    void updateDownDrag(const ExMsg& message);
    void updateRows();
    void notifySelect();
};

#endif//__etlistview_h__
