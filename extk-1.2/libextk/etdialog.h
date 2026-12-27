/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etdialog_h__
#define __etdialog_h__

#include <exfocus.h>
#include <exwindow.h>
#include <functional>
#include <utility>

struct EtDialogSession;

// Modal overlay for an ExWindow. The window filter forwards input to
// active(window), including when a dialog opens another dialog.
class EtDialog : public ExWidget {
public:
    using Completion = std::function<void(bool)>;
    static constexpr size_t AsyncCapacity = 8U;

private:
    struct Button {
        ExWidget* widget = nullptr;
        ExWeakLife lifetime;
        void set(ExWidget* target);
        bool trigger(EtDialog& dialog, ExMsg& message) const;
    } defaultButton, cancelButton;

    void onWidgetDestroyed() override final;
    friend struct EtDialogSession;
    struct InlineCompletion : ExPolyFunc<void(bool), sizeof(Completion)> {
        InlineCompletion() noexcept = default;
        InlineCompletion(InlineCompletion&& other) noexcept { moveFrom(other); }
        InlineCompletion& operator=(InlineCompletion&& other) noexcept {
            moveFrom(other);
            return *this;
        }
    };
    bool begin(ExWidget* initialFocus, EtDialogSession& session);
    bool openFixed(ExWidget* initialFocus, InlineCompletion&& completed);
    void finish(bool accepted);

public:
    void initDialog(ExWidget* parent, const char* name);
    // Create a hidden, parent-owned modal layer. Attach content before open().
    static EtDialog* createBackdrop(ExWidget* parent, uint32 argb = 0x99000000U);
    // Hiding an open dialog cancels its current session.
    void setVisible(bool show) override;
    // open() returns immediately. On success the callback runs once, after
    // focus restoration. Captured receivers must outlive it or use lifetime().
    bool open(ExWidget* initialFocus = nullptr, Completion completed = {});
    // Store a small callable directly. Captured objects must outlive the call.
    // Both open variants return false when all per-thread slots are in use.
    template <typename F>
    [[nodiscard]] bool openInline(ExWidget* initialFocus, F&& completed) {
        static_assert(std::is_nothrow_move_constructible_v<std::decay_t<F>>);
        InlineCompletion fn;
        return fn.bind(std::forward<F>(completed)) && openFixed(initialFocus, std::move(fn));
    }
    // Call on the GUI thread with the GUI watch locked. A different watch
    // is rejected before showing the dialog. Replies use the registered watch.
    bool exec(ExWatch& watch, ExWidget* initialFocus = nullptr);
    void accept() { finish(true); }
    void reject() { finish(false); }
    bool isActive() const;
    static EtDialog* active(const ExWindow& window);

    // Return prefers the focused control. Escape invokes cancel or rejects.
    void setDefaultButton(ExWidget* widget) { defaultButton.set(widget); }
    void setCancelButton(ExWidget* widget) { cancelButton.set(widget); }
    virtual uint32 onKeyDown(ExMsg& message, bool shift);
    virtual uint32 onChar(uint32) { return Ex_Break; }
    virtual bool onWheel(const ExMsg&) { return false; }

    Ex_DECLARE_TYPEINFO(EtDialog, ExWidget);
};

#endif//__etdialog_h__
