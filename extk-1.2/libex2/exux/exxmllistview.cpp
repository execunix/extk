/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exxmllistview.h"
#include "exlist_p.h"

ExXmlListView* ExXmlListView::create(ExWidget* parent) {
    auto* widget = new ExXmlListView();
    widget->setFlags(Ex_FreeMemory | Ex_Selectable);
    widget->uiInit(parent);
    auto& list = widget->list;
    if (widget->getFlags(Ex_Destroyed)) {
        delete widget;
        return nullptr;
    }
    if (list.init(widget) != 0U) {
        widget->destroy();
        return nullptr;
    }
    // The XML frame owns the border, including in a debug build.
    list.drawFunc = ExDrawFunc();
    list.link(widget, &ExXmlListView::onSelect, ExListView::CbSelect);
    // Keep one tab stop. The row, track and arrow controls still handle pointer input.
    for (auto* child = list.getChildHead(); child; child = child->getBroNext()) {
        child->setFlags(Ex_Selectable | Ex_AutoHighlight, Ex_AutoHighlight);
        child->link(widget, &ExXmlListView::onPress, Ex_CbActivate, 1U);
    }
    return widget;
}

void ExXmlListView::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    ExBasic::setGeometry(x, y, w, h);
    if (list.area.w != w || list.area.h != h) {
        ExRect rect(0, 0, w, h);
        list.layout(rect);
    }
}

void ExXmlListView::textStyleChanged() {
    list.rowStyle = {getFont(), getFontSize(), getFg()};
    list.updateRows();
    changed();
}

void ExXmlListView::setItems(const std::string& v) {
    std::vector<std::string> rows;
    exListSplit(v, rows);
    items = v;
    model.rows = std::move(rows);
    list.setModel(&model);
    setSelected(exListSelection(selected, list.getCount()));
}

void ExXmlListView::setSelected(int32 v) {
    // XML may supply selected before items. Record the request before the
    // synchronous CbSelect so property setters do not emit a user change.
    if (!list.getCount()) {
        selected = std::max(-1, v);
        return;
    }
    selected = exListSelection(v, list.getCount());
    if (selected >= 0) {
        list.setSelect(selected);
    } else if (list.getSelect() >= 0) {
        // setSelect(-1) selects the first row. Rebinding restores no selection.
        list.setModel(&model);
    }
}

uint32 ExXmlListView::onSelect(ExWidget*, ExCbInfo*) {
    if (selected != list.getSelect()) {
        selected = list.getSelect();
        emit(ExEvent::Change, selected);
    }
    return Ex_Continue;
}

uint32 ExXmlListView::onPress(ExWidget*, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbButPress) {
        auto* window = getWindow();
        const auto alive = lifetime();
        if (!window || window->giveFocus(this) != this || alive.expired()) return Ex_Break;
    }
    return Ex_Continue;
}

uint32 ExXmlListView::onInput(ExCbInfo* cbinfo) {
    if ((cbinfo->type == Ex_CbKeyPress || cbinfo->type == Ex_CbKeyRepeat) && cbinfo->exmsg) {
        return list.onKeyDown(static_cast<uint32>(cbinfo->exmsg->wParam));
    }
    return Ex_Continue;
}
