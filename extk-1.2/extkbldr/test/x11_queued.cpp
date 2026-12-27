/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Xlib moves incoming events into its own queue whenever it waits on the
// connection, for example while XFlush sends a large frame. Such events no
// longer make the connection readable. The host must still handle them before
// the event loop blocks, instead of waiting for unrelated X input.

#include <ethost.h>
#include <etwidget.h>

#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>

#include <array>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

namespace {

constexpr unsigned width = 320;
constexpr unsigned height = 200;
constexpr unsigned limitSec = 3;

struct Shortcut {
    KeySym symbol;
    unsigned state;
    char32_t ch;
};

constexpr std::array<Shortcut, 7> shortcuts{{
    {XK_equal, ControlMask, U'='},
    {XK_equal, ControlMask | ShiftMask, U'='},
    {XK_minus, ControlMask, U'-'},
    {XK_0, ControlMask, U'0'},
    {XK_KP_Add, ControlMask, U'+'},
    {XK_KP_Subtract, ControlMask, U'-'},
    {XK_KP_0, ControlMask, U'0'},
}};

void queuedKeyTimeout(int) {
    constexpr char message[] =
        "x11_queued: a key event already in the Xlib queue was not handled before the loop blocked\n";
    (void)::write(STDERR_FILENO, message, sizeof(message) - 1);
    _exit(EXIT_FAILURE);
}

bool waitForWindow(Display* display, Window window) {
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + std::chrono::seconds(5);
    do {
        XWindowAttributes attr{};
        if (XGetWindowAttributes(display, window, &attr) && attr.map_state == IsViewable) {
            return true;
        }
        usleep(10000);
    } while (Clock::now() < deadline);
    std::fprintf(stderr, "x11_queued: no visible client window\n");
    return false;
}

// Sends key presses from another client, then lets the host connection read them
// into the Xlib queue without dispatching it, as a blocking XFlush would.
bool queueKeyPresses(Display* display, Window window) {
    Display* sender = XOpenDisplay(nullptr);
    if (sender == nullptr) {
        std::fprintf(stderr, "x11_queued: cannot open a second X connection\n");
        return false;
    }
    XEvent ev{};
    ev.xkey.type = KeyPress;
    ev.xkey.display = sender;
    ev.xkey.window = window;
    ev.xkey.root = DefaultRootWindow(sender);
    ev.xkey.subwindow = None;
    ev.xkey.time = CurrentTime;
    ev.xkey.same_screen = True;
    const auto send = [&](KeySym symbol, unsigned state) {
        ev.xkey.keycode = XKeysymToKeycode(sender, symbol);
        ev.xkey.state = state;
        return ev.xkey.keycode != 0 && XSendEvent(sender, window, False, KeyPressMask, &ev) != 0;
    };
    bool sent = true;
    for (const auto& key : shortcuts) {
        const auto numLock = key.symbol == XK_KP_0 ? XkbKeysymToModifiers(sender, XK_Num_Lock) : 0U;
        sent &= send(key.symbol, key.state | numLock);
    }
    sent &= send(XK_Down, 0);
    XSync(sender, False);
    XCloseDisplay(sender);
    // The round trip returns after the server delivered the key press to this
    // connection, so Xlib has read it into its queue and the socket is drained.
    XSync(display, False);
    const int queued = XEventsQueued(display, QueuedAlready);
    if (!sent || queued == 0) {
        std::fprintf(stderr, "x11_queued: could not stage a queued key press (sent=%d queued=%d)\n",
                     sent ? 1 : 0, queued);
        return false;
    }
    return true;
}

int runWindow() {
    if (!exWatchDisp || ExThread::self() != exWatchDisp || exWatchDisp == exWatchMain ||
        exWatchLast != exWatchDisp || !exWatchDisp->isOwner()) {
        std::fprintf(stderr, "x11_queued: expected a separate GUI watch\n");
        return EXIT_FAILURE;
    }

    EtHost host;
    if (!host.open("libextk X11 queued event test", width, height)) {
        return host.finish(EXIT_FAILURE);
    }
    ExWindow* window = host.window();
    Display* display = ExApp::x11.display;
    if (!waitForWindow(display, window->getHwnd())) return host.finish(EXIT_FAILURE);

    auto* screen = EtScreen::create(window);
    screen->setGeometry(0, 0, width, height);
    (void)window->flush();

    size_t received = 0;
    (void)host.onKey.link(host.lifetime(), [&host, &received](EtHost*, EtHostKey* offer) {
        if (ExThread::self() != exWatchDisp || !exWatchDisp->isOwner()) {
            std::fprintf(stderr, "x11_queued: key delivered outside the GUI watch\n");
            host.quit(EXIT_FAILURE);
            return;
        }
        const EtKey& key = offer->key;
        offer->consumed = true;
        if (received < shortcuts.size()) {
            const auto& expected = shortcuts[received];
            const auto mods = EtModCtrl | ((expected.state & ShiftMask) ? EtModShift : 0U);
            if (key.code != EtKeyCode::Char || key.ch != expected.ch || key.mods != mods || !key.text.empty()) {
                std::fprintf(stderr, "x11_queued: wrong translation for shortcut %zu (ch=%u mods=%u)\n",
                             received, static_cast<unsigned>(key.ch), key.mods);
                host.quit(EXIT_FAILURE);
                return;
            }
            ++received;
            return;
        }
        const bool handled = key.code == EtKeyCode::Down;
        if (handled) std::puts("x11_queued: queued shortcuts and arrow key handled without further X input");
        else std::fprintf(stderr, "x11_queued: unexpected key code %d\n", static_cast<int>(key.code));
        host.quit(handled ? EXIT_SUCCESS : EXIT_FAILURE);
    });
    if (!queueKeyPresses(display, window->getHwnd())) return host.finish(EXIT_FAILURE);

    // Without a wakeup the loop sleeps on the X socket, which nothing makes
    // readable again; the alarm turns that hang into a failure.
    std::signal(SIGALRM, queuedKeyTimeout);
    alarm(limitSec);
    return host.run();
}

} // namespace

int main(int argc, char* argv[]) {
    const char* name = std::getenv("DISPLAY");
    if (name == nullptr || *name == '\0') {
        std::fprintf(stderr, "x11_queued: DISPLAY is required\n");
        return EXIT_FAILURE;
    }
    EtHost app(argc, argv);
    const int rc = EtHost::runGui(runWindow);
    alarm(0);
    if (ExThread::self() != exWatchMain || ExApp::mainWnd || ExApp::x11.display) {
        std::fprintf(stderr, "x11_queued: incomplete GUI teardown\n");
        return app.finish(EXIT_FAILURE);
    }
    return app.finish(rc);
}
