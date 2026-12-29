/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "osal/osal.h"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <utility>
#include <exapp.h>
#include <exdebug.h>
#include <exiconv.h>
#include <exmemory.h>
#ifdef __linux__
#include <linux/fb.h>
#include <linux/input.h>
#include <sys/mman.h>
#ifdef CONF_X11
#include <X11/keysym.h>
#endif // CONF_X11
#endif // __linux__
#include "watch.h"
#include "appdemo2.h"
#include "env.h"
#ifdef __linux__
#include "view/wndmain.h"
#endif

namespace demo2 {

// WatchGui
//

uint32 WatchGui::on_commands(ExWatch*, const void*)
{
    command_timer.start(1U, 1U);
    return Ex_Continue;
}

#ifdef __linux__

static const char* const FB0DEV_NAME = "/dev/fb0";
static const char* const EV2DEV_NAME = "/dev/input/event2";

#ifdef CONF_X11

static constexpr int32 x11_min_width = 640;
static constexpr int32 x11_min_height = 360;

/**
 * @brief X11 키 심벌을 앱이 처리하는 가상 키 코드로 변환한다.
 *
 * 탭, 방향키와 같은 탐색 키는 키패드 변형도 같은 코드로 대응시킨다.
 * 문자 입력은 호출자가 X11 문자열 변환 결과를 이용해 별도로 전달한다.
 * @param key X11에서 해석한 키 심벌.
 * @return 대응하는 `VK_*` 코드 또는 지원하는 코드가 없을 때 0.
 */
static uint32 x11_key(const KeySym key) noexcept
{
    switch (key) {
        case XK_BackSpace: return VK_BACK;
        case XK_Tab:
        case XK_ISO_Left_Tab:
        case XK_KP_Tab: return VK_TAB;
        case XK_Return:
        case XK_KP_Enter: return VK_RETURN;
        case XK_space:
        case XK_KP_Space: return VK_SPACE;
        case XK_Escape: return VK_ESCAPE;
        case XK_Home:
        case XK_KP_Home: return VK_HOME;
        case XK_End:
        case XK_KP_End: return VK_END;
        case XK_Delete:
        case XK_KP_Delete: return VK_DELETE;
        case XK_Prior:
        case XK_KP_Prior: return VK_PRIOR;
        case XK_Next:
        case XK_KP_Next: return VK_NEXT;
        case XK_Left:
        case XK_KP_Left: return VK_LEFT;
        case XK_Right:
        case XK_KP_Right: return VK_RIGHT;
        case XK_Up:
        case XK_KP_Up: return VK_UP;
        case XK_Down:
        case XK_KP_Down: return VK_DOWN;
        case XK_F1: return VK_F1;
        case XK_F2: return VK_F2;
        case XK_F3: return VK_F3;
        case XK_F4: return VK_F4;
        case XK_F6: return VK_F6;
        default: return 0U;
    }
}

// Keep the untranslated tail in Xlib and buffer at most one translated event,
// including the rest of a multi-character XIM commit.
void WatchGui::postX11(const ExMsg& message)
{
    if (!x11_pending.empty() || !ExPostMessage(message)) {
        x11_pending.push_back(message);
    }
}

static ExMsg x11_pointer(const Window window, const int32 message, const int32 x, const int32 y, const Time time)
{
    ExMsg em(window, message, 0U, MAKELPARAM(x, y));
    em.pt = ExPoint(x, y);
    em.time = static_cast<uint32>(time ? time : ExGetTickCount() / 1000U);
    return em;
}

/**
 * @brief 대기 중인 X11 이벤트를 읽고 libex2 메시지로 넘긴다.
 *
 * 키 맵과 메인 윈도우의 입력, 노출, 크기, 닫기 통지를 처리한다. 연속 이동과 크기
 * 통지는 최신 값으로 합치며, 최소 크기보다 작으면 크기를 다시 요청한다.
 * @param[in] ev watch가 전달하는 준비 통지. Xlib 버퍼를 직접 읽을 때는 널을 전달한다.
 * @return 대기 중인 X11 이벤트를 처리한 뒤 @c Ex_Continue.
 */
uint32 WatchGui::on_x11(ExWatch*, const epoll_event* /*ev*/)
{
    const ExApp::EnvX11& x11 = ExApp::x11;
    const Window window = ExApp::mainWnd->getHwnd();
    while (!x11_pending.empty() || XPending(x11.display) > 0) {
        if (!x11_pending.empty()) {
            if (!ExPostMessage(x11_pending.front())) break;
            x11_pending.pop_front();
            continue;
        }
        XEvent event;
        XNextEvent(x11.display, &event);
        if (inputMethod.filterX11(&event)) continue;
        if (event.type == MappingNotify) {
            (void)XRefreshKeyboardMapping(&event.xmapping);
            continue;
        }
        if (event.xany.window != window) {
            continue;
        }
        switch (event.type) {
            case KeyPress:
            case KeyRelease: {
                KeySym keysym = NoSymbol;
                const auto text = inputMethod.lookupX11(&event.xkey, keysym);
                const uint32 key = x11_key(keysym);
                if (key != 0U) {
                    const bool shift = (event.xkey.state & ShiftMask) || (keysym == XK_ISO_Left_Tab);
                    const int32 message = event.type == KeyPress ? WM_KEYDOWN : WM_KEYUP;
                    postX11(ExMsg(window, message, key, shift ? KEY_MOD_SHIFT : 0LL));
                }
                if (!text.empty() && (keysym == NoSymbol || !(event.xkey.state & (ControlMask | Mod1Mask)))) {
                    std::u32string chars;
                    if (exUtf8ToU32(text, chars)) {
                        // Keep the queue order with key events. XIM commits bypass the local keyboard.
                        const bool direct = keysym == NoSymbol || chars.size() > 1;
                        for (char32_t ch : chars) {
                            postX11(ExMsg(window, WM_CHAR, ch, direct ? 1LL : 0LL));
                        }
                    }
                }
                break;
            }
            case ButtonPress:
            case ButtonRelease:
                if (event.xbutton.button == Button1) {
                    const int32 message = (event.type == ButtonPress) ? WM_LBUTTONDOWN : WM_LBUTTONUP;
                    postX11(x11_pointer(window, message, event.xbutton.x, event.xbutton.y, event.xbutton.time));
                } else if ((event.type == ButtonPress) &&
                           ((event.xbutton.button == Button4) || (event.xbutton.button == Button5))) {
                    const int64 rows = event.xbutton.button == Button4 ? -3LL : 3LL;
                    ExMsg message(window, WM_APP_LIST_WHEEL, 0U, rows);
                    message.pt = ExPoint(event.xbutton.x, event.xbutton.y);
                    postX11(message);
                }
                break;
            case MotionNotify: {
                // Keep the newest consecutive sample without moving it past a press or release.
                while (XPending(x11.display) > 0) {
                    XEvent next;
                    XPeekEvent(x11.display, &next);
                    if ((next.type != MotionNotify) || (next.xmotion.window != window)) {
                        break;
                    }
                    XNextEvent(x11.display, &event);
                }
                postX11(x11_pointer(window, WM_MOUSEMOVE, event.xmotion.x, event.xmotion.y, event.xmotion.time));
                break;
            }
            case Expose:
                if (event.xexpose.count == 0) {
                    postX11(ExMsg(window, WM_PAINT));
                }
                break;
            case ConfigureNotify: {
                // Consecutive ConfigureNotify events only need the latest size.
                while (XPending(x11.display) > 0) {
                    XEvent next;
                    XPeekEvent(x11.display, &next);
                    if ((next.type != ConfigureNotify) || (next.xconfigure.window != window)) {
                        break;
                    }
                    XNextEvent(x11.display, &event);
                }
                const ExSize size(event.xconfigure.width, event.xconfigure.height);
                const ExSize minimum(std::max(x11_min_width, size.w),
                                     std::max(x11_min_height, size.h));
                if (minimum != size) {
                    // Size hints are advisory, including when no window manager is running.
                    if (minimum != x11_min_size_request) {
                        x11_min_size_request = minimum;
                        (void)XResizeWindow(x11.display, window, minimum.w, minimum.h);
                    }
                    break;
                }
                x11_min_size_request = ExSize(0);
                ExMsg message(window, WM_SIZE);
                message.sz = size;
                postX11(message);
                break;
            }
            case ClientMessage:
                if ((event.xclient.message_type == x11.wm_atom[ExApp::WM_PROTOCOLS]) &&
                    (event.xclient.format == 32) &&
                    (static_cast<Atom>(event.xclient.data.l[0]) == x11.wm_atom[ExApp::WM_DELETE_WINDOW])) {
                    ExQuitMainLoop();
                }
                break;
            default:
                break;
        }
    }
    return Ex_Continue;
}

/**
 * @brief 윈도우 생성 시 크기 변경 통지를 받도록 X11 윈도우를 설정한다.
 *
 * X 서버가 윈도우 크기를 변경할 수 있도록 이벤트 마스크를 조정하고 최소 크기
 * 힌트를 설정한다. 현재 윈도우 속성을 얻으면 X11 이벤트 감시를 시작할 수 있다고 표시한다.
 * @param window 설정할 네이티브 윈도우의 libex2 객체.
 * @param cbinfo 현재 윈도우 메시지를 담은 필터 콜백 정보.
 * @return @c WM_CREATE 에서는 한 번만 동작하도록 @c Ex_Remove, 그 밖에는 @c Ex_Continue.
 */
uint32 WatchGui::configureX11Window(ExWindow* window, ExCbInfo* cbinfo)
{
    if (cbinfo->exmsg->message != WM_CREATE) {
        return Ex_Continue;
    }

    Display* const display = ExApp::x11.display;
    const Window handle = window->getHwnd();
    XWindowAttributes attributes{};
    if (XGetWindowAttributes(display, handle, &attributes)) {
        // Let the server resize the window and report the actual new dimensions.
        const long events = (attributes.your_event_mask & ~ResizeRedirectMask) | StructureNotifyMask;
        (void)XSelectInput(display, handle, events);
        XSizeHints hints{};
        hints.flags = PMinSize;
        hints.min_width = x11_min_width;
        hints.min_height = x11_min_height;
        XSetWMNormalHints(display, handle, &hints);
        inputMethod.open(*window);
        x11_window_configured = true;
    }
    return Ex_Remove;
}

/**
 * @brief X11 연결을 GUI Watch에 등록하고 이미 대기 중인 이벤트를 처리한다.
 *
 * 네이티브 윈도우 설정이 끝나고 메인 윈도우가 등록된 뒤 호출한다.
 * 성공하면 연결 파일 디스크립터가 준비될 때 `on_x11()`이 호출된다.
 * @return 연결을 등록했으면 참, 윈도우 설정이 끝나지 않았거나 등록에 실패하면 거짓.
 */
bool WatchGui::startX11Events()
{
    if (!x11_window_configured) {
        dprint1("%s: cannot configure the X11 window\n", _func_);
        return false;
    }
    const int32 fd = ConnectionNumber(ExApp::x11.display);
    if (!ioAdd(x11Handler, fd)) {
        dprint1("%s: cannot register X11 fd %d\n", _func_, fd);
        return false;
    }
    // Xlib can already have buffered events from creating the window.
    (void)on_x11(this, nullptr);
    return true;
}

/**
 * @brief Xlib가 미리 읽어 둔 이벤트를 GUI 메시지로 전달한다.
 *
 * X11 연결의 파일 디스크립터에서 이미 읽힌 이벤트는 epoll 통지 없이
 * Xlib 내부에 남을 수 있다. 로컬 버퍼에 이벤트가 있으면 직접 처리한다.
 */
void WatchGui::drainBufferedX11Events()
{
    // Xlib can read input while it sends drawing requests. Those events have
    // already left the socket, so epoll no longer sees them as readable.
    if (!x11_pending.empty() || XEventsQueued(ExApp::x11.display, QueuedAlready) > 0) {
        (void)on_x11(this, nullptr);
    }
}

#endif // CONF_X11

/**
 * @brief 보고된 터치가 이어지지 못할 때 접촉 상태를 초기화한다.
 *
 * GUI에 누름을 전달한 상태라면 화면 밖으로 향하는 취소용 뗌 메시지를 보낸다.
 * 장치와 GUI의 접촉 상태를 모두 해제하고 마지막으로 보고한 위치를 복원한다.
 */
void WatchGui::cancel_touch()
{
    if (reported_touch_down) {
        // Release outside the window so libex2 clears its press and repeat
        // timer without activating the widget under the interrupted touch.
        (void)CancelPtrEvent();
    }
    reported_touch_down = false;
    touch_down = false;
    touch_pos = reported_touch_pos;
}

// Keep the raw position and button state across reads. evdev only reports
// changed axes, and a release report may have no position at all.
/**
 * @brief evdev 리포트를 읽어 접촉 전환과 이동을 GUI 메시지로 전달한다.
 *
 * 좌표와 누름 상태를 리포트 사이에 보관한다. @c SYN_REPORT 에서
 * 접촉 상태가 달라졌으면 누름 또는 뗌을 보내고, 좌표만 바뀌면 이동을 보낸다.
 * @c SYN_DROPPED 에서는 진행 중인 터치를 취소하고 다음 리포트 끝에서 축 값을
 * 다시 읽는다. 읽기가 중단되면 장치를 감시 목록에서 제거한다.
 * 큐가 가득 차면 읽기를 멈춘다. 남은 입력은 메시지 처리 후 다음 @c EPOLLIN 에서 읽는다.
 * @param ev 준비된 터치 장치의 파일 디스크립터를 담은 epoll 이벤트.
 * @return 이번에 읽을 수 있는 이벤트를 처리한 뒤 @c Ex_Continue.
 */
uint32 WatchGui::on_ev2dev(ExWatch*, const epoll_event* const ev)
{
    exassert2(ev->data.fd == ev2dev_fd, _fileline_);

    struct QueueGuard {
        QueueGuard() { (void)exMsgList.enter(); }
        ~QueueGuard() { (void)exMsgList.leave(); }
    };
    while (true) {
        // One nonblocking read can produce at most one GUI event. Keep its
        // slot available through the recursive ExPostMessage call, including
        // a release or cancellation. Level-triggered EPOLLIN resumes the read.
        const QueueGuard guard;
        if (exMsgList.is_full()) {
            break;
        }
        struct input_event ev2;
        const ssize_t rsize = read(ev2dev_fd, &ev2, sizeof(ev2));
        if ((rsize < 0) && (errno == EINTR)) {
            continue;
        }
        if ((rsize < 0) && ((errno == EAGAIN) || (errno == EWOULDBLOCK))) {
            break;
        }
        if (rsize != ssizeof(ev2)) {
            dprint("%s: touch device read stopped (size %d).\n", _func_,
                   static_cast<int32>(rsize));
            cancel_touch();
            (void)ioDel(ev2dev_fd);
            (void)close(ev2dev_fd);
            ev2dev_fd = -1;
            break;
        }
        dprint(env.dp_evt, "%s: type:%d code:%d value:%d\n", _func_,
               ev2.type, ev2.code, ev2.value);

        if ((ev2.type == EV_SYN) && (ev2.code == SYN_DROPPED)) {
            cancel_touch();
            touch_sync_lost = true;
        } else if (touch_sync_lost) {
            // The rest of this report is unreliable. Recover the axes at
            // the next report boundary and wait for a new touch to press.
            if ((ev2.type == EV_SYN) && (ev2.code == SYN_REPORT)) {
                struct input_absinfo x;
                struct input_absinfo y;
                if ((ioctl(ev2dev_fd, EVIOCGABS(touch_x_axis), &x) == 0) &&
                    (ioctl(ev2dev_fd, EVIOCGABS(touch_y_axis), &y) == 0)) {
                    touch_pos.set(x.value, y.value);
                    reported_touch_pos = touch_pos;
                }
                touch_sync_lost = false;
            }
        } else if ((ev2.type == EV_KEY) && (ev2.code == BTN_TOUCH)) {
            touch_down = (ev2.value != 0);
        } else if (ev2.type == EV_ABS) {
            if (ev2.code == touch_x_axis) {
                touch_pos.x = ev2.value;
            } else if (ev2.code == touch_y_axis) {
                touch_pos.y = ev2.value;
            }
        } else if ((ev2.type == EV_SYN) && (ev2.code == SYN_REPORT)) {
            if (touch_down != reported_touch_down) {
                const int32 message = touch_down ? WM_LBUTTONDOWN : WM_LBUTTONUP;
                if (EmitTouchEvent(message, touch_pos)) {
                    reported_touch_down = touch_down;
                }
            } else if (touch_pos != reported_touch_pos) {
                (void)EmitTouchEvent(WM_MOUSEMOVE, touch_pos);
            }
            reported_touch_pos = touch_pos;
        }
    }
    ev_serial++;
    return 0U;
}

// Keep the callback on the long-lived GUI watch. The opaque argument carries
// only a session number, never an address into a previous window.
bool WatchGui::postFrame(uint32 session)
{
    return post(frameHandler, reinterpret_cast<const void*>(static_cast<uintptr_t>(session)));
}

uint32 WatchGui::on_frame(ExWatch*, const void* data)
{
    const auto session = static_cast<uint32>(reinterpret_cast<uintptr_t>(data));
    if (ExApp::mainWnd) static_cast<WndMain*>(ExApp::mainWnd)->presentFrame(session);
    return Ex_Continue;
}

// Probe the frame buffer and map it. env.fb0_bits stays null on any failure,
// LcdOut::init() then refuses to start and the app exits with a message
// instead of drawing into a null surface.
/**
 * @brief 32비트 fb0의 크기와 행 바이트 수를 읽어 화면 메모리를 매핑한다.
 *
 * 드라이버가 제공한 행 간격을 우선 사용한다. 한 줄의 바이트 수와 화면 높이로
 * 매핑 범위를 정하며, 성공한 주소를 출력기가 사용할 환경 값에 보관한다.
 * @return 쓰기 가능한 프레임버퍼 매핑을 확보했으면 참.
 */
bool WatchGui::open_fb0dev()
{
    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;

    fb0dev_fd = open(FB0DEV_NAME, O_RDWR);
    if (fb0dev_fd < 0) {
        fb0dev_fd = -1;
        dprint("open(%s) fail. %s\n", FB0DEV_NAME, exstrerr());
        return false;
    }
    if ((ioctl(fb0dev_fd, FBIOGET_VSCREENINFO, &vinfo) != 0) ||
        (ioctl(fb0dev_fd, FBIOGET_FSCREENINFO, &finfo) != 0)) {
        dprint("ioctl(%s) fail. %s\n", FB0DEV_NAME, exstrerr());
        return false;
    }
    env.fb0_w = static_cast<int32>(vinfo.xres);
    env.fb0_h = static_cast<int32>(vinfo.yres);
    env.fb0_bpp = static_cast<int32>(vinfo.bits_per_pixel);
    // Use the driver reported stride, a padded line is common and computing
    // it from the width gives a sheared image.
    env.fb0_bpl = static_cast<int32>(finfo.line_length);
    if (env.fb0_bpl <= 0) {
        env.fb0_bpl = (env.fb0_bpp * env.fb0_w) / 8;
    }
    if (env.fb0_bpp != 32) {
        dprint("%s: %d bpp is not supported, 32 bpp is required.\n",
               FB0DEV_NAME, env.fb0_bpp);
        return false;
    }
    const size_t fb0_size = static_cast<size_t>(env.fb0_bpl) *
                            static_cast<size_t>(env.fb0_h);
    void* const va = mmap(nullptr, fb0_size, PROT_READ | PROT_WRITE,
                          MAP_SHARED, fb0dev_fd, 0L);
    if (va == MAP_FAILED) {
        dprint("mmap(%s, %zu) fail. %s\n", FB0DEV_NAME, fb0_size, exstrerr());
        return false;
    }
    env.fb0_bits = reinterpret_cast<uint8*>(va);
    dprint("fb0: %dx%d %dbpp stride=%d bits=%p\n",
           env.fb0_w, env.fb0_h, env.fb0_bpp, env.fb0_bpl, env.fb0_bits);
    return true;
}

/**
 * @brief 터치 장치를 열고 좌표 보정값과 이벤트 감시를 준비한다.
 *
 * 일반 절대 좌표 축을 조회하고 필요하면 멀티터치 위치 축을 사용한다.
 * 장치 축의 범위가 유효하지 않으면 회전 설정을 반영한 화면 픽셀 범위를 쓴다.
 * 보고 상태를 초기화한 뒤 장치 읽기 콜백을 watch에 등록한다.
 * @return 장치를 읽기 감시에 등록했으면 참.
 */
bool WatchGui::open_ev2dev()
{
    ev2dev_fd = open(EV2DEV_NAME, O_RDONLY | O_NONBLOCK);
    if (ev2dev_fd < 0) {
        ev2dev_fd = -1;
        dprint("open(%s) fail. %s\n", EV2DEV_NAME, exstrerr());
        return false;
    }
    struct input_absinfo x;
    struct input_absinfo y;
    touch_x_axis = ABS_X;
    touch_y_axis = ABS_Y;
    if ((ioctl(ev2dev_fd, EVIOCGABS(touch_x_axis), &x) != 0) ||
        (ioctl(ev2dev_fd, EVIOCGABS(touch_y_axis), &y) != 0)) {
        touch_x_axis = ABS_MT_POSITION_X;
        touch_y_axis = ABS_MT_POSITION_Y;
        if ((ioctl(ev2dev_fd, EVIOCGABS(touch_x_axis), &x) != 0) ||
            (ioctl(ev2dev_fd, EVIOCGABS(touch_y_axis), &y) != 0)) {
            dprint("ioctl(%s) fail. %s\n", EV2DEV_NAME, exstrerr());
            (void)close(ev2dev_fd);
            ev2dev_fd = -1;
            return false;
        }
    }
    env.abs_x_min = x.minimum;
    env.abs_x_max = x.maximum;
    env.abs_y_min = y.minimum;
    env.abs_y_max = y.maximum;
    dprint("ABS_X min:%d max:%d, ABS_Y min:%d max:%d\n",
           env.abs_x_min, env.abs_x_max, env.abs_y_min, env.abs_y_max);
    // If an axis has no reported range, assume its samples are in pixels.
    if (env.abs_x_max <= env.abs_x_min) {
        env.abs_x_min = 0;
        env.abs_x_max = ((env.tch_rotate != 0) ? env.fb0_h : env.fb0_w) - 1;
    }
    if (env.abs_y_max <= env.abs_y_min) {
        env.abs_y_min = 0;
        env.abs_y_max = ((env.tch_rotate != 0) ? env.fb0_w : env.fb0_h) - 1;
    }
    touch_pos.set(x.value, y.value);
    reported_touch_pos = touch_pos;
    touch_down = false;
    reported_touch_down = false;
    touch_sync_lost = false;
    if (ioAdd(inputHandler, ev2dev_fd, EPOLLIN)) {
        return true;
    }
    (void)close(ev2dev_fd);
    ev2dev_fd = -1;
    return false;
}

/**
 * @brief Linux 표시 장치와 포인터 입력을 GUI 스레드에서 준비한다.
 *
 * X11 빌드는 디스플레이에 연결하고 윈도우 크기 및 입력 범위를 준비한다.
 * fb0 빌드는 프레임버퍼를 매핑하며 터치 장치는 사용할 수 있을 때 등록한다.
 * @return 필수 출력 장치 초기화에 성공했으면 참.
 */
bool WatchGui::startup()
{
#ifdef CONF_X11
    if (!ExApp::initX11(this)) {
        dprint("ExApp::initX11() fail.\n");
        return false;
    }
    // Some servers start without a window manager to intern these atoms.
    ExApp::EnvX11& x11 = ExApp::x11;
    const char* const atoms[] = { "WM_PROTOCOLS", "WM_TAKE_FOCUS", "WM_SAVE_YOURSELF", "WM_DELETE_WINDOW" };
    for (int32 i = 0; i < ExApp::WM_MAX; ++i) {
        if (x11.wm_atom[i] == None) {
            x11.wm_atom[i] = XInternAtom(x11.display, atoms[i], False);
        }
    }
    // On X11 the window is the display, use the size kept in the ini file.
    env.wnd.w = std::max(env.wnd.w, x11_min_width);
    env.wnd.h = std::max(env.wnd.h, x11_min_height);
    env.fb0_w = env.wnd.w;
    env.fb0_h = env.wnd.h;
    env.sm_w = env.fb0_w;
    env.sm_h = env.fb0_h;
    env.tch_rotate = 0;
    env.tch_flip_h = 0;
    env.tch_flip_v = 0;
    env.abs_x_min = 0;
    env.abs_x_max = env.fb0_w - 1;
    env.abs_y_min = 0;
    env.abs_y_max = env.fb0_h - 1;
#else // CONF_X11
    if (!open_fb0dev()) {
        return false;
    }
    const ExSize logical = env.screen().logicalSize();
    env.sm_w = env.wnd.w = logical.w;
    env.sm_h = env.wnd.h = logical.h;
    if (!open_ev2dev()) {
        dprint("no touch device, only the command line is usable.\n");
    }
#endif // CONF_X11

    command_timer.init(this, &gWatchApp, &WatchApp::on_pending_command);
    return true;
}

void WatchGui::cleanup()
{
    dprint("%s\n", _func_);

    if (ev2dev_fd >= 0) {
        (void)ioDel(ev2dev_fd);
        (void)close(ev2dev_fd);
        ev2dev_fd = -1;
    }
#ifdef CONF_X11
    if (ExApp::x11.display != nullptr) {
        (void)ioDel(ConnectionNumber(ExApp::x11.display));
    }
    x11_pending.clear();
    inputMethod.close();
    (void)ExApp::finiX11(this);
#else // CONF_X11
    if (fb0dev_fd >= 0) {
        if (env.fb0_bits != nullptr) {
            const size_t fb0_size = static_cast<size_t>(env.fb0_bpl) *
                                    static_cast<size_t>(env.fb0_h);
            (void)memset(env.fb0_bits, 0x00, fb0_size); // clear the screen
            if (munmap(env.fb0_bits, fb0_size) != 0) {
                dprint("munmap(fb0_bits) fail. %s\n", exstrerr());
            }
            env.fb0_bits = nullptr;
        }
        (void)close(fb0dev_fd);
        fb0dev_fd = -1;
    }
#endif // CONF_X11

    command_timer.fini();
}

#else // __linux__

bool WatchGui::startup()
{
    // The saved client size also applies when no initial WM_SIZE arrives.
    env.sm_w = env.wnd.w;
    env.sm_h = env.wnd.h;
    env.abs_x_max = env.sm_w - 1;
    env.abs_y_max = env.sm_h - 1;

    command_timer.init(this, &gWatchApp, &WatchApp::on_pending_command);
    return true;
}

void WatchGui::cleanup()
{
    command_timer.fini();
}

#endif // __linux__

WatchGui gWatchGui;
ExCallbackList cmdline_callback_list;

// WatchApp
//

// Split one command line into argv and offer it to the command callbacks.
/**
 * @brief 완성된 한 줄을 명령과 인자로 나눠 명령 콜백에 전달한다.
 *
 * 앞뒤 공백을 제거하고 빈 줄은 건너뛴다. 일반 명령은 공백을 기준으로
 * 나누고, `capture`는 남은 문자열을 하나의 경로로 사용해 경로 안의 공백을 보존한다.
 * @param prompt 로그에서 입력 경로를 나타내는 레이블.
 * @param[in,out] cmdline 널 문자로 끝나며 인자 경계를 그 자리에서 표시할 명령줄.
 */
static void run_cmdline(const char* const prompt, char* const cmdline)
{
    // Windows editors may prepend a UTF-8 byte order mark to command scripts.
    const bool bom = std::strncmp(cmdline, "\xef\xbb\xbf", 3U) == 0;
    char* const str = strtrim(cmdline + (bom ? 3 : 0), " \t\r\n");
    exassert2(str != nullptr, _fileline_);
    if (*str == '\0') {
        return; // an empty line, nothing to do
    }
    dprint("%s: %s\n", prompt, str);

    char* argv[32];
    constexpr char capture_command[] = "capture";
    constexpr size_t command_size = sizeof(capture_command) - 1;
    int32 argc;
    if (std::strncmp(str, capture_command, command_size) == 0 &&
        (str[command_size] == ' ' || str[command_size] == '\t')) {
        // This command takes one path, including any embedded spaces.
        str[command_size] = '\0';
        argv[0] = str;
        argv[1] = strtrim(str + command_size + 1, " \t\r\n");
        argc = (*argv[1] == '\0') ? 1 : 2;
    } else {
        argc = strsplit(&argv[0], 32, str, ' ');
    }
    exassert2(argc > 0, _fileline_);
    (void)cmdline_callback_list.invoke(&argc, &argv[0]);
}

/**
 * @brief 읽어 온 바이트를 줄 단위 명령으로 조립한다.
 *
 * 여러 번의 읽기에 걸친 명령을 입력별 버퍼에 보관하고 줄바꿈에서 실행 목록에 추가한다.
 * 버퍼를 넘긴 줄은 다음 줄바꿈까지 폐기한다. 한 번 읽어 조립한 명령을
 * 모두 실행할 때까지 이 입력원의 다음 읽기를 보류한다.
 * @param[in,out] input 현재 입력 스트림의 줄 버퍼와 처리 상태.
 * @param data 이번에 읽은 바이트 블록.
 * @param len @p data 에서 유효한 바이트 수.
 */
void WatchApp::read_commands(CommandInput& input, const char* data, const size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        if (data[i] == '\n') {
            if (!input.discard && input.length != 0U) {
                input.lines.emplace_back(input.line, input.length);
            }
            input.length = 0;
            input.discard = false;
        } else if (!input.discard) {
            if (data[i] == '\0') {
                dprint1("%s: NUL in command line\n", &input == &fifo_input ? "cmd" : "app");
                input.discard = true;
            } else if (input.length < sizeof(input.line) - 1) {
                input.line[input.length++] = data[i];
            } else {
                dprint1("%s: command line too long\n", &input == &fifo_input ? "cmd" : "app");
                input.discard = true;
            }
        }
    }
    if (!input.lines.empty()) {
        input.pending = true;
        if (active == nullptr) submit(input);
    }
}

