/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <etxmllistview.h>
#include <exfocus.h>
#undef NDEBUG
#include <cassert>

void testXmlListView()
{
    ExWindow window;
    window.init("list", 400, 300);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    auto* panel = EtPanel::create(&window);
    panel->setGeometry(0, 0, 300, 200);
    auto* widget = EtXmlListView::create(panel);
    const auto& view = static_cast<const EtXmlListView&>(*widget).view();
    assert(view.getParent() == widget && widget->getSelected() == -1);
    std::vector<int32> changes;
    widget->on(EtEvent::Change, [&](EtWidget& sender, int32 selected) {
        assert(&sender == widget && selected == widget->getSelected());
        changes.push_back(selected);
    });

    // Both property orders and changes of the model are silent.
    std::string error;
    assert(widget->setProp("selected", "2", error));
    assert(widget->getSelected() == -1);
    assert(widget->setProp("items", "One||셋|", error));
    assert(view.getCount() == 4 && view.getSelect() == 2);
    assert(widget->getItems() == "One||셋|");
    assert(std::string(view.getItemText(2)) == "셋");
    assert(!*view.getItemText(1) && !*view.getItemText(3));
    widget->setItems("One|Two");
    assert(widget->getSelected() == 1);
    widget->setSelected(-1);
    assert(widget->getSelected() == -1);
    widget->setSelected(0);
    widget->setItems("");
    assert(view.getCount() == 0 && widget->getSelected() == -1);
    widget->setGeometry(10, 10, 240, 180);
    widget->setItems("0|1|2|3|4|5|6|7|8|9");
    widget->setSelected(9);
    assert(view.getSelect() == 9 && view.getOffset() == view.maxOffset());
    assert(changes.empty());

    // Anchor changes resize the embedded control and its reusable rows.
    auto* first = widget->view().getChildHead();
    const ExRect initial = first->area;
    widget->setAnchor(EtAnchorLeft | EtAnchorRight | EtAnchorTop | EtAnchorBottom);
    panel->setGeometry(0, 0, 380, 280);
    window.render();
    assert(view.area == ExRect(0, 0, 320, 260));
    assert(first->area.w > initial.w && first->area.h > initial.h);
    ExFocusScope scope(window);
    assert(scope.move(1) == widget && scope.move(1) == widget);
    ExMsg home(None, WM_KEYDOWN, VK_HOME);
    assert(scope.dispatchKey(home) && view.getSelect() == 0 && view.getOffset() == 0);
    assert(scope.dispatchKey(home) && changes.size() == 1 && changes.front() == 0);
    ExMsg down(None, WM_KEYDOWN, VK_DOWN, 0x40000000LL);
    assert(scope.dispatchKey(down) && changes.size() == 2 && changes.back() == 1);

    // Pointer actions still reach the native rows, with focus on the adapter.
    window.giveFocus(nullptr);
    ExMsg pointer(None, WM_LBUTTONDOWN);
    pointer.pt = first->getRect().center();
    assert(window.getSelectable(pointer.pt) == first);
    ExCbInfo info(Ex_CbButPress, 0U, &pointer);
    first->invokeListener(Ex_CbActivate, &info);
    assert(window.getFocused() == widget && window.getCapture() == first);
    pointer.message = WM_LBUTTONUP;
    first->invokeListener(Ex_CbActivate, info.set(Ex_CbButRelease, 0U));
    first->invokeListener(Ex_CbActivate, info.set(Ex_CbActivate, 0U));
    assert(!window.getCapture() && changes.size() == 3 && changes.back() == 0);
    pointer.message = WM_LBUTTONDOWN;
    first->invokeListener(Ex_CbActivate, info.set(Ex_CbButPress, 0U));
    assert(window.getCapture() == first);
    widget->setEnabled(false);
    assert(!window.getCapture() && !window.getSelectable(pointer.pt) && !scope.dispatchKey(down));
    widget->setEnabled(true);

    // A selection handler may remove the entire control synchronously.
    const auto alive = widget->lifetime();
    const auto childAlive = view.lifetime();
    widget->on(EtEvent::Change, [](EtWidget& sender, int32) { sender.destroy(); });
    widget->view().setSelect(1);
    assert(alive.expired() && childAlive.expired());
    window.destroy();
    ExApp::collect();
}
