/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#undef NDEBUG
#include <extk2.h>
#include <exdialog.h>
#include <cassert>
#include <cstdio>
#include <thread>

namespace {

struct Probe {
    static constexpr UINT message = WM_APP + 123;
    enum Action { Check, Hide, Destroy };
    ExWatch& gui;
    ExWindow window;
    ExDialog dialog;
    ExCallback filter{this, &Probe::onMessage};
    unsigned calls = 0;

    explicit Probe(ExWatch& watch) : gui(watch) {}

    uint32 onMessage(ExWindow*, ExCbInfo* info) {
        if (info->exmsg->message != message) return Ex_Continue;
        assert(ExThread::self() == &gui && gui.isOwner());
        ++calls;
        if (info->exmsg->wParam == Hide) {
            assert(dialog.isVisible());
            dialog.setVisible(false);
        } else if (info->exmsg->wParam == Destroy) {
            assert(dialog.isVisible());
            dialog.destroy();
        }
        return Ex_Break;
    }

    // A sent message is dispatched inside PeekMessageW, even when the
    // requested range only covers mouse messages. The sender never waits.
    void send(Action action = Check) {
        const HWND handle = window.getHwnd();
        std::thread sender([handle, action] {
            assert(SendNotifyMessageW(handle, message, action, 0));
        });
        sender.join();
    }

    uint32 accept(ExTimer*, ExCbInfo*) {
        assert(ExThread::self() == &gui && gui.isOwner());
        assert(dialog.isActive() && dialog.isVisible());
        dialog.accept();
        return Ex_Break;
    }

    int32 run() {
        assert(ExThread::self() == &gui && gui.isOwner());
        window.init("test", 320, 240);
        const HINSTANCE instance = GetModuleHandleW(nullptr);
        const ATOM atom = ExWindow::initClass(instance);
        assert(atom);
        const HWND handle = CreateWindowExW(0, MAKEINTRESOURCEW(atom), L"test", 0,
            0, 0, 320, 240, HWND_MESSAGE, nullptr, instance, &window);
        assert(handle && window.getHwnd() == handle && window.addFilter(filter));
        dialog.initDialog(&window, "dialog");

        send();
        (void)exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST, handle);
        assert(calls == 1 && gui.isOwner());
        send();
        MSG msg{};
        (void)ExPeekMessage(msg);
        assert(calls == 2 && gui.isOwner());

        // The callback hides the dialog before begin() links its session.
        send(Hide);
        assert(!dialog.open() && calls == 3 && !ExDialog::active(window));
        ExTimer timer;
        timer.init(&gui, this, &Probe::accept);
        timer.start(0);
        send(Hide);
        assert(!dialog.exec(gui) && calls == 4 && timer.isActive());
        assert(!ExDialog::active(window) && gui.modalDepth() == 0);
        send();
        assert(dialog.exec(gui) && calls == 5 && !timer.isActive());
        assert(!ExDialog::active(window) && gui.modalDepth() == 0);
        timer.fini();

        const auto life = dialog.lifetime();
        send(Destroy);
        assert(!dialog.open() && calls == 6 && life.expired());
        assert(!ExDialog::active(window) && gui.modalDepth() == 0);

        PostQuitMessage(37);
        (void)exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST, handle);
        assert(PeekMessageW(&msg, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE));
        assert(msg.message == WM_QUIT && msg.wParam == 37 && gui.isOwner());
        window.removeFilter(filter);
        window.destroy();
        ExApp::collect();
        return 0;
    }
};

int32 run(void* data) {
    Probe probe(*static_cast<ExWatch*>(data));
    return probe.run();
}

} // namespace

int main(int, char** argv) {
    ExWatch app("App"), gui("Gui");
    assert(ExModule::init(&app, argv[0]) && app.init(8, 0));
    assert(app.enter() && run(&app) == 0 && app.leave());
    assert(ExApp::runGui(gui, run, &gui, 8) == 0);
    assert(app.fini());
    ExModule::fini();
    std::puts("Win32 message locks and dialog reentry passed");
}
