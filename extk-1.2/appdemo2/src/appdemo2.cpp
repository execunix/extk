//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// appdemo2.cpp : the entry point of the application.
//
// Startup order, every step depends on the one before it:
//   initEnv()            read the ini file
//   initRes()            open the fonts and the images
//   gWatchApp.startup()  epoll, command fifo, display and touch device
//   gWatchApp.enter()    take the gui lock, held for the whole gui loop
//   gLcdOut.init()       wrap the display memory in a cairo surface
//   WndMain::start()     build the widget tree and map the window
//   startX11Events()     register the X connection with the gui watch
//   ExMainLoop()         dispatch, timers, flush, wait
// and the shutdown runs it backwards.
//

#include "osal/osal.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <memory>
#ifdef __linux__
#include <locale.h>
#include <execinfo.h>
#endif // __linux__
#include <exmemory.h>
#include <exdebug.h>
#include <extools.h>
#include "appdemo2.h"
#include "view/wndmain.h"
#include "message.h"
#include "lcdout.h"
#include "watch.h"
#include "res.h"
#include "env.h"
#include "widgetcommand.h"
#ifdef __linux__
#include "inputrecording.h"
#endif

namespace demo2 {

#ifdef __linux__

constexpr int32 BT_BUF_SIZE = 32;

/**
 * @brief 치명적인 종료 시그널을 받은 프로세스를 즉시 끝낸다.
 * @details 시그널 번호를 기록하고 일반 자원 정리 경로를 거치기 전에
 * `_exit(EXIT_FAILURE)`로 종료한다.
 * @param[in] s 수신한 POSIX 시그널 번호.
 */
static void sigaction_exit(const int32 s)
{
    // Not async signal safe, but this path ends the process anyway.
    dprint("signal exit: %d\n", s);
    _exit(EXIT_FAILURE);
}

/**
 * @brief 종료 시그널을 GUI watch의 정상 종료 요청으로 바꾼다.
 * @details 중단 플래그를 세우고 watch를 깨운다. 창과 리소스 정리는
 * 루프를 빠져나온 뒤 일반 종료 경로에서 처리한다.
 */
static void sigaction_halt(const int32 /*s*/)
{
    // setHalt only sets a flag and signals an eventfd, so the gui loop
    // leaves at its next turn and the normal cleanup runs.
    (void)gWatchApp.setHalt();
}

#ifdef LOG_BACKTRACE
/**
 * @brief 세그멘테이션 오류의 백트레이스를 기록하고 종료한다.
 * @details 최대 32개 스택 프레임을 수집한다. 심벌 문자열을 얻으면
 * 출력 후 해제하고, 오류 종료 코드로 프로세스를 끝낸다.
 * @param[in] si 오류 원인 코드와 오류가 발생한 주소를 담은 시그널 정보.
 */
static void sigaction_segv(int32 /*s*/, siginfo_t* si, void* /*t*/)
{
    void* buffer[BT_BUF_SIZE];
    const int32 nptrs = backtrace(&buffer[0], BT_BUF_SIZE);

    dprint1("SIGSEGV: pid=%d code=%d addr=%p, %d frames\n",
            getpid(), si->si_code, si->si_addr, nptrs);

    char** const strings = backtrace_symbols(&buffer[0], nptrs);
    if (strings != nullptr) {
        for (int32 j = 0; j < nptrs; ++j) {
            dprint1("%s\n", strings[j]);
        }
        // backtrace_symbols() allocates with malloc, and ExHeapDeallocate is
        // free, so the heap manager is the right way to give it back.
        ExHeapManager<char>::deallocate(strings);
    } else {
        dprint1("backtrace_symbols - %s\n", exstrerr());
    }
    _exit(EXIT_FAILURE);
}
#endif // LOG_BACKTRACE

/**
 * @brief Linux의 종료 및 장애 시그널 처리기를 등록한다.
 * @details 인터럽트, 종료, 종료 요청 시그널은 GUI 정리를 시작하고,
 * 중단 시그널은 즉시 종료한다. 빌드 설정에 따라 세그멘테이션 오류 기록도 연결한다.
 * @return 등록 호출을 마친 뒤 0. 개별 `sigaction()`의 결과는 검사하지 않는다.
 */
static int32 init_signal()
{
    struct sigaction sa_exit;
    struct sigaction sa_halt;

    (void)memset(&sa_exit, 0, sizeof(struct sigaction));
    (void)memset(&sa_halt, 0, sizeof(struct sigaction));

    sa_exit.sa_handler = &sigaction_exit;
    sa_halt.sa_handler = &sigaction_halt;
    (void)sigemptyset(&(sa_exit.sa_mask));
    (void)sigemptyset(&(sa_halt.sa_mask));
    sa_exit.sa_flags = 0;
    sa_halt.sa_flags = 0;

    (void)sigaction(SIGINT, &sa_halt, nullptr);
    (void)sigaction(SIGTERM, &sa_halt, nullptr);
    (void)sigaction(SIGQUIT, &sa_halt, nullptr);
    (void)sigaction(SIGABRT, &sa_exit, nullptr);

#ifdef LOG_BACKTRACE
    struct sigaction sa_segv;
    (void)memset(&sa_segv, 0, sizeof(struct sigaction));
    sa_segv.sa_sigaction = &sigaction_segv;
    (void)sigemptyset(&(sa_segv.sa_mask));
    sa_segv.sa_flags = SA_SIGINFO;
    (void)sigaction(SIGSEGV, &sa_segv, nullptr);
#endif // LOG_BACKTRACE

    return 0;
}

#endif // __linux__

// Command line callbacks
//
// Every line of the command endpoint and of stdin is split into argv and
// offered to the callbacks in turn; a callback that took the line returns
// Ex_Break.
//   # echo "page 2" > /tmp/appdemo2.fifo         (Linux)
//   > echo page 2  > \\.\pipe\appdemo2            (Windows)

/**
 * @brief dprint 계열이 만든 한 줄을 표준 출력으로 내보낸다.
 * @details Windows 콘솔과 디버거에는 유니코드로 전송한다. 리디렉션된 표준 출력은
 * UTF-8 바이트를 기록한 뒤 즉시 비운다.
 * @param[in] lvl 호출이 지정한 출력 수준. 이 핸들러는 사용하지 않는다.
 * @param[in] mbs 앱 정보 접두어까지 붙은 완성된 출력 문자열.
 * @return libex2가 기대하는 성공 값 0.
 */
static int32 app_dprint_handler(const int32 /*lvl*/, const char* const mbs)
{
#ifdef WIN32
    wchar_t wide[1024]; // libex2 formats each dprint into at most 1024 bytes.
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, mbs, -1,
                                           wide, static_cast<int>(sizeof(wide) / sizeof(wide[0])));
    if (length > 0) {
        OutputDebugStringW(wide);
        const int output_fd = _fileno(stdout);
        const HANDLE output = (output_fd >= 0) ? reinterpret_cast<HANDLE>(_get_osfhandle(output_fd))
                                               : INVALID_HANDLE_VALUE;
        // A write-only CONOUT$ permits WriteConsoleW but denies GetConsoleMode.
        if (GetFileType(output) == FILE_TYPE_CHAR) {
            wchar_t text[2 * (sizeof(wide) / sizeof(wide[0]))];
            DWORD size = 0;
            for (int i = 0; i < length - 1; ++i) {
                if ((wide[i] == L'\n') && ((i == 0) || (wide[i - 1] != L'\r'))) {
                    text[size++] = L'\r';
                }
                text[size++] = wide[i];
            }
            DWORD written = 0;
            if (WriteConsoleW(output, text, size, &written, nullptr)) {
                return 0;
            }
        }
    } else {
        OutputDebugStringA(mbs);
    }
#endif // WIN32
    (void)std::fputs(mbs, stdout);
    (void)std::fflush(stdout);
    return 0;
}

