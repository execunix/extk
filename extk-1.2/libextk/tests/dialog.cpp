/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <exapp.h>
#include <etbutton.h>
#include <etdialog.h>
#include <array>
#include <cassert>
#include <type_traits>

namespace {

uint32 stopDispatch(void* data, ExWidget*, ExCbInfo*)
{
    ++*static_cast<int*>(data);
    return Ex_Break;
}

void testCancellation()
{
    ExWindow window;
    window.init("host", 320, 240);
    EtButton previous;
    previous.init(&window, "previous", "");
    window.giveFocus(&previous);
    ExWidget panel;
    panel.init(&window, "panel");
    EtDialog dialog;
    dialog.initDialog(&panel, "dialog");
    int destroyed = 0;
    dialog.addListener(stopDispatch, &destroyed, Ex_CbDestroyed);
    int cancelled = 0;
    const auto completion = [&](bool accepted) {
        assert(!accepted && !EtDialog::active(window));
        assert(window.getFocused() == &previous);
        ++cancelled;
    };
    assert(dialog.open(nullptr, completion));
    ExWidget& widget = dialog;
    widget.setVisible(false);
    widget.setVisible(false);
    assert(cancelled == 1 && !dialog.isVisible());
    assert(dialog.open(nullptr, completion));
    panel.destroy();
    assert(cancelled == 2 && destroyed == 1);
    window.destroy();
}

// A zero-delay timer runs in the first modal iteration, without polling.
struct ModalWatch final : ExWatch {
    ExWatch* const previous = exWatchDisp;
    ModalWatch() : ExWatch("modal") {
        assert(evWake.init() && enter());
        exWatchDisp = this;
    }
    ~ModalWatch() override {
        exWatchDisp = previous;
        leave();
    }
    void run(EtDialog& dialog, std::function<void()> close, bool accepted = false) {
        const size_t before = depth();
        ExTimer timer;
        timer.init(this, [](void* data, ExTimer*, ExCbInfo*) -> uint32 {
            (*static_cast<std::function<void()>*>(data))();
            return Ex_Remove;
        }, &close);
        timer.start(0);
        tickCount = ExGetTickCount(); // This test watch does not poll to refresh its tick.
        assert(dialog.exec(*this) == accepted);
        assert(!timer.isActive() && depth() == before);
    }
    size_t depth() const { return modalDepth(); }
};

void testExec()
{
    ModalWatch watch;
    ExWindow window;
    window.init("host", 320, 240);
    EtDialog dialog;
    dialog.initDialog(&window, "dialog");
    watch.run(dialog, [&] {
        assert(dialog.isActive());
        dialog.setVisible(false);
        assert(watch.depth() == 1 && !dialog.isVisible() && !EtDialog::active(window));
        assert(!dialog.open()); // the previous exec still owns its entry
    });
    EtDialog nested;
    nested.initDialog(&window, "nested");
    int destroyed = 0;
    dialog.addListener(stopDispatch, &destroyed, Ex_CbDestroyed);
    nested.addListener(stopDispatch, &destroyed, Ex_CbDestroyed);
    watch.run(dialog, [&] {
        watch.run(nested, [&] {
            assert(watch.depth() == 2);
            window.destroy();
            assert(watch.depth() == 2 && destroyed == 2);
        });
        assert(watch.depth() == 1);
    });
}

void testMixedLoops()
{
    ModalWatch watch;
    ExWindow host;
    host.init("host", 320, 240);
    EtDialog dialog;
    dialog.initDialog(&host, "outer");

    ExWatch wrong("wrong");
    assert(!dialog.exec(wrong) && !dialog.isVisible() && watch.modalDepth() == 0);
    // The outer dialog may complete while a plain inner loop is running.
    struct Reply {
        ModalWatch& watch;
        EtDialog& dialog;
        ExModalHandle inner;

        uint32 answer(ExTimer*, ExCbInfo*) {
            assert(watch.depth() == 2);
            dialog.accept();
            dialog.reject();
            assert(watch.depth() == 2 && !dialog.isActive());
            assert(watch.endModal(inner, &dialog));
            assert(!watch.endModal(inner, nullptr));
            assert(watch.depth() == 2);
            return Ex_Remove;
        }
        uint32 nest(ExTimer*, ExCbInfo*) {
            ExTimer timer;
            timer.init(&watch, this, &Reply::answer);
            timer.start(0);
            ExModalCtrl ctrl;
            inner = watch.beginModal(ctrl);
            assert(inner);
            const auto result = watch.runModal(ctrl);
            assert(result.end == ExModalEnd::Answered && result.value == &dialog);
            assert(watch.depth() == 1);
            return Ex_Remove;
        }
    } reply{watch, dialog, {}};
    ExTimer timer;
    timer.init(&watch, &reply, &Reply::nest);
    timer.start(0);
    assert(dialog.exec(watch) && watch.depth() == 0);
    assert(!dialog.isVisible() && !EtDialog::active(host));

    // The response must go to the watch captured on entry. Simulate a
    // changed dispatch pointer for the reply only, then restore it.
    watch.run(dialog, [&] {
        assert(dialog.isActive());
        exWatchDisp = &wrong;
        dialog.accept();
        exWatchDisp = &watch;
        assert(!dialog.isActive() && wrong.modalDepth() == 0);
    }, true);

    // A second window has its own active dialog. An outer answer must
    // survive the return of the inner dialog, even if it is rejected.
    ExWindow other;
    other.init("other", 320, 240);
    EtDialog inner;
    inner.initDialog(&other, "inner");
    watch.run(dialog, [&] {
        watch.run(inner, [&] {
            assert(dialog.isActive() && inner.isActive());
            dialog.accept();
            assert(!dialog.isActive() && inner.isActive() && watch.modalDepth() == 2);
            inner.reject();
        });
        assert(watch.modalDepth() == 1 && !inner.isVisible());
    }, true);
    other.destroy();

    // A focus listener can answer before runModal starts.
    ExCallback early;
    assert((early.bind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) {
        dialog.accept();
        return Ex_Remove;
    })));
    assert(dialog.addListener(early, Ex_CbGotFocus));
    assert(dialog.exec(watch) && watch.depth() == 0 && !early.registered());
    host.destroy();
}

