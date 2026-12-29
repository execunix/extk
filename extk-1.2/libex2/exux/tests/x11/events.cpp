/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extk2.h>
#include <exwproc.h>
#include <X11/keysym.h>
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
struct Watch final : ExWatch {
    Watch() : ExWatch("x11-events") {
        assert(evWake.init());
        exWatchDisp = this;
    }
    ~Watch() override { exWatchDisp = nullptr; }
};

std::vector<ExMsg> drain(Watch& watch)
{
    assert(onXeventSample(&watch, nullptr) == Ex_Continue);
    std::vector<ExMsg> messages;
    ExMsg em;
    while (ExPeekMessage(em)) messages.push_back(em);
    return messages;
}

// Put events directly in Xlib's queue without making the socket readable.
void queue(std::initializer_list<XEvent> events)
{
    auto* const display = ExApp::x11.display;
    for (auto it = events.end(); it != events.begin();) {
        XEvent event = *--it;
        event.xany.display = display;
        XPutBackEvent(display, &event);
    }
}

XEvent key(Window window, int type, KeySym sym, unsigned int state = 0)
{
    XEvent event{};
    event.xkey.type = type;
    event.xkey.window = window;
    event.xkey.keycode = XKeysymToKeycode(ExApp::x11.display, sym);
    assert(event.xkey.keycode);
    event.xkey.state = state;
    event.xkey.time = 42;
    return event;
}

void keyboard(Watch& watch, Window window)
{
    auto* const display = ExApp::x11.display;
    const XEvent down = key(window, KeyPress, XK_a, ShiftMask);
    queue({down, down, key(window, KeyRelease, XK_a), key(window, KeyPress, XK_Tab, ShiftMask),
           key(window, KeyRelease, XK_Tab), key(window, KeyPress, XK_F9, ControlMask),
           key(window, KeyRelease, XK_F9), key(window, KeyPress, XK_space),
           key(window, KeyRelease, XK_space)});
    epoll_event ready{};
    ready.data.fd = ConnectionNumber(display) + 1;
    ready.events = EPOLLIN;
    assert(onXeventSample(&watch, &ready) == Ex_Continue && exMsgList.empty());
    --ready.data.fd;
    assert(onXeventSample(&watch, &ready) == Ex_Continue);
    const auto m = drain(watch);
    assert(m.size() == 12);
    assert(m[0].message == WM_KEYDOWN && m[0].wParam == 'A' && m[0].time == 42);
    assert(m[1].message == WM_CHAR && m[1].wParam == 'A');
    assert(m[2].message == WM_KEYDOWN && (m[2].lParam & 0x40000000LL));
    assert(m[4].message == WM_KEYUP && m[4].wParam == 'A');
    assert(m[5].wParam == VK_TAB && (m[5].lParam & Ex_KeyModShift));
    assert(m[7].wParam == VK_F9 && (m[7].lParam & Ex_KeyModCtrl));
    assert(m[9].wParam == VK_SPACE && m[10].message == WM_CHAR && m[10].wParam == ' ');
    assert(m[11].message == WM_KEYUP && m[11].wParam == VK_SPACE);

    // A burst larger than the entire ExMsg queue must not lose the final key-up.
    for (int i = 0; i < 105; ++i) queue({down, key(window, KeyRelease, XK_a)});
    const auto first = drain(watch);
    const auto last = drain(watch);
    assert(first.size() == exMsgList.capacity() && first.size() + last.size() == 315);
    assert(last.back().message == WM_KEYUP);
}

XEvent button(Window window, int type, unsigned int button)
{
    XEvent e{};
    e.xbutton.type = type;
    e.xbutton.window = window;
    e.xbutton.button = button;
    e.xbutton.state = ShiftMask | ControlMask;
    e.xbutton.x = -3;
    e.xbutton.y = 14;
    e.xbutton.time = 57;
    return e;
}

void pointer(Watch& watch, Window a, Window b)
{
    XEvent move{};
    move.xmotion.type = MotionNotify;
    move.xmotion.window = a;
    move.xmotion.x = 11;
    XEvent latest = move;
    latest.xmotion.x = 15;
    XEvent shift = latest;
    shift.xmotion.state = ShiftMask;
    queue({move, latest, shift, button(b, ButtonPress, Button3), button(b, ButtonRelease, Button3),
           button(a, ButtonPress, Button2), button(a, ButtonRelease, Button2),
           button(a, ButtonPress, Button4), button(a, ButtonRelease, Button4),
           button(a, ButtonPress, Button5), button(b, ButtonPress, 6), button(b, ButtonPress, 7),
           button(a, ButtonPress, Button1), button(a, ButtonRelease, Button1)});
    const auto m = drain(watch);
    assert(m.size() == 12);
    assert(m[0].message == WM_MOUSEMOVE && m[0].pt.x == 15 && m[1].wParam == Ex_PtrModShift);
    assert(m[2].hwnd == b && m[2].message == WM_RBUTTONDOWN && m[3].message == WM_RBUTTONUP);
    assert(m[2].pt.x == -3 && m[2].pt.y == 14 && m[2].lParam == MAKELPARAM(-3, 14));
    assert(m[2].time == 57 && m[3].wParam == (Ex_PtrModShift | Ex_PtrModCtrl));
    assert(m[4].message == WM_MBUTTONDOWN && m[5].message == WM_MBUTTONUP);
    assert(m[6].message == WM_MOUSEWHEEL && HIWORD(m[6].wParam) == WHEEL_DELTA);
    assert(m[7].message == WM_MOUSEWHEEL && int16(HIWORD(m[7].wParam)) == -WHEEL_DELTA);
    assert(m[8].message == WM_MOUSEHWHEEL && int16(HIWORD(m[8].wParam)) == -WHEEL_DELTA);
    assert(m[9].message == WM_MOUSEHWHEEL && HIWORD(m[9].wParam) == WHEEL_DELTA);
    assert(m[10].message == WM_LBUTTONDOWN && m[11].message == WM_LBUTTONUP);
}