/**
 * @brief 트리 진입 시 위젯의 이름과 배치 정보를 기록한다.
 * @details 부모 수를 들여쓰기로 나타내고 가시성 플래그, 위치, 크기를 출력한다.
 * `subtype`에는 열거한 개수를 누적한다.
 * @param[in] widget 현재 열거 중인 위젯.
 * @param[in,out] cbinfo 열거 단계와 누적 개수를 담은 콜백 정보.
 * @return 순회를 이어 가는 `Ex_Continue`.
 */
static uint32 on_enum(void* /*data*/, const ExWidget* const widget, ExCbInfo* const cbinfo)
{
    if (cbinfo->type != Ex_CbEnumEnter) {
        return Ex_Continue;
    }
    char depth[128] = "";
    for (const ExWidget* w = widget; w->getParent() != nullptr; w = w->getParent()) {
        (void)exstrcat(&depth[0], "  .");
    }
    cbinfo->subtype++;
    dprint1(0, "enum: %s [%s] %s %d,%d-%dx%d\n", &depth[0],
            (widget->isFlagVisible() ? "*" : " "), widget->getName(),
            widget->area.x, widget->area.y, widget->area.w, widget->area.h);
    return Ex_Continue;
}

// The key names the "key" command understands. A number is accepted too, so
// a key that is not in the table can still be sent as "key 0x28".
static const struct {
    const char* name;
    uint32      vkey;
} vkey_names[] = {
    { "up",     static_cast<uint32>(VK_UP) },
    { "down",   static_cast<uint32>(VK_DOWN) },
    { "left",   static_cast<uint32>(VK_LEFT) },
    { "right",  static_cast<uint32>(VK_RIGHT) },
    { "tab",    static_cast<uint32>(VK_TAB) },
    { "shift+tab", static_cast<uint32>(VK_TAB) },
    { "home",   static_cast<uint32>(VK_HOME) },
    { "end",    static_cast<uint32>(VK_END) },
    { "backspace", static_cast<uint32>(VK_BACK) },
    { "delete", static_cast<uint32>(VK_DELETE) },
    { "pgup",   static_cast<uint32>(VK_PRIOR) },
    { "pgdn",   static_cast<uint32>(VK_NEXT) },
    { "enter",  static_cast<uint32>(VK_RETURN) },
    { "space",  static_cast<uint32>(VK_SPACE) },
    { "esc",    static_cast<uint32>(VK_ESCAPE) },
    { "f1",     static_cast<uint32>(VK_F1) },
    { "f2",     static_cast<uint32>(VK_F2) },
    { "f3",     static_cast<uint32>(VK_F3) },
    { "f4",     static_cast<uint32>(VK_F4) },
    { "f6",     static_cast<uint32>(VK_F6) },
};

