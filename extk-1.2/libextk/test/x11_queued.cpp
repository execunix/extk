/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Xlib moves incoming events into its own queue whenever it waits on the
// connection, for example while XFlush sends a large frame. Such events no
// longer make the connection readable. The host must still handle them before
// the event loop blocks, instead of waiting for unrelated X input.

#include <ethost.h>
#include <etwidget.h>

#include <X11/Xlib.h>
#include <X11/keysym.h>

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

namespace {

constexpr unsigned width = 320;
constexpr unsigned height = 200;
constexpr unsigned limitSec = 3;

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

// Sends a key press from another client, then lets the host connection read it
// into the Xlib queue without dispatching it, as a blocking XFlush would.
bool queueKeyPress(Display* display, Window window) {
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
    ev.xkey.keycode = XKeysymToKeycode(sender, XK_Down);
    const bool sent = ev.xkey.keycode != 0 && XSendEvent(sender, window, False, KeyPressMask, &ev) != 0;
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

} // namespace

int main(int argc, char* argv[]) {
    const char* name = std::getenv("DISPLAY");
    if (name == nullptr || *name == '\0') {
        std::fprintf(stderr, "x11_queued: DISPLAY is required\n");
        return EXIT_FAILURE;
    }

    EtHost host(argc, argv);
    if (!host.open("libextk X11 queued event test", width, height)) {
        return host.finish(EXIT_FAILURE);
    }
    ExWindow* window = host.window();
    Display* display = ExApp::x11.display;
    if (!waitForWindow(display, window->getHwnd())) return host.finish(EXIT_FAILURE);

    auto* screen = EtScreen::create(window);
    screen->setGeometry(0, 0, width, height);
    (void)window->flush();

    bool handled = false;
    host.onKey = [&host, &handled](const EtKey& key) {
        handled = key.code == EtKeyCode::Down;
        if (handled) {
            std::puts("x11_queued: key press left in the Xlib queue was handled without further X input");
        } else {
            std::fprintf(stderr, "x11_queued: unexpected key code %d\n", static_cast<int>(key.code));
        }
        host.quit(handled ? EXIT_SUCCESS : EXIT_FAILURE);
        return true;
    };
    if (!queueKeyPress(display, window->getHwnd())) return host.finish(EXIT_FAILURE);

    // Without a wakeup the loop sleeps on the X socket, which nothing makes
    // readable again; the alarm turns that hang into a failure.
    std::signal(SIGALRM, queuedKeyTimeout);
    alarm(limitSec);
    return host.run(); // ends the process through finish()
}
