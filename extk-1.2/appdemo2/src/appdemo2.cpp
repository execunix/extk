/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// appdemo2.cpp : the entry point of the application.
//
// WatchApp prepares the environment, shared resources and command inputs.
// ExApp::runGui joins the GUI thread before WatchApp releases them.
// WatchGui owns the display, window and input recording.

#include "osal/osal.h"
#include <charconv>
#include <cstdio>
#include <cstring>
#include <exception>
#include <memory>
#ifdef __linux__
#include <locale.h>
#include <execinfo.h>
#else // WIN32
#include <shellapi.h>
#include <string>
#include <vector>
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
#include "inputrecording.h"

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
 * @brief 종료 시그널을 Main Watch의 정상 종료 요청으로 바꾼다.
 * @details 중단 플래그를 세우고 watch를 깨운다. 윈도우와 리소스 정리는
 * 루프를 빠져나온 뒤 일반 종료 경로에서 처리한다.
 */
static void sigaction_halt(const int32 /*s*/)
{
    // The process thread stops and joins the GUI on leaving its own loop.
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

#else // WIN32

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
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    std::wstring wide;
    if (exUtf8ToWide(mbs, wide)) {
        OutputDebugStringW(wide.c_str());
        // A write-only CONOUT$ permits WriteConsoleW but denies GetConsoleMode.
        if (output != nullptr && output != INVALID_HANDLE_VALUE && GetFileType(output) == FILE_TYPE_CHAR) {
            std::wstring text;
            text.reserve(wide.size());
            for (wchar_t ch : wide) {
                if (ch == L'\n' && (text.empty() || text.back() != L'\r')) {
                    text.push_back(L'\r');
                }
                text.push_back(ch);
            }
            DWORD written = 0;
            if (WriteConsoleW(output, text.data(), static_cast<DWORD>(text.size()), &written, nullptr)) {
                return 0;
            }
        }
    } else {
        OutputDebugStringA(mbs);
    }
    if (output != nullptr && output != INVALID_HANDLE_VALUE) {
        (void)std::fputs(mbs, stdout);
        (void)std::fflush(stdout);
    }
    return 0;
}

/** @brief 부모 콘솔을 연결하되 셸이 지정한 파일과 파이프는 유지한다. */
static void init_console()
{
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    const HANDLE error = GetStdHandle(STD_ERROR_HANDLE);
    const auto redirected = [](const HANDLE handle) {
        return handle != nullptr && handle != INVALID_HANDLE_VALUE &&
               GetFileType(handle) != FILE_TYPE_UNKNOWN;
    };
    const bool keep_input = redirected(input);
    const bool keep_output = redirected(output);
    const bool keep_error = redirected(error);
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        if (keep_input) {
            (void)SetStdHandle(STD_INPUT_HANDLE, input);
        }
        if (keep_output) {
            (void)SetStdHandle(STD_OUTPUT_HANDLE, output);
        } else {
            (void)std::freopen("CONOUT$", "w", stdout);
        }
        if (keep_error) {
            (void)SetStdHandle(STD_ERROR_HANDLE, error);
        } else {
            (void)std::freopen("CONOUT$", "w", stderr);
        }
    }
    dprint_charset = CP_UTF8;
    ex_dprint_handler = &app_dprint_handler;
}

/** @brief 따옴표와 유니코드 파일명을 보존하며 Windows 인자를 UTF-8로 변환한다. */
static bool command_line(std::vector<std::string>& args)
{
    int count = 0;
    std::unique_ptr<LPWSTR[], decltype(&LocalFree)> wide(
        CommandLineToArgvW(GetCommandLineW(), &count), &LocalFree);
    if (!wide || count < 1) {
        return false;
    }

    args.resize(static_cast<size_t>(count));
    for (size_t i = 0; i < args.size(); ++i) {
        if (!exWideToUtf8(wide[i], args[i])) {
            return false;
        }
    }
    return true;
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

/** @brief 명령의 수신 윈도우가 파괴되면 대기 중인 메시지도 폐기한다. */
static bool post_command(const ExWindow& window, const int32 message, const uint32 detail,
                         const int64 parameter = 0LL)
{
    const ExMsg event(window.getHwnd(), message, detail, parameter);
    return ExPostMessage(event, window.lifetime());
}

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
 * @param[in] argv 명령 이름과 인자 배열. 포인터 좌표는 윈도우 기준 픽셀.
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
                const char* const key = argv[1];
                const char* const end = key + std::strlen(key);
                const bool hex = key[0] == '0' && (key[1] == 'x' || key[1] == 'X');
                const auto result = std::from_chars(hex ? key + 2 : key, end, vkey, hex ? 16 : 10);
                if (result.ec != std::errc() || result.ptr != end || vkey == 0U) {
                    dprint1("key: invalid key %s\n", key);
                    return Ex_Break;
                }
            }
            dprint1("key: %s -> 0x%02x\n", argv[1], vkey);
            const int64 modifiers = (0 == exstrcmp(argv[1], "shift+tab")) ? KEY_MOD_SHIFT : 0LL;
            const ExWindow& window = *ExApp::mainWnd;
