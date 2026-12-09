//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include <ethost.h>
#include <etwidget.h>

#include <X11/Xlib.h>

#include <array>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

namespace {

struct Size {
    int32 w;
    int32 h;
};

// The initial size and last resize are deliberately below the legacy 640x360 limit.
constexpr std::array<Size, 4> sizes{{ {520, 340}, {620, 390}, {560, 430}, {420, 275} }};
constexpr auto stepTimeout = std::chrono::seconds(5);
using Clock = std::chrono::steady_clock;

void hardTimeout(int) {
    // A synchronous Xlib call can block even when the loop's timer cannot run.
    constexpr char message[] = "x11_resize: X11 connection or event loop did not respond\n";
    (void)::write(STDERR_FILENO, message, sizeof(message) - 1);
    _exit(EXIT_FAILURE);
}

class PointerProbe final : public EtWidget {
public:
    static PointerProbe* create(EtScreen* parent) {
        auto* probe = new PointerProbe;
        (void)probe->setFlags(Ex_FreeMemory | Ex_Selectable);
        probe->uiInit(parent);
        probe->setGeometry(0, 0, 64, 64);
        return probe;
    }

    bool complete() const { return observed == 2U; }
    bool matched = true;

protected:
    uint32 onInput(ExCbInfo* info) override {
        if (info->type != Ex_CbButPress && info->type != Ex_CbButRelease) return Ex_Continue;
        const auto mask = static_cast<uint32>(info->exmsg->wParam) & (Ex_PtrModShift | Ex_PtrModCtrl);
        if (observed == 0U) matched = info->type == Ex_CbButPress && mask == Ex_PtrModShift;
        else if (observed == 1U) matched &= info->type == Ex_CbButRelease && mask == Ex_PtrModCtrl;
        ++observed;
        return Ex_Continue;
    }

private:
    unsigned observed = 0U;
};

class ResizeTest final : public EtHost {
public:
    ResizeTest(int argc, char* argv[]) : EtHost(argc, argv) {}

    bool checkSelection(bool legacyResize) {
        XWindowAttributes attrs{};
        if (!XGetWindowAttributes(ExApp::x11.display, window()->getHwnd(), &attrs)) {
            std::fprintf(stderr, "x11_resize: cannot read the host's X11 event mask\n");
            return false;
        }
        const bool redirect = (attrs.your_event_mask & ResizeRedirectMask) != 0;
        if ((attrs.your_event_mask & StructureNotifyMask) == 0 || redirect != legacyResize) {
            std::fprintf(stderr, "x11_resize: %s window selected mask 0x%lx; expected StructureNotify %s ResizeRedirect\n",
                         legacyResize ? "fixed" : "resizable", static_cast<unsigned long>(attrs.your_event_mask),
                         legacyResize ? "with" : "without");
            return false;
        }
        return true;
    }

    bool exercise(Display* peer) {
        sender = peer;
        nativeWindow = window()->getHwnd();
        screen = EtScreen::create(window());
        screen->setGeometry(0, 0, sizes[0].w, sizes[0].h);
        pointer = PointerProbe::create(screen);
        onResize = [this](int32 w, int32 h) {
            if (w == wanted().w && h == wanted().h) {
                resized = true;
                callbackCanvasOK = clientMatches();
            }
        };
        onCloseRequest = [] {
            std::fprintf(stderr, "x11_resize: test window was closed before completion\n");
            return true;
        };
        if (!exWatchDisp->enter()) {
            std::fprintf(stderr, "x11_resize: cannot lock the GUI event loop\n");
            return false;
        }
        deadline = Clock::now() + stepTimeout;
        ExTimer timer;
        timer.init(exWatchMain, this, &ResizeTest::poll);
        timer.start(25U, 25U);
        (void)ExMainLoop();
        timer.stop();
        (void)exWatchDisp->leave();
        onResize = nullptr;
        onCloseRequest = nullptr;
        sender = nullptr;
        return passed;
    }

protected:
    bool onX11Event(const void* event) override {
        const auto& e = *static_cast<const XEvent*>(event);
        if (sender != nullptr && e.type == ConfigureNotify && e.xconfigure.window == nativeWindow &&
            e.xconfigure.width == wanted().w && e.xconfigure.height == wanted().h) {
            configured = true;
        }
        return false;
    }

private:
    const Size& wanted() const { return sizes[step]; }

    bool clientMatches() const {
        const ExWindow* w = window();
        return w->area.w == wanted().w && w->area.h == wanted().h &&
               screen->getW() == wanted().w && screen->getH() == wanted().h &&
               w->canvas != nullptr && w->canvas->gc.bits != nullptr &&
               w->canvas->gc.width >= wanted().w && w->canvas->gc.height >= wanted().h;
    }