// There are two input sources. While one batch is in flight, the other
// may finish a read but cannot replace the active batch or read again.
void WatchApp::submit(CommandInput& input)
{
    active = &input;
    if (!gWatchGui.postCommands()) {
        retry_timer.start(1U, 1U);
    }
}

uint32 WatchApp::on_retry(ExTimer*, ExCbInfo*)
{
    return gWatchGui.postCommands() ? Ex_Break : Ex_Continue;
}

/**
 * @brief GUI 메시지를 처리한 뒤 대기 중인 명령 한 줄을 실행한다.
 *
 * 가장 큰 명령이 만드는 이벤트 묶음에 필요한 여유를 확인한다. 한 주기마다 한 줄만
 * 실행하므로 다음 명령에 앞서 클릭의 후속 메뉴 동작까지 처리된다.
 * 마지막 줄을 실행하면 메인 스레드에 읽기 재개를 요청한다.
 * @param timer 명령 실행을 예약하는 타이머.
 * @param info 타이머 콜백 정보.
 * @return 실행할 명령이나 완료 알림이 남으면 @c Ex_Continue.
 */
uint32 WatchApp::on_pending_command(ExTimer*, ExCbInfo*)
{
    if (!active->lines.empty()) {
        if (exMsgList.spare() < max_command_messages) return Ex_Continue;
        std::string line = std::move(active->lines.front());
        active->lines.pop_front();
        run_cmdline(active == &fifo_input ? "cmd" : "app", line.data());
        if (!active->lines.empty()) return Ex_Continue;
    }
    // A full inbox delays only the acknowledgement. Do not run the last
    // command twice or touch the batch after publishing its completion.
    return post(completeHandler) ? Ex_Break : Ex_Continue;
}