#ifdef WIN32
            // Scripted keys carry their own modifiers, independent of GetKeyState().
            constexpr int32 message = WM_APP_KEYDOWN;
#else
            constexpr int32 message = WM_KEYDOWN;
#endif
            if (post_command(window, message, vkey, modifiers) && vkey == VK_SPACE) {
                (void)post_command(window, WM_CHAR, ' ');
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
            const int64 dx = static_cast<int64>(x2) - x1;
            const int64 dy = static_cast<int64>(y2) - y1;
            (void)EmitPtrEvent(WM_LBUTTONDOWN, x1, y1, false);
            for (int32 i = 1; i <= command_drag_steps; ++i) {
                (void)EmitPtrEvent(WM_MOUSEMOVE,
                                   static_cast<int32>(x1 + (dx * i) / command_drag_steps),
                                   static_cast<int32>(y1 + (dy * i) / command_drag_steps), false);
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
 * @brief 앱 상태를 제어하는 파이프와 표준 입력 명령을 처리한다.
 * @details 페이지와 팝업 요청은 윈도우 메시지로 전달한다. 이름 기반 위젯 동작과
 * 캡처는 각각의 큐에 등록한다. 위젯 열거와 watch 중단은 이 단계에서 실행한다.
 * @param[in] argc 명령 이름을 포함한 토큰 수.
 * @param[in] argv 명령 이름과 인자 배열.
 * @return 지원하는 명령을 소비했으면 `Ex_Break`, 그 밖에는 `Ex_Continue`.
 */
static uint32 cmdline_app(void* /*data*/, const int32* argc, const char** argv)
{
    uint32 ret = Ex_Continue;

    auto* const window = static_cast<WndMain*>(ExApp::mainWnd);
    if (0 == exstrcmp(argv[0], "halt")) {
        (void)gWatchGui.setHalt();
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "quit")) {
        ExQuitMainLoop();
        ret = Ex_Break;
    } else if (window == nullptr) {
        return Ex_Continue;
    } else if (0 == exstrcmp(argv[0], "page")) {
        const int32 page = ((*argc > 1) ? atoi32(argv[1]) : 0);
        (void)post_command(*window, WM_COMMAND, CMD_PAGE_SHOW, page);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "about")) {
        (void)post_command(*window, WM_APP_SHOW, POPUP_ABOUT);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "list")) {
        (void)post_command(*window, WM_APP_SHOW, POPUP_LIST);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "user")) {
        (void)post_command(*window, WM_APP_SHOW, POPUP_USER_EDIT);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "settings")) {
        (void)post_command(*window, WM_APP_SHOW, POPUP_SETTINGS);
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "capture")) {
        if (*argc == 2) {
            window->queueCapture(argv[1]);
        } else {
            std::fprintf(stderr, "Usage: capture <filename>\n");
        }
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "widget")) {
        if (*argc == 2) {
            (void)window->queueWidgetCommand(argv[1], WidgetCommand::Activate);
        } else if ((*argc == 3) && (0 == exstrcmp(argv[1], "activate"))) {
            (void)window->queueWidgetCommand(argv[2], WidgetCommand::Activate);
        } else if ((*argc == 3) && (0 == exstrcmp(argv[1], "focus"))) {
            (void)window->queueWidgetCommand(argv[2], WidgetCommand::Focus);
        } else {
            std::fprintf(stderr, "Usage: widget [activate|focus] <path>\n");
        }
        ret = Ex_Break;
    } else if (0 == exstrcmp(argv[0], "enum")) {
        ExCbInfo ci(0U);
        (void)ExWindow::enumBackToFront(window, window,
                                        ExCallback(&on_enum, static_cast<void*>(nullptr)), &ci);
        dprint1(0, "enum: %d widgets\n", ci.subtype);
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
                    dprint_verbose.load(), env.dp_evt, env.dp_fps, env.dp_msg, env.dp_cbtrk);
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
 * @brief 윈도우를 표시하고 GUI 메시지 루프를 실행한다.
 * @details 출력 콜백을 연결하고 메인 윈도우를 등록한다. X11에서 입력 감시를
 * 시작하고 녹화 또는 재생을 준비한 뒤 첫 프레임을 출력한다.
 * @param[in,out] window 초기화하고 표시할 메인 윈도우.
 * @param[in,out] recording 실행 옵션으로 준비한 입력 녹화 또는 재생 상태.
 * @return 메시지 루프의 종료 코드. 윈도우, 입력, 녹화 초기화 실패는 `EXIT_FAILURE`.
 */
