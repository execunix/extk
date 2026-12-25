/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etdialog.h"
#include <exapp.h>
#include <excanvas.h>
#include <algorithm>
#include <list>
#include <utility>

namespace {

class EtDialogBackdrop final : public EtDialog {
    uint32 color;
public:
    EtDialogBackdrop(ExWidget* parent, uint32 argb) : color(argb)
    {
        initDialog(parent, "EtDialogBackdrop");
        setFlags(Ex_FreeMemory);
        drawFunc = ExDrawFunc(this, &EtDialogBackdrop::draw);
    }

    void draw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
    {
        ExCairo cr(canvas, damage);
        cr.fill_rect_rgba(ExCairo::Rect(widget->calcRect()),
            ExCairo::Color(FD8V((color >> 16) & 255U), FD8V((color >> 8) & 255U),
                           FD8V(color & 255U), FD8V(color >> 24)));
    }

    bool isSelectable(const ExPoint& pt) override {
        // Honor ancestor clipping while using current geometry, even before the
        // next render computes the normal input extents.
        int64 x = 0, y = 0;
        for (const ExWidget* w = this; w != nullptr && !w->isClassDisjoint(); w = w->getParent()) {
            x += w->area.x;
            y += w->area.y;
        }
        for (const ExWidget* w = this; w != nullptr; w = w->getParent()) {
            if (!w->isFlagVisible() || pt.x < x || pt.y < y || pt.x - x >= w->area.w || pt.y - y >= w->area.h) {
                return false;
            }
            if (w->isClassDisjoint()) break;
            x -= w->area.x;
            y -= w->area.y;
        }
        return true;
    }
};

// Sessions survive collection of widgets inside ExModalBlock. A blocking
// session owns no callback and refers to its caller's stack-local loop.
struct EtDialogSession {
    EtDialog* dialog;
    ExWeakLife alive;
    ExWindow* window;
    ExWeakLife windowAlive;
    ExWidget* previous;
    ExWeakLife previousAlive;
    EtDialog::Completion completed;
    ExModalCtrl* loop = nullptr;
    bool waiting = false;
    bool cancelled = false;
};

thread_local std::list<EtDialogSession> sessions;

auto etFindSession(const ExWindow& window)
{
    return std::find_if(sessions.begin(), sessions.end(), [&](const EtDialogSession& s) {
        return s.window == &window && !s.cancelled && !s.windowAlive.expired() && !s.alive.expired();
    });
}

auto etFindSession(const EtDialog* dialog)
{
    return std::find_if(sessions.begin(), sessions.end(), [dialog](const EtDialogSession& s) {
        return s.dialog == dialog;
    });
}

auto etInnermostLoop()
{
    return std::find_if(sessions.begin(), sessions.end(), [](const EtDialogSession& s) {
        return s.loop != nullptr;
    });
}

void etUnblock(EtDialogSession& s, bool accepted)
{
    if (ExIsHalt(s.loop->flags)) {
        return;
    }
    void* const result = accepted ? s.loop : nullptr;
    if (s.waiting) {
        ExModalUnblock(s.loop, result);
    } else {
        // A focus listener can answer synchronously, before ExModalBlock.
        s.loop->flags = Ex_Halt;
        s.loop->result = result;
    }
}

void etResetPointer(ExWindow& window)
{
    if (ExApp::button_window[1] == &window) {
        ExApp::but_timer.stop();
        ExApp::butRepeatCnt() = 0U;
    }
    ExWidget* const pressed = window.getPressed();
    ExWidget* const entered = window.getEntered();
    window.setCapture(nullptr);
    window.setPressed(nullptr);
    window.setEntered(nullptr);
    if (pressed) {
        pressed->setFlags(Ex_ButPressed, Ex_BitFalse);
        pressed->damage();
    }
    if (entered) {
        entered->setFlags(Ex_PtrEntered, Ex_BitFalse);
        entered->damage();
    }
}

void etDismiss(std::list<EtDialogSession>::iterator position, bool accepted)
{
    // Remove first. Focus callbacks and the completion may open another dialog.
    EtDialogSession s = std::move(*position);
    sessions.erase(position);
    if (!s.windowAlive.expired()) {
        etResetPointer(*s.window);
        if (!s.alive.expired()) {
            s.dialog->ExWidget::setVisible(false);
        }
        if (!s.windowAlive.expired()) {
            ExWidget* parent = EtDialog::active(*s.window);
            if (!parent) {
                parent = s.window;
            }
            if (!s.previousAlive.expired() && ExFocusScope::available(*parent, s.previous, 0U)) {
                s.window->giveFocus(s.previous);
            } else if (parent == s.window) {
                s.window->giveFocus(nullptr);
            } else if (!ExFocusScope::available(*parent, s.window->getFocused(), 0U)) {
                ExFocusScope(*parent).move(1);
            }
        }
    }
    if (s.completed) {
        s.completed(accepted);
    }
    // An outer dialog can be hidden or destroyed while a nested loop runs.
    // ExModalUnblock may only operate on the innermost loop.
    auto outer = etInnermostLoop();
    if (outer != sessions.end() && (outer->cancelled || outer->alive.expired())) {
        etUnblock(*outer, false);
    }
}

void etCancel(std::list<EtDialogSession>::iterator it)
{
    if (!it->loop) {
        etDismiss(it, false);
    } else if (!it->cancelled) {
        // exec() owns this entry until its nested event loop returns.
        it->cancelled = true;
        if (it == etInnermostLoop()) {
            etUnblock(*it, false);
        }
        if (!it->alive.expired()) {
            it->dialog->ExWidget::setVisible(false);
        }
    }
}

} // namespace

