/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exhost.h>
#include <exbasic.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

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

class PointerProbe final : public ExBasic {
public:
    static PointerProbe* create(ExScreen* parent) {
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

class ResizeTest final : public ExHost {
public:
    ResizeTest() = default;
    ResizeTest(int argc, char* argv[]) : ExHost(argc, argv) {}

    bool checkTitle(const std::string& expected) const {
        Display* display = ExApp::x11.display;
        const Window wnd = window()->getHwnd();
        const Atom name = XInternAtom(display, "_NET_WM_NAME", True);
        const Atom utf8 = XInternAtom(display, "UTF8_STRING", True);
        XTextProperty title{};
        const bool exact = name != None && utf8 != None && XGetTextProperty(display, wnd, &title, name) &&
                           title.encoding == utf8 && title.format == 8 && title.nitems == expected.size() &&
                           std::memcmp(title.value, expected.data(), expected.size()) == 0;
        if (title.value) XFree(title.value);

        XTextProperty legacy{};
        char** decoded = nullptr;
        int count = 0;
        const bool readable = XGetWMName(display, wnd, &legacy) &&
                              Xutf8TextPropertyToTextList(display, &legacy, &decoded, &count) == Success &&
                              count == 1 && expected == decoded[0];
        if (decoded) XFreeStringList(decoded);
        if (legacy.value) XFree(legacy.value);
        if (!exact || !readable) {
            std::fprintf(stderr, "x11_resize: title mismatch (_NET_WM_NAME=%d WM_NAME=%d)\n", exact, readable);
        }
        return exact && readable;
    }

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

    bool exercise(Display* peer, bool fixed) {
        sender = peer;
        fixedSize = fixed;
        nativeWindow = window()->getHwnd();
        screen = ExScreen::create(window());
        screen->setGeometry(0, 0, sizes[0].w, sizes[0].h);
        pointer = PointerProbe::create(screen);
        (void)onResize.link(lifetime(), [this](ExHost*, const ExHostSize* size) {
            if (size->width == wanted().w && size->height == wanted().h) {
                resized = true;
                callbackCanvasOK = clientMatches();
            }
        });
        (void)onCloseRequest.link(lifetime(), [this](ExHost*, ExHostClose*) {
            passed = closeQueued;
            if (!passed) std::fprintf(stderr, "x11_resize: test window was closed before completion\n");
        });
        deadline = Clock::now() + stepTimeout;
        ExTimer timer;
        timer.init(exWatchDisp, this, &ResizeTest::poll);
        timer.start(25U, 25U);
        const int rc = ExHost::mainLoop();
        timer.stop();
        onResize.unlink();
        onCloseRequest.unlink();
        sender = nullptr;
        return rc == EXIT_SUCCESS && passed;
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
               w->canvas != nullptr && w->canvas->fbo.bits != nullptr &&
               w->canvas->fbo.width >= wanted().w && w->canvas->fbo.height >= wanted().h;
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

    bool queueClose() const {
        // Query without creating atoms. A bare Xvfb server has no window
        // manager to create them on behalf of the client.
        const Atom protocols = XInternAtom(sender, "WM_PROTOCOLS", True);
        const Atom wmDelete = XInternAtom(sender, "WM_DELETE_WINDOW", True);
        Atom* offered = nullptr;
        int count = 0;
        bool advertised = false;
        if (protocols != None && wmDelete != None && XGetWMProtocols(sender, nativeWindow, &offered, &count)) {
            for (int i = 0; i < count; ++i) {
                if (offered[i] == wmDelete) advertised = true;
            }
            XFree(offered);
        }
        if (!advertised) {
            std::fprintf(stderr, "x11_resize: client did not advertise WM_DELETE_WINDOW\n");
            return false;
        }
        XEvent event{};
        event.xclient.type = ClientMessage;
        event.xclient.display = sender;
        event.xclient.window = nativeWindow;
        event.xclient.message_type = protocols;
        event.xclient.format = 32;
        event.xclient.data.l[0] = static_cast<long>(wmDelete);
        event.xclient.data.l[1] = CurrentTime;
        if (!XSendEvent(sender, nativeWindow, False, NoEventMask, &event)) {
            std::fprintf(stderr, "x11_resize: cannot send WM_DELETE_WINDOW\n");
            return false;
        }
        XFlush(sender);
        return true;
    }

    uint32 poll(ExTimer*, ExCbInfo*) {
        if (closeQueued) {
            if (Clock::now() >= deadline) {
                std::fprintf(stderr, "x11_resize: WM_DELETE_WINDOW did not end the GUI loop\n");
                passed = false;
                quit(EXIT_FAILURE);
            }
            return Ex_Continue;
        }
        if (pointerQueued) {
            if (pointer->complete()) {
                if (!pointer->matched) {
                    std::fprintf(stderr, "x11_resize: queued pointer event modifiers were not preserved\n");
                    quit(EXIT_FAILURE);
                } else {
                    deadline = Clock::now() + stepTimeout;
                    closeQueued = queueClose();
                    if (!closeQueued) quit(EXIT_FAILURE);
                }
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
            // Even a fixed window must process the initial WM_SIZE before the
            // native, client and canvas sizes can be compared reliably.
            if (fixedSize || step + 1 == sizes.size()) {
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
    ExScreen* screen = nullptr;
    PointerProbe* pointer = nullptr;
    std::size_t step = 0;
    Clock::time_point deadline;
    bool configured = false;
    bool fixedSize = false;
    bool resized = false;
    bool callbackCanvasOK = false;
    bool pointerQueued = false;
    bool closeQueued = false;
    bool passed = false;
};

int runWindow(ResizeTest& host, const char* display, bool fixed) {
    const std::string initial = "extkbldr X11 창 크기";
    const std::string changed = "extkbldr - 편집 — 새 문서 *";
    if (!host.open(initial, sizes[0].w, sizes[0].h, fixed ? 0U : ExHost::Resizable) ||
        !host.checkSelection(fixed) || !host.checkTitle(initial)) {
        return host.finish(EXIT_FAILURE);
    }
    if (host.window()->setTitle("\xED\xA0\x80") || host.window()->setTitle(std::string("a\0b", 3)) ||
        !host.checkTitle(initial)) return host.finish(EXIT_FAILURE);
    host.setTitle(changed);
    if (!host.checkTitle(changed)) return host.finish(EXIT_FAILURE);
    Display* sender = XOpenDisplay(display);
    if (sender == nullptr) {
        std::fprintf(stderr, "x11_resize: cannot open a second connection to DISPLAY\n");
        return host.finish(EXIT_FAILURE);
    }
    const bool passed = host.exercise(sender, fixed);
    XCloseDisplay(sender);
    if (passed) std::printf("x11_resize: %s event mask, sizes, pointer modifiers and WM_DELETE_WINDOW passed\n",
                            fixed ? "fixed" : "resizable");
    return host.finish(passed ? EXIT_SUCCESS : EXIT_FAILURE);
}

} // namespace

int main(int argc, char* argv[]) {
    const char* display = std::getenv("DISPLAY");
    if (display == nullptr || *display == '\0') {
        std::fprintf(stderr, "x11_resize: DISPLAY is required\n");
        return EXIT_FAILURE;
    }
    std::signal(SIGALRM, hardTimeout);
    alarm(25);

    if (argc == 2 && std::strcmp(argv[1], "--fixed") == 0) {
        ResizeTest host(argc, argv); // Exercise the original owning host as well.
        return runWindow(host, display, true);
    }
    ExHost app(argc, argv);
    return app.finish(ExHost::runGui([display] {
        ResizeTest host;
        return runWindow(host, display, false);
    }));
}