uint32 WatchApp::on_complete(ExWatch*, const void*)
{
    CommandInput& input = *active;
    active = nullptr;
    input.pending = false;
#ifdef __linux__
    if (input.paused_fd >= 0) {
        const int32 fd = input.paused_fd;
        input.paused_fd = -1;
        if (!ioAdd(commandHandler, fd, EPOLLIN)) {
            dprint1("cannot resume command input fd %d\n", fd);
        }
    }
#else // WIN32
    if (&input == &fifo_input) {
        arm_pipe();
    }
#endif
    CommandInput& other = &input == &fifo_input ? stdin_input : fifo_input;
    if (other.pending) submit(other);
    return Ex_Continue;
}

#ifdef __linux__

/**
 * @brief FIFO 또는 표준 입력을 한 번 읽고 완성된 줄을 실행 대기에 넣는다.
 *
 * 파일 디스크립터에 따라 줄 조립 상태를 따로 유지한다. 표준 입력이 EOF에
 * 도달했을 때 줄바꿈 없이 끝난 명령도 대기에 넣는다.
 * @param[in,out] input 해당 입력원의 줄 버퍼와 처리 상태.
 * @param fd 명령을 읽을 파일 디스크립터.
 * @return 읽기를 계속하거나 다시 시도할 수 있으면 참, EOF나 영구 오류면 거짓.
 */
