/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etxmllistview.h"
#include "etlist_p.h"

EtXmlListView* EtXmlListView::create(ExWidget* parent) {
    auto* widget = new EtXmlListView();
    widget->setFlags(Ex_FreeMemory | Ex_Selectable);
    widget->uiInit(parent);
    auto& list = widget->list;
    list.init(widget);
    // The XML frame owns the border, including in a debug build.
    list.drawFunc = ExDrawFunc();
    list.link(widget, &EtXmlListView::onSelect, EtListView::CbSelect);
    // Keep one tab stop. The row, track and arrow controls still handle pointer input.
    for (auto* child = list.getChildHead(); child; child = child->getBroNext()) {
        child->setFlags(Ex_Selectable | Ex_AutoHighlight, Ex_AutoHighlight);
        child->link(widget, &EtXmlListView::onPress, Ex_CbActivate, 1U);
    }
    return widget;
}

void EtXmlListView::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    EtWidget::setGeometry(x, y, w, h);
    if (list.area.w != w || list.area.h != h) {
        ExRect rect(0, 0, w, h);
        list.layout(rect);
    }
}

void EtXmlListView::setItems(const std::string& v) {
    std::vector<std::string> rows;
    etListSplit(v, rows);
    items = v;
    model.rows = std::move(rows);
    list.setModel(&model);
    setSelected(etListSelection(selected, list.getCount()));
}

void EtXmlListView::setSelected(int32 v) {
    // XML may supply selected before items. Record the request before the
    // synchronous CbSelect so property setters do not emit a user change.
    if (!list.getCount()) {
        selected = std::max(-1, v);
        return;
    }
    selected = etListSelection(v, list.getCount());
    if (selected >= 0) {
        list.setSelect(selected);
    } else if (list.getSelect() >= 0) {
        // setSelect(-1) selects the first row. Rebinding restores no selection.
        list.setModel(&model);
    }
}

uint32 EtXmlListView::onSelect(ExWidget*, ExCbInfo*) {
    if (selected != list.getSelect()) {
        selected = list.getSelect();
        emit(EtEvent::Change, selected);
    }
    return Ex_Continue;
}

uint32 EtXmlListView::onPress(ExWidget*, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbButPress) {
        auto* window = getWindow();
        const auto alive = lifetime();
        if (!window || window->giveFocus(this) != this || alive.expired()) return Ex_Break;
    }
    return Ex_Continue;
}

uint32 EtXmlListView::onInput(ExCbInfo* cbinfo) {
    if ((cbinfo->type == Ex_CbKeyPress || cbinfo->type == Ex_CbKeyRepeat) && cbinfo->exmsg) {
        return list.onKeyDown(static_cast<uint32>(cbinfo->exmsg->wParam));
    }
    return Ex_Continue;
}
