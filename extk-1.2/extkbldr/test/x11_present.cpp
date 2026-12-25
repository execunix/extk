/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <ethost.h>
#include <etwidget.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

namespace {

constexpr unsigned width = 480;
constexpr unsigned height = 320;
constexpr unsigned patchSize = 8;

struct Colors {
    uint32 upper;
    uint32 lower;
};

// Saturated channels map to all bits of their native TrueColor masks at any depth.
constexpr Colors oldFrame{ 0xFFFF0000U, 0xFF00FFFFU };
constexpr Colors newFrame{ 0xFF0000FFU, 0xFFFFFF00U };

struct Probe {
    Window window = None;
    bool active = false;
    bool partial = false;
    bool intact = true;
    unsigned checks = 0;
    unsigned patches = 0;
} probe;

void hardTimeout(int) {
    constexpr char message[] = "x11_present: X11 connection or window did not respond\n";
    (void)::write(STDERR_FILENO, message, sizeof(message) - 1);
    _exit(EXIT_FAILURE);
}

bool waitForWindow(Display* display, Window window) {
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + std::chrono::seconds(5);
    do {
        XWindowAttributes attr{};
        if (XGetWindowAttributes(display, window, &attr) && attr.map_state == IsViewable &&
            attr.width == static_cast<int>(width) && attr.height == static_cast<int>(height)) {
            return true;
        }
        usleep(10000);
    } while (Clock::now() < deadline);
    std::fprintf(stderr, "x11_present: no visible %ux%u client window\n", width, height);
    return false;
}

unsigned long nativePixel(const XImage& image, uint32 color) {
    return ((color & 0x00FF0000U) != 0U ? image.red_mask : 0U) |
           ((color & 0x0000FF00U) != 0U ? image.green_mask : 0U) |
           ((color & 0x000000FFU) != 0U ? image.blue_mask : 0U);
}

bool expectFrame(Display* display, Window window, Colors expected, const char* when) {
    // This ordered round trip observes all earlier uploads on this connection.
    XImage* image = XGetImage(display, window, 0, 0, width, height, AllPlanes, ZPixmap);
    if (image == nullptr || (image->red_mask | image->green_mask | image->blue_mask) == 0U) {
        if (image != nullptr) XDestroyImage(image);
        std::fprintf(stderr, "x11_present: cannot read an RGB client image %s\n", when);
        return false;
    }
    const auto rgb = image->red_mask | image->green_mask | image->blue_mask;
    const auto upper = XGetPixel(image, width / 2, height / 4) & rgb;
    const auto lower = XGetPixel(image, width / 2, height * 3 / 4) & rgb;
    const auto wantedUpper = nativePixel(*image, expected.upper);
    const auto wantedLower = nativePixel(*image, expected.lower);
    XDestroyImage(image);
    if (upper != wantedUpper || lower != wantedLower) {
        std::fprintf(stderr, "x11_present: %s: upper=%#lx lower=%#lx, expected %#lx/%#lx\n",
                     when, upper, lower, wantedUpper, wantedLower);
        return false;
    }
    return true;
}

EtScreen* makeScreen(ExWindow* window, Colors colors) {
    auto* screen = EtScreen::create(window);
    screen->setGeometry(0, 0, width, height);
    const auto panel = [screen](int y, uint32 color) {
        auto* p = EtPanel::create(screen);
        p->setGeometry(0, y, width, height / 2);
        p->setBg(color);
    };
    panel(0, colors.upper);
    panel(height / 2, colors.lower);
    return screen;
}

EtPanel* makePatch(EtScreen* screen, int y, uint32 color) {
    auto* patch = EtPanel::create(screen);
    patch->setGeometry((width - patchSize) / 2, y - patchSize / 2, patchSize, patchSize);
    patch->setBg(color);
    return patch;
}

} // namespace

extern "C" int __real_XPutImage(Display*, Drawable, GC, XImage*, int, int, int, int, unsigned, unsigned);

extern "C" int __wrap_XPutImage(Display* display, Drawable dst, GC gc, XImage* image,
                               int srcX, int srcY, int dstX, int dstY, unsigned w, unsigned h) {
    if (probe.partial) {
        // The two separated patches must not be sent as their bounding box.
        ++probe.patches;
        probe.intact &= w == patchSize && h == patchSize && dst != probe.window;
        const int result = __real_XPutImage(display, dst, gc, image, srcX, srcY, dstX, dstY, w, h);
        probe.intact &= expectFrame(display, probe.window, newFrame, "during partial upload");
        return result;
    }
    if (!probe.active || w != width || h != height) {
        return __real_XPutImage(display, dst, gc, image, srcX, srcY, dstX, dstY, w, h);
    }
    // Force the intermediate server state that a large XPutImage can expose in the
    // normal application. The top half is sent; the lower half has not been sent yet.
    const unsigned split = h / 2;
    (void)__real_XPutImage(display, dst, gc, image, srcX, srcY, dstX, dstY, w, split);
    ++probe.checks;
    probe.intact &= expectFrame(display, probe.window, oldFrame, "mid-upload");
    return __real_XPutImage(display, dst, gc, image, srcX, srcY + static_cast<int>(split),
                           dstX, dstY + static_cast<int>(split), w, h - split);
}

int main(int argc, char* argv[]) {
    const char* name = std::getenv("DISPLAY");
    if (name == nullptr || *name == '\0') {
        std::fprintf(stderr, "x11_present: DISPLAY is required\n");
        return EXIT_FAILURE;
    }
    std::signal(SIGALRM, hardTimeout);
    alarm(15);

    EtHost host(argc, argv);
    if (!host.open("libextk X11 presentation test", width, height)) {
        return host.finish(EXIT_FAILURE);
    }
    ExWindow* window = host.window();
    Display* display = ExApp::x11.display;
    probe.window = window->getHwnd();
    if (!waitForWindow(display, probe.window)) return host.finish(EXIT_FAILURE);

    EtScreen* first = makeScreen(window, oldFrame);
    EtScreen* second = makeScreen(window, newFrame);
    auto* upper = makePatch(second, height / 4, newFrame.upper);
    auto* lower = makePatch(second, height * 3 / 4, newFrame.lower);
    second->setVisible(false);
    (void)window->flush();
    if (!expectFrame(display, probe.window, oldFrame, "before transition")) return host.finish(EXIT_FAILURE);

    first->setVisible(false);
    second->setVisible(true);
    probe.active = true;
    (void)window->flush();
    probe.active = false;

    const bool final = expectFrame(display, probe.window, newFrame, "after transition");
    if (probe.checks == 0U) std::fprintf(stderr, "x11_present: did not observe a full-frame upload\n");
    upper->setBg(oldFrame.upper);
    lower->setBg(oldFrame.lower);
    probe.partial = true;
    (void)window->flush();
    probe.partial = false;
    const bool patched = expectFrame(display, probe.window, oldFrame, "after partial upload");
    if (probe.patches != 2) std::fprintf(stderr, "x11_present: expected two patches, got %u\n", probe.patches);
    const bool ok = probe.checks > 0U && probe.patches == 2 && probe.intact && final && patched;
    if (ok) std::puts("x11_present: full and disjoint updates committed only after upload");
    return host.finish(ok ? EXIT_SUCCESS : EXIT_FAILURE);
}
