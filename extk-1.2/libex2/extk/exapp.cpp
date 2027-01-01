/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exwatch.h"
#include "exmodule.h"
#include "exapp.h"
#include <exception>
#ifdef CONF_X11
#include "exiconv.h"
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <deque>
#include <map>
#endif

// app private variables
//
uint32 ex_but_timer_default_initial = 250;
uint32 ex_but_timer_default_repeat = 100;
uint32 ex_key_timer_default_initial = 250;
uint32 ex_key_timer_default_repeat = 100;

uint32 ex_but_timer_instant_initial = 0;
uint32 ex_but_timer_instant_repeat = 0;
uint32 ex_key_timer_instant_initial = 0;
uint32 ex_key_timer_instant_repeat = 0;

// app private functions
//

// app APIs
//

// app context variables
//

// app context functions
//

// app message constants
//

// class ExApp
//
const char*  ExApp::appName = "ExApp";
ExWindow*    ExApp::mainWnd = nullptr;
#ifdef WIN32
HINSTANCE    ExApp::hInstance = 0;
HINSTANCE    ExApp::hPrevInstance = 0;
LPSTR        ExApp::lpCmdLine = NULL;
int32        ExApp::nCmdShow = 0;
#endif
#ifdef __linux__
int32        ExApp::argc = 0;
char**       ExApp::argv = nullptr;
#endif
#ifdef CONF_X11
ExApp::EnvX11 ExApp::x11 = {
    .wm_atom = { None },
    .display = nullptr,
    .visual = nullptr,
    .screen = -1,
    .depth = 0,
    .root = None,
    .ximg = nullptr,
};
#endif // CONF_X11
ExSize       ExApp::smSize(0);                  // SystemMetrics
ExTimer      ExApp::but_timer;
ExTimer      ExApp::key_timer;
uint64       ExApp::key_flags = 0UL;
uint32       ExApp::key_state = 0U;
int32        ExApp::button_x[2];                /* The last 2 button click positions. */
int32        ExApp::button_y[2];
uint32       ExApp::double_click_distance;      /* Maximum distance between clicks in pixels */
uint32       ExApp::double_click_count;
uint32       ExApp::button_react_delay;
uint64       ExApp::button_click_time[2];       /* The last 2 button click times. */
uint32       ExApp::double_click_time;          /* Maximum time between clicks in microseconds */
uint32       ExApp::button_number[2];           /* The last 2 buttons to be pressed. */
ExWidget*    ExApp::button_widget[2];           /* The last 2 widgets to receive button presses. */
ExWindow*    ExApp::button_window[2];           /* The last 2 windows to receive button presses. */
#ifdef OSAL_WIN32
uint32       ExApp::regAppMsgIndex = 0x8000U;   // WM_APP 0x8000
#endif

namespace {
struct GuiRun {
    ExWatch& gui;
    int32 (*entry)(void*);
    void* data;
    const ExHookProc previous = gui.hookProcess;
    ExWatch* const last = exWatchLast;
    bool started = false;
    int32 result = EXIT_FAILURE;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    std::exception_ptr error{};
#endif

    uint32 process(uint32) {
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
        try {
#endif
            result = entry(data);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
        } catch (...) {
            error = std::current_exception();
        }
#endif
        // Completion must wake main even when its inbox is full.
        (void)exWatchMain->setHalt();
        return 0U;
    }

    void finish() {
        if (started) {
            // fini() signals the worker and joins before releasing its I/O.
            exassert2(gui.fini(), "cannot join GUI thread");
            started = false;
            exMsgList.clear(); // discard input from this session
        }
    }

    ~GuiRun() {
        finish();
        exWatchDisp = exWatchMain;
        exWatchLast = last;
        gui.hookProcess = previous;
    }
};
}

