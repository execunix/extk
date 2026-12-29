/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exapp.h>
#include <exdialog.h>
#include <exbutton.h>
#include <cassert>

namespace {

struct Answers {
    ExDialog& dialog;
    int accepts = 0;
    int cancels = 0;

    uint32 accept(ExWidget*, ExCbInfo* info) {
        assert(info->type == Ex_CbActivate && info->exmsg->message == WM_KEYDOWN);
        ++accepts;
        dialog.accept();
        return Ex_Break;
    }
    uint32 cancel(ExWidget*, ExCbInfo*) {
        ++cancels;
        dialog.reject();
        return Ex_Break;
    }
};

void testSubtreeDetach()
{
    ExWindow window;
    window.init("host", 320, 240);
    ExWidget parent, group, field, sibling;
    parent.init(&window, "parent");
    group.init(&parent, "group");
    field.init(&group, "field");
    sibling.init(&parent, "sibling");
    const auto alive = field.lifetime();
    assert(window.giveFocus(&field) == &field);
    window.setCapture(&field);
    window.setEntered(&field);
    window.setPressed(&field);
    field.setFlags(Ex_PtrEntered | Ex_ButPressed);

    // Changing the stacking order keeps the active gesture in this window.
    const auto checkInput = [&] {
        assert(window.getFocused() == &field && window.getCapture() == &field);
        assert(window.getPressed() == &field && window.getEntered() == &field);
        constexpr uint32 flags = Ex_Focused | Ex_PtrEntered | Ex_ButPressed;
        assert(field.getFlags(flags) == flags);
    };
    group.toFront();
    assert(parent.getChildTail() == &group);
    checkInput();
    group.toBack();
    assert(parent.getChildHead() == &group);
    checkInput();

    group.detachParent();
    assert(!alive.expired() && !field.getWindow());
    assert(window.getFocused() == &parent && parent.getFlags(Ex_Focused));
    assert(!window.getCapture() && !window.getEntered() && !window.getPressed());
    assert(!field.getFlags(Ex_Focused | Ex_PtrEntered | Ex_ButPressed));
    group.destroy();
    assert(alive.expired() && window.getFocused() == &parent);
    window.destroy();
}

void testBlockedParent()
{
    for (bool detach : {false, true}) {
        ExWindow window;
        window.init("host", 320, 240);
        ExWidget parent, outside;
        parent.init(&window, "parent");
        outside.init(&window, "outside");
        auto* child = ExWidget::create(&parent, "child");
        assert(window.giveFocus(child) == child);
        window.setCapture(child);
        window.setPressed(child);
        window.setEntered(&outside);
        parent.setFlags(Ex_Blocked);
        if (detach) {
            child->detachParent();
            assert(!window.getFocused() && !window.getCapture() && !window.getPressed());
        }
        child->destroy();
        assert(!window.getFocused() && !window.getCapture() && !window.getPressed());
        assert(!parent.getFlags(Ex_Focused) && window.getEntered() == &outside);
        ExApp::collect();
        assert(window.giveFocus(&outside) == &outside);
        window.destroy();
    }
}

void testFocusCallbacks()
{
    // A nested clear wins even if the original request retained common ancestors.
    {
        ExWindow host;
        ExWidget group, first, second;
        host.init("host", 320, 240);
        group.init(&host, "group");
        first.init(&group, "one");
        second.init(&group, "two");
        assert(host.giveFocus(&first) == &first);
        first.addListener([](void*, ExWidget* w, ExCbInfo*) -> uint32 {
            assert(!w->getWindow()->giveFocus(nullptr));
            return Ex_Remove;
        }, nullptr, Ex_CbLostFocus);
        assert(!host.giveFocus(&second) && !host.getFocused());
        assert(!host.getFlags(Ex_Focused) && !group.getFlags(Ex_Focused));
        assert(!first.getFlags(Ex_Focused) && !second.getFlags(Ex_Focused));
        assert(host.giveFocus(&second) == &second);
        assert(host.getFlags(Ex_Focused) && group.getFlags(Ex_Focused));
        host.destroy();
    }
    for (bool destroyParent : {false, true}) {
        ExWindow host;
        ExWidget parent, field;
        host.init("host", 320, 240);
        parent.init(&host, "parent");
        field.init(&parent, "field");
        assert(host.giveFocus(&field) == &field);
        field.addListener([](void* data, ExWidget* widget, ExCbInfo*) -> uint32 {
            if (*static_cast<bool*>(data)) {
                widget->getParent()->destroy();
            } else {
                widget->getParent()->detachParent();
            }
            return Ex_Remove;
        }, &destroyParent, Ex_CbLostFocus);
        field.detachParent();
        assert(!host.getFocused() && !host.getFlags(Ex_Focused));
        assert(!parent.getWindow() && !parent.getFlags(Ex_Focused));
        assert(!field.getParent());
        field.destroy();
        parent.destroy();
        host.destroy();
    }

    ExWindow host, other;
    host.init("host", 320, 240);
    other.init("other", 320, 240);
    ExWidget field;
    field.init(&host, "field");
    assert(host.giveFocus(&field) == &field);
    field.addListener([](void* data, ExWidget* widget, ExCbInfo*) -> uint32 {
        auto& next = *static_cast<ExWindow*>(data);
        next.attachTail(widget);
        assert(next.giveFocus(widget) == widget);
        next.setCapture(widget);
        next.setPressed(widget);
        next.setEntered(widget);
        return Ex_Remove;
    }, &other, Ex_CbLostFocus);
    field.destroy();
    assert(host.getFocused() == &host && other.getFocused() == &other);
    assert(!other.getCapture() && !other.getPressed() && !other.getEntered());
    other.destroy();
    host.destroy();
}

void testDisjointCoordinates()
{
    ExWindow host, popup;
    host.init("host", 320, 240);
    ExWidget panel;
    const ExRect bounds(50, 30, 200, 160);
    panel.init(&host, "panel", &bounds);
    popup.init("popup", 80, 60);
    popup.setPos(ExPoint(11, 7));
    panel.attachTail(&popup);
    assert(popup.getRect() == ExRect(11, 7, 80, 60));
    assert(popup.getBox() == ExBox(11, 7, 91, 67));
    ExWidget field;
    field.init(&popup, "field");
    assert(popup.giveFocus(&field) == &field && !host.getFlags(Ex_Focused));
    assert(!host.giveFocus(&field));
    popup.destroy();
    host.destroy();
}

} // namespace