bool WatchApp::read_command_input(CommandInput& input, const int32 fd)
{
    char chunk[512];
    const ssize_t n = read(fd, chunk, sizeof(chunk));
    if (n > 0) {
        read_commands(input, chunk, static_cast<size_t>(n));
    } else if ((n == 0) || ((errno != EINTR) && (errno != EAGAIN))) {
        if ((n == 0) && (fd == STDIN_FILENO) && (input.length != 0)) {
            read_commands(input, "\n", 1);
        }
        return false;
    }
    return true;
}

/**
 * @brief 읽을 수 있는 FIFO 또는 표준 입력 명령을 처리한다.
 *
 * 이 읽기에서 조립한 명령을 모두 실행할 때까지 파일 디스크립터 감시를 멈춘다.
 * 읽기를 마쳤으면 재등록하지 않는다.
 * @param ev 준비된 명령 입력원의 파일 디스크립터를 전달하는 epoll 이벤트.
 * @return 이번 읽기를 처리한 뒤 @c Ex_Continue.
 */
uint32 WatchApp::on_cmdline(ExWatch*, const epoll_event* const ev)
{
    const int32 fd = ev->data.fd;
    CommandInput& input = fd == app_fifo ? fifo_input : stdin_input;
    const bool keep_reading = read_command_input(input, fd);
    if (!keep_reading || input.pending) {
        (void)ioDel(fd);
        input.paused_fd = keep_reading ? fd : -1;
    }
    return 0U;
}