int32 ExApp::runGui(ExWatch& gui, int32 (*entry)(void*), void* data, size_t maxIomux)
{
    ExWatch* const main = exWatchMain;
    if (!entry || !main || ExThread::self() != main || main->isOwner() ||
        !main->inbox || main->modalTop || ExIsHalt(main->getHalt()) || mainWnd || &gui == main ||
        gui.getState() != ExThread::State::Idle || gui.inbox || gui.isOwner() ||
        gui.modalTop || exWatchDisp != main || !maxIomux) return EXIT_FAILURE;

    // Publish both roles before creating the worker. Never hold a watch lock
    // across the join, including when an application callback throws.
    GuiRun run{gui, entry, data};
    gui.hookProcess = ExHookProc(&run, &GuiRun::process);
    exWatchDisp = exWatchLast = &gui;
    run.started = gui.init(maxIomux);
    if (!run.started) return EXIT_FAILURE;
    {
        const ExAutoLock lock(main->mutex);
        (void)main->process();
    }
    run.finish();
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    if (run.error) std::rethrow_exception(run.error);
#endif
    return run.result;
}

int32 ExMainLoop()
{
    if (!exWatchDisp || !exWatchDisp->ownsModalThread()) return EXIT_FAILURE;
    return static_cast<int32>(exWatchDisp->guiloop(ExHookProc::Process));
}

void ExQuitMainLoop()
{
    if (!exWatchDisp) return;
    // PostQuitMessage targets the caller. A split GUI must also be stoppable
    // by the I/O thread and when either queue is full.
    if (exWatchDisp != exWatchMain && exWatchDisp->getState() == ExThread::State::Joinable) {
        (void)exWatchDisp->setHalt();
        return;
    }
#ifdef WIN32
    PostQuitMessage(EXIT_SUCCESS);
#else
    if (!ExEmitMessage(WM_QUIT, EXIT_SUCCESS)) (void)exWatchDisp->setHalt();
#endif
}

void ExApp::addCollectWidget(ExWidget* widget)
{
    if (widget) deleteWidgets.push(widget->collectNode, widget);
}

void ExApp::addCollectWindow(ExWindow* window)
{
    if (window) detachWindows.push(window->detachNode, window);
}

void ExApp::collect()
{
    // A nested GUI loop must not reclaim a sender still walking a subtree.
    static bool active = false;
    if (active || destroyDepth) return;
    struct Scope {
        bool& active;
        ~Scope() noexcept { active = false; }
    } scope{active};
    active = true;
    for (;;) {
        // A callback can post more closes. Drain them before recycling widgets.
        while (auto* w = detachWindows.pop()) {
            dprint1("collectWindow %s\n", w->getName());
            w->destroy();
        }
        auto* w = deleteWidgets.pop();
        if (!w) break;
        dprint1("collectWidget %s\n", w->getName());
        if (auto fn = w->reclaim) {
            void* owner = w->reclaimOwner;
            w->reclaim = nullptr;
            w->reclaimOwner = nullptr;
            fn(owner, w); // May return the slot to its owner. No further access.
        } else {
            delete w;
        }
    }
}

void ExApp::fini(int32 retCode)
{
    dprint("%s(%d)\n", _func_, retCode);
    exassert2(ExThread::self() == exWatchMain, _fileline_); // trap
#ifdef WIN32
    // When the system window manager closed the app, mainWnd was destroyed.
    #if 1 // It's not essential, but it's better to keep it clean.
    if (ExApp::mainWnd != nullptr) { // When the halt flag is set inside the app.
        ExApp::mainWnd->destroy();
        ExApp::collect();
    }
    #endif
    ExModule::fini();
    ExitProcess(retCode);
#endif // WIN32
#ifdef __linux__
    ExModule::fini();
    exit(retCode);
#endif // __linux__
}