// Synthetic input, so that a demo run can be scripted from the fifo and the
// widgets can be driven on a board that has neither keyboard nor touch panel.
// The messages take the same path as the real ones: "key" posts to the window
// like the X11 reader in exapp.cpp does, "click" fills the pointer fifo like
// the touch screen reader does.
/**
 * @brief `key`, `click`, `drag` 명령을 GUI 입력 메시지로 변환한다.
 * @details 키는 이름이나 숫자 코드를 받는다. 클릭은 누름과 뗌을 보내며,
 * 드래그는 두 좌표 사이에 이동 샘플 여덟 개를 보내고 이동 제한을 적용하지 않는다.
 * @param[in] argc 명령 이름을 포함한 토큰 수.
 * @param[in] argv 명령 이름과 인자 배열. 포인터 좌표는 창 기준 픽셀.
 * @return 지원하는 명령을 소비했으면 `Ex_Break`, 그 밖에는 `Ex_Continue`.
 */
static uint32 cmdline_input(void* /*data*/, const int32* argc, const char** argv)
{
    uint32 ret = Ex_Continue;

    if (0 == exstrcmp(argv[0], "key")) {
        if ((*argc > 1) && (ExApp::mainWnd != nullptr)) {
            uint32 vkey = 0U;
            for (const auto& vn : vkey_names) {
                if (0 == exstrcmp(argv[1], vn.name)) {
                    vkey = vn.vkey;
                    break;
                }
            }
            if (vkey == 0U) {
                vkey = static_cast<uint32>(atoi32(argv[1]));
            }
            dprint1("key: %s -> 0x%02x\n", argv[1], vkey);
            const int64 modifiers = (0 == exstrcmp(argv[1], "shift+tab")) ? KEY_MOD_SHIFT : 0LL;
            const HWND window = ExApp::mainWnd->getHwnd();
#ifdef WIN32
            // Tab carries script modifiers. Space gets one explicit WM_CHAR below.
            const int32 message = ((vkey == VK_TAB) || (vkey == VK_SPACE)) ? WM_APP_KEYDOWN : WM_KEYDOWN;
#else
            const int32 message = WM_KEYDOWN;
#endif
            (void)PostMessage(window, message, vkey, modifiers);
            if (vkey == VK_SPACE) {
                (void)PostMessage(window, WM_CHAR, ' ', 0LL);
            }
        }
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "click")) {
        if (*argc > 2) {
            const int32 x = atoi32(argv[1]);
            const int32 y = atoi32(argv[2]);
            dprint1("click: %d,%d\n", x, y);
            (void)EmitPtrEvent(WM_LBUTTONDOWN, x, y);
            (void)EmitPtrEvent(WM_LBUTTONUP, x, y);
        }
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "drag")) {
        // A press, a few moves and a release, the gesture a finger makes when
        // it flicks a list. The steps matter: a widget that scrolls on
        // Ex_CbPtrMove needs more than one sample to follow. The whole burst
        // is emitted from this callback, which runs on the gui watch itself,
        // so the queue is not drained in between and the move throttle of
        // EmitPtrEvent() has to be turned off or most samples are dropped.
        if (*argc > 4) {
            const int32 x1 = atoi32(argv[1]);
            const int32 y1 = atoi32(argv[2]);
            const int32 x2 = atoi32(argv[3]);
            const int32 y2 = atoi32(argv[4]);
            dprint1("drag: %d,%d to %d,%d\n", x1, y1, x2, y2);
            (void)EmitPtrEvent(WM_LBUTTONDOWN, x1, y1, false);
            for (int32 i = 1; i <= command_drag_steps; ++i) {
                (void)EmitPtrEvent(WM_MOUSEMOVE,
                                   x1 + (((x2 - x1) * i) / command_drag_steps),
                                   y1 + (((y2 - y1) * i) / command_drag_steps), false);
            }
            (void)EmitPtrEvent(WM_LBUTTONUP, x2, y2, false);
        }
        ret = Ex_Break;
    } else {
        // not ours
    }
    return ret;
}

