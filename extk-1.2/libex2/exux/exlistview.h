/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exlistview_h__
#define __exlistview_h__

#include "exbutton.h"
#include <algorithm>
#include <memory>

// Models are borrowed. Call refresh() after changing data or the row count.
class ExListModel {
public:
    virtual ~ExListModel() = default;
    virtual int32 rowCount() const = 0;
    virtual const char* text(int32 row) const = 0;
};

class ExListView : public ExWidget {
public:
    static constexpr uint32 CbSelect = Ex_CbUser + 0x21U;
    uint32 init(ExWidget* parent, const char* name = "ExListView", int32 visibleRows = 7);
    void setModel(const ExListModel* model);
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
    Ex_DECLARE_TYPEINFO(ExListView, ExWidget);

protected:
    // Derived skins may replace drawFunc on these same reusable controls.
    int32 visible_rows = 0;
    std::unique_ptr<ExWidget[]> rows;
    ExWidget track;
    ExButton btn_up, btn_down;
    ExRect thumbRect() const noexcept;
    virtual void clearRowCache() noexcept;

private:
    friend class ExXmlListView;
    struct RowCache;
    std::shared_ptr<RowCache> rowCache;
    struct RowStyle {
        std::string font;
        int32 size = 0;
        uint32 color = 0;
    } rowStyle;
    std::shared_ptr<ExRes> resourceScope;
    const ExListModel* model = nullptr;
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
    ExCallback layoutListener{this, &ExListView::onLayout};
    uint32 onLayout(ExWidget*, ExCbInfo*);
    uint32 onRow(ExWidget*, ExCbInfo*);
    uint32 onTrack(ExWidget*, ExCbInfo*);
    uint32 onButton(ExWidget*, ExCbInfo*);
    void updateDownDrag(const ExMsg& message);
    void updateRows();
    void notifySelect();
};

#endif//__exlistview_h__