EtDialog* EtDialog::createBackdrop(ExWidget* parent, uint32 argb)
{
    return new EtDialogBackdrop(parent, argb);
}

void EtDialog::initDialog(ExWidget* parent, const char* name)
{
    ExWidget::init(parent, name, nullptr);
    setFlags(Ex_Selectable);
    setFlags(Ex_Visible, Ex_BitFalse);
}

void EtDialog::setVisible(bool show)
{
    if (!show) {
        auto it = etFindSession(this);
        if (it != sessions.end()) {
            etCancel(it);
            return; // an asynchronous completion can already have reopened it
        }
    }
    ExWidget::setVisible(show);
}

EtDialog* EtDialog::active(const ExWindow& window)
{
    auto it = etFindSession(window);
    return it == sessions.end() ? nullptr : it->dialog;
}

bool EtDialog::isActive() const
{
    const ExWindow* const window = getWindow();
    if (!window) {
        return false;
    }
    auto it = etFindSession(*window);
    return it != sessions.end() && it->dialog == this &&
           (!it->loop || !ExIsHalt(it->loop->flags));
}

bool EtDialog::open(ExWidget* initialFocus, Completion completed)
{
    return begin(initialFocus, std::move(completed), nullptr);
}

bool EtDialog::begin(ExWidget* initialFocus, Completion completed, ExModalCtrl* loop)
{
    ExWindow* const window = getWindow();
    if (!window || isFlagVisible() || etFindSession(this) != sessions.end() ||
        getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) ||
        !window->isFlagVisible() || window->getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) ||
        (getParent() != window && !ExFocusScope::available(*window, getParent(), 0U))) {
        return false;
    }
    ExWidget* const previous = window->getFocused();
    EtDialogSession s{this, lifetime(), window, window->lifetime(), previous,
              previous ? previous->lifetime() : ExWeakLife{}, std::move(completed), loop};
    const auto initialAlive = initialFocus ? initialFocus->lifetime() : ExWeakLife{};
    etResetPointer(*window);
    toFront();
    setVisible(true);
    ExRect bounds(area);
    if (bounds.empty()) {
        bounds.set(0, 0, getParent()->area.w, getParent()->area.h);
    }
    layout(bounds);
    // Layout listeners can hide, destroy or reopen the dialog.
    if (s.alive.expired() || s.windowAlive.expired() || !isVisible() ||
        etFindSession(this) != sessions.end()) {
        return false;
    }
    damage();
    // The opening gesture belongs to the old focus scope.
    exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST, window->getHwnd());
    sessions.push_front(std::move(s));
    if (!initialAlive.expired() &&
        ExFocusScope::available(*this, initialFocus, Ex_Selectable | Ex_FocusRender)) {
        window->giveFocus(initialFocus);
    } else if (!ExFocusScope(*this).move(1)) {
        window->giveFocus(this);
    }
    return true;
}

bool EtDialog::exec(ExWidget* initialFocus)
{
    ExModalCtrl loop;
    if (!exWatchDisp || !begin(initialFocus, {}, &loop)) {
        return false;
    }
    auto it = etInnermostLoop();
    if (!ExIsHalt(loop.flags)) {
        it->waiting = true;
        ExModalBlock(&loop);
    }
    const auto alive = it->alive;
    etDismiss(it, loop.result == &loop);
    return loop.result == &loop && !alive.expired();
}

void EtDialog::finish(bool accepted)
{
    if (!isActive()) {
        return;
    }
    auto it = etFindSession(*getWindow());
    if (!it->loop) {
        etDismiss(it, accepted);
    } else if (it == etInnermostLoop()) {
        etUnblock(*it, accepted);
    }
}

void EtDialog::onWidgetDestroyed()
{
    auto it = etFindSession(this);
    if (it != sessions.end()) {
        etCancel(it);
    }
}

void EtDialog::Button::set(ExWidget* target)
{
    widget = target;
    lifetime = target ? target->lifetime() : ExWeakLife{};
}

bool EtDialog::Button::trigger(EtDialog& dialog, ExMsg& message) const
{
    if (lifetime.expired() || !ExFocusScope::available(dialog, widget)) {
        return false;
    }
    ExCbInfo info(Ex_CbActivate, 0U, &message);
    widget->invokeListener(Ex_CbActivate, &info);
    return true;
}

uint32 EtDialog::onKeyDown(ExMsg& message, bool shift)
{
    if (!isActive()) {
        return Ex_Break;
    }
    ExFocusScope scope(*this);
    switch (message.wParam) {
        case VK_TAB:
            scope.move(shift ? -1 : 1);
            break;
        case VK_RETURN:
            if (!scope.activate(message)) {
                defaultButton.trigger(*this, message);
            }
            break;
        case VK_SPACE:
            scope.activate(message);
            break;
        case VK_ESCAPE:
            if (!cancelButton.trigger(*this, message)) {
                reject();
            }
            break;
    }
    return Ex_Break;
}