#ifdef WIN32
void ExApp::init(ExWatch* self,
                 HINSTANCE hInstance,
                 HINSTANCE hPrevInstance,
                 LPSTR lpCmdLine,
                 int32 nCmdShow)
{
    // init lib
    exassert2(ExModule::init(self), "ExModule::init failed");

    // init args
    ExApp::hInstance = hInstance;
    ExApp::hPrevInstance = hPrevInstance;
    ExApp::lpCmdLine = lpCmdLine;
    ExApp::nCmdShow = nCmdShow;

    // init vars
#if 1
    smSize.w = GetSystemMetrics(SM_CXSCREEN);
    smSize.h = GetSystemMetrics(SM_CYSCREEN);
#else
    HDC hdc = GetDC(GetDesktopWindow());
    if (hdc != NULL) {
        smSize.w = GetDeviceCaps(hdc, HORZRES);
        smSize.h = GetDeviceCaps(hdc, VERTRES);
    }
#endif
    dprint("%s() width=%d height=%d\n", _func_, smSize.w, smSize.h);

    if (ExWindow::initClass(hInstance) == 0) {
        dprint1("%s() initClass(0x%p) failed.\n", _func_, hInstance);
    }
}
#endif // WIN32

#ifdef __linux
void ExApp::init(ExWatch* self, int argc, char* argv[])
{
    // init lib
    const std::string_view pathname = argc > 0 && argv && argv[0] ? argv[0] : "";
    exassert2(ExModule::init(self, pathname), "ExModule::init failed");

    // init args
    ExApp::argc = argc;
    ExApp::argv = argv;

    // init vars
    smSize.w = 0; // tbd
    smSize.h = 0; // tbd

    dprint("%s() width=%d height=%d\n", _func_, smSize.w, smSize.h);
}
#endif // __linux

#ifdef CONF_X11
namespace {
// Only the X11 reader owns these objects. Widget and window lifetimes belong
// to the GUI thread, so the reader posts window IDs, never widget pointers.
struct X11Input {
    XIM im = nullptr;
    XIC ic = nullptr;
    Window focused = None;
    bool initialized = false;
    std::array<uint32, 256> pressed{};
    std::deque<ExMsg> pending;
    std::map<Window, ExRect> geometry;

    void blur()
    {
        if (ic) {
            XUnsetICFocus(ic);
            XDestroyIC(ic);
            ic = nullptr;
        }
        focused = None;
        pressed.fill(0U);
    }

    void focus(Display* display, Window window)
    {
        if (focused == window) return;
        blur();
        focused = window;
        if (!initialized) {
            initialized = true;
            Bool supported = False;
            XkbSetDetectableAutoRepeat(display, True, &supported);
            if (XSupportsLocale() && XSetLocaleModifiers("")) {
                im = XOpenIM(display, nullptr, nullptr, nullptr);
            }
        }
        if (im) {
            // Commit-only input for ordinary windows. Toolkit editors own their
            // own XIC and handle preedit callbacks in their separate event loop.
            ic = XCreateIC(im, XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
                           XNClientWindow, window, XNFocusWindow, window, nullptr);
            if (ic) {
                long mask = 0;
                XWindowAttributes attributes{};
                if (!XGetICValues(ic, XNFilterEvents, &mask, nullptr) && mask &&
                    XGetWindowAttributes(display, window, &attributes)) {
                    XSelectInput(display, window, attributes.your_event_mask | mask);
                }
                XSetICFocus(ic);
            }
        }
    }

    void close()
    {
        blur();
        if (im) XCloseIM(im);
        im = nullptr;
        initialized = false;
        pending.clear();
        geometry.clear();
    }

    // Keep the remainder of a long XIM commit in order if the GUI FIFO fills.
    bool postPending()
    {
        while (!pending.empty()) {
            const ExMsg& msg = pending.front();
            if (!ExPostMessage(msg, msg.message == WM_MOUSEMOVE)) return false;
            pending.pop_front();
        }
        return true;
    }