/**
 * @brief 앱 상태를 제어하는 FIFO와 표준 입력 명령을 처리한다.
 * @details 페이지와 팝업 요청은 창 메시지로 전달한다. 이름 기반 위젯 동작과
 * 캡처는 각각의 큐에 등록한다. 위젯 열거와 watch 중단은 이 단계에서 실행한다.
 * @param[in] argc 명령 이름을 포함한 토큰 수.
 * @param[in] argv 명령 이름과 인자 배열.
 * @return 지원하는 명령을 소비했으면 `Ex_Break`, 그 밖에는 `Ex_Continue`.
 */
static uint32 cmdline_app(void* /*data*/, const int32* argc, const char** argv)
{
    uint32 ret = Ex_Continue;

    if (0 == exstrcmp(argv[0], "halt")) {
        (void)gWatchApp.setHalt();
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "quit")) {
        ExQuitMainLoop();
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "page")) {
        const int32 page = ((*argc > 1) ? atoi32(argv[1]) : 0);
        (void)ExEmitMessage(WM_COMMAND, CMD_PAGE_SHOW, page);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "about")) {
        (void)ExEmitMessage(WM_APP_SHOW, POPUP_ABOUT);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "list")) {
        (void)ExEmitMessage(WM_APP_SHOW, POPUP_LIST);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "user")) {
        (void)ExEmitMessage(WM_APP_SHOW, POPUP_USER_EDIT);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "settings")) {
        (void)ExEmitMessage(WM_APP_SHOW, POPUP_SETTINGS);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "capture")) {
        if (*argc == 2 && ExApp::mainWnd != nullptr) {
            static_cast<WndMain*>(ExApp::mainWnd)->queueCapture(argv[1]);
        } else {
            std::fprintf(stderr, "Usage: capture <filename>\n");
        }
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "widget")) {
        if (*argc == 2) {
            QueueWidgetCommand(argv[1], WidgetCommand::Activate);
        } else if ((*argc == 3) && (0 == exstrcmp(argv[1], "activate"))) {
            QueueWidgetCommand(argv[2], WidgetCommand::Activate);
        } else if ((*argc == 3) && (0 == exstrcmp(argv[1], "focus"))) {
            QueueWidgetCommand(argv[2], WidgetCommand::Focus);
        } else {
            std::fprintf(stderr, "Usage: widget [activate|focus] <path>\n");
        }
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "enum")) {
        if (ExApp::mainWnd != nullptr) {
            ExCbInfo ci(0U);
            (void)ExWindow::enumBackToFront(ExApp::mainWnd, ExApp::mainWnd,
                                            ExCallback(&on_enum, static_cast<void*>(nullptr)), &ci);
            dprint1(0, "enum: %d widgets\n", ci.subtype);
        }
        ret = Ex_Break;
    } else {
        // not ours, offer the line to the next callback
    }
    return ret;
}

