//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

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

namespace demo2 {

WatchApp gWatchApp;

ExCallbackList cmdline_callback_list;

// Split one command line into argv and offer it to the command callbacks.
/**
 * @brief 완성된 한 줄을 명령과 인자로 나눠 명령 콜백에 전달한다.
 *
 * 앞뒤 공백을 제거하고 빈 줄은 건너뛴다. 일반 명령은 공백을 기준으로
 * 나누고, `capture`는 남은 문자열을 하나의 경로로 사용해 경로 안의 공백을 보존한다.
 * @param prompt 로그에서 입력 경로를 나타내는 레이블.
 * @param[in,out] cmdline 널 문자로 끝나며 인자 경계를 그 자리에서 표시할 명령행.
 */
static void run_cmdline(const char* const prompt, char* const cmdline)
{
    char* const str = strtrim(cmdline, " \t\r\n");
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
 * 버퍼를 넘긴 줄은 진단을 남기고 다음 줄바꿈까지 폐기한다. 처음 대기하는 명령이
 * 생기면 GUI 메시지를 처리한 다음 실행할 타이머를 시작한다.
 * @param[in,out] input 현재 입력 스트림의 줄 버퍼와 처리 상태.
 * @param data 이번에 읽은 바이트 블록.
 * @param len @p data 에서 유효한 바이트 수.
 */
void WatchApp::read_commands(CommandInput& input, const char* data, const size_t len)
{
    const bool start_timer = pending_commands.empty();
    for (size_t i = 0; i < len; ++i) {
        if (data[i] == '\n') {
            if (!input.discard && input.length != 0U) {
                pending_commands.push_back({ &input, std::string(input.line, input.length) });
                ++input.pending_count;
            }
            input.length = 0;
            input.discard = false;
        } else if (!input.discard) {
            if (input.length < sizeof(input.line) - 1) {
                input.line[input.length++] = data[i];
            } else {
                dprint1("%s: command line too long\n", &input == &fifo_input ? "cmd" : "app");
                input.discard = true;
            }
        }
    }
    if (start_timer && !pending_commands.empty()) {
        command_timer.start(1U, 1U);
    }
}

/**
 * @brief GUI 메시지를 처리한 뒤 대기 중인 명령 한 줄을 실행한다.
 *
 * 가장 큰 명령이 만드는 이벤트 묶음에 필요한 여유를 확인한다. 한 주기마다 한 줄만
 * 실행하므로 다음 명령에 앞서 클릭의 후속 메뉴 동작까지 처리된다.
 * 입력원의 마지막 대기 명령을 실행하면 해당 입력 감시를 재개한다.
 * @param timer 명령 실행을 예약하는 타이머.
 * @param info 타이머 콜백 정보.
 * @return 대기 명령이 남으면 @c Ex_Continue, 모두 실행했으면 @c Ex_Break.
 */
uint32 WatchApp::on_pending_command(ExTimer* /*timer*/, ExCbInfo* /*info*/)
{
    if (pending_commands.empty()) {
        return Ex_Break;
    }
    if (exMsgList.spare() < max_command_messages) {
        return Ex_Continue;
    }

    PendingCommand command = std::move(pending_commands.front());
    pending_commands.pop_front();
    CommandInput& input = *command.input;
    run_cmdline(&input == &fifo_input ? "cmd" : "app", command.line.data());
    if (--input.pending_count == 0U) {
        resume_command_input(input);
    }
    return pending_commands.empty() ? Ex_Break : Ex_Continue;
}

/**
 * @brief 리디렉션된 표준 입력을 타이머 주기마다 읽는다.
 *
 * 이벤트로 기다릴 수 없는 입력원을 주기마다 읽는다. Linux의 일반 파일과
 * Windows의 파일·파이프 리디렉션이 여기에 해당한다. 보관 중인 명령을 모두
 * 실행하면 다음 읽기를 진행하며 EOF나 읽기 오류에서 멈춘다.
 * @param timer 표준 입력 읽기를 반복 예약하는 타이머.
 * @param[in] info 타이머가 전달하는 콜백 메타데이터.
 * @return 다음 주기에 계속 읽을 때 @c Ex_Continue, 읽기를 마쳤으면 @c Ex_Break.
 */
uint32 WatchApp::on_stdin_file(ExTimer* timer, ExCbInfo* /*info*/)
{
#ifdef __linux__
    const auto source = STDIN_FILENO;
#else // __linux__
    const auto source = stdin_handle;
#endif // __linux__
    if (stdin_input.pending_count == 0U && !read_command_input(stdin_input, source)) {
        timer->stop();
        return Ex_Break;
    }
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
static uint32 x11_key(const KeySym key)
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

/**
 * @brief X11 창 좌표와 시각을 libex2 포인터 메시지로 발행한다.
 *
 * 창 기준 좌표를 `pt`와 `lParam`에 함께 넣고 GUI watch의 밀리초 단위
 * 시각을 기록한다.
 * @param window 입력을 받을 X11 창 핸들.
 * @param message 누름, 뗌 또는 이동을 나타내는 메시지 코드.
 * @param x 창의 가로 좌표.
 * @param y 창의 세로 좌표.
 */
static void post_x11_pointer(const Window window, const int32 message, const int32 x, const int32 y)
{
    ExMsg em(window, message, 0U, MAKELPARAM(x, y));
    em.pt = ExPoint(x, y);
    em.time = exWatchDisp->getTickMs();
    (void)ExEmitMessage(&em);
}

/**
 * @brief 대기 중인 X11 이벤트를 읽고 libex2 메시지로 넘긴다.
 *
 * 키 맵과 메인 창의 입력, 노출, 크기, 닫기 통지를 처리한다. 연속 이동과 크기
 * 통지는 최신 값으로 합치며, 최소 크기보다 작으면 크기를 다시 요청한다.
 * @param[in] ev watch가 전달하는 준비 통지. Xlib 버퍼를 직접 읽을 때는 널을 전달한다.
 * @return 대기 중인 X11 이벤트를 처리한 뒤 @c Ex_Continue.
 */
uint32 WatchApp::on_x11(const epoll_event* /*ev*/)
{
    const ExApp::EnvX11& x11 = ExApp::x11;
    const Window window = ExApp::mainWnd->getHwnd();
    while (XPending(x11.display) > 0) {
        XEvent event;
        XNextEvent(x11.display, &event);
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
                char text[8];
                KeySym keysym = NoSymbol;
                const int count = XLookupString(&event.xkey, text, sizeof(text), &keysym, nullptr);
                const uint32 key = x11_key(keysym);
                if (key != 0U) {
                    const bool shift = (event.xkey.state & ShiftMask) || (keysym == XK_ISO_Left_Tab);
                    const int32 message = event.type == KeyPress ? WM_KEYDOWN : WM_KEYUP;
                    (void)PostMessage(window, message, key, shift ? KEY_MOD_SHIFT : 0LL);
                }
                if ((event.type == KeyPress) && (count == 1) && (text[0] >= ' ') && (text[0] <= '~') &&
                    ((event.xkey.state & (ControlMask | Mod1Mask)) == 0U)) {
                    (void)PostMessage(window, WM_CHAR, static_cast<uint32>(text[0]), 0LL);
                }
                break;
            }
            case ButtonPress:
            case ButtonRelease:
                if (event.xbutton.button == Button1) {
                    const int32 message = (event.type == ButtonPress) ? WM_LBUTTONDOWN : WM_LBUTTONUP;
                    post_x11_pointer(window, message, event.xbutton.x, event.xbutton.y);
                } else if ((event.type == ButtonPress) &&
                           ((event.xbutton.button == Button4) || (event.xbutton.button == Button5))) {
                    const int64 rows = event.xbutton.button == Button4 ? -3LL : 3LL;
                    ExMsg message(window, WM_APP_LIST_WHEEL, 0U, rows);
                    message.pt = ExPoint(event.xbutton.x, event.xbutton.y);
                    (void)ExEmitMessage(&message);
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
                post_x11_pointer(window, WM_MOUSEMOVE, event.xmotion.x, event.xmotion.y);
                break;
            }
            case Expose:
                if (event.xexpose.count == 0) {
                    (void)PostMessage(window, WM_PAINT, 0U, 0LL);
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
                (void)ExEmitMessage(&message);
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
 * @brief 창 생성 시 크기 변경 통지를 받도록 X11 창을 설정한다.
 *
 * X 서버가 창 크기를 변경할 수 있도록 이벤트 마스크를 조정하고 최소 크기
 * 힌트를 설정한다. 현재 창 속성을 얻으면 X11 이벤트 감시를 시작할 수 있다고 표시한다.
 * @param window 설정할 네이티브 창의 libex2 객체.
 * @param cbinfo 현재 창 메시지를 담은 필터 콜백 정보.
 * @return @c WM_CREATE 에서는 한 번만 동작하도록 @c Ex_Remove, 그 밖에는 @c Ex_Continue.
 */
uint32 WatchApp::configureX11Window(ExWindow* window, ExCbInfo* cbinfo)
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
        x11_window_configured = true;
    }
    return Ex_Remove;
}

/**
 * @brief X11 연결을 GUI watch에 등록하고 이미 대기 중인 이벤트를 처리한다.
 *
 * 네이티브 창 설정이 끝나고 메인 창이 등록된 뒤 호출한다.
 * 성공하면 연결 파일 디스크립터가 준비될 때 `on_x11()`이 호출된다.
 * @return 연결을 등록했으면 참, 창 설정이 끝나지 않았거나 등록에 실패하면 거짓.
 */
bool WatchApp::startX11Events()
{
    if (!x11_window_configured) {
        dprint1("%s: cannot configure the X11 window\n", _func_);
        return false;
    }
    const int32 fd = ConnectionNumber(ExApp::x11.display);
    if (!ioAdd(this, &WatchApp::on_x11, fd)) {
        dprint1("%s: cannot register X11 fd %d\n", _func_, fd);
        return false;
    }
    // Xlib can already have buffered events from creating the window.
    (void)on_x11(nullptr);
    return true;
}

/**
 * @brief Xlib가 미리 읽어 둔 이벤트를 GUI 메시지로 전달한다.
 *
 * X11 연결의 파일 디스크립터에서 이미 읽힌 이벤트는 epoll 통지 없이
 * Xlib 내부에 남을 수 있다. 로컬 버퍼에 이벤트가 있으면 직접 처리한다.
 */
void WatchApp::drainBufferedX11Events()
{
    // Xlib can read input while it sends drawing requests. Those events have
    // already left the socket, so epoll no longer sees them as readable.
    if (XEventsQueued(ExApp::x11.display, QueuedAlready) > 0) {
        (void)on_x11(nullptr);
    }
}

#endif // CONF_X11

/**
 * @brief 보고된 터치가 이어지지 못할 때 접촉 상태를 초기화한다.
 *
 * GUI에 누름을 전달한 상태라면 화면 밖으로 향하는 취소용 뗌 메시지를 보낸다.
 * 장치와 GUI의 접촉 상태를 모두 해제하고 마지막으로 보고한 위치를 복원한다.
 */
void WatchApp::cancel_touch()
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
 * @param ev 준비된 터치 장치의 파일 디스크립터를 담은 epoll 이벤트.
 * @return 이번에 읽을 수 있는 이벤트를 처리한 뒤 @c Ex_Continue.
 */
uint32 WatchApp::on_ev2dev(const epoll_event* const ev)
{
    exassert2(ev->data.fd == ev2dev_fd, _fileline_);

    while (true) {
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
uint32 WatchApp::on_cmdline(const epoll_event* const ev)
{
    const int32 fd = ev->data.fd;
    CommandInput& input = fd == app_fifo ? fifo_input : stdin_input;
    const bool keep_reading = read_command_input(input, fd);
    if (!keep_reading || input.pending_count != 0U) {
        (void)ioDel(fd);
        input.paused_fd = keep_reading ? fd : -1;
    }
    ev_serial++;
    return 0U;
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
    } else if (!ioAdd(this, &WatchApp::on_cmdline, app_fifo, EPOLLIN)) {
        dprint("cannot register command fifo %s\n", APP_FIFO);
        fini_fifo();
    }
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
bool WatchApp::open_fb0dev()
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
bool WatchApp::open_ev2dev()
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
        env.abs_x_max = ((env.tch_rotate != 0) ? env.sm_h : env.sm_w) - 1;
    }
    if (env.abs_y_max <= env.abs_y_min) {
        env.abs_y_min = 0;
        env.abs_y_max = ((env.tch_rotate != 0) ? env.sm_w : env.sm_h) - 1;
    }
    touch_pos.set(x.value, y.value);
    reported_touch_pos = touch_pos;
    touch_down = false;
    reported_touch_down = false;
    touch_sync_lost = false;
    if (ioAdd(this, &WatchApp::on_ev2dev, ev2dev_fd, EPOLLIN)) {
        return true;
    }
    (void)close(ev2dev_fd);
    ev2dev_fd = -1;
    return false;
}

/**
 * @brief Linux의 메인 GUI watch, 표시 장치와 명령 입력을 초기화한다.
 *
 * X11 빌드는 디스플레이에 연결하고 창 크기 및 입력 범위를 준비한다.
 * fb0 빌드는 프레임버퍼를 매핑하며 터치 장치는 사용할 수 있을 때 등록한다.
 * FIFO와 표준 입력의 감시도 시작하고 일반 입력 파일에는 타이머를 지정한다.
 * @return watch와 필수 출력 장치 초기화에 성공했으면 참.
 */
bool WatchApp::startup()
{
    if (!ExWatch::init(16UL, 0UL)) {
        dprint1("%s: cannot initialize the GUI watch\n", _func_);
        return false;
    }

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
    env.sm_w = env.fb0_w;
    env.sm_h = env.fb0_h;
    env.wnd.w = env.fb0_w;
    env.wnd.h = env.fb0_h;
    if (!open_ev2dev()) {
        dprint("no touch device, only the command line is usable.\n");
    }
#endif // CONF_X11

    init_command_input();
    return true;
}

/**
 * @brief 명령 FIFO와 표준 입력의 감시를 시작한다.
 *
 * 일반 파일로 리디렉션된 표준 입력은 epoll에 등록할 수 없으므로 타이머로 읽는다.
 */
void WatchApp::init_command_input()
{
    command_timer.init(this, this, &WatchApp::on_pending_command);
    open_fifo();
    struct stat stdin_stat{};
    if (fstat(STDIN_FILENO, &stdin_stat) == 0 && S_ISREG(stdin_stat.st_mode)) {
        // epoll cannot register regular files used in shell redirection.
        stdin_file_timer.init(this, this, &WatchApp::on_stdin_file);
        stdin_file_timer.start(1U, 1U);
    } else {
        (void)ioAdd(this, &WatchApp::on_cmdline, STDIN_FILENO, EPOLLIN);
    }
}

/**
 * @brief 명령 FIFO와 표준 입력의 감시를 멈추고 대기 중인 명령을 버린다.
 */
void WatchApp::fini_command_input()
{
    command_timer.fini();
    pending_commands.clear();
    stdin_file_timer.fini();
    (void)ioDel(STDIN_FILENO);
    fini_fifo();
}

/**
 * @brief 대기 명령을 모두 실행한 입력원의 읽기 감시를 재개한다.
 *
 * 읽기를 멈춘 적이 없거나 입력원이 끝났으면 아무것도 하지 않는다.
 * @param[in,out] input 재개할 입력원의 상태.
 */
void WatchApp::resume_command_input(CommandInput& input)
{
    if (input.paused_fd < 0) {
        return;
    }
    const int32 fd = input.paused_fd;
    input.paused_fd = -1;
    if (!ioAdd(this, &WatchApp::on_cmdline, fd, EPOLLIN)) {
        dprint1("cannot resume command input fd %d\n", fd);
    }
}

/**
 * @brief Linux 장치와 명령 입력을 닫고 GUI watch를 정리한다.
 *
 * 터치, X11 연결 또는 fb0 매핑을 정리한 뒤 표준 입력 타이머와 FIFO 감시를
 * 해제한다. 메인 스레드에서 동작하므로 스레드 식별자를 비우고 watch를 종료한다.
 * @return @c ExWatch::fini 의 정리 결과.
 */
bool WatchApp::cleanup()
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

    fini_command_input();

    // This watch runs in the main thread, so there is nothing to join.
    tid = 0U;
    exassert(joinable == false);
    return ExWatch::fini();
}

#else // __linux__

/**
 * @brief Linux 이외의 빌드에서 메인 GUI watch를 초기화한다.
 *
 * 스택 크기를 0으로 지정해 현재 스레드에서 동작하도록 설정한다.
 * @return GUI watch 초기화에 성공했으면 참.
 */
bool WatchApp::startup()
{
    if (!ExWatch::init(16UL, 0UL)) {
        dprint1("%s: cannot initialize the GUI watch\n", _func_);
        return false;
    }
    init_command_input();
    return true;
}

/**
 * @brief 조립 중인 마지막 줄을 줄바꿈 없이 끝난 명령으로 처리한다.
 *
 * 입력원이 끝났을 때 줄바꿈을 처리해 유효한 마지막 명령만 넘기고 줄 상태를 초기화한다.
 * @param[in,out] input 끝난 입력원의 줄 버퍼.
 */
void WatchApp::flush_partial_line(CommandInput& input)
{
    read_commands(input, "\n", 1U);
}

/**
 * @brief 리디렉션된 표준 입력에서 읽을 수 있는 만큼 한 번 읽는다.
 *
 * 파이프는 도착한 바이트 수를 먼저 확인해 읽기가 막히지 않게 한다. 파일은 바로
 * 읽고 0바이트를 EOF로 본다. 콘솔은 줄 단위 입력이 들어와야 반환하므로 대상이
 * 아니며, 호출자가 리디렉션된 입력만 이 경로로 보낸다.
 * @param[in,out] input 해당 입력원의 줄 버퍼와 처리 상태.
 * @param handle 명령을 읽을 입력 핸들.
 * @return 계속 읽을 수 있으면 참, EOF나 오류면 거짓.
 */
bool WatchApp::read_command_input(CommandInput& input, const HANDLE handle)
{
    char chunk[512];
    DWORD want = static_cast<DWORD>(sizeof(chunk));

    if (GetFileType(handle) == FILE_TYPE_PIPE) {
        // ReadFile on a pipe blocks until something arrives, and this runs on
        // the gui thread. PeekNamedPipe also serves the anonymous pipe that a
        // shell puts on stdin.
        DWORD ready = 0UL;
        if (!PeekNamedPipe(handle, nullptr, 0UL, nullptr, &ready, nullptr)) {
            flush_partial_line(input); // the writer is gone
            return false;
        }
        if (ready == 0UL) {
            return true; // nothing yet, try again on the next tick
        }
        want = (ready < want) ? ready : want;
    }

    DWORD done = 0UL;
    if (!ReadFile(handle, &chunk[0], want, &done, nullptr) || (done == 0UL)) {
        flush_partial_line(input);
        return false; // end of file or a read error
    }
    read_commands(input, &chunk[0], static_cast<size_t>(done));
    return true;
}

/**
 * @brief 명명 파이프에 연결 또는 읽기 요청을 건다.
 *
 * 상태에 따라 접속 대기나 읽기를 비동기로 시작한다. 요청이 즉시 끝나도
 * OVERLAPPED의 이벤트가 신호를 받으므로 처리는 콜백 한 곳으로 모인다.
 * 이미 연결된 상태로 돌아오면 이벤트를 직접 올려 같은 경로를 타게 한다.
 * @return 요청을 걸었으면 참, 파이프를 더 쓸 수 없으면 거짓.
 */
bool WatchApp::arm_pipe()
{
    if (pipe_handle == INVALID_HANDLE_VALUE) {
        return false;
    }
    if (pipe_state == PipeState::Connecting) {
        if (ConnectNamedPipe(pipe_handle, &pipe_ovl) != 0) {
            return true; // overlapped connect never reports success this way
        }
        const DWORD err = GetLastError();
        if (err == ERROR_IO_PENDING) {
            return true;
        }
        if (err == ERROR_PIPE_CONNECTED) {
            // A client got in before the call; drive the handler ourselves.
            (void)SetEvent(pipe_event);
            return true;
        }
        dprint1("ConnectNamedPipe(%s) fail. error %lu\n", APP_PIPE, err);
        return false;
    }

    if (ReadFile(pipe_handle, &pipe_chunk[0], static_cast<DWORD>(sizeof(pipe_chunk)),
                 nullptr, &pipe_ovl) != 0) {
        return true; // completed at once, the event is signaled all the same
    }
    const DWORD err = GetLastError();
    if (err == ERROR_IO_PENDING) {
        return true;
    }
    if (err == ERROR_BROKEN_PIPE) {
        // The writer closed between two reads; wait for the next client.
        flush_partial_line(fifo_input);
        (void)DisconnectNamedPipe(pipe_handle);
        pipe_state = PipeState::Connecting;
        return arm_pipe();
    }
    dprint1("ReadFile(%s) fail. error %lu\n", APP_PIPE, err);
    return false;
}

/**
 * @brief 명명 파이프의 접속과 읽기 완료를 처리한다.
 *
 * 접속이 끝나면 첫 읽기를 건다. 읽기가 끝나면 조립기에 바이트를 넘기고, 이번
 * 읽기가 명령을 만들었으면 모두 실행할 때까지 다음 읽기를 미룬다. 작성자가
 * 닫히면 연결을 끊고 다음 클라이언트를 기다린다.
 * @param ev 신호를 받은 이벤트를 전달하는 iomux 이벤트.
 * @return 처리를 마친 뒤 0.
 */
uint32 WatchApp::on_pipe(const epoll_event* /*ev*/)
{
    DWORD done = 0UL;
    const BOOL ok = GetOverlappedResult(pipe_handle, &pipe_ovl, &done, FALSE);
    const DWORD err = ok ? ERROR_SUCCESS : GetLastError();
    // Clear the manual reset event now that its result is in hand. Issuing the
    // next overlapped call would clear it too, but when the read is held back
    // until the queue drains there is no next call, and a signaled event would
    // make the gui watch report this same completion over and over.
    (void)ResetEvent(pipe_event);

    if (pipe_state == PipeState::Connecting) {
        // ERROR_PIPE_CONNECTED arrives here with the event set by arm_pipe().
        if (!ok && (err != ERROR_PIPE_CONNECTED)) {
            dprint1("pipe connect fail. error %lu\n", err);
            return 0U;
        }
        pipe_state = PipeState::Reading;
        (void)arm_pipe();
        return 0U;
    }

    if (!ok || (done == 0UL)) {
        flush_partial_line(fifo_input);
        (void)DisconnectNamedPipe(pipe_handle);
        pipe_state = PipeState::Connecting;
        (void)arm_pipe();
        return 0U;
    }

    read_commands(fifo_input, &pipe_chunk[0], static_cast<size_t>(done));
    if (fifo_input.pending_count != 0U) {
        fifo_input.paused = true; // on_pending_command re-arms the read
    } else {
        (void)arm_pipe();
    }
    return 0U;
}

/**
 * @brief 명령용 명명 파이프를 만들고 접속 대기를 시작한다.
 *
 * 한 인스턴스만 이름을 차지한다. 이미 실행 중인 인스턴스가 있으면 생성이
 * 실패하고, Linux에서 FIFO 경로가 이미 있을 때와 같이 표준 입력만 사용한다.
 */
void WatchApp::open_pipe()
{
    pipe_handle = CreateNamedPipeA(APP_PIPE,
                                   PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED |
                                   FILE_FLAG_FIRST_PIPE_INSTANCE,
                                   PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
                                   1UL, 0UL, 4096UL, 0UL, nullptr);
    if (pipe_handle == INVALID_HANDLE_VALUE) {
        dprint("CreateNamedPipe(%s) fail. error %lu\n", APP_PIPE, GetLastError());
        return;
    }
    // Manual reset, not signaled: the overlapped calls own it from now on.
    pipe_event = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (pipe_event == nullptr) {
        dprint("CreateEvent() fail. error %lu\n", GetLastError());
        close_pipe();
        return;
    }
    pipe_ovl = OVERLAPPED{};
    pipe_ovl.hEvent = pipe_event;
    pipe_state = PipeState::Connecting;
    if (!ioAdd(this, &WatchApp::on_pipe, pipe_event, EPOLLIN)) {
        dprint("cannot register command pipe %s\n", APP_PIPE);
        close_pipe();
        return;
    }
    if (!arm_pipe()) {
        close_pipe();
    }
}

/**
 * @brief 명명 파이프의 감시와 핸들을 정리한다.
 *
 * 걸려 있는 비동기 요청을 취소한 뒤 이벤트 등록을 해제한다. 생성 중 실패했을
 * 때도 호출할 수 있다.
 */
void WatchApp::close_pipe()
{
    if (pipe_event != nullptr) {
        (void)ioDel(pipe_event);
    }
    if (pipe_handle != INVALID_HANDLE_VALUE) {
        (void)CancelIo(pipe_handle);
        (void)DisconnectNamedPipe(pipe_handle);
        (void)CloseHandle(pipe_handle);
        pipe_handle = INVALID_HANDLE_VALUE;
    }
    if (pipe_event != nullptr) {
        (void)CloseHandle(pipe_event);
        pipe_event = nullptr;
    }
    pipe_state = PipeState::Idle;
}

/**
 * @brief 명령 파이프와 리디렉션된 표준 입력의 감시를 시작한다.
 *
 * 콘솔에 연결된 표준 입력은 줄 단위 입력을 기다리는 동안 GUI가 멈추므로 읽지
 * 않는다. 대화형 제어에는 명명 파이프를 사용한다.
 */
void WatchApp::init_command_input()
{
    command_timer.init(this, this, &WatchApp::on_pending_command);
    open_pipe();

    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    const DWORD type = (stdin_handle == INVALID_HANDLE_VALUE)
                       ? FILE_TYPE_UNKNOWN : GetFileType(stdin_handle);
    if ((type == FILE_TYPE_DISK) || (type == FILE_TYPE_PIPE)) {
        stdin_file_timer.init(this, this, &WatchApp::on_stdin_file);
        stdin_file_timer.start(1U, 1U);
    } else {
        stdin_handle = INVALID_HANDLE_VALUE; // a console, or nothing at all
    }
}

/**
 * @brief 명령 파이프와 표준 입력의 감시를 멈추고 대기 중인 명령을 버린다.
 */
void WatchApp::fini_command_input()
{
    command_timer.fini();
    pending_commands.clear();
    stdin_file_timer.fini();
    stdin_handle = INVALID_HANDLE_VALUE;
    close_pipe();
}

/**
 * @brief 대기 명령을 모두 실행한 입력원의 읽기를 다시 건다.
 *
 * 표준 입력은 타이머가 알아서 다음 주기에 읽으므로 파이프만 재무장한다.
 * @param[in,out] input 재개할 입력원의 상태.
 */
void WatchApp::resume_command_input(CommandInput& input)
{
    if (!input.paused) {
        return;
    }
    input.paused = false;
    if ((&input == &fifo_input) && !arm_pipe()) {
        close_pipe();
    }
}

/**
 * @brief Linux 이외의 빌드에서 메인 GUI watch를 정리한다.
 *
 * 자체적으로 만든 스레드가 없으므로 스레드 핸들을 비운 뒤 기반 watch를 해제한다.
 * @return @c ExWatch::fini 의 정리 결과.
 */
bool WatchApp::cleanup()
{
    dprint("%s\n", _func_);

    fini_command_input();
    hThread = nullptr;
    exassert(joinable == false);
    return ExWatch::fini();
}

#endif // __linux__

} // namespace demo2