void testDialog();

void testFocus()
{
    testSubtreeDetach();
    testBlockedParent();
    testFocusCallbacks();
    testDisjointCoordinates();
    testDialog();
    ExWindow window;
    window.init("focus", 320, 240);
    ExWidget group;
    group.init(&window, "group");
    ExButton fields[40];
    for (auto& field : fields) {
        field.init(&group, "field", "");
    }
    ExButton outside;
    outside.init(&window, "outside", "");
    ExFocusScope scope(group);
    assert(scope.move(-1) == &fields[39]);
    assert(scope.move(1) == &fields[0]);
    fields[1].setEnabled(false);
    fields[2].setVisible(false);
    assert(scope.move(1) == &fields[3]);
    assert(scope.move(-1, {&fields[0], &outside, &fields[1], &fields[3]}) == &fields[0]);
    ExMsg enter(None, WM_KEYDOWN, VK_RETURN);
    group.setFlags(Ex_Blocked);
    assert(scope.move(1) == nullptr && !scope.activate(enter));
    group.setFlags(Ex_Blocked, Ex_BitFalse);

    ExDialog outer, inner;
    outer.initDialog(&window, "outer");
    inner.initDialog(&window, "inner");
    ExWidget list;
    list.init(&outer, "list");
    list.setFlags(Ex_FocusRender);
    ExButton ok, cancel, nested;
    ok.init(&outer, "ok", "");
    cancel.init(&outer, "cancel", "");
    nested.init(&inner, "nested", "");
    Answers answers{outer};
    ok.addListener(&answers, &Answers::accept, Ex_CbActivate);
    cancel.addListener(&answers, &Answers::cancel, Ex_CbActivate);
    outer.setDefaultButton(&ok);
    outer.setCancelButton(&cancel);

    int completed = 0;
    window.setCapture(&fields[0]);
    assert(outer.open(&list, [&](bool accepted) {
        assert(accepted && window.getFocused() == &fields[0]);
        ++completed;
    }));
    assert(window.getCapture() == nullptr && window.getFocused() == &list);
    assert(!outer.open(&ok));
    assert(inner.open(&nested));
    assert(ExDialog::active(window) == &inner && !outer.isActive());
    outer.reject();
    assert(outer.isVisible() && window.getFocused() == &nested);
    inner.reject();
    assert(window.getFocused() == &list && outer.isActive());
    outer.onKeyDown(enter, false);
    outer.accept();
    assert(completed == 1 && answers.accepts == 1 && !outer.isVisible());

    ExMsg tab(None, WM_KEYDOWN, VK_TAB);
    ExMsg space(None, WM_KEYDOWN, VK_SPACE);
    ExMsg escape(None, WM_KEYDOWN, VK_ESCAPE);
    assert(outer.open(&ok));
    outer.onKeyDown(tab, true);
    assert(window.getFocused() == &cancel);
    outer.onKeyDown(space, false);
    assert(answers.cancels == 1 && answers.accepts == 1);

    assert(outer.open(&ok));
    fields[0].destroy();
    fields[0].init(&group, "reused", "");
    outer.onKeyDown(escape, false);
    assert(answers.cancels == 2 && window.getFocused() == nullptr);

    assert(outer.open(&ok, [&](bool accepted) {
        assert(!accepted);
        ++completed;
    }));
    outer.destroy();
    assert(completed == 2 && ExDialog::active(window) == nullptr);
    window.destroy();
}