/**
 * @brief 일반 파일로 리디렉션된 표준 입력을 타이머로 읽는다.
 *
 * epoll에 등록할 수 없는 일반 파일을 주기마다 읽는다. 보관 중인 명령을
 * 모두 실행하면 다음 읽기를 진행하며 EOF나 읽기 오류에서 멈춘다.
 * @param timer 표준 입력 읽기를 반복 예약하는 타이머.
 * @param[in] info 타이머가 전달하는 콜백 메타데이터.
 * @return 다음 주기에 계속 읽을 때 @c Ex_Continue, 읽기를 마쳤으면 @c Ex_Break.
 */
uint32 WatchApp::on_stdin_file(ExTimer* timer, ExCbInfo* /*info*/)
{
    if (!stdin_input.pending && !read_command_input(stdin_input, STDIN_FILENO)) {
        timer->stop();
        return Ex_Break;
    }
    return Ex_Continue;
}

/**
 * @brief 명령 FIFO의 읽기 감시와 파일 디스크립터를 정리한다.
 *
 * 이 인스턴스가 FIFO 경로를 만든 경우 그 경로를 제거하고 소유 상태를 초기화한다.
 * 등록 중 실패했을 때도 호출할 수 있다.
 */
void WatchApp::fini_fifo()
{
    if (app_fifo >= 0) {
        (void)ioDel(app_fifo);
        (void)close(app_fifo);
        app_fifo = -1;
    }
    if (owns_fifo) {
        (void)unlink(APP_FIFO);
        owns_fifo = false;
    }
}