/**
 * @brief 로그 옵션을 조회 또는 변경하고 명령 사용법을 출력한다.
 * @details 전역 디버그 레벨과 로그 종류별 레벨을 따로 설정할 수 있다.
 * 종류별 레벨을 생략하면 0을 사용한다.
 * @param[in] argc 명령 이름을 포함한 토큰 수.
 * @param[in] argv 명령 이름과 로그 대상, 설정 값.
 * @return 지원하는 명령을 소비했으면 `Ex_Break`, 그 밖에는 `Ex_Continue`.
 */
static uint32 cmdline_dprint(void* /*data*/, const int32* argc, const char** argv)
{
    uint32 ret = Ex_Continue;

    if ((0 == exstrcmp(argv[0], "dp")) || (0 == exstrcmp(argv[0], "dprint"))) {
        if (*argc == 1) {
            dprint1(0, "dprint_verbose=%d dp_evt=%d dp_fps=%d dp_msg=%d dp_cbtrk=%d\n",
                    dprint_verbose, env.dp_evt, env.dp_fps, env.dp_msg, env.dp_cbtrk);
        } else if (0 == exstrcmp(argv[1], "evt")) {
            env.dp_evt = ((*argc > 2) ? atoi32(argv[2]) : 0);
        } else if (0 == exstrcmp(argv[1], "fps")) {
            env.dp_fps = ((*argc > 2) ? atoi32(argv[2]) : 0);
        } else if (0 == exstrcmp(argv[1], "msg")) {
            env.dp_msg = ((*argc > 2) ? atoi32(argv[2]) : 0);
        } else if (0 == exstrcmp(argv[1], "cbtrk")) {
            env.dp_cbtrk = ((*argc > 2) ? atoi32(argv[2]) : 0);
        } else {
            const int32 level = atoi32(argv[1]);
            dprint_verbose = (level < 0) ? 0 : level;
        }
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "help")) {
        dprint1(0, "commands: help, halt, quit, page <n>, about, list, user, settings, enum, capture <filename>,"
                " widget [activate|focus] <path>, key <name>, click <x> <y>, drag <x> <y> <x> <y>,"
                " dp [<level>|evt|fps|msg|cbtrk [<level>]]\n");
        ret = Ex_Break;
    } else {
        // not ours
    }
    return ret;
}

/**
 * @brief 명령 콜백을 실행 순서대로 등록한다.
 */
static void add_cmdline_callbacks()
{
    cmdline_callback_list.add(&cmdline_app, static_cast<void*>(nullptr));
    cmdline_callback_list.add(&cmdline_input, static_cast<void*>(nullptr));
    cmdline_callback_list.add(&cmdline_dprint, static_cast<void*>(nullptr));
}

#ifdef __linux__
/**
 * @brief Linux 창을 표시하고 GUI 메시지 루프를 실행한다.
 * @details 출력 콜백을 연결하고 메인 창을 등록한다. X11에서 입력 감시를
 * 시작하고 녹화 또는 재생을 준비한 뒤 첫 프레임을 출력한다.
 * @param[in,out] window 초기화하고 표시할 메인 창.
 * @param[in,out] recording 실행 옵션으로 준비한 입력 녹화 또는 재생 상태.
 * @return 메시지 루프의 종료 코드. 창, 입력, 녹화 초기화 실패는 `EXIT_FAILURE`.
 */
static int32 run_window(WndMain& window, InputRecording& recording)
#else
/**
 * @brief 메인 창과 출력 경로를 초기화하고 메시지 루프를 실행한다.
 * @details 메인 창을 등록하고 첫 프레임을 그린 뒤 `ExMainLoop()`에 진입한다.
 * @param[in,out] window 초기화하고 표시할 메인 창.
 * @return 메시지 루프의 종료 코드. 창을 시작할 수 없으면 `EXIT_FAILURE`.
 */