    void key(XKeyEvent& event);
    void translate(XEvent& event);
};

X11Input x11Input;

uint32 virtualKey(KeySym sym, KeySym base) noexcept
{
    if (base >= XK_a && base <= XK_z) return 'A' + (base - XK_a);
    if (base >= XK_A && base <= XK_Z) return base;
    if (base >= XK_0 && base <= XK_9) return base;
    switch (base) {
        case XK_semicolon: return VK_OEM_1;
        case XK_equal: case XK_plus: return VK_OEM_PLUS;
        case XK_comma: return VK_OEM_COMMA;
        case XK_minus: return VK_OEM_MINUS;
        case XK_period: return VK_OEM_PERIOD;
        case XK_slash: return VK_OEM_2;
        case XK_grave: return VK_OEM_3;
        case XK_bracketleft: return VK_OEM_4;
        case XK_backslash: return VK_OEM_5;
        case XK_bracketright: return VK_OEM_6;
        case XK_apostrophe: return VK_OEM_7;
    }
    if (sym >= XK_F1 && sym <= XK_F24) return VK_F1 + (sym - XK_F1);
    if (sym >= XK_KP_0 && sym <= XK_KP_9) return VK_NUMPAD0 + (sym - XK_KP_0);
    switch (sym) {
        case XK_BackSpace: return VK_BACK;
        case XK_Tab: case XK_ISO_Left_Tab: case XK_KP_Tab: return VK_TAB;
        case XK_Return: case XK_KP_Enter: return VK_RETURN;
        case XK_Escape: return VK_ESCAPE;
        case XK_space: case XK_KP_Space: return VK_SPACE;
        case XK_Home: case XK_KP_Home: return VK_HOME;
        case XK_End: case XK_KP_End: return VK_END;
        case XK_Left: case XK_KP_Left: return VK_LEFT;
        case XK_Right: case XK_KP_Right: return VK_RIGHT;
        case XK_Up: case XK_KP_Up: return VK_UP;
        case XK_Down: case XK_KP_Down: return VK_DOWN;
        case XK_Prior: case XK_KP_Prior: return VK_PRIOR;
        case XK_Next: case XK_KP_Next: return VK_NEXT;
        case XK_Insert: case XK_KP_Insert: return VK_INSERT;
        case XK_Delete: case XK_KP_Delete: return VK_DELETE;
        case XK_Clear: case XK_KP_Begin: return VK_CLEAR;
        case XK_KP_Add: return VK_ADD;
        case XK_KP_Subtract: return VK_SUBTRACT;
        case XK_KP_Multiply: return VK_MULTIPLY;
        case XK_KP_Divide: return VK_DIVIDE;
        case XK_KP_Decimal: return VK_DECIMAL;
        case XK_KP_Separator: return VK_SEPARATOR;
        case XK_Shift_L: case XK_Shift_R: return VK_SHIFT;
        case XK_Control_L: case XK_Control_R: return VK_CONTROL;
        case XK_Alt_L: case XK_Alt_R: case XK_Meta_L: case XK_Meta_R: return VK_MENU;
        case XK_Super_L: return VK_LWIN;
        case XK_Super_R: return VK_RWIN;
        case XK_Caps_Lock: return VK_CAPITAL;
        case XK_Num_Lock: return VK_NUMLOCK;
        case XK_Scroll_Lock: return VK_SCROLL;
        case XK_Menu: return VK_APPS;
        case XK_Hangul: return VK_HANGUL;
        case XK_Hangul_Hanja: return VK_HANJA;
        case XK_Print: return VK_SNAPSHOT;
        case XK_Pause: return VK_PAUSE;
        case XK_Help: return VK_HELP;
        default: return VK_NULL;
    }
}

void X11Input::key(XKeyEvent& event)
{
    const bool down = event.type == KeyPress;
    const KeySym base = event.keycode ? XLookupKeysym(&event, 0) : NoSymbol;
    KeySym sym = base;
    std::u32string chars;
    if (down && ic && event.window == focused) {
        std::string buffer(64, '\0');
        Status status = XLookupNone;
        int size = Xutf8LookupString(ic, &event, buffer.data(), buffer.size(), &sym, &status);
        if (status == XBufferOverflow && size > 0) {
            buffer.resize(size);
            size = Xutf8LookupString(ic, &event, buffer.data(), size, &sym, &status);
        }
        if (status == XLookupChars || status == XLookupNone) sym = NoSymbol;
        if (size > 0 && (status == XLookupChars || status == XLookupBoth)) {
            (void)exUtf8ToU32(std::string_view(buffer.data(), size), chars);
        }
    } else if (down) {
        // XLookupString returns Latin-1. Unicode keysyms carry the scalar directly.
        char text[32];
        const int count = XLookupString(&event, text, sizeof(text), &sym, nullptr);
        if (sym >= 0x01000100UL && sym <= 0x0110ffffUL) {
            const char32_t ch = sym & 0xffffffU;
            if (ch < 0xd800 || ch > 0xdfff) chars.push_back(ch);
        } else {
            for (int i = 0; i < count; ++i) chars.push_back(static_cast<uint8>(text[i]));
        }
    }

    const bool shift = (event.state & ShiftMask) || sym == XK_ISO_Left_Tab;
    const int64 mods = (shift ? Ex_KeyModShift : 0) |
                       ((event.state & ControlMask) ? Ex_KeyModCtrl : 0) |
                       ((event.state & Mod1Mask) ? Ex_KeyModAlt : 0);
    const uint32 time = static_cast<uint32>(event.time);
    if (event.keycode && event.keycode < pressed.size()) {
        uint32& held = pressed[event.keycode];
        const uint32 vk = held ? held : (sym == NoSymbol ? 0 : virtualKey(sym, base));
        if (vk) {
            const int64 flags = down ? (held ? 0x40000000LL : 0LL) : 0xc0000000LL;
            pending.emplace_back(event.window, down ? WM_KEYDOWN : WM_KEYUP, vk, mods | flags);
            pending.back().time = time;
        }
        held = down ? vk : 0U;
    }
    if (sym == NoSymbol || !(event.state & (ControlMask | Mod1Mask))) {
        for (const char32_t ch : chars) {
            if (ch < U' ' || (ch >= 0x7f && ch <= 0x9f)) continue;
            pending.emplace_back(event.window, WM_CHAR, ch, mods);
            pending.back().time = time;
        }
    }
}

uint32 pointerState(unsigned int state) noexcept
{
    return ((state & ShiftMask) ? Ex_PtrModShift : 0U) |
           ((state & ControlMask) ? Ex_PtrModCtrl : 0U) |
           ((state & Button1Mask) ? 0x01U : 0U) |
           ((state & Button2Mask) ? 0x10U : 0U) |
           ((state & Button3Mask) ? 0x02U : 0U);
}

void X11Input::translate(XEvent& event)
{
    const auto& x11 = ExApp::x11;
    if (event.type == MappingNotify) {
        XRefreshKeyboardMapping(&event.xmapping);
        return;
    }
    const Window window = event.xany.window;
    if (!window || window == x11.root) return; // None would route to the main window.
    const auto pointer = [&](int32 code, int x, int y, Time time, uint32 state) {
        pending.emplace_back(window, code, state, MAKELPARAM(x, y));
        pending.back().pt.set(x, y);
        pending.back().time = static_cast<uint32>(time);
    };
    switch (event.type) {
        case KeyPress:
        case KeyRelease:
            key(event.xkey);
            break;
        case ButtonPress:
        case ButtonRelease: {
            const auto& b = event.xbutton;
            const bool down = event.type == ButtonPress;
            uint32 state = pointerState(b.state);
            int32 code;
            switch (b.button) {
                case Button1: code = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; break;
                case Button2: code = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; break;
                case Button3: code = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; break;
                case Button4: case Button5: case 6: case 7: {
                    if (!down) return;
                    const int delta = (b.button == Button4 || b.button == 7) ? WHEEL_DELTA : -WHEEL_DELTA;
                    code = b.button <= Button5 ? WM_MOUSEWHEEL : WM_MOUSEHWHEEL;
                    pointer(code, b.x, b.y, b.time, MAKEWPARAM(state, delta));
                    return;
                }
                default: return;
            }
            // X11 supplies the state before the transition, WM_* uses the state after it.
            const uint32 button = pointerState(Button1Mask << (b.button - Button1));
            state = down ? state | button : state & ~button;
            pointer(code, b.x, b.y, b.time, state);
            break;
        }
        case MotionNotify: {
            const auto& m = event.xmotion;
            pointer(WM_MOUSEMOVE, m.x, m.y, m.time, pointerState(m.state));
            break;
        }
        case EnterNotify:
        case LeaveNotify: {
            const auto& c = event.xcrossing;
            if (c.detail != NotifyInferior && c.mode == NotifyNormal) {
                pointer(event.type == EnterNotify ? WM_MOUSEMOVE : WM_MOUSELEAVE,
                        c.x, c.y, c.time, pointerState(c.state));
            }
            break;
        }
        case FocusIn:
        case FocusOut:
            if (event.xfocus.mode == NotifyGrab || event.xfocus.mode == NotifyUngrab ||
                event.xfocus.detail == NotifyInferior) break;
            if (event.type == FocusIn) focus(x11.display, window);
            else if (window == focused) blur();
            pending.emplace_back(window, event.type == FocusIn ? WM_SETFOCUS : WM_KILLFOCUS);
            break;
        case Expose:
            if (!event.xexpose.count) pending.emplace_back(window, WM_PAINT);
            break;
        case GraphicsExpose:
            if (!event.xgraphicsexpose.count) pending.emplace_back(window, WM_PAINT);
            break;
        case MapNotify:
        case UnmapNotify:
            if (window != (event.type == MapNotify ? event.xmap.window : event.xunmap.window)) break;
            if (event.type == UnmapNotify && window == focused) blur();
            pending.emplace_back(window, WM_SHOWWINDOW, event.type == MapNotify);
            break;
        case ConfigureNotify: {
            const auto& c = event.xconfigure;
            if (window != c.window || c.width <= 0 || c.height <= 0) break;
            auto [entry, first] = geometry.try_emplace(window, c.x, c.y, c.width, c.height);
            ExRect& previous = entry->second;
            if (first || c.x != previous.x || c.y != previous.y) {
                pending.emplace_back(window, WM_MOVE, 0U, MAKELPARAM(c.x, c.y));
                pending.back().pt.set(c.x, c.y);
            }
            if (first || c.width != previous.w || c.height != previous.h) {
                pending.emplace_back(window, WM_SIZE, SIZE_RESTORED, MAKELPARAM(c.width, c.height));
                pending.back().sz.set(c.width, c.height);
            }
            previous.set(c.x, c.y, c.width, c.height);
            break;
        }
        case ResizeRequest: {
            const auto& r = event.xresizerequest;
            if (r.width > 0 && r.height > 0) {
                // ResizeRedirectMask intercepts a request. ConfigureNotify confirms the result.
                XResizeWindow(x11.display, window, r.width, r.height);
            }
            break;
        }
        case ClientMessage: {
            const auto& c = event.xclient;
            if (c.message_type != x11.wm_atom[ExApp::WM_PROTOCOLS] || c.format != 32) break;
            const Atom protocol = static_cast<Atom>(c.data.l[0]);
            if (protocol == x11.wm_atom[ExApp::WM_DELETE_WINDOW]) {
                pending.emplace_back(window, WM_CLOSE);
            } else if (protocol == x11.wm_atom[ExApp::WM_TAKE_FOCUS]) {
                XWindowAttributes attributes{};
                if (XGetWindowAttributes(x11.display, window, &attributes) && attributes.map_state == IsViewable) {
                    XSetInputFocus(x11.display, window, RevertToParent, static_cast<Time>(c.data.l[1]));
                }
            }
            break;
        }
        case DestroyNotify:
            if (window == event.xdestroywindow.window) {
                if (window == focused) blur();
                geometry.erase(window);
                pending.emplace_back(window, WM_DESTROY);
            }
            break;
    }
}
} // namespace