/**
 * @brief 앱 전용 FIFO를 만들고 명령 읽기 콜백을 등록한다.
 *
 * FIFO 생성에 성공하면 읽기와 쓰기 양쪽으로 연다. 연결한 외부 작성자가 닫혀도
 * 앱 쪽 쓰기 끝이 남아 있어 계속 입력을 감시할 수 있다.
 * 파일을 열거나 감시에 등록하지 못하면 만든 FIFO를 정리한다.
 */
void WatchApp::open_fifo()
{
    if (mkfifo(APP_FIFO, 0666) != 0) {
        dprint("mkfifo(%s) fail. %s\n", APP_FIFO, exstrerr());
        return;
    }
    owns_fifo = true;
    // Keep a writer open so a client's close does not leave EPOLLHUP pending.
    app_fifo = open(APP_FIFO, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (app_fifo < 0) {
        dprint("open(%s) fail. %s\n", APP_FIFO, exstrerr());
        fini_fifo();
    } else if (!ioAdd(commandHandler, app_fifo, EPOLLIN)) {
        dprint("cannot register command fifo %s\n", APP_FIFO);
        fini_fifo();
    }
}

bool WatchApp::startup()
{
    retry_timer.init(this, this, &WatchApp::on_retry);
    open_fifo();
    struct stat stdin_stat{};
    if (fstat(STDIN_FILENO, &stdin_stat) == 0 && S_ISREG(stdin_stat.st_mode)) {
        // epoll cannot register regular files used in shell redirection.
        stdin_file_timer.init(this, this, &WatchApp::on_stdin_file);
        stdin_file_timer.start(1U, 1U);
    } else {
        (void)ioAdd(commandHandler, STDIN_FILENO, EPOLLIN);
    }
    // Both command sources are optional. A shutdown request cancels startup.
    return !ExIsHalt(getHalt());
}

void WatchApp::cleanup()
{
    retry_timer.fini();
    stdin_file_timer.fini();
    (void)ioDel(STDIN_FILENO);
    fini_fifo();
}

#else // __linux__

/**
 * @brief 표준 입력에서 파일 또는 파이프의 준비된 데이터 한 블록을 읽는다.
 * @details 콘솔 줄 입력은 등록하지 않는다. 파이프에서는
 * 도착한 바이트 수까지만 읽고 EOF에서 마지막 줄을 처리한다.
 */
uint32 WatchApp::on_stdin_file(ExTimer* /*timer*/, ExCbInfo* /*info*/)
{
    if (stdin_input.pending) {
        return Ex_Continue;
    }

    char chunk[512];
    DWORD size = static_cast<DWORD>(sizeof(chunk));
    if (GetFileType(stdin_handle) == FILE_TYPE_PIPE) {
        DWORD available = 0UL;
        if (!PeekNamedPipe(stdin_handle, nullptr, 0UL, nullptr, &available, nullptr)) {
            const DWORD error = GetLastError();
            if (error == ERROR_BROKEN_PIPE) {
                read_commands(stdin_input, "\n", 1U);
            } else {
                dprint1("PeekNamedPipe(stdin) failed, error %lu\n", error);
            }
            return Ex_Break;
        }
        if (available == 0UL) {
            return Ex_Continue;
        }
        size = (available < size) ? available : size;
    }

    DWORD count = 0UL;
    if (!ReadFile(stdin_handle, chunk, size, &count, nullptr)) {
        const DWORD error = GetLastError();
        if (error != ERROR_BROKEN_PIPE && error != ERROR_HANDLE_EOF) {
            dprint1("ReadFile(stdin) failed, error %lu\n", error);
            return Ex_Break;
        }
    }
    if (count == 0UL) {
        read_commands(stdin_input, "\n", 1U);
        return Ex_Break;
    }
    read_commands(stdin_input, chunk, static_cast<size_t>(count));
    return Ex_Continue;
}

/**
 * @brief 연결 또는 읽기 하나를 요청하고 이벤트로 완료를 알린다.
 * @details 즉시 연결된 클라이언트에는 대기 중인 I/O가 없다. 이 경우에도
 * 이벤트를 직접 설정해 다음 대기 주기에 동일한 콜백에서 처리한다.
 */
void WatchApp::arm_pipe()
{
    const HANDLE event = pipe_io.hEvent;
    pipe_io = OVERLAPPED{};
    pipe_io.hEvent = event;
    pipe_count = 0UL;
    const BOOL completed = pipe_connecting
                         ? ConnectNamedPipe(pipe_handle, &pipe_io)
                         : ReadFile(pipe_handle, pipe_chunk, static_cast<DWORD>(sizeof(pipe_chunk)),
                                    &pipe_count, &pipe_io);
    pipe_error = completed ? ERROR_SUCCESS : GetLastError();
    pipe_pending = pipe_error == ERROR_IO_PENDING;
    if (!pipe_pending) {
        if (pipe_connecting && pipe_error == ERROR_PIPE_CONNECTED) {
            pipe_error = ERROR_SUCCESS;
        }
        (void)SetEvent(event);
    }
}

/**
 * @brief 명령 파이프의 연결, 수신, 연결 종료를 차례로 처리한다.
 * @details 읽은 명령이 모두 실행될 때까지 다음 요청을 보류한다. 연결이
 * 끊기면 마지막 줄을 마무리하고 다음 클라이언트의 입력과 분리한다.
 */
uint32 WatchApp::on_pipe(ExWatch*, const epoll_event* /*ev*/)
{
    if (pipe_pending) {
        const BOOL completed = GetOverlappedResult(pipe_handle, &pipe_io, &pipe_count, FALSE);
        pipe_error = completed ? ERROR_SUCCESS : GetLastError();
        pipe_pending = false;
    }
    (void)ResetEvent(pipe_io.hEvent);
    if (pipe_error == ERROR_BROKEN_PIPE || pipe_error == ERROR_NO_DATA ||
        pipe_error == ERROR_PIPE_NOT_CONNECTED ||
        (!pipe_connecting && pipe_error == ERROR_SUCCESS && pipe_count == 0UL)) {
        read_commands(fifo_input, "\n", 1U);
        (void)DisconnectNamedPipe(pipe_handle);
        pipe_connecting = true;
    } else if (pipe_error != ERROR_SUCCESS) {
        dprint1("command pipe %s failed, error %lu\n", APP_PIPE, pipe_error);
        close_pipe();
        return Ex_Continue;
    } else if (pipe_connecting) {
        pipe_connecting = false;
    } else {
        read_commands(fifo_input, pipe_chunk, static_cast<size_t>(pipe_count));
    }

    if (!fifo_input.pending) {
        arm_pipe();
    }
    return Ex_Continue;
}

/** @brief 로컬 클라이언트 전용 명령 파이프 하나를 Main Watch에 등록한다. */
void WatchApp::open_pipe()
{
    pipe_handle = CreateNamedPipeA(APP_PIPE,
                                   PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED |
                                   FILE_FLAG_FIRST_PIPE_INSTANCE,
                                   PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT |
                                   PIPE_REJECT_REMOTE_CLIENTS,
                                   1UL, 0UL, 4096UL, 0UL, nullptr);
    if (pipe_handle == INVALID_HANDLE_VALUE) {
        dprint1("CreateNamedPipe(%s) failed, error %lu\n", APP_PIPE, GetLastError());
        return;
    }

    const HANDLE event = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (event == nullptr) {
        dprint1("CreateEvent() failed, error %lu\n", GetLastError());
        close_pipe();
        return;
    }
    if (!ioAdd(pipeHandler, event, EPOLLIN)) {
        dprint1("cannot register command pipe %s\n", APP_PIPE);
        (void)CloseHandle(event);
        close_pipe();
        return;
    }
    pipe_io.hEvent = event;
    pipe_connecting = true;
    arm_pipe();
}

/** @brief 읽기 버퍼와 이벤트를 반환하기 전에 비동기 요청의 취소 완료를 기다린다. */
void WatchApp::close_pipe()
{
    if (pipe_io.hEvent != nullptr) {
        (void)ioDel(pipe_io.hEvent);
    }
    if (pipe_pending) {
        // All requests originate on the main thread. Cancellation is asynchronous.
        (void)CancelIo(pipe_handle);
        (void)GetOverlappedResult(pipe_handle, &pipe_io, &pipe_count, TRUE);
        pipe_pending = false;
    }
    if (pipe_handle != INVALID_HANDLE_VALUE) {
        (void)CloseHandle(pipe_handle);
        pipe_handle = INVALID_HANDLE_VALUE;
    }
    if (pipe_io.hEvent != nullptr) {
        (void)CloseHandle(pipe_io.hEvent);
        pipe_io.hEvent = nullptr;
    }
}

bool WatchApp::startup()
{
    retry_timer.init(this, this, &WatchApp::on_retry);
    open_pipe();

    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    if (stdin_handle != nullptr && stdin_handle != INVALID_HANDLE_VALUE) {
        const DWORD type = GetFileType(stdin_handle);
        if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE) {
            stdin_file_timer.init(this, this, &WatchApp::on_stdin_file);
            stdin_file_timer.start(1U, type == FILE_TYPE_PIPE ? 16U : 1U);
        }
    }
    return !ExIsHalt(getHalt());
}

void WatchApp::cleanup()
{
    retry_timer.fini();
    stdin_file_timer.fini();
    close_pipe();
}

#endif // __linux__

WatchApp gWatchApp;

} // namespace demo2