static int32 run_window(WndMain& window, InputRecording& recording)
{
    window.flushFunc = ExFlushFunc(&gLcdOut, &LcdOut::onFlush);
    if (!window.tryAddFilterCopy(gWatchGui.cbpool, ExCallback(+[](void*, ExWindow*, ExCbInfo* info) -> uint32 {
        if (info->exmsg != nullptr) {
            LogUserMessage(*info->exmsg);
        }
        return Ex_Continue;
    }, static_cast<void*>(nullptr)), 0U)) return EXIT_FAILURE;
#ifdef CONF_X11
    // Configure the native window before the main window's WM_CREATE filter takes over.
    if (!window.tryAddFilterCopy(gWatchGui.cbpool,
                                 ExCallback(&gWatchGui, &WatchGui::configureX11Window), 1U)) return EXIT_FAILURE;
#endif // CONF_X11
#if defined(CONF_X11) || defined(WIN32)
    window.paintFunc = ExFlushFunc(&gLcdOut, &LcdOut::onPaint);
    if (!window.tryAddFilterCopy(gWatchGui.cbpool, ExCallback(&gLcdOut, &LcdOut::onSize))) return EXIT_FAILURE;
#endif
    // Stop callbacks on every return and on exceptions, before GUI cleanup.
    struct StopDisplay {
        WndMain& window;
        ~StopDisplay() { window.stopDisplay(); }
    } stop{window};
    if (window.start(gWatchApp) != 0) {
        return EXIT_FAILURE;
    }
    ExApp::mainWnd = &window;
#ifdef CONF_X11
    if (!gWatchGui.startX11Events()) {
        return EXIT_FAILURE;
    }
#endif // CONF_X11
    if (!recording.start(window)) {
        return EXIT_FAILURE;
    }
    (void)window.flush();
    return ExMainLoop();
}

int32 WatchGui::runGui()
{
#ifdef WIN32
    dispatchFailed = false;
#endif
    int32 result = EXIT_FAILURE;
    std::unique_ptr<WndMain> window;
    try {
        if (!startup()) {
            dprint1("%s: display or GUI watch startup failed.\n", APP_NAME);
        } else {
            // Scope the registrations to the loop, including partial registration.
            ExCallback appCommand(&cmdline_app, static_cast<void*>(nullptr));
            ExCallback inputCommand(&cmdline_input, static_cast<void*>(nullptr));
            ExCallback printCommand(&cmdline_dprint, static_cast<void*>(nullptr));
            if (!cmdline_callback_list.add(appCommand) || !cmdline_callback_list.add(inputCommand) ||
                !cmdline_callback_list.add(printCommand)) {
                dprint1("%s: command registration failed.\n", APP_NAME);
            } else if (gLcdOut.init()) {
                // Device geometry supersedes the baseline recorded by initEnv().
                beginEnvSession();
                window = std::make_unique<WndMain>();
                result = run_window(*window, recording);
            } else {
                dprint1("%s: display output init failed.\n", APP_NAME);
            }
        }
    } catch (const std::exception& error) {
        dprint1("%s: %s\n", APP_NAME, error.what());
    } catch (...) {
        dprint1("%s: unexpected GUI error.\n", APP_NAME);
    }
    if (!recording.finish()) {
        result = EXIT_FAILURE;
    }
    if (window != nullptr) {
        // Keep the display open until the widget tree and window are gone.
        try {
            (void)window->destroy();
            ExApp::collect();
        } catch (...) {
            dprint1("%s: window cleanup failed.\n", APP_NAME);
            result = EXIT_FAILURE;
        }
        // ExApp::fini must never follow a stale pointer from the main thread.
        if (ExApp::mainWnd == window.get()) ExApp::mainWnd = nullptr;
        window.reset();
    }
    // Destruction must return every registration, including deferred removals.
    if (cbpool.stats().used || cmdline_callback_list.size()) {
        dprint1("%s: callback registrations remain after cleanup.\n", APP_NAME);
        result = EXIT_FAILURE;
    }
    (void)gLcdOut.fini();
    cleanup();
#ifdef WIN32
    if (dispatchFailed) return EXIT_FAILURE;
#endif
    return result;
}