    bool queuePointerPair() const {
        XEvent event{};
        event.xbutton.display = sender;
        event.xbutton.window = nativeWindow;
        event.xbutton.root = DefaultRootWindow(sender);
        event.xbutton.same_screen = True;
        event.xbutton.x = event.xbutton.y = 20;
        event.xbutton.button = Button1;
        event.xbutton.type = ButtonPress;
        event.xbutton.state = ShiftMask;
        const bool press = XSendEvent(sender, nativeWindow, False, ButtonPressMask, &event) != 0;
        event.xbutton.type = ButtonRelease;
        event.xbutton.state = ControlMask | Button1Mask;
        const bool release = XSendEvent(sender, nativeWindow, False, ButtonReleaseMask, &event) != 0;
        // Make sure both events are pending before returning control to the host loop.
        XSync(sender, False);
        return press && release;
    }

    uint32 poll(ExTimer*, ExCbInfo*) {
        if (pointerQueued) {
            if (pointer->complete()) {
                passed = pointer->matched;
                if (!passed) std::fprintf(stderr, "x11_resize: queued pointer event modifiers were not preserved\n");
                quit(passed ? EXIT_SUCCESS : EXIT_FAILURE);
            } else if (Clock::now() >= deadline) {
                std::fprintf(stderr, "x11_resize: did not receive queued pointer events\n");
                quit(EXIT_FAILURE);
            }
            return Ex_Continue;
        }
        XWindowAttributes attrs{};
        if (!XGetWindowAttributes(sender, nativeWindow, &attrs)) {
            std::fprintf(stderr, "x11_resize: cannot read the native window geometry\n");
            quit(EXIT_FAILURE);
            return Ex_Continue;
        }
        if (attrs.map_state == IsViewable && attrs.width == wanted().w && attrs.height == wanted().h &&
            clientMatches() && (step == 0 || (configured && resized && callbackCanvasOK))) {
            if (step + 1 == sizes.size()) {
                deadline = Clock::now() + stepTimeout;
                pointerQueued = queuePointerPair();
                if (!pointerQueued) {
                    std::fprintf(stderr, "x11_resize: cannot queue pointer events\n");
                    quit(EXIT_FAILURE);
                }
                return Ex_Continue;
            }
            ++step;
            configured = resized = callbackCanvasOK = false;
            deadline = Clock::now() + stepTimeout;
            // A different X client must issue the request; the owner itself can bypass
            // ResizeRedirectMask and would not reproduce the window-manager failure.
            XResizeWindow(sender, nativeWindow, static_cast<unsigned>(wanted().w),
                          static_cast<unsigned>(wanted().h));
            XFlush(sender);
        } else if (Clock::now() >= deadline) {
            const ExWindow* w = window();
            std::fprintf(stderr,
                         "x11_resize: expected %dx%d; X11=%dx%d, client=%dx%d, Screen=%dx%d, "
                         "ConfigureNotify=%d, onResize=%d, callback canvas=%d\n",
                         wanted().w, wanted().h, attrs.width, attrs.height, w->area.w, w->area.h,
                         screen->getW(), screen->getH(), configured, resized, callbackCanvasOK);
            quit(EXIT_FAILURE);
        }
        return Ex_Continue;
    }

    Display* sender = nullptr;
    Window nativeWindow = None;
    EtScreen* screen = nullptr;
    PointerProbe* pointer = nullptr;
    std::size_t step = 0;
    Clock::time_point deadline;
    bool configured = false;
    bool resized = false;
    bool callbackCanvasOK = false;
    bool pointerQueued = false;
    bool passed = false;
};

} // namespace

int main(int argc, char* argv[]) {
    const char* display = std::getenv("DISPLAY");
    if (display == nullptr || *display == '\0') {
        std::fprintf(stderr, "x11_resize: DISPLAY is required\n");
        return EXIT_FAILURE;
    }
    std::signal(SIGALRM, hardTimeout);
    alarm(25);

    ResizeTest host(argc, argv);
    if (argc == 2 && std::strcmp(argv[1], "--fixed") == 0) {
        const bool passed = host.open("extkbldr X11 fixed window test", 680, 500) && host.checkSelection(true);
        if (passed) std::puts("x11_resize: fixed window's legacy event mask passed");
        return host.finish(passed ? EXIT_SUCCESS : EXIT_FAILURE);
    }
    if (!host.open("extkbldr X11 resize test", sizes[0].w, sizes[0].h, EtHost::Resizable) ||
        !host.checkSelection(false)) {
        return host.finish(EXIT_FAILURE);
    }
    Display* sender = XOpenDisplay(display);
    if (sender == nullptr) {
        std::fprintf(stderr, "x11_resize: cannot open a second connection to DISPLAY\n");
        return host.finish(EXIT_FAILURE);
    }
    const bool passed = host.exercise(sender);
    XCloseDisplay(sender);
    if (passed) std::puts("x11_resize: resizable event mask, native/client/canvas sizes and queued pointer modifiers passed");
    return host.finish(passed ? EXIT_SUCCESS : EXIT_FAILURE);
}