static int32 run_window(WndMain& window)
#endif
{
    window.flushFunc = ExFlushFunc(&gLcdOut, &LcdOut::onFlush);
    window.addFilter([](void*, ExWindow*, ExCbInfo* info) -> uint32 {
        LogUserMessage(*info->exmsg);
        return Ex_Continue;
    }, nullptr, 0U);
#ifdef CONF_X11
    window.paintFunc = ExFlushFunc(&gLcdOut, &LcdOut::onPaint);
    // Configure the native window before the main window's WM_CREATE filter takes over.
    window.addFilter(&gWatchApp, &WatchApp::configureX11Window, 1U);
    window.addFilter(&gLcdOut, &LcdOut::onSize);
#endif // CONF_X11
#ifdef WIN32
    // The window is resizable, so the canvas follows its client area. libex2
    // paints the canvas into the window's device context itself; LcdOut only
    // keeps the frame statistics the status bar shows.
    window.addFilter(&gLcdOut, &LcdOut::onSize);
#endif // WIN32
    if (window.start() != 0) {
        return EXIT_FAILURE;
    }
    ExApp::mainWnd = &window;
#ifdef CONF_X11
    if (!gWatchApp.startX11Events()) {
        return EXIT_FAILURE;
    }
#endif // CONF_X11
#ifdef __linux__
    if (!recording.start(window)) {
        return EXIT_FAILURE;
    }
#endif
    (void)window.flush();
    return ExMainLoop();
}

#ifdef __linux__
/**
 * @brief Linux 앱의 환경, 장치, GUI 실행과 자원 정리를 관리한다.
 * @details 녹화 옵션을 준비하고 환경과 출력, watch를 초기화한다.
 * 루프가 끝나면 기록을 닫고 장치 연결이 살아 있는 동안 위젯 트리를
 * 파괴한 뒤 출력과 리소스를 해제하고 정상 종료 시 변경된 환경을 저장한다.
 * @param[in] record_path 녹화 파일 경로. 녹화를 하지 않으면 nullptr.
 * @param[in] replay_path 재생 파일 경로. 재생을 하지 않으면 nullptr.
 * @return 메시지 루프의 종료 코드 또는 초기화·녹화 오류의 `EXIT_FAILURE`.
 */
int32 app_main_proc(const char* record_path, const char* replay_path)
#else
/**
 * @brief 환경, 장치, GUI를 차례로 준비하고 실행 결과를 반환한다.
 * @details 루프 종료 뒤 위젯을 먼저 파괴하고 출력, watch, 리소스를 해제한다.
 * 환경 변경 사항은 종료할 때 저장한다.
 * @return 메시지 루프의 종료 코드 또는 초기화 실패의 `EXIT_FAILURE`.
 */
int32 app_main_proc()
#endif
{
    int32 result = EXIT_FAILURE;

#ifdef __linux__
    InputRecording recording;
    if (!recording.prepare(record_path, replay_path)) {
        return EXIT_FAILURE;
    }
#endif

#ifndef DPRINT
    dprint_verbose = 0;
#else // DPRINT
    dprint_verbose = 3;
#endif // DPRINT

    (void)initEnv();
    (void)initRes();

    if (!gWatchApp.startup()) {
        dprint1("%s: display or GUI watch startup failed.\n", APP_NAME);
    } else {
        (void)gWatchApp.enter();
        std::unique_ptr<WndMain> window;
        try {
#ifdef __linux__
            (void)init_signal();
#endif // __linux__
            add_cmdline_callbacks();
            if (gLcdOut.init()) {
                beginEnvSession();
                window = std::make_unique<WndMain>();
#ifdef __linux__
                result = run_window(*window, recording);
#else
                result = run_window(*window);
#endif
            } else {
                dprint1("%s: display output init failed.\n", APP_NAME);
            }
        } catch (const std::exception& error) {
            dprint1("%s: %s\n", APP_NAME, error.what());
        }
#ifdef __linux__
        if (!recording.finish()) {
            result = EXIT_FAILURE;
        }
#endif
        if (window != nullptr) {
            // Keep the display open until the widget tree and window are gone.
            (void)window->destroy();
            ExApp::collect();
            window.reset();
        }
        (void)gWatchApp.leave();
    }
    (void)gLcdOut.fini();
    (void)gWatchApp.cleanup();
    (void)finiRes();
    if (result == EXIT_SUCCESS && saveEnv() != EnvSaveResult::Saved) {
        result = EXIT_FAILURE;
    }
#ifdef __linux__
    sync();
#endif // __linux__
    return result;
}

} // namespace demo2

#ifdef __linux__
/**
 * @brief 실행 옵션을 검사하고 libex2 애플리케이션을 시작한다.
 * @details 도움말은 GUI 준비 전에 출력한다. 녹화와 재생 중 하나를 선택해
 * 경로를 전달할 수 있으며, GUI 처리 결과를 프로세스 종료 코드로 사용한다.
 * @param[in] argc 실행 파일 이름을 포함한 인자 수.
 * @param[in] argv 실행 파일 이름과 실행 옵션.
 * @return 정상 실행 또는 도움말은 `EXIT_SUCCESS`, 옵션·실행 오류는 `EXIT_FAILURE`.
 */