void testSessionCapacity()
{
    ExWindow host;
    host.init("host", 320, 240);
    std::array<EtDialog, EtDialog::AsyncCapacity + 1> dialogs;
    for (auto& dialog : dialogs) dialog.initDialog(&host, "slot");
    size_t callbacks = 0;
    for (size_t i = 0; i < EtDialog::AsyncCapacity; ++i) {
        assert(dialogs[i].openInline(nullptr, [&](bool ok) {
            assert(!ok);
            ++callbacks;
        }));
    }
    auto& extra = dialogs.back();
    assert(!extra.open() && !extra.isVisible());
    assert(EtDialog::active(host) == &dialogs[EtDialog::AsyncCapacity - 1]);
    dialogs.front().setVisible(false); // unlink a middle session
    assert(callbacks == 1);
    assert(extra.openInline(nullptr, [&](bool ok) {
        assert(ok && extra.open()); // slot returned before completion
    }));
    extra.accept();
    assert(extra.isActive());
    host.destroy();
    assert(callbacks == EtDialog::AsyncCapacity && !EtDialog::active(host));
}

void testFocusCapacity()
{
    ExWindow host;
    host.init("host", 320, 240);
    ExWidget previous;
    previous.init(&host, "previous");
    host.giveFocus(&previous);
    std::array<ExWidget, 256> branch;
    ExWidget* parent = &host;
    for (auto& item : branch) {
        item.init(parent, "item");
        parent = &item;
    }
    host.giveFocus(parent);
    assert(host.getFocused() == &previous && previous.getFlags(Ex_Focused));
    host.giveFocus(&branch.front());
    assert(host.getFocused() == &branch.front());
    host.destroy();
}

void testWindowInput()
{
    ModalWatch watch;
    ExWindow host, other;
    host.init("host", 320, 240);
    other.init("other", 320, 240);
    host.setHwnd(reinterpret_cast<HWND>(&host));
    other.setHwnd(reinterpret_cast<HWND>(&other));
    ExApp::mainWnd = &host;
    ExApp::button_window[1] = &other;
    ExApp::but_timer.initBound(&watch, &other, &ExWindow::onRepeatBut);
    ExApp::but_timer.start(500);
    ExApp::butRepeatCnt() = 3;
    EtDialog dialog;
    dialog.initDialog(&host, "dialog");
    assert(exMsgList.post(ExMsg(None, WM_MOUSEMOVE)));
    assert(exMsgList.post(ExMsg(host.getHwnd(), WM_LBUTTONUP)));
    assert(exMsgList.post(ExMsg(other.getHwnd(), WM_LBUTTONUP)));
    assert(dialog.open());
    ExMsg msg(None);
    assert(exMsgList.getMessage(&msg) && msg.message == WM_NULL);
    assert(exMsgList.getMessage(&msg) && msg.message == WM_NULL);
    assert(exMsgList.getMessage(&msg) && msg.message == WM_LBUTTONUP && msg.hwnd == other.getHwnd());
    dialog.reject();
    assert(ExApp::but_timer.isActive() && ExApp::butRepeatCnt() == 3);
    EtDialog secondary;
    secondary.initDialog(&other, "secondary");
    assert(exMsgList.post(ExMsg(None, WM_MOUSEMOVE)));
    assert(secondary.open());
    assert(exMsgList.getMessage(&msg) && msg.message == WM_MOUSEMOVE);
    assert(!ExApp::but_timer.isActive() && !ExApp::butRepeatCnt());
    secondary.reject();
    ExApp::but_timer.fini();
    ExApp::button_window[1] = nullptr;
    ExApp::mainWnd = nullptr;
    host.setHwnd(None);
    other.setHwnd(None);
    host.destroy();
    other.destroy();
}

} // namespace

void testDialog()
{
    testCancellation();
    testExec();
    testMixedLoops();
    testSessionCapacity();
    testFocusCapacity();
    testWindowInput();
}