static int32 x_error_handler(Display* d, XErrorEvent* e)
{
    char buffer[256];
    XGetErrorText(d, e->error_code, buffer, 256);
    dprint("X-ERR %u request=%u resource=0x%lx: %s\n",
           e->error_code, e->request_code, e->resourceid, buffer);
    return 0;
}

bool ExApp::initX11(ExWatch* watch)
{
    int32 r = -1;
    if (!XInitThreads()) {
        dprint("XInitThreads() failed\n");
    }
    button_click_time[0] = ExGetTickCount();
    button_click_time[1] = ExGetTickCount();
    do {
        XSetErrorHandler(x_error_handler);

        // connect to the display
        const char* const disp = getenv("DISPLAY");
        x11.display = XOpenDisplay((disp == nullptr) ? ":0.0" : disp);
        dprint("XOpenDisplay(0)=0x%p\n", x11.display);
        if (x11.display == nullptr) {
            break;
        }
        // get display info : "$ xwininfo"
        x11.screen = XDefaultScreen(x11.display);
        dprint("XDefaultScreen()=%d\n", x11.screen);
        x11.depth = XDefaultDepth(x11.display, x11.screen);
        dprint("XDefaultDepth()=%d\n", x11.depth);
        if (!(x11.depth == 32 || x11.depth == 24)) {
            dprint("Check your X Server Configuration!!!\n");
            dprint("This program requires a 24- or 32-bit screen.\n");
            break;
        }
        x11.visual = XDefaultVisual(x11.display, x11.screen);
        dprint("visual=0x%p, visual_class=%d\n", x11.visual, x11.visual->c_class);
        if (x11.visual->c_class != TrueColor) {
            dprint("Check your X Server Configuration!!!\n");
            dprint("This program requires TrueColor Visual Type.\n");
            break;
        }
        // get root window
        x11.root = XDefaultRootWindow(x11.display);
        dprint("XDefaultRootWindow()=%ld\n", x11.root);
        if (x11.root == None) {
            dprint("Cannot find root window.\n");
            break;
        }
        // A bare X server may have no window manager to intern these atoms first.
        x11.wm_atom[ExApp::WM_PROTOCOLS] = XInternAtom(x11.display, "WM_PROTOCOLS", False);
        x11.wm_atom[ExApp::WM_TAKE_FOCUS] = XInternAtom(x11.display, "WM_TAKE_FOCUS", False);
        x11.wm_atom[ExApp::WM_SAVE_YOURSELF] = XInternAtom(x11.display, "WM_SAVE_YOURSELF", False); // deprecated
        x11.wm_atom[ExApp::WM_DELETE_WINDOW] = XInternAtom(x11.display, "WM_DELETE_WINDOW", False);
        // The caller chooses one event reader for this connection.
        r = 0;
    } while (false);
    if (r != 0) {
        (void)finiX11(watch);
    }
    return r == 0;
}