int main(int argc, char* argv[])
#endif // __linux__
#ifdef WIN32
/**
 * @brief Windows 진입점에서 libex2와 앱 실행을 연결한다.
 * @details Windows 실행 정보를 libex2에 넘기고 앱 실행이 끝나면
 * 라이브러리의 종료 처리를 호출한다.
 * @param[in] hInstance 현재 인스턴스 핸들.
 * @param[in] hPrevInstance 진입점이 받은 이전 인스턴스 핸들.
 * @param[in] lpCmdLine 애플리케이션 명령행 문자열.
 * @param[in] nCmdShow 최초 창 표시 방식.
 * @return 앱의 종료 코드. 예외가 발생하면 `EXIT_FAILURE`.
 */
int APIENTRY WinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPSTR lpCmdLine,
                     _In_ int nCmdShow)
#endif // WIN32
{
#ifdef WIN32
    // A windows subsystem process starts without a console, so the replies of
    // the command callbacks would go nowhere. Borrow the console of whoever
    // started the application.
    //
    // AttachConsole() points the standard handles of the process at that
    // console, which would throw away a redirection the shell has set up, so
    // the handles that already had one are noted first and put back. The
    // stdin of "appdemo2.exe < script.txt" is read by the command input, and
    // losing it would make the whole script disappear.
    const HANDLE std_in = GetStdHandle(STD_INPUT_HANDLE);
    const HANDLE std_out = GetStdHandle(STD_OUTPUT_HANDLE);
    const HANDLE std_err = GetStdHandle(STD_ERROR_HANDLE);
    const bool redirected_in = (GetFileType(std_in) != FILE_TYPE_UNKNOWN);
    const bool redirected_out = (GetFileType(std_out) != FILE_TYPE_UNKNOWN);
    const bool redirected_err = (GetFileType(std_err) != FILE_TYPE_UNKNOWN);
    if (AttachConsole(ATTACH_PARENT_PROCESS) != 0) {
        std::FILE* reopened = nullptr;
        if (redirected_in) {
            (void)SetStdHandle(STD_INPUT_HANDLE, std_in);
        }
        if (redirected_out) {
            (void)SetStdHandle(STD_OUTPUT_HANDLE, std_out);
        } else {
            (void)freopen_s(&reopened, "CONOUT$", "w", stdout);
        }
        if (redirected_err) {
            (void)SetStdHandle(STD_ERROR_HANDLE, std_err);
        } else {
            (void)freopen_s(&reopened, "CONOUT$", "w", stderr);
        }
    }
    dprint_charset = CP_UTF8;
#endif // WIN32

    // Install it before ExApp::init(), so that the trace of the library start
    // up takes the same path as everything the application prints later.
    ex_dprint_handler = &demo2::app_dprint_handler;

#ifdef __linux__
    const char* record_path = nullptr;
    const char* replay_path = nullptr;
    if (argc != 1) {
        if (argc == 2 && (0 == std::strcmp(argv[1], "--help"))) {
            std::printf("Usage: %s [--record FILE | --replay FILE]\n", argv[0]);
            return EXIT_SUCCESS;
        }
        if (argc != 3 || argv[2][0] == '\0') {
            std::fprintf(stderr, "Usage: %s [--record FILE | --replay FILE]\n", argv[0]);
            return EXIT_FAILURE;
        }
        if (0 == std::strcmp(argv[1], "--record")) {
            record_path = argv[2];
        } else if (0 == std::strcmp(argv[1], "--replay")) {
            replay_path = argv[2];
        } else {
            std::fprintf(stderr, "%s: unknown option %s\n", argv[0], argv[1]);
            return EXIT_FAILURE;
        }
    }
#endif
    int32 retCode;

    try {
#ifdef __linux__
        ExApp::init(&demo2::gWatchApp, argc, argv);
        retCode = demo2::app_main_proc(record_path, replay_path);
#endif // __linux__
#ifdef WIN32
        ExApp::init(&demo2::gWatchApp, hInstance, hPrevInstance, lpCmdLine, nCmdShow);
        retCode = demo2::app_main_proc();
#endif // WIN32
        ExApp::fini(retCode);
    } catch (...) {
        retCode = EXIT_FAILURE;
    }
    return retCode;
}
