/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etdialog.h"
#include <exapp.h>
#include <excanvas.h>
#include <array>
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

} // namespace

// exec() owns a local session. open() borrows a slot until dismissal.
// The widget may be collected before its blocking call returns.
struct EtDialogSession {
    EtDialog* dialog = nullptr;
    ExWeakLife alive;
    ExWindow* window = nullptr;
    ExWeakLife windowAlive;
    ExWidget* previous = nullptr;
    ExWeakLife previousAlive;
    EtDialog::InlineCompletion completed;
    // Borrowed from exec() until the session is unlinked. Async slots use nullptr.
    struct Wait {
        ExWatch& watch;
        ExModalHandle handle;
    };
    const Wait* wait = nullptr;
    bool answered = false;
    bool accepted = false;
    bool cancelled = false;
    EtDialogSession* next = nullptr;
    EtDialogSession** link = nullptr;

    void unlink() noexcept {
        if (!link) return;
        *link = next;
        if (next) next->link = link;
        link = nullptr;
        next = nullptr;
    }
};

namespace {

thread_local EtDialogSession* sessions = nullptr;
thread_local std::array<EtDialogSession, EtDialog::AsyncCapacity> asyncSessions;

EtDialogSession* etFindSession(const ExWindow& window)
{
    for (auto* s = sessions; s; s = s->next) {
        if (s->window == &window && !s->cancelled && !s->windowAlive.expired() && !s->alive.expired())
            return s;
    }
    return nullptr;
}

EtDialogSession* etFindSession(const EtDialog* dialog)
{
    for (auto* s = sessions; s; s = s->next) {
        if (s->dialog == dialog) return s;
    }
    return nullptr;
}

void etUnblock(EtDialogSession& s, bool accepted)
{
    if (s.answered || !s.wait) return;
    const auto& pending = *s.wait;
    if (s.cancelled ? pending.watch.cancelModal(pending.handle)
                    : pending.watch.endModal(pending.handle)) {
        s.answered = true;
        s.accepted = accepted;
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

void etDismiss(EtDialogSession* position, bool accepted)
{
    // Remove first. Focus callbacks and the completion may open another dialog.
    position->unlink();
    EtDialogSession s = std::move(*position);
    *position = {};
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
}

void etCancel(EtDialogSession* it)
{
    if (!it->wait) {
        etDismiss(it, false);
    } else if (!it->cancelled) {
        // exec() owns this entry until its nested event loop returns.
        it->cancelled = true;
        etUnblock(*it, false);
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
        if (it != nullptr) {
            etCancel(it);
            return; // an asynchronous completion can already have reopened it
        }
    }
    ExWidget::setVisible(show);
}

EtDialog* EtDialog::active(const ExWindow& window)
{
    auto it = etFindSession(window);
    return it == nullptr ? nullptr : it->dialog;
}

bool EtDialog::isActive() const
{
    const ExWindow* const window = getWindow();
    if (!window) {
        return false;
    }
    auto it = etFindSession(*window);
    return it != nullptr && it->dialog == this &&
           !it->answered;
}

bool EtDialog::open(ExWidget* initialFocus, Completion completed)
{
    InlineCompletion fn;
    if (completed && !fn.bind(std::move(completed))) return false;
    return openFixed(initialFocus, std::move(fn));
}

bool EtDialog::openFixed(ExWidget* initialFocus, InlineCompletion&& completed)
{
    for (auto& slot : asyncSessions) {
        if (slot.dialog) continue;
        slot.dialog = this; // Reserve before layout and focus callbacks.
        slot.completed = std::move(completed);
        if (begin(initialFocus, slot)) return true;
        slot = {};
        return false;
    }
    dprint1("WARN EtDialog async slots exhausted (%zu)\n", AsyncCapacity);
    return false;
}

bool EtDialog::begin(ExWidget* initialFocus, EtDialogSession& s)
{
    ExWindow* const window = getWindow();
    if (!window || isFlagVisible() || etFindSession(this) ||
        getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) ||
        !window->isFlagVisible() || window->getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) ||
        (getParent() != window && !ExFocusScope::available(*window, getParent(), 0U))) {
        return false;
    }
    s.dialog = this;
    s.alive = lifetime();
    s.window = window;
    s.windowAlive = window->lifetime();
    s.previous = window->getFocused();
    if (s.previous) s.previousAlive = s.previous->lifetime();
    const auto initialAlive = initialFocus ? initialFocus->lifetime() : ExWeakLife{};
    etResetPointer(*window);
    toFront();
    setVisible(true);
    ExRect bounds(area);
    if (bounds.empty()) {
        bounds.set(0, 0, getParent()->area.w, getParent()->area.h);
    }
    layout(bounds);
    // Layout and native message filtering can hide, move, destroy or reopen us.
    const auto canOpen = [this, window, &s] {
        return !s.alive.expired() && !s.windowAlive.expired() &&
               getWindow() == window && isVisible() && !etFindSession(this);
    };
    if (!canOpen()) return false;
    damage();
    // The opening gesture belongs to the old focus scope.
    const auto handle = window->getHwnd();
    exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST, handle);
#ifdef WIN32
    // PeekMessageW can reenter the window procedure before we link the session.
    if (!canOpen() || window->getHwnd() != handle) return false;
#endif
    s.next = sessions;
    s.link = &sessions;
    if (sessions) sessions->link = &s.next;
    sessions = &s;
    if (!initialAlive.expired() &&
        ExFocusScope::available(*this, initialFocus, Ex_Selectable | Ex_FocusRender)) {
        window->giveFocus(initialFocus);
    } else if (!ExFocusScope(*this).move(1)) {
        window->giveFocus(this);
    }
    return true;
}

bool EtDialog::exec(ExWatch& watch, ExWidget* initialFocus)
{
    if (&watch != exWatchDisp) return false;
    ExModalCtrl ctrl;
    const EtDialogSession::Wait pending{watch, watch.beginModal(ctrl)};
    if (!pending.handle) return false;
    EtDialogSession session;
    session.wait = &pending;
    struct Unlink {
        EtDialogSession& session;
        ~Unlink() { session.unlink(); }
    } guard{session};
    if (!begin(initialFocus, session)) return false;
    const auto result = watch.runModal(ctrl);
    const auto alive = session.alive;
    const bool accepted = result.end == ExModalEnd::Answered && session.accepted;
    etDismiss(&session, accepted);
    return accepted && !alive.expired();
}

void EtDialog::finish(bool accepted)
{
    if (!isActive()) {
        return;
    }
    auto it = etFindSession(*getWindow());
    if (!it->wait) {
        etDismiss(it, accepted);
    } else {
        etUnblock(*it, accepted);
    }
}

void EtDialog::onWidgetDestroyed()
{
    auto it = etFindSession(this);
    if (it != nullptr) {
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
