/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <exapp.h>
#include <etbutton.h>
#include <etdialog.h>
#include <cassert>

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
    void run(EtDialog& dialog, std::function<void()> close) {
        ExTimer timer;
        timer.init(this, [](void* data, ExTimer*, ExCbInfo*) -> uint32 {
            (*static_cast<std::function<void()>*>(data))();
            return Ex_Remove;
        }, &close);
        timer.start(0);
        tickCount = ExGetTickCount(); // This test watch does not poll to refresh its tick.
        assert(!dialog.exec());
        assert(!timer.isActive() && mclist.empty());
    }
    size_t depth() const { return mclist.size(); }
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
        assert(watch.depth() == 0 && !dialog.isVisible() && !EtDialog::active(window));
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
            assert(watch.depth() == 1 && destroyed == 2);
        });
        assert(watch.depth() == 0);
    });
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
    testWindowInput();
}