/**
 * @brief 앱의 환경, 장치, GUI 실행과 자원 정리를 관리한다.
 * @details Main Watch에서 환경과 리소스, 명령 입력을 준비한다.
 * GUI 스레드가 종료된 뒤 명령 입력과 리소스를 정리하고
 * 정상 종료 시 변경된 환경을 저장한다.
 * @return 메시지 루프의 종료 코드 또는 초기화·녹화 오류의 `EXIT_FAILURE`.
 */
int32 WatchApp::runApp()
{
#ifndef DPRINT
    dprint_verbose = 0;
#else // DPRINT
    dprint_verbose = 3;
#endif // DPRINT

    if (!init(16U, 0U)) {
        dprint1("%s: cannot initialize the main watch\n", APP_NAME);
        return EXIT_FAILURE;
    }
    int32 result = EXIT_FAILURE;
    try {
        if (initEnv()) {
            // A missing res/ still leaves FreeType and the UI settings initialized.
            (void)initRes();
            struct Session {
                WatchApp& app;
                ~Session() {
                    app.cleanup();
                    (void)finiRes();
                }
            } session{*this};
#ifdef __linux__
            (void)init_signal();
#endif
            if (startup()) {
                result = ExApp::runGui(gWatchGui, [](void*) -> int32 {
                    return gWatchGui.runGui();
                }, nullptr, 16U);
            }
        }
        if (result == EXIT_SUCCESS && saveEnv() != EnvSaveResult::Saved) {
            result = EXIT_FAILURE;
        }
    } catch (const std::exception& error) {
        result = EXIT_FAILURE;
        dprint1("%s: %s\n", APP_NAME, error.what());
    } catch (...) {
        result = EXIT_FAILURE;
        dprint1("%s: unexpected application error\n", APP_NAME);
    }
    if (!fini()) result = EXIT_FAILURE;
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
 * @param[in] lpCmdLine 애플리케이션 명령줄 문자열.
 * @param[in] nCmdShow 최초 윈도우 표시 방식.
 * @return 앱의 종료 코드. 예외가 발생하면 `EXIT_FAILURE`.
 */
int APIENTRY WinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPSTR lpCmdLine,
                     _In_ int nCmdShow)
#endif // WIN32
{
#ifdef WIN32
    demo2::init_console();
    std::vector<std::string> args;
    std::vector<const char*> argv;
    try {
        if (!demo2::command_line(args)) {
            std::fprintf(stderr, "%s: cannot read command line\n", APP_NAME);
            return EXIT_FAILURE;
        }
        argv.reserve(args.size());
        for (const auto& arg : args) {
            argv.push_back(arg.c_str());
        }
    } catch (const std::exception&) {
        return EXIT_FAILURE;
    }
    const int argc = static_cast<int>(argv.size());
#endif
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
    try {
#ifdef __linux__
        ExApp::init(&demo2::gWatchApp, argc, argv);
#else // WIN32
        ExApp::init(&demo2::gWatchApp, hInstance, hPrevInstance, lpCmdLine, nCmdShow);
#endif
    } catch (...) {
        return EXIT_FAILURE;
    }
    int32 retCode = EXIT_FAILURE;
    try {
        if (demo2::gWatchGui.recording.prepare(record_path, replay_path)) {
            retCode = demo2::gWatchApp.runApp();
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s: %s\n", APP_NAME, error.what());
    } catch (...) {
        std::fprintf(stderr, "%s: unexpected startup error\n", APP_NAME);
    }
    ExApp::fini(retCode);
    return retCode;
}
