/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etxmllistview_h__
#define __etxmllistview_h__

#include "etlistview.h"
#include "etwidget.h"

// XML <ListView> owns the strings borrowed by its native, reusable rows.
class EtXmlListView : public EtWidget {
public:
    const std::string& getItems() const noexcept { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const noexcept { return list.getSelect(); }
    void setSelected(int32 v);
    EtListView& view() noexcept { return list; }
    const EtListView& view() const noexcept { return list; }
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    ET_DECLARE_CLASS(EtXmlListView);

protected:
    uint32 onInput(ExCbInfo* cbinfo) override;

private:
    struct Model final : EtListModel {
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
    EtListView list;
};

#endif//__etxmllistview_h__