void notifications(Watch& watch, ExWindow& window, Window b)
{
    const Window a = window.getHwnd();
    XEvent expose{};
    expose.xexpose.type = Expose;
    expose.xexpose.window = b;
    XEvent more = expose;
    more.xexpose.count = 1;
    XEvent size{};
    size.xconfigure.type = ConfigureNotify;
    size.xconfigure.window = size.xconfigure.event = a;
    size.xconfigure.width = 720;
    size.xconfigure.height = 400;
    XEvent latest = size;
    latest.xconfigure.width = 800;
    XEvent moved = latest;
    moved.xconfigure.x = 27;
    moved.xconfigure.y = 15;
    XEvent out{};
    out.xfocus.type = FocusOut;
    out.xfocus.window = a;
    queue({more, expose, size, latest, out, moved});
    auto m = drain(watch);
    assert(m.size() == 5 && m[0].message == WM_PAINT && m[0].hwnd == b);
    assert(m[1].message == WM_MOVE && m[1].hwnd == a);
    assert(m[2].message == WM_SIZE && m[2].sz.equal(800, 400));
    assert(m[3].message == WM_KILLFOCUS);
    assert(m[4].message == WM_MOVE && m[4].pt == ExPoint(27, 15));
    window.setPressed(&window);
    window.setCapture(&window);
    bool cancelled = false;
    window.addFilter([](void* data, ExWindow*, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message != WM_LBUTTONUP) return Ex_Continue;
        *static_cast<bool*>(data) = info->exmsg->flag == Ex_PtrCancelled;
        return Ex_Remove;
    }, &cancelled);
    (void)DefWndProc(m[3]);
    assert(cancelled && !window.getCapture() && !window.getPressed());
}

void closeWindows(Watch& watch, ExWindow& main, ExWindow& other)
{
    const auto& x11 = ExApp::x11;
    const Window a = main.getHwnd(), b = other.getHwnd();
    XEvent close{};
    close.xclient.type = ClientMessage;
    close.xclient.window = b;
    close.xclient.message_type = x11.wm_atom[ExApp::WM_PROTOCOLS];
    close.xclient.format = 32;
    close.xclient.data.l[0] = x11.wm_atom[ExApp::WM_DELETE_WINDOW];
    XEvent invalid = close;
    invalid.xclient.format = 8;
    queue({invalid, close});
    auto m = drain(watch);
    assert(m.size() == 1 && m[0].hwnd == b && m[0].message == WM_CLOSE);
    other.addFilter([](void*, ExWindow*, ExCbInfo* info) -> uint32 {
        return info->exmsg->message == WM_CLOSE ? Ex_Break | Ex_Remove : Ex_Continue;
    }, static_cast<void*>(nullptr));
    (void)DefWndProc(m[0]);
    assert(other.getHwnd() == b);
    (void)DefWndProc(m[0]);
    assert(!other.getHwnd() && ExApp::mainWnd == &main && !watch.getHalt());
    ExApp::collect();
    XSync(x11.display, False);
    for (auto& em : drain(watch)) (void)DefWndProc(em);
    assert(exMsgList.empty() && !exWndProcMap.search(b));
    int destroyed = 0;
    bool reclaimed = false;
    assert(main.setReclaimer(&reclaimed, [](void* owner, ExWidget*) noexcept {
        *static_cast<bool*>(owner) = true;
    }));
    main.addFilter([](void* data, ExWindow* window, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_DESTROY) {
            ++*static_cast<int*>(data);
            assert(!window->getHwnd());
            (void)window->destroy();
            ExApp::collect(); // Reentry must not reclaim the current sender.
        }
        return Ex_Continue;
    }, &destroyed);
    XDestroyWindow(x11.display, a);
    XSync(x11.display, False);
    for (auto& em : drain(watch)) (void)DefWndProc(em);
    ExMsg quit;
    assert(ExPeekMessage(quit) && quit.message == WM_QUIT && !ExPeekMessage(quit));
    assert(destroyed == 1 && !main.getHwnd() && !ExApp::mainWnd && !exWndProcMap.search(a));
    assert(!reclaimed);
    ExApp::collect();
    assert(reclaimed);
}
}

int main()
{
    Watch watch;
    assert(ExApp::initX11(&watch));
    ExWindow main, other;
    main.init("primary", 800, 480);
    other.init("secondary", 640, 360);
    ExApp::mainWnd = &main;
    assert(main.showWindow(0UL) && other.showWindow(0UL));
    XSync(ExApp::x11.display, True);
    (void)drain(watch);
    keyboard(watch, main.getHwnd());
    pointer(watch, main.getHwnd(), other.getHwnd());
    notifications(watch, main, other.getHwnd());
    closeWindows(watch, main, other);
    assert(ExApp::finiX11(&watch));
    assert(onXeventSample(&watch, nullptr) == Ex_Continue);
    std::puts("X11 event tests passed");
}