bool ExApp::finiX11(ExWatch* /*watch*/)
{
    if (x11.display) {
        x11Input.close();
        XCloseDisplay(x11.display);
        x11.display = nullptr;
        x11.visual = nullptr;
        x11.root = None;
    }
    return true;
}

uint32 onXeventSample(void* data, const epoll_event* ev)
{
    auto* const watch = static_cast<ExWatch*>(data);
    Display* const display = ExApp::x11.display;
    if (!watch || !display || !exWatchDisp || (ev && ev->data.fd != ConnectionNumber(display))) {
        return Ex_Continue;
    }
    if (ev && (ev->events & (EPOLLERR | EPOLLHUP))) {
        // Do not enter a blocking Xlib read on a failed connection.
        ExQuitMainLoop();
        return Ex_Halt;
    }

    while (x11Input.postPending() && XPending(display)) {
        XEvent event{};
        XNextEvent(display, &event);
        if (XFilterEvent(&event, None)) continue;
        // Preserve order across windows, modifiers and input transitions.
        if (event.type == ConfigureNotify) {
            while (XEventsQueued(display, QueuedAlready)) {
                XEvent next{};
                XPeekEvent(display, &next);
                if (next.type != ConfigureNotify || next.xconfigure.window != event.xconfigure.window ||
                    next.xconfigure.event != event.xconfigure.event) break;
                XNextEvent(display, &event);
            }
        }
        x11Input.translate(event);
    }
    return Ex_Continue;
}
#else // !CONF_X11
bool ExApp::initX11(ExWatch* watch)
{
    return true;
}

bool ExApp::finiX11(ExWatch* watch)
{
    return true;
}
#endif // CONF_X11
