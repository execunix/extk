/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exxmllistview_h__
#define __exxmllistview_h__

#include "exlistview.h"
#include "exbasic.h"

// XML <ListView> owns the strings borrowed by its native, reusable rows.
class ExXmlListView : public ExBasic {
public:
    const std::string& getItems() const noexcept { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const noexcept { return list.getSelect(); }
    void setSelected(int32 v);
    ExListView& view() noexcept { return list; }
    const ExListView& view() const noexcept { return list; }
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    EX_DECLARE_CLASS(ExXmlListView);

protected:
    uint32 onInput(ExCbInfo* cbinfo) override;
    void textStyleChanged() override;

private:
    struct Model final : ExListModel {
        std::vector<std::string> rows;
        int32 rowCount() const noexcept override { return static_cast<int32>(rows.size()); }
        const char* text(int32 row) const noexcept override {
            return row >= 0 && row < rowCount() ? rows[static_cast<size_t>(row)].c_str() : nullptr;
        }
    };

    uint32 onSelect(ExWidget*, ExCbInfo*);
    uint32 onPress(ExWidget*, ExCbInfo*);
    std::string items;
    int32 selected = -1;
    Model model;
    ExListView list;
};

#endif//__exxmllistview_h__
